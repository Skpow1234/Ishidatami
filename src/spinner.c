#include <ishidatami/spinner.h>

#include "internal.h"

/* ---- frame sets ----------------------------------------------------------------------- */

static const char *const k_frames_ascii[] = {"|", "/", "-", "\\"};

static const char *const k_frames_dots[] = {
    "\xE2\xA0\x8B", /* U+280B */ "\xE2\xA0\x99", /* U+2819 */ "\xE2\xA0\xB9", /* U+2839 */
    "\xE2\xA0\xB8", /* U+2838 */ "\xE2\xA0\xBC", /* U+283C */ "\xE2\xA0\xB4", /* U+2834 */
    "\xE2\xA0\xA6", /* U+2826 */ "\xE2\xA0\xA7", /* U+2827 */ "\xE2\xA0\x87", /* U+2807 */
    "\xE2\xA0\x8F", /* U+280F */
};

#define COUNT_OF(a) ((int)(sizeof(a) / sizeof((a)[0])))

/* The frame strings and count of the current set (NULL / 0 when the set is not valid). */
static const char *const *spinner_set(const IshidatamiSpinner *s, int *count)
{
    *count = 0;
    switch (s->frames) {
    case ISHIDATAMI_SPINNER_ASCII:
        *count = COUNT_OF(k_frames_ascii);
        return k_frames_ascii;
    case ISHIDATAMI_SPINNER_DOTS:
        *count = COUNT_OF(k_frames_dots);
        return k_frames_dots;
    case ISHIDATAMI_SPINNER_CUSTOM:
        if (s->custom_frames != NULL && s->custom_count >= 1 &&
            s->custom_count <= ISHIDATAMI_SPINNER_MAX_FRAMES) {
            *count = s->custom_count;
            return s->custom_frames;
        }
        return NULL;
    default:
        return NULL;
    }
}

/* ---- state ---------------------------------------------------------------------------- */

static int spinner_is_valid(const IshidatamiSpinner *s)
{
    int count;

    if (spinner_set(s, &count) == NULL) {
        return 0;
    }
    return s->frame >= 0 && s->frame < count && s->interval_ms >= 1 &&
           s->interval_ms <= ISHIDATAMI_SPINNER_MAX_INTERVAL_MS;
}

static void cmd_none(ChakaiCmd *c)
{
    if (c != NULL) {
        chakai_cmd_none(c);
    }
}

int ishidatami_spinner_init(IshidatamiSpinner *s, int tick_id, int interval_ms)
{
    IshidatamiSpinner fresh;

    if (s == NULL || interval_ms < 1 || interval_ms > ISHIDATAMI_SPINNER_MAX_INTERVAL_MS) {
        return ISHIDATAMI_ERR_ARG;
    }
    memset(&fresh, 0, sizeof fresh);
    fresh.tick_id = tick_id;
    fresh.interval_ms = interval_ms;
    fresh.running = false;
    fresh.frame = 0;
    fresh.frames = ISHIDATAMI_SPINNER_ASCII;
    fresh.frame_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(6));
    fresh.idle_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM);
    *s = fresh;
    return ISHIDATAMI_OK;
}

int ishidatami_spinner_set_frames(IshidatamiSpinner *s, IshidatamiSpinnerFrames set)
{
    if (s == NULL || (set != ISHIDATAMI_SPINNER_ASCII && set != ISHIDATAMI_SPINNER_DOTS)) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!spinner_is_valid(s)) {
        return ISHIDATAMI_ERR_STATE;
    }
    s->frames = set;
    s->custom_frames = NULL;
    s->custom_count = 0;
    s->frame = 0;
    return ISHIDATAMI_OK;
}

int ishidatami_spinner_set_custom_frames(IshidatamiSpinner *s, const char *const *frames, int count)
{
    if (s == NULL || frames == NULL || count < 1 || count > ISHIDATAMI_SPINNER_MAX_FRAMES) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!spinner_is_valid(s)) {
        return ISHIDATAMI_ERR_STATE;
    }
    s->frames = ISHIDATAMI_SPINNER_CUSTOM;
    s->custom_frames = frames;
    s->custom_count = count;
    s->frame = 0;
    return ISHIDATAMI_OK;
}

int ishidatami_spinner_frame_count(const IshidatamiSpinner *s)
{
    int count = 0;

    if (s == NULL || !spinner_is_valid(s)) {
        return 0;
    }
    (void)spinner_set(s, &count);
    return count;
}

