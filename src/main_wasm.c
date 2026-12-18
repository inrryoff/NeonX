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

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#ifndef EMSCRIPTEN_KEEPALIVE
#define EMSCRIPTEN_KEEPALIVE
#endif
#endif

#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "termprism.h"

typedef struct {
    char *buf;
    size_t len;
    size_t cap;
    int last_r;
    int last_g;
    int last_b;
    bool html_mode;
    bool span_open;
} WasmDriverCtx;

typedef struct {
    char *text_copy;
    size_t text_len;
    Content content;
    RevealEngine reveal;
    RevealEffectType effect;
    uint32_t seed;
    int32_t angle_fixed;
    int max_w;
    bool has_content;
    bool has_reveal;
} WasmFrameCache;

/* Persistent reusable output buffer & cached frame state across WASM calls */
static char *wasm_buffer = NULL;
static size_t wasm_buffer_cap = 0;
static WasmFrameCache g_cache = {0};

static bool wasm_ctx_ensure(WasmDriverCtx *ctx, size_t extra) {
    if (!ctx) return false;
    if (ctx->len + extra + 1U <= ctx->cap) return true;
    size_t new_cap = ctx->cap ? ctx->cap : 4096U;
    while (new_cap < ctx->len + extra + 1U) {
        if (new_cap > SIZE_MAX / 2U) return false;
        new_cap *= 2U;
    }
    char *next = (char *)realloc(ctx->buf, new_cap);
    if (!next) return false;
    ctx->buf = next;
    ctx->cap = new_cap;
    wasm_buffer = next;
    wasm_buffer_cap = new_cap;
    return true;
}

static void wasm_append_bytes(WasmDriverCtx *ctx, const char *src, size_t len) {
    if (!ctx || len == 0U) return;
    if (!wasm_ctx_ensure(ctx, len)) return;
    memcpy(ctx->buf + ctx->len, src, len);
    ctx->len += len;
    ctx->buf[ctx->len] = '\0';
}

static size_t wasm_append_u8_ascii(char *dst, int val) {
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    if (val >= 100) {
        dst[0] = (char)('0' + (val / 100));
        dst[1] = (char)('0' + ((val / 10) % 10));
        dst[2] = (char)('0' + (val % 10));
        return 3U;
    } else if (val >= 10) {
        dst[0] = (char)('0' + (val / 10));
        dst[1] = (char)('0' + (val % 10));
        return 2U;
    }
    dst[0] = (char)('0' + val);
    return 1U;
}

static bool wasm_utf8_cont_ok(const unsigned char *s, size_t n) {
    for (size_t i = 1; i < n; i++) {
        if ((s[i] & 0xC0U) != 0x80U) return false;
    }
    return true;
}

static size_t wasm_decode_utf8_seq_n(const unsigned char *s, size_t seq_len,
                                       uint32_t lead_mask, uint32_t min_cp, uint32_t max_cp,
                                       bool reject_surrogate, uint32_t *out_cp) {
    if (!wasm_utf8_cont_ok(s, seq_len)) return 0U;
    uint32_t cp = (uint32_t)(s[0] & lead_mask);
    for (size_t i = 1; i < seq_len; i++) {
        cp = (cp << 6) | (uint32_t)(s[i] & 0x3FU);
    }
    if (cp < min_cp || cp > max_cp) return 0U;
    if (reject_surrogate && cp >= 0xD800U && cp <= 0xDFFFU) return 0U;
    *out_cp = cp;
    return seq_len;
}

static size_t wasm_decode_utf8_multi(const unsigned char *s, size_t rem, uint32_t *out_cp) {
    unsigned char b0 = s[0];
    size_t got = 0U;
    if ((b0 & 0xE0U) == 0xC0U && rem >= 2U) {
        got = wasm_decode_utf8_seq_n(s, 2U, 0x1FU, 0x80U, 0x7FFU, false, out_cp);
    } else if ((b0 & 0xF0U) == 0xE0U && rem >= 3U) {
        got = wasm_decode_utf8_seq_n(s, 3U, 0x0FU, 0x800U, 0xFFFFU, true, out_cp);
    } else if ((b0 & 0xF8U) == 0xF0U && rem >= 4U) {
        got = wasm_decode_utf8_seq_n(s, 4U, 0x07U, 0x10000U, 0x10FFFFU, false, out_cp);
    }
    if (got > 0U) return got;
    *out_cp = 0xFFFDUL;
    return 1U;
}

