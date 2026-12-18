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

static const char *const g_effect_names[REVEAL_EFFECT_COUNT] = {
    "none",
    "waves",
    "beams",
    "rain",
    "decrypt",
    "matrix",
    "wipe",
    "scattered",
    "burn",
    "expand",
    "middleout",
    "sweep",
    "print",
    "rings",
    "vhstape"
};

static inline char ascii_lower(char c) {
    return (c >= 'A' && c <= 'Z') ? (char)(c + ('a' - 'A')) : c;
}

static bool ascii_ieq(const char *a, const char *b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (ascii_lower(*a) != ascii_lower(*b)) return false;
        a++;
        b++;
    }
    return (*a == '\0' && *b == '\0');
}

static inline uint32_t xorshift32(uint32_t *state) {
    uint32_t x = *state;
    if (x == 0U) x = 0x9E3779B9U;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static inline uint32_t cell_hash(uint32_t seed, int x, int y) {
    uint32_t h = seed ^ ((uint32_t)x * 2654435761U) ^ ((uint32_t)y * 2246822519U);
    h ^= h >> 16;
    h *= 0x85EBCA6BU;
    h ^= h >> 13;
    h *= 0xC2B2AE35U;
    h ^= h >> 16;
    return h;
}

static inline bool is_reveal_visible(wchar_t ch) {
    return ch != L' ' && ch != L'\t' && ch != L'\r' && ch != L'\n' && ch != L'\0';
}

static inline uint8_t clamp_u8(int v) {
    if (v < 0) return 0U;
    if (v > 255) return 255U;
    return (uint8_t)v;
}

static inline int lerp_chan(int a, int b, uint8_t t) {
    return a + (((b - a) * (int)t) / 255);
}

bool reveal_parse_effect(const char *name, RevealEffectType *out_effect) {
    if (!name || !*name) return false;
    for (int i = 0; i < (int)REVEAL_EFFECT_COUNT; i++) {
        if (ascii_ieq(name, g_effect_names[i])) {
            if (out_effect) *out_effect = (RevealEffectType)i;
            return true;
        }
    }
    return false;
}

const char *reveal_effect_name(RevealEffectType effect) {
    if ((int)effect < 0 || effect >= REVEAL_EFFECT_COUNT) return "none";
    return g_effect_names[effect];
}

RevealEffectType reveal_pick_random(uint32_t seed) {
    uint32_t rng = (seed != 0U) ? seed : 0xA5A55A5AU;
    (void)xorshift32(&rng);
    uint32_t count = (uint32_t)(REVEAL_EFFECT_COUNT - 1);
    return (RevealEffectType)(1U + (xorshift32(&rng) % count));
}

uint64_t reveal_virtual_ms(uint64_t elapsed_us, int32_t speed_fixed) {
    uint64_t spd = (speed_fixed > 0) ? (uint64_t)speed_fixed : (uint64_t)13107U;
    /* Default -s 2.0 => speed_fixed 13107 => 1x real-time virtual ms */
    uint64_t secs = elapsed_us / 1000000ULL;
    uint64_t rem_us = elapsed_us % 1000000ULL;
    uint64_t ms_part = (secs * 1000ULL * spd) / 13107ULL;
    uint64_t sub_part = (rem_us * spd) / (13107ULL * 1000ULL);
    return ms_part + sub_part;
}

static void init_waves_schedule(RevealEngine *eng) {
    uint32_t diag_max = (uint32_t)(eng->max_w + eng->rows * 2);
    if (diag_max < 1U) diag_max = 1U;
    uint32_t max_end = 0U;

    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        int32_t wave_arg = (int32_t)(((uint32_t)y * 29491U) + (eng->rng_seed & 0xFFFFU));
        int32_t sin_v = termprism_fast_sin_fixed(wave_arg);
        int32_t wave_off = (sin_v * 4) / FIXED_ONE;
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            int coord = (int)x + y * 2 + wave_off;
            if (coord < 0) coord = 0;
            if ((uint32_t)coord > diag_max) coord = (int)diag_max;
            uint32_t jitter = c->seed & 0x3FU;
            uint32_t start = (uint32_t)(((uint64_t)(uint32_t)coord * 1450ULL) / (uint64_t)diag_max) + jitter;
            c->start_ms = start;
            c->settle_ms = start + 480U;
            if (c->settle_ms + 240U > max_end) max_end = c->settle_ms + 240U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_beams_schedule(RevealEngine *eng) {
    uint32_t rng = eng->rng_seed ^ 0x4245414DU;
    int r_div = (eng->rows > 1) ? (eng->rows - 1) : 1;
    int c_div = (eng->max_w > 1) ? (eng->max_w - 1) : 1;
    uint32_t max_end = 0U;

    for (int y = 0; y < eng->rows; y++) {
        uint32_t h = xorshift32(&rng);
        uint32_t band = (uint32_t)(y % 4) * 180U;
        uint32_t sweep = (uint32_t)(((uint64_t)(uint32_t)y * 780ULL) / (uint64_t)(uint32_t)r_div);
        eng->row_meta[y].hbeam_start_ms = band + sweep + (h % 90U);
        eng->row_meta[y].hbeam_dur_ms = 420U + (h % 160U);
        eng->row_meta[y].hbeam_dir = (uint8_t)(y & 1);
        uint32_t bend = eng->row_meta[y].hbeam_start_ms + eng->row_meta[y].hbeam_dur_ms;
        if (bend + 260U > max_end) max_end = bend + 260U;
    }

    for (int x = 0; x < eng->max_w; x++) {
        uint32_t h = xorshift32(&rng);
        uint32_t sweep = 320U + (uint32_t)(((uint64_t)(uint32_t)x * 920ULL) / (uint64_t)(uint32_t)c_div);
        eng->cols[x].start_ms = sweep + (h % 110U);
        eng->cols[x].fall_ms = 420U + (h % 160U);
        eng->cols[x].last_row = eng->rows - 1;
        uint32_t vend = eng->cols[x].start_ms + eng->cols[x].fall_ms;
        if (vend + 260U > max_end) max_end = vend + 260U;
    }

    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        uint32_t hb_s = eng->row_meta[y].hbeam_start_ms;
        uint32_t hb_d = eng->row_meta[y].hbeam_dur_ms;
        uint8_t dir = eng->row_meta[y].hbeam_dir;
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            size_t dist_x = (dir == 0U) ? x : ((size_t)(eng->max_w - 1) - x);
            uint32_t t_h = hb_s + (uint32_t)(((uint64_t)dist_x * (uint64_t)hb_d) / (uint64_t)(uint32_t)(eng->max_w > 0 ? eng->max_w : 1));
            uint32_t vb_s = eng->cols[x].start_ms;
            uint32_t vb_d = eng->cols[x].fall_ms;
            uint32_t t_v = vb_s + (uint32_t)(((uint64_t)(uint32_t)y * (uint64_t)vb_d) / (uint64_t)(uint32_t)(eng->rows > 0 ? eng->rows : 1));
            uint32_t t_hit = (t_h < t_v) ? t_h : t_v;
            c->start_ms = t_hit;
            c->settle_ms = t_hit + 140U;
            if (c->settle_ms + 360U > max_end) max_end = c->settle_ms + 360U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_rain_schedule(RevealEngine *eng) {
    uint32_t rng = eng->rng_seed ^ 0x5241494EU;
    uint32_t max_end = 0U;

    for (int x = 0; x < eng->max_w; x++) {
        int32_t last_vis = -1;
        for (int y = eng->rows - 1; y >= 0; y--) {
            if ((size_t)x < eng->row_lens[y] && eng->cells[eng->row_offsets[y] + (size_t)x].is_visible) {
                last_vis = y;
                break;
            }
        }
        eng->cols[x].last_row = (last_vis >= 0) ? last_vis : (eng->rows - 1);
        eng->cols[x].start_ms = xorshift32(&rng) % 900U;
        eng->cols[x].fall_ms = 720U + (xorshift32(&rng) % 520U);
        eng->cols[x].trail_len = 2 + (int32_t)(xorshift32(&rng) % 3U);
        eng->cols[x].seed = xorshift32(&rng);
    }

    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            int32_t span = eng->cols[x].last_row + 2;
            if (span < 1) span = 1;
            uint32_t t_hit = eng->cols[x].start_ms +
                (uint32_t)(((uint64_t)(uint32_t)(y + 1) * (uint64_t)eng->cols[x].fall_ms) / (uint64_t)(uint32_t)span);
            c->start_ms = t_hit;
            c->settle_ms = t_hit + 240U;
            if (c->settle_ms + 280U > max_end) max_end = c->settle_ms + 280U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_decrypt_schedule(RevealEngine *eng) {
    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            c->start_ms = c->seed % 520U;
            c->settle_ms = 800U + ((c->seed >> 8) % 1250U);
            if (c->settle_ms + 300U > max_end) max_end = c->settle_ms + 300U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_matrix_schedule(RevealEngine *eng) {
    uint32_t rng = eng->rng_seed ^ 0x4D545258U;
    uint32_t max_end = 0U;

    for (int x = 0; x < eng->max_w; x++) {
        eng->cols[x].start_ms = xorshift32(&rng) % 780U;
        eng->cols[x].fall_ms = 820U + (xorshift32(&rng) % 520U);
        eng->cols[x].trail_len = 4 + (int32_t)(xorshift32(&rng) % 5U);
        eng->cols[x].last_row = eng->rows - 1;
        eng->cols[x].seed = xorshift32(&rng);
        uint32_t cend = eng->cols[x].start_ms + eng->cols[x].fall_ms;
        if (cend + 300U > max_end) max_end = cend + 300U;
    }

    int32_t span = eng->rows + 1;
    if (span < 1) span = 1;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t t_hit = eng->cols[x].start_ms +
                (uint32_t)(((uint64_t)(uint32_t)(y + 1) * (uint64_t)eng->cols[x].fall_ms) / (uint64_t)(uint32_t)span);
            c->start_ms = t_hit;
            c->settle_ms = t_hit + 300U;
            if (c->settle_ms + 320U > max_end) max_end = c->settle_ms + 320U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_wipe_schedule(RevealEngine *eng) {
    int64_t dx = 256;
    int64_t dy = 128;
    if (eng->angle_fixed >= 0) {
        int32_t rad = FIXED_MUL(eng->angle_fixed, DEG_TO_RAD_FIXED);
        int32_t c_val = termprism_fast_sin_fixed(rad + FIXED_PI_2);
        int32_t s_val = termprism_fast_sin_fixed(rad);
        dx = (int64_t)c_val >> 8;
        dy = (int64_t)s_val >> 8;
        if (dx == 0 && dy == 0) dx = 256;
    }

    int64_t corners[4] = {
        0,
        (int64_t)(eng->max_w - 1) * dx,
        (int64_t)(eng->rows - 1) * dy,
        (int64_t)(eng->max_w - 1) * dx + (int64_t)(eng->rows - 1) * dy
    };
    int64_t min_p = corners[0];
    int64_t max_p = corners[0];
    for (int k = 1; k < 4; k++) {
        if (corners[k] < min_p) min_p = corners[k];
        if (corners[k] > max_p) max_p = corners[k];
    }
    int64_t span = max_p - min_p;
    if (span <= 0) span = 1;

    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            int64_t p = (int64_t)x * dx + (int64_t)y * dy;
            uint64_t off = (uint64_t)(p - min_p);
            uint32_t start = (uint32_t)((off * 1350ULL) / (uint64_t)span);
            c->start_ms = start;
            c->settle_ms = start + 300U;
            if (c->settle_ms + 220U > max_end) max_end = c->settle_ms + 220U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_scattered_schedule(RevealEngine *eng) {
    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t start = c->seed % 850U;
            uint32_t dur = 520U + ((c->seed >> 10) % 360U);
            c->start_ms = start;
            c->settle_ms = start + dur;
            if (c->settle_ms + 260U > max_end) max_end = c->settle_ms + 260U;
        }
    }
    eng->duration_ms = max_end;
}

static uint32_t burn_min_dist(size_t x, int y, const int fx[3], const int fy[3]) {
    uint32_t best = UINT32_MAX;
    for (int k = 0; k < 3; k++) {
        uint32_t adx = (uint32_t)((int)x > fx[k] ? (int)x - fx[k] : fx[k] - (int)x);
        uint32_t ady = (uint32_t)(y > fy[k] ? y - fy[k] : fy[k] - y);
        uint32_t d = adx + ady * 2U;
        if (d < best) best = d;
    }
    return best;
}

static uint32_t burn_find_max_dist(const RevealEngine *eng, const int fx[3], const int fy[3]) {
    uint32_t max_dist = 1U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            const RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t best = burn_min_dist(x, y, fx, fy);
            if (best > max_dist) max_dist = best;
        }
    }
    return max_dist;
}

static void init_burn_schedule(RevealEngine *eng) {
    uint32_t rng = eng->rng_seed ^ 0x4255524EU;
    int fx[3], fy[3];
    int w = (eng->max_w > 0) ? eng->max_w : 1;
    int h = (eng->rows > 0) ? eng->rows : 1;
    uint32_t y_span = (uint32_t)((h - (h / 2) > 0) ? (h - (h / 2)) : 1);
    for (int k = 0; k < 3; k++) {
        fx[k] = (int)(xorshift32(&rng) % (uint32_t)w);
        fy[k] = (h / 2) + (int)(xorshift32(&rng) % y_span);
    }

    uint32_t max_dist = burn_find_max_dist(eng, fx, fy);
    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t best = burn_min_dist(x, y, fx, fy);
            uint32_t start = (uint32_t)(((uint64_t)best * 1200ULL) / (uint64_t)max_dist) + (c->seed & 0x7FU);
            c->start_ms = start;
            c->settle_ms = start + 520U;
            if (c->settle_ms + 360U > max_end) max_end = c->settle_ms + 360U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_expand_schedule(RevealEngine *eng) {
    int cx = eng->max_w / 2;
    int cy = eng->rows / 2;
    uint32_t max_dist = 1U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        uint32_t ady = (uint32_t)(y > cy ? y - cy : cy - y) * 2U;
        for (size_t x = 0; x < len; x++) {
            if (!eng->cells[eng->row_offsets[y] + x].is_visible) continue;
            uint32_t adx = (uint32_t)((int)x > cx ? (int)x - cx : cx - (int)x);
            uint32_t d = termprism_isqrt64((uint64_t)adx * (uint64_t)adx + (uint64_t)ady * (uint64_t)ady);
            if (d > max_dist) max_dist = d;
        }
    }
    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        uint32_t ady = (uint32_t)(y > cy ? y - cy : cy - y) * 2U;
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t adx = (uint32_t)((int)x > cx ? (int)x - cx : cx - (int)x);
            uint32_t d = termprism_isqrt64((uint64_t)adx * (uint64_t)adx + (uint64_t)ady * (uint64_t)ady);
            uint32_t start = (uint32_t)(((uint64_t)d * 1150ULL) / (uint64_t)max_dist) + (c->seed & 0x3FU);
            c->start_ms = start;
            c->settle_ms = start + 380U;
            if (c->settle_ms + 240U > max_end) max_end = c->settle_ms + 240U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_middleout_schedule(RevealEngine *eng) {
    int cx = eng->max_w / 2;
    int cy = eng->rows / 2;
    uint32_t max_dx = (uint32_t)(cx > 0 ? cx : 1);
    uint32_t max_dy = (uint32_t)(cy > 0 ? cy : 1);
    uint32_t max_end = 0U;

    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        uint32_t ady = (uint32_t)(y > cy ? y - cy : cy - y);
        uint32_t t_vert = (uint32_t)(((uint64_t)ady * 760ULL) / (uint64_t)max_dy);
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t adx = (uint32_t)((int)x > cx ? (int)x - cx : cx - (int)x);
            uint32_t t_horiz = (uint32_t)(((uint64_t)adx * 580ULL) / (uint64_t)max_dx);
            uint32_t start = (ady == 0U) ? t_horiz : (360U + t_vert + (t_horiz / 3U));
            c->start_ms = start;
            c->settle_ms = start + 300U;
            if (c->settle_ms + 260U > max_end) max_end = c->settle_ms + 260U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_sweep_schedule(RevealEngine *eng) {
    uint32_t span = (uint32_t)(eng->max_w > 1 ? eng->max_w - 1 : 1);
    uint32_t max_end = 0U;

    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t t_fwd = (uint32_t)(((uint64_t)x * 740ULL) / (uint64_t)span);
            uint32_t rev_off = 740U - (t_fwd > 740U ? 740U : t_fwd);
            uint32_t t_rev = 820U + rev_off;
            c->start_ms = t_fwd;
            c->settle_ms = t_rev + 220U;
            if (c->settle_ms + 220U > max_end) max_end = c->settle_ms + 220U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_print_schedule(RevealEngine *eng) {
    uint64_t total_vis = (eng->visible_cells > 0) ? (uint64_t)eng->visible_cells : 1ULL;
    uint64_t total_print_ms = total_vis * 18ULL;
    if (total_print_ms < 700ULL) total_print_ms = 700ULL;
    if (total_print_ms > 2000ULL) total_print_ms = 2000ULL;

    uint64_t seq = 0ULL;
    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t start = (uint32_t)((seq * total_print_ms) / total_vis);
            c->start_ms = start;
            c->settle_ms = start + 120U;
            if (c->settle_ms + 200U > max_end) max_end = c->settle_ms + 200U;
            seq++;
        }
    }
    eng->duration_ms = max_end;
}

static uint32_t cell_spin_phase(int dx, int dy) {
    uint32_t adx = (uint32_t)(dx >= 0 ? dx : -dx);
    uint32_t ady = (uint32_t)(dy >= 0 ? dy : -dy);
    if (adx == 0U && ady == 0U) return 0U;
    uint32_t oct = (adx >= ady) ? ((ady * 128U) / adx) : (256U - (adx * 128U) / ady);
    if (dx < 0 && dy >= 0) oct = 512U - oct;
    else if (dx < 0 && dy < 0) oct = 512U + oct;
    else if (dx >= 0 && dy < 0) oct = 1024U - oct;
    return oct & 0x3FFU;
}

static void init_rings_schedule(RevealEngine *eng) {
    int cx = eng->max_w / 2;
    int cy = eng->rows / 2;
    uint32_t max_dist = 1U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        uint32_t ady = (uint32_t)(y > cy ? y - cy : cy - y) * 2U;
        for (size_t x = 0; x < len; x++) {
            if (!eng->cells[eng->row_offsets[y] + x].is_visible) continue;
            uint32_t adx = (uint32_t)((int)x > cx ? (int)x - cx : cx - (int)x);
            uint32_t d = termprism_isqrt64((uint64_t)adx * (uint64_t)adx + (uint64_t)ady * (uint64_t)ady);
            if (d > max_dist) max_dist = d;
        }
    }
    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        int dy = (y - cy) * 2;
        uint32_t ady = (uint32_t)(dy >= 0 ? dy : -dy);
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            int dx = (int)x - cx;
            uint32_t adx = (uint32_t)(dx >= 0 ? dx : -dx);
            uint32_t d = termprism_isqrt64((uint64_t)adx * (uint64_t)adx + (uint64_t)ady * (uint64_t)ady);
            uint32_t spin = (cell_spin_phase(dx, dy) + d * 48U) & 0xFFU;
            uint32_t start = (uint32_t)(((uint64_t)d * 1120ULL) / (uint64_t)max_dist) + ((spin * 180U) >> 8);
            c->start_ms = start;
            c->settle_ms = start + 440U;
            if (c->settle_ms + 240U > max_end) max_end = c->settle_ms + 240U;
        }
    }
    eng->duration_ms = max_end;
}

static void init_vhstape_schedule(RevealEngine *eng) {
    int r_div = (eng->rows > 1) ? (eng->rows - 1) : 1;
    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        uint32_t rh = cell_hash(eng->rng_seed ^ 0x56485354U, 0, y);
        uint32_t rstart = (uint32_t)(((uint64_t)(uint32_t)y * 920ULL) / (uint64_t)(uint32_t)r_div) + (rh % 220U);
        uint32_t rdur = 340U + ((rh >> 8) % 160U);
        eng->row_meta[y].hbeam_start_ms = rstart;
        eng->row_meta[y].hbeam_dur_ms = rdur;

        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            c->start_ms = rstart + (c->seed % 90U);
            c->settle_ms = rstart + rdur;
            if (c->settle_ms + 260U > max_end) max_end = c->settle_ms + 260U;
        }
    }
    eng->duration_ms = max_end;
}

