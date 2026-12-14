/*
 * NeonX — Terminal Shader Engine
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

#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE

#include "neonx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#include <stdbool.h>
#include <errno.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#ifndef STDOUT_FILENO
#define STDOUT_FILENO 1
#endif
#define write _write
#define WRITE_SIZE unsigned int
#else
#include <unistd.h>
#include <pthread.h>
#include <sys/uio.h>
#define WRITE_SIZE size_t
#endif

#define MAX_RENDER_THREADS 8
#define MT_LINE_THRESHOLD 16
#define MIN_LINES_PER_THREAD 8

extern int g_max_lines_limit;
static bool g_tty_escapes_active = true;

static uint64_t get_time_us(void) {
#ifdef _WIN32
    LARGE_INTEGER freq;
    LARGE_INTEGER now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    return (uint64_t)((now.QuadPart * 1000000LL) / freq.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000ULL;
#endif
}

static bool write_all_fd(int fd, const char *buf, size_t len) {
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

void cleanup_and_exit(Content *content_ptr, int exit_code) {
    if (g_tty_escapes_active) {
        (void)write_all_fd(STDOUT_FILENO, "\033[?7h\033[?25h\033[0m\n", 16);
    }
    free_content(content_ptr);
    exit(exit_code);
}

static void sanitize_ansi_escapes_w(wchar_t *buf) {
    if (!buf) return;
    size_t len = wcslen(buf);
    for (size_t i = 0; i < len; i++) {
        if (buf[i] == 0x1B) buf[i] = L'?';
    }
}

void load_input_data(struct neonx_options *opts, Content *content_ptr) {
    g_tty_escapes_active = (opts->color_mode != COLOR_NONE);

#ifdef _WIN32
    if (_isatty(_fileno(stdin))) {
#else
    if (isatty(fileno(stdin))) {
#endif
        fprintf(stderr, "%s", MSG(MSG_ERR_NO_DATA));
        cleanup_and_exit(content_ptr, 1);
    }

    if (!opts->stream_mode) {
        if (!content_ptr->lines || !content_ptr->line_lens) {
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            cleanup_and_exit(content_ptr, 6);
        }
    }
    if (opts->stream_mode) return;

    wchar_t buf[MAX_LINE_LEN];
    content_ptr->count = 0;
    content_ptr->max_line_len = 0;

    size_t pool_cap = 131072;
    content_ptr->pool = malloc(pool_cap * sizeof(wchar_t));
    if (!content_ptr->pool) {
        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
        cleanup_and_exit(content_ptr, 6);
    }
    size_t pool_used = 0;

    while (fgetws(buf, MAX_LINE_LEN, stdin)) {
        if (content_ptr->count >= (g_max_lines_limit - 1)) {
            fprintf(stderr, "%s", MSG(MSG_ERR_FILE_TOO_LARGE));
            sleep_us(1000000);
            opts->stream_mode = true;
            break;
        }

        size_t len = wcsnlen(buf, MAX_LINE_LEN);
        if (len > 0 && buf[len - 1] == L'\n') {
            buf[len - 1] = L'\0';
            len--;
        }

        if ((int)len > content_ptr->max_line_len) {
            content_ptr->max_line_len = (int)len;
        }

        sanitize_ansi_escapes_w(buf);

        if (pool_used + len + 1 > pool_cap) {
            size_t new_cap = pool_cap * 2;
            if (new_cap < pool_used + len + 1) new_cap = pool_used + len + 1;
            wchar_t *new_pool = realloc(content_ptr->pool, new_cap * sizeof(wchar_t));
            if (!new_pool) {
                fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                cleanup_and_exit(content_ptr, 6);
            }
            if (new_pool != content_ptr->pool) {
                for (int i = 0; i < content_ptr->count; i++) {
                    content_ptr->lines[i] = new_pool + (content_ptr->lines[i] - content_ptr->pool);
                }
                content_ptr->pool = new_pool;
            }
            pool_cap = new_cap;
        }

        wchar_t *target = content_ptr->pool + pool_used;
        memcpy(target, buf, (len + 1) * sizeof(wchar_t));

        content_ptr->line_lens[content_ptr->count] = len;
        content_ptr->lines[content_ptr->count++] = target;
        pool_used += (len + 1);
    }

    if (content_ptr->count == 0 && !opts->stream_mode) {
        fprintf(stderr, "%s", MSG(MSG_ERR_NO_DATA));
        cleanup_and_exit(content_ptr, 0);
    }
}

/* ==================== Dynamic Slice Buffer & Fast Emitter ==================== */