static size_t wasm_decode_utf8_cp(const unsigned char *s, size_t rem, uint32_t *out_cp) {
    if (rem == 0U) { *out_cp = 0U; return 0U; }
    if (s[0] < 0x80U) { *out_cp = (uint32_t)s[0]; return 1U; }
    return wasm_decode_utf8_multi(s, rem, out_cp);
}

static size_t wasm_encode_utf8_cp(uint32_t cp, char out[4]) {
    if (cp < 0x80U) {
        out[0] = (char)cp;
        return 1U;
    } else if (cp < 0x800U) {
        out[0] = (char)(0xC0U | (cp >> 6));
        out[1] = (char)(0x80U | (cp & 0x3FU));
        return 2U;
    } else if (cp < 0x10000U) {
        out[0] = (char)(0xE0U | (cp >> 12));
        out[1] = (char)(0x80U | ((cp >> 6) & 0x3FU));
        out[2] = (char)(0x80U | (cp & 0x3FU));
        return 3U;
    } else if (cp <= 0x10FFFFU) {
        out[0] = (char)(0xF0U | (cp >> 18));
        out[1] = (char)(0x80U | ((cp >> 12) & 0x3FU));
        out[2] = (char)(0x80U | ((cp >> 6) & 0x3FU));
        out[3] = (char)(0x80U | (cp & 0x3FU));
        return 4U;
    }
    out[0] = '?';
    return 1U;
}

static void wasm_set_color(RenderDriver *self, int r, int g, int b) {
    WasmDriverCtx *ctx = (WasmDriverCtx *)self->ctx;
    if (r == ctx->last_r && g == ctx->last_g && b == ctx->last_b) return;
    if (ctx->html_mode) {
        char seq[48];
        size_t pos = 0;
        if (ctx->span_open) {
            memcpy(seq, "</span>", 7);
            pos = 7;
        }
        memcpy(seq + pos, "<span style=\"color:rgb(", 23);
        pos += 23;
        pos += wasm_append_u8_ascii(seq + pos, r);
        seq[pos++] = ',';
        pos += wasm_append_u8_ascii(seq + pos, g);
        seq[pos++] = ',';
        pos += wasm_append_u8_ascii(seq + pos, b);
        memcpy(seq + pos, ")\">", 3);
        pos += 3;
        wasm_append_bytes(ctx, seq, pos);
        ctx->span_open = true;
    } else {
        char seq[24];
        memcpy(seq, "\033[38;2;", 7);
        size_t pos = 7;
        pos += wasm_append_u8_ascii(seq + pos, r);
        seq[pos++] = ';';
        pos += wasm_append_u8_ascii(seq + pos, g);
        seq[pos++] = ';';
        pos += wasm_append_u8_ascii(seq + pos, b);
        seq[pos++] = 'm';
        wasm_append_bytes(ctx, seq, pos);
    }
    ctx->last_r = r;
    ctx->last_g = g;
    ctx->last_b = b;
}

static void wasm_reset_color(RenderDriver *self) {
    WasmDriverCtx *ctx = (WasmDriverCtx *)self->ctx;
    if (ctx->html_mode) {
        if (ctx->span_open) {
            wasm_append_bytes(ctx, "</span>", 7U);
            ctx->span_open = false;
        }
    } else if (ctx->last_r != -1 || ctx->last_g != -1 || ctx->last_b != -1) {
        wasm_append_bytes(ctx, "\033[0m", 4U);
    }
    ctx->last_r = -1;
    ctx->last_g = -1;
    ctx->last_b = -1;
}

static void wasm_put_char(RenderDriver *self, wchar_t c) {
    WasmDriverCtx *ctx = (WasmDriverCtx *)self->ctx;
    uint32_t cp = (c >= 0) ? (uint32_t)c : 0xFFFDU;
    if (ctx->html_mode) {
        if (cp == (uint32_t)'&') {
            wasm_append_bytes(ctx, "&amp;", 5U);
            return;
        }
        if (cp == (uint32_t)'<') {
            wasm_append_bytes(ctx, "&lt;", 4U);
            return;
        }
        if (cp == (uint32_t)'>') {
            wasm_append_bytes(ctx, "&gt;", 4U);
            return;
        }
    }
    char utf8[4];
    size_t n = wasm_encode_utf8_cp(cp, utf8);
    wasm_append_bytes(ctx, utf8, n);
}

