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

#ifndef RENDER_H
#define RENDER_H

#include <stdint.h>
#include <stdbool.h>
#include "termprism.h"
#include "reveal.h"

#define MAX_RENDER_THREADS 64

struct termprism_options {
    ColorMode color_mode;
    bool static_mode;
    bool stream_mode;
    int anim_mode;
    int thread_count;
    int quantization_level;
    int32_t speed_fixed;
    bool speed_set;
    int32_t freq_fixed;
    bool freq_set;
    int32_t angle_fixed;
    bool angle_set;
    int32_t duration_fixed;
    uint64_t duration_us;
    int32_t phase_fixed;
    bool phase_fixed_set;
    int fixed_width;
    uint32_t frame_time_us;
    bool show_help_flag;
    bool show_version_flag;
    bool spin_flag;
    bool disable_ansi;
    bool vertical_opacity;
    bool matte_mode;
    int c1_r, c1_g, c1_b;
    int c2_r, c2_g, c2_b;
    bool c1_set, c2_set;
    bool custom_gradient_active;
    RevealEffectType reveal_effect;
    bool random_effect;
    bool always_reveal;
    const char *input_file;
};

void load_input_data(struct termprism_options *opts, Content *content_ptr);
int run_stream_mode(const struct termprism_options *opts, Content *content_ptr);
int run_buffered_mode(const struct termprism_options *opts, Content *content_ptr);
void cleanup_and_exit(Content *content_ptr, int exit_code);

#endif