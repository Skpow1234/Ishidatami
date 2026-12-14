#include <ishidatami/viewport.h>

#include "internal.h"

/* ---- state ---------------------------------------------------------------------------- */

/* Count the lines and the widest line of `text`. */
static int viewport_scan(const char *text, int *lines_out, int *cols_out)
{
    int lines = 0;
    int max_cols = 0;
    const char *p = text;

    while (*p != '\0') {
        const char *nl = strchr(p, '\n');
        size_t n = nl != NULL ? (size_t)(nl - p) : strlen(p);
        int c = ishi_span_cols(p, n);

        if (c > max_cols) {
            max_cols = c;
        }
        if (lines >= ISHIDATAMI_VIEWPORT_MAX_LINES) {
            return ISHIDATAMI_ERR_ARG;
        }
        lines++;
        if (nl == NULL) {
            break;
        }
        p = nl + 1;
    }
    *lines_out = lines;
    *cols_out = max_cols;
    return ISHIDATAMI_OK;
}

static int viewport_is_valid(const IshidatamiViewport *v)
{
    if (v->text == NULL || v->lines < 0 || v->lines > ISHIDATAMI_VIEWPORT_MAX_LINES || v->max_cols < 0 ||
        v->max_cols > ISHIDATAMI_MAX_COORD) {
        return 0;
    }
    if (v->top < 0 || v->top > (v->lines > 0 ? v->lines - 1 : 0) || v->left < 0 || v->left > v->max_cols) {
        return 0;
    }
    return v->height >= 0 && v->height <= ISHIDATAMI_MAX_VIEW_HEIGHT && v->width >= 0 &&
           v->width <= ISHIDATAMI_MAX_VIEW_WIDTH;
}

/* Largest useful `top` / `left`: the last line / column is visible (the first one while the
 * size is unknown). */
static int viewport_max_top(const IshidatamiViewport *v)
{
    int m = v->lines - (v->height > 0 ? v->height : 1);

    return m > 0 ? m : 0;
}

static int viewport_max_left(const IshidatamiViewport *v)
{
    int m = v->max_cols - (v->width > 0 ? v->width : 1);

    return m > 0 ? m : 0;
}

static void viewport_clamp(IshidatamiViewport *v)
{
    int mt = viewport_max_top(v);
    int ml = viewport_max_left(v);

    if (v->top > mt) {
        v->top = mt;
    }
    if (v->left > ml) {
        v->left = ml;
    }
}

int ishidatami_viewport_init(IshidatamiViewport *v, const char *text)
{
    IshidatamiViewport fresh;

    if (v == NULL || text == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    memset(&fresh, 0, sizeof fresh);
    if (viewport_scan(text, &fresh.lines, &fresh.max_cols) != ISHIDATAMI_OK) {
        return ISHIDATAMI_ERR_ARG;
    }
    fresh.text = text;
    fresh.focused = true;
    *v = fresh;
    return ISHIDATAMI_OK;
}

int ishidatami_viewport_set_text(IshidatamiViewport *v, const char *text)
{
    int lines;
    int cols;

    if (v == NULL || text == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!viewport_is_valid(v)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (viewport_scan(text, &lines, &cols) != ISHIDATAMI_OK) {
        return ISHIDATAMI_ERR_ARG;
    }
    v->text = text;
    v->lines = lines;
    v->max_cols = cols;
    viewport_clamp(v);
    return ISHIDATAMI_OK;
}

int ishidatami_viewport_set_size(IshidatamiViewport *v, int width, int height)
{
    if (v == NULL || width < 0 || height < 0 || width > ISHIDATAMI_MAX_VIEW_WIDTH ||
        height > ISHIDATAMI_MAX_VIEW_HEIGHT) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!viewport_is_valid(v)) {
        return ISHIDATAMI_ERR_STATE;
    }
    v->width = width;
    v->height = height;
    viewport_clamp(v);
    return ISHIDATAMI_OK;
}

int ishidatami_viewport_scroll_to(IshidatamiViewport *v, int top, int left)
{
    if (v == NULL || top < 0 || left < 0) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!viewport_is_valid(v)) {
        return ISHIDATAMI_ERR_STATE;
    }
    v->top = top;
    v->left = left;
    viewport_clamp(v);
    return ISHIDATAMI_OK;
}

