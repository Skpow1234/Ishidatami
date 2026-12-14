#include <ishidatami/input.h>

#include "internal.h"

#define IS_CONT(c) ((((unsigned char)(c)) & 0xC0) == 0x80)

/* ---- clusters ------------------------------------------------------------------------- */
/* A cluster is one character plus the zero-width marks (combining accents, ...) after it.
 * The caret only rests between clusters; Left / Right / Backspace / Delete step over one. */

static int is_mark(uint32_t cp, const char *seq, size_t k)
{
    return cp != ISHI_INVALID_CP && !ishi_is_control(cp) && irodori_width(seq, k) == 0;
}

/* End offset of the cluster that starts at `pos` (pos < len). */
static size_t cl_next(const char *s, size_t len, size_t pos)
{
    uint32_t cp;
    size_t k = ishi_utf8_next(s + pos, &cp);

    if (pos + k > len) {
        k = len - pos;
    }
    pos += k;
    while (pos < len) {
        k = ishi_utf8_next(s + pos, &cp);
        if (pos + k > len || !is_mark(cp, s + pos, k)) {
            break;
        }
        pos += k;
    }
    return pos;
}

/* Start offset of the cluster that ends at `pos` (pos > 0). */
static size_t cl_prev(const char *s, size_t pos)
{
    size_t p = pos;

    while (p > 0) {
        size_t q = p - 1;
        uint32_t cp;
        size_t k;
        int back = 0;

        while (q > 0 && back < 3 && IS_CONT(s[q])) {
            q--;
            back++;
        }
        k = ishi_utf8_next(s + q, &cp);
        if (q + k != p) { /* not one well-formed sequence ending at p: the last byte stands alone */
            q = p - 1;
            cp = ISHI_INVALID_CP;
            k = 1;
        }
        p = q;
        if (!is_mark(cp, s + q, k)) {
            break; /* found the base of the cluster */
        }
    }
    return p;
}

static size_t count_chars(const char *s, size_t len)
{
    size_t i;
    size_t n = 0;

    for (i = 0; i < len; i++) {
        n += IS_CONT(s[i]) ? 0 : 1;
    }
    return n;
}

/* ---- state ---------------------------------------------------------------------------- */

static int input_is_valid(const IshidatamiInput *in)
{
    if (in->buf == NULL || in->cap < 2 || in->cap > ISHIDATAMI_INPUT_MAX_CAP) {
        return 0;
    }
    if (in->len >= in->cap || in->buf[in->len] != '\0' || memchr(in->buf, '\0', in->len) != NULL) {
        return 0;
    }
    if (in->cursor > in->len || in->scroll > in->cursor) {
        return 0;
    }
    if ((in->cursor < in->len && IS_CONT(in->buf[in->cursor])) ||
        (in->scroll < in->len && IS_CONT(in->buf[in->scroll]))) {
        return 0;
    }
    return in->width >= 0 && in->width <= ISHIDATAMI_MAX_VIEW_WIDTH && in->max_chars >= 0;
}

/* Columns of the cell the caret occupies: the cluster under it, or one blank at the end. */
static int caret_cell_cols(const IshidatamiInput *in)
{
    int cols = 1;

    if (in->cursor < in->len) {
        size_t nx = cl_next(in->buf, in->len, in->cursor);

        cols = ishi_span_cols(in->buf + in->cursor, nx - in->cursor);
        if (cols < 1) {
            cols = 1;
        }
    }
    return cols;
}

/*
 * First visible byte offset for a window of `w` columns: starting from the retained `scroll`,
 * move right just enough to show the caret cell, then move left while the text that follows
 * (plus one blank for the caret at the end) still fits, so no space is wasted after deletions.
 */
