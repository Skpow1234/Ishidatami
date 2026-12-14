/*
 * chakai_fake - a tiny scripted driver standing in for Chakai's runtime LOOP behavior.
 *
 * It replaces only what chakai_run does (poll an event, call update, redraw); the message
 * types (ChakaiMsg, KuchiKey, KUCHI_MOD_*) are the real ones from <chakai/chakai.h>. It
 * feeds a scripted sequence of key / resize messages to a widget's update function and
 * remembers the events update returned, so a test can then call the widget's view and
 * compare the captured string with a golden.
 *
 * Script syntax (space-separated tokens):
 *   up down left right tab enter esc home end pgup pgdn bs del f5 space   named keys
 *   <one character>                                                a character key, e.g. j or Y
 *   ctrl+<token> alt+<token> shift+<token>                         modifiers, e.g. ctrl+c shift+tab
 *   U+00E9 U+65E5                                                  a character by Unicode scalar value (hex)
 *   resize:80x24                                                   a resize message
 *   tick:7                                                         a tick message with id 7 (Chakai >= v0.2.0)
 */
#ifndef ISHIDATAMI_TEST_CHAKAI_FAKE_H
#define ISHIDATAMI_TEST_CHAKAI_FAKE_H

#include <chakai/chakai.h>

#include <stddef.h>
#include <stdint.h>

#define CF_MAX_EVENTS 256

/* update adapter: apply `msg` to the widget and return its event as an int. */
typedef int (*cf_update_fn)(void *widget, const ChakaiMsg *msg);

typedef struct {
    cf_update_fn update;
    void *widget;
    int fed;                    /* messages fed so far */
    int last;                   /* event returned by the last message */
    int nevents;                /* entries in events[] (capped at CF_MAX_EVENTS) */
    int events[CF_MAX_EVENTS];  /* event of every message, in order */
} CfDriver;

void cf_driver_init(CfDriver *d, cf_update_fn update, void *widget);

ChakaiMsg cf_key(KuchiKey key, unsigned mods);
ChakaiMsg cf_char(uint32_t codepoint, unsigned mods);
ChakaiMsg cf_resize(int cols, int rows);
ChakaiMsg cf_tick(int id);

/* Feed one message; returns the widget's event (also stored in d->last). */
int cf_feed(CfDriver *d, const ChakaiMsg *msg);

/* Feed a whole script. Returns the number of messages fed, or -1 on a malformed token
 * (messages before the bad token have been fed). */
int cf_script(CfDriver *d, const char *script);

/* Number of times `event` was returned so far. */
int cf_count_event(const CfDriver *d, int event);

/* Copy `s` into out with ESC shown as "\e" and other control bytes as \xNN (for messages). */
void cf_visible(const char *s, char *out, size_t cap);

#endif /* ISHIDATAMI_TEST_CHAKAI_FAKE_H */
