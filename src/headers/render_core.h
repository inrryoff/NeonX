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

#ifndef RENDER_CORE_H
#define RENDER_CORE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <wchar.h>
#include "render_driver.h"

typedef struct TermprismContext {
    int32_t freq_fixed;
    int32_t opacity_fixed;
    int32_t gradient_angle_fixed;
    int quantization_level;
    bool vertical_opacity_enabled;
    bool matte_mode_enabled;
    int32_t matte_intensity_fixed;

    int32_t phase_off_r;
    int32_t phase_off_g;
    int32_t phase_off_b;

    bool custom_gradient_enabled;
    int color1_r, color1_g, color1_b;
    int color2_r, color2_g, color2_b;

    int32_t grad_cos_fixed;
    int32_t grad_sin_fixed;
} TermprismContext;

void termprism_context_init(TermprismContext *ctx);
const TermprismContext *termprism_default_context(void);

void termprism_ctx_get_color(const TermprismContext *ctx, int32_t x, int32_t y, int mode, int32_t cx, int32_t cy, int32_t phase, int *r, int *g, int *b);
void termprism_ctx_eval_cell_color(const TermprismContext *ctx, int32_t rx, int32_t ry, int mode, int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed, int32_t phase, int *r, int *g, int *b);
void termprism_ctx_render_line(const TermprismContext *ctx, wchar_t *line, size_t line_len, int32_t y_fixed, int32_t phase, int mode, int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed, RenderDriver *driver);
void termprism_ctx_set_frequency(TermprismContext *ctx, int32_t freq);
void termprism_ctx_set_gradient_angle(TermprismContext *ctx, int32_t angle);
void termprism_ctx_set_opacity(TermprismContext *ctx, int32_t op);
void termprism_ctx_set_palette_offsets(TermprismContext *ctx, int32_t off_r, int32_t off_g, int32_t off_b);
void termprism_ctx_reset_palette(TermprismContext *ctx);
void termprism_ctx_set_custom_gradient(TermprismContext *ctx, int r1, int g1, int b1, int r2, int g2, int b2);
void termprism_ctx_set_quantization(TermprismContext *ctx, bool enable);
void termprism_ctx_set_quantization_level(TermprismContext *ctx, int level);
void termprism_ctx_set_vertical_opacity(TermprismContext *ctx, bool enable);
void termprism_ctx_set_matte_mode(TermprismContext *ctx, bool enabled);
void termprism_ctx_set_matte_intensity(TermprismContext *ctx, int32_t intensity);

void termprism_get_color(int32_t x, int32_t y, int mode, int32_t cx, int32_t cy, int32_t phase, int *r, int *g, int *b);
void termprism_render_line(wchar_t *line, size_t line_len, int32_t y_fixed, int32_t phase, int mode, int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed, RenderDriver *driver);
void apply_border_opacity_fixed(int32_t x, int32_t y, int32_t cx, int32_t cy, int32_t max_dist, int32_t op, int *r, int *g, int *b);
void termprism_set_frequency(int32_t freq);
void termprism_set_gradient_angle(int32_t angle);
void termprism_set_opacity(int32_t op);
void termprism_set_palette_offsets(int32_t off_r, int32_t off_g, int32_t off_b);
void termprism_reset_palette(void);
void termprism_set_custom_gradient(int r1, int g1, int b1, int r2, int g2, int b2);
void termprism_set_quantization(bool enable);
void termprism_set_quantization_level(int level);
void termprism_set_vertical_opacity(bool enable);
void termprism_set_matte_mode(bool enabled);
void termprism_set_matte_intensity(int32_t intensity);

#endif


