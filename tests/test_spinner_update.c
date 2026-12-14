/*
 * Spinner widget: update and tick commands, driven by scripted tick messages (chakai_fake:
 * "tick:<id>"). Includes a tiny model of Chakai's pending-tick table to show there is no tick leak.
 */
#include <ishidatami/spinner.h>

#include "ishidatami_test.h"

#include <limits.h>

static int spinner_adapter(void *widget, const ChakaiMsg *msg)
{
    return (int)ishidatami_spinner_update((IshidatamiSpinner *)widget, msg);
}

#define ADVANCED ((int)ISHIDATAMI_SPINNER_EVENT_ADVANCED)
#define NONE     ((int)ISHIDATAMI_SPINNER_EVENT_NONE)

static void make_running(IshidatamiSpinner *s, int id)
{
    ChakaiCmd cmd;

    IT_CHECK_EQ(ishidatami_spinner_init(s, id, ISHIDATAMI_SPINNER_DEFAULT_INTERVAL_MS), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_spinner_start(s, &cmd), ISHIDATAMI_OK);
}

TEST(init_sets_the_documented_defaults)
{
    IshidatamiSpinner s;

    memset(&s, 0xAB, sizeof s);
    IT_CHECK_EQ(ishidatami_spinner_init(&s, 7, 120), ISHIDATAMI_OK);
    IT_CHECK_EQ(s.tick_id, 7);
    IT_CHECK_EQ(s.interval_ms, 120);
    IT_CHECK(!s.running);
    IT_CHECK_EQ(s.frame, 0);
    IT_CHECK_EQ(s.frames, ISHIDATAMI_SPINNER_ASCII);
    IT_CHECK_EQ(ishidatami_spinner_frame_count(&s), 4);
    IT_CHECK(s.label == NULL && s.idle == NULL && s.custom_frames == NULL);
    IT_CHECK_EQ(s.frame_style.fg, irodori_color_indexed(6));
    IT_CHECK_EQ(s.idle_style.attrs, IRODORI_ATTR_DIM);
}

TEST(a_tick_with_its_own_id_advances_one_frame_and_reports_it)
{
    IshidatamiSpinner s;
    CfDriver d;

    make_running(&s, 7);
    cf_driver_init(&d, spinner_adapter, &s);
    IT_CHECK_EQ(cf_script(&d, "tick:7"), 1);
    IT_CHECK_EQ(d.last, ADVANCED);
    IT_CHECK_EQ(s.frame, 1);
    IT_CHECK_EQ(cf_script(&d, "tick:7 tick:7"), 2);
    IT_CHECK_EQ(s.frame, 3);
    IT_CHECK_EQ(cf_count_event(&d, ADVANCED), 3);
}

TEST(ticks_with_other_ids_and_other_messages_are_ignored)
{
    IshidatamiSpinner s;
    CfDriver d;

    make_running(&s, 7);
    cf_driver_init(&d, spinner_adapter, &s);
    IT_CHECK_EQ(cf_script(&d, "tick:6 tick:8 tick:0 tick:-7 tick:70 a enter esc up ctrl+c resize:80x24"), 11);
    IT_CHECK_EQ(cf_count_event(&d, ADVANCED), 0);
    IT_CHECK_EQ(s.frame, 0);
    IT_CHECK(s.running);
    cf_script(&d, "tick:7");
    IT_CHECK_EQ(d.last, ADVANCED);
    IT_CHECK_EQ(s.frame, 1);
}

TEST(frame_index_wraps_around_in_every_set)
{
    IshidatamiSpinner s;
    CfDriver d;
    static const char *const three[] = {"a", "b", "c"};
    int i;

    make_running(&s, 1);
    cf_driver_init(&d, spinner_adapter, &s);
    for (i = 1; i <= 9; i++) { /* ASCII: 4 frames */
        cf_script(&d, "tick:1");
        IT_CHECK_EQ(s.frame, i % 4);
    }
    IT_CHECK_EQ(ishidatami_spinner_set_frames(&s, ISHIDATAMI_SPINNER_DOTS), ISHIDATAMI_OK);
    IT_CHECK_EQ(s.frame, 0); /* a new set starts at its first frame */
    IT_CHECK_EQ(ishidatami_spinner_frame_count(&s), 10);
    for (i = 1; i <= 25; i++) {
        cf_script(&d, "tick:1");
        IT_CHECK_EQ(s.frame, i % 10);
    }
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(&s, three, 3), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_spinner_frame_count(&s), 3);
    for (i = 1; i <= 7; i++) {
        cf_script(&d, "tick:1");
        IT_CHECK_EQ(s.frame, i % 3);
    }
}

