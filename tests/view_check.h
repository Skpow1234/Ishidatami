/*
 * Helpers that look at what a widget view wrote (absolute row moves + styled text), used by the
 * progress / spinner / compose tests. Header-only; include after ishidatami_test.h.
 */
#ifndef ISHIDATAMI_TEST_VIEW_CHECK_H
#define ISHIDATAMI_TEST_VIEW_CHECK_H

#include <irodori/irodori.h>

#include <stdio.h>
#include <string.h>

#define VC_MAX_ROWS 64

typedef struct {
    int row;           /* 1-based, as on the wire */
    int col;           /* 1-based */
    const char *text;  /* the bytes after the move, up to the next move (may include SGR) */
    size_t len;
} VcRow;

/* Length of the cursor move "ESC[<row>;<col>H" at p (and its numbers), or 0 if p is not one. */
static inline int vc_move_at(const char *p, int *row, int *col)
{
    int used = 0;

    if (p[0] != '\x1b' || p[1] != '[') {
        return 0;
    }
    if (sscanf(p, "\x1b[%d;%dH%n", row, col, &used) != 2) {
        return 0;
    }
    return used;
}

/* Split a view's output at its "ESC[<row>;<col>H" moves. Returns the number of rows found, or -1 when
 * the output does not start with a move or has too many rows. A trailing caret move (the focused
 * input's) comes back as a row with len 0. */
static inline int vc_parse(const char *out, VcRow *rows, int max_rows)
{
    int n = 0;
    const char *p = out;

    while (*p != '\0') {
        int r = 0;
        int c = 0;
        int used = vc_move_at(p, &r, &c);
        const char *start;

        if (used <= 0 || n >= max_rows) {
            return -1;
        }
        p += used;
        start = p;
        while (*p != '\0') {
            int r2;
            int c2;

            if (vc_move_at(p, &r2, &c2) > 0) {
                break;
            }
            p++;
        }
        rows[n].row = r;
        rows[n].col = c;
        rows[n].text = start;
        rows[n].len = (size_t)(p - start);
        n++;
    }
    return n;
}

/* Display columns of a parsed row (SGR sequences count as 0). */
static inline int vc_cols(const VcRow *r)
{
    return irodori_width(r->text, r->len);
}

/* Copy the row's text without SGR ("ESC[...m") sequences into out. */
static inline void vc_plain(const VcRow *r, char *out, size_t cap)
{
    size_t i = 0;
    size_t n = 0;

    while (i < r->len && n + 1 < cap) {
        if (r->text[i] == '\x1b' && i + 1 < r->len && r->text[i + 1] == '[') {
            i += 2;
            while (i < r->len && r->text[i] != 'm') {
                i++;
            }
            i++;
            continue;
        }
        out[n++] = r->text[i++];
    }
    out[n] = '\0';
}

/* Number of times `needle` occurs in `s`. */
static inline int vc_count(const char *s, const char *needle)
{
    int n = 0;
    size_t len = strlen(needle);

    while (len > 0 && (s = strstr(s, needle)) != NULL) {
        n++;
        s += len;
    }
    return n;
}

#endif /* ISHIDATAMI_TEST_VIEW_CHECK_H */
