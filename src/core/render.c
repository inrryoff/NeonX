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
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static volatile sig_atomic_t g_tty_escapes_active = 0;
static bool g_utf8_fast = false;

bool termprism_tty_escapes_active(void) { return g_tty_escapes_active != 0; }
void termprism_set_tty_escapes_active(bool active) { g_tty_escapes_active = active ? 1 : 0; }
bool termprism_utf8_fast_active(void) { return g_utf8_fast; }
void termprism_set_utf8_fast_active(bool active) { g_utf8_fast = active; }

static uint64_t get_time_us(void) {
#ifdef _WIN32
    LARGE_INTEGER freq;
    LARGE_INTEGER now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    uint64_t q = (uint64_t)now.QuadPart;
    uint64_t f = (uint64_t)(freq.QuadPart > 0 ? freq.QuadPart : 1);
    return (q / f) * (uint64_t)1000000U + ((q % f) * (uint64_t)1000000U) / f;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * (uint64_t)1000000U + (uint64_t)ts.tv_nsec / (uint64_t)1000U;
#endif
}

void cleanup_and_exit(Content *content_ptr, int exit_code) {
    if (g_tty_escapes_active != 0) {
        g_tty_escapes_active = 0;
        (void)termprism_write_all_fd(STDOUT_FILENO, "\033[?7h\033[?25h\033[0m\n", 16);
    }
    free_content(content_ptr);
    exit(exit_code);
}

static int compute_content_width(const struct termprism_options *opts, Content *content_ptr) {
    int max_w = 0;
    for (int i = 0; i < content_ptr->count; i++) {
        if (!content_ptr->lines[i]) continue;
        int l = (int)content_ptr->line_lens[i];
        if (l > max_w) max_w = l;
    }
    if (opts->fixed_width > 0) max_w = opts->fixed_width;
    content_ptr->max_line_len = max_w;
    return max_w;
}

static int setup_buffered_pool(RenderPool *pool, const struct termprism_options *opts,
                               Content *content_ptr, int max_w, WorkerArg *args) {
    int num_threads = termprism_detect_worker_threads(opts, content_ptr->count);
    int active_slices = (content_ptr->count < num_threads) ? content_ptr->count : num_threads;
    if (active_slices < 1) active_slices = 1;

    memset(pool, 0, sizeof(*pool));
    pool->stream_mode = false;
    pool->num_threads = active_slices;
    pool->active_slices = active_slices;
    pool->opts = opts;
    pool->render_ctx = *termprism_default_context();
    pool->content = content_ptr;
    pool->cx_fixed = ((int32_t)max_w << FIXED_SHIFT) >> 1;
    pool->cy_fixed = ((int32_t)content_ptr->count << FIXED_SHIFT) >> 1;
    pool->max_dist_fixed = termprism_fast_dist_fixed(pool->cx_fixed, pool->cy_fixed);

    int base_rows = content_ptr->count / active_slices;
    int extra_rows = content_ptr->count % active_slices;
    int cur_y = 0;
    for (int t = 0; t < active_slices; t++) {
        int rows = base_rows + (t < extra_rows ? 1 : 0);
        pool->slices[t].start_y = cur_y;
        pool->slices[t].end_y = cur_y + rows;
        cur_y += rows;
        size_t est_bytes = (size_t)(max_w + 1) * (size_t)rows * 28U + 512U;
        if (!termprism_slice_ensure(&pool->slices[t].out, est_bytes)) {
            termprism_destroy_render_pool(pool);
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            return 0;
        }
    }

    if (active_slices > 1 && !termprism_ensure_pool_workers(pool, args, active_slices)) {
        termprism_destroy_render_pool(pool);
        active_slices = 1;
        pool->num_threads = 1;
        pool->active_slices = 1;
        pool->slices[0].start_y = 0;
        pool->slices[0].end_y = content_ptr->count;
    }
    return active_slices;
}

