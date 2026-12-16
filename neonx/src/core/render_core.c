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

#include "neonx.h"
#include <wchar.h>
#include <string.h>
#include <stdio.h>

static int32_t freq_fixed = 19660;
static int32_t opacity_fixed = 0;
static int32_t gradient_angle_fixed = -65536;
static int quantization_level = 0;
static bool vertical_opacity_enabled = false;
static bool matte_mode_enabled = false;
static int32_t matte_intensity_fixed = 32768;

void neonx_set_vertical_opacity(bool enabled) { vertical_opacity_enabled = enabled; }
void neonx_set_matte_mode(bool enabled) { matte_mode_enabled = enabled; }
void neonx_set_matte_intensity(int32_t intensity) {
    if (intensity < 0) intensity = 0;
    if (intensity > FIXED_ONE) intensity = FIXED_ONE;
    matte_intensity_fixed = intensity;
}

static int32_t phase_off_r = 0;
static int32_t phase_off_g = 137233;
static int32_t phase_off_b = 274466;

static bool custom_gradient_enabled = false;
static int color1_r = 0, color1_g = 0, color1_b = 0;
static int color2_r = 0, color2_g = 0, color2_b = 0;

static int32_t grad_cos_fixed = 0;
static int32_t grad_sin_fixed = 0;

