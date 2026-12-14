/* Confirm widget: state + update (scripted messages in, state and events out). */
#include <ishidatami/confirm.h>

#include "ishidatami_test.h"

static int confirm_adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_confirm_update((IshidatamiConfirm *)w, m);
}

static void setup(IshidatamiConfirm *c, CfDriver *d, bool default_yes)
{
    IT_CHECK_EQ(ishidatami_confirm_init(c, "Delete file?", default_yes), ISHIDATAMI_OK);
    cf_driver_init(d, confirm_adapter, c);
}

TEST(init_sets_defaults)
{
    IshidatamiConfirm c;

    memset(&c, 0xAB, sizeof c);
    IT_CHECK_EQ(ishidatami_confirm_init(&c, "Sure?", false), ISHIDATAMI_OK);
    IT_CHECK_STR(c.prompt, "Sure?");
    IT_CHECK_STR(c.yes_label, "Yes");
    IT_CHECK_STR(c.no_label, "No");
    IT_CHECK(!c.default_yes);
    IT_CHECK(!c.choice_yes);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    IT_CHECK(c.focused);
}

TEST(default_answer_is_what_enter_gives)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, false);
    cf_script(&d, "enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NO);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_NO);
    setup(&c, &d, true);
    IT_CHECK(c.choice_yes);
    cf_script(&d, "enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_YES);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_YES);
}

TEST(tab_toggles_the_choice)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, false);
    cf_script(&d, "tab");
    IT_CHECK(c.choice_yes);
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_CHANGED);
    cf_script(&d, "tab");
    IT_CHECK(!c.choice_yes);
    cf_script(&d, "shift+tab"); /* shift does not block it */
    IT_CHECK(c.choice_yes);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_CONFIRM_EVENT_CHANGED), 3);
}

TEST(left_chooses_yes_and_right_chooses_no)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, false);
    cf_script(&d, "left");
    IT_CHECK(c.choice_yes);
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_CHANGED);
    cf_script(&d, "left"); /* already on Yes: no change */
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NONE);
    cf_script(&d, "right");
    IT_CHECK(!c.choice_yes);
    cf_script(&d, "right");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NONE);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
}

TEST(enter_answers_with_the_highlighted_choice)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, false);
    cf_script(&d, "left enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_YES);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_YES);
    setup(&c, &d, true);
    cf_script(&d, "right enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NO);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_NO);
}

TEST(esc_cancels_with_no_even_when_yes_is_highlighted)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, true);
    cf_script(&d, "esc");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NO);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_NO);
    IT_CHECK(!c.choice_yes); /* the view shows what was answered */
}

TEST(y_and_n_shortcuts_answer_immediately)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, false);
    cf_script(&d, "y");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_YES);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_YES);
    setup(&c, &d, true);
    cf_script(&d, "N");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NO);
    setup(&c, &d, false);
    cf_script(&d, "Y");
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_YES);
}

TEST(answer_is_reported_once_and_repeated_enter_is_ignored)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, true);
    cf_script(&d, "enter enter enter");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_CONFIRM_EVENT_YES), 1);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_CONFIRM_EVENT_NONE), 2);
    cf_script(&d, "esc n tab right"); /* an answered confirm keeps its answer */
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_YES);
    IT_CHECK(c.choice_yes);
}

TEST(reset_makes_it_pending_again)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, true);
    cf_script(&d, "right enter");
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_NO);
    ishidatami_confirm_reset(&c);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    IT_CHECK(c.choice_yes); /* back to the default */
    cf_script(&d, "enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_YES);
    ishidatami_confirm_reset(NULL); /* tolerated */
}

TEST(unfocused_confirm_ignores_keys)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, false);
    c.focused = false;
    cf_script(&d, "tab left enter y esc");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_CONFIRM_EVENT_NONE), 5);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    IT_CHECK(!c.choice_yes);
    c.focused = true;
    cf_script(&d, "y");
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_YES);
}

