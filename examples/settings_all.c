/*
 * settings_all - the Ishidatami M2 demo: a settings screen that uses all five widgets (list, input,
 * viewport, progress + spinner, confirm) with ZERO raw terminal control strings in this file.
 *
 *   list      Up/Down (or j/k) move, Enter picks: "Edit profile name" focuses the input,
 *             "Read release notes" focuses the viewport, "Apply settings" asks for a confirmation;
 *             q, Esc or Ctrl+C quit
 *   input     type a name (UTF-8 is fine), Enter saves it, Esc cancels
 *   viewport  Up/Down, PageUp/PageDown, Home/End scroll; Esc, q or Tab go back to the list
 *   confirm   y / n, Left / Right / Tab then Enter; Esc cancels. "Yes" starts applying: a spinner
 *             animates on Chakai ticks while a progress bar advances on another tick id.
 *
 * Exit criterion of milestone M2: no cursor addressing, clearing or colour strings appear in the
 * app. Everything on screen comes from the widgets: even the title, the labels, the status and the
 * hint lines are one-row viewports, and the screen is cleared each frame by painting blank
 * viewports. (tests/check_no_raw_vt.cmake enforces this on this very file.) All terminal I/O stays
 * in Chakai and Kuchi; the only direct output is the closing summary line on the normal screen.
 *
 * A real Chakai program. The model is a plain struct holding the widgets; update gives each message
 * to the widget that has the focus (ticks go to the spinner first); view renders every widget into
 * its own region of a local buffer and appends that string to Chakai's frame (the input last, so
 * the terminal cursor ends up on its caret).
 */
#include <chakai/chakai.h>
#include <ishidatami/confirm.h>
#include <ishidatami/input.h>
#include <ishidatami/list.h>
#include <ishidatami/progress.h>
#include <ishidatami/spinner.h>
#include <ishidatami/viewport.h>
#include <irodori/irodori.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PANE_X 2
#define PANE_W 56
#define TITLE_Y 0
#define LIST_HEADER_Y 2
#define LIST_Y 3
#define NAME_Y 7
#define NAME_LABEL_W 6
#define NOTES_HEADER_Y 9
#define NOTES_Y 10
#define NOTES_H 4
#define PROGRESS_Y 15
#define SPINNER_Y 16
#define CONFIRM_Y 18
#define BG_MAX_COLS 300 /* the blank background is painted over at most this many columns / rows */
#define BG_MAX_ROWS 100

#define TICK_SPINNER 1  /* the spinner owns this Chakai tick id */
#define TICK_WORK 2     /* the app's own "work" step: advances the progress bar */
#define WORK_MS 150
#define WORK_STEPS 10

static const char *const k_items[] = {
    "Edit profile name",
    "Read release notes",
    "Apply settings",
};
#define ITEM_COUNT ((int)(sizeof k_items / sizeof k_items[0]))

static const char k_notes[] =
    "Release notes\n"
    "-------------\n"
    "0.3.0  progress bar and spinner\n"
    "0.2.1  Irodori v0.2.0: cluster-aware cuts\n"
    "0.2.0  input and viewport\n"
    "0.1.0  list and confirm\n"
    "\n"
    "The spinner advances on Chakai ticks.\n"
    "The progress bar is set by the app.\n"
    "Nothing here writes terminal control\n"
    "strings: the widgets do all of it.\n";

typedef enum { FOCUS_LIST, FOCUS_NAME, FOCUS_NOTES, FOCUS_CONFIRM } Focus;

typedef struct {
    IshidatamiList list;
    IshidatamiInput name_input;
    IshidatamiViewport notes;
    IshidatamiProgress progress;
    IshidatamiSpinner spinner;
    IshidatamiConfirm confirm;
    Focus focus;
    int applying; /* 1 from "Yes" until the last step */
    int applied;  /* completed runs */
    char name[96];     /* the saved profile name */
    char name_buf[96]; /* the input edits this buffer */
    char prompt[160];  /* the confirm borrows this string */
    char status[160];
} App;

static void set_status(App *app, const char *text)
{
    snprintf(app->status, sizeof app->status, "%s", text);
}

static void set_focus(App *app, Focus focus)
{
    app->focus = focus;
    app->list.focused = focus == FOCUS_LIST;
    app->name_input.focused = focus == FOCUS_NAME;
    app->notes.focused = focus == FOCUS_NOTES;
    app->confirm.focused = focus == FOCUS_CONFIRM;
}

