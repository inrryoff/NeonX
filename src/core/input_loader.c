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

#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#define _XOPEN_SOURCE 700
#define _DEFAULT_SOURCE

#include "render_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <errno.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#endif

extern int g_max_lines_limit;

bool termprism_ensure_input_pool(Content *content_ptr, size_t *pool_cap, size_t pool_used, size_t extra) {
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

bool termprism_detect_utf8_locale(void) {
    mbstate_t st;
    memset(&st, 0, sizeof(st));
    wchar_t wc = 0;
    size_t rc = mbrtowc(&wc, "\xC3\xA9", 2, &st);
    return (rc == 2 && wc == (wchar_t)0x00E9);
}

static inline bool utf8_cont_valid(const uint8_t *p, size_t len) {
    for (size_t i = 1; i < len; i++) {
        if ((p[i] & 0xC0U) != 0x80U) return false;
    }
    return true;
}

static inline bool utf8_cp_valid(uint32_t cp, uint32_t min_cp) {
    if (cp < min_cp || cp > 0x10FFFFU) return false;
    return !(cp >= 0xD800U && cp <= 0xDFFFU);
}

size_t termprism_decode_utf8_seq(const uint8_t *p, size_t avail, uint32_t *out_cp) {
    uint8_t b0 = p[0];
    size_t len = 0;
    uint32_t min_cp = 0;
    uint32_t cp = 0;

    if ((b0 & 0xE0U) == 0xC0U) {
        len = 2;
        min_cp = 0x80U;
        cp = (uint32_t)(b0 & 0x1FU);
    } else if ((b0 & 0xF0U) == 0xE0U) {
        len = 3;
        min_cp = 0x800U;
        cp = (uint32_t)(b0 & 0x0FU);
    } else if ((b0 & 0xF8U) == 0xF0U && b0 <= 0xF4U) {
        len = 4;
        min_cp = 0x10000U;
        cp = (uint32_t)(b0 & 0x07U);
    } else {
        return (size_t)-1;
    }

    if (avail < len) return 0;
    if (!utf8_cont_valid(p, len)) return (size_t)-1;
    for (size_t i = 1; i < len; i++) {
        cp = (cp << 6) | (uint32_t)(p[i] & 0x3FU);
    }
    if (!utf8_cp_valid(cp, min_cp)) return (size_t)-1;
    *out_cp = cp;
    return len;
}

static bool append_decoded_wchar(TermprismDecodeState *st, wchar_t wc) {
    if (!termprism_ensure_input_pool(st->content, &st->pool_cap, st->pool_used, 1)) {
        st->oom = true;
        return false;
    }
    st->content->pool[st->pool_used++] = wc;
    st->cur_len++;
    return true;
}

static bool commit_decode_line(TermprismDecodeState *st) {
    if (!termprism_ensure_input_pool(st->content, &st->pool_cap, st->pool_used, 1)) {
        st->oom = true;
        return false;
    }
    if (!st->commit_line(st->content, st->commit_ctx)) {
        st->oom = true;
        return false;
    }
    st->content->pool[st->pool_used++] = L'\0';
    st->content->line_lens[st->content->count] = st->cur_len;
    st->content->lines[st->content->count++] = (wchar_t *)(uintptr_t)st->line_start;
    if ((int)st->cur_len > st->content->max_line_len) {
        st->content->max_line_len = (int)st->cur_len;
    }
    st->line_start = st->pool_used;
    st->cur_len = 0;
    return true;
}

static bool flush_line_if_full(TermprismDecodeState *st, size_t need_slots) {
    if (st->cur_len + need_slots <= (size_t)(MAX_LINE_LEN - 1)) return true;
    return commit_decode_line(st) && !st->abort_stop;
}

static size_t ensure_ascii_pool_avail(TermprismDecodeState *st, size_t rem_bytes) {
    size_t avail = st->pool_cap - st->pool_used;
    if (avail > 0) return avail;
    size_t rem_line = (size_t)(MAX_LINE_LEN - 1) - st->cur_len;
    size_t want = (rem_bytes < rem_line) ? rem_bytes : rem_line;
    if (want == 0) want = 1;
    if (!termprism_ensure_input_pool(st->content, &st->pool_cap, st->pool_used, want)) {
        st->oom = true;
        return 0;
    }
    return st->pool_cap - st->pool_used;
}

static bool decode_ascii_step(TermprismDecodeState *st, const uint8_t *buf, size_t len, size_t *pos) {
    if (buf[*pos] == '\n') {
        if (!commit_decode_line(st)) return false;
        (*pos)++;
        return true;
    }
    if (!flush_line_if_full(st, 1)) return false;

    size_t run_max = ensure_ascii_pool_avail(st, len - *pos);
    if (run_max == 0) return false;
    size_t avail_line = (size_t)(MAX_LINE_LEN - 1) - st->cur_len;
    size_t avail_raw = len - *pos;
    if (avail_line < run_max) run_max = avail_line;
    if (avail_raw < run_max) run_max = avail_raw;

    const uint8_t *src = buf + *pos;
    wchar_t *dst = st->content->pool + st->pool_used;
    size_t k = 0;
    for (; k < run_max; k++) {
        uint8_t c = src[k];
        if (c >= 0x80 || c == '\n') break;
        dst[k] = (c == 0x1B) ? L'?' : (c == 0 ? L' ' : (wchar_t)c);
    }
    *pos += k;
    st->pool_used += k;
    st->cur_len += k;
    return true;
}

static bool append_surrogate_pair(TermprismDecodeState *st, uint32_t cp) {
    if (!flush_line_if_full(st, 2)) return false;
    if (!termprism_ensure_input_pool(st->content, &st->pool_cap, st->pool_used, 2)) {
        st->oom = true;
        return false;
    }
    uint32_t u = cp - 0x10000U;
    st->content->pool[st->pool_used++] = (wchar_t)(0xD800U + (u >> 10));
    st->content->pool[st->pool_used++] = (wchar_t)(0xDC00U + (u & 0x3FFU));
    st->cur_len += 2;
    return true;
}

static bool decode_utf8_step(TermprismDecodeState *st, const uint8_t *buf, size_t len, size_t *pos, bool carry_incomplete) {
    uint32_t cp = 0;
    size_t seq = termprism_decode_utf8_seq(buf + *pos, len - *pos, &cp);
    if (seq == 0) {
        if (!carry_incomplete) *pos = len;
        return false;
    }
    if (seq == (size_t)-1) {
        if (!append_decoded_wchar(st, L'?')) return false;
        (*pos)++;
        return true;
    }
    if (sizeof(wchar_t) >= 4 || cp <= 0xFFFF) {
        if (!append_decoded_wchar(st, (wchar_t)cp)) return false;
        *pos += seq;
        return true;
    }
    if (!append_surrogate_pair(st, cp)) return false;
    *pos += seq;
    return true;
}

static bool decode_mbrtowc_step(TermprismDecodeState *st, const uint8_t *buf, size_t len, size_t *pos, bool carry_incomplete) {
    wchar_t wc = 0;
    size_t rc = mbrtowc(&wc, (const char *)(buf + *pos), len - *pos, &st->mbs);
    if (rc == (size_t)-2) {
        if (!carry_incomplete) *pos = len;
        return false;
    }
    if (rc == (size_t)-1) {
        memset(&st->mbs, 0, sizeof(st->mbs));
        wc = L'?';
        rc = 1;
    } else if (rc == 0) {
        wc = L' ';
        rc = 1;
    } else if (wc == (wchar_t)0x1B) {
        wc = L'?';
    }
    if (!append_decoded_wchar(st, wc)) return false;
    *pos += rc;
    return true;
}

size_t termprism_decode_block(TermprismDecodeState *st, const uint8_t *buf, size_t len, bool carry_incomplete) {
    size_t pos = 0;
    while (pos < len && !st->abort_stop && !st->oom) {
        if (buf[pos] < 0x80) {
            if (!decode_ascii_step(st, buf, len, &pos)) break;
            continue;
        }
        if (carry_incomplete && (len - pos) < 8) break;
        if (!flush_line_if_full(st, 1)) break;
        bool ok = st->utf8_fast
            ? decode_utf8_step(st, buf, len, &pos, carry_incomplete)
            : decode_mbrtowc_step(st, buf, len, &pos, carry_incomplete);
        if (!ok) break;
    }
    return pos;
}

typedef struct {
    struct termprism_options *opts;
    TermprismDecodeState *dec;
} LoaderCommitCtx;

static bool loader_commit_line_cb(Content *content_ptr, void *raw_ctx) {
    LoaderCommitCtx *lctx = (LoaderCommitCtx *)raw_ctx;
    if (content_ptr->count >= (g_max_lines_limit - 1)) {
        fprintf(stderr, "%s", MSG(MSG_ERR_FILE_TOO_LARGE));
        sleep_us(1000000);
        lctx->opts->stream_mode = true;
        lctx->dec->abort_stop = true;
    }
    return true;
}

static void abort_load_oom(Content *content_ptr, uint8_t *raw) {
    free(raw);
    content_ptr->count = 0;
    fprintf(stderr, "%s", MSG(MSG_ERR_MEMORY_ALLOC));
    cleanup_and_exit(content_ptr, 6);
}

void load_input_data(struct termprism_options *opts, Content *content_ptr) {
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

    bool utf8_fast = termprism_detect_utf8_locale();
    termprism_set_utf8_fast_active(utf8_fast);

    TermprismDecodeState dec;
    memset(&dec, 0, sizeof(dec));
    LoaderCommitCtx lctx = {opts, &dec};
    dec.content = content_ptr;
    dec.pool_cap = pool_cap;
    dec.utf8_fast = utf8_fast;
    dec.commit_line = loader_commit_line_cb;
    dec.commit_ctx = &lctx;

    size_t carry = 0;
    size_t total = 0;
    size_t pos = 0;
    bool eof = false;

    while (!eof && !dec.abort_stop) {
        size_t bytes_read = 0;
        while (carry + bytes_read < raw_chunk) {
#ifdef _WIN32
            int n = _read(_fileno(stdin), raw + carry + bytes_read,
                          (unsigned int)(raw_chunk - (carry + bytes_read)));
#else
            ssize_t n = read(STDIN_FILENO, raw + carry + bytes_read,
                             raw_chunk - (carry + bytes_read));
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

        total = carry + bytes_read;
        carry = 0;
        pos = termprism_decode_block(&dec, raw, total, !eof);
        if (dec.oom) {
            abort_load_oom(content_ptr, raw);
        }
        if (!dec.abort_stop && pos < total) {
            carry = total - pos;
            memmove(raw, raw + pos, carry);
        }
    }

    if (!dec.abort_stop && dec.cur_len > 0) {
        if (!termprism_ensure_input_pool(content_ptr, &dec.pool_cap, dec.pool_used, 1)) {
            abort_load_oom(content_ptr, raw);
        }
        content_ptr->pool[dec.pool_used++] = L'\0';
        content_ptr->line_lens[content_ptr->count] = dec.cur_len;
        content_ptr->lines[content_ptr->count++] = (wchar_t *)(uintptr_t)dec.line_start;
        if ((int)dec.cur_len > content_ptr->max_line_len) content_ptr->max_line_len = (int)dec.cur_len;
    }

    if (dec.abort_stop && pos < total) {
        size_t rem = total - pos;
        content_ptr->pending_bytes = malloc(rem);
        if (!content_ptr->pending_bytes) {
            abort_load_oom(content_ptr, raw);
        }
        memcpy(content_ptr->pending_bytes, raw + pos, rem);
        content_ptr->pending_len = rem;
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
