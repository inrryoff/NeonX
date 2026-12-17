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

#include "termprism.h"

int32_t shader_sunset_fixed(int32_t x, int32_t y, int32_t phase) {
    int32_t p1 = termprism_wrap_add(FIXED_MUL(x, 9830), phase);
    int32_t p2 = termprism_wrap_add(FIXED_MUL(y, 9830), phase >> 1);
    return termprism_fast_sin_fixed(p1) + termprism_fast_sin_fixed(p2);
}

/*
 * Deterministic 32-bit LCG/hash mixer: unsigned wraparound is intentional
 * and well-defined in C across all platforms (fixed-width uint32_t).
 */
static int32_t pseudo_rand(int32_t x, int32_t y, int32_t phase) {
    uint32_t state = (uint32_t)x * 1103515245U;
    state += (uint32_t)y * 123456789U;
    state += (uint32_t)phase * 987654321U;
    state = state ^ (state >> 16);
    return (int32_t)(state & 0x7FFFFFFFU);
}

int32_t shader_matrix_fixed(int32_t x, int32_t y, int32_t phase, int32_t *intensity) {
    int32_t p = termprism_wrap_add3(phase, FIXED_MUL(x, 6553), FIXED_MUL(y, 6553));
    int32_t pulse = FIXED_MUL(termprism_fast_sin_fixed(FIXED_MUL(phase, 3)), 9830) + 55705;
    int32_t y_int = y >> FIXED_SHIFT;
    int32_t phase_int = (FIXED_MUL(phase, 5)) >> FIXED_SHIFT;
    int32_t y_mod_int = (y_int - phase_int) % 10;
    if (y_mod_int < 0) y_mod_int += 10;
    int32_t scanline = (y_mod_int < 1) ? 45875 : FIXED_ONE;
    int32_t sparkle = (pseudo_rand(x, y, phase) % 100 > 98) ? 32768 : FIXED_ONE;
    *intensity = FIXED_MUL(FIXED_MUL(pulse, scanline), sparkle);
    if (*intensity < 9830) *intensity = 9830;
    return p;
}

int32_t shader_pulse_fixed(int32_t x, int32_t y, int32_t cx, int32_t cy, int32_t phase, int32_t *intensity) {
    uint32_t dist_u = termprism_dist_pts_u32(x, y, cx, cy);
    int64_t diff = (int64_t)dist_u - (int64_t)phase;
    int32_t p = (int32_t)(uint64_t)diff;
    int32_t sin_val = termprism_fast_sin_fixed((int32_t)(uint64_t)(diff >> 1));
    *intensity = (sin_val + FIXED_ONE) >> 1;
    *intensity = FIXED_MUL(*intensity, 52428) + 13107;
    return p;
}

int32_t shader_waves_fixed(int32_t x, int32_t y, int32_t phase) {
    return termprism_wrap_add3(
        FIXED_MUL(y, 52428),
        FIXED_MUL(termprism_fast_sin_fixed(FIXED_MUL(x, 19660)), 196608),
        phase
    );
}

int32_t shader_plasma_fixed(int32_t x, int32_t y, int32_t phase) {
    int32_t py = termprism_wrap_add(FIXED_MUL(y, 13107), FIXED_PI_2);
    int32_t wave = FIXED_MUL(
        FIXED_MUL(termprism_fast_sin_fixed(FIXED_MUL(x, 13107)), termprism_fast_sin_fixed(py)),
        655360
    );
    return termprism_wrap_add(wave, phase);
}

int32_t shader_tunnel_fixed(int32_t x, int32_t y, int32_t cx, int32_t cy, int32_t phase) {
    uint32_t dist_u = termprism_dist_pts_u32(x, y, cx, cy);
    if (dist_u == 0U) dist_u = 1U;
    int64_t inv = ((int64_t)FIXED_ONE << 14) / (int64_t)dist_u;
    int64_t dx = (int64_t)x - (int64_t)cx;
    int64_t dy = (int64_t)y - (int64_t)cy;
    int64_t angle = ((dx * 13107LL) >> FIXED_SHIFT) + ((dy * 6553LL) >> FIXED_SHIFT);
    int64_t p64 = inv - (int64_t)phase + angle;
    if (p64 > (int64_t)INT32_MAX) p64 = (int64_t)INT32_MAX;
    else if (p64 < (int64_t)INT32_MIN) p64 = (int64_t)INT32_MIN;
    return (int32_t)p64;
}

int32_t shader_diamond_fixed(int32_t x, int32_t y, int32_t cx, int32_t cy, int32_t phase) {
    uint64_t dx = termprism_abs_diff_u64(x, cx);
    uint64_t dy = termprism_abs_diff_u64(y, cy);
    uint32_t sum = (uint32_t)(dx + dy);
    return (int32_t)(sum - (uint32_t)phase);
}

int32_t shader_turbulence_fixed(int32_t x, int32_t y, int32_t phase) {
    int32_t phase2 = (int32_t)((uint32_t)phase << 1);
    int32_t h1 = termprism_fast_sin_fixed(termprism_wrap_add3(FIXED_MUL(x, 13107), FIXED_MUL(y,  6553), phase));
    int32_t h2 = termprism_fast_sin_fixed(termprism_wrap_add3(FIXED_MUL(x, 26214), FIXED_MUL(y, 13107), phase2));
    int32_t h3 = termprism_fast_sin_fixed(termprism_wrap_add3(FIXED_MUL(x,  6553), FIXED_MUL(y, 26214), phase >> 1));
    return h1 / 2 + h2 / 4 + h3 / 4;
}

int32_t shader_scanline_fixed(int32_t x, int32_t y, int32_t phase, int32_t *intensity) {
    const int32_t period = FIXED_ONE * 32;
    const uint32_t period_mask = (uint32_t)period - 1U;
    int32_t scan_pos = (int32_t)((uint32_t)phase & period_mask);
    int32_t y_wrap = (int32_t)((uint32_t)y & period_mask);
    int32_t dist_scan = y_wrap - scan_pos;
    if (dist_scan < 0) dist_scan = -dist_scan;
    if (dist_scan > (period >> 1)) dist_scan = period - dist_scan;
    int32_t width = FIXED_ONE * 8;
    if (dist_scan < width) {
        *intensity = FIXED_ONE - FIXED_MUL(dist_scan, FIXED_ONE / 16);
    } else {
        *intensity = 32768;
    }
    return termprism_wrap_add(phase, FIXED_MUL(x, 6553));
}

