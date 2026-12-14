/*
 * Ishidatami confirm - modal yes / no question (retained state, pure update, string view).
 *
 * The caller owns the struct and the strings (prompt and labels are borrowed). `update`
 * is the only function that changes the state; once the question is answered the widget
 * ignores further messages until ishidatami_confirm_reset().
 *
 * Keys (when focused; Ctrl/Alt-modified keys are ignored):
 *   Left   choose Yes            Right  choose No           Tab  toggle the choice
 *   Enter  answer with the current choice
 *   y / Y  answer Yes            n / N  answer No           Esc  answer No (cancel)
 */
#ifndef ISHIDATAMI_CONFIRM_H
#define ISHIDATAMI_CONFIRM_H

#include <ishidatami/ishidatami.h>

#include <chakai/chakai.h>
#include <irodori/irodori.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ISHIDATAMI_CONFIRM_PENDING = 0,
    ISHIDATAMI_CONFIRM_YES = 1,
    ISHIDATAMI_CONFIRM_NO = 2
} IshidatamiConfirmResult;

typedef struct {
    const char *prompt;       /* borrowed, NUL-terminated UTF-8 */
    const char *yes_label;    /* borrowed; "Yes" after init */
    const char *no_label;     /* borrowed; "No" after init */
    bool default_yes;         /* the choice highlighted at init / reset */
    bool choice_yes;          /* the choice currently highlighted */
    const char *ellipsis;     /* borrowed; shown where the prompt is cut off; NULL / "" (the default) = hard cut */
    IshidatamiConfirmResult result;
    bool focused;             /* only a focused confirm reacts to keys */
    IrodoriStyle prompt_style;
    IrodoriStyle active_style; /* highlighted button while focused */
    IrodoriStyle idle_style;   /* the other button */
    IrodoriStyle blur_style;   /* highlighted button while not focused */
} IshidatamiConfirm;

typedef enum {
    ISHIDATAMI_CONFIRM_EVENT_NONE = 0,    /* nothing changed */
    ISHIDATAMI_CONFIRM_EVENT_CHANGED = 1, /* the highlighted choice changed, still pending */
    ISHIDATAMI_CONFIRM_EVENT_YES = 2,     /* answered Yes (reported once) */
    ISHIDATAMI_CONFIRM_EVENT_NO = 3       /* answered No or cancelled (reported once) */
} IshidatamiConfirmEvent;

/*
 * Reset `c` to its defaults: pending, focused, choice = default_yes, labels "Yes" / "No",
 * default styles. Returns ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG (NULL c or prompt), in
 * which case `c` is not modified. Calling it again re-initializes.
 */
int ishidatami_confirm_init(IshidatamiConfirm *c, const char *prompt, bool default_yes);

/* Back to pending with the default choice (prompt, labels, styles and focus are kept). */
void ishidatami_confirm_reset(IshidatamiConfirm *c);

/*
 * Apply one message. Total over its inputs: NULL arguments, non-key messages, modified
 * keys, unknown keys, an unfocused / already answered / inconsistent confirm are all
 * ignored (returns NONE).
 */
IshidatamiConfirmEvent ishidatami_confirm_update(IshidatamiConfirm *c, const ChakaiMsg *msg);

/*
 * Render into the region of `w` x `h` cells whose top-left cell is (x, y) (0-based).
 * Row 0 is the prompt, row 1 the buttons "[Yes]  No " (the highlighted one in brackets
 * and styled), further rows are blank. With h == 1 the prompt and buttons share the row.
 * Same output rules as ishidatami_list_view: absolute row addressing, every row padded to
 * `w` columns, clipping by display width (irodori_truncate; a cut prompt ends in `ellipsis`
 * when set), size query with dst == NULL / dst_sz == 0, all-or-nothing, w == 0 or h == 0
 * returns 0.
 */
int ishidatami_confirm_view(const IshidatamiConfirm *c, int x, int y, int w, int h,
                            irodori_color_level level, char *dst, size_t dst_sz);

#ifdef __cplusplus
}
#endif

#endif /* ISHIDATAMI_CONFIRM_H */
