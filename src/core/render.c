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

int run_buffered_mode(const struct termprism_options *opts, Content *content_ptr) {
    if (content_ptr->count <= 0) return 0;

    g_utf8_fast = termprism_detect_utf8_locale();

    int max_w = 0;
    for (int i = 0; i < content_ptr->count; i++) {
        if (!content_ptr->lines[i]) continue;
        int l = (int)content_ptr->line_lens[i];
        if (l > max_w) max_w = l;
    }
    if (opts->fixed_width > 0) max_w = opts->fixed_width;
    content_ptr->max_line_len = max_w;

    bool use_ansi = (opts->color_mode != COLOR_NONE);
    if (use_ansi) {
        g_tty_escapes_active = 1;
        if (!termprism_write_all_fd(STDOUT_FILENO, "\033[?25l\033[?7l", 11)) {
            return 1;
        }
    } else {
        g_tty_escapes_active = 0;
    }

    int num_threads = termprism_detect_worker_threads(opts, content_ptr->count);
    int active_slices = (content_ptr->count < num_threads) ? content_ptr->count : num_threads;
    if (active_slices < 1) active_slices = 1;

    RenderPool pool;
    memset(&pool, 0, sizeof(pool));
    pool.stream_mode = false;
    pool.num_threads = active_slices;
    pool.active_slices = active_slices;
    pool.opts = opts;
    pool.render_ctx = *termprism_default_context();
    pool.content = content_ptr;
    pool.cx_fixed = ((int32_t)max_w << FIXED_SHIFT) >> 1;
    pool.cy_fixed = ((int32_t)content_ptr->count << FIXED_SHIFT) >> 1;
    pool.max_dist_fixed = termprism_fast_dist_fixed(pool.cx_fixed, pool.cy_fixed);

    int base_rows = content_ptr->count / active_slices;
    int extra_rows = content_ptr->count % active_slices;
    int cur_y = 0;
    for (int t = 0; t < active_slices; t++) {
        int rows = base_rows + (t < extra_rows ? 1 : 0);
        pool.slices[t].start_y = cur_y;
        pool.slices[t].end_y = cur_y + rows;
        cur_y += rows;

        size_t est_bytes = (size_t)(max_w + 1) * (size_t)rows * 28U + 512U;
        if (!termprism_slice_ensure(&pool.slices[t].out, est_bytes)) {
            termprism_destroy_render_pool(&pool);
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            return 6;
        }
    }

    WorkerArg args[MAX_RENDER_THREADS];
    if (active_slices > 1) {
        if (!termprism_ensure_pool_workers(&pool, args, active_slices)) {
            termprism_destroy_render_pool(&pool);
            active_slices = 1;
            pool.num_threads = 1;
            pool.active_slices = 1;
            pool.slices[0].start_y = 0;
            pool.slices[0].end_y = content_ptr->count;
        }
    }

    RevealEngine reveal_eng;
    memset(&reveal_eng, 0, sizeof(reveal_eng));
    bool use_reveal = (opts->reveal_effect != REVEAL_NONE);
    if (use_reveal) {
        if (!reveal_engine_init(&reveal_eng, content_ptr, opts->reveal_effect,
                                (uint32_t)opts->phase_fixed, opts->angle_fixed, g_utf8_fast)) {
            termprism_destroy_render_pool(&pool);
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            return 6;
        }
        pool.reveal_eng = &reveal_eng;
    }

    char frame_hdr[64] = {0};
    size_t frame_hdr_len = 0;
    if (use_ansi) {
        memcpy(frame_hdr, "\033[?2026h", 8);
        frame_hdr_len = 8;
        int n;
        if (content_ptr->count > 100) {
            memcpy(frame_hdr + frame_hdr_len, "\033[H", 3);
            n = 3;
        } else {
            n = snprintf(frame_hdr + frame_hdr_len, sizeof(frame_hdr) - frame_hdr_len, "\033[%dA", content_ptr->count);
        }
        if (n > 0) frame_hdr_len += (size_t)n;
    }
    static const char first_hdr[] = "\033[?2026h";
    static const char footer[] = "\033[?2026l";
    size_t footer_len = use_ansi ? 8U : 0U;
    const char *footer_ptr = (footer_len > 0) ? footer : NULL;

    bool first_frame = true;
    uint64_t start_time_us = get_time_us();
    uint64_t next_frame_us = start_time_us;
    uint64_t reveal_cycle_start_ms = 0ULL;
    uint64_t reveal_cycle_num = 0ULL;
    int exit_code = 0;

    while (1) {
        uint64_t now_us = get_time_us();
        uint64_t elapsed_us = now_us - start_time_us;
        if (opts->duration_us > 0 && elapsed_us >= opts->duration_us) {
            break;
        }
        int32_t phase = termprism_compute_elapsed_phase(opts->phase_fixed, opts->speed_fixed, elapsed_us);
        pool.phase = phase;
        if (use_reveal) {
            uint64_t v_ms = opts->static_mode
                ? (uint64_t)(reveal_eng.duration_ms / 2U)
                : reveal_virtual_ms(elapsed_us, opts->speed_fixed);
            bool need_step = !reveal_eng.completed || opts->static_mode;
            if (!opts->static_mode && opts->always_reveal && reveal_eng.visible_cells > 0) {
                uint64_t cycle_t = (v_ms >= reveal_cycle_start_ms) ? (v_ms - reveal_cycle_start_ms) : 0ULL;
                uint64_t cycle_len = (uint64_t)reveal_eng.duration_ms + 350ULL;
                if (cycle_t >= cycle_len) {
                    reveal_cycle_num++;
                    reveal_cycle_start_ms = v_ms;
                    cycle_t = 0ULL;
                    if (opts->random_effect) {
                        uint32_t cycle_seed = (uint32_t)opts->phase_fixed ^ (uint32_t)(reveal_cycle_num * 2654435761U);
                        RevealEffectType next_fx = reveal_pick_random(cycle_seed);
                        RevealEngine next_eng;
                        if (reveal_engine_init(&next_eng, content_ptr, next_fx,
                                               cycle_seed, opts->angle_fixed, g_utf8_fast)) {
                            reveal_engine_free(&reveal_eng);
                            reveal_eng = next_eng;
                        }
                    } else {
                        reveal_eng.completed = false;
                    }
                    need_step = true;
                }
                v_ms = cycle_t;
            }
            if (need_step) {
                reveal_engine_step(&reveal_eng, v_ms);
            }
            pool.reveal_eng = reveal_eng.completed ? NULL : &reveal_eng;
        }

        const char *header_ptr = NULL;
        size_t header_len = 0;
        if (use_ansi) {
            if (first_frame) {
                header_ptr = first_hdr;
                header_len = 8U;
            } else {
                header_ptr = frame_hdr;
                header_len = frame_hdr_len;
            }
        }
        first_frame = false;

        termprism_dispatch_pool_slices(&pool, active_slices);

        if (!termprism_flush_pool_slices(&pool, active_slices, header_ptr, header_len, footer_ptr, footer_len, &exit_code)) {
            break;
        }

        if (opts->static_mode) break;
        if (use_reveal && opts->duration_us == 0 && reveal_eng.completed &&
            (!opts->always_reveal || reveal_eng.visible_cells == 0)) break;

        next_frame_us += (uint64_t)opts->frame_time_us;
        uint64_t after_render_us = get_time_us();
        if (opts->duration_us > 0 && (after_render_us - start_time_us) >= opts->duration_us) {
            break;
        }
        if (after_render_us < next_frame_us) {
            uint64_t sleep_delta = next_frame_us - after_render_us;
            if (opts->duration_us > 0) {
                uint64_t elapsed_after = after_render_us - start_time_us;
                uint64_t remaining_us = opts->duration_us - elapsed_after;
                if (sleep_delta > remaining_us) sleep_delta = remaining_us;
            }
            if (sleep_delta > 0) {
                sleep_us((uint32_t)sleep_delta);
            }
        } else {
            /* Drop missed-frame debt so a slow PTY never triggers 0ms burst floods */
            next_frame_us = after_render_us;
        }
    }

    if (use_reveal) reveal_engine_free(&reveal_eng);
    termprism_destroy_render_pool(&pool);
    return exit_code;
}
