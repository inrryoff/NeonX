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
    "burn"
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
        int32_t sin_v = neonx_fast_sin_fixed(wave_arg);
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
        int32_t c_val = neonx_fast_sin_fixed(rad + FIXED_PI_2);
        int32_t s_val = neonx_fast_sin_fixed(rad);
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

static void init_burn_schedule(RevealEngine *eng) {
    uint32_t rng = eng->rng_seed ^ 0x4255524EU;
    int fx[3];
    int fy[3];
    int w = (eng->max_w > 0) ? eng->max_w : 1;
    int h = (eng->rows > 0) ? eng->rows : 1;
    for (int k = 0; k < 3; k++) {
        fx[k] = (int)(xorshift32(&rng) % (uint32_t)w);
        fy[k] = (h / 2) + (int)(xorshift32(&rng) % (uint32_t)(h - (h / 2) > 0 ? h - (h / 2) : 1));
    }
    uint32_t max_dist = 1U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t best = UINT32_MAX;
            for (int k = 0; k < 3; k++) {
                uint32_t adx = (uint32_t)((int)x > fx[k] ? (int)x - fx[k] : fx[k] - (int)x);
                uint32_t ady = (uint32_t)(y > fy[k] ? y - fy[k] : fy[k] - y);
                uint32_t d = adx + ady * 2U;
                if (d < best) best = d;
            }
            if (best > max_dist) max_dist = best;
        }
    }

    uint32_t max_end = 0U;
    for (int y = 0; y < eng->rows; y++) {
        size_t len = eng->row_lens[y];
        for (size_t x = 0; x < len; x++) {
            RevealCell *c = &eng->cells[eng->row_offsets[y] + x];
            if (!c->is_visible) continue;
            uint32_t best = UINT32_MAX;
            for (int k = 0; k < 3; k++) {
                uint32_t adx = (uint32_t)((int)x > fx[k] ? (int)x - fx[k] : fx[k] - (int)x);
                uint32_t ady = (uint32_t)(y > fy[k] ? y - fy[k] : fy[k] - y);
                uint32_t d = adx + ady * 2U;
                if (d < best) best = d;
            }
            uint32_t noise = c->seed & 0x7FU;
            uint32_t start = (uint32_t)(((uint64_t)best * 1200ULL) / (uint64_t)max_dist) + noise;
            c->start_ms = start;
            c->settle_ms = start + 520U;
            if (c->settle_ms + 360U > max_end) max_end = c->settle_ms + 360U;
        }
    }
    eng->duration_ms = max_end;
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

    if (eng->rows <= 0) {
        eng->completed = true;
        return true;
    }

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

    if (total == 0) {
        eng->completed = true;
        return true;
    }

    eng->row_offsets = calloc((size_t)eng->rows, sizeof(size_t));
    eng->row_lens = calloc((size_t)eng->rows, sizeof(size_t));
    eng->cells = calloc(total, sizeof(RevealCell));
    eng->cols = calloc((size_t)(max_w > 0 ? max_w : 1), sizeof(RevealCol));
    eng->row_meta = calloc((size_t)eng->rows, sizeof(RevealRow));
    if (!eng->row_offsets || !eng->row_lens || !eng->cells || !eng->cols || !eng->row_meta) {
        reveal_engine_free(eng);
        return false;
    }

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
            if (c->is_visible) {
                eng->visible_cells++;
                c->state = RCELL_HIDDEN;
                c->display_ch = L' ';
                c->tint_mode = RTINT_SHADER;
                c->intensity = 0;
            } else {
                c->state = RCELL_SETTLED;
                c->display_ch = ch;
                c->tint_mode = RTINT_SHADER;
                c->intensity = 0;
            }
        }
        cursor += len;
    }

    if (eng->visible_cells == 0) {
        eng->completed = true;
        eng->duration_ms = 0;
        return true;
    }

    switch (effect) {
        case REVEAL_WAVES:     init_waves_schedule(eng); break;
        case REVEAL_BEAMS:     init_beams_schedule(eng); break;
        case REVEAL_RAIN:      init_rain_schedule(eng); break;
        case REVEAL_DECRYPT:   init_decrypt_schedule(eng); break;
        case REVEAL_MATRIX:    init_matrix_schedule(eng); break;
        case REVEAL_WIPE:      init_wipe_schedule(eng); break;
        case REVEAL_SCATTERED: init_scattered_schedule(eng); break;
        case REVEAL_BURN:      init_burn_schedule(eng); break;
        default: break;
    }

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