TEST(a_stopped_spinner_ignores_its_ticks_and_asks_for_no_more)
{
    IshidatamiSpinner s;
    CfDriver d;
    ChakaiCmd cmd;

    make_running(&s, 7);
    cf_driver_init(&d, spinner_adapter, &s);
    cf_script(&d, "tick:7 tick:7");
    IT_CHECK_EQ(ishidatami_spinner_stop(&s, NULL), ISHIDATAMI_OK);
    cf_script(&d, "tick:7"); /* a tick that was already pending fires after the stop */
    IT_CHECK_EQ(d.last, NONE);
    IT_CHECK_EQ(s.frame, 2); /* the frame is kept, not advanced */
    memset(&cmd, 0xAB, sizeof cmd);
    IT_CHECK_EQ(ishidatami_spinner_tick_cmd(&s, &cmd), ISHIDATAMI_OK);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_NONE);
}

TEST(start_arms_the_first_tick_and_stop_cancels_it)
{
    IshidatamiSpinner s;
    ChakaiCmd cmd;

    ishidatami_spinner_init(&s, 42, 250);
    memset(&cmd, 0xAB, sizeof cmd);
    IT_CHECK_EQ(ishidatami_spinner_start(&s, &cmd), ISHIDATAMI_OK);
    IT_CHECK(s.running);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_TICK);
    IT_CHECK_EQ(cmd.tick.id, 42);
    IT_CHECK_EQ(cmd.tick.after_ms, 250);
    IT_CHECK_EQ(ishidatami_spinner_stop(&s, &cmd), ISHIDATAMI_OK);
    IT_CHECK(!s.running);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_TICK_CANCEL);
    IT_CHECK_EQ(cmd.tick.id, 42);
    IT_CHECK_EQ(ishidatami_spinner_stop(&s, &cmd), ISHIDATAMI_OK); /* stopping twice is fine */
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_TICK_CANCEL);
    IT_CHECK_EQ(ishidatami_spinner_start(&s, NULL), ISHIDATAMI_OK); /* the app may arm the tick itself */
    IT_CHECK(s.running);
}

TEST(restart_begins_at_frame_zero_but_start_while_running_keeps_the_frame)
{
    IshidatamiSpinner s;
    CfDriver d;
    ChakaiCmd cmd;

    make_running(&s, 3);
    cf_driver_init(&d, spinner_adapter, &s);
    cf_script(&d, "tick:3 tick:3");
    IT_CHECK_EQ(s.frame, 2);
    IT_CHECK_EQ(ishidatami_spinner_start(&s, &cmd), ISHIDATAMI_OK); /* already running: frame kept, tick re-armed */
    IT_CHECK_EQ(s.frame, 2);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_TICK);
    ishidatami_spinner_stop(&s, &cmd);
    IT_CHECK_EQ(s.frame, 2); /* kept while stopped (what idle text replaces) */
    ishidatami_spinner_start(&s, &cmd);
    IT_CHECK_EQ(s.frame, 0);
}

TEST(tick_cmd_is_one_tick_with_the_interval_only_while_running)
{
    IshidatamiSpinner s;
    ChakaiCmd cmd;

    ishidatami_spinner_init(&s, -5, 33); /* any int is a valid id */
    IT_CHECK_EQ(ishidatami_spinner_tick_cmd(&s, &cmd), ISHIDATAMI_OK);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_NONE); /* stopped */
    ishidatami_spinner_start(&s, NULL);
    IT_CHECK_EQ(ishidatami_spinner_tick_cmd(&s, &cmd), ISHIDATAMI_OK);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_TICK);
    IT_CHECK_EQ(cmd.tick.id, -5);
    IT_CHECK_EQ(cmd.tick.after_ms, 33);
}

