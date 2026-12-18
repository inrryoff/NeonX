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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "math_fixed.h"
#include "render_core.h"
#include "shader_effects.h"
#include "shaders.h"
#include "cli.h"
#include "reveal.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define FLOAT_TO_FIXED(f) ((int32_t)((f) * 65536.0))
#define FIXED_TO_FLOAT(x) ((double)(x) / 65536.0)

#define CLR_R "\033[0;31m"
#define CLR_G "\033[0;32m"
#define CLR_Y "\033[1;33m"
#define CLR_B "\033[0;34m"
#define CLR_N "\033[0m"

#ifdef VERBOSE_DEBUG
#define DEBUG_PRINT(...) printf(__VA_ARGS__)
#else
#define DEBUG_PRINT(...) do {} while (0)
#endif

static int total_errors = 0;

static void assert_fixed_near(const char* label, int32_t got, int32_t expected, int32_t tolerance, const char* context) {
    int32_t diff = abs(got - expected);
    if (diff > tolerance) {
        printf(CLR_R "FAIL: %s" CLR_N " | Got: %d (%.4f) | Expected: %d (%.4f) | Diff: %d | Context: %s\n", 
               label, got, FIXED_TO_FLOAT(got), expected, FIXED_TO_FLOAT(expected), diff, context);
        total_errors++;
    } else {
        DEBUG_PRINT(CLR_G "PASS: %s" CLR_N " | Got: %d | Context: %s\n", label, got, context);
    }
}

static void assert_int_equal(const char* label, int got, int expected, const char* context) {
    if (got != expected) {
        printf(CLR_R "FAIL: %s" CLR_N " | Got: %d | Expected: %d | Context: %s\n", 
               label, got, expected, context);
        total_errors++;
    } else {
        DEBUG_PRINT(CLR_G "PASS: %s" CLR_N " | Got: %d | Context: %s\n", label, got, context);
    }
}

// 1. Testes de Matemática (Ponto Fixo e Overflow)
static void test_math_sin_and_dist(void) {
    printf(CLR_B "=== Testando Matemática (Ponto Fixo & Precisão) ===\n" CLR_N);
    
    // Seno Precision
    termprism_init_lut();
    for (int deg = 0; deg <= 360; deg += 45) {
        double rad = deg * M_PI / 180.0;
        int32_t angle = FLOAT_TO_FIXED(rad);
        int32_t got = termprism_fast_sin_fixed(angle);
        int32_t expected = FLOAT_TO_FIXED(sin(rad));
        char ctx[64]; snprintf(ctx, sizeof(ctx), "sin(%d°)", deg);
        assert_fixed_near("Math Sin", got, expected, 200, ctx);
    }

    int32_t large_sin = termprism_fast_sin_fixed(10000 << FIXED_SHIFT);
    int32_t large_sin_exp = FLOAT_TO_FIXED(sin(10000.0));
    assert_fixed_near("Math Sin Large Phase", large_sin, large_sin_exp, 500, "sin(10000.0 rad)");

    int32_t neg_sin = termprism_fast_sin_fixed(-FLOAT_TO_FIXED(M_PI / 2.0));
    assert_fixed_near("Math Sin Negative", neg_sin, -FIXED_ONE, 50, "sin(-pi/2)");

    // SQRT & Dist (Overflow Check)
    // Coordenadas que geram d^2 > 2^32, mas o resultado cabe em int32
    int32_t large_val = 20000 << FIXED_SHIFT; // 20000.0
    int32_t dist = termprism_fast_dist_fixed(large_val, large_val);
    // dist = sqrt(20000^2 + 20000^2) = 28284.27
    int32_t expected_dist = FLOAT_TO_FIXED(28284.2712);
    assert_fixed_near("Math Dist Overflow", dist, expected_dist, 100, "Large coordinates (20k, 20k)");

    int32_t extreme_dist = termprism_fast_dist_fixed(INT32_MIN, INT32_MIN);
    assert_int_equal("Math Dist Extreme Clamp", extreme_dist == INT32_MAX ? 1 : 0, 1, "INT32_MIN clamp");

    // SQRT Pequena e Extremos
    dist = termprism_fast_dist_fixed(10, 10);
    assert_fixed_near("Math Dist Small", dist, 14, 1, "Small coordinates (10, 10 units)");
    assert_int_equal("isqrt64(0)", (int)termprism_isqrt64(0), 0, "Zero input");
    assert_int_equal("isqrt64(1)", (int)termprism_isqrt64(1), 1, "One input");
    if (termprism_isqrt64(UINT64_MAX) != 4294967295U) {
        printf(CLR_R "FAIL: isqrt64(UINT64_MAX)" CLR_N " | Got: %u\n", termprism_isqrt64(UINT64_MAX));
        total_errors++;
    }
}

static void test_fixed_and_int_parsing(void) {
    // Unified Fixed-Point & Integer Parsing
    bool ok = false;
    int32_t parsed = termprism_str_to_fixed("12.5", &ok);
    assert_int_equal("Parse 12.5 ok", ok ? 1 : 0, 1, "termprism_str_to_fixed valid");
    assert_fixed_near("Parse 12.5 val", parsed, FLOAT_TO_FIXED(12.5), 2, "12.5");
    termprism_str_to_fixed("99999", &ok);
    assert_int_equal("Parse overflow reject", ok ? 1 : 0, 0, "termprism_str_to_fixed > 32767");
    termprism_str_to_fixed(".", &ok);
    assert_int_equal("Parse bare dot reject", ok ? 1 : 0, 0, "reject '.'");
    termprism_str_to_fixed("-.", &ok);
    assert_int_equal("Parse neg dot reject", ok ? 1 : 0, 0, "reject '-.'");
    termprism_str_to_fixed("12.5 abc", &ok);
    assert_int_equal("Parse trailing junk reject", ok ? 1 : 0, 0, "reject '12.5 abc'");

    int64_t int_val = 0;
    bool int_ok = termprism_str_to_int("50000", 100, 1000000, &int_val);
    assert_int_equal("Parse int 50000 ok", int_ok ? 1 : 0, 1, "termprism_str_to_int");
    assert_int_equal("Parse int 50000 val", (int)int_val, 50000, "50000");
    assert_int_equal("Parse int reject float", termprism_str_to_int("1.5", 0, 100, &int_val) ? 1 : 0, 0, "reject 1.5");
    assert_int_equal("Parse int reject neg on pos min", termprism_str_to_int("-5", 1, 100, &int_val) ? 1 : 0, 0, "reject -5 when min=1");
    assert_int_equal("Parse int reject trailing junk", termprism_str_to_int("10 abc", 0, 100, &int_val) ? 1 : 0, 0, "reject '10 abc'");
}

