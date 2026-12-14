#include "chakai_fake.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void cf_driver_init(CfDriver *d, cf_update_fn update, void *widget)
{
    memset(d, 0, sizeof *d);
    d->update = update;
    d->widget = widget;
}

ChakaiMsg cf_key(KuchiKey key, unsigned mods)
{
    ChakaiMsg m;

    memset(&m, 0, sizeof m);
    m.type = CHAKAI_MSG_KEY;
    m.key = key;
    m.mods = mods;
    return m;
}

ChakaiMsg cf_char(uint32_t codepoint, unsigned mods)
{
    ChakaiMsg m = cf_key(KUCHI_KEY_CHAR, mods);

    m.codepoint = codepoint;
    return m;
}

ChakaiMsg cf_tick(int id)
{
    ChakaiMsg m;

    memset(&m, 0, sizeof m);
    m.type = CHAKAI_MSG_TICK;
    m.id = id;
    return m;
}

ChakaiMsg cf_resize(int cols, int rows)
{
    ChakaiMsg m;

    memset(&m, 0, sizeof m);
    m.type = CHAKAI_MSG_RESIZE;
    m.cols = cols;
    m.rows = rows;
    return m;
}

int cf_feed(CfDriver *d, const ChakaiMsg *msg)
{
    int ev = d->update(d->widget, msg);

    d->last = ev;
    d->fed++;
    if (d->nevents < CF_MAX_EVENTS) {
        d->events[d->nevents++] = ev;
    }
    return ev;
}

static const struct {
    const char *name;
    KuchiKey key;
} k_named[] = {
    {"up", KUCHI_KEY_UP},         {"down", KUCHI_KEY_DOWN},   {"left", KUCHI_KEY_LEFT},
    {"right", KUCHI_KEY_RIGHT},   {"tab", KUCHI_KEY_TAB},     {"enter", KUCHI_KEY_ENTER},
    {"esc", KUCHI_KEY_ESC},       {"home", KUCHI_KEY_HOME},   {"end", KUCHI_KEY_END},
    {"pgup", KUCHI_KEY_PAGE_UP},  {"pgdn", KUCHI_KEY_PAGE_DOWN}, {"bs", KUCHI_KEY_BACKSPACE},
    {"del", KUCHI_KEY_DELETE},    {"f5", KUCHI_KEY_F5},
};

static int parse_token(const char *tok, ChakaiMsg *out)
{
    unsigned mods = 0;
    size_t i;
    int cols;
    int rows;
    char tail;

    if (strncmp(tok, "resize:", 7) == 0) {
        if (sscanf(tok + 7, "%dx%d%c", &cols, &rows, &tail) != 2) {
            return 0;
        }
        *out = cf_resize(cols, rows);
        return 1;
    }
    if (strncmp(tok, "tick:", 5) == 0) {
        if (sscanf(tok + 5, "%d%c", &cols, &tail) != 1) {
            return 0;
        }
        *out = cf_tick(cols);
        return 1;
    }
    for (;;) {
        if (strncmp(tok, "ctrl+", 5) == 0) {
            mods |= KUCHI_MOD_CTRL;
            tok += 5;
        } else if (strncmp(tok, "alt+", 4) == 0) {
            mods |= KUCHI_MOD_ALT;
            tok += 4;
        } else if (strncmp(tok, "shift+", 6) == 0) {
            mods |= KUCHI_MOD_SHIFT;
            tok += 6;
        } else {
            break;
        }
    }
    if (strncmp(tok, "U+", 2) == 0) { /* a Unicode scalar value, e.g. U+00E9 or U+65E5 */
        char *end = NULL;
        unsigned long cp = strtoul(tok + 2, &end, 16);

        if (tok[2] == '\0' || *end != '\0' || cp > 0x10FFFFUL) {
            return 0;
        }
        *out = cf_char((uint32_t)cp, mods);
        return 1;
    }
    if (strcmp(tok, "space") == 0) {
        *out = cf_char(' ', mods);
        return 1;
    }
    for (i = 0; i < sizeof k_named / sizeof k_named[0]; i++) {
        if (strcmp(tok, k_named[i].name) == 0) {
            *out = cf_key(k_named[i].key, mods);
            return 1;
        }
    }
    if (tok[0] != '\0' && tok[1] == '\0') {
        *out = cf_char((unsigned char)tok[0], mods);
        return 1;
    }
    return 0;
}

int cf_script(CfDriver *d, const char *script)
{
    int fed = 0;
    const char *p = script;

    while (*p != '\0') {
        char tok[32];
        size_t n = 0;
        ChakaiMsg m;

        while (*p == ' ') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        while (*p != '\0' && *p != ' ') {
            if (n + 1 >= sizeof tok) {
                return -1;
            }
            tok[n++] = *p++;
        }
        tok[n] = '\0';
        if (!parse_token(tok, &m)) {
            return -1;
        }
        (void)cf_feed(d, &m);
        fed++;
    }
    return fed;
}

int cf_count_event(const CfDriver *d, int event)
{
    int i;
    int n = 0;

    for (i = 0; i < d->nevents; i++) {
        if (d->events[i] == event) {
            n++;
        }
    }
    return n;
}

void cf_visible(const char *s, char *out, size_t cap)
{
    size_t n = 0;

    if (cap == 0) {
        return;
    }
    for (; s != NULL && *s != '\0'; s++) {
        unsigned char c = (unsigned char)*s;
        char piece[8];
        size_t len;

        if (c == 0x1b) {
            strcpy(piece, "\\e");
        } else if (c < 0x20 || c == 0x7f) {
            snprintf(piece, sizeof piece, "\\x%02x", (unsigned)c);
        } else {
            piece[0] = (char)c;
            piece[1] = '\0';
        }
        len = strlen(piece);
        if (n + len + 1 > cap) {
            break;
        }
        memcpy(out + n, piece, len);
        n += len;
    }
    out[n] = '\0';
}
