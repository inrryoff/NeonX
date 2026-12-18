/*
 * Termprism — Terminal Shader Engine
 * Copyright (C) 2026  inrryoff
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE

#include "render_internal.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <errno.h>

#ifdef _WIN32
#define write _write
#else
#include <sys/uio.h>
#ifdef __APPLE__
#include <sys/types.h>
#include <sys/sysctl.h>
#endif
#endif

bool termprism_write_all_fd(int fd, const char *buf, size_t len) {
    size_t off = 0;
    while (off < len) {
        size_t chunk = len - off;
#ifdef _WIN32
        int n = write(fd, buf + off, (unsigned int)chunk);
#else
        ssize_t n = write(fd, buf + off, chunk);
#endif
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        off += (size_t)n;
    }
    return true;
}

#ifndef _WIN32
static bool writev_all_fd(int fd, struct iovec *iov, int iovcnt) {
    int idx = 0;
    while (idx < iovcnt) {
        if (iov[idx].iov_len == 0) {
            idx++;
            continue;
        }
        ssize_t n = writev(fd, &iov[idx], iovcnt - idx);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        size_t rem = (size_t)n;
        while (idx < iovcnt && rem > 0) {
            if (rem >= iov[idx].iov_len) {
                rem -= iov[idx].iov_len;
                idx++;
            } else {
                iov[idx].iov_base = (char *)iov[idx].iov_base + rem;
                iov[idx].iov_len -= rem;
                rem = 0;
            }
        }
    }
    return true;
}
#endif

bool termprism_slice_ensure(SliceBuf *sb, size_t extra) {
    if (sb->oom) return false;
    if (extra > SIZE_MAX - sb->len) {
        sb->oom = true;
        return false;
    }
    size_t needed = sb->len + extra;
    if (needed <= sb->cap) return true;
    size_t new_cap = sb->cap > 0 ? sb->cap : 4096;
    while (new_cap < needed) {
        if (new_cap > SIZE_MAX / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }
    char *new_data = realloc(sb->data, new_cap);
    if (!new_data) {
        sb->oom = true;
        return false;
    }
    sb->data = new_data;
    sb->cap = new_cap;
    return true;
}

static inline void slice_append_bytes(SliceBuf *sb, const char *src, size_t n) {
    if (n == 0) return;
    if (n > sb->cap - sb->len) {
        if (!termprism_slice_ensure(sb, n)) return;
    }
    memcpy(sb->data + sb->len, src, n);
    sb->len += n;
}

static inline size_t fast_u8_to_ascii(char *dst, int val) {
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    if (val >= 100) {
        dst[0] = (char)('0' + (val / 100));
        dst[1] = (char)('0' + ((val / 10) % 10));
        dst[2] = (char)('0' + (val % 10));
        return 3;
    }
    if (val >= 10) {
        dst[0] = (char)('0' + (val / 10));
        dst[1] = (char)('0' + (val % 10));
        return 2;
    }
    dst[0] = (char)('0' + val);
    return 1;
}

typedef struct {
    SliceBuf *sb;
    int last_r, last_g, last_b;
    bool utf8_fast;
} CliDriverCtx;

static int rgb_to_ansi16_code(int r, int g, int b) {
    int max_c = r > g ? (r > b ? r : b) : (g > b ? g : b);
    int min_c = r < g ? (r < b ? r : b) : (g < b ? g : b);
    if (max_c - min_c < 45) {
        if (max_c < 45) return 30;
        if (max_c < 115) return 90;
        if (max_c < 195) return 37;
        return 97;
    }
    int idx = 0;
    if (r * 3 >= max_c * 2) idx |= 1;
    if (g * 3 >= max_c * 2) idx |= 2;
    if (b * 3 >= max_c * 2) idx |= 4;
    return (max_c >= 170 ? 90 : 30) + idx;
}

static void cli_set_color(RenderDriver *self, int r, int g, int b) {
    if (self->color_mode == COLOR_NONE) return;
    CliDriverCtx *ctx = (CliDriverCtx *)self->ctx;
    if (r == ctx->last_r && g == ctx->last_g && b == ctx->last_b) return;

    char seq[24];
    size_t pos;
    if (self->color_mode == COLOR_256) {
        int ri = (r * 5 + 127) / 255;
        int gi = (g * 5 + 127) / 255;
        int bi = (b * 5 + 127) / 255;
        int idx = 16 + 36 * ri + 6 * gi + bi;
        memcpy(seq, "\033[38;5;", 7);
        pos = 7;
        pos += fast_u8_to_ascii(seq + pos, idx);
        seq[pos++] = 'm';
    } else if (self->color_mode == COLOR_BASIC) {
        int code = rgb_to_ansi16_code(r, g, b);
        memcpy(seq, "\033[", 2);
        pos = 2;
        pos += fast_u8_to_ascii(seq + pos, code);
        seq[pos++] = 'm';
    } else {
        memcpy(seq, "\033[38;2;", 7);
        pos = 7;
        pos += fast_u8_to_ascii(seq + pos, r);
        seq[pos++] = ';';
        pos += fast_u8_to_ascii(seq + pos, g);
        seq[pos++] = ';';
        pos += fast_u8_to_ascii(seq + pos, b);
        seq[pos++] = 'm';
    }

    slice_append_bytes(ctx->sb, seq, pos);
    ctx->last_r = r;
    ctx->last_g = g;
    ctx->last_b = b;
}

static void cli_reset_color(RenderDriver *self) {
    if (self->color_mode == COLOR_NONE) return;
    CliDriverCtx *ctx = (CliDriverCtx *)self->ctx;
    if (ctx->last_r == -1 && ctx->last_g == -1 && ctx->last_b == -1) return;
    slice_append_bytes(ctx->sb, "\033[0m", 4);
    ctx->last_r = -1;
    ctx->last_g = -1;
    ctx->last_b = -1;
}

static void cli_put_char(RenderDriver *self, wchar_t c) {
    CliDriverCtx *ctx = (CliDriverCtx *)self->ctx;
    uint32_t cp = (uint32_t)c;
    if (cp < 0x80U) {
        char ch = (char)cp;
        slice_append_bytes(ctx->sb, &ch, 1);
        return;
    }

    if (ctx->utf8_fast && sizeof(wchar_t) >= 4 && cp <= 0x10FFFFU) {
        char mb[4];
        size_t n;
        if (cp < 0x800U) {
            mb[0] = (char)(0xC0U | (cp >> 6));
            mb[1] = (char)(0x80U | (cp & 0x3FU));
            n = 2;
        } else if (cp < 0x10000U) {
            if (cp >= 0xD800U && cp <= 0xDFFFU) {
                mb[0] = '?';
                n = 1;
            } else {
                mb[0] = (char)(0xE0U | (cp >> 12));
                mb[1] = (char)(0x80U | ((cp >> 6) & 0x3FU));
                mb[2] = (char)(0x80U | (cp & 0x3FU));
                n = 3;
            }
        } else {
            mb[0] = (char)(0xF0U | (cp >> 18));
            mb[1] = (char)(0x80U | ((cp >> 12) & 0x3FU));
            mb[2] = (char)(0x80U | ((cp >> 6) & 0x3FU));
            mb[3] = (char)(0x80U | (cp & 0x3FU));
            n = 4;
        }
        slice_append_bytes(ctx->sb, mb, n);
        return;
    }

    char mb[16];
    mbstate_t mbs;
    memset(&mbs, 0, sizeof(mbs));
    size_t n = wcrtomb(mb, c, &mbs);
    if (n == (size_t)-1 || n == 0) {
        mb[0] = '?';
        n = 1;
    }
    slice_append_bytes(ctx->sb, mb, n);
}

static void render_slice_range(RenderSlice *slice, const struct termprism_options *opts,
                               const TermprismContext *render_ctx,
                               const RevealEngine *reveal_eng,
                               const Content *content, int32_t phase,
                               int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed) {
    bool use_ansi = (opts->color_mode != COLOR_NONE);
    bool utf8_fast = termprism_utf8_fast_active();
    slice->out.len = 0;
    CliDriverCtx ctx = {&slice->out, -1, -1, -1, utf8_fast};
    RenderDriver driver = {cli_set_color, cli_reset_color, cli_put_char, &ctx, opts->color_mode};

    for (int y = slice->start_y; y < slice->end_y; y++) {
        wchar_t *line = content->lines[y];
        size_t line_len = content->line_lens[y];
        int32_t y_fixed = (int32_t)y << FIXED_SHIFT;

        size_t per_cell = use_ansi ? (utf8_fast ? 24U : 36U) : (utf8_fast ? 4U : 16U);
        if (!termprism_slice_ensure(&slice->out, line_len * per_cell + 16U)) return;

        if (use_ansi) {
            slice_append_bytes(&slice->out, "\r", 1);
        }
        if (reveal_eng && reveal_eng->effect != REVEAL_NONE) {
            reveal_render_line(reveal_eng, render_ctx, y, y_fixed, phase, opts->anim_mode,
                               cx_fixed, cy_fixed, max_dist_fixed, &driver);
        } else {
            termprism_ctx_render_line(render_ctx, line, line_len, y_fixed, phase, opts->anim_mode,
                                      cx_fixed, cy_fixed, max_dist_fixed, &driver);
        }
        if (use_ansi) {
            slice_append_bytes(&slice->out, "\033[K\n", 4);
        } else {
            slice_append_bytes(&slice->out, "\n", 1);
        }
    }
}

static void render_stream_slice_range(RenderSlice *slice, const struct termprism_options *opts,
                                      const TermprismContext *render_ctx,
                                      const Content *content, int line_base,
                                      int32_t base_phase, int32_t speed_fixed) {
    bool use_ansi = (opts->color_mode != COLOR_NONE);
    bool utf8_fast = termprism_utf8_fast_active();
    slice->out.len = 0;
    CliDriverCtx ctx = {&slice->out, -1, -1, -1, utf8_fast};
    RenderDriver driver = {cli_set_color, cli_reset_color, cli_put_char, &ctx, opts->color_mode};
    const int32_t cy_fixed = FIXED_ONE >> 1;

    for (int k = slice->start_y; k < slice->end_y; k++) {
        wchar_t *line = content->lines[k];
        size_t len = content->line_lens[k];
        int32_t y_fixed = (int32_t)(line_base + k) << FIXED_SHIFT;
        int32_t cx_fixed = ((int32_t)len << FIXED_SHIFT) >> 1;
        int32_t max_dist_fixed = termprism_fast_dist_fixed(cx_fixed, cy_fixed);
        int32_t phase_k = (int32_t)(((uint32_t)base_phase +
                                     (uint32_t)k * (uint32_t)speed_fixed) & 0x7FFFFFFFU);

        size_t per_cell = use_ansi ? (utf8_fast ? 24U : 36U) : (utf8_fast ? 4U : 16U);
        if (!termprism_slice_ensure(&slice->out, len * per_cell + 16U)) return;

        termprism_ctx_render_line(render_ctx, line, len, y_fixed, phase_k, opts->anim_mode,
                                  cx_fixed, cy_fixed, max_dist_fixed, &driver);
        slice_append_bytes(&slice->out, "\n", 1);
    }
}

#ifdef _WIN32
static DWORD WINAPI render_worker_proc(LPVOID raw_arg)
#else
static void *render_worker_proc(void *raw_arg)
#endif
{
    WorkerArg *arg = (WorkerArg *)raw_arg;
    RenderPool *pool = arg->pool;
    int idx = arg->slice_idx;
    uint64_t seen_gen = 0;

    for (;;) {
#ifdef _WIN32
        EnterCriticalSection(&pool->mu);
        while (!pool->shutdown && pool->job_gen == seen_gen) {
            SleepConditionVariableCS(&pool->work_cv, &pool->mu, INFINITE);
        }
        if (pool->shutdown) {
            LeaveCriticalSection(&pool->mu);
            break;
        }
        seen_gen = pool->job_gen;
        int active_slices = pool->active_slices;
        bool stream_mode = pool->stream_mode;
        const struct termprism_options *opts = pool->opts;
        const Content *content = pool->content;
        int line_base = pool->line_base;
        int32_t phase = pool->phase;
        int32_t speed_fixed = pool->speed_fixed;
        int32_t cx_fixed = pool->cx_fixed;
        int32_t cy_fixed = pool->cy_fixed;
        int32_t max_dist_fixed = pool->max_dist_fixed;
        const RevealEngine *reveal_eng = pool->reveal_eng;
        LeaveCriticalSection(&pool->mu);
#else
        pthread_mutex_lock(&pool->mu);
        while (!pool->shutdown && pool->job_gen == seen_gen) {
            pthread_cond_wait(&pool->work_cv, &pool->mu);
        }
        if (pool->shutdown) {
            pthread_mutex_unlock(&pool->mu);
            break;
        }
        seen_gen = pool->job_gen;
        int active_slices = pool->active_slices;
        bool stream_mode = pool->stream_mode;
        const struct termprism_options *opts = pool->opts;
        const Content *content = pool->content;
        int line_base = pool->line_base;
        int32_t phase = pool->phase;
        int32_t speed_fixed = pool->speed_fixed;
        int32_t cx_fixed = pool->cx_fixed;
        int32_t cy_fixed = pool->cy_fixed;
        int32_t max_dist_fixed = pool->max_dist_fixed;
        const RevealEngine *reveal_eng = pool->reveal_eng;
        pthread_mutex_unlock(&pool->mu);
#endif

        if (idx >= active_slices) {
            continue;
        }

        if (stream_mode) {
            render_stream_slice_range(&pool->slices[idx], opts, &pool->render_ctx, content, line_base, phase, speed_fixed);
        } else {
            render_slice_range(&pool->slices[idx], opts, &pool->render_ctx, reveal_eng, content, phase, cx_fixed, cy_fixed, max_dist_fixed);
        }

#ifdef _WIN32
        EnterCriticalSection(&pool->mu);
        pool->active_workers--;
        if (pool->active_workers == 0) {
            WakeConditionVariable(&pool->done_cv);
        }
        LeaveCriticalSection(&pool->mu);
#else
        pthread_mutex_lock(&pool->mu);
        pool->active_workers--;
        if (pool->active_workers == 0) {
            pthread_cond_signal(&pool->done_cv);
        }
        pthread_mutex_unlock(&pool->mu);
#endif
    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

int termprism_detect_cpu_threads(void) {
    int cpus = 1;
    const char *env_threads = getenv("TERMPRISM_THREADS");
    if (env_threads && *env_threads) {
        int64_t parsed = 0;
        if (termprism_str_to_int(env_threads, 1, AUTO_MAX_RENDER_THREADS, &parsed)) {
            cpus = (int)parsed;
        }
    } else {
#ifdef _WIN32
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        cpus = (int)si.dwNumberOfProcessors;
#elif defined(__APPLE__)
        int ncpu = 1;
        size_t len = sizeof(ncpu);
        if (sysctlbyname("hw.ncpu", &ncpu, &len, NULL, 0) == 0 && ncpu > 0) {
            cpus = ncpu;
        }
#elif defined(_SC_NPROCESSORS_ONLN)
        long n = sysconf(_SC_NPROCESSORS_ONLN);
        if (n > 0) cpus = (int)n;
#endif
    }

    if (cpus < 1) cpus = 1;
    if (cpus > AUTO_MAX_RENDER_THREADS) cpus = AUTO_MAX_RENDER_THREADS;
    return cpus;
}

int termprism_detect_worker_threads(const struct termprism_options *opts, int line_count) {
    if (opts && opts->thread_count > 0) {
        int forced = opts->thread_count;
        if (forced > MAX_RENDER_THREADS) forced = MAX_RENDER_THREADS;
        return forced;
    }

    if (line_count < MT_LINE_THRESHOLD) return 1;

    int cpus = termprism_detect_cpu_threads();
    int max_useful = line_count / MIN_LINES_PER_THREAD;
    if (max_useful < 1) max_useful = 1;
    return (cpus < max_useful) ? cpus : max_useful;
}

void termprism_destroy_render_pool(RenderPool *pool) {
    if (!pool) return;
    if (pool->sync_ready) {
#ifdef _WIN32
        if (pool->spawned_workers > 0) {
            EnterCriticalSection(&pool->mu);
            pool->shutdown = true;
            WakeAllConditionVariable(&pool->work_cv);
            LeaveCriticalSection(&pool->mu);
            WaitForMultipleObjects((DWORD)pool->spawned_workers, pool->threads, TRUE, INFINITE);
            for (int i = 0; i < pool->spawned_workers; i++) {
                CloseHandle(pool->threads[i]);
            }
        }
        DeleteCriticalSection(&pool->mu);
#else
        if (pool->spawned_workers > 0) {
            pthread_mutex_lock(&pool->mu);
            pool->shutdown = true;
            pthread_cond_broadcast(&pool->work_cv);
            pthread_mutex_unlock(&pool->mu);
            for (int i = 0; i < pool->spawned_workers; i++) {
                pthread_join(pool->threads[i], NULL);
            }
        }
        pthread_cond_destroy(&pool->work_cv);
        pthread_cond_destroy(&pool->done_cv);
        pthread_mutex_destroy(&pool->mu);
#endif
        pool->sync_ready = false;
        pool->spawned_workers = 0;
    }
    for (int i = 0; i < MAX_RENDER_THREADS; i++) {
        free(pool->slices[i].out.data);
        pool->slices[i].out.data = NULL;
    }
}

bool termprism_ensure_pool_workers(RenderPool *pool, WorkerArg args[MAX_RENDER_THREADS], int target_threads) {
    if (target_threads <= 1) return true;
    if (target_threads > MAX_RENDER_THREADS) target_threads = MAX_RENDER_THREADS;
    int needed_workers = target_threads - 1;
    if (pool->spawned_workers >= needed_workers) return true;

#ifdef _WIN32
    if (!pool->sync_ready) {
        InitializeCriticalSection(&pool->mu);
        InitializeConditionVariable(&pool->work_cv);
        InitializeConditionVariable(&pool->done_cv);
        pool->sync_ready = true;
    }
    for (int t = pool->spawned_workers + 1; t < target_threads; t++) {
        args[t].pool = pool;
        args[t].slice_idx = t;
        HANDLE h = CreateThread(NULL, 0, render_worker_proc, &args[t], 0, NULL);
        if (!h) {
            return (pool->spawned_workers > 0);
        }
        pool->threads[pool->spawned_workers++] = h;
    }
#else
    if (!pool->sync_ready) {
        if (pthread_mutex_init(&pool->mu, NULL) != 0) return false;
        if (pthread_cond_init(&pool->work_cv, NULL) != 0) {
            pthread_mutex_destroy(&pool->mu);
            return false;
        }
        if (pthread_cond_init(&pool->done_cv, NULL) != 0) {
            pthread_cond_destroy(&pool->work_cv);
            pthread_mutex_destroy(&pool->mu);
            return false;
        }
        pool->sync_ready = true;
    }
    for (int t = pool->spawned_workers + 1; t < target_threads; t++) {
        args[t].pool = pool;
        args[t].slice_idx = t;
        if (pthread_create(&pool->threads[pool->spawned_workers], NULL, render_worker_proc, &args[t]) != 0) {
            return (pool->spawned_workers > 0);
        }
        pool->spawned_workers++;
    }
#endif
    return true;
}

void termprism_dispatch_pool_slices(RenderPool *pool, int active_slices) {
    if (active_slices <= 1 || pool->spawned_workers <= 0) {
        if (pool->stream_mode) {
            render_stream_slice_range(&pool->slices[0], pool->opts, &pool->render_ctx, pool->content,
                                      pool->line_base, pool->phase, pool->speed_fixed);
        } else {
            render_slice_range(&pool->slices[0], pool->opts, &pool->render_ctx, pool->reveal_eng, pool->content,
                               pool->phase, pool->cx_fixed, pool->cy_fixed, pool->max_dist_fixed);
        }
        return;
    }

    int max_avail = pool->spawned_workers + 1;
    if (active_slices > max_avail) active_slices = max_avail;
    pool->active_slices = active_slices;

#ifdef _WIN32
    EnterCriticalSection(&pool->mu);
    pool->active_workers = active_slices - 1;
    pool->job_gen++;
    WakeAllConditionVariable(&pool->work_cv);
    LeaveCriticalSection(&pool->mu);

    if (pool->stream_mode) {
        render_stream_slice_range(&pool->slices[0], pool->opts, &pool->render_ctx, pool->content,
                                  pool->line_base, pool->phase, pool->speed_fixed);
    } else {
        render_slice_range(&pool->slices[0], pool->opts, &pool->render_ctx, pool->reveal_eng, pool->content,
                           pool->phase, pool->cx_fixed, pool->cy_fixed, pool->max_dist_fixed);
    }

    EnterCriticalSection(&pool->mu);
    while (pool->active_workers > 0) {
        SleepConditionVariableCS(&pool->done_cv, &pool->mu, INFINITE);
    }
    LeaveCriticalSection(&pool->mu);
#else
    pthread_mutex_lock(&pool->mu);
    pool->active_workers = active_slices - 1;
    pool->job_gen++;
    pthread_cond_broadcast(&pool->work_cv);
    pthread_mutex_unlock(&pool->mu);

    if (pool->stream_mode) {
        render_stream_slice_range(&pool->slices[0], pool->opts, &pool->render_ctx, pool->content,
                                  pool->line_base, pool->phase, pool->speed_fixed);
    } else {
        render_slice_range(&pool->slices[0], pool->opts, &pool->render_ctx, pool->reveal_eng, pool->content,
                           pool->phase, pool->cx_fixed, pool->cy_fixed, pool->max_dist_fixed);
    }

    pthread_mutex_lock(&pool->mu);
    while (pool->active_workers > 0) {
        pthread_cond_wait(&pool->done_cv, &pool->mu);
    }
    pthread_mutex_unlock(&pool->mu);
#endif
}

static bool pool_slices_have_oom(const RenderPool *pool, int active_slices) {
    for (int t = 0; t < active_slices; t++) {
        if (pool->slices[t].out.oom) return true;
    }
    return false;
}

#ifndef _WIN32
static bool flush_slices_writev(const RenderPool *pool, int active_slices,
                                const char *header, size_t header_len,
                                const char *footer, size_t footer_len) {
    struct iovec iov[MAX_RENDER_THREADS + 2];
    int iovcnt = 0;
    if (header_len > 0) {
        iov[iovcnt++] = (struct iovec){(void *)(uintptr_t)header, header_len};
    }
    for (int t = 0; t < active_slices; t++) {
        if (pool->slices[t].out.len > 0) {
            iov[iovcnt++] = (struct iovec){pool->slices[t].out.data, pool->slices[t].out.len};
        }
    }
    if (footer_len > 0) {
        iov[iovcnt++] = (struct iovec){(void *)(uintptr_t)footer, footer_len};
    }
    return (iovcnt == 0) || writev_all_fd(STDOUT_FILENO, iov, iovcnt);
}
#else
static bool flush_slices_win32(const RenderPool *pool, int active_slices,
                               const char *header, size_t header_len,
                               const char *footer, size_t footer_len) {
    if (header_len > 0 && !termprism_write_all_fd(STDOUT_FILENO, header, header_len)) return false;
    for (int t = 0; t < active_slices; t++) {
        if (pool->slices[t].out.len > 0 &&
            !termprism_write_all_fd(STDOUT_FILENO, pool->slices[t].out.data, pool->slices[t].out.len)) {
            return false;
        }
    }
    return (footer_len == 0) || termprism_write_all_fd(STDOUT_FILENO, footer, footer_len);
}
#endif

bool termprism_flush_pool_slices(const RenderPool *pool, int active_slices,
                                 const char *header, size_t header_len,
                                 const char *footer, size_t footer_len,
                                 int *err_code) {
    if (pool_slices_have_oom(pool, active_slices)) {
        *err_code = 6;
        return false;
    }
#ifndef _WIN32
    bool ok = flush_slices_writev(pool, active_slices, header, header_len, footer, footer_len);
#else
    bool ok = flush_slices_win32(pool, active_slices, header, header_len, footer, footer_len);
#endif
    if (!ok) {
        *err_code = 1;
        return false;
    }
    return true;
}