typedef void (*RevealInitFn)(RevealEngine *eng);

static const RevealInitFn g_init_fns[REVEAL_EFFECT_COUNT] = {
    [REVEAL_WAVES]     = init_waves_schedule,
    [REVEAL_BEAMS]     = init_beams_schedule,
    [REVEAL_RAIN]      = init_rain_schedule,
    [REVEAL_DECRYPT]   = init_decrypt_schedule,
    [REVEAL_MATRIX]    = init_matrix_schedule,
    [REVEAL_WIPE]      = init_wipe_schedule,
    [REVEAL_SCATTERED] = init_scattered_schedule,
    [REVEAL_BURN]      = init_burn_schedule,
    [REVEAL_EXPAND]    = init_expand_schedule,
    [REVEAL_MIDDLEOUT] = init_middleout_schedule,
    [REVEAL_SWEEP]     = init_sweep_schedule,
    [REVEAL_PRINT]     = init_print_schedule,
    [REVEAL_RINGS]     = init_rings_schedule,
    [REVEAL_VHSTAPE]   = init_vhstape_schedule
};

static bool reveal_measure_grid(RevealEngine *eng, const Content *content) {
    size_t total = 0;
    int max_w = 0;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = content->line_lens[y];
        if (len > SIZE_MAX - total) return false;
        total += len;
        if ((int)len > max_w) max_w = (int)len;
    }
    eng->total_cells = total;
    eng->max_w = max_w;
    return true;
}

