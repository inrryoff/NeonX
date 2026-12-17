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

#ifndef RENDER_INTERNAL_H
#define RENDER_INTERNAL_H

#include "termprism.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#endif
#ifndef STDOUT_FILENO
#define STDOUT_FILENO 1
#endif
#else
#include <pthread.h>
#include <unistd.h>
#endif

#define AUTO_MAX_RENDER_THREADS 8
#define MT_LINE_THRESHOLD 64
#define MIN_LINES_PER_THREAD 32
#define STREAM_MT_LINE_THRESHOLD 48
#define STREAM_MT_CHAR_THRESHOLD 2048
#define STREAM_MIN_LINES_PER_THREAD 24

typedef struct {
    char *data;
    size_t len;
    size_t cap;
    bool oom;
} SliceBuf;

typedef struct {
    int start_y;
    int end_y;
    SliceBuf out;
#if defined(__GNUC__) || defined(__clang__)
} __attribute__((aligned(64))) RenderSlice;
#else
} RenderSlice;
#endif

typedef struct {
    int num_threads;
    int active_slices;
    bool stream_mode;
    RenderSlice slices[MAX_RENDER_THREADS];

    const struct termprism_options *opts;
    const Content *content;
    TermprismContext render_ctx;
    const RevealEngine *reveal_eng;
    int line_base;
    int32_t phase;
    int32_t speed_fixed;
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
    bool sync_ready;
    int spawned_workers;
} RenderPool;

typedef struct {
    RenderPool *pool;
    int slice_idx;
} WorkerArg;

typedef bool (*TermprismCommitLineFn)(Content *content, void *user_ctx);

typedef struct {
    Content *content;
    size_t pool_cap;
    size_t pool_used;
    size_t line_start;
    size_t cur_len;
    bool utf8_fast;
    mbstate_t mbs;
    TermprismCommitLineFn commit_line;
    void *commit_ctx;
    bool abort_stop;
    bool oom;
} TermprismDecodeState;

/* Shared render subsystem flags (render.c) */
bool termprism_tty_escapes_active(void);
void termprism_set_tty_escapes_active(bool active);
bool termprism_utf8_fast_active(void);
void termprism_set_utf8_fast_active(bool active);

/* Low-level I/O helpers (render_pool.c) */
bool termprism_write_all_fd(int fd, const char *buf, size_t len);

/* Input decoding & buffer pool helpers (input_loader.c) */
bool termprism_ensure_input_pool(Content *content_ptr, size_t *pool_cap, size_t pool_used, size_t extra);
bool termprism_detect_utf8_locale(void);
size_t termprism_decode_utf8_seq(const uint8_t *p, size_t avail, uint32_t *out_cp);
size_t termprism_decode_block(TermprismDecodeState *st, const uint8_t *buf, size_t len, bool carry_incomplete);

/* RenderPool & SliceBuf management (render_pool.c) */
bool termprism_slice_ensure(SliceBuf *sb, size_t extra);
int termprism_detect_cpu_threads(void);
int termprism_detect_worker_threads(const struct termprism_options *opts, int line_count);
bool termprism_ensure_pool_workers(RenderPool *pool, WorkerArg args[MAX_RENDER_THREADS], int target_threads);
void termprism_dispatch_pool_slices(RenderPool *pool, int active_slices);
bool termprism_flush_pool_slices(const RenderPool *pool, int active_slices,
                                 const char *header, size_t header_len,
                                 const char *footer, size_t footer_len,
                                 int *err_code);
void termprism_destroy_render_pool(RenderPool *pool);

#endif
