/*
 * Internal helpers shared by list.c and confirm.c (not installed, not part of the API):
 * bounded output, UTF-8 sanitizing / width-correct clipping, row building, scrolling.
 *
 * Header-only (static inline) on purpose: M0 has exactly one source file per widget.
 * Irodori v0.1.0 has no truncate / pad (those are Irodori M1), so clipping by display
 * width is done here with irodori_width() per character.
 */
#ifndef ISHIDATAMI_INTERNAL_H
#define ISHIDATAMI_INTERNAL_H

#include <ishidatami/ishidatami.h>

#include <irodori/irodori.h>

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Bytes of a clipped row: at most 3 bytes per column, plus up to one row of padding. */
#define ISHI_CLIP_CAP (3 * (size_t)ISHIDATAMI_MAX_VIEW_WIDTH + 8)
#define ISHI_ROW_BUF  (ISHI_CLIP_CAP + (size_t)ISHIDATAMI_MAX_VIEW_WIDTH + 8)
#define ISHI_SGR_SLACK 128

/* ---- bounded, all-or-nothing output --------------------------------------------------- */

typedef struct {
    char  *dst;
    size_t cap;
    size_t len; /* bytes that WOULD be written (counted even when they do not fit) */
} IshiOut;

static inline void ishi_out_put(IshiOut *o, const char *s, size_t n)
{
    if (o->dst != NULL && o->len + n < o->cap) {
        memcpy(o->dst + o->len, s, n);
    }
    o->len += n;
}

static inline int ishi_out_finish(IshiOut *o)
{
    if (o->len > (size_t)INT_MAX) {
        if (o->dst != NULL && o->cap > 0) {
            o->dst[0] = '\0';
        }
        return ISHIDATAMI_ERR_BUFFER;
    }
    if (o->dst == NULL) {
        return (int)o->len; /* size query */
    }
    if (o->len >= o->cap) {
        o->dst[0] = '\0';
        return ISHIDATAMI_ERR_BUFFER;
    }
    o->dst[o->len] = '\0';
    return (int)o->len;
}

/* Common argument check for the view functions. Clears dst[0] up front so every error
 * path leaves an empty string. Returns a negative error, 1 when there is nothing to
 * draw (w == 0 or h == 0), or 0 to go on. */
static inline int ishi_view_begin(IshiOut *o, int x, int y, int w, int h,
                                  irodori_color_level level, char *dst, size_t dst_sz)
{
    o->dst = dst;
    o->cap = dst_sz;
    o->len = 0;
    if (dst != NULL && dst_sz > 0) {
        dst[0] = '\0';
    }
    if ((dst == NULL) != (dst_sz == 0)) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (x < 0 || y < 0 || w < 0 || h < 0 || x > ISHIDATAMI_MAX_COORD || y > ISHIDATAMI_MAX_COORD ||
        w > ISHIDATAMI_MAX_VIEW_WIDTH || h > ISHIDATAMI_MAX_VIEW_HEIGHT) {
        return ISHIDATAMI_ERR_ARG;
    }
    if ((int)level < (int)IRODORI_COLOR_NONE || (int)level > (int)IRODORI_COLOR_TRUE) {
        return ISHIDATAMI_ERR_ARG;
    }
    return (w == 0 || h == 0) ? 1 : 0;
}

/* ---- UTF-8 -------------------------------------------------------------------------- */

#define ISHI_INVALID_CP 0xFFFFFFFFu

/* Decode one scalar value from a NUL-terminated string. Returns the bytes consumed (>= 1);
 * an invalid byte yields ISHI_INVALID_CP and consumes one byte. Rejects overlongs,
 * surrogates and values above U+10FFFF. */
