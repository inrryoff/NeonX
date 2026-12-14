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

#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE

#include "neonx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <wchar.h>
#include <stdbool.h>
#include <errno.h>

#ifdef _WIN32
#include <windows.h>
#include <io.h>
#include <sys/stat.h>
#ifndef STDIN_FILENO
#define STDIN_FILENO 0
#endif
#ifndef STDOUT_FILENO
#define STDOUT_FILENO 1
#endif
#define write _write
#define WRITE_SIZE unsigned int
#else
#include <unistd.h>
#include <pthread.h>
#include <sys/uio.h>
#include <sys/stat.h>
#ifdef __APPLE__
#include <sys/types.h>
#include <sys/sysctl.h>
#endif
#define WRITE_SIZE size_t
#endif

#define MAX_RENDER_THREADS 8
#define MT_LINE_THRESHOLD 16
#define MIN_LINES_PER_THREAD 8

extern int g_max_lines_limit;
static bool g_tty_escapes_active = true;

static uint64_t get_time_us(void) {
#ifdef _WIN32
    LARGE_INTEGER freq;
    LARGE_INTEGER now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&now);
    uint64_t q = (uint64_t)now.QuadPart;
    uint64_t f = (uint64_t)(freq.QuadPart > 0 ? freq.QuadPart : 1);
    return (q / f) * (uint64_t)1000000U + ((q % f) * (uint64_t)1000000U) / f;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * (uint64_t)1000000U + (uint64_t)ts.tv_nsec / (uint64_t)1000U;
#endif
}

static bool write_all_fd(int fd, const char *buf, size_t len) {
    size_t off = 0;
    while (off < len) {
        size_t chunk = len - off;
#ifdef _WIN32
        int n = write(fd, buf + off, (unsigned int)chunk);
#else
        ssize_t n = write(fd, buf + off, chunk);
#endif
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        off += (size_t)n;
    }
    return true;
}

#ifndef _WIN32
static bool writev_all_fd(int fd, struct iovec *iov, int iovcnt) {
    int idx = 0;
    while (idx < iovcnt) {
        if (iov[idx].iov_len == 0) {
            idx++;
            continue;
        }
        ssize_t n = writev(fd, &iov[idx], iovcnt - idx);
        if (n < 0) {
            if (errno == EINTR) continue;
            return false;
        }
        if (n == 0) return false;
        size_t rem = (size_t)n;
        while (idx < iovcnt && rem > 0) {
            if (rem >= iov[idx].iov_len) {
                rem -= iov[idx].iov_len;
                idx++;
            } else {
                iov[idx].iov_base = (char *)iov[idx].iov_base + rem;
                iov[idx].iov_len -= rem;
                rem = 0;
            }
        }
    }
    return true;
}
#endif

void cleanup_and_exit(Content *content_ptr, int exit_code) {
    if (g_tty_escapes_active) {
        (void)write_all_fd(STDOUT_FILENO, "\033[?7h\033[?25h\033[0m\n", 16);
    }
    free_content(content_ptr);
    exit(exit_code);
}

static void sanitize_ansi_escapes_w(wchar_t *buf) {
    if (!buf) return;
    size_t len = wcslen(buf);
    for (size_t i = 0; i < len; i++) {
        if (buf[i] == 0x1B) buf[i] = L'?';
    }
}

static bool ensure_input_pool(Content *content_ptr, size_t *pool_cap, size_t pool_used, size_t extra) {
    if (extra > SIZE_MAX - pool_used) return false;
    size_t needed = pool_used + extra;
    if (needed <= *pool_cap) return true;

    size_t new_cap = (*pool_cap > 0) ? *pool_cap : 131072;
    while (new_cap < needed) {
        if (new_cap > SIZE_MAX / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }

    wchar_t *new_pool = realloc(content_ptr->pool, new_cap * sizeof(wchar_t));
    if (!new_pool) return false;

    content_ptr->pool = new_pool;
    *pool_cap = new_cap;
    return true;
}

static bool detect_utf8_locale(void) {
    mbstate_t st;
    memset(&st, 0, sizeof(st));
    wchar_t wc = 0;
    size_t rc = mbrtowc(&wc, "\xC3\xA9", 2, &st);
    return (rc == 2 && wc == (wchar_t)0x00E9);
}

static size_t decode_utf8_seq(const uint8_t *p, size_t avail, uint32_t *out_cp) {
    uint8_t b0 = p[0];
    if ((b0 & 0xE0) == 0xC0) {
        if (avail < 2) return 0;
        uint8_t b1 = p[1];
        if ((b1 & 0xC0) != 0x80) return (size_t)-1;
        uint32_t cp = ((uint32_t)(b0 & 0x1F) << 6) | (uint32_t)(b1 & 0x3F);
        if (cp < 0x80) return (size_t)-1;
        *out_cp = cp;
        return 2;
    }
    if ((b0 & 0xF0) == 0xE0) {
        if (avail < 3) return 0;
        uint8_t b1 = p[1], b2 = p[2];
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80) return (size_t)-1;
        uint32_t cp = ((uint32_t)(b0 & 0x0F) << 12) | ((uint32_t)(b1 & 0x3F) << 6) | (uint32_t)(b2 & 0x3F);
        if (cp < 0x800 || (cp >= 0xD800 && cp <= 0xDFFF)) return (size_t)-1;
        *out_cp = cp;
        return 3;
    }
    if ((b0 & 0xF8) == 0xF0 && b0 <= 0xF4) {
        if (avail < 4) return 0;
        uint8_t b1 = p[1], b2 = p[2], b3 = p[3];
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80) return (size_t)-1;
        uint32_t cp = ((uint32_t)(b0 & 0x07) << 18) | ((uint32_t)(b1 & 0x3F) << 12) |
                      ((uint32_t)(b2 & 0x3F) << 6) | (uint32_t)(b3 & 0x3F);
        if (cp < 0x10000 || cp > 0x10FFFF) return (size_t)-1;
        *out_cp = cp;
        return 4;
    }
    return (size_t)-1;
}