static void step_cell_visible(const RevealEngine *eng, RevealCell *c, uint32_t t, bool *all_done) {
    if (t < c->start_ms) {
        c->state = RCELL_HIDDEN;
        c->display_ch = L' ';
        c->tint_mode = RTINT_SHADER;
        c->intensity = 0;
        *all_done = false;
        return;
    }

    uint32_t anim_dur = (c->settle_ms > c->start_ms) ? (c->settle_ms - c->start_ms) : 1U;
    if (t < c->settle_ms) {
        *all_done = false;
        c->state = RCELL_ACTIVE;
        uint32_t el = t - c->start_ms;
        uint32_t pct = (uint32_t)(((uint64_t)el * 1000ULL) / (uint64_t)anim_dur);
        uint32_t tick = t / 45U;
        switch (eng->effect) {
            case REVEAL_WAVES:
                c->display_ch = (pct > 750U) ? c->target_ch : pick_wave_glyph(pct, eng->unicode_glyphs);
                c->tint_mode = RTINT_WAVE_CREST;
                c->intensity = clamp_u8(255 - (int)(pct / 8U));
                break;
            case REVEAL_BEAMS:
                c->display_ch = (pct < 350U) ? (eng->unicode_glyphs ? L'█' : L'#') : c->target_ch;
                c->tint_mode = RTINT_BEAM_HEAD;
                c->intensity = 255U;
                break;
            case REVEAL_RAIN:
                if (pct < 450U) {
                    c->display_ch = (pct < 200U) ? L'o' : L'*';
                } else {
                    c->display_ch = c->target_ch;
                }
                c->tint_mode = RTINT_RAIN_DROP;
                c->intensity = clamp_u8(255 - (int)(pct / 10U));
                break;
            case REVEAL_DECRYPT:
                c->display_ch = pick_cipher_glyph(c->seed, tick);
                c->tint_mode = RTINT_CIPHER;
                c->intensity = 220U;
                break;
            case REVEAL_MATRIX:
                c->display_ch = (pct >= 750U) ? c->target_ch : pick_matrix_glyph(c->seed, t / 55U, eng->unicode_glyphs);
                c->tint_mode = RTINT_MATRIX_HEAD;
                c->intensity = (pct < 250U) ? 255U : clamp_u8(230 - (int)(pct / 10U));
                break;
            case REVEAL_WIPE:
                c->display_ch = (pct > 650U) ? c->target_ch : pick_wipe_glyph(pct, eng->unicode_glyphs);
                c->tint_mode = RTINT_FLASH;
                c->intensity = clamp_u8(240 - (int)(pct / 8U));
                break;
            case REVEAL_SCATTERED:
                c->display_ch = (pct > 760U) ? c->target_ch : pick_scatter_glyph(c->seed, tick, eng->unicode_glyphs);
                c->tint_mode = RTINT_FLASH;
                c->intensity = clamp_u8(160 + (int)(pct / 11U));
                break;
            case REVEAL_BURN:
                c->display_ch = (pct > 700U) ? c->target_ch : pick_ember_glyph(c->seed, t / 50U);
                c->tint_mode = RTINT_EMBER;
                c->intensity = clamp_u8((int)(pct * 255U / 1000U));
                break;
            default:
                c->display_ch = c->target_ch;
                c->tint_mode = RTINT_SHADER;
                c->intensity = 0;
                break;
        }
        return;
    }

    c->state = RCELL_SETTLED;
    c->display_ch = c->target_ch;
    uint32_t post = t - c->settle_ms;
    uint32_t cool_ms = 280U;
    uint8_t mode = RTINT_SHADER;
    switch (eng->effect) {
        case REVEAL_WAVES:     mode = RTINT_WAVE_CREST; cool_ms = 220U; break;
        case REVEAL_BEAMS:     mode = RTINT_BEAM_HEAD;  cool_ms = 340U; break;
        case REVEAL_RAIN:      mode = RTINT_RAIN_DROP;  cool_ms = 260U; break;
        case REVEAL_DECRYPT:   mode = RTINT_FLASH;      cool_ms = 280U; break;
        case REVEAL_MATRIX:    mode = RTINT_MATRIX_HEAD;cool_ms = 300U; break;
        case REVEAL_WIPE:      mode = RTINT_FLASH;      cool_ms = 200U; break;
        case REVEAL_SCATTERED: mode = RTINT_FLASH;      cool_ms = 240U; break;
        case REVEAL_BURN:      mode = RTINT_EMBER;      cool_ms = 340U; break;
        default: break;
    }
    if (post >= cool_ms) {
        c->tint_mode = RTINT_SHADER;
        c->intensity = 0;
    } else {
        *all_done = false;
        c->tint_mode = mode;
        c->intensity = clamp_u8((int)(220U - ((post * 220U) / cool_ms)));
    }
}

