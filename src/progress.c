#include <ishidatami/progress.h>

#include "internal.h"

#include <stdint.h>

/* ---- glyphs --------------------------------------------------------------------------- */

#define PROGRESS_ASCII_FILL  "#"
#define PROGRESS_ASCII_EMPTY "-"
#define PROGRESS_BLOCK_FILL  "\xE2\x96\x88" /* U+2588 FULL BLOCK */
#define PROGRESS_BLOCK_EMPTY "\xE2\x96\x91" /* U+2591 LIGHT SHADE */

/* U+258F .. U+2589: left 1/8 .. 7/8 block; index 0 is unused. */
static const char *const k_block_partial[8] = {
    "",
    "\xE2\x96\x8F", "\xE2\x96\x8E", "\xE2\x96\x8D", "\xE2\x96\x8C",
    "\xE2\x96\x8B", "\xE2\x96\x8A", "\xE2\x96\x89",
};

/* Columns of the percent text without its separating space: "  0%", " 50%", "100%". */
#define PROGRESS_PERCENT_COLS 4

/* ---- state ---------------------------------------------------------------------------- */

static int progress_is_valid(const IshidatamiProgress *p)
{
    return p->total >= 1 && p->total <= ISHIDATAMI_PROGRESS_MAX_TOTAL &&
           (p->glyphs == ISHIDATAMI_PROGRESS_ASCII || p->glyphs == ISHIDATAMI_PROGRESS_BLOCKS) &&
           p->label_width >= 0 && p->label_width <= ISHIDATAMI_MAX_VIEW_WIDTH;
}

/* The value as drawn: a hand-edited value outside 0 .. total is clamped. */
static int64_t progress_value(const IshidatamiProgress *p)
{
    if (p->value < 0) {
        return 0;
    }
    return p->value > p->total ? p->total : p->value;
}

int ishidatami_progress_init(IshidatamiProgress *p, int total)
{
    IshidatamiProgress fresh;

    if (p == NULL || total < 1 || total > ISHIDATAMI_PROGRESS_MAX_TOTAL) {
        return ISHIDATAMI_ERR_ARG;
    }
    memset(&fresh, 0, sizeof fresh);
    fresh.total = total;
    fresh.glyphs = ISHIDATAMI_PROGRESS_ASCII;
    fresh.fill_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(2));
    fresh.empty_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM);
    *p = fresh;
    return ISHIDATAMI_OK;
}