static void test_rate_and_hex_parsing(void) {
    bool rate_ok = false;
    assert_int_equal("Scaled rate 0.001", termprism_parse_scaled_rate("0.001", &rate_ok), 7, "0.001 -> ~0.0001");
    assert_int_equal("Scaled rate 0.001 ok", rate_ok ? 1 : 0, 1, "0.001 valid");
    assert_fixed_near("Scaled rate 1.0", termprism_parse_scaled_rate("1", &rate_ok), FLOAT_TO_FIXED(0.1), 2, "1 -> 0.1");
    assert_fixed_near("Scaled rate 1.5", termprism_parse_scaled_rate("1.5", &rate_ok), FLOAT_TO_FIXED(0.15), 2, "1.5 -> 0.15");
    assert_fixed_near("Scaled rate 10.0", termprism_parse_scaled_rate("10", &rate_ok), FIXED_ONE, 1, "10 -> 1.0");
    termprism_parse_scaled_rate("0.0005", &rate_ok);
    assert_int_equal("Scaled rate < 0.001 reject", rate_ok ? 1 : 0, 0, "reject 0.0005");
    termprism_parse_scaled_rate("10.1", &rate_ok);
    assert_int_equal("Scaled rate > 10.0 reject", rate_ok ? 1 : 0, 0, "reject 10.1");
    termprism_parse_scaled_rate("-1", &rate_ok);
    assert_int_equal("Scaled rate < 0 reject", rate_ok ? 1 : 0, 0, "reject -1");

    int hr = 0, hg = 0, hb = 0;
    bool hex_ok = termprism_parse_hex_color("#FF8020", &hr, &hg, &hb);
    assert_int_equal("Parse hex ok", hex_ok ? 1 : 0, 1, "#FF8020");
    assert_int_equal("Parse hex R", hr, 255, "R");
    assert_int_equal("Parse hex G", hg, 128, "G");
    assert_int_equal("Parse hex B", hb, 32, "B");
}

static void test_math_comprehensive(void) {
    test_math_sin_and_dist();
    test_fixed_and_int_parsing();
    test_rate_and_hex_parsing();
}

// 2. Testes de Opacidade e Cores
static void test_render_logic(void) {
    printf(CLR_B "=== Testando Lógica de Renderização & Cores ===\n" CLR_N);

    int32_t cx = 100 << FIXED_SHIFT;
    int32_t cy = 100 << FIXED_SHIFT;
    int32_t max_dist = 200 << FIXED_SHIFT;
    int32_t opacity = FIXED_ONE; // 1.0

    // Caso: No centro (Opacidade não deve afetar)
    int r = 255, g = 100, b = 50;
    apply_border_opacity_fixed(cx, cy, cx, cy, max_dist, opacity, &r, &g, &b);
    assert_int_equal("Color Center", r, 255, "Red at center");
    assert_int_equal("Color Center", g, 100, "Green at center");

    // Caso: Na borda exata (Opacidade 1.0 deve zerar)
    r = 255; g = 255; b = 255;
    apply_border_opacity_fixed(cx + max_dist, cy, cx, cy, max_dist, opacity, &r, &g, &b);
    assert_int_equal("Color Edge (Max Op)", r, 0, "Red at edge max op");

    // Caso: Meio do caminho, opacidade 0.5
    r = 200; g = 200; b = 200;
    apply_border_opacity_fixed(cx + (100 << FIXED_SHIFT), cy, cx, cy, max_dist, FIXED_ONE / 2, &r, &g, &b);
    assert_int_equal("Color Mid (Half Op)", r, 150, "Red at mid dist half op");

    // Caso: Clamping [0, 255] em todos os 16 modos (incluindo Tunnel no centro)
    for (int mode = 0; mode <= 15; mode++) {
        int mr = -1, mg = -1, mb = -1;
        termprism_get_color(cx, cy, mode, cx, cy, 0, &mr, &mg, &mb);
        if (mr < 0 || mr > 255 || mg < 0 || mg > 255 || mb < 0 || mb > 255) {
            printf(CLR_R "FAIL: Mode %d RGB out of range (%d, %d, %d)\n" CLR_N, mode, mr, mg, mb);
            total_errors++;
        }
    }

    // Caso: Opacidade vertical (-O) no contexto usa distância Y/cy_fixed e protege canvas de 1 linha
    TermprismContext vctx;
    termprism_context_init(&vctx);
    termprism_ctx_set_custom_gradient(&vctx, 200, 100, 50, 200, 100, 50);
    termprism_ctx_set_vertical_opacity(&vctx, true);
    termprism_ctx_set_opacity(&vctx, FIXED_ONE);

    int vr_top = -1, vg_top = -1, vb_top = -1;
    termprism_ctx_eval_cell_color(&vctx, 10 << FIXED_SHIFT, 0, 0,
                                  40 << FIXED_SHIFT, 5 << FIXED_SHIFT, 40 << FIXED_SHIFT, 0,
                                  &vr_top, &vg_top, &vb_top);
    assert_int_equal("Vertical Opacity Top R=0", vr_top, 0, "y=0 decays to 0 with opacity=1.0");
    assert_int_equal("Vertical Opacity Top G=0", vg_top, 0, "y=0 decays to 0 with opacity=1.0");
    assert_int_equal("Vertical Opacity Top B=0", vb_top, 0, "y=0 decays to 0 with opacity=1.0");

    int vr_mid = -1, vg_mid = -1, vb_mid = -1;
    termprism_ctx_eval_cell_color(&vctx, 10 << FIXED_SHIFT, 5 << FIXED_SHIFT, 0,
                                  40 << FIXED_SHIFT, 5 << FIXED_SHIFT, 40 << FIXED_SHIFT, 0,
                                  &vr_mid, &vg_mid, &vb_mid);
    assert_int_equal("Vertical Opacity Center R", vr_mid, 200, "y=cy keeps 100% intensity");
    assert_int_equal("Vertical Opacity Center G", vg_mid, 100, "y=cy keeps 100% intensity");
    assert_int_equal("Vertical Opacity Center B", vb_mid, 50, "y=cy keeps 100% intensity");

    int vr_one = -1, vg_one = -1, vb_one = -1;
    termprism_ctx_eval_cell_color(&vctx, 10 << FIXED_SHIFT, 0, 0,
                                  40 << FIXED_SHIFT, FIXED_ONE >> 1, 40 << FIXED_SHIFT, 0,
                                  &vr_one, &vg_one, &vb_one);
    assert_int_equal("Vertical Opacity 1-Row Guard", vr_one, 200, "1-row input preserves color without zeroing");
}

