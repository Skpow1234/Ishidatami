/*
 * Composition: all five widgets (list, input, viewport, progress + spinner, confirm) side by side in
 * one screen, the way an app uses them. Checks focus gating, tick routing, focus handoff, that every
 * view stays inside its rectangle and that the sizes agree, driven by chakai_fake.
 */
#include <ishidatami/confirm.h>
#include <ishidatami/input.h>
#include <ishidatami/list.h>
#include <ishidatami/progress.h>
#include <ishidatami/spinner.h>
#include <ishidatami/viewport.h>

#include "ishidatami_test.h"
#include "view_check.h"

#define W_LIST 1
#define W_INPUT 2
#define W_NOTES 4
#define W_PROGRESS 8
#define W_SPINNER 16
#define W_CONFIRM 32

#define SPINNER_TICK 1

typedef enum { F_LIST, F_INPUT, F_NOTES, F_CONFIRM } Focus;

typedef struct {
    IshidatamiList list;
    IshidatamiInput input;
    char buf[64];
    IshidatamiViewport notes;
    IshidatamiProgress progress;
    IshidatamiSpinner spinner;
    IshidatamiConfirm confirm;
} Screen;

static const char *const k_items[] = {"Edit name", "Read notes", "Apply"};
static const char k_text[] = "one\ntwo\nthree\nfour\nfive\nsix\n";

static void set_focus(Screen *s, Focus f)
{
    s->list.focused = f == F_LIST;
    s->input.focused = f == F_INPUT;
    s->notes.focused = f == F_NOTES;
    s->confirm.focused = f == F_CONFIRM;
}

static void screen_init(Screen *s)
{
    memset(s, 0, sizeof *s);
    ishidatami_list_init(&s->list, k_items, 3);
    ishidatami_list_set_height(&s->list, 3);
    ishidatami_input_init(&s->input, s->buf, sizeof s->buf);
    ishidatami_input_set_width(&s->input, 20);
    ishidatami_viewport_init(&s->notes, k_text);
    ishidatami_viewport_set_size(&s->notes, 20, 3);
    ishidatami_progress_init(&s->progress, 10);
    s->progress.label = "Progress";
    s->progress.show_percent = true;
    ishidatami_spinner_init(&s->spinner, SPINNER_TICK, 80);
    s->spinner.label = "Working";
    ishidatami_confirm_init(&s->confirm, "Apply?", false);
    set_focus(s, F_LIST);
}

/* The app's router, naive on purpose: EVERY message goes to EVERY widget. Returns a bit mask of the
 * widgets whose state changed, so a test can state exactly who reacted. */
static int route(void *widget, const ChakaiMsg *msg)
{
    Screen *s = (Screen *)widget;
    Screen before = *s;
    char before_buf[64];
    int mask = 0;

    memcpy(before_buf, s->buf, sizeof before_buf);
    ishidatami_list_update(&s->list, msg);
    ishidatami_input_update(&s->input, msg);
    ishidatami_viewport_update(&s->notes, msg);
    ishidatami_spinner_update(&s->spinner, msg);
    ishidatami_confirm_update(&s->confirm, msg);
    mask |= memcmp(&before.list, &s->list, sizeof s->list) != 0 ? W_LIST : 0;
    mask |= (memcmp(&before.input, &s->input, sizeof s->input) != 0 ||
             memcmp(before_buf, s->buf, sizeof before_buf) != 0) ? W_INPUT : 0;
    mask |= memcmp(&before.notes, &s->notes, sizeof s->notes) != 0 ? W_NOTES : 0;
    mask |= memcmp(&before.progress, &s->progress, sizeof s->progress) != 0 ? W_PROGRESS : 0;
    mask |= memcmp(&before.spinner, &s->spinner, sizeof s->spinner) != 0 ? W_SPINNER : 0;
    mask |= memcmp(&before.confirm, &s->confirm, sizeof s->confirm) != 0 ? W_CONFIRM : 0;
    return mask;
}

static int feed_one(Screen *s, const char *token)
{
    CfDriver d;

    cf_driver_init(&d, route, s);
    IT_CHECK_EQ(cf_script(&d, token), 1);
    return d.last;
}