void load_input_data(struct neonx_options *opts, Content *content_ptr) {
    g_tty_escapes_active = (opts->color_mode != COLOR_NONE);

#ifdef _WIN32
    if (_isatty(_fileno(stdin))) {
#else
    if (isatty(fileno(stdin))) {
#endif
        fprintf(stderr, "%s", MSG(MSG_ERR_NO_DATA));
        cleanup_and_exit(content_ptr, 1);
    }

    if (!opts->stream_mode) {
        if (!content_ptr->lines || !content_ptr->line_lens) {
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            cleanup_and_exit(content_ptr, 6);
        }
    }
    if (opts->stream_mode) return;

    content_ptr->count = 0;
    content_ptr->max_line_len = 0;

    const size_t raw_chunk = 131072;
    const size_t raw_pad = 16;
    uint8_t *raw = malloc(raw_chunk + raw_pad);
    if (!raw) {
        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
        cleanup_and_exit(content_ptr, 6);
    }

    size_t pool_cap = 131072;
#ifdef _WIN32
    struct _stat64 st;
    if (_fstat64(_fileno(stdin), &st) == 0 && st.st_size > 0) {
#else
    struct stat st;
    if (fstat(STDIN_FILENO, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
#endif
        uint64_t est = (uint64_t)st.st_size + 2ULL;
        uint64_t cap_limit = (uint64_t)(unsigned int)g_max_lines_limit * 512ULL;
        uint64_t chosen = (est < cap_limit) ? est : cap_limit;
        if (chosen > pool_cap && chosen <= (uint64_t)(SIZE_MAX / sizeof(wchar_t))) {
            pool_cap = (size_t)chosen;
        }
    }

    content_ptr->pool = malloc(pool_cap * sizeof(wchar_t));
    if (!content_ptr->pool) {
        free(raw);
        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
        cleanup_and_exit(content_ptr, 6);
    }

    bool utf8_fast = detect_utf8_locale();
    mbstate_t mbs;
    memset(&mbs, 0, sizeof(mbs));

    size_t pool_used = 0;
    size_t line_start = 0;
    size_t cur_len = 0;
    size_t carry = 0;
    bool eof = false;
    bool hit_limit = false;

    while (!eof && !hit_limit) {
        size_t bytes_read = 0;
        while (bytes_read < raw_chunk) {
#ifdef _WIN32
            int n = _read(_fileno(stdin), raw + carry + bytes_read, (unsigned int)(raw_chunk - bytes_read));
#else
            ssize_t n = read(STDIN_FILENO, raw + carry + bytes_read, raw_chunk - bytes_read);
#endif
            if (n < 0) {
                if (errno == EINTR) continue;
                eof = true;
                break;
            }
            if (n == 0) {
                eof = true;
                break;
            }
            bytes_read += (size_t)n;
            /* Stop refilling buffer eagerly on interactive/slow pipes once data arrived */
            if (bytes_read > 0 && carry + bytes_read >= 4096) break;
        }

        size_t total = carry + bytes_read;
        carry = 0;
        size_t pos = 0;

        while (pos < total) {
            uint8_t b0 = raw[pos];

            if (b0 < 0x80) {
                if (b0 == '\n') {
                    if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
                        free(raw);
                        content_ptr->count = 0;
                        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                        cleanup_and_exit(content_ptr, 6);
                    }
                    content_ptr->pool[pool_used++] = L'\0';
                    content_ptr->line_lens[content_ptr->count] = cur_len;
                    content_ptr->lines[content_ptr->count++] = (wchar_t *)(uintptr_t)line_start;
                    if ((int)cur_len > content_ptr->max_line_len) content_ptr->max_line_len = (int)cur_len;
                    pos++;
                    line_start = pool_used;
                    cur_len = 0;
                    if (content_ptr->count >= (g_max_lines_limit - 1)) {
                        fprintf(stderr, "%s", MSG(MSG_ERR_FILE_TOO_LARGE));
                        sleep_us(1000000);
                        opts->stream_mode = true;
                        hit_limit = true;
                        break;
                    }
                    continue;
                }

                if (cur_len >= (size_t)(MAX_LINE_LEN - 1)) {
                    if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
                        free(raw);
                        content_ptr->count = 0;
                        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                        cleanup_and_exit(content_ptr, 6);
                    }
                    content_ptr->pool[pool_used++] = L'\0';
                    content_ptr->line_lens[content_ptr->count] = cur_len;
                    content_ptr->lines[content_ptr->count++] = (wchar_t *)(uintptr_t)line_start;
                    if ((int)cur_len > content_ptr->max_line_len) content_ptr->max_line_len = (int)cur_len;
                    line_start = pool_used;
                    cur_len = 0;
                    if (content_ptr->count >= (g_max_lines_limit - 1)) {
                        fprintf(stderr, "%s", MSG(MSG_ERR_FILE_TOO_LARGE));
                        sleep_us(1000000);
                        opts->stream_mode = true;
                        hit_limit = true;
                        break;
                    }
                }

                size_t avail_pool = pool_cap - pool_used;
                if (avail_pool == 0) {
                    size_t want = total - pos;
                    if (want > (size_t)(MAX_LINE_LEN - 1) - cur_len) want = (size_t)(MAX_LINE_LEN - 1) - cur_len;
                    if (want == 0) want = 1;
                    if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, want)) {
                        free(raw);
                        content_ptr->count = 0;
                        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                        cleanup_and_exit(content_ptr, 6);
                    }
                    avail_pool = pool_cap - pool_used;
                }

                size_t run_max = avail_pool;
                size_t avail_line = (size_t)(MAX_LINE_LEN - 1) - cur_len;
                size_t avail_raw = total - pos;
                if (avail_line < run_max) run_max = avail_line;
                if (avail_raw < run_max) run_max = avail_raw;

                const uint8_t *src = raw + pos;
                wchar_t *dst = content_ptr->pool + pool_used;
                size_t k = 0;
                for (; k < run_max; k++) {
                    uint8_t c = src[k];
                    if (c >= 0x80 || c == '\n') break;
                    if (c == 0x1B) dst[k] = L'?';
                    else if (c == 0) dst[k] = L' ';
                    else dst[k] = (wchar_t)c;
                }
                pos += k;
                pool_used += k;
                cur_len += k;
                continue;
            }

            /* Non-ASCII / multibyte sequence */
            if (!eof && (total - pos) < 8) {
                carry = total - pos;
                memmove(raw, raw + pos, carry);
                break;
            }

            if (cur_len >= (size_t)(MAX_LINE_LEN - 1)) {
                if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
                    free(raw);
                    content_ptr->count = 0;
                    fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                    cleanup_and_exit(content_ptr, 6);
                }
                content_ptr->pool[pool_used++] = L'\0';
                content_ptr->line_lens[content_ptr->count] = cur_len;
                content_ptr->lines[content_ptr->count++] = (wchar_t *)(uintptr_t)line_start;
                if ((int)cur_len > content_ptr->max_line_len) content_ptr->max_line_len = (int)cur_len;
                line_start = pool_used;
                cur_len = 0;
                if (content_ptr->count >= (g_max_lines_limit - 1)) {
                    fprintf(stderr, "%s", MSG(MSG_ERR_FILE_TOO_LARGE));
                    sleep_us(1000000);
                    opts->stream_mode = true;
                    hit_limit = true;
                    break;
                }
            }

            if (utf8_fast) {
                uint32_t cp = 0;
                size_t seq = decode_utf8_seq(raw + pos, total - pos, &cp);
                if (seq == 0) {
                    /* Truncated at EOF */
                    pos = total;
                    break;
                } else if (seq == (size_t)-1) {
                    if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
                        free(raw);
                        content_ptr->count = 0;
                        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                        cleanup_and_exit(content_ptr, 6);
                    }
                    content_ptr->pool[pool_used++] = L'?';
                    cur_len++;
                    pos++;
                } else if (sizeof(wchar_t) >= 4 || cp <= 0xFFFF) {
                    if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
                        free(raw);
                        content_ptr->count = 0;
                        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                        cleanup_and_exit(content_ptr, 6);
                    }
                    content_ptr->pool[pool_used++] = (wchar_t)cp;
                    cur_len++;
                    pos += seq;
                } else {
                    /* Windows UTF-16 surrogate pair */
                    if (cur_len + 2 > (size_t)(MAX_LINE_LEN - 1)) {
                        if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
                            free(raw);
                            content_ptr->count = 0;
                            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                            cleanup_and_exit(content_ptr, 6);
                        }
                        content_ptr->pool[pool_used++] = L'\0';
                        content_ptr->line_lens[content_ptr->count] = cur_len;
                        content_ptr->lines[content_ptr->count++] = (wchar_t *)(uintptr_t)line_start;
                        if ((int)cur_len > content_ptr->max_line_len) content_ptr->max_line_len = (int)cur_len;
                        line_start = pool_used;
                        cur_len = 0;
                        if (content_ptr->count >= (g_max_lines_limit - 1)) {
                            fprintf(stderr, "%s", MSG(MSG_ERR_FILE_TOO_LARGE));
                            sleep_us(1000000);
                            opts->stream_mode = true;
                            hit_limit = true;
                            break;
                        }
                    }
                    if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 2)) {
                        free(raw);
                        content_ptr->count = 0;
                        fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                        cleanup_and_exit(content_ptr, 6);
                    }
                    uint32_t u = cp - 0x10000U;
                    content_ptr->pool[pool_used++] = (wchar_t)(0xD800U + (u >> 10));
                    content_ptr->pool[pool_used++] = (wchar_t)(0xDC00U + (u & 0x3FFU));
                    cur_len += 2;
                    pos += seq;
                }
            } else {
                wchar_t wc = 0;
                size_t rc = mbrtowc(&wc, (const char *)(raw + pos), total - pos, &mbs);
                if (rc == (size_t)-2) {
                    pos = total;
                    break;
                } else if (rc == (size_t)-1) {
                    memset(&mbs, 0, sizeof(mbs));
                    wc = L'?';
                    rc = 1;
                } else if (rc == 0) {
                    wc = L' ';
                    rc = 1;
                } else if (wc == (wchar_t)0x1B) {
                    wc = L'?';
                }
                if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
                    free(raw);
                    content_ptr->count = 0;
                    fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                    cleanup_and_exit(content_ptr, 6);
                }
                content_ptr->pool[pool_used++] = wc;
                cur_len++;
                pos += rc;
            }
        }
    }

    if (!hit_limit && cur_len > 0) {
        if (!ensure_input_pool(content_ptr, &pool_cap, pool_used, 1)) {
            free(raw);
            content_ptr->count = 0;
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            cleanup_and_exit(content_ptr, 6);
        }
        content_ptr->pool[pool_used++] = L'\0';
        content_ptr->line_lens[content_ptr->count] = cur_len;
        content_ptr->lines[content_ptr->count++] = (wchar_t *)(uintptr_t)line_start;
        if ((int)cur_len > content_ptr->max_line_len) content_ptr->max_line_len = (int)cur_len;
    }

    free(raw);

    for (int i = 0; i < content_ptr->count; i++) {
        content_ptr->lines[i] = content_ptr->pool + (uintptr_t)content_ptr->lines[i];
    }

    if (content_ptr->count == 0 && !opts->stream_mode) {
        fprintf(stderr, "%s", MSG(MSG_ERR_NO_DATA));
        cleanup_and_exit(content_ptr, 0);
    }
}