static void wasm_free_content_cache(void) {
    if (g_cache.has_reveal) {
        reveal_engine_free(&g_cache.reveal);
        g_cache.has_reveal = false;
    }
    if (g_cache.has_content) {
        free(g_cache.content.lines);
        free(g_cache.content.line_lens);
        free(g_cache.content.pool);
        memset(&g_cache.content, 0, sizeof(g_cache.content));
        g_cache.has_content = false;
    }
    free(g_cache.text_copy);
    g_cache.text_copy = NULL;
    g_cache.text_len = 0U;
    g_cache.max_w = 0;
}

typedef struct {
    wchar_t **lines;
    size_t *line_lens;
    wchar_t *pool;
    char *text_copy;
    int line_cap;
    int line_count;
    size_t pool_cap;
    size_t pool_used;
    size_t line_start_idx;
    int max_w;
} WasmParseBuf;

static void wasm_free_parse_buf(WasmParseBuf *b) {
    free(b->lines);
    free(b->line_lens);
    free(b->pool);
    free(b->text_copy);
}

static bool wasm_ensure_pool_room(WasmParseBuf *b, size_t need) {
    if (b->pool_used + need <= b->pool_cap) return true;
    size_t next_cap = b->pool_cap * 2U + 16U;
    wchar_t *np = (wchar_t *)realloc(b->pool, next_cap * sizeof(wchar_t));
    if (!np) return false;
    b->pool = np;
    b->pool_cap = next_cap;
    return true;
}

static bool wasm_commit_parsed_line(WasmParseBuf *b) {
    size_t line_len = b->pool_used - b->line_start_idx;
    if (!wasm_ensure_pool_room(b, 1U)) return false;
    b->pool[b->pool_used++] = L'\0';
    if (b->line_count >= b->line_cap) {
        int next_lcap = b->line_cap * 2;
        wchar_t **nl = (wchar_t **)realloc(b->lines, (size_t)next_lcap * sizeof(wchar_t *));
        size_t *nll = (size_t *)realloc(b->line_lens, (size_t)next_lcap * sizeof(size_t));
        if (!nl || !nll) {
            if (nl) b->lines = nl;
            if (nll) b->line_lens = nll;
            return false;
        }
        b->lines = nl;
        b->line_lens = nll;
        b->line_cap = next_lcap;
    }
    b->lines[b->line_count] = (wchar_t *)(uintptr_t)b->line_start_idx;
    b->line_lens[b->line_count] = line_len;
    if ((int)line_len > b->max_w) b->max_w = (int)line_len;
    b->line_count++;
    b->line_start_idx = b->pool_used;
    return true;
}

static bool wasm_parse_utf8_content(const char *input_text, size_t len) {
    WasmParseBuf b = {0};
    b.line_cap = 16;
    b.pool_cap = len + 32U;
    b.max_w = 1;
    b.lines = (wchar_t **)calloc((size_t)b.line_cap, sizeof(wchar_t *));
    b.line_lens = (size_t *)calloc((size_t)b.line_cap, sizeof(size_t));
    b.pool = (wchar_t *)malloc(b.pool_cap * sizeof(wchar_t));
    b.text_copy = (char *)malloc(len + 1U);
    if (!b.lines || !b.line_lens || !b.pool || !b.text_copy) {
        wasm_free_parse_buf(&b);
        return false;
    }
    memcpy(b.text_copy, input_text, len + 1U);

    const unsigned char *bytes = (const unsigned char *)input_text;
    size_t pos = 0U;
    while (pos <= len) {
        bool at_end = (pos == len);
        uint32_t cp = 0U;
        size_t adv = at_end ? 1U : wasm_decode_utf8_cp(bytes + pos, len - pos, &cp);
        if (at_end || cp == (uint32_t)'\n') {
            if (!wasm_commit_parsed_line(&b)) { wasm_free_parse_buf(&b); return false; }
        } else if (cp != (uint32_t)'\r' && cp != 0x1BU) {
            if (!wasm_ensure_pool_room(&b, 2U)) { wasm_free_parse_buf(&b); return false; }
            b.pool[b.pool_used++] = (wchar_t)cp;
        }
        pos += adv;
    }

    for (int i = 0; i < b.line_count; i++) b.lines[i] = b.pool + (size_t)(uintptr_t)b.lines[i];
    wasm_free_content_cache();
    g_cache.text_copy = b.text_copy;
    g_cache.text_len = len;
    g_cache.content.lines = b.lines;
    g_cache.content.line_lens = b.line_lens;
    g_cache.content.count = b.line_count;
    g_cache.content.pool = b.pool;
    g_cache.max_w = b.max_w;
    g_cache.has_content = true;
    return true;
}

