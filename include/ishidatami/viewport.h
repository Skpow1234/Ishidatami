/*
 * Ishidatami viewport - scrollable read-only text (retained state, pure update, string view).
 *
 * The caller owns the struct and the text (borrowed): a NUL-terminated UTF-8 string whose
 * lines are separated by '\n'. A trailing '\n' ends the last line (it does not start a new
 * one): "" has 0 lines, "a" and "a\n" have 1, "a\n\n" has 2. `update` is the only function
 * that changes the scroll position. Lines are never wrapped; the viewport scrolls vertically
 * (`top`) and horizontally (`left`, in display columns) and clips by display width.
 *
 * Text is sanitized when drawn: control characters (C0, DEL, C1: also TAB and CR) are
 * dropped and each invalid UTF-8 byte is shown as U+FFFD.
 *
 * Keys (when focused; Ctrl/Alt-modified keys are ignored):
 *   Up / k, Down / j       scroll one line
 *   PageUp / PageDown      scroll by `height` lines (by 1 while `height` is 0)
 *   Home / g, End / G      jump to the top / the bottom
 *   Left / h, Right / l    scroll ISHIDATAMI_VIEWPORT_HSTEP columns
 */
#ifndef ISHIDATAMI_VIEWPORT_H
#define ISHIDATAMI_VIEWPORT_H

#include <ishidatami/ishidatami.h>

#include <chakai/chakai.h>
#include <irodori/irodori.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Most lines a viewport accepts (set_text fails / a hand-edited larger count is a bad state). */
#define ISHIDATAMI_VIEWPORT_MAX_LINES 1000000
/* Columns one Left / Right key scrolls. */
#define ISHIDATAMI_VIEWPORT_HSTEP 4

typedef struct {
    const char *text;    /* borrowed, NUL-terminated UTF-8; the caller keeps it alive and unchanged */
    int  lines;          /* number of lines in `text` (set by init / set_text) */
    int  max_cols;       /* display width of the widest line (set by init / set_text) */
    int  top;            /* first visible line, 0 .. lines-1 (0 when empty) */
    int  left;           /* first visible column, 0 .. max_cols */
    int  height;         /* visible rows, used to bound scrolling; 0 = unknown */
    int  width;          /* visible columns, used to bound scrolling; 0 = unknown */
    bool focused;        /* only a focused viewport reacts to keys */
    IrodoriStyle text_style;
} IshidatamiViewport;

typedef enum {
    ISHIDATAMI_VIEWPORT_NONE = 0,     /* nothing changed (ignored message, already at the limit, ...) */
    ISHIDATAMI_VIEWPORT_SCROLLED = 1  /* `top` and / or `left` changed */
} IshidatamiViewportEvent;

/*
 * Reset `v` to its defaults and show `text` (scanned once for its lines and widest line):
 * top-left, focused, size unknown, plain style. `text` may be "" but not NULL. Returns
 * ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG (NULL v or text, more than ISHIDATAMI_VIEWPORT_MAX_LINES
 * lines), in which case `v` is not modified. Calling it again re-initializes.
 */
int ishidatami_viewport_init(IshidatamiViewport *v, const char *text);

/*
 * Show different text. The scroll position is kept, clamped to the new text (follow-the-tail
 * code scrolls to the end afterwards). Errors as init, plus ISHIDATAMI_ERR_STATE for an
 * inconsistent struct; on failure `v` is unchanged.
 */
int ishidatami_viewport_set_text(IshidatamiViewport *v, const char *text);

/*
 * Tell the viewport the size of the region it will be drawn with (0 = unknown, up to
 * ISHIDATAMI_MAX_VIEW_WIDTH / _HEIGHT), so scrolling stops when the last line / column is
 * visible. The position is clamped to the new size (call it again on resize). Returns
 * ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG / ISHIDATAMI_ERR_STATE.
 */
int ishidatami_viewport_set_size(IshidatamiViewport *v, int width, int height);

/*
 * Scroll to line `top` and column `left`, clamped to what the text and size allow (pass a large
 * value, e.g. INT_MAX, to reach the end). Negative arguments are ISHIDATAMI_ERR_ARG. Returns
 * ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG / ISHIDATAMI_ERR_STATE.
 */
int ishidatami_viewport_scroll_to(IshidatamiViewport *v, int top, int left);

/*
 * Apply one message. Total over its inputs: NULL arguments, non-key messages, modified keys,
 * unknown keys, an unfocused or inconsistent viewport are all ignored (returns NONE).
 */
IshidatamiViewportEvent ishidatami_viewport_update(IshidatamiViewport *v, const ChakaiMsg *msg);

/*
 * Render the visible part of the text into the region of `w` x `h` cells whose top-left cell
 * is (x, y) (0-based). Row i shows line top+i, scrolled `left` columns, clipped by display
 * width (a wide character cut by either edge becomes blanks, never half a character); rows
 * below the last line are blank. `top` / `left` are clamped for drawing so the window never
 * shows blank rows or columns that scrolling back would fill. Same output rules as
 * ishidatami_list_view: absolute row addressing, every row padded to `w` columns, size query
 * with dst == NULL / dst_sz == 0, all-or-nothing, w == 0 or h == 0 returns 0,
 * ISHIDATAMI_ERR_ARG / _BUFFER / _STATE.
 */
int ishidatami_viewport_view(const IshidatamiViewport *v, int x, int y, int w, int h,
                             irodori_color_level level, char *dst, size_t dst_sz);

#ifdef __cplusplus
}
#endif

#endif /* ISHIDATAMI_VIEWPORT_H */