int ishidatami_progress_set_value(IshidatamiProgress *p, int value)
{
    if (p == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!progress_is_valid(p)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (value < 0) {
        value = 0;
    }
    p->value = value > p->total ? p->total : value;
    return ISHIDATAMI_OK;
}

int ishidatami_progress_set_total(IshidatamiProgress *p, int total)
{
    if (p == NULL || total < 1 || total > ISHIDATAMI_PROGRESS_MAX_TOTAL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!progress_is_valid(p)) {
        return ISHIDATAMI_ERR_STATE;
    }
    p->total = total;
    p->value = (int)progress_value(p);
    return ISHIDATAMI_OK;
}

int ishidatami_progress_percent(const IshidatamiProgress *p)
{
    if (p == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!progress_is_valid(p)) {
        return ISHIDATAMI_ERR_STATE;
    }
    return (int)(progress_value(p) * 100 / p->total);
}

/* ---- view ----------------------------------------------------------------------------- */

/* Write `n` copies of the glyph `g` to buf (cap bytes, NUL-terminated); returns the bytes written. */
static size_t progress_repeat(char *buf, size_t cap, const char *g, int n)
{
    size_t glen = strlen(g);
    size_t len = 0;
    int i;

    buf[0] = '\0';
    for (i = 0; i < n && len + glen + 1 <= cap; i++) {
        memcpy(buf + len, g, glen);
        len += glen;
    }
    buf[len] = '\0';
    return len;
}

/* The bar of `bar_w` columns: filled run, optional partial cell, empty run. */
static int progress_bar(IshiRow *r, const IshidatamiProgress *p, int bar_w)
{
    char run[3 * (size_t)ISHIDATAMI_MAX_VIEW_WIDTH + 8];
    const int64_t v = progress_value(p);
    const int blocks = p->glyphs == ISHIDATAMI_PROGRESS_BLOCKS;
    int filled;
    int partial = 0;
    int rc;

    if (blocks) {
        int64_t eighths = v * bar_w * 8 / p->total;

        filled = (int)(eighths / 8);
        partial = (int)(eighths % 8);
    } else {
        filled = (int)(v * bar_w / p->total);
    }
    if (filled >= bar_w) { /* only when value == total */
        filled = bar_w;
        partial = 0;
    }
    if (filled > 0) {
        progress_repeat(run, sizeof run, blocks ? PROGRESS_BLOCK_FILL : PROGRESS_ASCII_FILL, filled);
        rc = ishi_row_seg(r, NULL, run, NULL, -1, 0, NULL, p->fill_style);
        if (rc < 0) {
            return rc;
        }
    }
    if (partial > 0) {
        rc = ishi_row_seg(r, NULL, k_block_partial[partial], NULL, -1, 0, NULL, p->fill_style);
        if (rc < 0) {
            return rc;
        }
    }
    if (bar_w - filled - (partial > 0 ? 1 : 0) > 0) {
        progress_repeat(run, sizeof run, blocks ? PROGRESS_BLOCK_EMPTY : PROGRESS_ASCII_EMPTY,
                        bar_w - filled - (partial > 0 ? 1 : 0));
        rc = ishi_row_seg(r, NULL, run, NULL, -1, 0, NULL, p->empty_style);
        if (rc < 0) {
            return rc;
        }
    }
    return 0;
}

/* Row 0: label block, bar, percent text. */
static int progress_row(IshiRow *r, const IshidatamiProgress *p, int w)
{
    int room = w - 1; /* the bar keeps its first column */
    int pct_cols = 0;
    int label_cols = 0; /* label block including its separating space */
    int rc;

    if (p->show_percent && room >= PROGRESS_PERCENT_COLS + 1) {
        pct_cols = PROGRESS_PERCENT_COLS + 1;
        room -= pct_cols;
    }
    if (p->label != NULL) {
        int want = p->label_width > 0 ? p->label_width : ishi_text_cols(p->label);

        if (want > 0) {
            label_cols = want + 1 < room ? want + 1 : room;
            if (label_cols < 2) {
                label_cols = 0;
            }
        }
    }
    if (label_cols > 0) {
        rc = ishi_row_seg(r, NULL, p->label, NULL, label_cols - 1, 1, NULL, p->label_style);
        if (rc >= 0) {
            rc = ishi_row_seg(r, " ", NULL, NULL, -1, 0, NULL, irodori_style_plain());
        }
        if (rc < 0) {
            return rc;
        }
    }
    rc = progress_bar(r, p, w - pct_cols - label_cols);
    if (rc >= 0 && pct_cols > 0) {
        char text[16];

        snprintf(text, sizeof text, "%3d%%", (int)(progress_value(p) * 100 / p->total));
        rc = ishi_row_seg(r, " ", NULL, NULL, -1, 0, NULL, irodori_style_plain()); /* the gap stays unstyled */
        if (rc >= 0) {
            rc = ishi_row_seg(r, NULL, text, NULL, -1, 0, NULL, p->percent_style);
        }
    }
    return rc;
}

int ishidatami_progress_view(const IshidatamiProgress *p, int x, int y, int w, int h,
                             irodori_color_level level, char *dst, size_t dst_sz)
{
    IshiOut o;
    int rc = ishi_view_begin(&o, x, y, w, h, level, dst, dst_sz);
    int row;

    if (rc < 0) {
        return rc;
    }
    if (p == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!progress_is_valid(p)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (rc == 1) {
        return ishi_out_finish(&o); /* nothing to draw */
    }
    for (row = 0; row < h && rc >= 0; row++) {
        IshiRow r;

        ishi_row_begin(&r, &o, x, y + row, w, level);
        if (row == 0) {
            rc = progress_row(&r, p, w);
        }
        ishi_row_fill(&r);
    }
    if (rc < 0) {
        if (dst != NULL) {
            dst[0] = '\0';
        }
        return rc;
    }
    return ishi_out_finish(&o);
}
