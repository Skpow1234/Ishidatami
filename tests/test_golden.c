/*
 * Golden view output: a scripted message sequence goes through chakai_fake into the widget's
 * update, then the widget view is compared with a literal string, at Irodori COLOR_NONE and at
 * styled levels. Includes the pick-an-item-then-confirm composition the demo uses.
 */
#include <ishidatami/confirm.h>
#include <ishidatami/list.h>

#include "ishidatami_test.h"

static const char *const k_items[] = {"alpha", "beta", "gamma"};

static int list_adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_list_update((IshidatamiList *)w, m);
}

static int confirm_adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_confirm_update((IshidatamiConfirm *)w, m);
}

static void list_after(IshidatamiList *l, CfDriver *d, const char *script)
{
    ishidatami_list_init(l, k_items, 3);
    cf_driver_init(d, list_adapter, l);
    IT_CHECK(cf_script(d, script) >= 0);
}

TEST(list_script_golden_at_color_none)
{
    IshidatamiList l;
    CfDriver d;
    char out[512];

    list_after(&l, &d, "down down enter");
    IT_CHECK_EQ(l.selected, 2);
    IT_CHECK(ishidatami_list_view(&l, 0, 0, 10, 3, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1H  alpha   " ESC "[2;1H  beta    " ESC "[3;1H> gamma   ");
}

TEST(list_script_golden_at_color_16)
{
    IshidatamiList l;
    CfDriver d;
    char out[512];

    list_after(&l, &d, "j k j");
    IT_CHECK(ishidatami_list_view(&l, 2, 1, 8, 3, IRODORI_COLOR_16, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[2;3H  alpha " ESC "[3;3H" ESC "[7;36m> beta  " ESC "[0m" ESC "[4;3H  gamma ");
}

TEST(list_script_golden_at_truecolor_with_custom_style)
{
    IshidatamiList l;
    CfDriver d;
    char out[512];

    list_after(&l, &d, "G");
    l.cursor_style = irodori_style_with_bg(irodori_style_plain(), irodori_color_rgb(10, 20, 30));
    IT_CHECK(ishidatami_list_view(&l, 0, 0, 7, 3, IRODORI_COLOR_TRUE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1H  alpha" ESC "[2;1H  beta " ESC "[3;1H" ESC "[48;2;10;20;30m> gamma" ESC "[0m");
}

TEST(confirm_script_golden_at_color_none_and_styled)
{
    IshidatamiConfirm c;
    CfDriver d;
    char out[512];

    ishidatami_confirm_init(&c, "Apply gamma?", true);
    cf_driver_init(&d, confirm_adapter, &c);
    cf_script(&d, "right"); /* highlight No, still pending */
    IT_CHECK_EQ(c.result, ISHIDATAMI_CONFIRM_PENDING);
    IT_CHECK(ishidatami_confirm_view(&c, 0, 0, 16, 2, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1HApply gamma?    " ESC "[2;1H Yes   [No]     ");
    IT_CHECK(ishidatami_confirm_view(&c, 0, 0, 16, 2, IRODORI_COLOR_TRUE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1mApply gamma?    " ESC "[0m"
                      ESC "[2;1H Yes   " ESC "[7;36m[No]" ESC "[0m" "     ");
}

TEST(pick_an_item_then_confirm_composes_one_frame)
{
    IshidatamiList l;
    IshidatamiConfirm c;
    CfDriver dl;
    CfDriver dc;
    char frame[1024];
    char part[512];
    size_t len = 0;

    /* step 1: pick the third item */
    list_after(&l, &dl, "down down enter");
    IT_CHECK_EQ(dl.last, ISHIDATAMI_LIST_SELECTED);

    /* step 2: the app hands the focus to a confirm about that item and answers it */
    l.focused = false;
    ishidatami_confirm_init(&c, "Apply gamma?", true);
    cf_driver_init(&dc, confirm_adapter, &c);
    cf_script(&dc, "tab enter");
    IT_CHECK_EQ(dc.last, ISHIDATAMI_CONFIRM_EVENT_NO);

    /* the frame is the two region strings appended one after the other (chakai_view_append) */
    IT_CHECK(ishidatami_list_view(&l, 0, 0, 10, 3, IRODORI_COLOR_16, part, sizeof part) > 0);
    len = strlen(part);
    memcpy(frame, part, len);
    IT_CHECK(ishidatami_confirm_view(&c, 0, 4, 16, 2, IRODORI_COLOR_16, part, sizeof part) > 0);
    memcpy(frame + len, part, strlen(part) + 1);
    IT_CHECK_STR(frame,
                 ESC "[1;1H  alpha   " ESC "[2;1H  beta    " ESC "[3;1H" ESC "[2m> gamma   " ESC "[0m"
                 ESC "[5;1H" ESC "[1mApply gamma?    " ESC "[0m" ESC "[6;1H Yes   " ESC "[7;36m[No]" ESC "[0m" "     ");
}

TEST(regions_of_one_frame_do_not_overlap)
{
    IshidatamiList l;
    IshidatamiConfirm c;
    char a[512];
    char b[512];

    ishidatami_list_init(&l, k_items, 3);
    ishidatami_confirm_init(&c, "Apply?", true);
    ishidatami_list_view(&l, 0, 0, 10, 3, IRODORI_COLOR_NONE, a, sizeof a);
    ishidatami_confirm_view(&c, 0, 3, 10, 2, IRODORI_COLOR_NONE, b, sizeof b);
    IT_CHECK(strstr(a, ESC "[4;1H") == NULL && strstr(a, ESC "[5;1H") == NULL);
    IT_CHECK(strstr(b, ESC "[1;1H") == NULL && strstr(b, ESC "[3;1H") == NULL);
    IT_CHECK(strstr(b, ESC "[4;1H") != NULL && strstr(b, ESC "[5;1H") != NULL);
}

TEST(resize_messages_do_not_disturb_widgets)
{
    IshidatamiList l;
    CfDriver d;
    char before[512];
    char after[512];

    list_after(&l, &d, "down");
    ishidatami_list_view(&l, 0, 0, 10, 3, IRODORI_COLOR_NONE, before, sizeof before);
    cf_script(&d, "resize:132x50 resize:40x10");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_NONE), 2);
    ishidatami_list_view(&l, 0, 0, 10, 3, IRODORI_COLOR_NONE, after, sizeof after);
    IT_CHECK_STR(after, before);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(list_script_golden_at_color_none),
        IT_CASE(list_script_golden_at_color_16),
        IT_CASE(list_script_golden_at_truecolor_with_custom_style),
        IT_CASE(confirm_script_golden_at_color_none_and_styled),
        IT_CASE(pick_an_item_then_confirm_composes_one_frame),
        IT_CASE(regions_of_one_frame_do_not_overlap),
        IT_CASE(resize_messages_do_not_disturb_widgets),
    };
    return it_main("test_golden", cases, sizeof cases / sizeof cases[0], argc, argv);
}