/* ==================== Dynamic Slice Buffer & Fast Emitter ==================== */

typedef struct {
    char *data;
    size_t len;
    size_t cap;
    bool oom;
} SliceBuf;

static bool slice_ensure(SliceBuf *sb, size_t extra) {
    if (sb->oom) return false;
    if (extra > SIZE_MAX - sb->len) {
        sb->oom = true;
        return false;
    }
    size_t needed = sb->len + extra;
    if (needed <= sb->cap) return true;
    size_t new_cap = sb->cap > 0 ? sb->cap : 4096;
    while (new_cap < needed) {
        if (new_cap > SIZE_MAX / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }
    char *new_data = realloc(sb->data, new_cap);
    if (!new_data) {
        sb->oom = true;
        return false;
    }
    sb->data = new_data;
    sb->cap = new_cap;
    return true;
}

static inline void slice_append_bytes(SliceBuf *sb, const char *src, size_t n) {
    if (n == 0 || !slice_ensure(sb, n)) return;
    memcpy(sb->data + sb->len, src, n);
    sb->len += n;
}

static inline size_t fast_u8_to_ascii(char *dst, int val) {
    if (val < 0) val = 0;
    if (val > 255) val = 255;
    if (val >= 100) {
        dst[0] = (char)('0' + (val / 100));
        dst[1] = (char)('0' + ((val / 10) % 10));
        dst[2] = (char)('0' + (val % 10));
        return 3;
    }
    if (val >= 10) {
        dst[0] = (char)('0' + (val / 10));
        dst[1] = (char)('0' + (val % 10));
        return 2;
    }
    dst[0] = (char)('0' + val);
    return 1;
}

typedef struct {
    SliceBuf *sb;
    int last_r, last_g, last_b;
} CliDriverCtx;

static void cli_set_color(RenderDriver *self, int r, int g, int b) {
    if (self->color_mode == COLOR_NONE) return;
    CliDriverCtx *ctx = (CliDriverCtx *)self->ctx;
    if (r == ctx->last_r && g == ctx->last_g && b == ctx->last_b) return;

    char seq[24];
    size_t pos;
    if (self->color_mode == COLOR_256) {
        int ri = (r * 5 + 127) / 255;
        int gi = (g * 5 + 127) / 255;
        int bi = (b * 5 + 127) / 255;
        int idx = 16 + 36 * ri + 6 * gi + bi;
        memcpy(seq, "\033[38;5;", 7);
        pos = 7;
        pos += fast_u8_to_ascii(seq + pos, idx);
        seq[pos++] = 'm';
    } else {
        memcpy(seq, "\033[38;2;", 7);
        pos = 7;
        pos += fast_u8_to_ascii(seq + pos, r);
        seq[pos++] = ';';
        pos += fast_u8_to_ascii(seq + pos, g);
        seq[pos++] = ';';
        pos += fast_u8_to_ascii(seq + pos, b);
        seq[pos++] = 'm';
    }

    slice_append_bytes(ctx->sb, seq, pos);
    ctx->last_r = r;
    ctx->last_g = g;
    ctx->last_b = b;
}

static void cli_reset_color(RenderDriver *self) {
    if (self->color_mode == COLOR_NONE) return;
    CliDriverCtx *ctx = (CliDriverCtx *)self->ctx;
    if (ctx->last_r == -1 && ctx->last_g == -1 && ctx->last_b == -1) return;
    slice_append_bytes(ctx->sb, "\033[0m", 4);
    ctx->last_r = -1;
    ctx->last_g = -1;
    ctx->last_b = -1;
}

static void cli_put_char(RenderDriver *self, wchar_t c) {
    CliDriverCtx *ctx = (CliDriverCtx *)self->ctx;
    if (c >= 0 && (uint32_t)c < 0x80U) {
        char ch = (char)c;
        slice_append_bytes(ctx->sb, &ch, 1);
        return;
    }

    char mb[16];
    mbstate_t mbs;
    memset(&mbs, 0, sizeof(mbs));
    size_t n = wcrtomb(mb, c, &mbs);
    if (n == (size_t)-1 || n == 0) {
        mb[0] = '?';
        n = 1;
    }
    slice_append_bytes(ctx->sb, mb, n);
}

static void render_line_to_slice(wchar_t *line, size_t line_len, int32_t y_fixed, int32_t phase,
                                 const struct neonx_options *opts, int32_t cx_fixed,
                                 int32_t cy_fixed, int32_t max_dist_fixed, CliDriverCtx *ctx) {
    RenderDriver driver = {cli_set_color, cli_reset_color, cli_put_char, ctx, opts->color_mode};
    neonx_render_line(line, line_len, y_fixed, phase, opts->anim_mode, cx_fixed, cy_fixed, max_dist_fixed, &driver);
}

int run_stream_mode(struct neonx_options *opts, Content *content_ptr) {
    int line_count = content_ptr->count;
    bool use_ansi = (opts->color_mode != COLOR_NONE);
    g_tty_escapes_active = use_ansi;

    if (use_ansi) {
        if (!write_all_fd(STDOUT_FILENO, "\033[?7l\033[?25l", 11)) return 1;
    }

    int exit_status = 0;
    int32_t phase = opts->phase_fixed;
    SliceBuf line_sb = {NULL, 0, 0, false};
    if (!slice_ensure(&line_sb, 8192)) return 6;

    for (int i = 0; i < line_count; i++) {
        wchar_t *line_buf = content_ptr->lines[i];
        size_t len = content_ptr->line_lens[i];
        int32_t y_fixed = (int32_t)i << FIXED_SHIFT;
        int32_t cy_fixed = FIXED_ONE >> 1;
        int32_t cx_fixed = ((int32_t)len << FIXED_SHIFT) >> 1;
        int32_t max_dist_fixed = neonx_fast_dist_fixed(cx_fixed, cy_fixed);

        line_sb.len = 0;
        CliDriverCtx ctx = {&line_sb, -1, -1, -1};
        render_line_to_slice(line_buf, len, y_fixed, phase, opts, cx_fixed, cy_fixed, max_dist_fixed, &ctx);
        slice_append_bytes(&line_sb, "\n", 1);

        if (line_sb.oom || !write_all_fd(STDOUT_FILENO, line_sb.data, line_sb.len)) {
            free(line_sb.data);
            return line_sb.oom ? 6 : 1;
        }
        phase = (int32_t)(((uint32_t)phase + (uint32_t)opts->speed_fixed) & 0x7FFFFFFFU);
    }
    content_ptr->count = 0;

    wchar_t buf[MAX_LINE_LEN];
    while (fgetws(buf, MAX_LINE_LEN, stdin)) {
        size_t len = wcsnlen(buf, MAX_LINE_LEN);
        if (len > 0 && buf[len - 1] == L'\n') {
            buf[len - 1] = L'\0';
            len--;
        }
        sanitize_ansi_escapes_w(buf);
        int32_t y_fixed = (int32_t)line_count << FIXED_SHIFT;
        int32_t cy_fixed = FIXED_ONE >> 1;
        int32_t cx_fixed = ((int32_t)len << FIXED_SHIFT) >> 1;
        int32_t max_dist_fixed = neonx_fast_dist_fixed(cx_fixed, cy_fixed);

        line_sb.len = 0;
        CliDriverCtx ctx = {&line_sb, -1, -1, -1};
        render_line_to_slice(buf, len, y_fixed, phase, opts, cx_fixed, cy_fixed, max_dist_fixed, &ctx);
        slice_append_bytes(&line_sb, "\n", 1);

        if (line_sb.oom || !write_all_fd(STDOUT_FILENO, line_sb.data, line_sb.len)) {
            exit_status = line_sb.oom ? 6 : 1;
            break;
        }
        phase = (int32_t)(((uint32_t)phase + (uint32_t)opts->speed_fixed) & 0x7FFFFFFFU);
        line_count++;
        if (ferror(stdin)) {
            exit_status = 1;
            break;
        }
    }

    free(line_sb.data);
    return exit_status;
}

/* ==================== Multithreaded Frame Slice Pool ==================== */

typedef struct {
    int start_y;
    int end_y;
    SliceBuf out;
} RenderSlice;

typedef struct {
    int num_threads;
    RenderSlice slices[MAX_RENDER_THREADS];

    const struct neonx_options *opts;
    const Content *content;
    int32_t phase;
    int32_t cx_fixed;
    int32_t cy_fixed;
    int32_t max_dist_fixed;

    uint64_t job_gen;
    int active_workers;
    bool shutdown;

#ifdef _WIN32
    CRITICAL_SECTION mu;
    CONDITION_VARIABLE work_cv;
    CONDITION_VARIABLE done_cv;
    HANDLE threads[MAX_RENDER_THREADS];
#else
    pthread_mutex_t mu;
    pthread_cond_t work_cv;
    pthread_cond_t done_cv;
    pthread_t threads[MAX_RENDER_THREADS];
#endif
    int spawned_workers;
} RenderPool;

typedef struct {
    RenderPool *pool;
    int slice_idx;
} WorkerArg;

static void render_slice_range(RenderSlice *slice, const struct neonx_options *opts,
                               const Content *content, int32_t phase,
                               int32_t cx_fixed, int32_t cy_fixed, int32_t max_dist_fixed) {
    bool use_ansi = (opts->color_mode != COLOR_NONE);
    slice->out.len = 0;
    CliDriverCtx ctx = {&slice->out, -1, -1, -1};
    RenderDriver driver = {cli_set_color, cli_reset_color, cli_put_char, &ctx, opts->color_mode};

    for (int y = slice->start_y; y < slice->end_y; y++) {
        wchar_t *line = content->lines[y];
        size_t line_len = content->line_lens[y];
        int32_t y_fixed = (int32_t)y << FIXED_SHIFT;

        if (use_ansi) {
            slice_append_bytes(&slice->out, "\r", 1);
        }
        neonx_render_line(line, line_len, y_fixed, phase, opts->anim_mode,
                          cx_fixed, cy_fixed, max_dist_fixed, &driver);
        if (use_ansi) {
            slice_append_bytes(&slice->out, "\033[K\n", 4);
        } else {
            slice_append_bytes(&slice->out, "\n", 1);
        }
    }
}

#ifdef _WIN32
static DWORD WINAPI render_worker_proc(LPVOID raw_arg)
#else
static void *render_worker_proc(void *raw_arg)
#endif
{
    WorkerArg *arg = (WorkerArg *)raw_arg;
    RenderPool *pool = arg->pool;
    int idx = arg->slice_idx;
    uint64_t seen_gen = 0;

    for (;;) {
#ifdef _WIN32
        EnterCriticalSection(&pool->mu);
        while (!pool->shutdown && pool->job_gen == seen_gen) {
            SleepConditionVariableCS(&pool->work_cv, &pool->mu, INFINITE);
        }
        if (pool->shutdown) {
            LeaveCriticalSection(&pool->mu);
            break;
        }
        seen_gen = pool->job_gen;
        const struct neonx_options *opts = pool->opts;
        const Content *content = pool->content;
        int32_t phase = pool->phase;
        int32_t cx_fixed = pool->cx_fixed;
        int32_t cy_fixed = pool->cy_fixed;
        int32_t max_dist_fixed = pool->max_dist_fixed;
        LeaveCriticalSection(&pool->mu);
#else
        pthread_mutex_lock(&pool->mu);
        while (!pool->shutdown && pool->job_gen == seen_gen) {
            pthread_cond_wait(&pool->work_cv, &pool->mu);
        }
        if (pool->shutdown) {
            pthread_mutex_unlock(&pool->mu);
            break;
        }
        seen_gen = pool->job_gen;
        const struct neonx_options *opts = pool->opts;
        const Content *content = pool->content;
        int32_t phase = pool->phase;
        int32_t cx_fixed = pool->cx_fixed;
        int32_t cy_fixed = pool->cy_fixed;
        int32_t max_dist_fixed = pool->max_dist_fixed;
        pthread_mutex_unlock(&pool->mu);
#endif

        render_slice_range(&pool->slices[idx], opts, content, phase, cx_fixed, cy_fixed, max_dist_fixed);

#ifdef _WIN32
        EnterCriticalSection(&pool->mu);
        pool->active_workers--;
        if (pool->active_workers == 0) {
            WakeConditionVariable(&pool->done_cv);
        }
        LeaveCriticalSection(&pool->mu);
#else
        pthread_mutex_lock(&pool->mu);
        pool->active_workers--;
        if (pool->active_workers == 0) {
            pthread_cond_signal(&pool->done_cv);
        }
        pthread_mutex_unlock(&pool->mu);
#endif
    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

static int detect_worker_threads(int line_count) {
    if (line_count < MT_LINE_THRESHOLD) return 1;

    int cpus = 1;
    const char *env_threads = getenv("NEONX_THREADS");
    if (env_threads && *env_threads) {
        int64_t parsed = 0;
        if (neonx_str_to_int(env_threads, 1, MAX_RENDER_THREADS, &parsed)) {
            cpus = (int)parsed;
        }
    } else {
#ifdef _WIN32
        SYSTEM_INFO si;
        GetSystemInfo(&si);
        cpus = (int)si.dwNumberOfProcessors;
#elif defined(__APPLE__)
        int ncpu = 1;
        size_t len = sizeof(ncpu);
        if (sysctlbyname("hw.ncpu", &ncpu, &len, NULL, 0) == 0 && ncpu > 0) {
            cpus = ncpu;
        }
#elif defined(_SC_NPROCESSORS_ONLN)
        long n = sysconf(_SC_NPROCESSORS_ONLN);
        if (n > 0) cpus = (int)n;
#endif
    }

    if (cpus < 1) cpus = 1;
    if (cpus > MAX_RENDER_THREADS) cpus = MAX_RENDER_THREADS;
    int max_useful = line_count / MIN_LINES_PER_THREAD;
    if (max_useful < 1) max_useful = 1;
    return (cpus < max_useful) ? cpus : max_useful;
}

static void destroy_render_pool(RenderPool *pool) {
    if (!pool) return;
    if (pool->spawned_workers > 0) {
#ifdef _WIN32
        EnterCriticalSection(&pool->mu);
        pool->shutdown = true;
        WakeAllConditionVariable(&pool->work_cv);
        LeaveCriticalSection(&pool->mu);
        WaitForMultipleObjects((DWORD)pool->spawned_workers, pool->threads, TRUE, INFINITE);
        for (int i = 0; i < pool->spawned_workers; i++) {
            CloseHandle(pool->threads[i]);
        }
        DeleteCriticalSection(&pool->mu);
#else
        pthread_mutex_lock(&pool->mu);
        pool->shutdown = true;
        pthread_cond_broadcast(&pool->work_cv);
        pthread_mutex_unlock(&pool->mu);
        for (int i = 0; i < pool->spawned_workers; i++) {
            pthread_join(pool->threads[i], NULL);
        }
        pthread_cond_destroy(&pool->work_cv);
        pthread_cond_destroy(&pool->done_cv);
        pthread_mutex_destroy(&pool->mu);
#endif
    }
    for (int i = 0; i < pool->num_threads; i++) {
        free(pool->slices[i].out.data);
        pool->slices[i].out.data = NULL;
    }
}

int run_buffered_mode(struct neonx_options *opts, Content *content_ptr) {
    if (content_ptr->count <= 0) return 0;

    int max_w = 0;
    for (int i = 0; i < content_ptr->count; i++) {
        if (!content_ptr->lines[i]) continue;
        int l = (int)content_ptr->line_lens[i];
        if (l > max_w) max_w = l;
    }
    if (opts->fixed_width > 0) max_w = opts->fixed_width;
    content_ptr->max_line_len = max_w;

    bool use_ansi = (opts->color_mode != COLOR_NONE);
    g_tty_escapes_active = use_ansi;

    if (use_ansi) {
        if (!write_all_fd(STDOUT_FILENO, "\033[?25l\033[?7l", 11)) {
            return 1;
        }
    }

    int num_threads = detect_worker_threads(content_ptr->count);
    RenderPool pool;
    memset(&pool, 0, sizeof(pool));
    pool.num_threads = num_threads;
    pool.opts = opts;
    pool.content = content_ptr;
    pool.cx_fixed = ((int32_t)max_w << FIXED_SHIFT) >> 1;
    pool.cy_fixed = ((int32_t)content_ptr->count << FIXED_SHIFT) >> 1;
    pool.max_dist_fixed = neonx_fast_dist_fixed(pool.cx_fixed, pool.cy_fixed);

    int base_rows = content_ptr->count / num_threads;
    int extra_rows = content_ptr->count % num_threads;
    int cur_y = 0;
    for (int t = 0; t < num_threads; t++) {
        int rows = base_rows + (t < extra_rows ? 1 : 0);
        pool.slices[t].start_y = cur_y;
        pool.slices[t].end_y = cur_y + rows;
        cur_y += rows;

        size_t est_bytes = (size_t)(max_w + 1) * (size_t)rows * 28U + 512U;
        if (!slice_ensure(&pool.slices[t].out, est_bytes)) {
            destroy_render_pool(&pool);
            fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
            return 6;
        }
    }

    WorkerArg args[MAX_RENDER_THREADS];
    if (num_threads > 1) {
#ifdef _WIN32
        InitializeCriticalSection(&pool.mu);
        InitializeConditionVariable(&pool.work_cv);
        InitializeConditionVariable(&pool.done_cv);
        for (int t = 1; t < num_threads; t++) {
            args[t].pool = &pool;
            args[t].slice_idx = t;
            HANDLE h = CreateThread(NULL, 0, render_worker_proc, &args[t], 0, NULL);
            if (!h) {
                destroy_render_pool(&pool);
                num_threads = 1;
                pool.num_threads = 1;
                pool.slices[0].start_y = 0;
                pool.slices[0].end_y = content_ptr->count;
                break;
            }
            pool.threads[pool.spawned_workers++] = h;
        }
#else
        if (pthread_mutex_init(&pool.mu, NULL) != 0 ||
            pthread_cond_init(&pool.work_cv, NULL) != 0 ||
            pthread_cond_init(&pool.done_cv, NULL) != 0) {
            num_threads = 1;
            pool.num_threads = 1;
            pool.slices[0].start_y = 0;
            pool.slices[0].end_y = content_ptr->count;
        } else {
            for (int t = 1; t < num_threads; t++) {
                args[t].pool = &pool;
                args[t].slice_idx = t;
                if (pthread_create(&pool.threads[pool.spawned_workers], NULL, render_worker_proc, &args[t]) != 0) {
                    destroy_render_pool(&pool);
                    num_threads = 1;
                    pool.num_threads = 1;
                    pool.slices[0].start_y = 0;
                    pool.slices[0].end_y = content_ptr->count;
                    break;
                }
                pool.spawned_workers++;
            }
        }
#endif
    }

    bool first_frame = true;
    uint64_t start_time_us = get_time_us();
    uint64_t next_frame_us = start_time_us;
    int exit_code = 0;

    while (1) {
        uint64_t now_us = get_time_us();
        uint64_t elapsed_us = now_us - start_time_us;
        if (opts->duration_us > 0 && elapsed_us >= opts->duration_us) {
            break;
        }
        int32_t phase = neonx_compute_elapsed_phase(opts->phase_fixed, opts->speed_fixed, elapsed_us);

        char header[64];
        size_t header_len = 0;
        if (use_ansi) {
            memcpy(header, "\033[?2026h", 8);
            header_len = 8;
            if (!first_frame) {
                int n;
                if (content_ptr->count > 100) {
                    memcpy(header + header_len, "\033[H", 3);
                    n = 3;
                } else {
                    n = snprintf(header + header_len, sizeof(header) - header_len, "\033[%dA", content_ptr->count);
                }
                if (n > 0) header_len += (size_t)n;
            }
        }
        first_frame = false;

        if (pool.num_threads > 1 && pool.spawned_workers > 0) {
#ifdef _WIN32
            EnterCriticalSection(&pool.mu);
            pool.phase = phase;
            pool.active_workers = pool.spawned_workers;
            pool.job_gen++;
            WakeAllConditionVariable(&pool.work_cv);
            LeaveCriticalSection(&pool.mu);

            render_slice_range(&pool.slices[0], opts, content_ptr, phase,
                               pool.cx_fixed, pool.cy_fixed, pool.max_dist_fixed);

            EnterCriticalSection(&pool.mu);
            while (pool.active_workers > 0) {
                SleepConditionVariableCS(&pool.done_cv, &pool.mu, INFINITE);
            }
            LeaveCriticalSection(&pool.mu);
#else
            pthread_mutex_lock(&pool.mu);
            pool.phase = phase;
            pool.active_workers = pool.spawned_workers;
            pool.job_gen++;
            pthread_cond_broadcast(&pool.work_cv);
            pthread_mutex_unlock(&pool.mu);

            render_slice_range(&pool.slices[0], opts, content_ptr, phase,
                               pool.cx_fixed, pool.cy_fixed, pool.max_dist_fixed);

            pthread_mutex_lock(&pool.mu);
            while (pool.active_workers > 0) {
                pthread_cond_wait(&pool.done_cv, &pool.mu);
            }
            pthread_mutex_unlock(&pool.mu);
#endif
        } else {
            render_slice_range(&pool.slices[0], opts, content_ptr, phase,
                               pool.cx_fixed, pool.cy_fixed, pool.max_dist_fixed);
        }

        for (int t = 0; t < pool.num_threads; t++) {
            if (pool.slices[t].out.oom) {
                destroy_render_pool(&pool);
                fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
                return 6;
            }
        }

        static const char footer[] = "\033[?2026l";
        size_t footer_len = use_ansi ? 8U : 0U;

#ifndef _WIN32
        struct iovec iov[MAX_RENDER_THREADS + 2];
        int iovcnt = 0;
        if (header_len > 0) {
            iov[iovcnt].iov_base = header;
            iov[iovcnt].iov_len = header_len;
            iovcnt++;
        }
        for (int t = 0; t < pool.num_threads; t++) {
            if (pool.slices[t].out.len > 0) {
                iov[iovcnt].iov_base = pool.slices[t].out.data;
                iov[iovcnt].iov_len = pool.slices[t].out.len;
                iovcnt++;
            }
        }
        if (footer_len > 0) {
            iov[iovcnt].iov_base = (void *)(uintptr_t)footer;
            iov[iovcnt].iov_len = footer_len;
            iovcnt++;
        }
        if (iovcnt > 0 && !writev_all_fd(STDOUT_FILENO, iov, iovcnt)) {
            exit_code = 1;
            break;
        }
#else
        if (header_len > 0 && !write_all_fd(STDOUT_FILENO, header, header_len)) {
            exit_code = 1;
            break;
        }
        for (int t = 0; t < pool.num_threads; t++) {
            if (pool.slices[t].out.len > 0 &&
                !write_all_fd(STDOUT_FILENO, pool.slices[t].out.data, pool.slices[t].out.len)) {
                exit_code = 1;
                break;
            }
        }
        if (exit_code != 0) break;
        if (footer_len > 0 && !write_all_fd(STDOUT_FILENO, footer, footer_len)) {
            exit_code = 1;
            break;
        }
#endif

        if (opts->static_mode) break;

        next_frame_us += (uint64_t)opts->frame_time_us;
        uint64_t after_render_us = get_time_us();
        if (after_render_us < next_frame_us) {
            uint64_t sleep_delta = next_frame_us - after_render_us;
            if (opts->duration_us > 0) {
                uint64_t elapsed_after = after_render_us - start_time_us;
                if (elapsed_after >= opts->duration_us) break;
                uint64_t remaining_us = opts->duration_us - elapsed_after;
                if (sleep_delta > remaining_us) sleep_delta = remaining_us;
            }
            if (sleep_delta > 0) {
                sleep_us((uint32_t)sleep_delta);
            }
        } else if (after_render_us - next_frame_us > (uint64_t)opts->frame_time_us * (uint64_t)4U) {
            next_frame_us = after_render_us;
        }
    }

    destroy_render_pool(&pool);
    return exit_code;
}