TEST(a_key_changes_only_the_focused_widget)
{
    Screen s;

    screen_init(&s);
    IT_CHECK_EQ(feed_one(&s, "down"), W_LIST);
    set_focus(&s, F_INPUT);
    IT_CHECK_EQ(feed_one(&s, "x"), W_INPUT);
    IT_CHECK_STR(s.buf, "x");
    set_focus(&s, F_NOTES);
    IT_CHECK_EQ(feed_one(&s, "down"), W_NOTES);
    IT_CHECK_EQ(s.notes.top, 1);
    set_focus(&s, F_CONFIRM);
    IT_CHECK_EQ(feed_one(&s, "tab"), W_CONFIRM);
    IT_CHECK(s.confirm.choice_yes);
    IT_CHECK_EQ(s.list.cursor, 1); /* none of the others moved */
    IT_CHECK_EQ(s.input.buf[1], '\0');
}

TEST(with_nothing_focused_no_key_changes_anything)
{
    Screen s;
    static const char *const keys[] = {"down", "up", "enter", "esc", "tab", "x", "y", "n", "left", "end", "pgdn", "del"};
    size_t i;

    screen_init(&s);
    set_focus(&s, (Focus)99); /* every focused flag false */
    for (i = 0; i < sizeof keys / sizeof keys[0]; i++) {
        IT_CHECK_EQ(feed_one(&s, keys[i]), 0);
    }
}

TEST(a_tick_reaches_only_the_spinner_and_only_with_its_id)
{
    Screen s;

    screen_init(&s);
    ishidatami_spinner_start(&s.spinner, NULL);
    IT_CHECK_EQ(feed_one(&s, "tick:1"), W_SPINNER);
    IT_CHECK_EQ(s.spinner.frame, 1);
    IT_CHECK_EQ(feed_one(&s, "tick:2"), 0); /* the app's own tick id: nobody here owns it */
    IT_CHECK_EQ(feed_one(&s, "tick:0"), 0);
    IT_CHECK_EQ(s.spinner.frame, 1);
    set_focus(&s, F_INPUT);
    IT_CHECK_EQ(feed_one(&s, "tick:1"), W_SPINNER); /* focus does not matter to a tick */
    IT_CHECK_EQ(s.buf[0], '\0');
}

TEST(keys_never_advance_the_spinner_and_resize_changes_nothing)
{
    Screen s;
    static const char *const msgs[] = {"resize:100x40", "resize:1x1", "f5", "ctrl+c", "alt+x"};
    size_t i;

    screen_init(&s);
    set_focus(&s, F_CONFIRM);
    ishidatami_spinner_start(&s.spinner, NULL);
    for (i = 0; i < sizeof msgs / sizeof msgs[0]; i++) {
        IT_CHECK_EQ(feed_one(&s, msgs[i]) & W_SPINNER, 0);
    }
    IT_CHECK_EQ(feed_one(&s, "resize:80x24"), 0);
    IT_CHECK_EQ(s.spinner.frame, 0);
}

TEST(focus_handoff_list_to_confirm_and_back_through_a_scripted_session)
{
    Screen s;
    CfDriver d;

    screen_init(&s);
    cf_driver_init(&d, route, &s);
    IT_CHECK_EQ(cf_script(&d, "down down enter"), 3); /* "Apply" is selected */
    IT_CHECK_EQ(s.list.selected, 2);
    set_focus(&s, F_CONFIRM); /* the app hands the focus over */
    IT_CHECK_EQ(cf_script(&d, "down"), 1); /* the list is blurred now: the cursor stays */
    IT_CHECK_EQ(d.last, 0);
    IT_CHECK_EQ(s.list.cursor, 2);
    IT_CHECK_EQ(cf_script(&d, "y"), 1);
    IT_CHECK_EQ(s.confirm.result, ISHIDATAMI_CONFIRM_YES);
    set_focus(&s, F_LIST); /* ... and gets it back */
    IT_CHECK_EQ(cf_script(&d, "up"), 1);
    IT_CHECK_EQ(d.last, W_LIST);
    IT_CHECK_EQ(s.list.cursor, 1);
    set_focus(&s, F_CONFIRM);
    IT_CHECK_EQ(cf_script(&d, "n"), 1); /* an answered confirm is deaf even when focused again */
    IT_CHECK_EQ(d.last, 0);
    IT_CHECK_EQ(s.confirm.result, ISHIDATAMI_CONFIRM_YES);
    ishidatami_confirm_reset(&s.confirm);
    IT_CHECK_EQ(cf_script(&d, "n"), 1);
    IT_CHECK_EQ(d.last, W_CONFIRM);
    IT_CHECK_EQ(s.confirm.result, ISHIDATAMI_CONFIRM_NO);
}

