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
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <locale.h>
#include <signal.h>
#include <fcntl.h>
#ifndef _WIN32
#include <unistd.h>
#else
#include <io.h>
#include <windows.h>
#endif

static void init_system_context(void) {
    setlocale(LC_ALL, "");
    msgs_init();
#ifdef __ANDROID__
    if (!setlocale(LC_ALL, "C.UTF-8")) {
        setlocale(LC_ALL, "en_US.UTF-8");
    }
#endif
    termprism_init_lut();
    srand((unsigned int)time(NULL));

#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);
#else
    SetConsoleOutputCP(CP_UTF8);
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &dwMode)) {
        SetConsoleMode(hOut, dwMode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
}

static int handle_info_commands(const struct termprism_options *opts) {
    if (opts->show_help_flag)    { show_help(opts->disable_ansi); return 0; }
    if (opts->show_version_flag) { print_version(opts->disable_ansi); return 0; }
    return -1;
}

static void run_spin_tool(void) {
    const int32_t FIXED_TWO_PI = 0x0006487F, P_G = 0x0002182A, P_B = 0x00043054;
    for (int j = 0; j < 60; j++) {
        int32_t base = (FIXED_TWO_PI * 2 * j) / 60;
        int r = ((termprism_fast_sin_fixed(base) * 127) / FIXED_ONE) + 128;
        int g = ((termprism_fast_sin_fixed(base + P_G) * 127) / FIXED_ONE) + 128;
        int b = ((termprism_fast_sin_fixed(base + P_B) * 127) / FIXED_ONE) + 128;
        printf("38;2;%d;%d;%d ", (r<0?0:(r>255?255:r)), (g<0?0:(g>255?255:g)), (b<0?0:(b>255?255:b)));
    }
    printf("\n");
}

static bool redirect_input_file(const struct termprism_options *opts) {
    if (!opts->input_file || strcmp(opts->input_file, "-") == 0) return true;
#ifdef _WIN32
    int fd = _open(opts->input_file, _O_RDONLY | _O_BINARY);
    if (fd < 0 || _dup2(fd, _fileno(stdin)) != 0) {
        if (fd >= 0) _close(fd);
        fprintf(stderr, "%s", MSG_F(MSG_ERRO_ABRIR, opts->disable_ansi));
        return false;
    }
    _close(fd);
#else
    int fd = open(opts->input_file, O_RDONLY);
    if (fd < 0 || (fd != STDIN_FILENO && dup2(fd, STDIN_FILENO) < 0)) {
        if (fd >= 0) close(fd);
        fprintf(stderr, "%s", MSG_F(MSG_ERRO_ABRIR, opts->disable_ansi));
        return false;
    }
    if (fd != STDIN_FILENO) close(fd);
#endif
    return true;
}

static void apply_runtime_options(const struct termprism_options *opts) {
    termprism_set_frequency(opts->freq_fixed);
    termprism_set_gradient_angle(opts->angle_fixed);
    termprism_set_quantization_level(opts->quantization_level);
    if (opts->custom_gradient_active) {
        termprism_set_custom_gradient(opts->c1_r, opts->c1_g, opts->c1_b,
                                      opts->c2_r, opts->c2_g, opts->c2_b);
    }
}

static void resolve_phase_and_reveal(struct termprism_options *opts) {
    if (!opts->phase_fixed_set) {
        opts->phase_fixed = termprism_random_phase();
    }
    if (opts->random_effect) {
        opts->reveal_effect = reveal_pick_random((uint32_t)opts->phase_fixed);
    } else if (opts->always_reveal && opts->reveal_effect == REVEAL_NONE) {
        opts->reveal_effect = REVEAL_WAVES;
    }
}

static bool init_content_storage(Content *content) {
    content->lines = calloc((size_t)g_max_lines_limit, sizeof(wchar_t*));
    content->line_lens = calloc((size_t)g_max_lines_limit, sizeof(size_t));
    if (!content->lines || !content->line_lens) {
        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
        free(content->lines);
        free(content->line_lens);
        content->lines = NULL;
        content->line_lens = NULL;
        return false;
    }
    return true;
}

int main(int argc, char *argv[]) {
    init_system_context();

    struct termprism_options opts;
    termprism_cli_init_options(&opts, detect_color_mode());

    int parse_res = termprism_cli_parse_arguments(argc, argv, &opts);
    if (parse_res != 0) {
        if (opts.show_help_flag) show_help(opts.disable_ansi);
        return parse_res;
    }

    apply_runtime_options(&opts);

    int info_res = handle_info_commands(&opts);
    if (info_res != -1) return info_res;
    if (opts.spin_flag) {
        run_spin_tool();
        return 0;
    }
    if (!redirect_input_file(&opts)) return 1;

    resolve_phase_and_reveal(&opts);

    Content content = {0};
    terminal_setup_signals(&content);
    if (!init_content_storage(&content)) return 1;

    load_input_data(&opts, &content);
    int res = opts.stream_mode ? run_stream_mode(&opts, &content) : run_buffered_mode(&opts, &content);
    cleanup_and_exit(&content, res);
    return res;
}
