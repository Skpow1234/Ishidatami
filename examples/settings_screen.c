/*
 * settings_screen - the Ishidatami M0 demo: pick an item in a list, then answer a confirm.
 *
 *   list     Up/Down (or j/k) move, Enter picks an item; q, Esc or Ctrl+C quit
 *   confirm  y / n, Left / Right / Tab then Enter; Esc cancels
 *
 * A real Chakai program. The model is a plain struct holding the two widgets; update gives
 * the message to whichever widget has the focus; view renders each widget into its own region
 * of a local buffer and appends that string to Chakai's frame buffer. There are no terminal
 * calls here: all I/O stays in Chakai (and Kuchi below it).
 */
#include <chakai/chakai.h>
#include <ishidatami/confirm.h>
#include <ishidatami/list.h>
#include <irodori/irodori.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LIST_X 2
#define LIST_Y 2
#define LIST_W 34

static const char *const k_items[] = {
    "Dark theme",
    "Compact layout",
    "Notifications",
    "Reset to defaults",
};
#define ITEM_COUNT ((int)(sizeof k_items / sizeof k_items[0]))

typedef struct {
    IshidatamiList list;
    IshidatamiConfirm confirm;
    int confirming;  /* 1 while the confirm has the focus */
    char prompt[96]; /* the confirm borrows this string */
    char status[96];
} App;

static void app_init(void *model)
{
    App *app = (App *)model;

    ishidatami_list_init(&app->list, k_items, ITEM_COUNT);
    ishidatami_list_set_height(&app->list, ITEM_COUNT);
    ishidatami_confirm_init(&app->confirm, "", false);
    app->confirming = 0;
    app->prompt[0] = '\0';
    snprintf(app->status, sizeof app->status, "Pick a setting.");
}

static int is_key(const ChakaiMsg *msg, KuchiKey key, uint32_t codepoint, unsigned mods)
{
    return msg->type == CHAKAI_MSG_KEY && msg->key == key && msg->codepoint == codepoint &&
           msg->mods == mods;
}

static void app_update(void *model, const ChakaiMsg *msg, ChakaiCmd *out_cmd)
{
    App *app = (App *)model;

    if (is_key(msg, KUCHI_KEY_CHAR, 'c', KUCHI_MOD_CTRL)) {
        chakai_cmd_quit(out_cmd); /* raw mode: Ctrl+C is just a key, so quit on it ourselves */
        return;
    }
    if (app->confirming) {
        IshidatamiConfirmEvent ev = ishidatami_confirm_update(&app->confirm, msg);

        if (ev == ISHIDATAMI_CONFIRM_EVENT_YES || ev == ISHIDATAMI_CONFIRM_EVENT_NO) {
            snprintf(app->status, sizeof app->status, "%s: %s",
                     ev == ISHIDATAMI_CONFIRM_EVENT_YES ? "Applied" : "Cancelled",
                     k_items[app->list.selected]);
            app->confirming = 0;
            app->list.focused = true;
        }
        return;
    }
    if (is_key(msg, KUCHI_KEY_ESC, 0, 0) || is_key(msg, KUCHI_KEY_CHAR, 'q', 0)) {
        chakai_cmd_quit(out_cmd);
        return;
    }
    if (ishidatami_list_update(&app->list, msg) == ISHIDATAMI_LIST_SELECTED) {
        snprintf(app->prompt, sizeof app->prompt, "Apply \"%s\"?", k_items[app->list.selected]);
        ishidatami_confirm_init(&app->confirm, app->prompt, false);
        app->list.focused = false;
        app->confirming = 1;
    }
}

/* Render one widget with `fn` into a local buffer and append it to the frame. */
typedef int (*RegionFn)(const void *widget, int x, int y, int w, int h, irodori_color_level level,
                        char *dst, size_t dst_sz);

static int list_region(const void *widget, int x, int y, int w, int h, irodori_color_level level, char *dst,
                       size_t dst_sz)
{
    return ishidatami_list_view((const IshidatamiList *)widget, x, y, w, h, level, dst, dst_sz);
}

static int confirm_region(const void *widget, int x, int y, int w, int h, irodori_color_level level,
                          char *dst, size_t dst_sz)
{
    return ishidatami_confirm_view((const IshidatamiConfirm *)widget, x, y, w, h, level, dst, dst_sz);
}

static void append_region(ChakaiView *out, RegionFn fn, const void *widget, int x, int y, int w, int h,
                          irodori_color_level level)
{
    char buf[4096];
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
    /* Chakai v0.1.0 does not hand the Kuchi colour level to view: 16 colours (attributes plus
     * ANSI indexed colours) work everywhere, and NO_COLOR switches styling off. */
    irodori_color_level level = getenv("NO_COLOR") != NULL ? IRODORI_COLOR_NONE : IRODORI_COLOR_16;
    int cols = 0;
    int rows = 0;
    int list_w;
    int list_h;

    chakai_view_size(out, &cols, &rows);
    chakai_view_puts(out, "\x1b[2J"); /* clear everything: regions only repaint their own cells */
    put_line(out, 0, cols, "Settings - Ishidatami demo");

    list_w = cols - LIST_X < LIST_W ? cols - LIST_X : LIST_W;
    list_h = rows - LIST_Y - 1 < ITEM_COUNT ? rows - LIST_Y - 1 : ITEM_COUNT;
    if (list_w > 0 && list_h > 0) {
        append_region(out, list_region, &app->list, LIST_X, LIST_Y, list_w, list_h, level);
        if (app->confirming && rows >= LIST_Y + ITEM_COUNT + 4) {
            append_region(out, confirm_region, &app->confirm, LIST_X, LIST_Y + ITEM_COUNT + 1, list_w, 2,
                          level);
        }
    }
    put_line(out, rows - 2, cols, app->status);
    put_line(out, rows - 1, cols,
             app->confirming ? "y yes, n no, Left/Right/Tab choose, Enter answer, Esc cancel"
                             : "Up/Down move, Enter pick, q quit");
}

int main(void)
{
    App app;
    ChakaiProgram prog = {&app, app_init, app_update, app_view, NULL};
    int rc;

    memset(&app, 0, sizeof app);
    rc = chakai_run(&prog, NULL);
    if (rc != CHAKAI_OK) {
        fprintf(stderr, "settings_screen: %s (is this an interactive terminal?)\n", chakai_strerror(rc));
        return 1;
    }
    printf("settings_screen: %s\n", app.status);
    return 0;
}