static void app_init(void *model)
{
    App *app = (App *)model;

    ishidatami_list_init(&app->list, k_items, ITEM_COUNT);
    ishidatami_list_set_height(&app->list, ITEM_COUNT);

    ishidatami_input_init(&app->name_input, app->name_buf, sizeof app->name_buf);
    app->name_input.max_chars = 24;
    app->name_input.placeholder = "your name";
    ishidatami_input_set_width(&app->name_input, PANE_W - NAME_LABEL_W);

    ishidatami_viewport_init(&app->notes, k_notes);
    ishidatami_viewport_set_size(&app->notes, PANE_W, NOTES_H);

    ishidatami_progress_init(&app->progress, WORK_STEPS);
    app->progress.label = "Progress";
    app->progress.label_width = 9;
    app->progress.show_percent = true;

    ishidatami_spinner_init(&app->spinner, TICK_SPINNER, ISHIDATAMI_SPINNER_DEFAULT_INTERVAL_MS);
    app->spinner.label = "Idle";

    ishidatami_confirm_init(&app->confirm, "", false);

    snprintf(app->name, sizeof app->name, "Guest");
    app->name_buf[0] = '\0';
    app->prompt[0] = '\0';
    app->applying = 0;
    app->applied = 0;
    set_status(app, "Pick a setting.");
    set_focus(app, FOCUS_LIST);
}

static int is_key(const ChakaiMsg *msg, KuchiKey key, uint32_t codepoint, unsigned mods)
{
    return msg->type == CHAKAI_MSG_KEY && msg->key == key && msg->codepoint == codepoint &&
           msg->mods == mods;
}

/* "Yes" on the confirm: start the spinner (its first tick) and the work steps (their own tick id). */
static void start_applying(App *app, ChakaiCmd *out_cmd)
{
    ChakaiCmd cmds[2];

    memset(cmds, 0, sizeof cmds);
    ishidatami_progress_set_value(&app->progress, 0);
    ishidatami_spinner_start(&app->spinner, &cmds[0]);
    chakai_cmd_tick(&cmds[1], TICK_WORK, WORK_MS);
    chakai_cmd_batch(out_cmd, cmds, 2);
    app->spinner.label = "Applying settings...";
    app->spinner.idle = NULL;
    app->applying = 1;
    snprintf(app->status, sizeof app->status, "Applying settings for %s...", app->name);
}

static void finish_applying(App *app, ChakaiCmd *out_cmd)
{
    ishidatami_spinner_stop(&app->spinner, out_cmd); /* a stopped spinner asks for no more ticks */
    app->spinner.label = "Done";
    app->spinner.idle = "+";
    app->applying = 0;
    app->applied++;
    snprintf(app->status, sizeof app->status, "Applied settings for %s.", app->name);
}

static void handle_tick(App *app, const ChakaiMsg *msg, ChakaiCmd *out_cmd)
{
    if (ishidatami_spinner_update(&app->spinner, msg) == ISHIDATAMI_SPINNER_EVENT_ADVANCED) {
        ishidatami_spinner_tick_cmd(&app->spinner, out_cmd); /* ticks fire once: ask for the next */
        return;
    }
    if (msg->id == TICK_WORK && app->applying) {
        ishidatami_progress_set_value(&app->progress, app->progress.value + 1);
        if (app->progress.value >= app->progress.total) {
            finish_applying(app, out_cmd);
        } else {
            chakai_cmd_tick(out_cmd, TICK_WORK, WORK_MS);
        }
    }
}

static void pick_item(App *app)
{
    switch (app->list.selected) {
    case 0:
        ishidatami_input_set_text(&app->name_input, app->name);
        set_focus(app, FOCUS_NAME);
        set_status(app, "Editing the profile name.");
        break;
    case 1:
        set_focus(app, FOCUS_NOTES);
        set_status(app, "Reading the release notes.");
        break;
    default:
        if (app->applying) {
            set_status(app, "Already applying.");
            break;
        }
        snprintf(app->prompt, sizeof app->prompt, "Apply settings for %s?", app->name);
        ishidatami_confirm_init(&app->confirm, app->prompt, false);
        set_focus(app, FOCUS_CONFIRM);
        break;
    }
}