static size_t input_window(const IshidatamiInput *in, int w)
{
    size_t start = in->scroll;
    int before;
    int cell;
    int tail;

    if (start > in->cursor) {
        start = in->cursor;
    }
    while (start > 0 && IS_CONT(in->buf[start])) {
        start--;
    }
    if (w <= 0) {
        return start;
    }
    before = ishi_span_cols(in->buf + start, in->cursor - start);
    cell = caret_cell_cols(in);
    while (start < in->cursor && before + cell > w) {
        size_t nx = cl_next(in->buf, in->len, start);

        if (nx > in->cursor) {
            nx = in->cursor;
        }
        before -= ishi_span_cols(in->buf + start, nx - start);
        start = nx;
    }
    tail = before + ishi_span_cols(in->buf + in->cursor, in->len - in->cursor) + 1;
    while (start > 0 && tail < w) {
        size_t pv = cl_prev(in->buf, start);
        int c = ishi_span_cols(in->buf + pv, start - pv);

        if (tail + c > w) {
            break;
        }
        tail += c;
        start = pv;
    }
    return start;
}

static void input_keep_visible(IshidatamiInput *in)
{
    if (in->scroll > in->cursor) {
        in->scroll = in->cursor;
    }
    if (in->width > 0) {
        in->scroll = input_window(in, in->width);
    }
}

int ishidatami_input_init(IshidatamiInput *in, char *buf, size_t cap)
{
    IshidatamiInput fresh;

    if (in == NULL || buf == NULL || cap < 2 || cap > ISHIDATAMI_INPUT_MAX_CAP) {
        return ISHIDATAMI_ERR_ARG;
    }
    memset(&fresh, 0, sizeof fresh);
    buf[0] = '\0';
    fresh.buf = buf;
    fresh.cap = cap;
    fresh.focused = true;
    fresh.cursor_style = irodori_style_with_attrs(
        irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(6)), IRODORI_ATTR_REVERSE);
    fresh.placeholder_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_DIM);
    *in = fresh;
    return ISHIDATAMI_OK;
}

int ishidatami_input_set_width(IshidatamiInput *in, int width)
{
    if (in == NULL || width < 0 || width > ISHIDATAMI_MAX_VIEW_WIDTH) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!input_is_valid(in)) {
        return ISHIDATAMI_ERR_STATE;
    }
    in->width = width;
    if (width == 0) {
        in->scroll = 0;
    }
    input_keep_visible(in);
    return ISHIDATAMI_OK;
}

int ishidatami_input_set_text(IshidatamiInput *in, const char *text)
{
    const char *p;
    size_t n;

    if (in == NULL || text == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!input_is_valid(in)) {
        return ISHIDATAMI_ERR_STATE;
    }
    for (p = text; *p != '\0';) {
        uint32_t cp;

        p += ishi_utf8_next(p, &cp);
        if (cp == ISHI_INVALID_CP || ishi_is_control(cp)) {
            return ISHIDATAMI_ERR_ARG;
        }
    }
    n = (size_t)(p - text);
    if (n >= in->cap || (in->max_chars > 0 && count_chars(text, n) > (size_t)in->max_chars)) {
        return ISHIDATAMI_ERR_BUFFER;
    }
    memcpy(in->buf, text, n + 1);
    in->len = n;
    in->cursor = n;
    in->scroll = 0;
    input_keep_visible(in);
    return ISHIDATAMI_OK;
}

/* ---- update --------------------------------------------------------------------------- */