// 3. Testes de Efeitos (Shaders)
static void test_shaders(void) {
    printf(CLR_B "=== Testando Shaders (Efeitos Visuais) ===\n" CLR_N);

    int32_t intensity = 0;
    int32_t phase = 0;

    // Pulse shader logic (feixes de arco escuros em [0.20, 1.00], centro em 0.60)
    shader_pulse_fixed(100 << FIXED_SHIFT, 100 << FIXED_SHIFT, 100 << FIXED_SHIFT, 100 << FIXED_SHIFT, phase, &intensity);
    assert_fixed_near("Pulse Intensity Center", intensity, FLOAT_TO_FIXED(0.6), 500, "Pulse at center");
    int32_t min_pulse_inten = FIXED_ONE;
    for (int step = 0; step < 32; step++) {
        int32_t p_inten = 0;
        shader_pulse_fixed(100 << FIXED_SHIFT, 100 << FIXED_SHIFT, 100 << FIXED_SHIFT, 100 << FIXED_SHIFT, step * 50000, &p_inten);
        if (p_inten < min_pulse_inten) min_pulse_inten = p_inten;
    }
    assert_int_equal("Pulse Floor >= 0.20", min_pulse_inten >= 13107 ? 1 : 0, 1, "Mode 11 keeps >= 20% floor");
    assert_int_equal("Pulse Dark Beams < 0.30", min_pulse_inten < 20000 ? 1 : 0, 1, "Mode 11 preserves dark arc troughs");
}

// 4. Testes de CLI (src/core/cli.c)
static void test_cli_parser(void) {
    printf(CLR_B "=== Testando Parser CLI (cli.c) ===\n" CLR_N);

    struct termprism_options opts;
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_mode[] = {"tprism", "-m", "12", "--no-ansi", "-max-lines", "500"};
    int rc = termprism_cli_parse_arguments((int)(sizeof(argv_mode) / sizeof(argv_mode[0])), argv_mode, &opts);
    assert_int_equal("CLI Valid Parse RC", rc, 0, "Valid arguments return 0");
    assert_int_equal("CLI Mode Set", opts.anim_mode, 12, "-m 12 sets anim_mode=12");
    assert_int_equal("CLI Disable ANSI", opts.disable_ansi ? 1 : 0, 1, "--no-ansi sets disable_ansi");
    assert_int_equal("CLI Color Mode None", (int)opts.color_mode, (int)COLOR_NONE, "--no-ansi sets COLOR_NONE");
    assert_int_equal("CLI Max Lines", g_max_lines_limit, 500, "-max-lines 500 updates g_max_lines_limit");

    /* Preset matrix overrides mode to 10 while preserving explicit -s/-f */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_ok[] = {"tprism", "-s", "1.0", "-f", "2.5", "--preset", "matrix"};
    rc = termprism_cli_parse_arguments((int)(sizeof(argv_ok) / sizeof(argv_ok[0])), argv_ok, &opts);
    assert_int_equal("CLI Preset Parse RC", rc, 0, "Preset + rate flags return 0");
    assert_int_equal("CLI Matrix Mode", opts.anim_mode, 10, "--preset matrix sets anim_mode=10");
    assert_fixed_near("CLI Speed Scaled 1.0", opts.speed_fixed, 6553, 5, "-s 1.0 -> 0.1 fixed");
    assert_fixed_near("CLI Freq Scaled 2.5", opts.freq_fixed, 16384, 5, "-f 2.5 -> 0.25 fixed");

    /* Reject flag-eating on --lang */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_eat[] = {"tprism", "--lang", "-S"};
    rc = termprism_cli_parse_arguments(3, argv_eat, &opts);
    assert_int_equal("CLI Reject Flag Eat", rc, 3, "--lang -S returns error 3");

    /* Reject out-of-range -s 10.5 */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_bad_s[] = {"tprism", "-s", "10.5"};
    rc = termprism_cli_parse_arguments(3, argv_bad_s, &opts);
    assert_int_equal("CLI Reject -s 10.5", rc, 3, "-s 10.5 returns error 3");

    /* Unknown flag sets show_help_flag and returns 3 */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_unk[] = {"tprism", "--does-not-exist"};
    rc = termprism_cli_parse_arguments(2, argv_unk, &opts);
    assert_int_equal("CLI Unknown Flag RC", rc, 3, "Unknown flag returns 3");
    assert_int_equal("CLI Unknown Flag Help", opts.show_help_flag ? 1 : 0, 1, "Unknown flag sets show_help_flag");

    /* Restore default max lines */
    g_max_lines_limit = 10000;
}

