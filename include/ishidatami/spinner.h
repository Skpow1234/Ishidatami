/*
 * Ishidatami spinner - indeterminate activity indicator driven by Chakai ticks (retained state,
 * pure update, string view).
 *
 * Chakai ticks (>= v0.2.0) are one-shot timers: a tick command fires ONE tick message carrying the
 * id it was armed with, and whoever handles it returns the next tick command. The spinner follows
 * that rule and owns exactly one tick id (`tick_id`, chosen by the app; keep it unique in the app):
 *
 *   start   ishidatami_spinner_start(&s, &cmd)      running; cmd = the first tick
 *   tick    ishidatami_spinner_update(&s, msg) == ISHIDATAMI_SPINNER_EVENT_ADVANCED
 *             -> the frame advanced; call ishidatami_spinner_tick_cmd(&s, &cmd) to get the next tick
 *   stop    ishidatami_spinner_stop(&s, &cmd)       stopped; cmd = cancel of the pending tick
 *
 * `update` consumes only a tick message with the spinner's own id while it runs; everything else
 * (keys, resizes, other ids, a tick that arrives after stop) is ignored, returns NONE and asks for
 * nothing. Request the next tick ONLY after an ADVANCED event: arming an id again replaces its pending
 * tick, so re-arming after unrelated messages would keep postponing the animation. There is no tick
 * leak: a stopped spinner never asks for another tick (tick_cmd gives "none"), so a tick that was
 * already pending dies after one ignored delivery, and stop's cancel removes it earlier. One running
 * spinner holds one of Chakai's CHAKAI_MAX_TICKS (32) pending-tick slots.
 *
 * The caller owns the struct; `label`, `idle` and custom frames are borrowed.
 */
#ifndef ISHIDATAMI_SPINNER_H
#define ISHIDATAMI_SPINNER_H

#include <ishidatami/ishidatami.h>

#include <chakai/chakai.h>
#include <irodori/irodori.h>

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Default time between frames, and the range init accepts (ms). */
#define ISHIDATAMI_SPINNER_DEFAULT_INTERVAL_MS 80
#define ISHIDATAMI_SPINNER_MAX_INTERVAL_MS     3600000
/* Most frames a custom frame set can have. */
#define ISHIDATAMI_SPINNER_MAX_FRAMES          64

/* Built-in frame sets. ASCII is the default and is safe on every terminal / font. */
typedef enum {
    ISHIDATAMI_SPINNER_ASCII = 0,  /* 4 frames: | / - \ */
    ISHIDATAMI_SPINNER_DOTS = 1,   /* 10 frames: Braille dots U+280B U+2819 U+2839 U+2838 U+283C U+2834 U+2826 U+2827 U+2807 U+280F */
    ISHIDATAMI_SPINNER_CUSTOM = 2  /* `custom_frames` / `custom_count`; set with ishidatami_spinner_set_custom_frames */
} IshidatamiSpinnerFrames;

typedef struct {
    int  tick_id;             /* the Chakai tick id this spinner owns (any int) */
    int  interval_ms;         /* time between frames, 1 .. ISHIDATAMI_SPINNER_MAX_INTERVAL_MS */
    bool running;             /* true between start and stop */
    int  frame;               /* index of the current frame, 0 .. frame count - 1 */
    IshidatamiSpinnerFrames frames;
    const char *const *custom_frames; /* borrowed; `custom_count` strings, used when frames == CUSTOM (NULL entry = blank) */
    int  custom_count;
    const char *label;        /* borrowed; shown right of the frame (one space between); NULL = none */
    const char *idle;         /* borrowed; shown in place of the frame while stopped; NULL / "" = blank */
    IrodoriStyle frame_style; /* default: ANSI cyan */
    IrodoriStyle label_style; /* default: plain */
    IrodoriStyle idle_style;  /* default: dim */
} IshidatamiSpinner;

typedef enum {
    ISHIDATAMI_SPINNER_EVENT_NONE = 0,     /* the message was not for this spinner (or it is stopped) */
    ISHIDATAMI_SPINNER_EVENT_ADVANCED = 1  /* its tick arrived: the frame advanced, ask for the next tick */
} IshidatamiSpinnerEvent;