static inline size_t ishi_utf8_next(const char *s, uint32_t *cp)
{
    const unsigned char *p = (const unsigned char *)s;
    unsigned char c = p[0];
    uint32_t v;

    if (c < 0x80) {
        *cp = c;
        return 1;
    }
    if (c >= 0xC2 && c <= 0xDF) {
        if ((p[1] & 0xC0) == 0x80) {
            *cp = ((uint32_t)(c & 0x1F) << 6) | (uint32_t)(p[1] & 0x3F);
            return 2;
        }
    } else if (c >= 0xE0 && c <= 0xEF) {
        if ((p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80) {
            v = ((uint32_t)(c & 0x0F) << 12) | ((uint32_t)(p[1] & 0x3F) << 6) | (uint32_t)(p[2] & 0x3F);
            if (v >= 0x800 && !(v >= 0xD800 && v <= 0xDFFF)) {
                *cp = v;
                return 3;
            }
        }
    } else if (c >= 0xF0 && c <= 0xF4) {
        if ((p[1] & 0xC0) == 0x80 && (p[2] & 0xC0) == 0x80 && (p[3] & 0xC0) == 0x80) {
            v = ((uint32_t)(c & 0x07) << 18) | ((uint32_t)(p[1] & 0x3F) << 12) |
                ((uint32_t)(p[2] & 0x3F) << 6) | (uint32_t)(p[3] & 0x3F);
            if (v >= 0x10000 && v <= 0x10FFFF) {
                *cp = v;
                return 4;
            }
        }
    }
    *cp = ISHI_INVALID_CP;
    return 1;
}

/*
 * Copy `text` into buf (NUL-terminated, at most cap-1 bytes) keeping at most max_cols
 * display columns. A character that does not fit is not copied (nor anything after it).
 * Control characters (C0, DEL, C1) are dropped so item text cannot inject escape
 * sequences; each invalid UTF-8 byte becomes U+FFFD (1 column, like Irodori counts it).
 * Returns the bytes written; *cols_out (may be NULL) gets the columns used.
 */
static inline size_t ishi_clip(const char *text, int max_cols, char *buf, size_t cap, int *cols_out)
{
    size_t len = 0;
    int used = 0;

    if (cols_out != NULL) {
        *cols_out = 0;
    }
    if (cap == 0) {
        return 0;
    }
    buf[0] = '\0';
    if (text == NULL || max_cols <= 0) {
        return 0;
    }
    while (*text != '\0') {
        uint32_t cp;
        const char *seq = text;
        size_t n = ishi_utf8_next(text, &cp);
        int wcp;

        text += n;
        if (cp == ISHI_INVALID_CP) {
            seq = "\xEF\xBF\xBD";
            n = 3;
            wcp = 1;
        } else if (cp < 0x20 || cp == 0x7F || (cp >= 0x80 && cp <= 0x9F)) {
            continue;
        } else {
            wcp = irodori_width(seq, n);
            if (wcp < 0) {
                wcp = 1;
            }
        }
        if (used + wcp > max_cols || len + n + 1 > cap) {
            break;
        }
        memcpy(buf + len, seq, n);
        len += n;
        used += wcp;
    }
    buf[len] = '\0';
    if (cols_out != NULL) {
        *cols_out = used;
    }
    return len;
}

/* Display columns of `text` after sanitizing (at most ISHIDATAMI_MAX_VIEW_WIDTH counted). */
static inline int ishi_text_cols(const char *text)
{
    char scratch[ISHI_CLIP_CAP];
    int cols = 0;

    (void)ishi_clip(text, ISHIDATAMI_MAX_VIEW_WIDTH, scratch, sizeof scratch, &cols);
    return cols;
}

/* ---- rows ----------------------------------------------------------------------------- */

typedef struct {
    IshiOut *o;
    int rem; /* columns of the row not yet written */
    irodori_color_level level;
} IshiRow;

/* Start a row: absolute cursor move to (x, y) (0-based in, 1-based on the wire). */
static inline void ishi_row_begin(IshiRow *r, IshiOut *o, int x, int y, int w, irodori_color_level level)
{
    char pos[48];
    int n = snprintf(pos, sizeof pos, "\x1b[%d;%dH", y + 1, x + 1);

    r->o = o;
    r->rem = w;
    r->level = level;
    if (n > 0) {
        ishi_out_put(o, pos, (size_t)n);
    }
}

/*
 * Write prefix + text + suffix (prefix and suffix are short ASCII, never clipped before
 * the text is) in `style`, using at most min(limit, remaining) columns (limit < 0 = no
 * limit). With pad != 0 the segment is padded with spaces to exactly that width (inside
 * the style, so a reverse-video cursor row is a solid bar). Returns 0 or a negative error.
 */
static inline int ishi_row_seg(IshiRow *r, const char *prefix, const char *text, const char *suffix,
                               int limit, int pad, IrodoriStyle style)
{
    char buf[ISHI_ROW_BUF];
    char out[ISHI_ROW_BUF + ISHI_SGR_SLACK];
    size_t len = 0;
    int avail = r->rem;
    int used = 0;
    int c = 0;
    int suffix_cols = 0;
    int rc;

    if (limit >= 0 && limit < avail) {
        avail = limit;
    }
    if (avail <= 0) {
        return 0;
    }
    if (suffix != NULL) {
        suffix_cols = (int)strlen(suffix);
    }
    if (prefix != NULL) {
        len += ishi_clip(prefix, avail, buf + len, ISHI_CLIP_CAP - len, &c);
        used += c;
    }
    if (text != NULL && avail - used - suffix_cols > 0) {
        len += ishi_clip(text, avail - used - suffix_cols, buf + len, ISHI_CLIP_CAP - len, &c);
        used += c;
    }
    if (suffix != NULL && used + suffix_cols <= avail && len + (size_t)suffix_cols < ISHI_CLIP_CAP) {
        memcpy(buf + len, suffix, (size_t)suffix_cols);
        len += (size_t)suffix_cols;
        used += suffix_cols;
    } else if (suffix != NULL && used < avail) {
        int part = avail - used; /* clip the suffix to what is left */

        if (part > 0 && len + (size_t)part < ISHI_CLIP_CAP) {
            memcpy(buf + len, suffix, (size_t)part);
            len += (size_t)part;
            used += part;
        }
    }
    if (pad != 0 && used < avail) {
        memset(buf + len, ' ', (size_t)(avail - used));
        len += (size_t)(avail - used);
        used = avail;
    }
    buf[len] = '\0';
    rc = irodori_render(out, sizeof out, buf, style, r->level);
    if (rc < 0) {
        return ISHIDATAMI_ERR_ARG; /* unreachable with the buffer sizes above */
    }
    ishi_out_put(r->o, out, (size_t)rc);
    r->rem -= used;
    return 0;
}

/* Fill the rest of the row with plain spaces. */
static inline void ishi_row_fill(IshiRow *r)
{
    static const char spaces[] = "                                "; /* 32 columns + NUL */
    const int chunk = (int)sizeof spaces - 1;                         /* never emit the NUL */

    while (r->rem > 0) {
        int n = r->rem < chunk ? r->rem : chunk;

        ishi_out_put(r->o, spaces, (size_t)n);
        r->rem -= n;
    }
}

/* ---- scrolling ---------------------------------------------------------------------- */

/* First visible index so that `cursor` is inside a window of `h` rows over `count`
 * items, moving `offset` as little as possible and never leaving blank rows at the
 * bottom when the list is longer than the window. */
static inline int ishi_scroll(int offset, int cursor, int count, int h)
{
    int off = offset;

    if (h <= 0 || count <= 0) {
        return 0;
    }
    if (cursor < off) {
        off = cursor;
    }
    if (cursor >= off + h) {
        off = cursor - h + 1;
    }
    if (off > count - h) {
        off = count - h;
    }
    if (off < 0) {
        off = 0;
    }
    return off;
}

#endif /* ISHIDATAMI_INTERNAL_H */