/* ---- ticks ---------------------------------------------------------------------------- */

int ishidatami_spinner_tick_cmd(const IshidatamiSpinner *s, ChakaiCmd *out_cmd)
{
    if (out_cmd == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    chakai_cmd_none(out_cmd);
    if (s == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!spinner_is_valid(s)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (s->running && chakai_cmd_tick(out_cmd, s->tick_id, s->interval_ms) != 0) {
        chakai_cmd_none(out_cmd);
        return ISHIDATAMI_ERR_ARG; /* unreachable: the interval was validated above */
    }
    return ISHIDATAMI_OK;
}

int ishidatami_spinner_start(IshidatamiSpinner *s, ChakaiCmd *out_cmd)
{
    cmd_none(out_cmd);
    if (s == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!spinner_is_valid(s)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (!s->running) {
        s->running = true;
        s->frame = 0;
    }
    if (out_cmd != NULL) {
        return ishidatami_spinner_tick_cmd(s, out_cmd);
    }
    return ISHIDATAMI_OK;
}

int ishidatami_spinner_stop(IshidatamiSpinner *s, ChakaiCmd *out_cmd)
{
    cmd_none(out_cmd);
    if (s == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    s->running = false; /* works on an inconsistent struct too: a stopped spinner asks for nothing */
    if (out_cmd != NULL) {
        (void)chakai_cmd_tick_cancel(out_cmd, s->tick_id);
    }
    return ISHIDATAMI_OK;
}

IshidatamiSpinnerEvent ishidatami_spinner_update(IshidatamiSpinner *s, const ChakaiMsg *msg)
{
    int count;

    if (s == NULL || msg == NULL || !spinner_is_valid(s) || !s->running) {
        return ISHIDATAMI_SPINNER_EVENT_NONE;
    }
    if (msg->type != CHAKAI_MSG_TICK || msg->id != s->tick_id) {
        return ISHIDATAMI_SPINNER_EVENT_NONE;
    }
    (void)spinner_set(s, &count);
    s->frame = (s->frame + 1) % count;
    return ISHIDATAMI_SPINNER_EVENT_ADVANCED;
}

/* ---- view ----------------------------------------------------------------------------- */

/* Columns of the frame area: the widest frame of the set (at least 1). */
static int spinner_frame_cols(const IshidatamiSpinner *s)
{
    const char *const *set;
    int count;
    int i;
    int widest = 1;

    set = spinner_set(s, &count);
    for (i = 0; set != NULL && i < count; i++) {
        int cols = ishi_text_cols(set[i]);

        if (cols > widest) {
            widest = cols;
        }
    }
    return widest;
}

static int spinner_row(IshiRow *r, const IshidatamiSpinner *s, int w)
{
    const char *const *set;
    int count;
    int area = spinner_frame_cols(s);
    const char *text;
    IrodoriStyle style;
    int rc;

    if (area > w) {
        area = w;
    }
    set = spinner_set(s, &count);
    if (s->running) {
        text = set[s->frame];
        style = s->frame_style;
    } else {
        text = s->idle;
        style = (s->idle != NULL && s->idle[0] != '\0') ? s->idle_style : irodori_style_plain();
    }
    rc = ishi_row_seg(r, NULL, text != NULL ? text : "", NULL, area, 1, NULL, style);
    if (rc >= 0 && s->label != NULL && r->rem >= 2) {
        rc = ishi_row_seg(r, " ", NULL, NULL, -1, 0, NULL, irodori_style_plain()); /* the gap stays unstyled */
        if (rc >= 0) {
            rc = ishi_row_seg(r, NULL, s->label, NULL, -1, 0, NULL, s->label_style);
        }
    }
    return rc;
}

int ishidatami_spinner_view(const IshidatamiSpinner *s, int x, int y, int w, int h,
                            irodori_color_level level, char *dst, size_t dst_sz)
{
    IshiOut o;
    int rc = ishi_view_begin(&o, x, y, w, h, level, dst, dst_sz);
    int row;

    if (rc < 0) {
        return rc;
    }
    if (s == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!spinner_is_valid(s)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (rc == 1) {
        return ishi_out_finish(&o); /* nothing to draw */
    }
    for (row = 0; row < h && rc >= 0; row++) {
        IshiRow r;

        ishi_row_begin(&r, &o, x, y + row, w, level);
        if (row == 0) {
            rc = spinner_row(&r, s, w);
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
