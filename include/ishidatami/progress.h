/*
 * Ishidatami progress - determinate progress bar (retained state, pure view, string output).
 *
 * The caller owns the struct and the label (borrowed). The progress takes no messages: it is not
 * interactive and has no `update`; the app sets the value (ishidatami_progress_set_value) when its
 * own work advances, typically from a Chakai tick it handles itself, and draws it with `view`.
 *
 * Value model: integers, `value` out of `total` (1 .. ISHIDATAMI_PROGRESS_MAX_TOTAL). There is no
 * float API, so there is no float rounding to surprise anyone; a fraction is expressed by choosing
 * the total (1000 = per mille, 10000 = basis points). `value` is kept in 0 .. total (setters clamp).
 *
 * Rounding: always DOWN (integer floor), so the bar and the label never show more progress than
 * there is, and the bar is full and the label says 100% only when value == total:
 *   percent = value * 100 / total                          (0..100)
 *   cells   = value * width / total                        (ASCII glyph set: whole cells)
 *   eighths = value * width * 8 / total                    (BLOCKS glyph set: 1/8-cell steps)
 * All arithmetic is 64-bit, so it cannot overflow for the supported totals and widths.
 *
 * Row layout (row 0 of the region; further rows are blank), left to right:
 *   label, 1 space | bar | 1 space, percent text
 * the label block (only when `label` is set) is the label's own width, or `label_width` columns when
 * that is non-zero (padded or cut, so several bars line up); the percent text ("  0%", " 50%", "100%",
 * always 4 columns) only when `show_percent` is set. The bar gets everything that is left. When the
 * region is too narrow, space is given out in this order: the bar's first column, the percent text
 * (5 columns with its space; dropped when it does not fit next to that column), then the label (cut to
 * what remains; dropped when fewer than 2 columns remain, i.e. no room for a column and its space).
 */
#ifndef ISHIDATAMI_PROGRESS_H
#define ISHIDATAMI_PROGRESS_H

#include <ishidatami/ishidatami.h>

#include <irodori/irodori.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Largest total a progress accepts (keeps the 64-bit arithmetic overflow-free). */
#define ISHIDATAMI_PROGRESS_MAX_TOTAL 1000000000

/* Glyph sets of the bar. ASCII is the default and is safe on every terminal / font. */
typedef enum {
    ISHIDATAMI_PROGRESS_ASCII = 0,  /* filled "#", empty "-"; whole cells */
    ISHIDATAMI_PROGRESS_BLOCKS = 1  /* filled U+2588, partial U+258F..U+2589 (1/8 .. 7/8), empty U+2591 */
} IshidatamiProgressGlyphs;

typedef struct {
    int  value;               /* 0 .. total */
    int  total;               /* 1 .. ISHIDATAMI_PROGRESS_MAX_TOTAL */
    IshidatamiProgressGlyphs glyphs;
    bool show_percent;        /* draw the percent text at the right end (default false) */
    const char *label;        /* borrowed, NUL-terminated UTF-8, shown left of the bar; NULL = none */
    int  label_width;         /* columns of the label block; 0 = the label's own width */
    IrodoriStyle fill_style;  /* filled cells (default: ANSI green) */
    IrodoriStyle empty_style; /* empty cells (default: dim) */
    IrodoriStyle label_style; /* default: plain */
    IrodoriStyle percent_style; /* default: plain */
} IshidatamiProgress;

/*
 * Reset `p` to its defaults: value 0 of `total`, ASCII glyphs, no label, no percent text, default
 * styles. Returns ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG (NULL p, total < 1 or above
 * ISHIDATAMI_PROGRESS_MAX_TOTAL), in which case `p` is not modified. Calling it again re-initializes.
 */
int ishidatami_progress_init(IshidatamiProgress *p, int total);

/*
 * Set the value, clamped to 0 .. total (a negative value becomes 0, one above the total becomes the
 * total: the call is still ISHIDATAMI_OK). Returns ISHIDATAMI_OK, ISHIDATAMI_ERR_ARG (NULL p) or
 * ISHIDATAMI_ERR_STATE (inconsistent struct, which is left unchanged).
 */
int ishidatami_progress_set_value(IshidatamiProgress *p, int value);

/*
 * Set the total (1 .. ISHIDATAMI_PROGRESS_MAX_TOTAL); the value is clamped to the new total.
 * Returns ISHIDATAMI_OK, ISHIDATAMI_ERR_ARG (NULL p, total out of range) or ISHIDATAMI_ERR_STATE;
 * on failure `p` is unchanged.
 */
int ishidatami_progress_set_total(IshidatamiProgress *p, int total);

/*
 * The percentage the bar's label shows: value * 100 / total, rounded down (0..100). Returns a
 * negative ishidatami error (ISHIDATAMI_ERR_ARG for NULL, ISHIDATAMI_ERR_STATE for a bad struct).
 */
int ishidatami_progress_percent(const IshidatamiProgress *p);

/*
 * Render into the region of `w` x `h` cells whose top-left cell is (x, y) (0-based): the row layout
 * above on row 0, blank rows below. Same output rules as ishidatami_list_view: absolute row
 * addressing, every row padded to exactly `w` columns, clipping by display width, size query with
 * dst == NULL / dst_sz == 0, all-or-nothing, w == 0 or h == 0 returns 0, ISHIDATAMI_ERR_ARG /
 * _BUFFER / _STATE. A hand-edited `value` outside 0 .. total is drawn clamped (not an error).
 */
int ishidatami_progress_view(const IshidatamiProgress *p, int x, int y, int w, int h,
                             irodori_color_level level, char *dst, size_t dst_sz);

#ifdef __cplusplus
}
#endif

#endif /* ISHIDATAMI_PROGRESS_H */
