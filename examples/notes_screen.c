/*
 * notes_screen - the Ishidatami M1 demo: type notes into an input, read them in a viewport.
 *
 *   input     type text (UTF-8 is fine), Left/Right/Home/End/Backspace/Delete edit it,
 *             Enter adds it as a note, Tab moves to the notes, Esc or Ctrl+C quits
 *   notes     Up/Down (j/k), PageUp/PageDown, Home/End (g/G) scroll, Left/Right (h/l) scroll
 *             sideways, Tab goes back to the input, q or Esc quits
 *
 * A real Chakai program. The model is a plain struct holding the two widgets; update gives the
 * message to whichever widget has the focus; view renders each widget into its own region of a
 * local buffer and appends that string to Chakai's frame buffer (the input last, so the
 * terminal cursor ends up on its caret). The Irodori colour level comes from Chakai
 * (chakai_view_color_level). There are no terminal calls here: all I/O stays in Chakai.
 */
#include <chakai/chakai.h>
#include <ishidatami/input.h>
#include <ishidatami/viewport.h>
#include <irodori/irodori.h>

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PANE_X 2
#define PANE_W 50
#define INPUT_Y 2
#define NOTES_HEADER_Y 4
#define NOTES_Y 5
#define NOTES_H 10
#define NOTE_MAX_CHARS 40

typedef struct {
    IshidatamiInput input;
    IshidatamiViewport notes;
    char draft[256];   /* the input edits this buffer (40 characters of up to 4 bytes fit) */
    char log[4096];    /* the notes, one per line; the viewport borrows this string */
    size_t log_len;
    int count;
    char status[96];
} App;

static void app_init(void *model)
{
    App *app = (App *)model;

    ishidatami_input_init(&app->input, app->draft, sizeof app->draft);
    app->input.max_chars = NOTE_MAX_CHARS;
    app->input.placeholder = "type a note, Enter adds it";
    ishidatami_input_set_width(&app->input, PANE_W);
    app->log[0] = '\0';
    app->log_len = 0;
    app->count = 0;
    ishidatami_viewport_init(&app->notes, app->log);
    ishidatami_viewport_set_size(&app->notes, PANE_W, NOTES_H);
    app->notes.focused = false;
    snprintf(app->status, sizeof app->status, "Type a note and press Enter.");
}

static int is_key(const ChakaiMsg *msg, KuchiKey key, uint32_t codepoint, unsigned mods)
{
    return msg->type == CHAKAI_MSG_KEY && msg->key == key && msg->codepoint == codepoint &&
           msg->mods == mods;
}

static void add_note(App *app)
{
    size_t n = strlen(app->input.buf);

    if (n == 0) {
        snprintf(app->status, sizeof app->status, "Nothing to add.");
        return;
    }
    if (app->log_len + n + 1 >= sizeof app->log) {
        snprintf(app->status, sizeof app->status, "The notes are full.");
        return;
    }
    memcpy(app->log + app->log_len, app->input.buf, n);
    app->log_len += n;
    app->log[app->log_len++] = '\n';
    app->log[app->log_len] = '\0';
    app->count++;
    ishidatami_input_set_text(&app->input, "");
    ishidatami_viewport_set_text(&app->notes, app->log);
    ishidatami_viewport_scroll_to(&app->notes, INT_MAX, 0); /* follow the tail */
    snprintf(app->status, sizeof app->status, "Added note %d.", app->count);
}

static void app_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out_cmd)
{
    App *app = (App *)model;

    if (is_key(msg, KUCHI_KEY_CHAR, 'c', KUCHI_MOD_CTRL)) {
        chakai_cmd_quit(out_cmd); /* raw mode: Ctrl+C is just a key, so quit on it ourselves */
        return;
    }
    if (is_key(msg, KUCHI_KEY_TAB, 0, 0)) {
        app->input.focused = !app->input.focused;
        app->notes.focused = !app->input.focused;
        return;
    }
    if (app->input.focused) {
        switch (ishidatami_input_update(&app->input, msg)) {
        case ISHIDATAMI_INPUT_SUBMITTED:
            add_note(app);
            break;
        case ISHIDATAMI_INPUT_CANCELLED:
            chakai_cmd_quit(out_cmd);
            break;
        default:
            break;
        }
        return;
    }
    if (is_key(msg, KUCHI_KEY_ESC, 0, 0) || is_key(msg, KUCHI_KEY_CHAR, 'q', 0)) {
        chakai_cmd_quit(out_cmd);
        return;
    }
    (void)ishidatami_viewport_update(&app->notes, msg);
}

