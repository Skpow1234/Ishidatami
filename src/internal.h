/*
 * Internal helpers shared by the widgets (not installed, not part of the API):
 * bounded output, UTF-8 sanitizing, width-correct clipping, row building, scrolling.
 *
 * Header-only (static inline) on purpose: one source file per widget.
 * Clipping by display width is done by Irodori >= v0.2.0 (irodori_truncate / irodori_fit /
 * irodori_pad: never splits a character or cluster, ellipsis, exact padding). What stays local
 * is what Irodori does not do: sanitizing (controls dropped, invalid bytes -> U+FFFD) and
 * skipping leading columns for the viewport's horizontal scroll, see ishi_sanitize().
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
/* Longest ellipsis (in columns) the widgets use; a longer one is cut to this. */
#define ISHI_ELLIPSIS_COLS 16
#define ISHI_ELLIPSIS_CAP  (4 * (size_t)ISHI_ELLIPSIS_COLS + 8)
#define ISHI_ROW_BUF  (ISHI_CLIP_CAP + ISHI_ELLIPSIS_CAP + (size_t)ISHIDATAMI_MAX_VIEW_WIDTH + 8)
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

/* True for the code points that are never shown (C0, DEL, C1). */
static inline int ishi_is_control(uint32_t cp)
{
    return cp < 0x20 || cp == 0x7F || (cp >= 0x80 && cp <= 0x9F);
}

/* Display columns of one decoded character: 1 for an invalid byte (shown as U+FFFD), 0 for a
 * control character (dropped), else irodori_width (a negative answer counts as 1). */
static inline int ishi_cp_cols(uint32_t cp, const char *seq, size_t n)
{
    int w;

    if (cp == ISHI_INVALID_CP) {
        return 1;
    }
    if (ishi_is_control(cp)) {
        return 0;
    }
    w = irodori_width(seq, n);
    return w < 0 ? 1 : w;
}

/*
 * Sanitize a span of `text` into buf (NUL-terminated, at most cap-1 bytes). This is the part of
 * the old clip that Irodori deliberately does not do, so it stays local:
 *
 *  - Control characters (C0, DEL, C1) are dropped: Irodori keeps them (and treats ESC sequences
 *    as zero-width escapes), but item / prompt / buffer text must stay inert.
 *  - Each invalid UTF-8 byte becomes U+FFFD (1 column), so what is handed to Irodori is valid
 *    UTF-8 and every column count agrees with irodori_width.
 *  - The first `skip_cols` display columns are skipped (viewport horizontal scroll). Irodori
 *    cuts only at the right edge. A wide character cut by the skip boundary becomes blanks for
 *    its visible columns; the zero-width marks of a skipped (or half-skipped) base go with it.
 *
 * `n` limits the span in bytes (SIZE_MAX = up to the NUL; a sequence cut by `n` is invalid).
 * Copying stops once `keep_cols` columns are in buf: with strict == 0 the character that crosses
 * the limit is still copied (callers pass max_cols + 1, so Irodori sees that the text does not
 * fit and cuts it itself; this keeps the work bounded for very long lines), with strict != 0 a
 * character that would cross it is not copied. Returns the bytes written.
 */
static inline size_t ishi_sanitize(const char *text, size_t n, int skip_cols, int keep_cols, int strict,
                                   char *buf, size_t cap)
{
    size_t len = 0;
    int used = 0;
    int pos = 0;         /* columns of the sanitized span consumed so far, including the skipped ones */
    int straddled = 0;   /* the last base character was cut by the left edge */

    if (cap == 0) {
        return 0;
    }
    buf[0] = '\0';
    if (text == NULL || keep_cols <= 0) {
        return 0;
    }
    if (skip_cols < 0) {
        skip_cols = 0;
    }
    while (n > 0 && *text != '\0' && used < keep_cols) {
        uint32_t cp;
        const char *seq = text;
        size_t k = ishi_utf8_next(text, &cp);
        int wcp;

        if (k > n) { /* a sequence cut by the end of the span: its bytes are invalid */
            cp = ISHI_INVALID_CP;
            k = 1;
        }
        text += k;
        n -= k;
        if (cp == ISHI_INVALID_CP) {
            seq = "\xEF\xBF\xBD";
            k = 3;
        }
        if (ishi_is_control(cp)) {
            continue;
        }
        wcp = ishi_cp_cols(cp, seq, k);
        if (wcp == 0 && straddled) {
            continue; /* a mark of the half-hidden base */
        }
        if (skip_cols > 0 && pos + wcp <= skip_cols) {
            pos += wcp; /* wholly left of the visible part */
            continue;
        }
        if (pos < skip_cols) { /* straddles the left edge: show its right part as blanks */
            int vis = pos + wcp - skip_cols;

            if (vis > keep_cols - used) {
                vis = keep_cols - used;
            }
            if (len + (size_t)vis + 1 > cap) {
                break;
            }
            memset(buf + len, ' ', (size_t)vis);
            len += (size_t)vis;
            used += vis;
            pos += wcp;
            straddled = 1;
            continue;
        }
        if ((strict && used + wcp > keep_cols) || len + k + 1 > cap) {
            break;
        }
        memcpy(buf + len, seq, k);
        len += k;
        used += wcp;
        pos += wcp;
        if (wcp > 0) {
            straddled = 0;
        }
    }
    buf[len] = '\0';
    return len;
}