static size_t build_buffered_frame_header(const Content *content_ptr, bool use_ansi,
                                          char *frame_hdr, size_t cap) {
    if (!use_ansi) return 0;
    memcpy(frame_hdr, "\033[?2026h", 8);
    size_t len = 8;
    int n;
    if (content_ptr->count > 100) {
        memcpy(frame_hdr + len, "\033[H", 3);
        n = 3;
    } else {
        n = snprintf(frame_hdr + len, cap - len, "\033[%dA", content_ptr->count);
    }
    return (n > 0) ? (len + (size_t)n) : len;
}

static void rotate_reveal_cycle(RevealEngine *reveal_eng, const struct termprism_options *opts,
                                Content *content_ptr, uint64_t cycle_num) {
    if (!opts->random_effect) {
        reveal_eng->completed = false;
        return;
    }
    uint32_t cycle_seed = (uint32_t)opts->phase_fixed ^ (uint32_t)(cycle_num * 2654435761U);
    RevealEffectType next_fx = reveal_pick_random(cycle_seed);
    RevealEngine next_eng;
    if (reveal_engine_init(&next_eng, content_ptr, next_fx, cycle_seed, opts->angle_fixed, g_utf8_fast)) {
        reveal_engine_free(reveal_eng);
        *reveal_eng = next_eng;
    }
}

static void step_buffered_reveal(RevealEngine *reveal_eng, const struct termprism_options *opts,
                                 Content *content_ptr, uint64_t elapsed_us,
                                 uint64_t *cycle_start_ms, uint64_t *cycle_num, RenderPool *pool) {
    uint64_t v_ms = opts->static_mode
        ? (uint64_t)(reveal_eng->duration_ms / 2U)
        : reveal_virtual_ms(elapsed_us, opts->speed_fixed);
    bool need_step = !reveal_eng->completed || opts->static_mode;

    if (!opts->static_mode && opts->always_reveal && reveal_eng->visible_cells > 0) {
        uint64_t cycle_t = (v_ms >= *cycle_start_ms) ? (v_ms - *cycle_start_ms) : 0ULL;
        uint64_t cycle_len = (uint64_t)reveal_eng->duration_ms + 350ULL;
        if (cycle_t >= cycle_len) {
            (*cycle_num)++;
            *cycle_start_ms = v_ms;
            cycle_t = 0ULL;
            rotate_reveal_cycle(reveal_eng, opts, content_ptr, *cycle_num);
            need_step = true;
        }
        v_ms = cycle_t;
    }

    if (need_step) reveal_engine_step(reveal_eng, v_ms);
    pool->reveal_eng = reveal_eng->completed ? NULL : reveal_eng;
}

static bool pace_buffered_frame(const struct termprism_options *opts,
                                uint64_t start_time_us, uint64_t *next_frame_us) {
    *next_frame_us += (uint64_t)opts->frame_time_us;
    uint64_t after_render_us = get_time_us();
    if (opts->duration_us > 0 && (after_render_us - start_time_us) >= opts->duration_us) {
        return false;
    }
    if (after_render_us >= *next_frame_us) {
        /* Drop missed-frame debt so a slow PTY never triggers 0ms burst floods */
        *next_frame_us = after_render_us;
        return true;
    }
    uint64_t sleep_delta = *next_frame_us - after_render_us;
    if (opts->duration_us > 0) {
        uint64_t remaining_us = opts->duration_us - (after_render_us - start_time_us);
        if (sleep_delta > remaining_us) sleep_delta = remaining_us;
    }
    if (sleep_delta > 0) sleep_us((uint32_t)sleep_delta);
    return true;
}

static bool buffered_should_stop(const struct termprism_options *opts, bool use_reveal,
                                 const RevealEngine *reveal_eng) {
    if (opts->static_mode) return true;
    if (!use_reveal || opts->duration_us != 0 || !reveal_eng->completed) return false;
    return !opts->always_reveal || reveal_eng->visible_cells == 0;
}