static bool reveal_alloc_grid(RevealEngine *eng) {
    size_t col_cap = (size_t)(eng->max_w > 0 ? eng->max_w : 1);
    eng->row_offsets = calloc((size_t)eng->rows, sizeof(size_t));
    eng->row_lens = calloc((size_t)eng->rows, sizeof(size_t));
    eng->cells = calloc(eng->total_cells, sizeof(RevealCell));
    eng->cols = calloc(col_cap, sizeof(RevealCol));
    eng->row_meta = calloc((size_t)eng->rows, sizeof(RevealRow));
    if (!eng->row_offsets || !eng->row_lens || !eng->cells || !eng->cols || !eng->row_meta) {
        reveal_engine_free(eng);
        return false;
    }
    return true;
}

static void reveal_populate_grid(RevealEngine *eng, const Content *content) {
    size_t cursor = 0;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = content->line_lens[y];
        const wchar_t *line = content->lines[y];
        eng->row_offsets[y] = cursor;
        eng->row_lens[y] = len;
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[cursor + x];
            wchar_t ch = line ? line[x] : L' ';
            c->target_ch = ch;
            c->seed = cell_hash(eng->rng_seed, (int)x, y);
            c->is_visible = is_reveal_visible(ch) ? 1U : 0U;
            c->tint_mode = RTINT_SHADER;
            c->intensity = 0;
            if (c->is_visible) {
                eng->visible_cells++;
                c->state = RCELL_HIDDEN;
                c->display_ch = L' ';
            } else {
                c->state = RCELL_SETTLED;
                c->display_ch = ch;
            }
        }
        cursor += len;
    }
}