// 5. Testes de desacoplamento entre velocidade (-s) e FPS (-F)
static void test_fps_decoupled_phase(void) {
    printf(CLR_B "=== Testando Fase Baseada em Tempo Real (FPS Desacoplado) ===\n" CLR_N);

    /* Em 1 segundo com velocidade padrão (13107 Q16.16/frame@60fps), o avanço total deve ser 60 * 13107 = 786420 */
    int32_t p_1s = termprism_compute_elapsed_phase(1000, 13107, 1000000ULL);
    assert_int_equal("Phase 1s Default Speed", p_1s, 1000 + (60 * 13107), "1s advances 60 * speed_fixed regardless of FPS");

    /* Mesmo em -s 0.001 (speed_fixed=6) a 360 FPS (2777us/frame), 1s acumula 360 sem travar em 0 */
    int32_t p_min_1s = termprism_compute_elapsed_phase(0, 6, 1000000ULL);
    assert_int_equal("Phase 1s Min Speed", p_min_1s, 360, "Min speed -s 0.001 advances cleanly at 1s");

    /* Em meio segundo (500ms) avança exatamente metade (30 * 13107) */
    int32_t p_half = termprism_compute_elapsed_phase(0, 13107, 500000ULL);
    assert_int_equal("Phase 500ms Parity", p_half, 30 * 13107, "500ms equals 30 frames at 60fps");

    /* Wrap-around mod 0x80000000 permanece não-negativo */
    int32_t p_wrap = termprism_compute_elapsed_phase(0x7FFFFFF0, 65536, 1000000ULL);
    assert_int_equal("Phase Wrap Non-Negative", p_wrap >= 0 ? 1 : 0, 1, "Wrapped phase stays in [0, 0x7FFFFFFF]");
}

// 6. Testes de -j, Quantização (niveis 0-5), Scanline Wrap e Presets
static void test_threads_quant_and_presets(void) {
    printf(CLR_B "=== Testando -j, Quantização (0-5), Scanline & Presets ===\n" CLR_N);

    struct termprism_options opts;
    /* -j valid / invalid */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_j[] = {"tprism", "-j", "8", "-S"};
    int rc = termprism_cli_parse_arguments(4, argv_j, &opts);
    assert_int_equal("CLI -j 8 RC", rc, 0, "-j 8 succeeds");
    assert_int_equal("CLI -j 8 value", opts.thread_count, 8, "thread_count == 8");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_j0[] = {"tprism", "-j", "0"};
    assert_int_equal("CLI -j 0 Reject", termprism_cli_parse_arguments(3, argv_j0, &opts), 3, "-j 0 rejected");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_jhi[] = {"tprism", "-j", "65"};
    assert_int_equal("CLI -j 65 Reject", termprism_cli_parse_arguments(3, argv_jhi, &opts), 3, "-j 65 rejected");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_jf[] = {"tprism", "-j", "2.5"};
    assert_int_equal("CLI -j 2.5 Reject", termprism_cli_parse_arguments(3, argv_jf, &opts), 3, "-j 2.5 rejected");

    /* Quantization default, explicit levels 1..5, and out-of-range rejection */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    assert_int_equal("Default Quant Level", opts.quantization_level, 0, "Default quantization is 0 (24-bit)");

    char *argv_qdef[] = {"tprism", "--quantized", "-S"};
    assert_int_equal("CLI --quantized default RC", termprism_cli_parse_arguments(3, argv_qdef, &opts), 0, "--quantized -S succeeds");
    assert_int_equal("CLI --quantized default level", opts.quantization_level, 2, "Default --quantized level is 2");
    assert_int_equal("CLI --quantized static flag", opts.static_mode ? 1 : 0, 1, "-S not eaten by --quantized");

    for (int lvl = 1; lvl <= 5; lvl++) {
        char num[4];
        snprintf(num, sizeof(num), "%d", lvl);
        termprism_cli_init_options(&opts, COLOR_TRUE);
        char *argv_ql[] = {"tprism", "-q", num};
        assert_int_equal("CLI -q level RC", termprism_cli_parse_arguments(3, argv_ql, &opts), 0, "-q 1..5 succeeds");
        assert_int_equal("CLI -q level val", opts.quantization_level, lvl, "quantization_level matches arg");
    }

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_q0[] = {"tprism", "-q", "0"};
    assert_int_equal("CLI -q 0 Reject", termprism_cli_parse_arguments(3, argv_q0, &opts), 3, "-q 0 rejected");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_q6[] = {"tprism", "-q", "6"};
    assert_int_equal("CLI -q 6 Reject", termprism_cli_parse_arguments(3, argv_q6, &opts), 3, "-q 6 rejected");

    /* Verify faithful 24-bit colors when quantization=0 vs distinct levels 1..5 */
    termprism_set_frequency(19660);
    termprism_set_gradient_angle(-65536);
    termprism_reset_palette();
    termprism_set_quantization_level(0);
    int r0, g0, b0;
    termprism_get_color(3 << FIXED_SHIFT, 2 << FIXED_SHIFT, 0, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 12345, &r0, &g0, &b0);

    /* Level 5 only outputs 4 values per channel: {0, 85, 170, 255} */
    termprism_set_quantization_level(5);
    for (int x = 0; x < 40; x++) {
        int rq, gq, bq;
        termprism_get_color(x << FIXED_SHIFT, 2 << FIXED_SHIFT, 0, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 12345, &rq, &gq, &bq);
        if ((rq % 85) != 0 || (gq % 85) != 0 || (bq % 85) != 0) {
            printf(CLR_R "FAIL: Quant level 5 non-multiple of 85 (%d, %d, %d)\n" CLR_N, rq, gq, bq);
            total_errors++;
            break;
        }
    }
    termprism_set_quantization_level(0);
    int r0_after, g0_after, b0_after;
    termprism_get_color(3 << FIXED_SHIFT, 2 << FIXED_SHIFT, 0, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 12345, &r0_after, &g0_after, &b0_after);
    assert_int_equal("Quant 0 faithful R", r0_after, r0, "Restoring level 0 matches exact 24-bit R");
    assert_int_equal("Quant 0 faithful G", g0_after, g0, "Restoring level 0 matches exact 24-bit G");
    assert_int_equal("Quant 0 faithful B", b0_after, b0, "Restoring level 0 matches exact 24-bit B");

    /* Mode 15 scanline wraps cyclically after 32 lines and stays >= 32768 */
    int32_t inten = 0;
    shader_scanline_fixed(0, 10 << FIXED_SHIFT, (32 + 10) << FIXED_SHIFT, &inten);
    assert_int_equal("Scanline Wrap Center", inten, FIXED_ONE, "phase=42 wraps onto y=10 with full intensity");
    int32_t inten_edge = 0;
    shader_scanline_fixed(0, 7 << FIXED_SHIFT, 0, &inten_edge);
    assert_int_equal("Scanline Smooth Edge >= 0.5", inten_edge >= 32768 ? 1 : 0, 1, "No dark trench below background 32768");

    /* Preset invariants: matrix & blood stay pure green / crimson, prism stays symmetric */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    shaders_set_preset("matrix", &opts);
    termprism_set_frequency(opts.freq_fixed);
    termprism_set_gradient_angle(opts.angle_fixed);
    int mr, mg, mb;
    termprism_get_color(10 << FIXED_SHIFT, 5 << FIXED_SHIFT, opts.anim_mode, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 65536, &mr, &mg, &mb);
    assert_int_equal("Preset Matrix Green Dominant", (mg > mr && mg > mb) ? 1 : 0, 1, "matrix green dominates without magenta");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    shaders_set_preset("prism", &opts);
    termprism_set_frequency(opts.freq_fixed);
    termprism_set_gradient_angle(opts.angle_fixed);
    int pr1, pg1, pb1, pr2, pg2, pb2;
    termprism_get_color(25 << FIXED_SHIFT, 12 << FIXED_SHIFT, opts.anim_mode, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 0, &pr1, &pg1, &pb1);
    termprism_get_color(55 << FIXED_SHIFT, 12 << FIXED_SHIFT, opts.anim_mode, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 0, &pr2, &pg2, &pb2);
    assert_int_equal("Preset Prism X Symmetry R", pr1, pr2, "prism symmetric left/right");
    assert_int_equal("Preset Prism X Symmetry G", pg1, pg2, "prism symmetric left/right");
    assert_int_equal("Preset Prism X Symmetry B", pb1, pb2, "prism symmetric left/right");
}

