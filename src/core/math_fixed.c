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
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#ifdef _MSC_VER
#pragma comment(lib, "bcrypt.lib")
#endif
#else
#include <unistd.h> 
#include <fcntl.h>
#include <sys/types.h>
#endif

static int32_t sin_lut_fixed[LUT_SIZE];
static int32_t cordic_sin_init(int32_t i) {
    int32_t x = (int32_t)(((int64_t)411775 * i) / LUT_SIZE);
    int sign = (x > 205887) ? -1 : 1;
    if (x > 205887) x = 411775 - x;
    if (x > 102944) x = 205887 - x;
    int64_t x2 = ((int64_t)x * x) >> FIXED_SHIFT;
    int64_t x3 = (x2 * x) >> FIXED_SHIFT;
    int64_t x5 = (x3 * x2) >> FIXED_SHIFT;
    int64_t x7 = (x5 * x2) >> FIXED_SHIFT;
    int32_t result = (int32_t)(x - x3 / 6 + x5 / 120 - x7 / 5040);
    if (result > FIXED_ONE) {
        result = FIXED_ONE;
    } else if (result < 0) {
        result = 0;
    }
    return sign * result;
}

static uint32_t secure_random_u32(void) {
    uint32_t r = 0;
#ifndef _WIN32
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd >= 0) {
        if (read(fd, &r, sizeof(r)) == sizeof(r)) {
            close(fd);
            return r;
        }
        close(fd);
    }
    return (uint32_t)time(NULL) ^ (uint32_t)getpid();
#else
    if (BCryptGenRandom(NULL, (PUCHAR)&r, sizeof(r), BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0) {
        return r;
    }
    return (uint32_t)time(NULL) ^ (uint32_t)GetCurrentProcessId();
#endif
}

int32_t termprism_random_phase(void) {
    uint32_t r = secure_random_u32();
    return (int32_t)(r & 0x3FFFFFFF);
}

void termprism_init_lut(void) {
    for (int i = 0; i < LUT_SIZE; i++) {
        sin_lut_fixed[i] = cordic_sin_init(i);
    }
}