/*
 * Reset `s` to its defaults: stopped, frame 0 of the ASCII set, no label / idle text, default styles.
 * `tick_id` is any int; `interval_ms` is 1 .. ISHIDATAMI_SPINNER_MAX_INTERVAL_MS. Returns
 * ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG (NULL s, interval out of range), in which case `s` is not
 * modified. Calling it again re-initializes (a tick still pending for the old state is the app's to
 * cancel, see stop).
 */
int ishidatami_spinner_init(IshidatamiSpinner *s, int tick_id, int interval_ms);

/* Switch to a built-in set (ASCII or DOTS) and show its first frame. ISHIDATAMI_ERR_ARG for NULL s or
 * a set other than those two; ISHIDATAMI_ERR_STATE for an inconsistent struct. */
int ishidatami_spinner_set_frames(IshidatamiSpinner *s, IshidatamiSpinnerFrames set);

/* Use `count` (1 .. ISHIDATAMI_SPINNER_MAX_FRAMES) borrowed frame strings and show the first one. Each
 * is sanitized and clipped when drawn; frames may differ in width (the frame area is as wide as the
 * widest). ISHIDATAMI_ERR_ARG for NULL arguments or a bad count; ISHIDATAMI_ERR_STATE for an
 * inconsistent struct. The caller keeps the strings alive. */
int ishidatami_spinner_set_custom_frames(IshidatamiSpinner *s, const char *const *frames, int count);

/* Number of frames of the current set (0 for NULL or an inconsistent struct). */
int ishidatami_spinner_frame_count(const IshidatamiSpinner *s);

/*
 * Start (or keep running) the spinner. A stopped spinner restarts at frame 0; a running one is left as
 * is. `out_cmd` (may be NULL) receives the tick command that arms the first / next frame. Returns
 * ISHIDATAMI_OK, ISHIDATAMI_ERR_ARG (NULL s) or ISHIDATAMI_ERR_STATE (then *out_cmd is "none").
 */
int ishidatami_spinner_start(IshidatamiSpinner *s, ChakaiCmd *out_cmd);

/*
 * Stop the spinner. `out_cmd` (may be NULL) receives chakai_cmd_tick_cancel for its id, which drops a
 * tick that is still pending (not required for correctness, see the header comment). The frame is kept.
 * Stopping a stopped spinner is fine. Returns ISHIDATAMI_OK or ISHIDATAMI_ERR_ARG (NULL s).
 */
int ishidatami_spinner_stop(IshidatamiSpinner *s, ChakaiCmd *out_cmd);

/*
 * Apply one message. Total over its inputs: NULL arguments, key / resize messages, a tick with another
 * id, a tick while stopped and an inconsistent spinner are all ignored (returns NONE). A tick with the
 * spinner's id while it runs advances the frame (wrapping around) and returns ADVANCED.
 */
IshidatamiSpinnerEvent ishidatami_spinner_update(IshidatamiSpinner *s, const ChakaiMsg *msg);

/*
 * The command that requests the next frame: one tick of `interval_ms` with the spinner's id while it
 * runs, otherwise "none". Call it after an ADVANCED event (see the header comment). `out_cmd` is
 * always written (it is "none" on any error). Returns ISHIDATAMI_OK, ISHIDATAMI_ERR_ARG (NULL
 * arguments) or ISHIDATAMI_ERR_STATE.
 */
int ishidatami_spinner_tick_cmd(const IshidatamiSpinner *s, ChakaiCmd *out_cmd);

/*
 * Render into the region of `w` x `h` cells whose top-left cell is (x, y) (0-based). Row 0 is the
 * frame area (as wide as the widest frame, clipped to `w`), then, when `label` is set, a space and the
 * label; a stopped spinner shows `idle` (or blanks) in the frame area. Further rows are blank. Same
 * output rules as ishidatami_list_view (absolute rows padded to `w`, size query, all-or-nothing,
 * w == 0 or h == 0 returns 0, ISHIDATAMI_ERR_ARG / _BUFFER / _STATE).
 */
int ishidatami_spinner_view(const IshidatamiSpinner *s, int x, int y, int w, int h,
                            irodori_color_level level, char *dst, size_t dst_sz);

#ifdef __cplusplus
}
#endif

#endif /* ISHIDATAMI_SPINNER_H */