static void test_cli_color_modes_and_contexts(void) {
    printf(CLR_B "=== Testando --256/-b, Arquivo Posicional, Pares Gradient e TermprismContext ===\n" CLR_N);

    struct termprism_options opts;

    /* --256 / -2 e --basic / -b */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_256[] = {"tprism", "-2"};
    assert_int_equal("CLI -2 RC", termprism_cli_parse_arguments(2, argv_256, &opts), 0, "-2 succeeds");
    assert_int_equal("CLI -2 ColorMode", (int)opts.color_mode, (int)COLOR_256, "-2 sets COLOR_256");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_basic[] = {"tprism", "--basic", "banner.txt", "-S"};
    assert_int_equal("CLI --basic file RC", termprism_cli_parse_arguments(4, argv_basic, &opts), 0, "--basic banner.txt succeeds");
    assert_int_equal("CLI --basic ColorMode", (int)opts.color_mode, (int)COLOR_BASIC, "--basic sets COLOR_BASIC");
    assert_int_equal("CLI Positional File", (opts.input_file && strcmp(opts.input_file, "banner.txt") == 0) ? 1 : 0, 1, "banner.txt stored in input_file");

    /* Segundo argumento posicional solto deve retornar erro 3 */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_two_files[] = {"tprism", "a.txt", "b.txt"};
    assert_int_equal("CLI Reject Two Positional", termprism_cli_parse_arguments(3, argv_two_files, &opts), 3, "Two positional files rejected");

    /* --color1 sem --color2 e vice-versa devem falhar com erro 3 */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_c1_only[] = {"tprism", "--color1", "#FF0000"};
    assert_int_equal("CLI Reject --color1 Alone", termprism_cli_parse_arguments(3, argv_c1_only, &opts), 3, "--color1 without --color2 rejected");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_c2_only[] = {"tprism", "-c2", "#00FF00"};
    assert_int_equal("CLI Reject -c2 Alone", termprism_cli_parse_arguments(3, argv_c2_only, &opts), 3, "-c2 without -c1 rejected");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_c_pair[] = {"tprism", "-c1", "#FF0000", "-c2", "#00FF00"};
    assert_int_equal("CLI Gradient Pair RC", termprism_cli_parse_arguments(5, argv_c_pair, &opts), 0, "-c1 + -c2 succeeds");
    assert_int_equal("CLI Gradient Active", opts.custom_gradient_active ? 1 : 0, 1, "-c1 + -c2 activates custom gradient");

    /* Precedência por ordem na linha de comando: --preset depois de -c1/-c2 vence */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_grad_then_preset[] = {"tprism", "-c1", "#FF0000", "-c2", "#0000FF", "--preset", "matrix"};
    assert_int_equal("CLI Grad->Preset RC", termprism_cli_parse_arguments(7, argv_grad_then_preset, &opts), 0, "-c1/-c2 before --preset succeeds");
    assert_int_equal("CLI Grad->Preset Inactive", opts.custom_gradient_active ? 1 : 0, 0, "--preset clears custom_gradient_active");
    assert_int_equal("CLI Grad->Preset Mode", opts.anim_mode, 10, "--preset matrix mode=10");

    /* Precedência por ordem: -c1/-c2 depois de --preset vence */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_preset_then_grad[] = {"tprism", "--preset", "matrix", "-c1", "#FF0000", "-c2", "#0000FF"};
    assert_int_equal("CLI Preset->Grad RC", termprism_cli_parse_arguments(7, argv_preset_then_grad, &opts), 0, "--preset before -c1/-c2 succeeds");
    assert_int_equal("CLI Preset->Grad Active", opts.custom_gradient_active ? 1 : 0, 1, "trailing -c1/-c2 overrides preset gradient");

    /* Intercalado: -c1 antes e -c2 depois de --preset vence o par completo */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_interleaved[] = {"tprism", "-c1", "#FF0000", "--preset", "matrix", "-c2", "#0000FF"};
    assert_int_equal("CLI Interleaved Grad RC", termprism_cli_parse_arguments(7, argv_interleaved, &opts), 0, "-c1 --preset -c2 succeeds");
    assert_int_equal("CLI Interleaved Grad Active", opts.custom_gradient_active ? 1 : 0, 1, "completing -c2 after --preset activates custom gradient");

    /* shaders_set_preset sincroniza freq_fixed e angle_fixed no contexto padrão */
    termprism_cli_init_options(&opts, COLOR_TRUE);
    assert_int_equal("shaders_set_preset fire", shaders_set_preset("fire", &opts) ? 1 : 0, 1, "fire preset ok");
    assert_int_equal("Preset Syncs Default Freq", termprism_default_context()->freq_fixed, opts.freq_fixed, "default ctx freq synced");
    assert_int_equal("Preset Syncs Default Angle", termprism_default_context()->gradient_angle_fixed, opts.angle_fixed, "default ctx angle synced");

    /* Isolamento total entre múltiplas instâncias TermprismContext */
    TermprismContext ctx_a, ctx_b;
    termprism_context_init(&ctx_a);
    termprism_context_init(&ctx_b);
    struct termprism_options opt_a, opt_b;
    termprism_cli_init_options(&opt_a, COLOR_TRUE);
    termprism_cli_init_options(&opt_b, COLOR_TRUE);
    assert_int_equal("Ctx Preset Matrix", shaders_ctx_set_preset("matrix", &opt_a, &ctx_a) ? 1 : 0, 1, "ctx_a matrix ok");
    assert_int_equal("Ctx Preset Blood", shaders_ctx_set_preset("blood", &opt_b, &ctx_b) ? 1 : 0, 1, "ctx_b blood ok");

    int ar, ag, ab, br, bg, bb;
    termprism_ctx_get_color(&ctx_a, 10 << FIXED_SHIFT, 5 << FIXED_SHIFT, opt_a.anim_mode, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 65536, &ar, &ag, &ab);
    termprism_ctx_get_color(&ctx_b, 10 << FIXED_SHIFT, 5 << FIXED_SHIFT, opt_b.anim_mode, 40 << FIXED_SHIFT, 12 << FIXED_SHIFT, 65536, &br, &bg, &bb);
    assert_int_equal("Ctx A Green Dominant", (ag > ar && ag > ab) ? 1 : 0, 1, "ctx_a stays matrix green");
    assert_int_equal("Ctx B Red Dominant", (br > bg && br > bb) ? 1 : 0, 1, "ctx_b stays blood red without clobbering ctx_a");

    /* Alterar ctx_a para quantização 5 não afeta ctx_b nem o contexto padrão global */
    termprism_ctx_set_quantization_level(&ctx_a, 5);
    assert_int_equal("Ctx Quant Isolation", ctx_b.quantization_level, 0, "ctx_b remains unquantized");
    assert_int_equal("Global Quant Isolation", termprism_default_context()->quantization_level, 0, "default context stays unaffected");
}