/* ---- update --------------------------------------------------------------------------- */

static int clamp_int(int value, int lo, int hi)
{
    return value < lo ? lo : (value > hi ? hi : value);
}

IshidatamiViewportEvent ishidatami_viewport_update(IshidatamiViewport *v, const ChakaiMsg *msg)
{
    int top;
    int left;
    int page;
    int mt;
    int ml;

    if (v == NULL || msg == NULL || !viewport_is_valid(v) || !v->focused) {
        return ISHIDATAMI_VIEWPORT_NONE;
    }
    if (msg->type != CHAKAI_MSG_KEY || (msg->mods & (KUCHI_MOD_CTRL | KUCHI_MOD_ALT)) != 0) {
        return ISHIDATAMI_VIEWPORT_NONE;
    }
    top = v->top;
    left = v->left;
    page = v->height > 0 ? v->height : 1;
    mt = viewport_max_top(v);
    ml = viewport_max_left(v);
    switch (msg->key) {
    case KUCHI_KEY_UP:        top -= 1; break;
    case KUCHI_KEY_DOWN:      top += 1; break;
    case KUCHI_KEY_PAGE_UP:   top -= page; break;
    case KUCHI_KEY_PAGE_DOWN: top += page; break;
    case KUCHI_KEY_HOME:      top = 0; break;
    case KUCHI_KEY_END:       top = mt; break;
    case KUCHI_KEY_LEFT:      left -= ISHIDATAMI_VIEWPORT_HSTEP; break;
    case KUCHI_KEY_RIGHT:     left += ISHIDATAMI_VIEWPORT_HSTEP; break;
    case KUCHI_KEY_CHAR:
        switch (msg->codepoint) {
        case 'k': top -= 1; break;
        case 'j': top += 1; break;
        case 'g': top = 0; break;
        case 'G': top = mt; break;
        case 'h': left -= ISHIDATAMI_VIEWPORT_HSTEP; break;
        case 'l': left += ISHIDATAMI_VIEWPORT_HSTEP; break;
        default:  return ISHIDATAMI_VIEWPORT_NONE;
        }
        break;
    default:
        return ISHIDATAMI_VIEWPORT_NONE;
    }
    top = clamp_int(top, 0, mt);
    left = clamp_int(left, 0, ml);
    if (top == v->top && left == v->left) {
        return ISHIDATAMI_VIEWPORT_NONE;
    }
    v->top = top;
    v->left = left;
    return ISHIDATAMI_VIEWPORT_SCROLLED;
}

/* ---- view ----------------------------------------------------------------------------- */

int ishidatami_viewport_view(const IshidatamiViewport *v, int x, int y, int w, int h,
                             irodori_color_level level, char *dst, size_t dst_sz)
{
    IshiOut o;
    int rc = ishi_view_begin(&o, x, y, w, h, level, dst, dst_sz);
    const char *p;
    int top;
    int left;
    int row;

    if (rc < 0) {
        return rc;
    }
    if (v == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!viewport_is_valid(v)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (rc == 1) {
        return ishi_out_finish(&o); /* nothing to draw */
    }
    top = ishi_scroll(v->top, v->top, v->lines, h);
    left = v->max_cols > w ? clamp_int(v->left, 0, v->max_cols - w) : 0;

    p = v->text;
    for (row = 0; row < top && p != NULL; row++) {
        p = strchr(p, '\n');
        if (p != NULL) {
            p++;
        }
    }
    for (row = 0; row < h && rc >= 0; row++) {
        IshiRow r;

        ishi_row_begin(&r, &o, x, y + row, w, level);
        if (p != NULL && top + row < v->lines) {
            const char *nl = strchr(p, '\n');
            size_t n = nl != NULL ? (size_t)(nl - p) : strlen(p);

            rc = ishi_row_text(&r, p, n, left, -1, 1, v->text_style);
            p = nl != NULL ? nl + 1 : NULL;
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
