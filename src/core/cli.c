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

#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE

#include "termprism.h"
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

static int apply_opacity_arg(const char *flag, const char *val, bool vertical,
                             int32_t num_fixed, struct termprism_options *opts) {
    if (num_fixed < 0 || num_fixed > FIXED_ONE) {
        print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), flag, val);
        return 3;
    }
    opts->vertical_opacity = vertical;
    termprism_set_vertical_opacity(vertical);
    termprism_set_opacity(num_fixed);
    return 0;
}

static int apply_fps_arg(const char *val, struct termprism_options *opts) {
    int64_t fps = 0;
    if (!termprism_str_to_int(val, INT64_MIN, INT64_MAX, &fps)) {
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

static int apply_mode_arg(const char *val, struct termprism_options *opts) {
    int64_t mode = 0;
    if (!termprism_str_to_int(val, INT64_MIN, INT64_MAX, &mode)) {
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

static int apply_width_arg(const char *val, struct termprism_options *opts) {
    int64_t width = 0;
    if (!termprism_str_to_int(val, INT64_MIN, INT64_MAX, &width)) {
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

static int apply_threads_arg(const char *val, struct termprism_options *opts) {
    int64_t threads = 0;
    if (!termprism_str_to_int(val, INT64_MIN, INT64_MAX, &threads)) {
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

static int apply_rate_or_angle_arg(const char *arg, const char *val,
                                   int32_t num_fixed, struct termprism_options *opts) {
    if (!strcmp(arg, "-A")) {
        opts->angle_fixed = num_fixed;
        opts->angle_set = true;
        return 0;
    }
    bool rate_ok = false;
    int32_t scaled = termprism_parse_scaled_rate(val, &rate_ok);
    if (!rate_ok) {
        print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), arg, val);
        return 3;
    }
    if (!strcmp(arg, "-s")) {
        opts->speed_fixed = scaled;
        opts->speed_set = true;
    } else if (!strcmp(arg, "-f")) {
        opts->freq_fixed = scaled;
        opts->freq_set = true;
    }
    return 0;
}

static int handle_numeric_argument(const char *arg, const char *val, struct termprism_options *opts) {
    if (!arg || !val || !opts) return 3;

    bool ok = false;
    int32_t num_fixed = termprism_str_to_fixed(val, &ok);
    if (!ok) {
        print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), arg, val);
        return 3;
    }

    if (!strcmp(arg, "-o")) return apply_opacity_arg("-o", val, false, num_fixed, opts);
    if (!strcmp(arg, "-O")) return apply_opacity_arg("-O", val, true, num_fixed, opts);
    if (!strcmp(arg, "-F")) return apply_fps_arg(val, opts);
    if (!strcmp(arg, "-m")) return apply_mode_arg(val, opts);
    if (!strcmp(arg, "-c")) return apply_width_arg(val, opts);
    if (!strcmp(arg, "-j")) return apply_threads_arg(val, opts);
    if (!strcmp(arg, "-d")) {
        if (num_fixed < 0) {
            fprintf(stderr, "%s", MSG(MSG_ERR_DURATION_NEGATIVE));
            return 3;
        }
        opts->duration_fixed = num_fixed;
        opts->duration_us = ((uint64_t)num_fixed * (uint64_t)1000000U) / (uint64_t)FIXED_ONE;
        return 0;
    }
    return apply_rate_or_angle_arg(arg, val, num_fixed, opts);
}

void termprism_cli_init_options(struct termprism_options *opts, ColorMode color_mode) {
    if (!opts) return;
    memset(opts, 0, sizeof(*opts));
    opts->color_mode = color_mode;
    opts->speed_fixed = 13107;
    opts->freq_fixed = 19660;
    opts->angle_fixed = -65536;
    opts->frame_time_us = 16666;
    termprism_set_quantization_level(0);
}

static bool handle_color_mode_flag(const char *arg, struct termprism_options *opts) {
    if (!strcmp(arg, "--no-ansi") || !strcmp(arg, "-no")) {
        opts->disable_ansi = true;
        opts->color_mode = COLOR_NONE;
        return true;
    }
    if (!strcmp(arg, "--256") || !strcmp(arg, "-2")) {
        opts->disable_ansi = false;
        opts->color_mode = COLOR_256;
        return true;
    }
    if (!strcmp(arg, "--basic") || !strcmp(arg, "-b")) {
        opts->disable_ansi = false;
        opts->color_mode = COLOR_BASIC;
        return true;
    }
    return false;
}

static bool handle_bool_flag(const char *arg, struct termprism_options *opts) {
    const struct {
        const char *short_opt;
        const char *long_opt;
        bool *field;
    } map[] = {
        {"-h",  "--help",          &opts->show_help_flag},
        {"-v",  "--version",       &opts->show_version_flag},
        {"--spin", NULL,           &opts->spin_flag},
        {"-wr", "--always-reveal", &opts->always_reveal},
        {"-S",  "--static",        &opts->static_mode},
        {"-L",  NULL,              &opts->stream_mode},
    };
    for (size_t i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
        if (!strcmp(arg, map[i].short_opt) || (map[i].long_opt && !strcmp(arg, map[i].long_opt))) {
            *(map[i].field) = true;
            return true;
        }
    }
    return false;
}

static bool handle_simple_flag(const char *arg, struct termprism_options *opts) {
    if (handle_bool_flag(arg, opts) || handle_color_mode_flag(arg, opts)) {
        return true;
    }
    if (!strcmp(arg, "-R") || !strcmp(arg, "--random-effect")) {
        opts->random_effect = true;
        opts->reveal_effect = reveal_pick_random((uint32_t)opts->phase_fixed ^ 0x524556U);
        return true;
    }
    return false;
}

static bool handle_max_lines_arg(const char *arg, const char *next_arg, int *idx,
                                 struct termprism_options *opts, int *out_rc) {
    (void)opts;
    if (strcmp(arg, "-max-lines") != 0 && strcmp(arg, "-mxl") != 0) return false;
    if (!next_arg) {
        print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
        *out_rc = 3;
        return true;
    }
    (*idx)++;
    int64_t val_int = 0;
    if (!termprism_str_to_int(next_arg, 1, 1000000, &val_int)) {
        print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "-max-lines", next_arg);
        *out_rc = 3;
        return true;
    }
    g_max_lines_limit = (int)val_int;
    if (g_max_lines_limit < 100) g_max_lines_limit = 100;
    return true;
}

static bool handle_phase_arg(const char *arg, const char *next_arg, int *idx,
                             struct termprism_options *opts, int *out_rc) {
    if (strcmp(arg, "-P") != 0 && strcmp(arg, "-p") != 0) return false;
    if (!next_arg || (!looks_like_numeric_token(next_arg) && next_arg[0] == '-')) {
        print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
        *out_rc = 3;
        return true;
    }
    (*idx)++;
    bool ok = false;
    opts->phase_fixed = termprism_str_to_fixed(next_arg, &ok);
    if (!ok) {
        print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), arg, next_arg);
        *out_rc = 3;
        return true;
    }
    opts->phase_fixed_set = true;
    return true;
}

static bool handle_quantized_arg(const char *arg, const char *next_arg, int *idx,
                                 struct termprism_options *opts, int *out_rc) {
    if (strcmp(arg, "--quantized") != 0 && strcmp(arg, "-q") != 0) return false;
    int qlevel = 2;
    if (next_arg && looks_like_numeric_token(next_arg)) {
        (*idx)++;
        int64_t parsed_q = 0;
        if (!termprism_str_to_int(next_arg, INT64_MIN, INT64_MAX, &parsed_q) ||
            parsed_q < 1 || parsed_q > 5) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), arg, next_arg);
            *out_rc = 3;
            return true;
        }
        qlevel = (int)parsed_q;
    }
    opts->quantization_level = qlevel;
    termprism_set_quantization_level(qlevel);
    return true;
}