static size_t encode_utf8(uint32_t cp, char *out)
{
    if (cp < 0x80) {
        out[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

static IshidatamiInputEvent input_done(IshidatamiInput *in, IshidatamiInputEvent ev)
{
    input_keep_visible(in);
    return ev;
}

static IshidatamiInputEvent input_move_to(IshidatamiInput *in, size_t pos)
{
    if (pos == in->cursor) {
        return ISHIDATAMI_INPUT_NONE;
    }
    in->cursor = pos;
    return input_done(in, ISHIDATAMI_INPUT_MOVED);
}

/* Remove bytes [a, b) and keep the caret consistent. */
static IshidatamiInputEvent input_erase(IshidatamiInput *in, size_t a, size_t b)
{
    if (b <= a) {
        return ISHIDATAMI_INPUT_NONE;
    }
    memmove(in->buf + a, in->buf + b, in->len - b + 1);
    in->len -= b - a;
    if (in->cursor >= b) {
        in->cursor -= b - a;
    } else if (in->cursor > a) {
        in->cursor = a;
    }
    return input_done(in, ISHIDATAMI_INPUT_CHANGED);
}

static int insertable(uint32_t cp)
{
    return cp <= 0x10FFFF && !(cp >= 0xD800 && cp <= 0xDFFF) && !ishi_is_control(cp);
}

static IshidatamiInputEvent input_insert(IshidatamiInput *in, uint32_t cp)
{
    char enc[4];
    size_t n;

    if (!insertable(cp)) {
        return ISHIDATAMI_INPUT_NONE;
    }
    n = encode_utf8(cp, enc);
    if (in->len + n >= in->cap ||
        (in->max_chars > 0 && count_chars(in->buf, in->len) >= (size_t)in->max_chars)) {
        return ISHIDATAMI_INPUT_NONE;
    }
    memmove(in->buf + in->cursor + n, in->buf + in->cursor, in->len - in->cursor + 1);
    memcpy(in->buf + in->cursor, enc, n);
    in->len += n;
    in->cursor += n;
    return input_done(in, ISHIDATAMI_INPUT_CHANGED);
}

/* Start of the word before the caret: skip blanks, then the letters before them. */
static size_t word_start(const IshidatamiInput *in)
{
    size_t p = in->cursor;

    while (p > 0 && in->buf[p - 1] == ' ') {
        p--;
    }
    while (p > 0 && in->buf[p - 1] != ' ') {
        p = cl_prev(in->buf, p);
    }
    return p;
}

static IshidatamiInputEvent input_ctrl(IshidatamiInput *in, uint32_t ch)
{
    switch (ch) {
    case 'a':
        return input_move_to(in, 0);
    case 'e':
        return input_move_to(in, in->len);
    case 'u':
        return input_erase(in, 0, in->cursor);
    case 'k':
        return input_erase(in, in->cursor, in->len);
    case 'w':
        return input_erase(in, word_start(in), in->cursor);
    default:
        return ISHIDATAMI_INPUT_NONE;
    }
}

IshidatamiInputEvent ishidatami_input_update(IshidatamiInput *in, const ChakaiMsg *msg)
{
    if (in == NULL || msg == NULL || !input_is_valid(in) || !in->focused) {
        return ISHIDATAMI_INPUT_NONE;
    }
    if (msg->type != CHAKAI_MSG_KEY || (msg->mods & KUCHI_MOD_ALT) != 0) {
        return ISHIDATAMI_INPUT_NONE;
    }
    if ((msg->mods & KUCHI_MOD_CTRL) != 0) {
        return msg->key == KUCHI_KEY_CHAR ? input_ctrl(in, msg->codepoint) : ISHIDATAMI_INPUT_NONE;
    }
    switch (msg->key) {
    case KUCHI_KEY_CHAR:
        return input_insert(in, msg->codepoint);
    case KUCHI_KEY_LEFT:
        return in->cursor > 0 ? input_move_to(in, cl_prev(in->buf, in->cursor)) : ISHIDATAMI_INPUT_NONE;
    case KUCHI_KEY_RIGHT:
        return in->cursor < in->len ? input_move_to(in, cl_next(in->buf, in->len, in->cursor))
                                    : ISHIDATAMI_INPUT_NONE;
    case KUCHI_KEY_HOME:
        return input_move_to(in, 0);
    case KUCHI_KEY_END:
        return input_move_to(in, in->len);
    case KUCHI_KEY_BACKSPACE:
        return in->cursor > 0 ? input_erase(in, cl_prev(in->buf, in->cursor), in->cursor)
                              : ISHIDATAMI_INPUT_NONE;
    case KUCHI_KEY_DELETE:
        return in->cursor < in->len ? input_erase(in, in->cursor, cl_next(in->buf, in->len, in->cursor))
                                    : ISHIDATAMI_INPUT_NONE;
    case KUCHI_KEY_ENTER:
        return ISHIDATAMI_INPUT_SUBMITTED;
    case KUCHI_KEY_ESC:
        return ISHIDATAMI_INPUT_CANCELLED;
    default:
        return ISHIDATAMI_INPUT_NONE;
    }
}

/* ---- view ----------------------------------------------------------------------------- */

/* The caret cell of an empty input: the first character of the placeholder (or a blank), then
 * the rest of the placeholder. */
static int view_empty_focused(IshiRow *r, const IshidatamiInput *in)
{
    size_t plen = in->placeholder != NULL ? strlen(in->placeholder) : 0;
    size_t k;
    int cell;
    int rc;

    if (plen == 0) {
        return ishi_row_text(r, " ", 1, 0, 1, 1, in->cursor_style);
    }
    k = cl_next(in->placeholder, plen, 0);
    cell = ishi_span_cols(in->placeholder, k);
    rc = ishi_row_text(r, in->placeholder, k, 0, cell < 1 ? 1 : cell, 1, in->cursor_style);
    if (rc < 0) {
        return rc;
    }
    return ishi_row_text(r, in->placeholder + k, plen - k, 0, -1, 0, in->placeholder_style);
}

static int view_row0(IshiRow *r, const IshidatamiInput *in, size_t start)
{
    int rc;

    if (in->len == 0) {
        if (in->focused) {
            return view_empty_focused(r, in);
        }
        return in->placeholder != NULL
                   ? ishi_row_text(r, in->placeholder, SIZE_MAX, 0, -1, 0, in->placeholder_style)
                   : 0;
    }
    if (!in->focused) {
        return ishi_row_text(r, in->buf + start, in->len - start, 0, -1, 0, in->text_style);
    }
    rc = ishi_row_text(r, in->buf + start, in->cursor - start, 0, -1, 0, in->text_style);
    if (rc < 0) {
        return rc;
    }
    if (in->cursor < in->len) {
        size_t nx = cl_next(in->buf, in->len, in->cursor);
        int cell = caret_cell_cols(in);

        rc = ishi_row_text(r, in->buf + in->cursor, nx - in->cursor, 0, cell, 1, in->cursor_style);
        if (rc < 0) {
            return rc;
        }
        return ishi_row_text(r, in->buf + nx, in->len - nx, 0, -1, 0, in->text_style);
    }
    return ishi_row_text(r, " ", 1, 0, 1, 1, in->cursor_style);
}

int ishidatami_input_view(const IshidatamiInput *in, int x, int y, int w, int h,
                          irodori_color_level level, char *dst, size_t dst_sz)
{
    IshiOut o;
    int rc = ishi_view_begin(&o, x, y, w, h, level, dst, dst_sz);
    size_t start;
    int row;

    if (rc < 0) {
        return rc;
    }
    if (in == NULL) {
        return ISHIDATAMI_ERR_ARG;
    }
    if (!input_is_valid(in)) {
        return ISHIDATAMI_ERR_STATE;
    }
    if (rc == 1) {
        return ishi_out_finish(&o); /* nothing to draw */
    }
    start = in->focused ? input_window(in, w) : 0; /* unfocused: show the beginning of the text */
    for (row = 0; row < h && rc >= 0; row++) {
        IshiRow r;

        ishi_row_begin(&r, &o, x, y + row, w, level);
        if (row == 0) {
            rc = view_row0(&r, in, start);
        }
        ishi_row_fill(&r);
    }
    if (rc < 0) {
        if (dst != NULL) {
            dst[0] = '\0';
        }
        return rc;
    }
    if (in->focused) { /* park the terminal cursor on the caret cell */
        char pos[48];
        int col = in->len == 0 ? 0 : ishi_span_cols(in->buf + start, in->cursor - start);
        int n;

        if (col > w - 1) {
            col = w - 1;
        }
        n = snprintf(pos, sizeof pos, "\x1b[%d;%dH", y + 1, x + col + 1);
        if (n > 0) {
            ishi_out_put(&o, pos, (size_t)n);
        }
    }
    return ishi_out_finish(&o);
}