TEST(null_arguments_are_ignored)
{
    IshidatamiConfirm c;
    CfDriver d;
    ChakaiMsg m = cf_key(KUCHI_KEY_ENTER, 0);

    setup(&c, &d, true);
    IT_CHECK_EQ(ishidatami_confirm_update(NULL, &m), ISHIDATAMI_CONFIRM_EVENT_NONE);
    IT_CHECK_EQ(ishidatami_confirm_update(&c, NULL), ISHIDATAMI_CONFIRM_EVENT_NONE);
    IT_CHECK_EQ(ishidatami_confirm_update(NULL, NULL), ISHIDATAMI_CONFIRM_EVENT_NONE);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
}

TEST(non_key_modified_and_unknown_keys_are_ignored)
{
    IshidatamiConfirm c;
    CfDriver d;
    ChakaiMsg f5 = cf_key(KUCHI_KEY_F5, 0);

    setup(&c, &d, false);
    cf_script(&d, "resize:100x40 ctrl+y alt+n ctrl+c alt+enter ctrl+tab x up down");
    cf_feed(&d, &f5);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_CONFIRM_EVENT_NONE), d.fed);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    IT_CHECK(!c.choice_yes);
}

TEST(init_rejects_null_arguments_and_keeps_the_struct)
{
    IshidatamiConfirm c;

    IT_CHECK_EQ(ishidatami_confirm_init(NULL, "p", true), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_confirm_init(&c, "keep", true), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_confirm_init(&c, NULL, false), ISHIDATAMI_ERR_ARG);
    IT_CHECK_STR(c.prompt, "keep");
    IT_CHECK(c.default_yes);
    IT_CHECK_EQ(ishidatami_confirm_init(&c, "", false), ISHIDATAMI_OK); /* an empty prompt is allowed */
}

TEST(reinit_starts_a_new_question)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, true);
    c.yes_label = "OK";
    cf_script(&d, "enter");
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_YES);
    IT_CHECK_EQ(ishidatami_confirm_init(&c, "Another?", false), ISHIDATAMI_OK);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    IT_CHECK_STR(c.yes_label, "Yes"); /* labels are back to the defaults */
    IT_CHECK(!c.choice_yes);
    cf_script(&d, "enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NO);
}

TEST(inconsistent_state_is_ignored_not_fatal)
{
    IshidatamiConfirm c;
    CfDriver d;

    setup(&c, &d, true);
    c.prompt = NULL;
    cf_script(&d, "enter y");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_CONFIRM_EVENT_NONE), 2);
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    c.prompt = "back";
    c.result = (IshidatamiConfirmResult)42;
    cf_script(&d, "enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NONE);
    c.result = ISHIDATAMI_CONFIRM_PENDING;
    c.no_label = NULL;
    cf_script(&d, "enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_CONFIRM_EVENT_NONE);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(init_sets_defaults),
        IT_CASE(default_answer_is_what_enter_gives),
        IT_CASE(tab_toggles_the_choice),
        IT_CASE(left_chooses_yes_and_right_chooses_no),
        IT_CASE(enter_answers_with_the_highlighted_choice),
        IT_CASE(esc_cancels_with_no_even_when_yes_is_highlighted),
        IT_CASE(y_and_n_shortcuts_answer_immediately),
        IT_CASE(answer_is_reported_once_and_repeated_enter_is_ignored),
        IT_CASE(reset_makes_it_pending_again),
        IT_CASE(unfocused_confirm_ignores_keys),
        IT_CASE(null_arguments_are_ignored),
        IT_CASE(non_key_modified_and_unknown_keys_are_ignored),
        IT_CASE(init_rejects_null_arguments_and_keeps_the_struct),
        IT_CASE(reinit_starts_a_new_question),
        IT_CASE(inconsistent_state_is_ignored_not_fatal),
    };
    return it_main("test_confirm_update", cases, sizeof cases / sizeof cases[0], argc, argv);
}
