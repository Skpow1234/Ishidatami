#include <ishidatami/list.h>

#include "internal.h"

/* ---- state ---------------------------------------------------------------------------- */

static int list_is_valid(const IshidatamiList *l)
{
    if (l->count < 0 || l->count > ISHIDATAMI_LIST_MAX_ITEMS) {
        return 0;
    }
    if (l->count > 0 && l->items == NULL) {
        return 0;
    }
    if (l->count == 0) {
        if (l->cursor != 0 || l->offset != 0) {
            return 0;
        }
    } else if (l->cursor < 0 || l->cursor >= l->count || l->offset < 0 || l->offset >= l->count) {
        return 0;
    }
    if (l->selected < -1 || l->selected >= l->count) {
        return 0;
    }
    return l->height >= 0 && l->height <= ISHIDATAMI_MAX_VIEW_HEIGHT;
}

static void list_keep_visible(IshidatamiList *l)
{
    if (l->height > 0) {
        l->offset = ishi_scroll(l->offset, l->cursor, l->count, l->height);
    }
}

int ishidatami_list_init(IshidatamiList *l, const char *const *items, int count)
{
    IshidatamiList fresh;

    if (l == NULL || count < 0 || count > ISHIDATAMI_LIST_MAX_ITEMS || (count > 0 && items == NULL)) {
        return ISHIDATAMI_ERR_ARG;
    }
    memset(&fresh, 0, sizeof fresh);
    fresh.items = items;
    fresh.count = count;
    fresh.selected = -1;
    fresh.focused = true;
    fresh.cursor_style = irodori_style_with_attrs(
        irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(6)), IRODORI_ATTR_REVERSE);
    fresh.blur_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM);
    *l = fresh;
    return ISHIDATAMI_OK;
}

int ishidatami_list_set_height(IshidatamiList *l, int height)
{
    if (l == NULL || height < 0 || height > ISHIDATAMI_MAX_VIEW_HEIGHT) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!list_is_valid(l)) {
        return ISHIDATAMI_ERR_STATE;
    }
    l->height = height;
    list_keep_visible(l);
    return ISHIDATAMI_OK;
}

/* ---- update --------------------------------------------------------------------------- */

typedef enum { ACT_NONE, ACT_UP, ACT_DOWN, ACT_FIRST, ACT_LAST, ACT_PAGE_UP, ACT_PAGE_DOWN, ACT_SELECT } ListAction;

static ListAction list_action(const ChakaiMsg *msg)
{
    switch (msg->key) {
    case KUCHI_KEY_UP:        return ACT_UP;
    case KUCHI_KEY_DOWN:      return ACT_DOWN;
    case KUCHI_KEY_HOME:      return ACT_FIRST;
    case KUCHI_KEY_END:       return ACT_LAST;
    case KUCHI_KEY_PAGE_UP:   return ACT_PAGE_UP;
    case KUCHI_KEY_PAGE_DOWN: return ACT_PAGE_DOWN;
    case KUCHI_KEY_ENTER:     return ACT_SELECT;
    case KUCHI_KEY_CHAR:
        switch (msg->codepoint) {
        case 'k': return ACT_UP;
        case 'j': return ACT_DOWN;
        case 'g': return ACT_FIRST;
        case 'G': return ACT_LAST;
        default:  return ACT_NONE;
        }
    default:
        return ACT_NONE;
    }
}

IshidatamiListEvent ishidatami_list_update(IshidatamiList *l, const ChakaiMsg *msg)
{
    ListAction act;
    int target;
    int page;

    if (l == NULL || msg == NULL || !list_is_valid(l) || !l->focused || l->count == 0) {
        return ISHIDATAMI_LIST_NONE;
    }
    if (msg->type != CHAKAI_MSG_KEY || (msg->mods & (KUCHI_MOD_CTRL | KUCHI_MOD_ALT)) != 0) {
        return ISHIDATAMI_LIST_NONE;
    }
    act = list_action(msg);
    page = l->height > 0 ? l->height : 1;
    target = l->cursor;
    switch (act) {
    case ACT_UP:
        target = l->cursor > 0 ? l->cursor - 1 : (l->wrap ? l->count - 1 : 0);
        break;
    case ACT_DOWN:
        target = l->cursor < l->count - 1 ? l->cursor + 1 : (l->wrap ? 0 : l->count - 1);
        break;
    case ACT_FIRST:
        target = 0;
        break;
    case ACT_LAST:
        target = l->count - 1;
        break;
    case ACT_PAGE_UP:
        target = l->cursor > page ? l->cursor - page : 0;
        break;
    case ACT_PAGE_DOWN:
        target = l->cursor < l->count - 1 - page ? l->cursor + page : l->count - 1;
        break;
    case ACT_SELECT:
        l->selected = l->cursor;
        return ISHIDATAMI_LIST_SELECTED;
    case ACT_NONE:
    default:
        return ISHIDATAMI_LIST_NONE;
    }
    if (target == l->cursor) {
        return ISHIDATAMI_LIST_NONE;
    }
    l->cursor = target;
    list_keep_visible(l);
    return ISHIDATAMI_LIST_MOVED;
}

/* ---- view ----------------------------------------------------------------------------- */

int ishidatami_list_view(const IshidatamiList *l, int x, int y, int w, int h,
                         irodori_color_level level, char *dst, size_t dst_sz)
{
    IshiOut o;
    int rc = ishi_view_begin(&o, x, y, w, h, level, dst, dst_sz);
    int offset;
    int row;

    if (rc < 0) {
        return rc;
    }
    if (l == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!list_is_valid(l)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (rc == 1) {
        return ishi_out_finish(&o); /* nothing to draw */
    }
    offset = ishi_scroll(l->offset, l->cursor, l->count, h);
    for (row = 0; row < h; row++) {
        IshiRow r;
        int idx = offset + row;

        ishi_row_begin(&r, &o, x, y + row, w, level);
        if (idx < l->count) {
            const char *text = l->items[idx] != NULL ? l->items[idx] : "";
            int is_cursor = idx == l->cursor;
            IrodoriStyle style = l->item_style;

            if (is_cursor) {
                style = l->focused ? l->cursor_style : l->blur_style;
            }
            rc = ishi_row_seg(&r, is_cursor ? "> " : "  ", text, NULL, -1, 1, l->ellipsis, style);
            if (rc < 0) {
                if (dst != NULL) {
                    dst[0] = '\0';
                }
                return rc;
            }
        }
        ishi_row_fill(&r);
    }
    return ishi_out_finish(&o);
}