static void app_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out_cmd)
{
    App *app = (App *)model;

    if (is_key(msg, KUCHI_KEY_CHAR, 'c', KUCHI_MOD_CTRL)) {
        chakai_cmd_quit(out_cmd); /* raw mode: Ctrl+C is just a key, so quit on it ourselves */
        return;
    }
    if (msg->type == CHAKAI_MSG_TICK) {
        handle_tick(app, msg, out_cmd);
        return;
    }
    switch (app->focus) {
    case FOCUS_CONFIRM: {
        IshidatamiConfirmEvent ev = ishidatami_confirm_update(&app->confirm, msg);

        if (ev == ISHIDATAMI_CONFIRM_EVENT_YES) {
            start_applying(app, out_cmd);
            set_focus(app, FOCUS_LIST);
        } else if (ev == ISHIDATAMI_CONFIRM_EVENT_NO) {
            set_status(app, "Cancelled.");
            set_focus(app, FOCUS_LIST);
        }
        return;
    }
    case FOCUS_NAME:
        switch (ishidatami_input_update(&app->name_input, msg)) {
        case ISHIDATAMI_INPUT_SUBMITTED:
            if (app->name_buf[0] != '\0') {
                snprintf(app->name, sizeof app->name, "%s", app->name_buf);
            }
            snprintf(app->status, sizeof app->status, "Profile name: %s", app->name);
            set_focus(app, FOCUS_LIST);
            break;
        case ISHIDATAMI_INPUT_CANCELLED:
            set_status(app, "Edit cancelled.");
            set_focus(app, FOCUS_LIST);
            break;
        default:
            break;
        }
        return;
    case FOCUS_NOTES:
        if (is_key(msg, KUCHI_KEY_ESC, 0, 0) || is_key(msg, KUCHI_KEY_TAB, 0, 0) ||
            is_key(msg, KUCHI_KEY_CHAR, 'q', 0)) {
            set_status(app, "Pick a setting.");
            set_focus(app, FOCUS_LIST);
            return;
        }
        (void)ishidatami_viewport_update(&app->notes, msg);
        return;
    case FOCUS_LIST:
    default:
        break;
    }
    if (is_key(msg, KUCHI_KEY_ESC, 0, 0) || is_key(msg, KUCHI_KEY_CHAR, 'q', 0)) {
        chakai_cmd_quit(out_cmd);
        return;
    }
    if (ishidatami_list_update(&app->list, msg) == ISHIDATAMI_LIST_SELECTED) {
        pick_item(app);
    }
}

/* ---- view: every pixel comes from a widget ------------------------------------------------ */

/* Render one widget with `fn` into a local buffer and append it to the frame. */
typedef int (*RegionFn)(const void *widget, int x, int y, int w, int h, irodori_color_level level,
                        char *dst, size_t dst_sz);

static int list_region(const void *widget, int x, int y, int w, int h, irodori_color_level level, char *dst,
                       size_t dst_sz)
{
    return ishidatami_list_view((const IshidatamiList *)widget, x, y, w, h, level, dst, dst_sz);
}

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

static int progress_region(const void *widget, int x, int y, int w, int h, irodori_color_level level,
                           char *dst, size_t dst_sz)
{
    return ishidatami_progress_view((const IshidatamiProgress *)widget, x, y, w, h, level, dst, dst_sz);
}

static int spinner_region(const void *widget, int x, int y, int w, int h, irodori_color_level level,
                          char *dst, size_t dst_sz)
{
    return ishidatami_spinner_view((const IshidatamiSpinner *)widget, x, y, w, h, level, dst, dst_sz);
}

static int confirm_region(const void *widget, int x, int y, int w, int h, irodori_color_level level,
                          char *dst, size_t dst_sz)
{
    return ishidatami_confirm_view((const IshidatamiConfirm *)widget, x, y, w, h, level, dst, dst_sz);
}

static void append_region(ChakaiView *out, RegionFn fn, const void *widget, int x, int y, int w, int h,
                          irodori_color_level level)
{
    char buf[8192];

    if (w > 0 && h > 0) {
        int n = fn(widget, x, y, w, h, level, buf, sizeof buf);

        if (n > 0) {
            chakai_view_append(out, buf, (size_t)n);
        }
    }
}

/* Static text is a one-row viewport over `text` (sanitized and clipped like any other widget text). */
static void draw_text(ChakaiView *out, irodori_color_level level, int x, int y, int w, const char *text,
                      IrodoriStyle style)
{
    IshidatamiViewport v;

    if (ishidatami_viewport_init(&v, text) == ISHIDATAMI_OK) {
        v.text_style = style;
        v.focused = false;
        append_region(out, notes_region, &v, x, y, w, 1, level);
    }
}