bool reveal_engine_init(RevealEngine *eng, const Content *content,
                        RevealEffectType effect, uint32_t seed,
                        int32_t angle_fixed, bool unicode_glyphs) {
    if (!eng || !content || effect <= REVEAL_NONE || effect >= REVEAL_EFFECT_COUNT) return false;
    memset(eng, 0, sizeof(*eng));
    eng->effect = effect;
    eng->rows = content->count;
    eng->rng_seed = (seed != 0U) ? seed : 0x9E3779B9U;
    eng->angle_fixed = angle_fixed;
    eng->unicode_glyphs = unicode_glyphs;

    if (eng->rows <= 0) { eng->completed = true; return true; }
    if (!reveal_measure_grid(eng, content)) return false;
    if (eng->total_cells == 0) { eng->completed = true; return true; }
    if (!reveal_alloc_grid(eng)) return false;

    reveal_populate_grid(eng, content);
    if (eng->visible_cells == 0) {
        eng->completed = true;
        eng->duration_ms = 0;
        return true;
    }
    if (g_init_fns[effect]) g_init_fns[effect](eng);
    reveal_engine_step(eng, 0);
    return true;
}

void reveal_engine_free(RevealEngine *eng) {
    if (!eng) return;
    free(eng->row_offsets);
    free(eng->row_lens);
    free(eng->cells);
    free(eng->cols);
    free(eng->row_meta);
    memset(eng, 0, sizeof(*eng));
}

static wchar_t pick_wave_glyph(uint32_t pct_1000, bool unicode) {
    if (unicode) {
        static const wchar_t u_wave[] = L"▁▂▃▄▅▆▇█▇▆▅▄▃▂";
        size_t n = sizeof(u_wave) / sizeof(u_wave[0]) - 1U;
        size_t idx = (size_t)((pct_1000 * (uint32_t)(n - 1U)) / 1000U);
        return u_wave[idx < n ? idx : n - 1U];
    }
    static const wchar_t a_wave[] = L".:-=+*#%@%#*+=-:.";
    size_t n = sizeof(a_wave) / sizeof(a_wave[0]) - 1U;
    size_t idx = (size_t)((pct_1000 * (uint32_t)(n - 1U)) / 1000U);
    return a_wave[idx < n ? idx : n - 1U];
}