typedef struct {
    wchar_t buf[256];
    size_t len;
    int color_calls;
} RevealTestCap;

static void rcap_set_color(RenderDriver *self, int r, int g, int b) {
    (void)r; (void)g; (void)b;
    RevealTestCap *c = (RevealTestCap *)self->ctx;
    c->color_calls++;
}

static void rcap_reset_color(RenderDriver *self) {
    (void)self;
}

static void rcap_put_char(RenderDriver *self, wchar_t ch) {
    RevealTestCap *c = (RevealTestCap *)self->ctx;
    if (c->len < 255U) c->buf[c->len++] = ch;
}

static void test_reveal_effect_parsing(void) {

    RevealEffectType eff = REVEAL_NONE;
    assert_int_equal("Parse waves", reveal_parse_effect("waves", &eff) ? 1 : 0, 1, "waves parsed");
    assert_int_equal("Parsed waves enum", (int)eff, (int)REVEAL_WAVES, "REVEAL_WAVES");
    assert_int_equal("Parse BEAMS case", reveal_parse_effect("BEAMS", &eff) ? 1 : 0, 1, "BEAMS parsed");
    assert_int_equal("Parsed beams enum", (int)eff, (int)REVEAL_BEAMS, "REVEAL_BEAMS");
    assert_int_equal("Parse burn", reveal_parse_effect("burn", &eff) ? 1 : 0, 1, "burn parsed");
    assert_int_equal("Parse expand", reveal_parse_effect("expand", &eff) ? 1 : 0, 1, "expand parsed");
    assert_int_equal("Parsed expand enum", (int)eff, (int)REVEAL_EXPAND, "REVEAL_EXPAND");
    assert_int_equal("Parse middleout", reveal_parse_effect("middleout", &eff) ? 1 : 0, 1, "middleout parsed");
    assert_int_equal("Parsed middleout enum", (int)eff, (int)REVEAL_MIDDLEOUT, "REVEAL_MIDDLEOUT");
    assert_int_equal("Parse sweep", reveal_parse_effect("sweep", &eff) ? 1 : 0, 1, "sweep parsed");
    assert_int_equal("Parsed sweep enum", (int)eff, (int)REVEAL_SWEEP, "REVEAL_SWEEP");
    assert_int_equal("Parse print", reveal_parse_effect("print", &eff) ? 1 : 0, 1, "print parsed");
    assert_int_equal("Parsed print enum", (int)eff, (int)REVEAL_PRINT, "REVEAL_PRINT");
    assert_int_equal("Parse rings", reveal_parse_effect("rings", &eff) ? 1 : 0, 1, "rings parsed");
    assert_int_equal("Parsed rings enum", (int)eff, (int)REVEAL_RINGS, "REVEAL_RINGS");
    assert_int_equal("Parse vhstape", reveal_parse_effect("vhstape", &eff) ? 1 : 0, 1, "vhstape parsed");
    assert_int_equal("Parsed vhstape enum", (int)eff, (int)REVEAL_VHSTAPE, "REVEAL_VHSTAPE");
    assert_int_equal("Parse invalid fails", reveal_parse_effect("invalid_fx", &eff) ? 1 : 0, 0, "invalid rejected");
    assert_int_equal("Parse NULL fails", reveal_parse_effect(NULL, &eff) ? 1 : 0, 0, "NULL rejected");

    RevealEffectType rnd1 = reveal_pick_random(42U);
    RevealEffectType rnd2 = reveal_pick_random(42U);
    assert_int_equal("Random effect deterministic", (int)rnd1, (int)rnd2, "same seed picks same effect");
    assert_int_equal("Random effect range", (rnd1 >= REVEAL_WAVES && rnd1 < REVEAL_EFFECT_COUNT) ? 1 : 0, 1, "valid effect");

}