static inline int clamp_channel(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

static void clamp_rgb(int *r, int *g, int *b) {
    *r = clamp_channel(*r);
    *g = clamp_channel(*g);
    *b = clamp_channel(*b);
}

static void precalc_gradient_angle(void) {
    if (gradient_angle_fixed >= 0) {
        int32_t rad_fixed = (int32_t)(((int64_t)gradient_angle_fixed * DEG_TO_RAD_FIXED) >> FIXED_SHIFT);
        grad_sin_fixed = neonx_fast_sin_fixed(rad_fixed);
        grad_cos_fixed = neonx_fast_sin_fixed(rad_fixed + FIXED_PI_2);
    }
}

void apply_border_opacity_fixed(int32_t x, int32_t y, int32_t cx, int32_t cy, int32_t max_dist, int32_t op, int *r, int *g, int *b) {
    if (op <= 0 || max_dist <= 0) return;
    int32_t dist = neonx_fast_dist_fixed(x - cx, y - cy);
    int32_t ratio = (int32_t)(((int64_t)dist * FIXED_ONE) / max_dist);
    int32_t decay = FIXED_MUL(ratio, op);
    int32_t factor = FIXED_ONE - decay;
    if (factor < 0) factor = 0;
    if (factor > FIXED_ONE) factor = FIXED_ONE;

    *r = (int)(((int64_t)(*r) * factor) >> FIXED_SHIFT);
    *g = (int)(((int64_t)(*g) * factor) >> FIXED_SHIFT);
    *b = (int)(((int64_t)(*b) * factor) >> FIXED_SHIFT);

    clamp_rgb(r, g, b);
}

static inline int quantize_channel(int v, int level) {
    switch (level) {
    case 1: return (v & 0xFC) | (v >> 6); /* 6-bit (64 steps) */
    case 2: return (v & 0xF8) | (v >> 5); /* 5-bit (32 steps) */
    case 3: return (v >> 4) * 17;         /* 4-bit (16 steps) */
    case 4: {
        int q = v >> 5;
        return (q << 5) | (q << 2) | (q >> 1); /* 3-bit (8 steps) */
    }
    case 5: return (v >> 6) * 85;         /* 2-bit (4 steps) */
    default: return v;
    }
}

void neonx_get_color(int32_t x, int32_t y, int mode, int32_t cx, int32_t cy, int32_t phase, int *r, int *g, int *b) {
    int32_t p;
    int32_t intensity = FIXED_ONE;

    switch (mode) {
    case 1:  p = shader_sunset_fixed(x, y, phase); break;
    case 2:  p = phase; break;
    case 3:  p = (y >> 1) + phase; break;
    case 4:  p = shader_waves_fixed(x, y, phase); break;
    case 5:  p = neonx_fast_dist_fixed(x - cx, y - cy) - phase; break;
    case 6:  p = shader_plasma_fixed(x, y, phase); break;
    case 7: {
        p = phase + FIXED_MUL(x, 6553);
        int32_t diff = x > cx ? x - cx : cx - x;
        int32_t ratio = (cx == 0) ? 0 : (int32_t)(((int64_t)diff * FIXED_ONE) / cx);
        intensity = FIXED_ONE - FIXED_MUL(ratio, 52428);
        if (intensity < 13107) intensity = 13107;
        break;
    }
    case 8: {
        p = phase + FIXED_MUL(y, 13107);
        int32_t diff = y > cy ? y - cy : cy - y;
        int32_t ratio = (cy == 0) ? 0 : (int32_t)(((int64_t)diff * FIXED_ONE) / cy);
        intensity = FIXED_ONE - FIXED_MUL(ratio, 45875);
        if (intensity < 19660) intensity = 19660;
        break;
    }
    case 9:
        p = phase + FIXED_MUL(x, 6553);
        intensity = ((x >> FIXED_SHIFT) % 2 == 0) ? FIXED_ONE : 39321;
        break;
    case 10: p = shader_matrix_fixed(x, y, phase, &intensity); break;
    case 11: p = shader_pulse_fixed(x, y, cx, cy, phase, &intensity); break;
    case 12: p = shader_tunnel_fixed(x, y, cx, cy, phase); break;
    case 13: p = shader_diamond_fixed(x, y, cx, cy, phase); break;
    case 14: p = shader_turbulence_fixed(x, y, phase); break;
    case 15: p = shader_scanline_fixed(x, y, phase, &intensity); break;
    default:
        p = phase + FIXED_MUL(x, 13107) + FIXED_MUL(y, 6553);
        break;
    }

    if (gradient_angle_fixed >= 0) {
        p += FIXED_MUL(grad_cos_fixed, x) + FIXED_MUL(grad_sin_fixed, y);
    }

    int32_t base_phase = FIXED_MUL(freq_fixed, p);
    int raw_r, raw_g, raw_b;

    if (custom_gradient_enabled) {
        int32_t s = neonx_fast_sin_fixed(base_phase);
        int32_t t = (s + FIXED_ONE) >> 1;

        raw_r = (int)(((int64_t)color1_r * (FIXED_ONE - t) + (int64_t)color2_r * t) >> FIXED_SHIFT);
        raw_g = (int)(((int64_t)color1_g * (FIXED_ONE - t) + (int64_t)color2_g * t) >> FIXED_SHIFT);
        raw_b = (int)(((int64_t)color1_b * (FIXED_ONE - t) + (int64_t)color2_b * t) >> FIXED_SHIFT);
    } else {
        int32_t sin_r = neonx_fast_sin_fixed(base_phase + phase_off_r);
        int32_t sin_g = neonx_fast_sin_fixed(base_phase + phase_off_g);
        int32_t sin_b = neonx_fast_sin_fixed(base_phase + phase_off_b);

        raw_r = ((sin_r * 127) >> FIXED_SHIFT) + 128;
        raw_g = ((sin_g * 127) >> FIXED_SHIFT) + 128;
        raw_b = ((sin_b * 127) >> FIXED_SHIFT) + 128;
    }

    if (mode == 0 || intensity == FIXED_ONE) {
        *r = raw_r; *g = raw_g; *b = raw_b;
    } else {
        *r = (int)(((int64_t)raw_r * intensity) >> FIXED_SHIFT);
        *g = (int)(((int64_t)raw_g * intensity) >> FIXED_SHIFT);
        *b = (int)(((int64_t)raw_b * intensity) >> FIXED_SHIFT);
    }

    clamp_rgb(r, g, b);

    if (quantization_level > 0) {
        *r = quantize_channel(*r, quantization_level);
        *g = quantize_channel(*g, quantization_level);
        *b = quantize_channel(*b, quantization_level);
    }
}

void neonx_set_frequency(int32_t freq) {
    freq_fixed = freq;
}

void neonx_set_gradient_angle(int32_t angle) {
    gradient_angle_fixed = angle;
    precalc_gradient_angle();
}

void neonx_set_opacity(int32_t op) {
    if (op < 0) op = 0;
    if (op > FIXED_ONE) op = FIXED_ONE;
    opacity_fixed = op;
}

void neonx_set_quantization_level(int level) {
    if (level < 0) level = 0;
    if (level > 5) level = 5;
    quantization_level = level;
}

void neonx_set_quantization(bool enable) {
    neonx_set_quantization_level(enable ? 2 : 0);
}

void neonx_set_palette_offsets(int32_t off_r, int32_t off_g, int32_t off_b) {
    phase_off_r = off_r;
    phase_off_g = off_g;
    phase_off_b = off_b;
    custom_gradient_enabled = false;
}

void neonx_reset_palette(void) {
    phase_off_r = 0;
    phase_off_g = 137233;
    phase_off_b = 274466;
    custom_gradient_enabled = false;
}

void neonx_set_custom_gradient(int r1, int g1, int b1, int r2, int g2, int b2) {
    color1_r = clamp_channel(r1);
    color1_g = clamp_channel(g1);
    color1_b = clamp_channel(b1);
    color2_r = clamp_channel(r2);
    color2_g = clamp_channel(g2);
    color2_b = clamp_channel(b2);
    custom_gradient_enabled = true;
}

void neonx_render_line(wchar_t *line, size_t line_len, int32_t y_fixed, int32_t phase, int mode, int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed, RenderDriver *driver) {
    if (!line || !driver) return;
    if (driver->color_mode == COLOR_NONE) {
        for (size_t x = 0; x < line_len; x++) {
            driver->put_char(driver, line[x]);
        }
        return;
    }

    int last_r = -1, last_g = -1, last_b = -1;

    for (size_t x = 0; x < line_len; x++) {
        int32_t rx = (int32_t)x << FIXED_SHIFT;
        int32_t ry = y_fixed;

        int r = 0, g = 0, b = 0;
        neonx_get_color(rx, ry, mode, cx_fixed, cy_fixed, phase, &r, &g, &b);

        if (matte_mode_enabled) {
            int32_t factor = FIXED_ONE - matte_intensity_fixed;
            if (factor < 0) factor = 0;
            if (factor > FIXED_ONE) factor = FIXED_ONE;
            r = (int)(((int64_t)r * factor) >> FIXED_SHIFT) + ((10 * (FIXED_ONE - factor)) >> FIXED_SHIFT);
            g = (int)(((int64_t)g * factor) >> FIXED_SHIFT) + ((10 * (FIXED_ONE - factor)) >> FIXED_SHIFT);
            b = (int)(((int64_t)b * factor) >> FIXED_SHIFT) + ((10 * (FIXED_ONE - factor)) >> FIXED_SHIFT);
        }

        if (opacity_fixed > 0) {
            if (vertical_opacity_enabled) {
                int32_t dy = ry > cy_fixed ? ry - cy_fixed : cy_fixed - ry;
                int32_t ratio = (max_dist_fixed > 0) ? (int32_t)(((int64_t)dy * FIXED_ONE) / max_dist_fixed) : 0;
                int32_t decay = FIXED_MUL(ratio * 2, opacity_fixed);
                int32_t f = FIXED_ONE - decay;
                if (f < 0) f = 0;
                if (f > FIXED_ONE) f = FIXED_ONE;
                r = (int)(((int64_t)r * f) >> FIXED_SHIFT);
                g = (int)(((int64_t)g * f) >> FIXED_SHIFT);
                b = (int)(((int64_t)b * f) >> FIXED_SHIFT);
            } else {
                apply_border_opacity_fixed(rx, 0, cx_fixed, 0, max_dist_fixed, opacity_fixed, &r, &g, &b);
            }
        }

        clamp_rgb(&r, &g, &b);

        if (line[x] != L' ' && line[x] != L'\t' && line[x] != L'\r' && line[x] != L'\n') {
            if (r != last_r || g != last_g || b != last_b) {
                driver->set_color(driver, r, g, b);
                last_r = r; last_g = g; last_b = b;
            }
        }
        driver->put_char(driver, line[x]);
    }
    driver->reset_color(driver);
}