/* Render one widget with `fn` into a local buffer and append it to the frame. */
typedef int (*RegionFn)(const void *widget, int x, int y, int w, int h, irodori_color_level level,
                        char *dst, size_t dst_sz);

static int input_region(const void *widget, int x, int y, int w, int h, irodori_color_level level, char *dst,
                        size_t dst_sz)
{
    return ishidatami_input_view((const IshidatamiInput *)widget, x, y, w, h, level, dst, dst_sz);
}

static int notes_region(const void *widget, int x, int y, int w, int h, irodori_color_level level, char *dst,
                        size_t dst_sz)
{
    return ishidatami_viewport_view((const IshidatamiViewport *)widget, x, y, w, h, level, dst, dst_sz);
}

static void append_region(ChakaiView *out, RegionFn fn, const void *widget, int x, int y, int w, int h,
                          irodori_color_level level)
{
    char buf[8192];
    int n = fn(widget, x, y, w, h, level, buf, sizeof buf);

    if (n > 0) {
        chakai_view_append(out, buf, (size_t)n);
    }
}

static void put_line(ChakaiView *out, int row, int cols, const char *text)
{
    char line[160];

    if (row >= 0 && cols > 0) {
        snprintf(line, sizeof line, "\x1b[%d;1H%.*s\x1b[K", row + 1, cols < 150 ? cols : 150, text);
        chakai_view_puts(out, line);
    }
}

static void app_view(const void *model, ChakaiView *out)
{
    const App *app = (const App *)model;
    irodori_color_level level = chakai_view_color_level(out); /* NO_COLOR / TERM are handled upstream */
    char text[96];
    int cols = 0;
    int rows = 0;
    int w;
    int h;
    int last;

    chakai_view_size(out, &cols, &rows);
    chakai_view_puts(out, "\x1b[2J"); /* clear everything: regions only repaint their own cells */
    put_line(out, 0, cols, "Notes - Ishidatami demo");

    last = app->notes.top + app->notes.height < app->notes.lines ? app->notes.top + app->notes.height
                                                                 : app->notes.lines;
    snprintf(text, sizeof text, "%s Notes: %d-%d of %d  (left %d)", app->notes.focused ? ">" : " ",
             app->notes.lines > 0 ? app->notes.top + 1 : 0, last, app->notes.lines, app->notes.left);
    put_line(out, NOTES_HEADER_Y, cols, text);
    put_line(out, rows - 2, cols, app->status);
    put_line(out, rows - 1, cols,
             app->input.focused ? "Enter add, Tab notes, Esc quit"
                                : "Up/Down PgUp/PgDn Home/End scroll, Left/Right sideways, Tab input, q quit");

    w = cols - PANE_X < PANE_W ? cols - PANE_X : PANE_W;
    h = rows - NOTES_Y - 2 < NOTES_H ? rows - NOTES_Y - 2 : NOTES_H;
    if (w > 0 && h > 0) {
        append_region(out, notes_region, &app->notes, PANE_X, NOTES_Y, w, h, level);
    }
    if (w > 0 && rows > INPUT_Y) {
        append_region(out, input_region, &app->input, PANE_X, INPUT_Y, w, 1, level); /* last: caret */
    }
}

int main(void)
{
    static App app; /* ~4.5 KB: static keeps the stack small */
    ChakaiProgram prog = {&app, app_init, app_update, app_view, NULL};
    int rc;

    memset(&app, 0, sizeof app);
    rc = chakai_run(&prog, NULL);
    if (rc != CHAKAI_OK) {
        fprintf(stderr, "notes_screen: %s (is this an interactive terminal?)\n", chakai_strerror(rc));
        return 1;
    }
    printf("notes_screen: %d notes\n", app.count);
    return 0;
}
