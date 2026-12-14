/*
 * Ishidatami input - single-line text entry, UTF-8 basic (retained state, pure update, string view).
 *
 * The caller owns the struct AND the text buffer: `buf` / `cap` are borrowed and written by
 * the widget (it never allocates). `update` is the only function that changes the state; it
 * returns an event so the app does not have to diff the text. `view` renders into a caller
 * buffer as an ANSI string; the app appends it to its Chakai view (chakai_view_append).
 *
 * Text is UTF-8. The caret moves and deletes by "cluster": one character plus the zero-width
 * marks that follow it (a base letter and its combining accents are one step). Control
 * characters can not be typed or set; a hand-written buffer is sanitized when drawn.
 *
 * Keys (when focused; Alt-modified keys are ignored, Shift is allowed):
 *   printable characters   insert at the caret (Ctrl-modified characters are shortcuts, below)
 *   Left / Right           move the caret one cluster
 *   Home / End             caret to the start / end          (also Ctrl+A / Ctrl+E)
 *   Backspace / Delete     delete the cluster before / under the caret
 *   Ctrl+U / Ctrl+K        delete everything before / after the caret
 *   Ctrl+W                 delete the word before the caret
 *   Enter                  event SUBMITTED (the text stays in `buf`)
 *   Esc                    event CANCELLED (nothing changes)
 * Every other key (Tab, Up, Down, F-keys, ...) is ignored so the app can use it for focus.
 */
#ifndef ISHIDATAMI_INPUT_H
#define ISHIDATAMI_INPUT_H

#include <ishidatami/ishidatami.h>

#include <chakai/chakai.h>
#include <irodori/irodori.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Largest text buffer (bytes, including the NUL) an input accepts. */
#define ISHIDATAMI_INPUT_MAX_CAP 4096

typedef struct {
    char  *buf;          /* borrowed, writable; NUL-terminated UTF-8 text, `cap` bytes */
    size_t cap;          /* size of buf in bytes including the NUL: 2 .. ISHIDATAMI_INPUT_MAX_CAP */
    size_t len;          /* bytes of text (strlen(buf)) */
    size_t cursor;       /* caret: byte offset of a cluster boundary, 0 .. len */
    size_t scroll;       /* byte offset of the first visible cluster (retained horizontal scroll) */
    int    width;        /* visible columns, used to keep the caret in view; 0 = unknown */
    int    max_chars;    /* most characters (code points) allowed; 0 = limited only by `cap` */
    const char *placeholder; /* borrowed, may be NULL; shown dimmed while the text is empty */
    bool   focused;      /* only a focused input reacts to keys and shows the caret */
    IrodoriStyle text_style;
    IrodoriStyle cursor_style;      /* the cell under the caret while focused */
    IrodoriStyle placeholder_style;
} IshidatamiInput;

typedef enum {
    ISHIDATAMI_INPUT_NONE = 0,      /* nothing changed (ignored key, no room, nothing to delete, ...) */
    ISHIDATAMI_INPUT_MOVED = 1,     /* only the caret moved */
    ISHIDATAMI_INPUT_CHANGED = 2,   /* the text changed (the caret moved with it) */
    ISHIDATAMI_INPUT_SUBMITTED = 3, /* Enter */
    ISHIDATAMI_INPUT_CANCELLED = 4  /* Esc */
} IshidatamiInputEvent;

/*
 * Reset `in` to its defaults: empty text (buf[0] = '\0'), caret 0, focused, no placeholder, no
 * character limit, default styles. Returns ISHIDATAMI_OK, or ISHIDATAMI_ERR_ARG (NULL in or
 * buf, cap < 2 or > ISHIDATAMI_INPUT_MAX_CAP), in which case `in` and `buf` are not modified.
 * Calling it again re-initializes.
 */
int ishidatami_input_init(IshidatamiInput *in, char *buf, size_t cap);

/*
 * Tell the input how many columns it will be drawn with (0 = unknown, up to
 * ISHIDATAMI_MAX_VIEW_WIDTH) so horizontal scrolling is retained between frames.
 * Returns ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG / ISHIDATAMI_ERR_STATE.
 */
int ishidatami_input_set_width(IshidatamiInput *in, int width);

/*
 * Replace the text and put the caret at its end. `text` must be valid UTF-8 without control
 * characters (an empty string clears the input). All-or-nothing: on failure the input is
 * unchanged. Returns ISHIDATAMI_OK, ISHIDATAMI_ERR_ARG (NULL arguments, invalid UTF-8 or a
 * control character), ISHIDATAMI_ERR_BUFFER (does not fit in `cap`, or has more characters
 * than `max_chars`) or ISHIDATAMI_ERR_STATE (inconsistent struct).
 */
int ishidatami_input_set_text(IshidatamiInput *in, const char *text);

/*
 * Apply one message. Total over its inputs: NULL arguments, non-key messages (resize, tick),
 * Alt-modified keys, unknown keys, an unfocused or inconsistent input are all ignored
 * (returns NONE). A character that does not fit (`cap` or `max_chars`) is dropped.
 */
IshidatamiInputEvent ishidatami_input_update(IshidatamiInput *in, const ChakaiMsg *msg);

/*
 * Render the input into the region of `w` x `h` cells whose top-left cell is (x, y) (0-based).
 * Row 0 shows the text (clipped by display width, never inside a character; scrolled so the
 * caret is visible while focused, the beginning of the text while unfocused); further rows are
 * blank. While focused the cell under the caret is drawn with `cursor_style` (a space
 * at the end of the text) and the output ends with an absolute cursor move to the caret cell,
 * so the terminal's own cursor sits there too (at IRODORI_COLOR_NONE that is the only caret
 * mark): append the focused input LAST in a frame. An unfocused input draws no caret and does
 * not move the terminal cursor. Same output rules as ishidatami_list_view: absolute row
 * addressing, every row padded to `w` columns, size query with dst == NULL / dst_sz == 0,
 * all-or-nothing, w == 0 or h == 0 returns 0, ISHIDATAMI_ERR_ARG / _BUFFER / _STATE.
 */
int ishidatami_input_view(const IshidatamiInput *in, int x, int y, int w, int h,
                          irodori_color_level level, char *dst, size_t dst_sz);

#ifdef __cplusplus
}
#endif

#endif /* ISHIDATAMI_INPUT_H */