static bool wasm_prepare_frame_cache(const char *input_text, RevealEffectType eff, uint32_t seed, int32_t angle_fixed) {
    size_t len = strlen(input_text);
    bool text_changed = !g_cache.has_content || !g_cache.text_copy ||
                        g_cache.text_len != len || memcmp(g_cache.text_copy, input_text, len) != 0;
    if (text_changed) {
        if (!wasm_parse_utf8_content(input_text, len)) return false;
    }

    if (eff > REVEAL_NONE) {
        bool reveal_changed = text_changed || !g_cache.has_reveal ||
                              g_cache.effect != eff || g_cache.seed != seed ||
                              g_cache.angle_fixed != angle_fixed;
        if (reveal_changed) {
            if (g_cache.has_reveal) {
                reveal_engine_free(&g_cache.reveal);
                g_cache.has_reveal = false;
            }
            if (reveal_engine_init(&g_cache.reveal, &g_cache.content, eff, seed, angle_fixed, true)) {
                g_cache.has_reveal = true;
                g_cache.effect = eff;
                g_cache.seed = seed;
                g_cache.angle_fixed = angle_fixed;
            }
        }
    } else if (g_cache.has_reveal) {
        reveal_engine_free(&g_cache.reveal);
        g_cache.has_reveal = false;
        g_cache.effect = REVEAL_NONE;
    }
    return true;
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_init(void) {
    setlocale(LC_ALL, "C.UTF-8");
    termprism_init_lut();
    if (!wasm_buffer) {
        wasm_buffer_cap = 16384U;
        wasm_buffer = (char *)malloc(wasm_buffer_cap);
        if (wasm_buffer) wasm_buffer[0] = '\0';
    }
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_free_cache(void) {
    wasm_free_content_cache();
    free(wasm_buffer);
    wasm_buffer = NULL;
    wasm_buffer_cap = 0U;
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_vertical_opacity(int enabled) {
    termprism_set_vertical_opacity(enabled ? 1 : 0);
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_matte_mode(int enabled) {
    termprism_set_matte_mode(enabled ? 1 : 0);
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_matte_intensity(int32_t intensity) {
    termprism_set_matte_intensity(intensity);
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_get_color(int32_t x, int32_t y, int mode, int32_t cx, int32_t cy, int32_t phase, int *r, int *g, int *b) {
    termprism_get_color(x, y, mode, cx, cy, phase, r, g, b);
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_frequency(int32_t freq) { termprism_set_frequency(freq); }

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_gradient_angle(int32_t angle) { termprism_set_gradient_angle(angle); }

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_opacity(int32_t op) { termprism_set_opacity(op); }

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_quantization(bool enable) { termprism_set_quantization(enable); }

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_quantization_level(int level) { termprism_set_quantization_level(level); }

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_custom_gradient(int r1, int g1, int b1, int r2, int g2, int b2) {
    termprism_set_custom_gradient(r1, g1, b1, r2, g2, b2);
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_reset_palette(void) { termprism_reset_palette(); }

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_set_palette_offsets(int32_t r, int32_t g, int32_t b) {
    termprism_set_palette_offsets(r, g, b);
}

EMSCRIPTEN_KEEPALIVE
bool termprism_wasm_set_preset(const char *name, int *out_mode, int32_t *out_speed) {
    struct termprism_options opts = {0};
    if (shaders_set_preset(name, &opts)) {
        if (out_mode) *out_mode = opts.anim_mode;
        if (out_speed) *out_speed = opts.speed_fixed;
        termprism_set_frequency(opts.freq_fixed);
        termprism_set_gradient_angle(opts.angle_fixed);
        return true;
    }
    return false;
}

static bool wasm_ensure_render_buffer(void) {
    if (!wasm_buffer) {
        wasm_buffer_cap = 16384U;
        wasm_buffer = (char *)malloc(wasm_buffer_cap);
        if (!wasm_buffer) return false;
    }
    wasm_buffer[0] = '\0';
    return true;
}

static void wasm_step_reveal_progress(RevealEffectType eff, int32_t reveal_progress_q16) {
    if (eff <= REVEAL_NONE || !g_cache.has_reveal) return;
    uint64_t vms = g_cache.reveal.duration_ms;
    if (reveal_progress_q16 <= 0) {
        vms = 0ULL;
    } else if (reveal_progress_q16 < FIXED_ONE) {
        vms = ((uint64_t)(uint32_t)reveal_progress_q16 * (uint64_t)g_cache.reveal.duration_ms) >> FIXED_SHIFT;
    }
    reveal_engine_step(&g_cache.reveal, vms);
}

static void wasm_emit_rendered_lines(const TermprismContext *def_ctx, RevealEffectType eff,
                                     int mode, int32_t phase, int32_t cx, int32_t cy,
                                     int32_t max_dist, RenderDriver *driver) {
    bool use_reveal = (eff > REVEAL_NONE && g_cache.has_reveal);
    for (int y = 0; y < g_cache.content.count; y++) {
        int32_t y_fixed = (int32_t)((uint32_t)y << FIXED_SHIFT);
        if (use_reveal) {
            reveal_render_line(&g_cache.reveal, def_ctx, y, y_fixed, phase, mode, cx, cy, max_dist, driver);
        } else {
            termprism_ctx_render_line(def_ctx, g_cache.content.lines[y], g_cache.content.line_lens[y],
                                      y_fixed, phase, mode, cx, cy, max_dist, driver);
        }
        if (y + 1 < g_cache.content.count) wasm_put_char(driver, L'\n');
    }
}

static char *wasm_render_internal(const char *input_text, int mode, int width, int height,
                                  int32_t phase, const char *reveal_name, int32_t reveal_progress_q16,
                                  uint32_t seed, bool html_mode) {
    if (!input_text || !wasm_ensure_render_buffer()) return NULL;

    RevealEffectType eff = REVEAL_NONE;
    if (reveal_name && *reveal_name) (void)reveal_parse_effect(reveal_name, &eff);

    const TermprismContext *def_ctx = termprism_default_context();
    int32_t angle_fixed = def_ctx ? def_ctx->gradient_angle_fixed : -FIXED_ONE;
    if (!wasm_prepare_frame_cache(input_text, eff, seed, angle_fixed)) return NULL;

    int w = (width > 0) ? width : g_cache.max_w;
    int h = (height > 0) ? height : g_cache.content.count;
    int32_t cx = (int32_t)(w < 1 ? 1 : w) << (FIXED_SHIFT - 1);
    int32_t cy = (int32_t)(h < 1 ? 1 : h) << (FIXED_SHIFT - 1);
    int32_t max_dist = termprism_fast_dist_fixed(cx, cy);

    wasm_step_reveal_progress(eff, reveal_progress_q16);

    WasmDriverCtx ctx = {wasm_buffer, 0U, wasm_buffer_cap, -1, -1, -1, html_mode, false};
    RenderDriver driver = {wasm_set_color, wasm_reset_color, wasm_put_char, &ctx, COLOR_TRUE};
    wasm_emit_rendered_lines(def_ctx, eff, mode, phase, cx, cy, max_dist, &driver);
    return ctx.buf ? ctx.buf : wasm_buffer;
}

EMSCRIPTEN_KEEPALIVE
char *termprism_apply_colors(const char *input_text, int mode, int width, int height, int32_t phase) {
    return wasm_render_internal(input_text, mode, width, height, phase, "none", FIXED_ONE, 0U, false);
}

EMSCRIPTEN_KEEPALIVE
char *termprism_wasm_render_html(const char *input_text, int mode, int width, int height,
                                 int32_t phase, const char *reveal_effect,
                                 int32_t reveal_progress_q16, uint32_t seed) {
    return wasm_render_internal(input_text, mode, width, height, phase,
                                reveal_effect, reveal_progress_q16, seed, true);
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_render_canvas(uint8_t *buffer, int width, int height, int mode, int32_t phase) {
    if (!buffer || width <= 0 || height <= 0) return;
    int32_t cx = (int32_t)width << (FIXED_SHIFT - 1);
    int32_t cy = (int32_t)height << (FIXED_SHIFT - 1);

    for (int y = 0; y < height; y++) {
        int32_t y_fixed = (int32_t)((uint32_t)y << FIXED_SHIFT);
        for (int x = 0; x < width; x++) {
            int r = 0, g = 0, b = 0;
            termprism_get_color((int32_t)((uint32_t)x << FIXED_SHIFT), y_fixed, mode, cx, cy, phase, &r, &g, &b);

            int idx = (y * width + x) * 4;
            buffer[idx] = (uint8_t)r;
            buffer[idx + 1] = (uint8_t)g;
            buffer[idx + 2] = (uint8_t)b;
            buffer[idx + 3] = 255U;
        }
    }
}
