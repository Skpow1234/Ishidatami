#include <ishidatami/confirm.h>

#include "internal.h"

/* ---- state ---------------------------------------------------------------------------- */

static int confirm_is_valid(const IshidatamiConfirm *c)
{
    return c->prompt != NULL && c->yes_label != NULL && c->no_label != NULL &&
           (c->result == ISHIDATAMI_CONFIRM_PENDING || c->result == ISHIDATAMI_CONFIRM_YES ||
            c->result == ISHIDATAMI_CONFIRM_NO);
}

int ishidatami_confirm_init(IshidatamiConfirm *c, const char *prompt, bool default_yes)
{
    IshidatamiConfirm fresh;

    if (c == NULL || prompt == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    memset(&fresh, 0, sizeof fresh);
    fresh.prompt = prompt;
    fresh.yes_label = "Yes";
    fresh.no_label = "No";
    fresh.default_yes = default_yes;
    fresh.choice_yes = default_yes;
    fresh.result = ISHIDATAMI_CONFIRM_PENDING;
    fresh.focused = true;
    fresh.prompt_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_BOLD);
    fresh.active_style = irodori_style_with_attrs(
        irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(6)), IRODORI_ATTR_REVERSE);
    fresh.blur_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM);
    *c = fresh;
    return ISHIDATAMI_OK;
}

void ishidatami_confirm_reset(IshidatamiConfirm *c)
{
    if (c == NULL) {
        return;
    }
    c->result = ISHIDATAMI_CONFIRM_PENDING;
    c->choice_yes = c->default_yes;
}

/* ---- update --------------------------------------------------------------------------- */

static IshidatamiConfirmEvent confirm_answer(IshidatamiConfirm *c, bool yes)
{
    c->choice_yes = yes;
    c->result = yes ? ISHIDATAMI_CONFIRM_YES : ISHIDATAMI_CONFIRM_NO;
    return yes ? ISHIDATAMI_CONFIRM_EVENT_YES : ISHIDATAMI_CONFIRM_EVENT_NO;
}

static IshidatamiConfirmEvent confirm_choose(IshidatamiConfirm *c, bool yes)
{
    if (c->choice_yes == yes) {
        return ISHIDATAMI_CONFIRM_EVENT_NONE;
    }
    c->choice_yes = yes;
    return ISHIDATAMI_CONFIRM_EVENT_CHANGED;
}

IshidatamiConfirmEvent ishidatami_confirm_update(IshidatamiConfirm *c, const ChakaiMsg *msg)
{
    if (c == NULL || msg == NULL || !confirm_is_valid(c) || !c->focused ||
        c->result != ISHIDATAMI_CONFIRM_PENDING) {
        return ISHIDATAMI_CONFIRM_EVENT_NONE;
    }
    if (msg->type != CHAKAI_MSG_KEY || (msg->mods & (KUCHI_MOD_CTRL | KUCHI_MOD_ALT)) != 0) {
        return ISHIDATAMI_CONFIRM_EVENT_NONE;
    }
    switch (msg->key) {
    case KUCHI_KEY_LEFT:
        return confirm_choose(c, true);
    case KUCHI_KEY_RIGHT:
        return confirm_choose(c, false);
    case KUCHI_KEY_TAB:
        return confirm_choose(c, !c->choice_yes);
    case KUCHI_KEY_ENTER:
        return confirm_answer(c, c->choice_yes);
    case KUCHI_KEY_ESC:
        return confirm_answer(c, false);
    case KUCHI_KEY_CHAR:
        if (msg->codepoint == 'y' || msg->codepoint == 'Y') {
            return confirm_answer(c, true);
        }
        if (msg->codepoint == 'n' || msg->codepoint == 'N') {
            return confirm_answer(c, false);
        }
        return ISHIDATAMI_CONFIRM_EVENT_NONE;
    default:
        return ISHIDATAMI_CONFIRM_EVENT_NONE;
    }
}

/* ---- view ----------------------------------------------------------------------------- */

/* Both buttons on the current row: "[Yes]  No " or " Yes  [No]". */
static int confirm_buttons(IshiRow *r, const IshidatamiConfirm *c)
{
    IrodoriStyle on = c->focused ? c->active_style : c->blur_style;
    int rc = ishi_row_seg(r, c->choice_yes ? "[" : " ", c->yes_label, c->choice_yes ? "]" : " ", -1, 0,
                          NULL, c->choice_yes ? on : c->idle_style);

    if (rc < 0) {
        return rc;
    }
    rc = ishi_row_seg(r, "  ", NULL, NULL, -1, 0, NULL, irodori_style_plain());
    if (rc < 0) {
        return rc;
    }
    return ishi_row_seg(r, c->choice_yes ? " " : "[", c->no_label, c->choice_yes ? " " : "]", -1, 0, NULL,
                        c->choice_yes ? c->idle_style : on);
}

static int confirm_buttons_cols(const IshidatamiConfirm *c)
{
    return ishi_text_cols(c->yes_label) + 2 + 2 + ishi_text_cols(c->no_label) + 2;
}

int ishidatami_confirm_view(const IshidatamiConfirm *c, int x, int y, int w, int h,
                            irodori_color_level level, char *dst, size_t dst_sz)
{
    IshiOut o;
    int rc = ishi_view_begin(&o, x, y, w, h, level, dst, dst_sz);
    int row;

    if (rc < 0) {
        return rc;
    }
    if (c == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!confirm_is_valid(c)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (rc == 1) {
        return ishi_out_finish(&o); /* nothing to draw */
    }
    for (row = 0; row < h && rc >= 0; row++) {
        IshiRow r;

        ishi_row_begin(&r, &o, x, y + row, w, level);
        if (h == 1) {
            /* one row: prompt, a space, then the buttons (the prompt gives way first) */
            int prompt_cols = w - confirm_buttons_cols(c) - 1;

            if (prompt_cols >= 1) {
                rc = ishi_row_seg(&r, NULL, c->prompt, NULL, prompt_cols, 0, c->ellipsis, c->prompt_style);
                if (rc >= 0) {
                    rc = ishi_row_seg(&r, " ", NULL, NULL, -1, 0, NULL, irodori_style_plain());
                }
                if (rc >= 0) {
                    rc = confirm_buttons(&r, c);
                }
            } else {
                rc = ishi_row_seg(&r, NULL, c->prompt, NULL, -1, 1, c->ellipsis, c->prompt_style);
            }
        } else if (row == 0) {
            rc = ishi_row_seg(&r, NULL, c->prompt, NULL, -1, 1, c->ellipsis, c->prompt_style);
        } else if (row == 1) {
            rc = confirm_buttons(&r, c);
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
