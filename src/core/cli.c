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

#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE

#include "neonx.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

int g_max_lines_limit = 10000;

static void print_error_msg(const char *msg, const char *arg1, const char *arg2) {
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif
    if (arg2) fprintf(stderr, msg, arg1, arg2);
    else if (arg1) fprintf(stderr, msg, arg1);
    else fprintf(stderr, "%s", msg);
#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif
}

static bool looks_like_numeric_token(const char *s) {
    if (!s || !*s) return false;
    return isdigit((unsigned char)s[0]) ||
           (s[0] == '.' && isdigit((unsigned char)s[1])) ||
           ((s[0] == '-' || s[0] == '+') && (isdigit((unsigned char)s[1]) || s[1] == '.'));
}

static int handle_numeric_argument(const char *arg, const char *val, struct neonx_options *opts) {
    if (!arg || !val || !opts) return 3;

    bool ok = false;
    int32_t num_fixed = neonx_str_to_fixed(val, &ok);
    if (!ok) {
        print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), arg, val);
        return 3;
    }

    if (!strcmp(arg, "-o")) {
        if (num_fixed < 0 || num_fixed > FIXED_ONE) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-o", val);
            return 3;
        }
        opts->vertical_opacity = false;
        neonx_set_vertical_opacity(false);
        neonx_set_opacity(num_fixed);
        return 0;
    }

    if (!strcmp(arg, "-O")) {
        if (num_fixed < 0 || num_fixed > FIXED_ONE) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-O", val);
            return 3;
        }
        opts->vertical_opacity = true;
        neonx_set_vertical_opacity(true);
        neonx_set_opacity(num_fixed);
        return 0;
    }

    if (!strcmp(arg, "-F")) {
        int64_t fps = 0;
        if (!neonx_str_to_int(val, INT64_MIN, INT64_MAX, &fps)) {
            print_error_msg(MSG(MSG_ERR_MUST_BE_INTEGER), "-F", NULL);
            return 3;
        }
        if (fps <= 0) {
            print_error_msg(MSG(MSG_ERR_MUST_BE_POSITIVE), "-F", NULL);
            return 3;
        }
        if (fps > 360) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-F", val);
            return 3;
        }
        opts->frame_time_us = (uint32_t)(1000000LL / fps);
        return 0;
    }

    if (!strcmp(arg, "-m")) {
        int64_t mode = 0;
        if (!neonx_str_to_int(val, INT64_MIN, INT64_MAX, &mode)) {
            fprintf(stderr, "%s", MSG(MSG_ERR_INVALID_INTEGER));
            return 3;
        }
        if (mode < 0 || mode > MAX_ANIM_MODE) {
            fprintf(stderr, "%s", MSG(MSG_ERR_MODE_LIMIT));
            return 4;
        }
        opts->anim_mode = (int)mode;
        return 0;
    }

    if (!strcmp(arg, "-c")) {
        int64_t width = 0;
        if (!neonx_str_to_int(val, INT64_MIN, INT64_MAX, &width)) {
            print_error_msg(MSG(MSG_ERR_MUST_BE_INTEGER), "-c", NULL);
            return 3;
        }
        if (width <= 0 || width > 65535) {
            print_error_msg(MSG(MSG_ERR_MUST_BE_POSITIVE), "-c", NULL);
            return 3;
        }
        opts->fixed_width = (int)width;
        return 0;
    }

    if (!strcmp(arg, "-d")) {
        if (num_fixed < 0) {
            fprintf(stderr, "%s", MSG(MSG_ERR_DURATION_NEGATIVE));
            return 3;
        }
        opts->duration_fixed = num_fixed;
        opts->duration_us = ((uint64_t)num_fixed * (uint64_t)1000000U) / (uint64_t)FIXED_ONE;
        return 0;
    }

    if (!strcmp(arg, "-j")) {
        int64_t threads = 0;
        if (!neonx_str_to_int(val, INT64_MIN, INT64_MAX, &threads)) {
            print_error_msg(MSG(MSG_ERR_MUST_BE_INTEGER), "-j", NULL);
            return 3;
        }
        if (threads <= 0 || threads > MAX_RENDER_THREADS) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-j", val);
            return 3;
        }
        opts->thread_count = (int)threads;
        return 0;
    }

    if (!strcmp(arg, "-s")) {
        bool rate_ok = false;
        int32_t scaled = neonx_parse_scaled_rate(val, &rate_ok);
        if (!rate_ok) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-s", val);
            return 3;
        }
        opts->speed_fixed = scaled;
        opts->speed_set = true;
    } else if (!strcmp(arg, "-f")) {
        bool rate_ok = false;
        int32_t scaled = neonx_parse_scaled_rate(val, &rate_ok);
        if (!rate_ok) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-f", val);
            return 3;
        }
        opts->freq_fixed = scaled;
        opts->freq_set = true;
    } else if (!strcmp(arg, "-A")) {
        opts->angle_fixed = num_fixed;
        opts->angle_set = true;
    }

    return 0;
}

void neonx_cli_init_options(struct neonx_options *opts, ColorMode color_mode) {
    if (!opts) return;
    memset(opts, 0, sizeof(*opts));
    opts->color_mode = color_mode;
    opts->speed_fixed = 13107;
    opts->freq_fixed = 19660;
    opts->angle_fixed = -65536;
    opts->frame_time_us = 16666;
    neonx_set_quantization_level(0);
}

