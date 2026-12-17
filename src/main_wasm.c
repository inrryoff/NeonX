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

#include <emscripten.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <locale.h>
#include "termprism.h"

typedef struct {
    char *ptr;
    size_t rem;
    int last_r, last_g, last_b;
} WasmDriverCtx;

static size_t wasm_append_u8(char *dst, int val) {
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    if (val >= 100) {
        dst[0] = (char)('0' + (val / 100));
        dst[1] = (char)('0' + ((val / 10) % 10));
        dst[2] = (char)('0' + (val % 10));
        return 3;
    } else if (val >= 10) {
        dst[0] = (char)('0' + (val / 10));
        dst[1] = (char)('0' + (val % 10));
        return 2;
    }
    dst[0] = (char)('0' + val);
    return 1;
}

static void wasm_append_bytes(WasmDriverCtx *ctx, const char *src, size_t len) {
    if (!ctx || ctx->rem <= 1 || len == 0) return;
    size_t avail = ctx->rem - 1;
    size_t copy_len = len < avail ? len : avail;
    memcpy(ctx->ptr, src, copy_len);
    ctx->ptr += copy_len;
    ctx->rem -= copy_len;
}

static void wasm_set_color(RenderDriver *self, int r, int g, int b) {
    WasmDriverCtx *ctx = (WasmDriverCtx*)self->ctx;
    if (r == ctx->last_r && g == ctx->last_g && b == ctx->last_b) return;
    char seq[24];
    memcpy(seq, "\033[38;2;", 7);
    size_t pos = 7;
    pos += wasm_append_u8(seq + pos, r);
    seq[pos++] = ';';
    pos += wasm_append_u8(seq + pos, g);
    seq[pos++] = ';';
    pos += wasm_append_u8(seq + pos, b);
    seq[pos++] = 'm';
    wasm_append_bytes(ctx, seq, pos);
    ctx->last_r = r; ctx->last_g = g; ctx->last_b = b;
}

static void wasm_reset_color(RenderDriver *self) {
    WasmDriverCtx *ctx = (WasmDriverCtx*)self->ctx;
    if (ctx->last_r == -1 && ctx->last_g == -1 && ctx->last_b == -1) return;
    wasm_append_bytes(ctx, "\033[0m", 4);
    ctx->last_r = -1;
    ctx->last_g = -1;
    ctx->last_b = -1;
}

static void wasm_put_char(RenderDriver *self, wchar_t c) {
    WasmDriverCtx *ctx = (WasmDriverCtx*)self->ctx;
    if (c >= 0 && (uint32_t)c < 0x80U) {
        char ch = (char)c;
        wasm_append_bytes(ctx, &ch, 1);
        return;
    }
    char mb[8];
    mbstate_t mbs;
    memset(&mbs, 0, sizeof(mbs));
    size_t n = wcrtomb(mb, c, &mbs);
    if (n == (size_t)-1 || n == 0) {
        mb[0] = (char)c;
        n = 1;
    }
    wasm_append_bytes(ctx, mb, n);
}

/* Persistent reusable output buffer across WASM calls (avoids per-frame alloc/free). */
static char *wasm_buffer = NULL;
static size_t wasm_buffer_size = 0;

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_init(void) {
    setlocale(LC_ALL, "C.UTF-8");
    termprism_init_lut();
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
bool termprism_wasm_set_preset(const char* name, int* out_mode, int32_t* out_speed) {
    struct termprism_options opts = {0};
    if (shaders_set_preset(name, &opts)) {
        *out_mode = opts.anim_mode;
        *out_speed = opts.speed_fixed;
        termprism_set_frequency(opts.freq_fixed);
        termprism_set_gradient_angle(opts.angle_fixed);
        return true;
    }
    return false;
}

EMSCRIPTEN_KEEPALIVE
char* termprism_apply_colors(const char* input_text, int mode, int width, int height, int32_t phase) {
    if (!input_text) return NULL;
    
    size_t needed = strlen(input_text) * 48 + 1024;
    if (needed > wasm_buffer_size) {
        char *newbuf = (char *)realloc(wasm_buffer, needed);
        if (!newbuf) return NULL;
        wasm_buffer = newbuf;
        wasm_buffer_size = needed;
    }

    WasmDriverCtx ctx = {wasm_buffer, wasm_buffer_size, -1, -1, -1};
    RenderDriver driver = {wasm_set_color, wasm_reset_color, wasm_put_char, &ctx, COLOR_TRUE};
    
    int32_t cx = (int32_t)width << (FIXED_SHIFT - 1);
    int32_t cy = (int32_t)height << (FIXED_SHIFT - 1);
    int32_t max_dist = termprism_fast_dist_fixed(cx, cy);
    
    size_t wlen = mbstowcs(NULL, input_text, 0);
    if (wlen == (size_t)-1) return NULL;
    wchar_t *winput = malloc((wlen + 1) * sizeof(wchar_t));
    if (!winput) return NULL;
    mbstowcs(winput, input_text, wlen + 1);

    int grid_y = 0;
    wchar_t *line_start = winput;
    for (size_t i = 0; i <= wlen; i++) {
        if (winput[i] == L'\n' || winput[i] == L'\0') {
            wchar_t saved = winput[i];
            winput[i] = L'\0';
            size_t line_len = (size_t)(&winput[i] - line_start);
            termprism_render_line(line_start, line_len, (int32_t)grid_y << FIXED_SHIFT, phase, mode, cx, cy, max_dist, &driver);
            if (saved == L'\n') {
                wasm_put_char(&driver, L'\n');
                grid_y++;
                line_start = &winput[i+1];
            }
        }
    }
    
    free(winput);
    if (ctx.rem > 0) *ctx.ptr = '\0';
    return wasm_buffer;
}

EMSCRIPTEN_KEEPALIVE
void termprism_wasm_render_canvas(uint8_t* buffer, int width, int height, int mode, int32_t phase) {
    if (!buffer || width <= 0 || height <= 0) return;
    int32_t cx = (int32_t)width << (FIXED_SHIFT - 1);
    int32_t cy = (int32_t)height << (FIXED_SHIFT - 1);

    for (int y = 0; y < height; y++) {
        int32_t y_fixed = (int32_t)y << FIXED_SHIFT;
        for (int x = 0; x < width; x++) {
            int r, g, b;
            termprism_get_color((int32_t)x << FIXED_SHIFT, y_fixed, mode, cx, cy, phase, &r, &g, &b);
            
            int idx = (y * width + x) * 4;
            buffer[idx] = (uint8_t)r;
            buffer[idx+1] = (uint8_t)g;
            buffer[idx+2] = (uint8_t)b;
            buffer[idx+3] = 255; 
        }
    }
}