static bool init_buffered_reveal(RevealEngine *reveal_eng, const struct termprism_options *opts,
                                 const Content *content_ptr, RenderPool *pool) {
    memset(reveal_eng, 0, sizeof(*reveal_eng));
    if (opts->reveal_effect == REVEAL_NONE) return true;
    if (!reveal_engine_init(reveal_eng, content_ptr, opts->reveal_effect,
                            (uint32_t)opts->phase_fixed, opts->angle_fixed, g_utf8_fast)) {
        termprism_destroy_render_pool(pool);
        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
        return false;
    }
    pool->reveal_eng = reveal_eng;
    return true;
}

static int run_buffered_frame_loop(RenderPool *pool, RevealEngine *reveal_eng,
                                   const struct termprism_options *opts, Content *content_ptr,
                                   bool use_ansi, int active_slices) {
    char frame_hdr[64] = {0};
    size_t frame_hdr_len = build_buffered_frame_header(content_ptr, use_ansi, frame_hdr, sizeof(frame_hdr));
    static const char first_hdr[] = "\033[?2026h";
    static const char footer[] = "\033[?2026l";
    size_t footer_len = use_ansi ? 8U : 0U;
    const char *footer_ptr = use_ansi ? footer : NULL;

    bool use_reveal = (opts->reveal_effect != REVEAL_NONE);
    bool first_frame = true;
    uint64_t start_time_us = get_time_us();
    uint64_t next_frame_us = start_time_us;
    uint64_t reveal_cycle_start_ms = 0ULL;
    uint64_t reveal_cycle_num = 0ULL;
    int exit_code = 0;

    while (1) {
        uint64_t elapsed_us = get_time_us() - start_time_us;
        if (opts->duration_us > 0 && elapsed_us >= opts->duration_us) break;

        pool->phase = termprism_compute_elapsed_phase(opts->phase_fixed, opts->speed_fixed, elapsed_us);
        if (use_reveal) {
            step_buffered_reveal(reveal_eng, opts, content_ptr, elapsed_us,
                                 &reveal_cycle_start_ms, &reveal_cycle_num, pool);
        }

        const char *header_ptr = use_ansi ? (first_frame ? first_hdr : frame_hdr) : NULL;
        size_t header_len = use_ansi ? (first_frame ? 8U : frame_hdr_len) : 0U;
        first_frame = false;

        termprism_dispatch_pool_slices(pool, active_slices);
        if (!termprism_flush_pool_slices(pool, active_slices, header_ptr, header_len, footer_ptr, footer_len, &exit_code)) break;
        if (buffered_should_stop(opts, use_reveal, reveal_eng)) break;
        if (!pace_buffered_frame(opts, start_time_us, &next_frame_us)) break;
    }
    return exit_code;
}

int run_buffered_mode(const struct termprism_options *opts, Content *content_ptr) {
    if (content_ptr->count <= 0) return 0;

    g_utf8_fast = termprism_detect_utf8_locale();
    int max_w = compute_content_width(opts, content_ptr);

    bool use_ansi = (opts->color_mode != COLOR_NONE);
    g_tty_escapes_active = use_ansi ? 1 : 0;
    if (use_ansi && !termprism_write_all_fd(STDOUT_FILENO, "\033[?25l\033[?7l", 11)) return 1;

    RenderPool pool;
    WorkerArg args[MAX_RENDER_THREADS];
    int active_slices = setup_buffered_pool(&pool, opts, content_ptr, max_w, args);
    if (active_slices <= 0) return 6;

    RevealEngine reveal_eng;
    if (!init_buffered_reveal(&reveal_eng, opts, content_ptr, &pool)) return 6;

    int exit_code = run_buffered_frame_loop(&pool, &reveal_eng, opts, content_ptr, use_ansi, active_slices);
    if (opts->reveal_effect != REVEAL_NONE) reveal_engine_free(&reveal_eng);
    termprism_destroy_render_pool(&pool);
    return exit_code;
}