/* ---- one screen, six rectangles -------------------------------------------------------------- */

typedef struct {
    int x, y, w, h;
} Rect;

static const Rect k_list = {2, 1, 20, 3};
static const Rect k_input = {2, 5, 20, 1};
static const Rect k_notes = {2, 7, 20, 3};
static const Rect k_progress = {2, 11, 30, 1};
static const Rect k_spinner = {2, 12, 20, 1};
static const Rect k_confirm = {2, 14, 30, 2};

static int render_all(const Screen *s, irodori_color_level lv, char out[6][1024], int n[6])
{
    n[0] = ishidatami_list_view(&s->list, k_list.x, k_list.y, k_list.w, k_list.h, lv, out[0], 1024);
    n[1] = ishidatami_input_view(&s->input, k_input.x, k_input.y, k_input.w, k_input.h, lv, out[1], 1024);
    n[2] = ishidatami_viewport_view(&s->notes, k_notes.x, k_notes.y, k_notes.w, k_notes.h, lv, out[2], 1024);
    n[3] = ishidatami_progress_view(&s->progress, k_progress.x, k_progress.y, k_progress.w, k_progress.h, lv,
                                    out[3], 1024);
    n[4] = ishidatami_spinner_view(&s->spinner, k_spinner.x, k_spinner.y, k_spinner.w, k_spinner.h, lv, out[4],
                                   1024);
    n[5] = ishidatami_confirm_view(&s->confirm, k_confirm.x, k_confirm.y, k_confirm.w, k_confirm.h, lv, out[5],
                                   1024);
    return n[0] > 0 && n[1] > 0 && n[2] > 0 && n[3] > 0 && n[4] > 0 && n[5] > 0;
}

static void check_inside(const char *out, Rect r)
{
    VcRow rows[VC_MAX_ROWS] = {0};
    int n = vc_parse(out, rows, VC_MAX_ROWS);
    int i;

    IT_CHECK(n >= r.h);
    for (i = 0; i < n; i++) {
        IT_CHECK(rows[i].row >= r.y + 1 && rows[i].row <= r.y + r.h); /* 1-based on the wire */
        IT_CHECK(rows[i].col >= r.x + 1 && rows[i].col <= r.x + r.w);
        if (rows[i].len > 0) {
            IT_CHECK_EQ(rows[i].col, r.x + 1);
            IT_CHECK_EQ(vc_cols(&rows[i]), r.w);
        }
    }
}

TEST(every_widget_draws_only_inside_its_own_rectangle)
{
    static char out[6][1024];
    int n[6];
    Screen s;
    int f;

    for (f = 0; f < 4; f++) { /* whoever has the focus, the picture stays inside the rectangles */
        screen_init(&s);
        set_focus(&s, (Focus)f);
        ishidatami_input_set_text(&s.input, "Ana");
        ishidatami_progress_set_value(&s.progress, 4);
        ishidatami_spinner_start(&s.spinner, NULL);
        IT_CHECK(render_all(&s, IRODORI_COLOR_TRUE, out, n));
        check_inside(out[0], k_list);
        check_inside(out[1], k_input);
        check_inside(out[2], k_notes);
        check_inside(out[3], k_progress);
        check_inside(out[4], k_spinner);
        check_inside(out[5], k_confirm);
    }
}

TEST(rectangles_do_not_share_rows_so_widgets_cannot_overwrite_each_other)
{
    static char out[6][1024];
    int n[6];
    Screen s;
    int claimed[40];
    int i;
    int j;

    screen_init(&s);
    set_focus(&s, F_INPUT);
    ishidatami_spinner_start(&s.spinner, NULL);
    IT_CHECK(render_all(&s, IRODORI_COLOR_NONE, out, n));
    memset(claimed, 0, sizeof claimed);
    for (i = 0; i < 6; i++) {
        VcRow rows[VC_MAX_ROWS] = {0};
        int count = vc_parse(out[i], rows, VC_MAX_ROWS);

        IT_CHECK(count > 0);
        for (j = 0; j < count; j++) {
            if (rows[j].len == 0) {
                continue; /* the input's trailing caret move */
            }
            IT_CHECK(rows[j].row >= 1 && rows[j].row < 40);
            IT_CHECK_EQ(claimed[rows[j].row], 0);
            claimed[rows[j].row] = i + 1;
        }
    }
}

