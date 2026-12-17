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

#include "render_internal.h"
#include "termprism.h"
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <signal.h>
#include <string.h>
#include <time.h>
#include <errno.h>

#ifdef _WIN32
    #include <windows.h>
    #include <io.h>
    #define isatty _isatty
    #define fileno _fileno
#ifndef STDOUT_FILENO
    #define STDOUT_FILENO 1
#endif
#define write _write
#else
    #include <unistd.h>
#endif

ColorMode detect_color_mode(void) {
    if (getenv("NO_COLOR") != NULL) {
        return COLOR_NONE;
    }

    const char *term = getenv("TERM");
    if (term && strcmp(term, "dumb") == 0) {
        return COLOR_NONE;
    }
    const char *ct = getenv("COLORTERM");
    if (ct && (strcmp(ct, "truecolor") == 0 || strcmp(ct, "24bit") == 0)) {
        return COLOR_TRUE;
    }

#ifdef _WIN32
    if (getenv("WT_SESSION") != NULL) {
        return COLOR_TRUE;
    }
    return COLOR_TRUE;
#endif

    if (!isatty(STDOUT_FILENO)) {
        return COLOR_TRUE;
    }

    if (term) {
        if (strstr(term, "256color") != NULL) {
            return COLOR_256;
        }
        return COLOR_BASIC;
    }
    return COLOR_TRUE;
}

static bool is_stdout_terminal(void) {
    return isatty(STDOUT_FILENO) != 0;
}

#ifndef VERSION
#define VERSION "Unspecified"
#endif

void sleep_us(uint32_t microseconds) {
#ifdef _WIN32
    DWORD ms = (microseconds < 1000) ? 1 : (microseconds / 1000);
    Sleep(ms);
#else
    struct timespec req;
    req.tv_sec = (time_t)(microseconds / 1000000U);
    req.tv_nsec = (long)(microseconds % 1000000U) * 1000L;
    while (nanosleep(&req, &req) == -1 && errno == EINTR) {}
#endif
}

void free_content(Content *c) {
    if (!c) return;
    if (c->pool) {
        free(c->pool);
        c->pool = NULL;
    } else if (c->lines) {
        for (int i = 0; i < c->count; i++) {
            if (c->lines[i]) {
                free(c->lines[i]);
                c->lines[i] = NULL;
            }
        }
    }
    if (c->lines) {
        free(c->lines);
        c->lines = NULL;
    }
    if (c->line_lens) {
        free(c->line_lens);
        c->line_lens = NULL;
    }
    if (c->pending_bytes) {
        free(c->pending_bytes);
        c->pending_bytes = NULL;
    }
    c->pending_len = 0;
    c->count = 0;
}

void print_version(bool disable_ansi) {
    if (!disable_ansi && !is_stdout_terminal()) disable_ansi = true;
    if (disable_ansi) {
        printf("Termprism v%s\n", VERSION);
    } else {
        printf("%s v%s\n", LOGO_TERMPRISM, VERSION);
    }
}

void show_help(bool disable_ansi) {
    if (!disable_ansi && !is_stdout_terminal()) disable_ansi = true;
    printf("%sv%s\n\n", MSG_F(MSG_HELP_HEADER, disable_ansi), VERSION);
    printf("%s", MSG_F(MSG_HELP_TEXT, disable_ansi));
}

static void handle_sigint(int sig) {
    (void)sig;
    if (termprism_tty_escapes_active()) {
        const char *msg = "\033[?7h\033[?25h\033[0m\n";
        #ifndef _WIN32
        if (write(STDOUT_FILENO, msg, 16) == -1) {}
        #else
        _write(1, msg, 16);
        #endif
    }
    _exit(130);
}

void terminal_setup_signals(Content *c) {
    (void)c;
#ifndef _WIN32
    struct sigaction sa;
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
#else
    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigint);
#endif
}