/*
 * Cut a span of `text` (see ishi_sanitize; skip_cols columns skipped first) to `max_cols` columns
 * with Irodori and write it to dst. With fit == 0 the result is irodori_truncate'd: at most
 * max_cols columns, `ellipsis` (NULL or "" = hard cut) replacing what was cut off, a character
 * that does not fit is dropped whole (the result can be a column narrower). With fit != 0 it is
 * irodori_fit'ted: exactly max_cols columns, spare columns padded with blanks.
 * Returns the bytes written and sets *cols_out (may be NULL) to the columns used, or a negative
 * value if dst is too small (cannot happen with the buffer sizes the rows use).
 */
static inline int ishi_cut(const char *text, size_t n, int skip_cols, int max_cols, const char *ellipsis,
                           int fit, char *dst, size_t dst_sz, int *cols_out)
{
    char san[ISHI_CLIP_CAP];
    char ell[ISHI_ELLIPSIS_CAP];
    const char *ell_ptr = NULL;
    size_t san_len;
    int rc;

    if (cols_out != NULL) {
        *cols_out = 0;
    }
    if (dst_sz == 0) {
        return ISHIDATAMI_ERR_BUFFER;
    }
    dst[0] = '\0';
    if (max_cols <= 0) {
        return 0;
    }
    san_len = ishi_sanitize(text, n, skip_cols, max_cols + 1, 0, san, sizeof san);
    if (ellipsis != NULL && ellipsis[0] != '\0') {
        if (ishi_sanitize(ellipsis, SIZE_MAX, 0, ISHI_ELLIPSIS_COLS, 1, ell, sizeof ell) > 0) {
            ell_ptr = ell;
        }
    }
    if (fit) {
        rc = irodori_fit(dst, dst_sz, san, san_len, max_cols, ell_ptr, IRODORI_ALIGN_LEFT);
    } else {
        rc = irodori_truncate(dst, dst_sz, san, san_len, max_cols, ell_ptr);
    }
    if (rc < 0) {
        dst[0] = '\0';
        return rc;
    }
    if (cols_out != NULL) {
        *cols_out = fit ? max_cols : irodori_width(dst, (size_t)rc);
    }
    return rc;
}

/* Display columns of the first `n` bytes of `text` (to the NUL at most), counted like the
 * sanitizer (controls 0, invalid bytes 1), saturating at ISHIDATAMI_MAX_COORD. */
static inline int ishi_span_cols(const char *text, size_t n)
{
    int cols = 0;

    while (text != NULL && n > 0 && *text != '\0' && cols < ISHIDATAMI_MAX_COORD) {
        uint32_t cp;
        size_t k = ishi_utf8_next(text, &cp);

        if (k > n) {
            cp = ISHI_INVALID_CP;
            k = 1;
        }
        cols += ishi_cp_cols(cp, text, k);
        text += k;
        n -= k;
    }
    return cols > ISHIDATAMI_MAX_COORD ? ISHIDATAMI_MAX_COORD : cols;
}

