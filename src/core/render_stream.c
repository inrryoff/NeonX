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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <errno.h>

#ifndef _WIN32
#include <poll.h>
#endif

static bool ensure_stream_line_slots(Content *c, int *cap, int needed) {
    if (needed <= *cap) return true;
    int new_cap = (*cap > 0) ? *cap : 256;
    while (new_cap < needed) {
        if (new_cap > INT32_MAX / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }
    wchar_t **nl = realloc(c->lines, (size_t)new_cap * sizeof(wchar_t *));
    if (!nl) return false;
    c->lines = nl;
    size_t *nlen = realloc(c->line_lens, (size_t)new_cap * sizeof(size_t));
    if (!nlen) return false;
    c->line_lens = nlen;
    *cap = new_cap;
    return true;
}

typedef struct {
    int line_cap;
    size_t batch_chars;
    TermprismDecodeState *dec;
} StreamCommitCtx;

static bool stream_commit_line_cb(Content *batch, void *raw_ctx) {
    StreamCommitCtx *sctx = (StreamCommitCtx *)raw_ctx;
    if (!ensure_stream_line_slots(batch, &sctx->line_cap, batch->count + 1)) {
        return false;
    }
    sctx->batch_chars += sctx->dec->cur_len;
    return true;
}

static int select_stream_threads(const struct termprism_options *opts, int cpu_cap, int batch_lines, size_t batch_chars) {
    if (batch_lines <= 1) return 1;
    if (opts->thread_count > 0) {
        int forced = opts->thread_count;
        if (forced > MAX_RENDER_THREADS) forced = MAX_RENDER_THREADS;
        return (batch_lines < forced) ? batch_lines : forced;
    }
    if (cpu_cap <= 1) return 1;
    if (batch_lines < STREAM_MT_LINE_THRESHOLD || batch_chars < STREAM_MT_CHAR_THRESHOLD) {
        return 1;
    }
    int by_lines = batch_lines / STREAM_MIN_LINES_PER_THREAD;
    int by_chars = (int)(batch_chars / 256U);
    int useful = (by_lines < by_chars) ? by_lines : by_chars;
    if (useful < 1) useful = 1;
    if (useful > cpu_cap) useful = cpu_cap;
    if (useful > batch_lines) useful = batch_lines;
    return useful;
}

static int process_stream_batch(RenderPool *pool, WorkerArg args[MAX_RENDER_THREADS],
                                const struct termprism_options *opts, const Content *batch,
                                int cpu_cap, int *line_count, int32_t *phase, size_t batch_chars) {
    if (batch->count <= 0) return 0;

    int active = select_stream_threads(opts, cpu_cap, batch->count, batch_chars);
    if (active > 1 && pool->spawned_workers < active - 1) {
        (void)termprism_ensure_pool_workers(pool, args, active);
    }
    if (active > pool->spawned_workers + 1) {
        active = pool->spawned_workers + 1;
    }
    if (active > batch->count) active = batch->count;
    if (active < 1) active = 1;

    int base_rows = batch->count / active;
    int extra_rows = batch->count % active;
    int cur_y = 0;
    for (int t = 0; t < active; t++) {
        int rows = base_rows + (t < extra_rows ? 1 : 0);
        pool->slices[t].start_y = cur_y;
        pool->slices[t].end_y = cur_y + rows;
        cur_y += rows;
        size_t est = (size_t)rows * 192U + 512U;
        if (!termprism_slice_ensure(&pool->slices[t].out, est)) return 6;
    }

    pool->num_threads = active;
    pool->content = batch;
    pool->line_base = *line_count;
    pool->phase = *phase;
    pool->speed_fixed = opts->speed_fixed;

    termprism_dispatch_pool_slices(pool, active);

    int err_code = 0;
    if (!termprism_flush_pool_slices(pool, active, NULL, 0, NULL, 0, &err_code)) {
        return err_code;
    }

    *phase = (int32_t)(((uint32_t)(*phase) +
                        (uint32_t)batch->count * (uint32_t)opts->speed_fixed) & 0x7FFFFFFFU);
    *line_count += batch->count;
    return 0;
}

int run_stream_mode(const struct termprism_options *opts, Content *content_ptr) {
    bool use_ansi = (opts->color_mode != COLOR_NONE);
    termprism_set_tty_escapes_active(use_ansi);
    bool utf8_fast = termprism_detect_utf8_locale();
    termprism_set_utf8_fast_active(utf8_fast);

    if (use_ansi) {
        if (!termprism_write_all_fd(STDOUT_FILENO, "\033[?7l\033[?25l", 11)) return 1;
    }

    int cpu_cap = termprism_detect_cpu_threads();
    RenderPool pool;
    memset(&pool, 0, sizeof(pool));
    pool.stream_mode = true;
    pool.opts = opts;
    pool.render_ctx = *termprism_default_context();
    WorkerArg args[MAX_RENDER_THREADS];

    int line_count = 0;
    int32_t phase = opts->phase_fixed;
    int exit_status = 0;

    if (content_ptr->count > 0) {
        size_t pre_chars = 0;
        for (int i = 0; i < content_ptr->count; i++) {
            pre_chars += content_ptr->line_lens[i];
        }
        exit_status = process_stream_batch(&pool, args, opts, content_ptr, cpu_cap, &line_count, &phase, pre_chars);
        content_ptr->count = 0;
        if (exit_status != 0) {
            termprism_destroy_render_pool(&pool);
            return exit_status;
        }
    }

    size_t raw_cap = 65536;
    if (content_ptr->pending_len > raw_cap) {
        raw_cap = content_ptr->pending_len;
    }
    const size_t raw_pad = 16;
    uint8_t *raw = malloc(raw_cap + raw_pad);
    if (!raw) {
        termprism_destroy_render_pool(&pool);
        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
        return 6;
    }

    Content batch = {0};
    int batch_line_cap = 1024;
    batch.lines = malloc((size_t)batch_line_cap * sizeof(wchar_t *));
    batch.line_lens = malloc((size_t)batch_line_cap * sizeof(size_t));
    size_t batch_pool_cap = 65536;
    batch.pool = malloc(batch_pool_cap * sizeof(wchar_t));
    if (!batch.lines || !batch.line_lens || !batch.pool) {
        free(raw);
        free(batch.lines);
        free(batch.line_lens);
        free(batch.pool);
        termprism_destroy_render_pool(&pool);
        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
        return 6;
    }

    TermprismDecodeState dec;
    memset(&dec, 0, sizeof(dec));
    StreamCommitCtx sctx = {batch_line_cap, 0, &dec};
    dec.content = &batch;
    dec.pool_cap = batch_pool_cap;
    dec.utf8_fast = utf8_fast;
    dec.commit_line = stream_commit_line_cb;
    dec.commit_ctx = &sctx;

    size_t carry = 0;
    if (content_ptr->pending_bytes && content_ptr->pending_len > 0) {
        memcpy(raw, content_ptr->pending_bytes, content_ptr->pending_len);
        carry = content_ptr->pending_len;
        free(content_ptr->pending_bytes);
        content_ptr->pending_bytes = NULL;
        content_ptr->pending_len = 0;
    }
    bool eof = false;

    while (!eof) {
        size_t bytes_read = 0;
        bool skip_read = (carry >= raw_cap) || (carry > 0 && memchr(raw, '\n', carry) != NULL);
        while (!skip_read && carry + bytes_read < raw_cap) {
#ifdef _WIN32
            int n = _read(_fileno(stdin), raw + carry + bytes_read,
                          (unsigned int)(raw_cap - (carry + bytes_read)));
#else
            ssize_t n = read(STDIN_FILENO, raw + carry + bytes_read,
                             raw_cap - (carry + bytes_read));
#endif
            if (n < 0) {
                if (errno == EINTR) continue;
                exit_status = 1;
                eof = true;
                break;
            }
            if (n == 0) {
                eof = true;
                break;
            }
            bytes_read += (size_t)n;
#ifndef _WIN32
            if (carry + bytes_read >= raw_cap) break;
            struct pollfd pfd = {STDIN_FILENO, POLLIN, 0};
            if (poll(&pfd, 1, 0) <= 0 || !(pfd.revents & POLLIN)) {
                break;
            }
#else
            break;
#endif
        }

        if (exit_status != 0) break;

        size_t total = carry + bytes_read;
        carry = 0;
        size_t decode_end = total;
        bool has_trailing_partial = false;
        if (!eof) {
            size_t i = total;
            while (i > 0 && raw[i - 1] != '\n') {
                i--;
            }
            if (i > 0) {
                decode_end = i;
            } else if (total < raw_cap) {
                carry = total;
                continue;
            } else {
                has_trailing_partial = true;
            }
        }

        sctx.batch_chars = 0;
        batch.count = 0;
        dec.pool_used = 0;
        dec.line_start = 0;
        dec.cur_len = 0;

        size_t pos = termprism_decode_block(&dec, raw, decode_end, has_trailing_partial);
        if (dec.oom) {
            exit_status = 6;
            break;
        }

        if (dec.cur_len > 0) {
            if (!termprism_ensure_input_pool(&batch, &dec.pool_cap, dec.pool_used, 1) ||
                !ensure_stream_line_slots(&batch, &sctx.line_cap, batch.count + 1)) {
                exit_status = 6;
                break;
            }
            batch.pool[dec.pool_used++] = L'\0';
            batch.line_lens[batch.count] = dec.cur_len;
            batch.lines[batch.count++] = (wchar_t *)(uintptr_t)dec.line_start;
            sctx.batch_chars += dec.cur_len;
            dec.line_start = dec.pool_used;
            dec.cur_len = 0;
        }

        if (pos < total) {
            carry = total - pos;
            memmove(raw, raw + pos, carry);
        }

        if (batch.count > 0) {
            for (int i = 0; i < batch.count; i++) {
                batch.lines[i] = batch.pool + (uintptr_t)batch.lines[i];
            }
            exit_status = process_stream_batch(&pool, args, opts, &batch, cpu_cap, &line_count, &phase, sctx.batch_chars);
            if (exit_status != 0) break;
        }
    }

    free(raw);
    free(batch.lines);
    free(batch.line_lens);
    free(batch.pool);
    termprism_destroy_render_pool(&pool);
    return exit_status;
}