static wchar_t pick_cipher_glyph(uint32_t seed, uint32_t frame_tick) {
    static const wchar_t cipher[] = L"!@#$%^&*?+-=<>[]{}0123456789ABCDEF";
    size_t n = sizeof(cipher) / sizeof(cipher[0]) - 1U;
    uint32_t mix = seed ^ (frame_tick * 2654435761U);
    return cipher[mix % (uint32_t)n];
}

static wchar_t pick_matrix_glyph(uint32_t seed, uint32_t frame_tick, bool unicode) {
    if (unicode) {
        static const wchar_t u_mtx[] = L"ｱｲｳｴｵｶｷｸｹｺｻｼｽｾｿﾀﾁﾂﾃﾄﾅﾆﾇﾈﾉﾊﾋﾌﾍﾎﾏﾐﾑﾒﾓﾔﾕﾖﾗﾘﾙﾚﾛﾜﾝ0123456789Z";
        size_t n = sizeof(u_mtx) / sizeof(u_mtx[0]) - 1U;
        uint32_t mix = seed ^ (frame_tick * 2246822519U);
        return u_mtx[mix % (uint32_t)n];
    }
    static const wchar_t a_mtx[] = L"0123456789ABCDEF#@$%&*+:=Z";
    size_t n = sizeof(a_mtx) / sizeof(a_mtx[0]) - 1U;
    uint32_t mix = seed ^ (frame_tick * 2246822519U);
    return a_mtx[mix % (uint32_t)n];
}

static wchar_t pick_wipe_glyph(uint32_t pct_1000, bool unicode) {
    if (unicode) {
        static const wchar_t u_wipe[] = L" ░▒▓█";
        size_t n = sizeof(u_wipe) / sizeof(u_wipe[0]) - 1U;
        size_t idx = (size_t)((pct_1000 * (uint32_t)(n - 1U)) / 1000U);
        return u_wipe[idx < n ? idx : n - 1U];
    }
    static const wchar_t a_wipe[] = L" .:-=#";
    size_t n = sizeof(a_wipe) / sizeof(a_wipe[0]) - 1U;
    size_t idx = (size_t)((pct_1000 * (uint32_t)(n - 1U)) / 1000U);
    return a_wipe[idx < n ? idx : n - 1U];
}

static wchar_t pick_scatter_glyph(uint32_t seed, uint32_t frame_tick, bool unicode) {
    if (unicode) {
        static const wchar_t u_sc[] = L"⠁⠂⠄⠈⠐⠠⡀⢀⣀⣤⣶⣿";
        size_t n = sizeof(u_sc) / sizeof(u_sc[0]) - 1U;
        uint32_t mix = seed ^ (frame_tick * 1103515245U);
        return u_sc[mix % (uint32_t)n];
    }
    static const wchar_t a_sc[] = L".,:;~^*+oO@#";
    size_t n = sizeof(a_sc) / sizeof(a_sc[0]) - 1U;
    uint32_t mix = seed ^ (frame_tick * 1103515245U);
    return a_sc[mix % (uint32_t)n];
}

static wchar_t pick_ember_glyph(uint32_t seed, uint32_t frame_tick) {
    static const wchar_t ember[] = L".,:;+*^#@";
    size_t n = sizeof(ember) / sizeof(ember[0]) - 1U;
    uint32_t mix = seed ^ (frame_tick * 747796405U);
    return ember[mix % (uint32_t)n];
}

static wchar_t pick_expand_glyph(uint32_t pct_1000, bool unicode) {
    if (unicode) {
        static const wchar_t u_exp[] = L"·∘○◎●";
        size_t n = sizeof(u_exp) / sizeof(u_exp[0]) - 1U;
        size_t idx = (size_t)((pct_1000 * (uint32_t)(n - 1U)) / 1000U);
        return u_exp[idx < n ? idx : n - 1U];
    }
    static const wchar_t a_exp[] = L".oO*@";
    size_t n = sizeof(a_exp) / sizeof(a_exp[0]) - 1U;
    size_t idx = (size_t)((pct_1000 * (uint32_t)(n - 1U)) / 1000U);
    return a_exp[idx < n ? idx : n - 1U];
}

static wchar_t pick_ring_glyph(uint32_t seed, uint32_t frame_tick, bool unicode) {
    if (unicode) {
        static const wchar_t u_ring[] = L"◌◎●◉";
        size_t n = sizeof(u_ring) / sizeof(u_ring[0]) - 1U;
        return u_ring[(seed + frame_tick) % (uint32_t)n];
    }
    static const wchar_t a_ring[] = L".o*O";
    size_t n = sizeof(a_ring) / sizeof(a_ring[0]) - 1U;
    return a_ring[(seed + frame_tick) % (uint32_t)n];
}

static wchar_t pick_vhs_glyph(uint32_t seed, uint32_t frame_tick, bool unicode) {
    if (unicode) {
        static const wchar_t u_vhs[] = L"░▒▓█─━=";
        size_t n = sizeof(u_vhs) / sizeof(u_vhs[0]) - 1U;
        uint32_t mix = seed ^ (frame_tick * 1664525U);
        return u_vhs[mix % (uint32_t)n];
    }
    static const wchar_t a_vhs[] = L"=-~:#*";
    size_t n = sizeof(a_vhs) / sizeof(a_vhs[0]) - 1U;
    uint32_t mix = seed ^ (frame_tick * 1664525U);
    return a_vhs[mix % (uint32_t)n];
}

static void active_waves(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)t;
    c->display_ch = (pct > 750U) ? c->target_ch : pick_wave_glyph(pct, eng->unicode_glyphs);
    c->tint_mode = RTINT_WAVE_CREST;
    c->intensity = clamp_u8(255 - (int)(pct / 8U));
}

static void active_beams(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)t;
    c->display_ch = (pct < 350U) ? (eng->unicode_glyphs ? L'█' : L'#') : c->target_ch;
    c->tint_mode = RTINT_BEAM_HEAD;
    c->intensity = 255U;
}