/* Rows of a region that fits above the status and hint lines (the last two rows). */
static int rows_for(int rows, int y, int want)
{
    int room = rows - 2 - y;

    return room < want ? room : want;
}

static void app_view(const void *model, ChakaiView *out)
{
    const App *app = (const App *)model;
    /* Chakai maps the terminal's capability level (NO_COLOR, TERM, COLORTERM) to Irodori's. */
    const irodori_color_level level = chakai_view_color_level(out);
    const IrodoriStyle plain = irodori_style_plain();
    const IrodoriStyle bold = irodori_style_with_attrs(plain, IRODORI_ATTR_BOLD);
    const IrodoriStyle dim = irodori_style_with_attrs(plain, IRODORI_ATTR_DIM);
    const char *hint;
    int cols = 0;
    int rows = 0;
    int w;
    int r;

    chakai_view_size(out, &cols, &rows);
    /* Clear the screen by painting it: blank rows are viewports over the empty text. */
    for (r = 0; r < rows && r < BG_MAX_ROWS; r++) {
        draw_text(out, level, 0, r, cols < BG_MAX_COLS ? cols : BG_MAX_COLS, "", plain);
    }
    w = cols - PANE_X < PANE_W ? cols - PANE_X : PANE_W;
    if (w < 1) {
        return;
    }
    draw_text(out, level, PANE_X, TITLE_Y, w, "Settings - all five widgets (Ishidatami demo)", bold);
    draw_text(out, level, PANE_X, LIST_HEADER_Y, w, "Settings", bold);
    append_region(out, list_region, &app->list, PANE_X, LIST_Y, w, rows_for(rows, LIST_Y, ITEM_COUNT), level);
    draw_text(out, level, PANE_X, NAME_Y, NAME_LABEL_W, "Name:", plain);
    draw_text(out, level, PANE_X, NOTES_HEADER_Y, w, app->notes.focused ? "> Release notes" : "  Release notes",
              bold);
    append_region(out, notes_region, &app->notes, PANE_X, NOTES_Y, w, rows_for(rows, NOTES_Y, NOTES_H), level);
    append_region(out, progress_region, &app->progress, PANE_X, PROGRESS_Y, w, rows_for(rows, PROGRESS_Y, 1),
                  level);
    append_region(out, spinner_region, &app->spinner, PANE_X, SPINNER_Y, w, rows_for(rows, SPINNER_Y, 1), level);
    if (app->focus == FOCUS_CONFIRM) {
        append_region(out, confirm_region, &app->confirm, PANE_X, CONFIRM_Y, w, rows_for(rows, CONFIRM_Y, 2),
                      level);
    }
    switch (app->focus) {
    case FOCUS_NAME:
        hint = "Type a name, Enter save, Esc cancel";
        break;
    case FOCUS_NOTES:
        hint = "Up/Down PgUp/PgDn Home/End scroll, Esc back";
        break;
    case FOCUS_CONFIRM:
        hint = "y yes, n no, Left/Right/Tab choose, Enter answer, Esc cancel";
        break;
    case FOCUS_LIST:
    default:
        hint = "Up/Down move, Enter pick, q quit";
        break;
    }
    if (rows >= 2) {
        draw_text(out, level, PANE_X, rows - 2, w, app->status, plain);
        draw_text(out, level, PANE_X, rows - 1, w, hint, dim);
    }
    /* the input goes last: when focused it parks the terminal cursor on its caret */
    append_region(out, input_region, &app->name_input, PANE_X + NAME_LABEL_W, NAME_Y, w - NAME_LABEL_W > 0 ? w - NAME_LABEL_W : 0,
                  rows_for(rows, NAME_Y, 1), level);
}

int main(void)
{
    static App app; /* a few KB: static keeps the stack small */
    ChakaiProgram prog = {&app, app_init, app_update, app_view, NULL};
    int rc;

    memset(&app, 0, sizeof app);
    rc = chakai_run(&prog, NULL);
    if (rc != CHAKAI_OK) {
        fprintf(stderr, "settings_all: %s (is this an interactive terminal?)\n", chakai_strerror(rc));
        return 1;
    }
    printf("settings_all: %s\n", app.status);
    return 0;
}