int neonx_cli_parse_arguments(int argc, char *argv[], struct neonx_options *opts) {
    if (!opts) return 3;

    for (int i = 1; i < argc; i++) {
        char *arg = argv[i];

        if (!strcmp(arg, "-max-lines") || !strcmp(arg, "-mxl")) {
            if (i + 1 >= argc) {
                print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                return 3;
            }
            int64_t val_int = 0;
            if (!neonx_str_to_int(argv[++i], 1, 1000000, &val_int)) {
                print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-max-lines", argv[i]);
                return 3;
            }
            g_max_lines_limit = (int)val_int;
            if (g_max_lines_limit < 100) g_max_lines_limit = 100;
            continue;
        }
        if (!strcmp(arg, "-P") || !strcmp(arg, "-p")) {
            if (i + 1 >= argc || !looks_like_numeric_token(argv[i + 1])) {
                if (i + 1 < argc && argv[i + 1][0] != '-') {
                    /* Non-numeric, non-flag token should still report invalid number */
                } else {
                    print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                    return 3;
                }
            }
            bool ok = false;
            opts->phase_fixed = neonx_str_to_fixed(argv[++i], &ok);
            if (!ok) {
                print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), arg, argv[i]);
                return 3;
            }
            opts->phase_fixed_set = true;
            continue;
        }
        if (!strcmp(arg, "-h") || !strcmp(arg, "--help")) { opts->show_help_flag = true; continue; }
        if (!strcmp(arg, "-v") || !strcmp(arg, "--version")) { opts->show_version_flag = true; continue; }
        if (!strcmp(arg, "--spin")) { opts->spin_flag = true; continue; }
        if (!strcmp(arg, "-S") || !strcmp(arg, "--static")) { opts->static_mode = true; continue; }
        if (!strcmp(arg, "-L")) { opts->stream_mode = true; continue; }
        if (!strcmp(arg, "--quantized") || !strcmp(arg, "-q")) {
            int qlevel = 2;
            if (i + 1 < argc && looks_like_numeric_token(argv[i + 1])) {
                int64_t parsed_q = 0;
                const char *qtok = argv[++i];
                if (!neonx_str_to_int(qtok, INT64_MIN, INT64_MAX, &parsed_q) ||
                    parsed_q < 1 || parsed_q > 5) {
                    print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), arg, qtok);
                    return 3;
                }
                qlevel = (int)parsed_q;
            }
            opts->quantization_level = qlevel;
            neonx_set_quantization_level(qlevel);
            continue;
        }
        if (!strcmp(arg, "--no-ansi") || !strcmp(arg, "-no")) {
            opts->disable_ansi = true;
            opts->color_mode = COLOR_NONE;
            continue;
        }
        if (!strcmp(arg, "--fo")) {
            opts->matte_mode = true;
            neonx_set_matte_mode(true);
            if (i + 1 < argc && looks_like_numeric_token(argv[i + 1])) {
                bool ok = false;
                int32_t intensity = neonx_str_to_fixed(argv[++i], &ok);
                if (!ok || intensity < 0 || intensity > FIXED_ONE) {
                    print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "--fo", argv[i]);
                    return 3;
                }
                neonx_set_matte_intensity(intensity);
            }
            continue;
        }

        if (!strcmp(arg, "--lang")) {
            if (i + 1 >= argc || argv[i + 1][0] == '-') {
                print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                return 3;
            }
            msgs_set_language(argv[++i]);
            continue;
        }

        if (!strcmp(arg, "--color1") || !strcmp(arg, "-c1")) {
            if (i + 1 >= argc || argv[i + 1][0] == '-') {
                print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                return 3;
            }
            int r, g, b;
            if (neonx_parse_hex_color(argv[++i], &r, &g, &b)) {
                opts->c1_r = r; opts->c1_g = g; opts->c1_b = b;
                opts->c1_set = true;
            } else {
                print_error_msg(MSG(MSG_ERR_INVALID_OPTION), argv[i], NULL);
                return 3;
            }
            continue;
        }
        if (!strcmp(arg, "--color2") || !strcmp(arg, "-c2")) {
            if (i + 1 >= argc || argv[i + 1][0] == '-') {
                print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                return 3;
            }
            int r, g, b;
            if (neonx_parse_hex_color(argv[++i], &r, &g, &b)) {
                opts->c2_r = r; opts->c2_g = g; opts->c2_b = b;
                opts->c2_set = true;
            } else {
                print_error_msg(MSG(MSG_ERR_INVALID_OPTION), argv[i], NULL);
                return 3;
            }
            continue;
        }

        if (!strcmp(arg, "--preset") || !strcmp(arg, "-pre")) {
            if (i + 1 >= argc || argv[i + 1][0] == '-') {
                print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                return 3;
            }
            const char *preset_val = argv[++i];
            if (!shaders_set_preset(preset_val, opts)) {
                print_error_msg(MSG(MSG_ERR_INVALID_OPTION), preset_val, NULL);
                return 3;
            }
            continue;
        }

        const char *numeric_flags[] = {"-d", "-s", "-f", "-m", "-A", "-c", "-o", "-F", "-O", "-j", NULL};
        bool found_numeric = false;
        for (int k = 0; numeric_flags[k]; k++) {
            if (!strcmp(arg, numeric_flags[k])) {
                if (i + 1 >= argc || (argv[i + 1][0] == '-' && !isdigit((unsigned char)argv[i + 1][1]) && argv[i + 1][1] != '.')) {
                    print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                    return 3;
                }
                int res = handle_numeric_argument(arg, argv[++i], opts);
                if (res != 0) return res;
                found_numeric = true;
                break;
            }
        }
        if (found_numeric) continue;

        print_error_msg(MSG(MSG_ERR_INVALID_OPTION), arg, NULL);
        opts->show_help_flag = true;
        return 3;
    }
    return 0;
}