static void active_rain(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)eng; (void)t;
    c->display_ch = (pct >= 450U) ? c->target_ch : ((pct < 200U) ? L'o' : L'*');
    c->tint_mode = RTINT_RAIN_DROP;
    c->intensity = clamp_u8(255 - (int)(pct / 10U));
}

static void active_decrypt(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)eng; (void)pct;
    c->display_ch = pick_cipher_glyph(c->seed, t / 45U);
    c->tint_mode = RTINT_CIPHER;
    c->intensity = 220U;
}

static void active_matrix(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    c->display_ch = (pct >= 750U) ? c->target_ch : pick_matrix_glyph(c->seed, t / 55U, eng->unicode_glyphs);
    c->tint_mode = RTINT_MATRIX_HEAD;
    c->intensity = (pct < 250U) ? 255U : clamp_u8(230 - (int)(pct / 10U));
}

static void active_wipe(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)t;
    c->display_ch = (pct > 650U) ? c->target_ch : pick_wipe_glyph(pct, eng->unicode_glyphs);
    c->tint_mode = RTINT_FLASH;
    c->intensity = clamp_u8(240 - (int)(pct / 8U));
}

static void active_scattered(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    c->display_ch = (pct > 760U) ? c->target_ch : pick_scatter_glyph(c->seed, t / 45U, eng->unicode_glyphs);
    c->tint_mode = RTINT_FLASH;
    c->intensity = clamp_u8(160 + (int)(pct / 11U));
}

static void active_burn(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)eng;
    c->display_ch = (pct > 700U) ? c->target_ch : pick_ember_glyph(c->seed, t / 50U);
    c->tint_mode = RTINT_EMBER;
    c->intensity = clamp_u8((int)(pct * 255U / 1000U));
}

static void active_expand(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)t;
    c->display_ch = (pct >= 720U) ? c->target_ch : pick_expand_glyph(pct, eng->unicode_glyphs);
    c->tint_mode = RTINT_WAVE_CREST;
    c->intensity = clamp_u8(255 - (int)(pct / 10U));
}

static void active_middleout(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)t;
    if (pct < 400U) {
        c->display_ch = eng->unicode_glyphs ? L'─' : L'-';
    } else if (pct < 700U) {
        c->display_ch = eng->unicode_glyphs ? L'█' : L'#';
    } else {
        c->display_ch = c->target_ch;
    }
    c->tint_mode = RTINT_BEAM_HEAD;
    c->intensity = 255U;
}

static void active_sweep(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)pct;
    uint32_t rev_start = (c->settle_ms > 220U) ? (c->settle_ms - 220U) : c->start_ms;
    if (t < c->start_ms + 90U) {
        c->display_ch = eng->unicode_glyphs ? L'▌' : L'|';
        c->tint_mode = RTINT_FLASH;
        c->intensity = 220U;
    } else if (t < rev_start) {
        c->display_ch = c->target_ch;
        c->tint_mode = RTINT_DIM_GHOST;
        c->intensity = 185U;
    } else {
        c->display_ch = c->target_ch;
        c->tint_mode = RTINT_FLASH;
        c->intensity = 255U;
    }
}

static void active_print(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    (void)t;
    c->display_ch = (pct < 450U) ? (eng->unicode_glyphs ? L'█' : L'_') : c->target_ch;
    c->tint_mode = RTINT_FLASH;
    c->intensity = (pct < 450U) ? 255U : 190U;
}

static void active_rings(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    c->display_ch = (pct >= 720U) ? c->target_ch : pick_ring_glyph(c->seed, t / 40U, eng->unicode_glyphs);
    c->tint_mode = RTINT_WAVE_CREST;
    c->intensity = clamp_u8(240 - (int)(pct / 9U));
}

static void active_vhstape(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct) {
    c->display_ch = (pct >= 780U) ? c->target_ch : pick_vhs_glyph(c->seed, t / 35U, eng->unicode_glyphs);
    c->tint_mode = RTINT_VHS_GLITCH;
    c->intensity = clamp_u8(245 - (int)(pct / 8U));
}

typedef void (*RevealCellStepFn)(const RevealEngine *eng, RevealCell *c, uint32_t t, uint32_t pct);

static const RevealCellStepFn g_step_fns[REVEAL_EFFECT_COUNT] = {
    [REVEAL_WAVES]     = active_waves,
    [REVEAL_BEAMS]     = active_beams,
    [REVEAL_RAIN]      = active_rain,
    [REVEAL_DECRYPT]   = active_decrypt,
    [REVEAL_MATRIX]    = active_matrix,
    [REVEAL_WIPE]      = active_wipe,
    [REVEAL_SCATTERED] = active_scattered,
    [REVEAL_BURN]      = active_burn,
    [REVEAL_EXPAND]    = active_expand,
    [REVEAL_MIDDLEOUT] = active_middleout,
    [REVEAL_SWEEP]     = active_sweep,
    [REVEAL_PRINT]     = active_print,
    [REVEAL_RINGS]     = active_rings,
    [REVEAL_VHSTAPE]   = active_vhstape
};

typedef struct {
    uint8_t mode;
    uint16_t cool_ms;
} RevealCoolMeta;

static const RevealCoolMeta g_cool_meta[REVEAL_EFFECT_COUNT] = {
    [REVEAL_NONE]      = { RTINT_SHADER,      280U },
    [REVEAL_WAVES]     = { RTINT_WAVE_CREST,  220U },
    [REVEAL_BEAMS]     = { RTINT_BEAM_HEAD,   340U },
    [REVEAL_RAIN]      = { RTINT_RAIN_DROP,   260U },
    [REVEAL_DECRYPT]   = { RTINT_FLASH,       280U },
    [REVEAL_MATRIX]    = { RTINT_MATRIX_HEAD, 300U },
    [REVEAL_WIPE]      = { RTINT_FLASH,       200U },
    [REVEAL_SCATTERED] = { RTINT_FLASH,       240U },
    [REVEAL_BURN]      = { RTINT_EMBER,       340U },
    [REVEAL_EXPAND]    = { RTINT_WAVE_CREST,  240U },
    [REVEAL_MIDDLEOUT] = { RTINT_BEAM_HEAD,   260U },
    [REVEAL_SWEEP]     = { RTINT_FLASH,       220U },
    [REVEAL_PRINT]     = { RTINT_FLASH,       180U },
    [REVEAL_RINGS]     = { RTINT_WAVE_CREST,  240U },
    [REVEAL_VHSTAPE]   = { RTINT_VHS_GLITCH,  260U }
};