static void test_reveal_cli_flags(void) {
    /* CLI flags -e / --effect / -R / -wr / --always-reveal */
    struct termprism_options opts;
    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_eff[] = {"tprism", "-e", "rain", "-s", "5.0"};
    assert_int_equal("CLI -e rain RC", termprism_cli_parse_arguments(5, argv_eff, &opts), 0, "-e rain valid");
    assert_int_equal("CLI -e rain value", (int)opts.reveal_effect, (int)REVEAL_RAIN, "REVEAL_RAIN set");
    assert_int_equal("CLI always_reveal default", opts.always_reveal ? 1 : 0, 0, "always_reveal off by default");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_rnd[] = {"tprism", "-R"};
    assert_int_equal("CLI -R RC", termprism_cli_parse_arguments(2, argv_rnd, &opts), 0, "-R valid");
    assert_int_equal("CLI -R flag", opts.random_effect ? 1 : 0, 1, "random_effect set");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_wr[] = {"tprism", "-wr", "-e", "vhstape"};
    assert_int_equal("CLI -wr -e vhstape RC", termprism_cli_parse_arguments(4, argv_wr, &opts), 0, "-wr valid");
    assert_int_equal("CLI -wr flag", opts.always_reveal ? 1 : 0, 1, "always_reveal set by -wr");
    assert_int_equal("CLI -wr effect", (int)opts.reveal_effect, (int)REVEAL_VHSTAPE, "REVEAL_VHSTAPE set");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_wr_long[] = {"tprism", "--always-reveal", "-R"};
    assert_int_equal("CLI --always-reveal -R RC", termprism_cli_parse_arguments(3, argv_wr_long, &opts), 0, "--always-reveal valid");
    assert_int_equal("CLI --always-reveal flag", opts.always_reveal ? 1 : 0, 1, "always_reveal set by long flag");
    assert_int_equal("CLI --always-reveal + -R", opts.random_effect ? 1 : 0, 1, "random_effect set with --always-reveal");

    termprism_cli_init_options(&opts, COLOR_TRUE);
    char *argv_bad[] = {"tprism", "--effect", "bogus"};
    assert_int_equal("CLI invalid effect RC", termprism_cli_parse_arguments(3, argv_bad, &opts), 3, "invalid effect fails");

}

static void test_reveal_cli_and_parsing(void) {
    test_reveal_effect_parsing();
    test_reveal_cli_flags();
    /* Virtual speed scaling */
    uint64_t ms_def = reveal_virtual_ms(1000000ULL, 13107);
    uint64_t ms_fast = reveal_virtual_ms(1000000ULL, 65536);
    assert_int_equal("Reveal default 1s ms", (ms_def >= 995ULL && ms_def <= 1005ULL) ? 1 : 0, 1, "1x virtual ms");
    assert_int_equal("Reveal 5x speed ms", (ms_fast >= 4990ULL && ms_fast <= 5010ULL) ? 1 : 0, 1, "5x virtual ms");

}

static int check_reveal_grid_settled(const RevealEngine *eng) {
    for (size_t i = 0; i < eng->total_cells; i++) {
        if (eng->cells[i].state != RCELL_SETTLED ||
            eng->cells[i].display_ch != eng->cells[i].target_ch ||
            eng->cells[i].tint_mode != RTINT_SHADER ||
            eng->cells[i].intensity != 0U) {
            return 0;
        }
    }
    return 1;
}