static bool handle_fo_arg(const char *arg, const char *next_arg, int *idx,
                          struct termprism_options *opts, int *out_rc) {
    if (strcmp(arg, "--fo") != 0) return false;
    opts->matte_mode = true;
    termprism_set_matte_mode(true);
    if (next_arg && looks_like_numeric_token(next_arg)) {
        (*idx)++;
        bool ok = false;
        int32_t intensity = termprism_str_to_fixed(next_arg, &ok);
        if (!ok || intensity < 0 || intensity > FIXED_ONE) {
            print_error_msg(MSG(MSG_ERR_INVALID_NUMBER), "--fo", next_arg);
            *out_rc = 3;
            return true;
        }
        termprism_set_matte_intensity(intensity);
    }
    return true;
}

static bool handle_effect_arg(const char *arg, const char *next_arg, int *idx,
                              struct termprism_options *opts, int *out_rc) {
    if (strcmp(arg, "--effect") != 0 && strcmp(arg, "-e") != 0) return false;
    if (!next_arg || next_arg[0] == '-') {
        print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
        *out_rc = 3;
        return true;
    }
    (*idx)++;
    RevealEffectType eff = REVEAL_NONE;
    if (!reveal_parse_effect(next_arg, &eff)) {
        print_error_msg(MSG(MSG_ERR_INVALID_EFFECT), next_arg, NULL);
        *out_rc = 3;
        return true;
    }
    opts->reveal_effect = eff;
    opts->random_effect = false;
    return true;
}