static void step_cell_visible(const RevealEngine *eng, RevealCell *c, uint32_t t, bool *all_done) {
    if (t < c->start_ms) {
        c->state = RCELL_HIDDEN;
        c->display_ch = L' ';
        c->tint_mode = RTINT_SHADER;
        c->intensity = 0;
        *all_done = false;
        return;
    }

    if (t < c->settle_ms) {
        *all_done = false;
        c->state = RCELL_ACTIVE;
        uint32_t anim_dur = (c->settle_ms > c->start_ms) ? (c->settle_ms - c->start_ms) : 1U;
        uint32_t pct = (uint32_t)(((uint64_t)(t - c->start_ms) * 1000ULL) / (uint64_t)anim_dur);
        if (eng->effect > REVEAL_NONE && eng->effect < REVEAL_EFFECT_COUNT && g_step_fns[eng->effect]) {
            g_step_fns[eng->effect](eng, c, t, pct);
        }
        return;
    }

    c->state = RCELL_SETTLED;
    c->display_ch = c->target_ch;
    uint32_t post = t - c->settle_ms;
    const RevealCoolMeta *meta = &g_cool_meta[eng->effect < REVEAL_EFFECT_COUNT ? eng->effect : REVEAL_NONE];
    uint32_t cool_ms = meta->cool_ms > 0U ? (uint32_t)meta->cool_ms : 200U;
    if (post >= cool_ms) {
        c->tint_mode = RTINT_SHADER;
        c->intensity = 0;
    } else {
        *all_done = false;
        c->tint_mode = meta->mode;
        c->intensity = clamp_u8((int)(220U - ((post * 220U) / cool_ms)));
    }
}

static void overlay_rain_matrix_particles(RevealEngine *eng, uint32_t t, bool *all_done) {
    uint32_t tick = t / 55U;
    for (int x = 0; x < eng->max_w; x++) {
        RevealCol *col = &eng->cols[x];
        if (t < col->start_ms || t > col->start_ms + col->fall_ms) continue;
        *all_done = false;
        uint32_t el = t - col->start_ms;
        int32_t span = (col->last_row + 2 > 0) ? (col->last_row + 2) : 1;
        int32_t head_row = -1 + (int32_t)(((uint64_t)el * (uint64_t)(uint32_t)span) / (uint64_t)col->fall_ms);
        for (int32_t dy = 0; dy <= col->trail_len; dy++) {
            int32_t ry = head_row - dy;
            if (ry < 0 || ry >= eng->rows || (size_t)x >= eng->row_lens[ry]) continue;
            RevealCell *c = &eng->cells[eng->row_offsets[ry] + (size_t)x];
            if (c->is_visible) continue;
            if (eng->effect == REVEAL_RAIN) {
                c->display_ch = (dy == 0) ? L'o' : (eng->unicode_glyphs ? L'│' : L'|');
                c->tint_mode = RTINT_RAIN_DROP;
                c->intensity = clamp_u8(255 - dy * 55);
            } else {
                c->display_ch = pick_matrix_glyph(col->seed ^ (uint32_t)ry, tick, eng->unicode_glyphs);
                c->tint_mode = RTINT_MATRIX_HEAD;
                c->intensity = (dy == 0) ? 255U : clamp_u8(210 - dy * 35);
            }
        }
    }
}

static void overlay_hbeam_row(RevealEngine *eng, int y, uint32_t t, bool *all_done) {
    const RevealRow *rm = &eng->row_meta[y];
    if (t < rm->hbeam_start_ms || t > rm->hbeam_start_ms + rm->hbeam_dur_ms) return;
    *all_done = false;
    int w = eng->max_w > 0 ? eng->max_w : 1;
    int pos_x = (int)(((uint64_t)(t - rm->hbeam_start_ms) * (uint64_t)(uint32_t)w) / (uint64_t)rm->hbeam_dur_ms);
    if (rm->hbeam_dir != 0U) pos_x = (w - 1) - pos_x;
    for (int d = -2; d <= 0; d++) {
        int rx = (rm->hbeam_dir == 0U) ? (pos_x + d) : (pos_x - d);
        if (rx < 0 || (size_t)rx >= eng->row_lens[y]) continue;
        RevealCell *c = &eng->cells[eng->row_offsets[y] + (size_t)rx];
        if (!c->is_visible) {
            c->display_ch = eng->unicode_glyphs ? L'━' : L'-';
            c->tint_mode = RTINT_BEAM_HEAD;
            c->intensity = (d == 0) ? 255U : clamp_u8(210 + d * 60);
        }
    }
}

static void overlay_vbeam_col(RevealEngine *eng, int x, uint32_t t, bool *all_done) {
    const RevealCol *col = &eng->cols[x];
    if (t < col->start_ms || t > col->start_ms + col->fall_ms) return;
    *all_done = false;
    int h = eng->rows > 0 ? eng->rows : 1;
    int pos_y = (int)(((uint64_t)(t - col->start_ms) * (uint64_t)(uint32_t)h) / (uint64_t)col->fall_ms);
    for (int d = -1; d <= 0; d++) {
        int ry = pos_y + d;
        if (ry < 0 || ry >= eng->rows || (size_t)x >= eng->row_lens[ry]) continue;
        RevealCell *c = &eng->cells[eng->row_offsets[ry] + (size_t)x];
        if (!c->is_visible) {
            c->display_ch = eng->unicode_glyphs ? L'┃' : L'|';
            c->tint_mode = RTINT_BEAM_HEAD;
            c->intensity = (d == 0) ? 255U : 170U;
        }
    }
}

static void overlay_beam_particles(RevealEngine *eng, uint32_t t, bool *all_done) {
    for (int y = 0; y < eng->rows; y++) overlay_hbeam_row(eng, y, t, all_done);
    for (int x = 0; x < eng->max_w; x++) overlay_vbeam_col(eng, x, t, all_done);
}

static void overlay_vhs_particles(RevealEngine *eng, uint32_t t, bool *all_done) {
    uint32_t tick = t / 40U;
    for (int y = 0; y < eng->rows; y++) {
        RevealRow *rm = &eng->row_meta[y];
        if (t < rm->hbeam_start_ms || t > rm->hbeam_start_ms + rm->hbeam_dur_ms) continue;
        *all_done = false;
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (c->is_visible) continue;
            if (((c->seed ^ (tick * 747796405U)) % 17U) == 0U) {
                c->display_ch = eng->unicode_glyphs ? L'░' : L'~';
                c->tint_mode = RTINT_VHS_GLITCH;
                c->intensity = 190U;
            }
        }
    }
}