TEST(sizes_agree_with_the_size_query_at_every_small_region)
{
    Screen s;
    char out[2048];
    int w;
    int h;

    screen_init(&s);
    ishidatami_input_set_text(&s.input, "text");
    ishidatami_progress_set_value(&s.progress, 7);
    ishidatami_spinner_start(&s.spinner, NULL);
    for (w = 0; w <= 12; w++) {
        for (h = 0; h <= 3; h++) {
            int need[6];
            int got[6];
            int i;

            need[0] = ishidatami_list_view(&s.list, 0, 0, w, h, IRODORI_COLOR_16, NULL, 0);
            got[0] = ishidatami_list_view(&s.list, 0, 0, w, h, IRODORI_COLOR_16, out, sizeof out);
            need[1] = ishidatami_input_view(&s.input, 0, 0, w, h, IRODORI_COLOR_16, NULL, 0);
            got[1] = ishidatami_input_view(&s.input, 0, 0, w, h, IRODORI_COLOR_16, out, sizeof out);
            need[2] = ishidatami_viewport_view(&s.notes, 0, 0, w, h, IRODORI_COLOR_16, NULL, 0);
            got[2] = ishidatami_viewport_view(&s.notes, 0, 0, w, h, IRODORI_COLOR_16, out, sizeof out);
            need[3] = ishidatami_progress_view(&s.progress, 0, 0, w, h, IRODORI_COLOR_16, NULL, 0);
            got[3] = ishidatami_progress_view(&s.progress, 0, 0, w, h, IRODORI_COLOR_16, out, sizeof out);
            need[4] = ishidatami_spinner_view(&s.spinner, 0, 0, w, h, IRODORI_COLOR_16, NULL, 0);
            got[4] = ishidatami_spinner_view(&s.spinner, 0, 0, w, h, IRODORI_COLOR_16, out, sizeof out);
            need[5] = ishidatami_confirm_view(&s.confirm, 0, 0, w, h, IRODORI_COLOR_16, NULL, 0);
            got[5] = ishidatami_confirm_view(&s.confirm, 0, 0, w, h, IRODORI_COLOR_16, out, sizeof out);
            for (i = 0; i < 6; i++) {
                IT_CHECK_EQ(got[i], need[i]);
                IT_CHECK(need[i] >= 0);
                if (w == 0 || h == 0) {
                    IT_CHECK_EQ(need[i], 0); /* an empty region writes nothing, for all six */
                }
            }
        }
    }
}

TEST(rendering_is_pure_it_never_changes_any_widget)
{
    static char a[6][1024];
    static char b[6][1024];
    int na[6];
    int nb[6];
    Screen s;
    Screen copy;
    char buf_copy[64];
    int i;

    screen_init(&s);
    set_focus(&s, F_INPUT);
    ishidatami_input_set_text(&s.input, "pure");
    ishidatami_spinner_start(&s.spinner, NULL);
    copy = s;
    memcpy(buf_copy, s.buf, sizeof buf_copy);
    IT_CHECK(render_all(&s, IRODORI_COLOR_256, a, na));
    IT_CHECK(render_all(&s, IRODORI_COLOR_256, b, nb));
    IT_CHECK(memcmp(&copy, &s, sizeof s) == 0);
    IT_CHECK(memcmp(buf_copy, s.buf, sizeof buf_copy) == 0);
    for (i = 0; i < 6; i++) {
        IT_CHECK_EQ(na[i], nb[i]);
        IT_CHECK_STR(a[i], b[i]);
    }
}

/* ---- the settings flow: confirm -> spinner + progress on ticks ------------------------------- */

#define WORK_TICK 2

typedef struct {
    int spinner_ticks_asked;
    int work_ticks_asked;
    int cancels;
} Asked;

