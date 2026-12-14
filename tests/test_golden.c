/*
 * Golden view output: a scripted message sequence goes through chakai_fake into the widget's
 * update, then the widget view is compared with a literal string, at Irodori COLOR_NONE and at
 * styled levels. Includes the pick-an-item-then-confirm composition the demo uses (M0) and the
 * input + viewport scripts and composition (M1).
 */
#include <ishidatami/confirm.h>
#include <ishidatami/input.h>
#include <ishidatami/list.h>
#include <ishidatami/viewport.h>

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

static int input_adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_input_update((IshidatamiInput *)w, m);
}

static int viewport_adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_viewport_update((IshidatamiViewport *)w, m);
}

TEST(input_script_golden_with_a_multibyte_character)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[32];
    char out[512];

    ishidatami_input_init(&in, buf, sizeof buf);
    cf_driver_init(&d, input_adapter, &in);
    IT_CHECK(cf_script(&d, "h U+E9 l l o left left") >= 0); /* "h\xC3\xA9llo", caret on the second l */
    IT_CHECK_STR(buf, "h\xC3\xA9" "llo");
    IT_CHECK(ishidatami_input_view(&in, 1, 2, 8, 1, IRODORI_COLOR_16, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[3;2Hh\xC3\xA9" "l" ESC "[7;36ml" ESC "[0mo   " ESC "[3;5H");
    IT_CHECK(ishidatami_input_view(&in, 1, 2, 8, 1, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[3;2Hh\xC3\xA9" "llo   " ESC "[3;5H");
}

TEST(viewport_script_golden)
{
    IshidatamiViewport v;
    CfDriver d;
    char out[512];

    ishidatami_viewport_init(&v, "alpha\nbravo\ncharlie\ndelta\necho\nfoxtrot");
    ishidatami_viewport_set_size(&v, 7, 3);
    cf_driver_init(&d, viewport_adapter, &v);
    IT_CHECK(cf_script(&d, "j j j j k") >= 0); /* 1, 2, 3, stays at the bottom, back to 2 */
    IT_CHECK_EQ(v.top, 2);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_SCROLLED), 4);
    IT_CHECK(ishidatami_viewport_view(&v, 0, 0, 7, 3, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1Hcharlie" ESC "[2;1Hdelta  " ESC "[3;1Hecho   ");
    ishidatami_viewport_set_size(&v, 4, 3); /* narrower than "charlie": sideways scrolling is possible */
    cf_script(&d, "l");
    IT_CHECK_EQ(v.left, 3); /* clamped: the widest line (7 columns) ends at the right edge */
    IT_CHECK(ishidatami_viewport_view(&v, 0, 0, 4, 3, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1Hrlie" ESC "[2;1Hta  " ESC "[3;1Ho   ");
}

TEST(input_and_viewport_compose_one_frame_with_the_caret_last)
{
    IshidatamiInput in;
    IshidatamiViewport v;
    CfDriver di;
    CfDriver dv;
    char buf[16];
    char frame[1024];
    char part[512];
    size_t len;

    ishidatami_input_init(&in, buf, sizeof buf);
    cf_driver_init(&di, input_adapter, &in);
    cf_script(&di, "h i");
    ishidatami_viewport_init(&v, "a\nb\nc");
    ishidatami_viewport_set_size(&v, 10, 2);
    cf_driver_init(&dv, viewport_adapter, &v);
    cf_script(&dv, "end");

    IT_CHECK(ishidatami_viewport_view(&v, 0, 2, 10, 2, IRODORI_COLOR_NONE, part, sizeof part) > 0);
    len = strlen(part);
    memcpy(frame, part, len);
    IT_CHECK(ishidatami_input_view(&in, 0, 0, 10, 1, IRODORI_COLOR_NONE, part, sizeof part) > 0);
    memcpy(frame + len, part, strlen(part) + 1);
    IT_CHECK_STR(frame, ESC "[3;1Hb         " ESC "[4;1Hc         " ESC "[1;1Hhi        " ESC "[1;3H");
}

TEST(resize_and_tick_messages_do_not_disturb_input_or_viewport)
{
    IshidatamiInput in;
    IshidatamiViewport v;
    CfDriver di;
    CfDriver dv;
    char buf[16];
    char before[512];
    char after[512];

    ishidatami_input_init(&in, buf, sizeof buf);
    cf_driver_init(&di, input_adapter, &in);
    cf_script(&di, "x y");
    ishidatami_viewport_init(&v, "a\nb\nc");
    cf_driver_init(&dv, viewport_adapter, &v);
    cf_script(&dv, "j");
    ishidatami_input_view(&in, 0, 0, 6, 1, IRODORI_COLOR_16, before, sizeof before);
    cf_script(&di, "resize:132x50 tick:1 tick:2");
    IT_CHECK_EQ(cf_count_event(&di, ISHIDATAMI_INPUT_NONE), 3);
    ishidatami_input_view(&in, 0, 0, 6, 1, IRODORI_COLOR_16, after, sizeof after);
    IT_CHECK_STR(after, before);
    ishidatami_viewport_view(&v, 0, 0, 6, 2, IRODORI_COLOR_16, before, sizeof before);
    cf_script(&dv, "resize:10x10 tick:9");
    IT_CHECK_EQ(cf_count_event(&dv, ISHIDATAMI_VIEWPORT_NONE), 2);
    ishidatami_viewport_view(&v, 0, 0, 6, 2, IRODORI_COLOR_16, after, sizeof after);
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
        IT_CASE(input_script_golden_with_a_multibyte_character),
        IT_CASE(viewport_script_golden),
        IT_CASE(input_and_viewport_compose_one_frame_with_the_caret_last),
        IT_CASE(resize_and_tick_messages_do_not_disturb_input_or_viewport),
    };
    return it_main("test_golden", cases, sizeof cases / sizeof cases[0], argc, argv);
}