static bool handle_text_arg(const char *arg, const char *next_arg, int *idx,
                            struct termprism_options *opts, int *out_rc) {
    bool is_lang = (!strcmp(arg, "--lang"));
    bool is_preset = (!strcmp(arg, "--preset") || !strcmp(arg, "-pre"));
    if (!is_lang && !is_preset) return false;
    if (!next_arg || next_arg[0] == '-') {
        print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
        *out_rc = 3;
        return true;
    }
    (*idx)++;
    if (is_lang) {
        msgs_set_language(next_arg);
    } else if (!shaders_set_preset(next_arg, opts)) {
        print_error_msg(MSG(MSG_ERR_INVALID_OPTION), next_arg, NULL);
        *out_rc = 3;
    }
    return true;
}

static bool handle_color_arg(const char *arg, const char *next_arg, int *idx,
                             struct termprism_options *opts, int *out_rc) {
    bool is_c1 = (!strcmp(arg, "--color1") || !strcmp(arg, "-c1"));
    bool is_c2 = (!strcmp(arg, "--color2") || !strcmp(arg, "-c2"));
    if (!is_c1 && !is_c2) return false;
    if (!next_arg || next_arg[0] == '-') {
        print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
        *out_rc = 3;
        return true;
    }
    (*idx)++;
    int r = 0, g = 0, b = 0;
    if (!termprism_parse_hex_color(next_arg, &r, &g, &b)) {
        print_error_msg(MSG(MSG_ERR_INVALID_OPTION), next_arg, NULL);
        *out_rc = 3;
        return true;
    }
    if (is_c1) {
        opts->c1_r = r; opts->c1_g = g; opts->c1_b = b;
        opts->c1_set = true;
    } else {
        opts->c2_r = r; opts->c2_g = g; opts->c2_b = b;
        opts->c2_set = true;
    }
    if (opts->c1_set && opts->c2_set) {
        opts->custom_gradient_active = true;
        termprism_set_custom_gradient(opts->c1_r, opts->c1_g, opts->c1_b,
                                    opts->c2_r, opts->c2_g, opts->c2_b);
    }
    return true;
}

static bool handle_numeric_flag_dispatch(const char *arg, const char *next_arg, int *idx,
                                         struct termprism_options *opts, int *out_rc) {
    static const char *const numeric_flags[] = {
        "-d", "-s", "-f", "-m", "-A", "-c", "-o", "-F", "-O", "-j", NULL
    };
    for (int k = 0; numeric_flags[k]; k++) {
        if (strcmp(arg, numeric_flags[k]) == 0) {
            if (!next_arg || (next_arg[0] == '-' && !isdigit((unsigned char)next_arg[1]) && next_arg[1] != '.')) {
                print_error_msg(MSG(MSG_ERR_MISSING_VALUE), arg, NULL);
                *out_rc = 3;
                return true;
            }
            (*idx)++;
            *out_rc = handle_numeric_argument(arg, next_arg, opts);
            return true;
        }
    }
    return false;
}

typedef bool (*OptionArgHandler)(const char *arg, const char *next_arg, int *idx,
                                 struct termprism_options *opts, int *out_rc);

int termprism_cli_parse_arguments(int argc, char *argv[], struct termprism_options *opts) {
    if (!opts) return 3;

    static const OptionArgHandler handlers[] = {
        handle_max_lines_arg,
        handle_phase_arg,
        handle_quantized_arg,
        handle_fo_arg,
        handle_effect_arg,
        handle_text_arg,
        handle_color_arg,
        handle_numeric_flag_dispatch
    };
    const size_t num_handlers = sizeof(handlers) / sizeof(handlers[0]);

    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (handle_simple_flag(arg, opts)) continue;

        const char *next_arg = (i + 1 < argc) ? argv[i + 1] : NULL;
        int rc = 0;
        bool handled = false;
        for (size_t h = 0; h < num_handlers; h++) {
            if (handlers[h](arg, next_arg, &i, opts, &rc)) {
                handled = true;
                break;
            }
        }
        if (handled) {
            if (rc != 0) return rc;
            continue;
        }

        if ((arg[0] != '\0' && arg[0] != '-') || strcmp(arg, "-") == 0) {
            if (!opts->input_file) {
                opts->input_file = arg;
                continue;
            }
        }

        print_error_msg(MSG(MSG_ERR_INVALID_OPTION), arg, NULL);
        opts->show_help_flag = true;
        return 3;
    }

    if (opts->c1_set != opts->c2_set) {
        print_error_msg(MSG(MSG_ERR_GRADIENT_PAIR), NULL, NULL);
        return 3;
    }
    return 0;
}