/* Display columns of `text` after sanitizing (at most ISHIDATAMI_MAX_VIEW_WIDTH counted). */
static inline int ishi_text_cols(const char *text)
{
    int cols = ishi_span_cols(text, SIZE_MAX);

    return cols > ISHIDATAMI_MAX_VIEW_WIDTH ? ISHIDATAMI_MAX_VIEW_WIDTH : cols;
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
 * limit). The text is cut by Irodori to what is left; `ellipsis` (NULL = hard cut) marks the cut.
 * With pad != 0 the segment is padded with spaces to exactly that width (inside the style, so a
 * reverse-video cursor row is a solid bar). Returns 0 or a negative error.
 *
 * The colour level is applied by irodori_render, which degrades the style to it (RGB at 256 / 16
 * colours, indexed 16..255 at 16, everything at NONE): the widgets never degrade by hand.
 */
static inline int ishi_row_seg(IshiRow *r, const char *prefix, const char *text, const char *suffix,
                               int limit, int pad, const char *ellipsis, IrodoriStyle style)
{
    char buf[ISHI_ROW_BUF];
    char padded[ISHI_ROW_BUF];
    char out[ISHI_ROW_BUF + ISHI_SGR_SLACK];
    const char *src = buf;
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
    buf[0] = '\0';
    if (prefix != NULL) {
        rc = ishi_cut(prefix, SIZE_MAX, 0, avail, NULL, 0, buf + len, sizeof buf - len, &c);
        if (rc < 0) {
            return ISHIDATAMI_ERR_ARG; /* unreachable with the buffer sizes above */
        }
        len += (size_t)rc;
        used += c;
    }
    if (text != NULL && avail - used - suffix_cols > 0) {
        rc = ishi_cut(text, SIZE_MAX, 0, avail - used - suffix_cols, ellipsis, 0, buf + len,
                      sizeof buf - len, &c);
        if (rc < 0) {
            return ISHIDATAMI_ERR_ARG; /* unreachable unless an absurd ellipsis fills the buffer */
        }
        len += (size_t)rc;
        used += c;
    }
    if (suffix != NULL && used + suffix_cols <= avail && len + (size_t)suffix_cols < sizeof buf) {
        memcpy(buf + len, suffix, (size_t)suffix_cols);
        len += (size_t)suffix_cols;
        used += suffix_cols;
    } else if (suffix != NULL && used < avail) {
        int part = avail - used; /* clip the suffix to what is left */

        if (part > 0 && len + (size_t)part < sizeof buf) {
            memcpy(buf + len, suffix, (size_t)part);
            len += (size_t)part;
            used += part;
        }
    }
    buf[len] = '\0';
    if (pad != 0 && used < avail) {
        rc = irodori_pad(padded, sizeof padded, buf, len, avail, IRODORI_ALIGN_LEFT);
        if (rc < 0) {
            return ISHIDATAMI_ERR_ARG; /* unreachable with the buffer sizes above */
        }
        src = padded;
        used = avail;
    }
    rc = irodori_render(out, sizeof out, src, style, r->level);
    if (rc < 0) {
        return ISHIDATAMI_ERR_ARG; /* unreachable with the buffer sizes above */
    }
    ishi_out_put(r->o, out, (size_t)rc);
    r->rem -= used;
    return 0;
}

/*
 * Write the span of `text` (`n` bytes at most, see ishi_sanitize) in `style`, skipping `skip`
 * columns on the left and using at most min(limit, remaining) columns (limit < 0 = no limit).
 * The right edge is cut by Irodori (hard cut, no ellipsis: a scrolled line shows the rest when
 * scrolled). With pad != 0 the segment is irodori_fit'ted to exactly that width (inside the style).
 * Nothing is written for an empty segment without padding. Returns 0 or a negative error.
 */
static inline int ishi_row_text(IshiRow *r, const char *text, size_t n, int skip, int limit, int pad,
                                IrodoriStyle style)
{
    char buf[ISHI_ROW_BUF];
    char out[ISHI_ROW_BUF + ISHI_SGR_SLACK];
    int avail = r->rem;
    int used = 0;
    int rc;

    if (limit >= 0 && limit < avail) {
        avail = limit;
    }
    if (avail <= 0) {
        return 0;
    }
    rc = ishi_cut(text, n, skip, avail, NULL, pad != 0, buf, sizeof buf, &used);
    if (rc < 0) {
        return ISHIDATAMI_ERR_ARG; /* unreachable with the buffer sizes above */
    }
    if (rc == 0) {
        return 0;
    }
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