static void overlay_space_particles(RevealEngine *eng, uint32_t t, bool *all_done) {
    if (t >= eng->duration_ms) return;

    if (eng->effect == REVEAL_RAIN || eng->effect == REVEAL_MATRIX) {
        uint32_t tick = t / 55U;
        for (int x = 0; x < eng->max_w; x++) {
            RevealCol *col = &eng->cols[x];
            if (t < col->start_ms || t > col->start_ms + col->fall_ms) continue;
            *all_done = false;
            uint32_t el = t - col->start_ms;
            int32_t span = col->last_row + 2;
            if (span < 1) span = 1;
            int32_t head_row = -1 + (int32_t)(((uint64_t)el * (uint64_t)(uint32_t)span) / (uint64_t)col->fall_ms);
            for (int32_t dy = 0; dy <= col->trail_len; dy++) {
                int32_t ry = head_row - dy;
                if (ry < 0 || ry >= eng->rows) continue;
                if ((size_t)x >= eng->row_lens[ry]) continue;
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
    } else if (eng->effect == REVEAL_BEAMS) {
        for (int y = 0; y < eng->rows; y++) {
            RevealRow *rm = &eng->row_meta[y];
            if (t < rm->hbeam_start_ms || t > rm->hbeam_start_ms + rm->hbeam_dur_ms) continue;
            *all_done = false;
            uint32_t el = t - rm->hbeam_start_ms;
            int w = eng->max_w > 0 ? eng->max_w : 1;
            int pos_x = (int)(((uint64_t)el * (uint64_t)(uint32_t)w) / (uint64_t)rm->hbeam_dur_ms);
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
        for (int x = 0; x < eng->max_w; x++) {
            RevealCol *col = &eng->cols[x];
            if (t < col->start_ms || t > col->start_ms + col->fall_ms) continue;
            *all_done = false;
            uint32_t el = t - col->start_ms;
            int h = eng->rows > 0 ? eng->rows : 1;
            int pos_y = (int)(((uint64_t)el * (uint64_t)(uint32_t)h) / (uint64_t)col->fall_ms);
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

static void apply_reveal_tint(uint8_t tint_mode, uint8_t intensity, int *r, int *g, int *b) {
    if (tint_mode == RTINT_SHADER || intensity == 0U) return;
    switch (tint_mode) {
        case RTINT_FLASH:
            *r = lerp_chan(*r, 255, intensity);
            *g = lerp_chan(*g, 255, intensity);
            *b = lerp_chan(*b, 255, intensity);
            break;
        case RTINT_WAVE_CREST: {
            int tr = (intensity > 180U) ? 205 : 24;
            int tg = (intensity > 180U) ? 250 : 195;
            int tb = 255;
            *r = lerp_chan(*r, tr, intensity);
            *g = lerp_chan(*g, tg, intensity);
            *b = lerp_chan(*b, tb, intensity);
            break;
        }
        case RTINT_BEAM_HEAD: {
            int tr = (intensity > 190U) ? 235 : 70;
            int tg = (intensity > 190U) ? 255 : 225;
            int tb = 255;
            *r = lerp_chan(*r, tr, intensity);
            *g = lerp_chan(*g, tg, intensity);
            *b = lerp_chan(*b, tb, intensity);
            break;
        }
        case RTINT_RAIN_DROP: {
            int tr = (intensity > 210U) ? 215 : 65;
            int tg = (intensity > 210U) ? 245 : 175;
            int tb = 255;
            *r = lerp_chan(*r, tr, intensity);
            *g = lerp_chan(*g, tg, intensity);
            *b = lerp_chan(*b, tb, intensity);
            break;
        }
        case RTINT_MATRIX_HEAD: {
            int tr = (intensity > 235U) ? 210 : 0;
            int tg = 255;
            int tb = (intensity > 235U) ? 210 : 95;
            *r = lerp_chan(*r, tr, intensity);
            *g = lerp_chan(*g, tg, intensity);
            *b = lerp_chan(*b, tb, intensity);
            break;
        }
        case RTINT_EMBER: {
            if (intensity < 128U) {
                uint8_t k = (uint8_t)(intensity * 2U);
                *r = lerp_chan(*r, 255, k);
                *g = lerp_chan(*g, 80, k);
                *b = lerp_chan(*b, 12, k);
            } else {
                uint8_t k = (uint8_t)((intensity - 128U) * 2U);
                *r = 255;
                *g = lerp_chan(95, 240, k);
                *b = lerp_chan(15, 130, k);
            }
            break;
        }
        case RTINT_CIPHER:
            *r = lerp_chan(*r, 80, intensity);
            *g = lerp_chan(*g, 255, intensity);
            *b = lerp_chan(*b, 175, intensity);
            break;
        default:
            break;
    }
}

void reveal_render_line(const RevealEngine *eng, const NeonxContext *ctx,
                        int row_y, int32_t y_fixed, int32_t phase, int mode,
                        int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed,
                        RenderDriver *driver) {
    if (!eng || !driver || row_y < 0 || row_y >= eng->rows) return;
    size_t len = eng->row_lens[row_y];
    const RevealCell *row_cells = &eng->cells[eng->row_offsets[row_y]];

    if (driver->color_mode == COLOR_NONE) {
        for (size_t x = 0; x < len; x++) {
            driver->put_char(driver, row_cells[x].display_ch);
        }
        return;
    }

    int last_r = -1, last_g = -1, last_b = -1;
    for (size_t x = 0; x < len; x++) {
        const RevealCell *c = &row_cells[x];
        wchar_t ch = c->display_ch;
        bool vis = (ch != L' ' && ch != L'\t' && ch != L'\r' && ch != L'\n');
        if (vis) {
            int32_t rx = (int32_t)((uint32_t)x << FIXED_SHIFT);
            int r = 0, g = 0, b = 0;
            neonx_ctx_eval_cell_color(ctx, rx, y_fixed, mode, cx_fixed, cy_fixed, max_dist_fixed, phase, &r, &g, &b);
            apply_reveal_tint(c->tint_mode, c->intensity, &r, &g, &b);
            if (r < 0) r = 0; else if (r > 255) r = 255;
            if (g < 0) g = 0; else if (g > 255) g = 255;
            if (b < 0) b = 0; else if (b > 255) b = 255;
            if (r != last_r || g != last_g || b != last_b) {
                driver->set_color(driver, r, g, b);
                last_r = r;
                last_g = g;
                last_b = b;
            }
        }
        driver->put_char(driver, ch);
    }
    driver->reset_color(driver);
}

