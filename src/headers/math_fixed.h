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

#ifndef MATH_FIXED_H
#define MATH_FIXED_H

#include <stdint.h>
#include <stdbool.h>

#define FIXED_SHIFT 16
#define FIXED_ONE (1 << FIXED_SHIFT)
#define FIXED_MUL(a, b) (int32_t)(((int64_t)(a) * (b)) >> FIXED_SHIFT)

#define LUT_SIZE 4096
#define RAD_TO_INDEX_FIXED 42722831L
#define DEG_TO_RAD_FIXED  1143
#define FIXED_PI_2 102944

int32_t termprism_random_phase(void);
void termprism_init_lut(void);
uint32_t termprism_isqrt64(uint64_t n);
int32_t termprism_fast_dist_fixed(int32_t dx, int32_t dy);
int32_t termprism_fast_sin_fixed(int32_t x_fixed);

static inline int32_t termprism_wrap_add(int32_t a, int32_t b) {
    return (int32_t)((uint32_t)a + (uint32_t)b);
}

static inline int32_t termprism_wrap_sub(int32_t a, int32_t b) {
    return (int32_t)((uint32_t)a - (uint32_t)b);
}

static inline int32_t termprism_wrap_add3(int32_t a, int32_t b, int32_t c) {
    return (int32_t)((uint32_t)a + (uint32_t)b + (uint32_t)c);
}

static inline uint64_t termprism_abs_diff_u64(int32_t a, int32_t b) {
    return (a >= b) ? (uint64_t)((int64_t)a - (int64_t)b) : (uint64_t)((int64_t)b - (int64_t)a);
}

static inline uint32_t termprism_dist_pts_u32(int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    uint64_t adx = termprism_abs_diff_u64(x1, x2);
    uint64_t ady = termprism_abs_diff_u64(y1, y2);
    if ((adx | ady) > 0x7FFFFFFFULL) {
        uint64_t sq_s = ((adx >> 1) * (adx >> 1)) + ((ady >> 1) * (ady >> 1));
        uint64_t r = (uint64_t)termprism_isqrt64(sq_s) << 1;
        return (r > UINT32_MAX) ? UINT32_MAX : (uint32_t)r;
    }
    return termprism_isqrt64((adx * adx) + (ady * ady));
}
int32_t termprism_str_to_fixed(const char *s, bool *ok);
int32_t termprism_parse_scaled_rate(const char *s, bool *ok);
bool termprism_str_to_int(const char *s, int64_t min_val, int64_t max_val, int64_t *out);
bool termprism_parse_hex_color(const char *hex, int *r, int *g, int *b);
int32_t termprism_compute_elapsed_phase(int32_t base_phase, int32_t speed_fixed, uint64_t elapsed_us);

#endif