typedef struct {
    char *data;
    size_t len;
    size_t cap;
    bool oom;
} SliceBuf;

static bool slice_ensure(SliceBuf *sb, size_t extra) {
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
    if (n == 0 || !slice_ensure(sb, n)) return;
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
} CliDriverCtx;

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
    if (c >= 0 && (uint32_t)c < 0x80U) {
        char ch = (char)c;
        slice_append_bytes(ctx->sb, &ch, 1);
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

static void render_line_to_slice(wchar_t *line, size_t line_len, int32_t y_fixed, int32_t phase,
                                 const struct neonx_options *opts, int32_t cx_fixed,
                                 int32_t cy_fixed, int32_t max_dist_fixed, CliDriverCtx *ctx) {
    RenderDriver driver = {cli_set_color, cli_reset_color, cli_put_char, ctx, opts->color_mode};
    neonx_render_line(line, line_len, y_fixed, phase, opts->anim_mode, cx_fixed, cy_fixed, max_dist_fixed, &driver);
}

int run_stream_mode(struct neonx_options *opts, Content *content_ptr) {
    int line_count = content_ptr->count;
    bool use_ansi = (opts->color_mode != COLOR_NONE);
    g_tty_escapes_active = use_ansi;

    if (use_ansi) {
        if (!write_all_fd(STDOUT_FILENO, "\033[?7l\033[?25l", 11)) return 1;
    }

    int exit_status = 0;
    int32_t phase = opts->phase_fixed;
    SliceBuf line_sb = {NULL, 0, 0, false};
    if (!slice_ensure(&line_sb, 8192)) return 6;

    for (int i = 0; i < line_count; i++) {
        wchar_t *line_buf = content_ptr->lines[i];
        size_t len = content_ptr->line_lens[i];
        int32_t y_fixed = (int32_t)i << FIXED_SHIFT;
        int32_t cy_fixed = FIXED_ONE >> 1;
        int32_t cx_fixed = ((int32_t)len << FIXED_SHIFT) >> 1;
        int32_t max_dist_fixed = neonx_fast_dist_fixed(cx_fixed, cy_fixed);

        line_sb.len = 0;
        CliDriverCtx ctx = {&line_sb, -1, -1, -1};
        render_line_to_slice(line_buf, len, y_fixed, phase, opts, cx_fixed, cy_fixed, max_dist_fixed, &ctx);
        slice_append_bytes(&line_sb, "\n", 1);

        if (line_sb.oom || !write_all_fd(STDOUT_FILENO, line_sb.data, line_sb.len)) {
            free(line_sb.data);
            return line_sb.oom ? 6 : 1;
        }
        phase = (int32_t)(((uint32_t)phase + (uint32_t)opts->speed_fixed) & 0x7FFFFFFFU);
    }
    content_ptr->count = 0;

    wchar_t buf[MAX_LINE_LEN];
    while (fgetws(buf, MAX_LINE_LEN, stdin)) {
        size_t len = wcsnlen(buf, MAX_LINE_LEN);
        if (len > 0 && buf[len - 1] == L'\n') {
            buf[len - 1] = L'\0';
            len--;
        }
        sanitize_ansi_escapes_w(buf);
        int32_t y_fixed = (int32_t)line_count << FIXED_SHIFT;
        int32_t cy_fixed = FIXED_ONE >> 1;
        int32_t cx_fixed = ((int32_t)len << FIXED_SHIFT) >> 1;
        int32_t max_dist_fixed = neonx_fast_dist_fixed(cx_fixed, cy_fixed);

        line_sb.len = 0;
        CliDriverCtx ctx = {&line_sb, -1, -1, -1};
        render_line_to_slice(buf, len, y_fixed, phase, opts, cx_fixed, cy_fixed, max_dist_fixed, &ctx);
        slice_append_bytes(&line_sb, "\n", 1);

        if (line_sb.oom || !write_all_fd(STDOUT_FILENO, line_sb.data, line_sb.len)) {
            exit_status = line_sb.oom ? 6 : 1;
            break;
        }
        phase = (int32_t)(((uint32_t)phase + (uint32_t)opts->speed_fixed) & 0x7FFFFFFFU);
        line_count++;
        if (ferror(stdin)) {
            exit_status = 1;
            break;
        }
    }

    free(line_sb.data);
    return exit_status;
}

/* ==================== Multithreaded Frame Slice Pool ==================== */

typedef struct {
    int start_y;
    int end_y;
    SliceBuf out;
} RenderSlice;

typedef struct {
    int num_threads;
    RenderSlice slices[MAX_RENDER_THREADS];

    const struct neonx_options *opts;
    const Content *content;
    int32_t phase;
    int32_t cx_fixed;
    int32_t cy_fixed;
    int32_t max_dist_fixed;

    uint64_t job_gen;
    int active_workers;
    bool shutdown;

#ifdef _WIN32
    CRITICAL_SECTION mu;
    CONDITION_VARIABLE work_cv;
    CONDITION_VARIABLE done_cv;
    HANDLE threads[MAX_RENDER_THREADS];
#else
    pthread_mutex_t mu;
    pthread_cond_t work_cv;
    pthread_cond_t done_cv;
    pthread_t threads[MAX_RENDER_THREADS];
#endif
    int spawned_workers;
} RenderPool;

typedef struct {
    RenderPool *pool;
    int slice_idx;
} WorkerArg;

static void render_slice_range(RenderSlice *slice, const struct neonx_options *opts,
                               const Content *content, int32_t phase,
                               int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed) {
    bool use_ansi = (opts->color_mode != COLOR_NONE);
    slice->out.len = 0;
    CliDriverCtx ctx = {&slice->out, -1, -1, -1};
    RenderDriver driver = {cli_set_color, cli_reset_color, cli_put_char, &ctx, opts->color_mode};

    for (int y = slice->start_y; y < slice->end_y; y++) {
        wchar_t *line = content->lines[y];
        size_t line_len = content->line_lens[y];
        int32_t y_fixed = (int32_t)y << FIXED_SHIFT;

        if (use_ansi) {
            slice_append_bytes(&slice->out, "\r", 1);
        }
        neonx_render_line(line, line_len, y_fixed, phase, opts->anim_mode,
                          cx_fixed, cy_fixed, max_dist_fixed, &driver);
        if (use_ansi) {
            slice_append_bytes(&slice->out, "\033[K\n", 4);
        } else {
            slice_append_bytes(&slice->out, "\n", 1);
        }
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
        const struct neonx_options *opts = pool->opts;
        const Content *content = pool->content;
        int32_t phase = pool->phase;
        int32_t cx_fixed = pool->cx_fixed;
        int32_t cy_fixed = pool->cy_fixed;
        int32_t max_dist_fixed = pool->max_dist_fixed;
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
        const struct neonx_options *opts = pool->opts;
        const Content *content = pool->content;
        int32_t phase = pool->phase;
        int32_t cx_fixed = pool->cx_fixed;
        int32_t cy_fixed = pool->cy_fixed;
        int32_t max_dist_fixed = pool->max_dist_fixed;
        pthread_mutex_unlock(&pool->mu);
#endif

        render_slice_range(&pool->slices[idx], opts, content, phase, cx_fixed, cy_fixed, max_dist_fixed);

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

static int detect_worker_threads(int line_count) {
    if (line_count < MT_LINE_THRESHOLD) return 1;

    int cpus = 1;
    const char *env_threads = getenv("NEONX_THREADS");
    if (env_threads && *env_threads) {
        int64_t parsed = 0;
        if (neonx_str_to_int(env_threads, 1, MAX_RENDER_THREADS, &parsed)) {
            cpus = (int)parsed;
        }
    } else {
#ifdef _WIN32
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        cpus = (int)si.dwNumberOfProcessors;
#else
        long n = sysconf(_SC_NPROCESSORS_ONLN);
        if (n > 0) cpus = (int)n;
#endif
    }

    if (cpus < 1) cpus = 1;
    if (cpus > MAX_RENDER_THREADS) cpus = MAX_RENDER_THREADS;
    int max_useful = line_count / MIN_LINES_PER_THREAD;
    if (max_useful < 1) max_useful = 1;
    return (cpus < max_useful) ? cpus : max_useful;
}

static void destroy_render_pool(RenderPool *pool) {
    if (!pool) return;
    if (pool->spawned_workers > 0) {
#ifdef _WIN32
        EnterCriticalSection(&pool->mu);
        pool->shutdown = true;
        WakeAllConditionVariable(&pool->work_cv);
        LeaveCriticalSection(&pool->mu);
        WaitForMultipleObjects((DWORD)pool->spawned_workers, pool->threads, TRUE, INFINITE);
        for (int i = 0; i < pool->spawned_workers; i++) {
            CloseHandle(pool->threads[i]);
        }
        DeleteCriticalSection(&pool->mu);
#else
        pthread_mutex_lock(&pool->mu);
        pool->shutdown = true;
        pthread_cond_broadcast(&pool->work_cv);
        pthread_mutex_unlock(&pool->mu);
        for (int i = 0; i < pool->spawned_workers; i++) {
            pthread_join(pool->threads[i], NULL);
        }
        pthread_cond_destroy(&pool->work_cv);
        pthread_cond_destroy(&pool->done_cv);
        pthread_mutex_destroy(&pool->mu);
#endif
    }
    for (int i = 0; i < pool->num_threads; i++) {
        free(pool->slices[i].out.data);
        pool->slices[i].out.data = NULL;
    }
}

int run_buffered_mode(struct neonx_options *opts, Content *content_ptr) {
    if (content_ptr->count <= 0) return 0;

    int max_w = 0;
    for (int i = 0; i < content_ptr->count; i++) {
        if (!content_ptr->lines[i]) continue;
        int l = (int)content_ptr->line_lens[i];
        if (l > max_w) max_w = l;
    }
    if (opts->fixed_width > 0) max_w = opts->fixed_width;
    content_ptr->max_line_len = max_w;

    bool use_ansi = (opts->color_mode != COLOR_NONE);
    g_tty_escapes_active = use_ansi;

    if (use_ansi) {
        if (!write_all_fd(STDOUT_FILENO, "\033[?25l\033[?7l", 11)) {
            return 1;
        }
    }

    int num_threads = detect_worker_threads(content_ptr->count);
    RenderPool pool;
    memset(&pool, 0, sizeof(pool));
    pool.num_threads = num_threads;
    pool.opts = opts;
    pool.content = content_ptr;
    pool.cx_fixed = ((int32_t)max_w << FIXED_SHIFT) >> 1;
    pool.cy_fixed = ((int32_t)content_ptr->count << FIXED_SHIFT) >> 1;
    pool.max_dist_fixed = neonx_fast_dist_fixed(pool.cx_fixed, pool.cy_fixed);

    int base_rows = content_ptr->count / num_threads;
    int extra_rows = content_ptr->count % num_threads;
    int cur_y = 0;
    for (int t = 0; t < num_threads; t++) {
        int rows = base_rows + (t < extra_rows ? 1 : 0);
        pool.slices[t].start_y = cur_y;
        pool.slices[t].end_y = cur_y + rows;
        cur_y += rows;

        size_t est_bytes = (size_t)(max_w + 1) * (size_t)rows * 28U + 512U;
        if (!slice_ensure(&pool.slices[t].out, est_bytes)) {
            destroy_render_pool(&pool);
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            return 6;
        }
    }

    WorkerArg args[MAX_RENDER_THREADS];
    if (num_threads > 1) {
#ifdef _WIN32
        InitializeCriticalSection(&pool.mu);
        InitializeConditionVariable(&pool.work_cv);
        InitializeConditionVariable(&pool.done_cv);
        for (int t = 1; t < num_threads; t++) {
            args[t].pool = &pool;
            args[t].slice_idx = t;
            HANDLE h = CreateThread(NULL, 0, render_worker_proc, &args[t], 0, NULL);
            if (!h) {
                destroy_render_pool(&pool);
                num_threads = 1;
                pool.num_threads = 1;
                pool.slices[0].start_y = 0;
                pool.slices[0].end_y = content_ptr->count;
                break;
            }
            pool.threads[pool.spawned_workers++] = h;
        }
#else
        if (pthread_mutex_init(&pool.mu, NULL) != 0 ||
            pthread_cond_init(&pool.work_cv, NULL) != 0 ||
            pthread_cond_init(&pool.done_cv, NULL) != 0) {
            num_threads = 1;
            pool.num_threads = 1;
            pool.slices[0].start_y = 0;
            pool.slices[0].end_y = content_ptr->count;
        } else {
            for (int t = 1; t < num_threads; t++) {
                args[t].pool = &pool;
                args[t].slice_idx = t;
                if (pthread_create(&pool.threads[pool.spawned_workers], NULL, render_worker_proc, &args[t]) != 0) {
                    destroy_render_pool(&pool);
                    num_threads = 1;
                    pool.num_threads = 1;
                    pool.slices[0].start_y = 0;
                    pool.slices[0].end_y = content_ptr->count;
                    break;
                }
                pool.spawned_workers++;
            }
        }
#endif
    }

    int32_t phase = opts->phase_fixed;
    bool first_frame = true;
    uint64_t start_time_us = get_time_us();
    int exit_code = 0;

    while (1) {
        if (opts->duration_us > 0) {
            uint64_t now_us = get_time_us();
            if (now_us - start_time_us >= opts->duration_us) break;
        }

        char header[64];
        size_t header_len = 0;
        if (use_ansi) {
            memcpy(header, "\033[?2026h", 8);
            header_len = 8;
            if (!first_frame) {
                int n;
                if (content_ptr->count > 100) {
                    memcpy(header + header_len, "\033[H", 3);
                    n = 3;
                } else {
                    n = snprintf(header + header_len, sizeof(header) - header_len, "\033[%dA", content_ptr->count);
                }
                if (n > 0) header_len += (size_t)n;
            }
        }
        first_frame = false;

        if (pool.num_threads > 1 && pool.spawned_workers > 0) {
#ifdef _WIN32
            EnterCriticalSection(&pool.mu);
            pool.phase = phase;
            pool.active_workers = pool.spawned_workers;
            pool.job_gen++;
            WakeAllConditionVariable(&pool.work_cv);
            LeaveCriticalSection(&pool.mu);

            render_slice_range(&pool.slices[0], opts, content_ptr, phase,
                               pool.cx_fixed, pool.cy_fixed, pool.max_dist_fixed);

            EnterCriticalSection(&pool.mu);
            while (pool.active_workers > 0) {
                SleepConditionVariableCS(&pool.done_cv, &pool.mu, INFINITE);
            }
            LeaveCriticalSection(&pool.mu);
#else
            pthread_mutex_lock(&pool.mu);
            pool.phase = phase;
            pool.active_workers = pool.spawned_workers;
            pool.job_gen++;
            pthread_cond_broadcast(&pool.work_cv);
            pthread_mutex_unlock(&pool.mu);

            render_slice_range(&pool.slices[0], opts, content_ptr, phase,
                               pool.cx_fixed, pool.cy_fixed, pool.max_dist_fixed);

            pthread_mutex_lock(&pool.mu);
            while (pool.active_workers > 0) {
                pthread_cond_wait(&pool.done_cv, &pool.mu);
            }
            pthread_mutex_unlock(&pool.mu);
#endif
        } else {
            render_slice_range(&pool.slices[0], opts, content_ptr, phase,
                               pool.cx_fixed, pool.cy_fixed, pool.max_dist_fixed);
        }

        for (int t = 0; t < pool.num_threads; t++) {
            if (pool.slices[t].out.oom) {
                destroy_render_pool(&pool);
                fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                return 6;
            }
        }

        static const char footer[] = "\033[?2026l";
        size_t footer_len = use_ansi ? 8U : 0U;

#ifndef _WIN32
        struct iovec iov[MAX_RENDER_THREADS + 2];
        int iovcnt = 0;
        if (header_len > 0) {
            iov[iovcnt].iov_base = header;
            iov[iovcnt].iov_len = header_len;
            iovcnt++;
        }
        for (int t = 0; t < pool.num_threads; t++) {
            if (pool.slices[t].out.len > 0) {
                iov[iovcnt].iov_base = pool.slices[t].out.data;
                iov[iovcnt].iov_len = pool.slices[t].out.len;
                iovcnt++;
            }
        }
        if (footer_len > 0) {
            iov[iovcnt].iov_base = (void *)(uintptr_t)footer;
            iov[iovcnt].iov_len = footer_len;
            iovcnt++;
        }
        if (iovcnt > 0 && !writev_all_fd(STDOUT_FILENO, iov, iovcnt)) {
            exit_code = 1;
            break;
        }
#else
        if (header_len > 0 && !write_all_fd(STDOUT_FILENO, header, header_len)) {
            exit_code = 1;
            break;
        }
        for (int t = 0; t < pool.num_threads; t++) {
            if (pool.slices[t].out.len > 0 &&
                !write_all_fd(STDOUT_FILENO, pool.slices[t].out.data, pool.slices[t].out.len)) {
                exit_code = 1;
                break;
            }
        }
        if (exit_code != 0) break;
        if (footer_len > 0 && !write_all_fd(STDOUT_FILENO, footer, footer_len)) {
            exit_code = 1;
            break;
        }
#endif

        if (opts->static_mode) break;
        phase = (int32_t)(((uint32_t)phase + (uint32_t)opts->speed_fixed) & 0x7FFFFFFFU);
        sleep_us(opts->frame_time_us);
    }

    destroy_render_pool(&pool);
    return exit_code;
}