/* A model of Chakai's pending-tick table: a set of ids, "arming replaces", a tick fires once. */
typedef struct {
    int id[CHAKAI_MAX_TICKS];
    int n;
} Pending;

static void pending_arm(Pending *p, int id)
{
    int i;

    for (i = 0; i < p->n; i++) {
        if (p->id[i] == id) {
            return; /* replaces the deadline only */
        }
    }
    IT_CHECK(p->n < CHAKAI_MAX_TICKS);
    p->id[p->n++] = id;
}

static void pending_drop(Pending *p, int id)
{
    int i;

    for (i = 0; i < p->n; i++) {
        if (p->id[i] == id) {
            p->id[i] = p->id[--p->n];
            return;
        }
    }
}

static void pending_apply(Pending *p, const ChakaiCmd *cmd)
{
    int i;

    switch (cmd->type) {
    case CHAKAI_CMD_TICK:
        pending_arm(p, cmd->tick.id);
        break;
    case CHAKAI_CMD_TICK_CANCEL:
        pending_drop(p, cmd->tick.id);
        break;
    case CHAKAI_CMD_BATCH:
        for (i = 0; i < cmd->batch.count; i++) {
            ChakaiCmd one;

            memset(&one, 0, sizeof one);
            one.tick.type = cmd->batch.items[i].type;
            one.tick.id = cmd->batch.items[i].id;
            pending_apply(p, &one);
        }
        break;
    default:
        break;
    }
}

/* Deliver the earliest pending tick to the spinner the way the app loop would. */
static int deliver(Pending *p, IshidatamiSpinner *s)
{
    ChakaiMsg msg;
    ChakaiCmd cmd;
    int id;

    if (p->n == 0) {
        return 0;
    }
    id = p->id[0];
    pending_drop(p, id); /* fires once */
    msg = cf_tick(id);
    chakai_cmd_none(&cmd);
    if (ishidatami_spinner_update(s, &msg) == ISHIDATAMI_SPINNER_EVENT_ADVANCED) {
        ishidatami_spinner_tick_cmd(s, &cmd);
    }
    pending_apply(p, &cmd);
    return 1;
}

TEST(no_tick_leaks_when_the_spinner_stops)
{
    IshidatamiSpinner s;
    Pending p;
    ChakaiCmd cmd;
    int i;

    memset(&p, 0, sizeof p);
    ishidatami_spinner_init(&s, 9, 80);
    ishidatami_spinner_start(&s, &cmd);
    pending_apply(&p, &cmd);
    IT_CHECK_EQ(p.n, 1);
    for (i = 0; i < 25; i++) { /* a steady animation keeps exactly one tick pending */
        IT_CHECK_EQ(deliver(&p, &s), 1);
        IT_CHECK_EQ(p.n, 1);
    }
    IT_CHECK_EQ(s.frame, 25 % 4);

    /* stop with its cancel command: the pending tick is dropped at once */
    ishidatami_spinner_stop(&s, &cmd);
    pending_apply(&p, &cmd);
    IT_CHECK_EQ(p.n, 0);
    IT_CHECK_EQ(deliver(&p, &s), 0);
}

TEST(no_tick_leaks_even_if_the_app_drops_the_cancel_command)
{
    IshidatamiSpinner s;
    Pending p;
    ChakaiCmd cmd;

    memset(&p, 0, sizeof p);
    ishidatami_spinner_init(&s, 9, 80);
    ishidatami_spinner_start(&s, &cmd);
    pending_apply(&p, &cmd);
    IT_CHECK_EQ(deliver(&p, &s), 1);
    IT_CHECK_EQ(p.n, 1);
    ishidatami_spinner_stop(&s, NULL); /* no cancel */
    IT_CHECK_EQ(p.n, 1);               /* the old tick is still pending ... */
    IT_CHECK_EQ(deliver(&p, &s), 1);   /* ... it fires once, is ignored and nothing is re-armed */
    IT_CHECK_EQ(p.n, 0);
    IT_CHECK_EQ(deliver(&p, &s), 0);
}