static void verify_single_reveal_effect(const Content *content, const TermprismContext *nctx,
                                        RevealEffectType eff, const wchar_t *line2, size_t line0_len) {
    RevealEngine eng;
    assert_int_equal("RevealEngine init", reveal_engine_init(&eng, content, eff, 1337U, -65536, true) ? 1 : 0, 1, "init succeeds");
    assert_int_equal("Initial not completed", eng.completed ? 1 : 0, 0, "t=0 incomplete");

    reveal_engine_step(&eng, eng.duration_ms / 2U);
    RevealTestCap cap_mid = {{0}, 0, 0};
    RenderDriver drv_mid = {rcap_set_color, rcap_reset_color, rcap_put_char, &cap_mid, COLOR_TRUE};
    reveal_render_line(&eng, nctx, 0, 0, 0, 0, 5 << FIXED_SHIFT, 1 << FIXED_SHIFT, 8 << FIXED_SHIFT, &drv_mid);
    assert_int_equal("Mid-reveal line length", (int)cap_mid.len, (int)line0_len, "exact column width preserved");

    reveal_engine_step(&eng, (uint64_t)eng.duration_ms + 500ULL);
    assert_int_equal("Final completed", eng.completed ? 1 : 0, 1, "all cells settled");
    assert_int_equal("Settled grid exact target_ch", check_reveal_grid_settled(&eng), 1, "final matrix matches original text");

    RevealTestCap cap_end = {{0}, 0, 0};
    RenderDriver drv_end = {rcap_set_color, rcap_reset_color, rcap_put_char, &cap_end, COLOR_NONE};
    reveal_render_line(&eng, nctx, 2, 2 << FIXED_SHIFT, 0, 0, 5 << FIXED_SHIFT, 1 << FIXED_SHIFT, 8 << FIXED_SHIFT, &drv_end);
    cap_end.buf[cap_end.len] = L'\0';
    assert_int_equal("Final UTF-8 line exact", wcscmp(cap_end.buf, line2) == 0 ? 1 : 0, 1, "no-ansi settled line matches input");

    reveal_engine_step(&eng, (uint64_t)eng.duration_ms + 500ULL);
    assert_int_equal("Final completed", eng.completed ? 1 : 0, 1, "all cells settled");

    reveal_engine_step(&eng, 0ULL);
    assert_int_equal("Rewind incomplete", eng.completed ? 1 : 0, 0, "cycle rewind resets completed");
    reveal_engine_free(&eng);
}

static void verify_sweep_reveal_ghost(const Content *content) {
    /* REVEAL_SWEEP enters RTINT_DIM_GHOST between forward and reverse passes */
    RevealEngine sweep_eng;
    assert_int_equal("Sweep init", reveal_engine_init(&sweep_eng, content, REVEAL_SWEEP, 77U, -65536, true) ? 1 : 0, 1, "sweep init ok");
    reveal_engine_step(&sweep_eng, sweep_eng.duration_ms / 2U);
    int saw_ghost = 0;
    for (size_t i = 0; i < sweep_eng.total_cells; i++) {
        if (sweep_eng.cells[i].state == RCELL_ACTIVE && sweep_eng.cells[i].tint_mode == RTINT_DIM_GHOST) {
            saw_ghost = 1;
            break;
        }
    }
    assert_int_equal("Sweep dim ghost midpoint", saw_ghost, 1, "forward sweep reveals dim ghost before colorizing pass");
    reveal_engine_free(&sweep_eng);

}

static void verify_whitespace_reveal(void) {
    /* Whitespace-only input must complete gracefully without hanging */
    wchar_t ws_line[] = L"    \t  ";
    wchar_t *ws_lines[1] = {ws_line};
    size_t ws_lens[1] = {wcslen(ws_line)};
    Content ws_content = {0};
    ws_content.lines = ws_lines;
    ws_content.line_lens = ws_lens;
    ws_content.count = 1;
    ws_content.max_line_len = (int)ws_lens[0];
    RevealEngine ws_eng;
    assert_int_equal("Whitespace-only reveal init", reveal_engine_init(&ws_eng, &ws_content, REVEAL_RAIN, 99U, -65536, false) ? 1 : 0, 1, "whitespace init ok");
    assert_int_equal("Whitespace-only completed immediately", ws_eng.completed ? 1 : 0, 1, "never hangs");
    reveal_engine_free(&ws_eng);
}

static void test_reveal_state_matrix(void) {
    printf(CLR_B "=== Testando Efeitos de Revelação (Matrizes de Estado) ===\n" CLR_N);
    test_reveal_cli_and_parsing();
    /* State-matrix lifecycle across all 14 effects */
    wchar_t line0[] = L"TERMPRISM  2026";
    wchar_t line1[] = L"";
    wchar_t line2[] = L"  █▓▒░  OK";
    wchar_t *lines[3] = {line0, line1, line2};
    size_t lens[3] = {wcslen(line0), wcslen(line1), wcslen(line2)};
    Content content = {0};
    content.lines = lines;
    content.line_lens = lens;
    content.count = 3;
    content.max_line_len = (int)lens[0];

    TermprismContext nctx;
    termprism_context_init(&nctx);

    for (int e = (int)REVEAL_WAVES; e < (int)REVEAL_EFFECT_COUNT; e++) {
        verify_single_reveal_effect(&content, &nctx, (RevealEffectType)e, line2, lens[0]);
    }
    verify_sweep_reveal_ghost(&content);
    verify_whitespace_reveal();
}

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;
    printf("--- Iniciando Suíte de Testes Termprism ---\n");

    test_math_comprehensive();
    test_render_logic();
    test_shaders();
    test_cli_parser();
    test_fps_decoupled_phase();
    test_threads_quant_and_presets();
    test_cli_color_modes_and_contexts();
    test_reveal_state_matrix();

    if (total_errors > 0) {
        printf(CLR_R "\nRelatório: %d erros detectados.\n" CLR_N, total_errors);
        return 1;
    } else {
        printf(CLR_G "\nRelatório: Todos os testes passaram com sucesso!\n" CLR_N);
        return 0;
    }
}
