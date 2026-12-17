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

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "termprism.h"

static void fuzz_one_input(const uint8_t *data, size_t size) {
    if (size > 512) size = 512;

    char buf[513];
    memcpy(buf, data, size);
    buf[size] = '\0';

    bool ok = false;
    (void)termprism_str_to_fixed(buf, &ok);
    (void)termprism_parse_scaled_rate(buf, &ok);

    int64_t iv = 0;
    (void)termprism_str_to_int(buf, -100000, 1000000, &iv);
    (void)termprism_str_to_int(buf, 1, 1000000, &iv);

    int r = 0, g = 0, b = 0;
    (void)termprism_parse_hex_color(buf, &r, &g, &b);

    struct termprism_options opts;
    termprism_cli_init_options(&opts, COLOR_TRUE);
    (void)shaders_set_preset(buf, &opts);
    RevealEffectType rev_eff = REVEAL_NONE;
    (void)reveal_parse_effect(buf, &rev_eff);

    if (size >= 16) {
        int32_t x, y, phase;
        memcpy(&x, data, 4);
        memcpy(&y, data + 4, 4);
        memcpy(&phase, data + 8, 4);
        int mode = (int)(data[12] & 0x0F);
        int32_t cx = (int32_t)data[13] << FIXED_SHIFT;
        int32_t cy = (int32_t)data[14] << FIXED_SHIFT;
        int32_t max_dist = ((int32_t)data[15] + 1) << FIXED_SHIFT;
        (void)termprism_fast_sin_fixed(x);
        (void)termprism_fast_dist_fixed(x, y);
        termprism_get_color(x, y, mode, cx, cy, phase, &r, &g, &b);
        apply_border_opacity_fixed(x, y, cx, cy, max_dist, FIXED_ONE / 2, &r, &g, &b);
    }
}

#ifndef FUZZ_STANDALONE
int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    static bool lut_ready = false;
    if (!lut_ready) {
        termprism_init_lut();
        lut_ready = true;
    }
    fuzz_one_input(data, size);
    return 0;
}
#else
#include <stdio.h>

int main(void) {
    termprism_init_lut();

    const char *corpus[] = {
        "", " ", "0", "-0", "0.001", "10.0", "10.0001", "32767.99999", "-32768",
        "999999999999", ".", "-.", "+.", "12.5 abc", "1e5", "#FF00AA", "#12345",
        "ZZZZZZ", "cyberpunk", "fire", "nonexistent_preset", "-9223372036854775808",
        "9223372036854775807", "   -42.25   "
    };

    for (size_t i = 0; i < sizeof(corpus) / sizeof(corpus[0]); i++) {
        fuzz_one_input((const uint8_t *)corpus[i], strlen(corpus[i]));
    }

    /* Deterministic pseudo-random mutation sweep (10,000 inputs) */
    uint32_t rng = 0x9E3779B9U;
    uint8_t mut[64];
    for (int iter = 0; iter < 10000; iter++) {
        size_t len = (size_t)((rng >> 16) % sizeof(mut));
        for (size_t j = 0; j < len; j++) {
            rng ^= rng << 13;
            rng ^= rng >> 17;
            rng ^= rng << 5;
            mut[j] = (uint8_t)(rng & 0xFFU);
        }
        fuzz_one_input(mut, len);
    }

    printf("Fuzz smoke sweep OK (10,000+ inputs)\n");
    return 0;
}
#endif
