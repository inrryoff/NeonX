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
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

struct PresetConfig {
    const char *name;
    int anim_mode;
    int32_t speed;
    int32_t frequency;
    int32_t angle;
    bool custom_palette;
    int32_t off_r;
    int32_t off_g;
    int32_t off_b;
    bool use_gradient;
    int gr, gg, gb; 
    int gr2, gg2, gb2; 
};

static const struct PresetConfig presets[] = {
    {"cyberpunk", 0, 19660, 32768, 2949120, true, 0, 137233, 274466, false, 0,0,0, 0,0,0},
    {"retro", 4, 13107, 52428, -65536, true, 274466, 137233, 0, false, 0,0,0, 0,0,0},
    {"matrix", 10, 6553, 78643, 5898240, false, 0,0,0, true, 0,75,20, 50,255,100},
    {"sunset", 1, 9830, 65536, -65536, false, 0,0,0, true, 216,40,80, 255,180,40},
    {"vaporwave", 3, 16384, 45875, -65536, true, 200000, 0, 300000, false, 0,0,0, 0,0,0},
    {"ocean", 6, 6553, 26214, 3276800, true, 0, 100000, 300000, false, 0,0,0, 0,0,0},
    {"forest", 2, 8192, 39321, -65536, false, 0,0,0, true, 14,77,27, 68,214,84},
    {"blood", 8, 13107, 65536, -65536, false, 0,0,0, true, 90,0,0, 238,20,30},
    {"hacker", 0, 13107, 78643, -65536, false, 0,0,0, true, 0,60,10, 40,255,80},
    {"synthwave", 3, 22937, 39321, -65536, true, 350000, 0, 150000, false, 0,0,0, 0,0,0},
    {"dracula", 1, 9830, 65536, -65536, false, 0,0,0, true, 68,24,120, 255,121,198},
    {"aurora", 5, 6553, 26214, -65536, true, 0, 180000, 320000, false, 0,0,0, 0,0,0},
    {"neon_tokyo", 4, 19660, 52428, -65536, true, 320000, 0, 280000, false, 0,0,0, 0,0,0},
    {"fire", 3, 16384, 78643, 7864320, false, 0,0,0, true, 220,30,0, 255,200,0},
    {"lava", 8, 16384, 32768, -65536, false, 0,0,0, true, 120,0,0, 220,60,0},
    {"ice", 11, 6553, 19660, -65536, false, 0,0,0, true, 20,80,160, 128,244,255},
    {"galaxy", 5,  9830, 32768, -65536, true, 80000, 0, 300000, false, 0,0,0, 0,0,0},
    {"toxic", 10, 16384, 65536, 5898240, false, 0,0,0, true, 20,110,0, 150,255,24},
    {"midnight", 0, 6553, 19660, 2621440, false, 0,0,0, true, 10,16,69, 56,104,216},
    {"rose", 1, 13107, 65536, -65536, false, 0,0,0, true, 180,20,88, 255,126,184},
    {"vapor2", 6, 19660, 45875, 3276800, true, 250000, 100000, 350000, false, 0,0,0, 0,0,0},
    {"wormhole", 12, 9830, 52428, -65536, true, 0, 200000, 380000, false, 0,0,0, 0,0,0},
    {"vortex", 12, 19660, 39321, -65536, true, 350000, 0, 200000, false, 0,0,0, 0,0,0},
    {"diamond", 13, 8192,  32768, -65536, true, 0, 274466, 137233, false, 0,0,0, 0,0,0},
    {"prism", 13, 13107, 65536, -65536, true, 274466, 0, 137233, false, 0,0,0, 0,0,0},
    {"chaos", 14, 16384, 78643, -65536, false, 0,0,0, true, 0,72,200, 64,240,255},
    {"acid", 14, 13107, 78643, -65536, false, 0,0,0, true, 32,160,16, 212,255,40},
    {"nebula", 14, 6553, 78643, -65536, false, 0,0,0, true, 120,30,210, 56,200,255},
    {"radar", 15, 13107, 39321, -65536, false, 0,0,0, true, 0,90,30, 64,255,120},
    {"scanner", 15, 19660, 52428, 2949120, false, 0,0,0, true, 10,60,150, 56,192,255},
    {"crt", 15, 8192, 32768, -65536, false, 0,0,0, true, 160,100,0, 255,224,64},
};

#define NUM_PRESETS (sizeof(presets) / sizeof(presets[0]))

static const struct PresetConfig *find_preset_entry(const char *preset) {
    if (!preset) return NULL;
    for (size_t i = 0; i < NUM_PRESETS; i++) {
        if (!strcmp(preset, presets[i].name)) {
            return &presets[i];
        }
    }
    return NULL;
}

static void apply_preset_options(const struct PresetConfig *p, struct termprism_options *opts) {
    opts->anim_mode = p->anim_mode;
    if (!opts->speed_set) opts->speed_fixed = p->speed;
    if (!opts->freq_set)  opts->freq_fixed = p->frequency;
    if (!opts->angle_set) opts->angle_fixed = p->angle;
}

bool shaders_ctx_set_preset(const char *preset, struct termprism_options *opts, TermprismContext *ctx) {
    const struct PresetConfig *p = find_preset_entry(preset);
    if (!p || !opts) return false;

    apply_preset_options(p, opts);
    opts->custom_gradient_active = false;
    if (!ctx) return true;

    termprism_ctx_set_frequency(ctx, opts->freq_fixed);
    termprism_ctx_set_gradient_angle(ctx, opts->angle_fixed);
    if (p->use_gradient) {
        termprism_ctx_set_custom_gradient(ctx, p->gr, p->gg, p->gb, p->gr2, p->gg2, p->gb2);
    } else if (p->custom_palette) {
        termprism_ctx_set_palette_offsets(ctx, p->off_r, p->off_g, p->off_b);
    } else {
        termprism_ctx_reset_palette(ctx);
    }
    return true;
}

bool shaders_set_preset(const char *preset, struct termprism_options *opts) {
    const struct PresetConfig *p = find_preset_entry(preset);
    if (!p || !opts) return false;

    apply_preset_options(p, opts);
    opts->custom_gradient_active = false;
    termprism_set_frequency(opts->freq_fixed);
    termprism_set_gradient_angle(opts->angle_fixed);
    if (p->use_gradient) {
        termprism_set_custom_gradient(p->gr, p->gg, p->gb, p->gr2, p->gg2, p->gb2);
    } else if (p->custom_palette) {
        termprism_set_palette_offsets(p->off_r, p->off_g, p->off_b);
    } else {
        termprism_reset_palette();
    }
    return true;
}
