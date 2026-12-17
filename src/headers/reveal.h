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

#ifndef REVEAL_H
#define REVEAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>
#include "terminal.h"
#include "render_core.h"
#include "render_driver.h"

typedef enum {
    REVEAL_NONE = 0,
    REVEAL_WAVES,
    REVEAL_BEAMS,
    REVEAL_RAIN,
    REVEAL_DECRYPT,
    REVEAL_MATRIX,
    REVEAL_WIPE,
    REVEAL_SCATTERED,
    REVEAL_BURN,
    REVEAL_EXPAND,
    REVEAL_MIDDLEOUT,
    REVEAL_SWEEP,
    REVEAL_PRINT,
    REVEAL_RINGS,
    REVEAL_VHSTAPE,
    REVEAL_EFFECT_COUNT
} RevealEffectType;

typedef enum {
    RCELL_HIDDEN = 0,
    RCELL_ACTIVE = 1,
    RCELL_SETTLED = 2
} RevealCellState;

typedef enum {
    RTINT_SHADER = 0,
    RTINT_FLASH,
    RTINT_WAVE_CREST,
    RTINT_BEAM_HEAD,
    RTINT_RAIN_DROP,
    RTINT_MATRIX_HEAD,
    RTINT_EMBER,
    RTINT_CIPHER,
    RTINT_DIM_GHOST,
    RTINT_VHS_GLITCH
} RevealTintMode;

typedef struct {
    wchar_t target_ch;
    wchar_t display_ch;
    uint8_t state;
    uint8_t tint_mode;
    uint8_t intensity;
    uint8_t is_visible;
    uint32_t start_ms;
    uint32_t settle_ms;
    uint32_t seed;
} RevealCell;

typedef struct {
    uint32_t start_ms;
    uint32_t fall_ms;
    int32_t trail_len;
    int32_t last_row;
    int32_t head_y_q16;
    uint32_t seed;
    uint8_t active;
} RevealCol;

typedef struct {
    uint32_t hbeam_start_ms;
    uint32_t hbeam_dur_ms;
    int32_t hbeam_x_q16;
    uint8_t hbeam_dir;
    uint8_t active;
} RevealRow;

typedef struct {
    RevealEffectType effect;
    int rows;
    int max_w;
    size_t total_cells;
    size_t visible_cells;
    size_t *row_offsets;
    size_t *row_lens;
    RevealCell *cells;
    RevealCol *cols;
    RevealRow *row_meta;
    uint32_t rng_seed;
    uint32_t duration_ms;
    uint32_t cur_ms;
    int32_t angle_fixed;
    bool unicode_glyphs;
    bool completed;
} RevealEngine;

bool reveal_parse_effect(const char *name, RevealEffectType *out_effect);
const char *reveal_effect_name(RevealEffectType effect);
RevealEffectType reveal_pick_random(uint32_t seed);

bool reveal_engine_init(RevealEngine *eng, const Content *content,
                        RevealEffectType effect, uint32_t seed,
                        int32_t angle_fixed, bool unicode_glyphs);
void reveal_engine_free(RevealEngine *eng);
uint64_t reveal_virtual_ms(uint64_t elapsed_us, int32_t speed_fixed);
void reveal_engine_step(RevealEngine *eng, uint64_t virtual_ms);

void reveal_render_line(const RevealEngine *eng, const TermprismContext *ctx,
                        int row_y, int32_t y_fixed, int32_t phase, int mode,
                        int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed,
                        RenderDriver *driver);

#endif