static void count_cmd(Asked *a, const ChakaiCmd *cmd)
{
    int i;

    if (cmd->type == CHAKAI_CMD_TICK) {
        a->spinner_ticks_asked += cmd->tick.id == SPINNER_TICK;
        a->work_ticks_asked += cmd->tick.id == WORK_TICK;
    } else if (cmd->type == CHAKAI_CMD_TICK_CANCEL) {
        a->cancels++;
    } else if (cmd->type == CHAKAI_CMD_BATCH) {
        for (i = 0; i < cmd->batch.count; i++) {
            a->spinner_ticks_asked += cmd->batch.items[i].type == CHAKAI_CMD_TICK && cmd->batch.items[i].id == SPINNER_TICK;
            a->work_ticks_asked += cmd->batch.items[i].type == CHAKAI_CMD_TICK && cmd->batch.items[i].id == WORK_TICK;
            a->cancels += cmd->batch.items[i].type == CHAKAI_CMD_TICK_CANCEL;
        }
    }
}

TEST(applying_runs_the_spinner_and_progress_on_two_tick_ids_and_ends_quietly)
{
    Screen s;
    Asked asked;
    ChakaiCmd cmds[2];
    ChakaiCmd cmd;
    int step;
    int spinner_msgs = 0;

    memset(&asked, 0, sizeof asked);
    screen_init(&s);
    /* "Yes": spinner first tick + the app's work tick, as one batch */
    ishidatami_spinner_start(&s.spinner, &cmds[0]);
    chakai_cmd_tick(&cmds[1], WORK_TICK, 150);
    IT_CHECK_EQ(chakai_cmd_batch(&cmd, cmds, 2), 0);
    count_cmd(&asked, &cmd);
    IT_CHECK_EQ(asked.spinner_ticks_asked, 1);
    IT_CHECK_EQ(asked.work_ticks_asked, 1);

    for (step = 1; step <= 10; step++) { /* ticks arrive in turns; the work tick ends the run */
        ChakaiMsg msg = cf_tick(SPINNER_TICK);

        if (ishidatami_spinner_update(&s.spinner, &msg) == ISHIDATAMI_SPINNER_EVENT_ADVANCED) {
            spinner_msgs++;
            ishidatami_spinner_tick_cmd(&s.spinner, &cmd);
            count_cmd(&asked, &cmd);
        }
        msg = cf_tick(WORK_TICK); /* the spinner must ignore the app's tick id */
        IT_CHECK_EQ(ishidatami_spinner_update(&s.spinner, &msg), ISHIDATAMI_SPINNER_EVENT_NONE);
        ishidatami_progress_set_value(&s.progress, s.progress.value + 1);
        if (s.progress.value >= s.progress.total) {
            ishidatami_spinner_stop(&s.spinner, &cmd);
            count_cmd(&asked, &cmd);
        } else {
            chakai_cmd_tick(&cmd, WORK_TICK, 150);
            count_cmd(&asked, &cmd);
        }
    }
    IT_CHECK_EQ(s.progress.value, 10);
    IT_CHECK_EQ(ishidatami_progress_percent(&s.progress), 100);
    IT_CHECK(!s.spinner.running);
    IT_CHECK_EQ(spinner_msgs, 10);
    IT_CHECK_EQ(s.spinner.frame, 10 % 4);
    IT_CHECK_EQ(asked.cancels, 1);
    IT_CHECK_EQ(asked.work_ticks_asked, 10); /* the first, then one per step but the last */
    IT_CHECK_EQ(asked.spinner_ticks_asked, 11); /* the first, then one per spinner tick */
    ishidatami_spinner_tick_cmd(&s.spinner, &cmd);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_NONE); /* nothing left to ask for */
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(a_key_changes_only_the_focused_widget),
        IT_CASE(with_nothing_focused_no_key_changes_anything),
        IT_CASE(a_tick_reaches_only_the_spinner_and_only_with_its_id),
        IT_CASE(keys_never_advance_the_spinner_and_resize_changes_nothing),
        IT_CASE(focus_handoff_list_to_confirm_and_back_through_a_scripted_session),
        IT_CASE(every_widget_draws_only_inside_its_own_rectangle),
        IT_CASE(rectangles_do_not_share_rows_so_widgets_cannot_overwrite_each_other),
        IT_CASE(sizes_agree_with_the_size_query_at_every_small_region),
        IT_CASE(rendering_is_pure_it_never_changes_any_widget),
        IT_CASE(applying_runs_the_spinner_and_progress_on_two_tick_ids_and_ends_quietly),
    };
    return it_main("test_compose", cases, sizeof cases / sizeof cases[0], argc, argv);
}
