/*
 * Ishidatami list - vertical selection (retained state, pure update, string view).
 *
 * The caller owns the struct and the item strings (items are borrowed). `update` is
 * the only function that changes the state. `view` renders into a caller buffer as an
 * ANSI string; the app appends it to its Chakai view (chakai_view_append).
 *
 * Keys (when focused; Ctrl/Alt-modified keys are ignored):
 *   Up / k, Down / j     move the cursor (clamped, or wrapped when `wrap` is set)
 *   Home / g, End / G    first / last item
 *   PageUp / PageDown    move by `height` rows (by 1 while `height` is 0)
 *   Enter                select the item under the cursor
 */
#ifndef ISHIDATAMI_LIST_H
#define ISHIDATAMI_LIST_H

#include <ishidatami/ishidatami.h>

#include <chakai/chakai.h>
#include <irodori/irodori.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Largest item count a list accepts (init fails / a hand-edited larger count is a bad state). */
#define ISHIDATAMI_LIST_MAX_ITEMS 65535

typedef struct {
    const char *const *items; /* borrowed; `count` NUL-terminated UTF-8 strings (NULL entry = empty) */
    int  count;
    int  cursor;              /* 0 .. count-1 (0 when empty) */
    int  offset;              /* first visible item (retained scroll position) */
    int  selected;            /* item chosen with Enter, or -1 */
    int  height;              /* visible rows, used to keep the cursor in view; 0 = unknown */
    bool focused;             /* only a focused list reacts to keys */
    bool wrap;                /* Up on the first / Down on the last item wraps around */
    const char *ellipsis;     /* borrowed; shown where an item is cut off ("..." or U+2026); NULL / "" = hard cut */
    IrodoriStyle item_style;
    IrodoriStyle cursor_style; /* cursor row while focused */
    IrodoriStyle blur_style;   /* cursor row while not focused */
} IshidatamiList;

typedef enum {
    ISHIDATAMI_LIST_NONE = 0,     /* nothing changed (ignored message, clamped move, ...) */
    ISHIDATAMI_LIST_MOVED = 1,    /* the cursor moved */
    ISHIDATAMI_LIST_SELECTED = 2  /* Enter: `selected` now equals `cursor` */
} IshidatamiListEvent;

/*
 * Reset `l` to its defaults: cursor 0, nothing selected, focused, no wrap, default
 * styles. `items` may be NULL only when count == 0. Returns ISHIDATAMI_OK, or
 * ISHIDATAMI_ERR_ARG (NULL l, count < 0 or > ISHIDATAMI_LIST_MAX_ITEMS, items NULL with
 * count > 0), in which case `l` is not modified. Calling it again re-initializes.
 */
int ishidatami_list_init(IshidatamiList *l, const char *const *items, int count);

/*
 * Tell the list how many rows it will be drawn with (0 = unknown, up to
 * ISHIDATAMI_MAX_VIEW_HEIGHT) so scrolling is retained between frames.
 * Returns ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG / ISHIDATAMI_ERR_STATE.
 */
int ishidatami_list_set_height(IshidatamiList *l, int height);

/*
 * Apply one message. Total over its inputs: NULL arguments, non-key messages,
 * modified keys, an unfocused or inconsistent list are all ignored (returns NONE).
 */
IshidatamiListEvent ishidatami_list_update(IshidatamiList *l, const ChakaiMsg *msg);

/*
 * Render the list into the region of `w` x `h` cells whose top-left cell is (x, y)
 * (0-based screen coordinates). Every row of the region is addressed with an absolute
 * cursor move (ESC[row;colH) and padded with spaces to `w` columns, so stale cells are
 * overwritten; nothing is written outside the region. The cursor row starts with "> ".
 * Item text is cut to the room left of the marker by irodori_truncate (display width, never
 * inside a character or cluster); with `ellipsis` set (default NULL = hard cut) the cut is
 * marked, the ellipsis counting against the width (at most 16 columns of it are used). Control
 * characters are dropped.
 *
 * Output goes to `dst` (`dst_sz` bytes, NUL-terminated on success). Size query:
 * dst == NULL with dst_sz == 0 writes nothing and returns the bytes needed (excluding
 * the NUL). All-or-nothing: on failure dst[0] = '\0' (when dst_sz > 0).
 *
 * w == 0 or h == 0 draws nothing and returns 0. Returns the bytes written or a negative
 * IshidatamiError (ISHIDATAMI_ERR_ARG: NULL l, negative x / y / w / h, x / y over
 * ISHIDATAMI_MAX_COORD, w or h over the ISHIDATAMI_MAX_VIEW_* limits, bad level or
 * buffer arguments; ISHIDATAMI_ERR_BUFFER:
 * output does not fit; ISHIDATAMI_ERR_STATE: inconsistent struct).
 */
int ishidatami_list_view(const IshidatamiList *l, int x, int y, int w, int h,
                         irodori_color_level level, char *dst, size_t dst_sz);

#ifdef __cplusplus
}
#endif

#endif /* ISHIDATAMI_LIST_H */