uint32_t termprism_isqrt64(uint64_t n) {
    uint64_t root = 0;
    uint64_t bit = 1ULL << 62;
    while (bit > n) bit >>= 2;
    while (bit != 0) {
        if (n >= root + bit) {
            n -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)root;
}

int32_t termprism_fast_dist_fixed(int32_t dx, int32_t dy) {
    uint64_t adx = (uint64_t)(dx < 0 ? -(int64_t)dx : (int64_t)dx);
    uint64_t ady = (uint64_t)(dy < 0 ? -(int64_t)dy : (int64_t)dy);
    uint64_t sq = (adx * adx) + (ady * ady);
    uint32_t res = termprism_isqrt64(sq);
    return (res > (uint32_t)INT32_MAX) ? INT32_MAX : (int32_t)res;
}

int32_t termprism_fast_sin_fixed(int32_t x_fixed) {
    bool neg = (x_fixed < 0);
    uint32_t ux = neg ? (uint32_t)(-(int64_t)x_fixed) : (uint32_t)x_fixed;
    int64_t scaled = ((int64_t)ux * (int64_t)RAD_TO_INDEX_FIXED) >> FIXED_SHIFT;
    int idx = (int)(((uint64_t)scaled >> FIXED_SHIFT) & (LUT_SIZE - 1));
    int next = (idx + 1) & (LUT_SIZE - 1);
    int32_t frac = (int32_t)(scaled & (FIXED_ONE - 1));
    int32_t val1 = sin_lut_fixed[idx];
    int32_t val2 = sin_lut_fixed[next];
    int32_t res = val1 + FIXED_MUL(frac, (val2 - val1));
    return neg ? -res : res;
}

static const char *skip_ws_and_sign(const char *s, bool *neg) {
    while (isspace((unsigned char)*s)) s++;
    if (!*s) return NULL;
    *neg = false;
    if (*s == '-') {
        *neg = true;
        s++;
    } else if (*s == '+') {
        s++;
    }
    return s;
}

static bool parse_fixed_int_part(const char **sp, int32_t *int_out, bool *has_digits) {
    const char *s = *sp;
    int32_t iv = 0;
    while (*s >= '0' && *s <= '9') {
        *has_digits = true;
        iv = iv * 10 + (*s - '0');
        if (iv > 32767) return false;
        s++;
    }
    *sp = s;
    *int_out = iv;
    return true;
}

static void parse_fixed_frac_part(const char **sp, int32_t *frac_out, int32_t *div_out, bool *has_digits) {
    const char *s = *sp;
    int32_t fv = 0;
    int32_t fd = 1;
    if (*s == '.') {
        s++;
        while (*s >= '0' && *s <= '9') {
            *has_digits = true;
            if (fd < 100000) {
                fv = fv * 10 + (*s - '0');
                fd *= 10;
            }
            s++;
        }
    }
    *sp = s;
    *frac_out = fv;
    *div_out = fd;
}

int32_t termprism_str_to_fixed(const char *s, bool *ok) {
    bool neg = false;
    if (!s || !(s = skip_ws_and_sign(s, &neg))) {
        if (ok) *ok = false;
        return 0;
    }

    bool has_digits = false;
    int32_t int_part = 0;
    int32_t frac_part = 0;
    int32_t frac_div = 1;

    if (!parse_fixed_int_part(&s, &int_part, &has_digits)) {
        if (ok) *ok = false;
        return 0;
    }
    parse_fixed_frac_part(&s, &frac_part, &frac_div, &has_digits);
    while (isspace((unsigned char)*s)) s++;

    if (!has_digits || *s != '\0') {
        if (ok) *ok = false;
        return 0;
    }

    int32_t result = (int_part << FIXED_SHIFT) + (int32_t)(((int64_t)frac_part * FIXED_ONE) / frac_div);
    if (neg) result = -result;
    if (ok) *ok = true;
    return result;
}

int32_t termprism_parse_scaled_rate(const char *s, bool *ok) {
    bool parse_ok = false;
    int32_t user_fixed = termprism_str_to_fixed(s, &parse_ok);
    /* Accepted user range: 0.001 (65) .. 10.0 (10 * FIXED_ONE), mapped to /10 internally (0.0001 .. 1.0) */
    if (!parse_ok || user_fixed < 65 || user_fixed > (10 * FIXED_ONE)) {
        if (ok) *ok = false;
        return 0;
    }
    int32_t scaled = (int32_t)(((int64_t)user_fixed + 5) / 10);
    if (scaled < 1) scaled = 1;
    if (ok) *ok = true;
    return scaled;
}

static bool parse_u64_digits(const char **sp, uint64_t limit, uint64_t *acc_out) {
    const char *s = *sp;
    uint64_t acc = 0;
    while (*s >= '0' && *s <= '9') {
        uint64_t d = (uint64_t)(*s - '0');
        if (acc > (limit - d) / 10ULL) return false;
        acc = acc * 10ULL + d;
        s++;
    }
    while (isspace((unsigned char)*s)) s++;
    if (*s != '\0') return false;
    *sp = s;
    *acc_out = acc;
    return true;
}

static bool finalize_signed_range(uint64_t acc, bool neg, int64_t min_val, int64_t max_val, int64_t *out) {
    int64_t val = 0;
    if (neg) {
        val = (acc == (uint64_t)INT64_MAX + 1ULL) ? INT64_MIN : -(int64_t)acc;
    } else {
        val = (int64_t)acc;
    }
    if (val < min_val || val > max_val) return false;
    if (out) *out = val;
    return true;
}

bool termprism_str_to_int(const char *s, int64_t min_val, int64_t max_val, int64_t *out) {
    bool neg = false;
    if (!s || min_val > max_val) return false;
    s = skip_ws_and_sign(s, &neg);
    if (!s || !isdigit((unsigned char)*s)) return false;
    if ((neg && min_val >= 0) || (!neg && max_val < 0)) return false;

    uint64_t acc = 0;
    uint64_t limit = neg ? (uint64_t)(-(min_val + 1)) + 1ULL : (uint64_t)max_val;
    if (!parse_u64_digits(&s, limit, &acc)) return false;
    return finalize_signed_range(acc, neg, min_val, max_val, out);
}

bool termprism_parse_hex_color(const char *hex, int *r, int *g, int *b) {
    if (!hex || !r || !g || !b) return false;
    if (hex[0] == '#') hex++;
    if (strlen(hex) != 6) return false;

    for (size_t i = 0; i < 6; i++) {
        if (!isxdigit((unsigned char)hex[i])) return false;
    }

    unsigned int val = 0;
    if (sscanf(hex, "%x", &val) != 1) return false;

    *r = (int)((val >> 16) & 0xFF);
    *g = (int)((val >> 8) & 0xFF);
    *b = (int)(val & 0xFF);
    return true;
}

int32_t termprism_compute_elapsed_phase(int32_t base_phase, int32_t speed_fixed, uint64_t elapsed_us) {
    if (speed_fixed == 0 || elapsed_us == 0) {
        return (int32_t)((uint32_t)base_phase & 0x7FFFFFFFU);
    }

    uint64_t mag = (speed_fixed < 0) ? (uint64_t)(-(int64_t)speed_fixed) : (uint64_t)speed_fixed;
    uint64_t rate_per_sec = (uint64_t)60U * mag;
    uint64_t secs = elapsed_us / (uint64_t)1000000U;
    uint64_t sub_us = elapsed_us % (uint64_t)1000000U;
    uint64_t delta_phase = (secs * rate_per_sec) + ((sub_us * rate_per_sec) / (uint64_t)1000000U);
    uint32_t delta_u31 = (uint32_t)(delta_phase & 0x7FFFFFFFU);
    uint32_t base_u31 = (uint32_t)base_phase & 0x7FFFFFFFU;

    if (speed_fixed < 0) {
        return (int32_t)((base_u31 - delta_u31) & 0x7FFFFFFFU);
    }
    return (int32_t)((base_u31 + delta_u31) & 0x7FFFFFFFU);
}