static void overlay_space_particles(RevealEngine *eng, uint32_t t, bool *all_done) {
    if (t >= eng->duration_ms) return;
    if (eng->effect == REVEAL_RAIN || eng->effect == REVEAL_MATRIX) {
        overlay_rain_matrix_particles(eng, t, all_done);
    } else if (eng->effect == REVEAL_BEAMS) {
        overlay_beam_particles(eng, t, all_done);
    } else if (eng->effect == REVEAL_VHSTAPE) {
        overlay_vhs_particles(eng, t, all_done);
    }
}

void reveal_engine_step(RevealEngine *eng, uint64_t virtual_ms) {
    if (!eng || eng->effect <= REVEAL_NONE || !eng->cells) return;
    uint32_t t = (virtual_ms > (uint64_t)UINT32_MAX) ? UINT32_MAX : (uint32_t)virtual_ms;
    eng->cur_ms = t;
    bool all_done = (t >= eng->duration_ms);

    for (size_t i = 0; i < eng->total_cells; i++) {
        RevealCell *c = &eng->cells[i];
        if (!c->is_visible) {
            c->state = RCELL_SETTLED;
            c->display_ch = c->target_ch;
            c->tint_mode = RTINT_SHADER;
            c->intensity = 0;
        } else {
            step_cell_visible(eng, c, t, &all_done);
        }
    }

    overlay_space_particles(eng, t, &all_done);
    eng->completed = all_done;
}

static void tint_rgb_mix(int *r, int *g, int *b, int tr, int tg, int tb, uint8_t intensity) {
    *r = lerp_chan(*r, tr, intensity);
    *g = lerp_chan(*g, tg, intensity);
    *b = lerp_chan(*b, tb, intensity);
}

static void tint_ember_rgb(uint8_t intensity, int *r, int *g, int *b) {
    if (intensity < 128U) {
        tint_rgb_mix(r, g, b, 255, 80, 12, (uint8_t)(intensity * 2U));
        return;
    }
    uint8_t k = (uint8_t)((intensity - 128U) * 2U);
    *r = 255;
    *g = lerp_chan(95, 240, k);
    *b = lerp_chan(15, 130, k);
}

typedef struct {
    uint8_t thresh;
    int r_lo, g_lo, b_lo;
    int r_hi, g_hi, b_hi;
} RevealTintTarget;

static const RevealTintTarget g_tint_targets[] = {
    [RTINT_FLASH]       = {255U, 255, 255, 255, 255, 255, 255},
    [RTINT_WAVE_CREST]  = {180U,  24, 195, 255, 205, 250, 255},
    [RTINT_BEAM_HEAD]   = {190U,  70, 225, 255, 235, 255, 255},
    [RTINT_RAIN_DROP]   = {210U,  65, 175, 255, 215, 245, 255},
    [RTINT_MATRIX_HEAD] = {235U,   0, 255,  95, 210, 255, 210},
    [RTINT_CIPHER]      = {255U,  80, 255, 175,  80, 255, 175},
    [RTINT_VHS_GLITCH]  = {190U, 185, 245, 255, 255, 230, 255},
};

static void apply_reveal_tint(uint8_t tint_mode, uint8_t intensity, int *r, int *g, int *b) {
    if (tint_mode == RTINT_SHADER || intensity == 0U) return;
    if (tint_mode == RTINT_EMBER) { tint_ember_rgb(intensity, r, g, b); return; }
    if (tint_mode == RTINT_DIM_GHOST) {
        int lum = (((*r) * 3 + (*g) * 6 + (*b)) / 30) + 32;
        tint_rgb_mix(r, g, b, lum, lum, lum + 12, intensity);
        return;
    }
    if (tint_mode < (uint8_t)(sizeof(g_tint_targets) / sizeof(g_tint_targets[0]))) {
        const RevealTintTarget *t = &g_tint_targets[tint_mode];
        if (t->b_lo != 0 || t->g_lo != 0 || t->r_lo != 0) {
            bool hi = (intensity > t->thresh);
            tint_rgb_mix(r, g, b, hi ? t->r_hi : t->r_lo, hi ? t->g_hi : t->g_lo, hi ? t->b_hi : t->b_lo, intensity);
        }
    }
}

static int clamp_rgb_chan(int v) {
    return (v < 0) ? 0 : ((v > 255) ? 255 : v);
}

static void render_reveal_cell(const TermprismContext *ctx, const RevealCell *c, size_t x,
                               int32_t y_fixed, int32_t phase, int mode,
                               int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed,
                               RenderDriver *driver, int *last_r, int *last_g, int *last_b) {
    wchar_t ch = c->display_ch;
    if (is_reveal_visible(ch)) {
        int32_t rx = (int32_t)((uint32_t)x << FIXED_SHIFT);
        int r = 0, g = 0, b = 0;
        termprism_ctx_eval_cell_color(ctx, rx, y_fixed, mode, cx_fixed, cy_fixed, max_dist_fixed, phase, &r, &g, &b);
        apply_reveal_tint(c->tint_mode, c->intensity, &r, &g, &b);
        r = clamp_rgb_chan(r);
        g = clamp_rgb_chan(g);
        b = clamp_rgb_chan(b);
        if (r != *last_r || g != *last_g || b != *last_b) {
            driver->set_color(driver, r, g, b);
            *last_r = r;
            *last_g = g;
            *last_b = b;
        }
    }
    driver->put_char(driver, ch);
}

void reveal_render_line(const RevealEngine *eng, const TermprismContext *ctx,
                        int row_y, int32_t y_fixed, int32_t phase, int mode,
                        int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed,
                        RenderDriver *driver) {
    if (!eng || !driver || row_y < 0 || row_y >= eng->rows) return;
    size_t len = eng->row_lens[row_y];
    const RevealCell *row_cells = &eng->cells[eng->row_offsets[row_y]];

    if (driver->color_mode == COLOR_NONE) {
        for (size_t x = 0; x < len; x++) driver->put_char(driver, row_cells[x].display_ch);
        return;
    }

    int last_r = -1, last_g = -1, last_b = -1;
    for (size_t x = 0; x < len; x++) {
        render_reveal_cell(ctx, &row_cells[x], x, y_fixed, phase, mode,
                           cx_fixed, cy_fixed, max_dist_fixed, driver, &last_r, &last_g, &last_b);
    }
    driver->reset_color(driver);
}