TEST(two_spinners_with_different_ids_are_independent)
{
    IshidatamiSpinner a;
    IshidatamiSpinner b;
    Pending p;
    ChakaiCmd cmd;
    int i;

    memset(&p, 0, sizeof p);
    ishidatami_spinner_init(&a, 1, 80);
    ishidatami_spinner_init(&b, 2, 100);
    ishidatami_spinner_start(&a, &cmd);
    pending_apply(&p, &cmd);
    ishidatami_spinner_start(&b, &cmd);
    pending_apply(&p, &cmd);
    IT_CHECK_EQ(p.n, 2);
    for (i = 0; i < 6; i++) { /* the table is not ordered by deadline here: route each tick to its owner */
        ChakaiMsg msg = cf_tick(p.id[0]);
        ChakaiCmd next;
        int id = p.id[0];

        pending_drop(&p, id);
        chakai_cmd_none(&next);
        if (ishidatami_spinner_update(&a, &msg) == ISHIDATAMI_SPINNER_EVENT_ADVANCED) {
            ishidatami_spinner_tick_cmd(&a, &next);
        } else if (ishidatami_spinner_update(&b, &msg) == ISHIDATAMI_SPINNER_EVENT_ADVANCED) {
            ishidatami_spinner_tick_cmd(&b, &next);
        }
        IT_CHECK(next.type == CHAKAI_CMD_TICK && next.tick.id == id);
        pending_apply(&p, &next);
    }
    IT_CHECK_EQ(a.frame + b.frame, 6); /* every tick advanced exactly one of them */
    IT_CHECK_EQ(p.n, 2);
}

TEST(frame_set_setters_validate_and_reset_the_frame)
{
    IshidatamiSpinner s;
    static const char *const two[] = {"x", NULL};
    static const char *const many[ISHIDATAMI_SPINNER_MAX_FRAMES + 1] = {"a"};

    ishidatami_spinner_init(&s, 1, 80);
    s.frame = 3;
    IT_CHECK_EQ(ishidatami_spinner_set_frames(&s, ISHIDATAMI_SPINNER_DOTS), ISHIDATAMI_OK);
    IT_CHECK_EQ(s.frame, 0);
    IT_CHECK_EQ(ishidatami_spinner_set_frames(&s, ISHIDATAMI_SPINNER_CUSTOM), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_set_frames(&s, (IshidatamiSpinnerFrames)9), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_set_frames(NULL, ISHIDATAMI_SPINNER_ASCII), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(s.frames, ISHIDATAMI_SPINNER_DOTS);
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(&s, NULL, 2), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(&s, two, 0), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(&s, many, ISHIDATAMI_SPINNER_MAX_FRAMES + 1),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(NULL, two, 2), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(s.frames, ISHIDATAMI_SPINNER_DOTS); /* failed calls changed nothing */
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(&s, two, 2), ISHIDATAMI_OK); /* a NULL entry is a blank frame */
    IT_CHECK_EQ(s.frames, ISHIDATAMI_SPINNER_CUSTOM);
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(&s, many, ISHIDATAMI_SPINNER_MAX_FRAMES), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_spinner_set_frames(&s, ISHIDATAMI_SPINNER_ASCII), ISHIDATAMI_OK);
    IT_CHECK(s.custom_frames == NULL && s.custom_count == 0);
}

TEST(init_validates_the_interval_and_keeps_the_struct_on_failure)
{
    IshidatamiSpinner s;
    IshidatamiSpinner before;

    IT_CHECK_EQ(ishidatami_spinner_init(NULL, 1, 80), ISHIDATAMI_ERR_ARG);
    ishidatami_spinner_init(&s, 1, 80);
    s.frame = 2;
    before = s;
    IT_CHECK_EQ(ishidatami_spinner_init(&s, 1, 0), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_init(&s, 1, -1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_init(&s, 1, ISHIDATAMI_SPINNER_MAX_INTERVAL_MS + 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_init(&s, 1, INT_MAX), ISHIDATAMI_ERR_ARG);
    IT_CHECK(memcmp(&s, &before, sizeof s) == 0);
    IT_CHECK_EQ(ishidatami_spinner_init(&s, 0, 1), ISHIDATAMI_OK); /* the limits themselves are fine */
    IT_CHECK_EQ(ishidatami_spinner_init(&s, INT_MIN, ISHIDATAMI_SPINNER_MAX_INTERVAL_MS), ISHIDATAMI_OK);
    IT_CHECK_EQ(s.frame, 0); /* re-initialized */
}

TEST(null_arguments_and_inconsistent_structs_are_ignored_not_fatal)
{
    IshidatamiSpinner s;
    ChakaiMsg msg = cf_tick(1);
    ChakaiCmd cmd;

    IT_CHECK_EQ(ishidatami_spinner_update(NULL, &msg), ISHIDATAMI_SPINNER_EVENT_NONE);
    make_running(&s, 1);
    IT_CHECK_EQ(ishidatami_spinner_update(&s, NULL), ISHIDATAMI_SPINNER_EVENT_NONE);
    IT_CHECK_EQ(ishidatami_spinner_start(NULL, &cmd), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_NONE);
    IT_CHECK_EQ(ishidatami_spinner_stop(NULL, &cmd), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_tick_cmd(NULL, &cmd), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_tick_cmd(&s, NULL), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_spinner_frame_count(NULL), 0);

    s.frame = 4; /* out of range for 4 frames */
    IT_CHECK_EQ(ishidatami_spinner_update(&s, &msg), ISHIDATAMI_SPINNER_EVENT_NONE);
    IT_CHECK_EQ(s.frame, 4);
    IT_CHECK_EQ(ishidatami_spinner_tick_cmd(&s, &cmd), ISHIDATAMI_ERR_STATE);
    IT_CHECK_EQ(cmd.type, CHAKAI_CMD_NONE);
    IT_CHECK_EQ(ishidatami_spinner_start(&s, &cmd), ISHIDATAMI_ERR_STATE);
    IT_CHECK_EQ(ishidatami_spinner_frame_count(&s), 0);
    IT_CHECK_EQ(ishidatami_spinner_stop(&s, &cmd), ISHIDATAMI_OK); /* stop always works */
    IT_CHECK(!s.running);
    s.frame = 0;
    s.interval_ms = 0;
    s.running = true;
    IT_CHECK_EQ(ishidatami_spinner_update(&s, &msg), ISHIDATAMI_SPINNER_EVENT_NONE);
    s.interval_ms = 80;
    s.frames = (IshidatamiSpinnerFrames)5;
    IT_CHECK_EQ(ishidatami_spinner_update(&s, &msg), ISHIDATAMI_SPINNER_EVENT_NONE);
    s.frames = ISHIDATAMI_SPINNER_CUSTOM; /* custom without frames */
    IT_CHECK_EQ(ishidatami_spinner_update(&s, &msg), ISHIDATAMI_SPINNER_EVENT_NONE);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(init_sets_the_documented_defaults),
        IT_CASE(a_tick_with_its_own_id_advances_one_frame_and_reports_it),
        IT_CASE(ticks_with_other_ids_and_other_messages_are_ignored),
        IT_CASE(frame_index_wraps_around_in_every_set),
        IT_CASE(a_stopped_spinner_ignores_its_ticks_and_asks_for_no_more),
        IT_CASE(start_arms_the_first_tick_and_stop_cancels_it),
        IT_CASE(restart_begins_at_frame_zero_but_start_while_running_keeps_the_frame),
        IT_CASE(tick_cmd_is_one_tick_with_the_interval_only_while_running),
        IT_CASE(no_tick_leaks_when_the_spinner_stops),
        IT_CASE(no_tick_leaks_even_if_the_app_drops_the_cancel_command),
        IT_CASE(two_spinners_with_different_ids_are_independent),
        IT_CASE(frame_set_setters_validate_and_reset_the_frame),
        IT_CASE(init_validates_the_interval_and_keeps_the_struct_on_failure),
        IT_CASE(null_arguments_and_inconsistent_structs_are_ignored_not_fatal),
    };
    return it_main("test_spinner_update", cases, sizeof cases / sizeof cases[0], argc, argv);
}
