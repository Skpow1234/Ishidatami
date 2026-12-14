/* Viewport widget: update and state (scrolling, limits, text replacement, focus, robustness). */
#include <ishidatami/viewport.h>

#include "ishidatami_test.h"

#include <limits.h>
#include <stdlib.h>

#define NICHI "\xE6\x97\xA5" /* U+65E5, 2 columns */

static const char k_five[] = "line1\nline2\nline3\nline4\nline5";

static int adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_viewport_update((IshidatamiViewport *)w, m);
}

static void setup(IshidatamiViewport *v, CfDriver *d, const char *text)
{
    IT_CHECK_EQ(ishidatami_viewport_init(v, text), ISHIDATAMI_OK);
    cf_driver_init(d, adapter, v);
}

TEST(init_scans_the_text_and_sets_defaults)
{
    IshidatamiViewport v;

    IT_CHECK_EQ(ishidatami_viewport_init(&v, "ab\ncdef\n"), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.lines, 2);
    IT_CHECK_EQ(v.max_cols, 4);
    IT_CHECK_EQ(v.top, 0);
    IT_CHECK_EQ(v.left, 0);
    IT_CHECK_EQ(v.height, 0);
    IT_CHECK_EQ(v.width, 0);
    IT_CHECK(v.focused);
    IT_CHECK(v.text != NULL);
}

TEST(line_counting_rules)
{
    static const struct {
        const char *text;
        int lines;
    } k_cases[] = {{"", 0}, {"a", 1}, {"a\n", 1}, {"a\n\n", 2}, {"\n", 1}, {"a\nb", 2}, {"a\nb\n", 2}, {"\n\n\n", 3}};
    size_t i;

    for (i = 0; i < sizeof k_cases / sizeof k_cases[0]; i++) {
        IshidatamiViewport v;

        IT_CHECK_EQ(ishidatami_viewport_init(&v, k_cases[i].text), ISHIDATAMI_OK);
        if (v.lines != k_cases[i].lines) {
            fprintf(stderr, "  text #%d: %d lines, expected %d\n", (int)i, v.lines, k_cases[i].lines);
        }
        IT_CHECK_EQ(v.lines, k_cases[i].lines);
    }
}

TEST(widest_line_is_measured_in_display_columns)
{
    IshidatamiViewport v;

    IT_CHECK_EQ(ishidatami_viewport_init(&v, "abc\n" NICHI NICHI NICHI "\nx\ty\n"), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.max_cols, 6); /* three wide characters; the tab is dropped, so "xy" is 2 */
    IT_CHECK_EQ(ishidatami_viewport_init(&v, "e\xCC\x81"), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.max_cols, 1); /* the accent has no width */
}

TEST(down_and_up_scroll_one_line_and_clamp_while_the_size_is_unknown)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, k_five);
    cf_script(&d, "down down down down down down");
    IT_CHECK_EQ(v.top, 4); /* the last line stays reachable */
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_SCROLLED), 4);
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
    cf_script(&d, "up up up up up");
    IT_CHECK_EQ(v.top, 0);
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
}

TEST(known_height_stops_scrolling_when_the_last_line_is_visible)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, k_five);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, 10, 3), ISHIDATAMI_OK);
    cf_script(&d, "down down down down");
    IT_CHECK_EQ(v.top, 2); /* lines 3..5 are on screen */
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_SCROLLED), 2);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, 10, 5), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.top, 0); /* the whole text fits: nothing to scroll */
    cf_script(&d, "down");
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
}

TEST(page_keys_move_by_the_height)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, "1\n2\n3\n4\n5\n6\n7\n8\n9\n10");
    cf_script(&d, "pgdn");
    IT_CHECK_EQ(v.top, 1); /* height unknown: one line */
    ishidatami_viewport_set_size(&v, 4, 4);
    cf_script(&d, "pgdn");
    IT_CHECK_EQ(v.top, 5);
    cf_script(&d, "pgdn");
    IT_CHECK_EQ(v.top, 6); /* clamped: lines 7..10 */
    cf_script(&d, "pgup");
    IT_CHECK_EQ(v.top, 2);
    cf_script(&d, "pgup pgup");
    IT_CHECK_EQ(v.top, 0);
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
}

TEST(home_end_g_and_capital_g_jump)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, k_five);
    ishidatami_viewport_set_size(&v, 10, 2);
    cf_script(&d, "end");
    IT_CHECK_EQ(v.top, 3);
    cf_script(&d, "end");
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
    cf_script(&d, "home");
    IT_CHECK_EQ(v.top, 0);
    cf_script(&d, "G");
    IT_CHECK_EQ(v.top, 3);
    cf_script(&d, "g");
    IT_CHECK_EQ(v.top, 0);
    cf_script(&d, "shift+G");
    IT_CHECK_EQ(v.top, 3);
}

TEST(vim_keys_scroll_both_axes)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, "0123456789\nabcdefghij\nxyz");
    ishidatami_viewport_set_size(&v, 4, 2);
    cf_script(&d, "j");
    IT_CHECK_EQ(v.top, 1);
    cf_script(&d, "k");
    IT_CHECK_EQ(v.top, 0);
    cf_script(&d, "l");
    IT_CHECK_EQ(v.left, ISHIDATAMI_VIEWPORT_HSTEP);
    cf_script(&d, "h");
    IT_CHECK_EQ(v.left, 0);
    cf_script(&d, "h k x");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_NONE), 3);
}

TEST(horizontal_scrolling_is_bounded_by_the_widest_line)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, "0123456789\nab");
    ishidatami_viewport_set_size(&v, 4, 5);
    cf_script(&d, "right");
    IT_CHECK_EQ(v.left, 4);
    cf_script(&d, "right");
    IT_CHECK_EQ(v.left, 6); /* the last column (9) is at the right edge */
    cf_script(&d, "right");
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
    cf_script(&d, "left");
    IT_CHECK_EQ(v.left, 2);
    cf_script(&d, "left left");
    IT_CHECK_EQ(v.left, 0);
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
    ishidatami_viewport_set_size(&v, 0, 5); /* width unknown: the last column stays reachable */
    cf_script(&d, "right right right");
    IT_CHECK_EQ(v.left, 9);
}

TEST(unfocused_viewport_ignores_keys)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, k_five);
    v.focused = false;
    cf_script(&d, "down j end pgdn right l");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_NONE), 6);
    IT_CHECK_EQ(v.top, 0);
    IT_CHECK_EQ(v.left, 0);
    v.focused = true;
    cf_script(&d, "down");
    IT_CHECK_EQ(v.top, 1);
}

TEST(null_arguments_are_ignored)
{
    IshidatamiViewport v;
    CfDriver d;
    ChakaiMsg m = cf_key(KUCHI_KEY_DOWN, 0);

    setup(&v, &d, k_five);
    IT_CHECK_EQ(ishidatami_viewport_update(NULL, &m), ISHIDATAMI_VIEWPORT_NONE);
    IT_CHECK_EQ(ishidatami_viewport_update(&v, NULL), ISHIDATAMI_VIEWPORT_NONE);
    IT_CHECK_EQ(ishidatami_viewport_update(NULL, NULL), ISHIDATAMI_VIEWPORT_NONE);
    IT_CHECK_EQ(v.top, 0);
}

TEST(non_key_modified_and_unknown_keys_are_ignored)
{
    IshidatamiViewport v;
    CfDriver d;
    ChakaiMsg f5 = cf_key(KUCHI_KEY_F5, 0);

    setup(&v, &d, k_five);
    cf_script(&d, "resize:80x24 tick:1 ctrl+j alt+down ctrl+end alt+j space x tab enter esc");
    cf_feed(&d, &f5);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_NONE), d.fed);
    IT_CHECK_EQ(v.top, 0);
    cf_script(&d, "J"); /* a capital J is not bound */
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
}

TEST(an_empty_text_has_nothing_to_scroll)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, "");
    IT_CHECK_EQ(v.lines, 0);
    cf_script(&d, "down up end home pgdn pgup left right j G");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_NONE), d.fed);
    IT_CHECK_EQ(v.top, 0);
}

TEST(init_rejects_bad_arguments_and_keeps_the_struct)
{
    IshidatamiViewport v;

    IT_CHECK_EQ(ishidatami_viewport_init(NULL, "x"), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_init(&v, "keep\nme"), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_viewport_init(&v, NULL), ISHIDATAMI_ERR_ARG);
    IT_CHECK_STR(v.text, "keep\nme");
    IT_CHECK_EQ(v.lines, 2);
}

TEST(a_text_with_too_many_lines_is_rejected)
{
    IshidatamiViewport v;
    size_t n = (size_t)ISHIDATAMI_VIEWPORT_MAX_LINES + 1;
    char *big = (char *)malloc(n + 1);

    IT_CHECK(big != NULL);
    if (big == NULL) {
        return;
    }
    memset(big, '\n', n);
    big[n] = '\0';
    IT_CHECK_EQ(ishidatami_viewport_init(&v, "keep"), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_viewport_init(&v, big), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_set_text(&v, big), ISHIDATAMI_ERR_ARG);
    IT_CHECK_STR(v.text, "keep");
    big[n - 1] = '\0'; /* exactly the maximum */
    IT_CHECK_EQ(ishidatami_viewport_init(&v, big), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.lines, ISHIDATAMI_VIEWPORT_MAX_LINES);
    free(big);
}

TEST(set_text_keeps_the_position_clamped_to_the_new_text)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, k_five);
    cf_script(&d, "end");
    IT_CHECK_EQ(v.top, 4);
    IT_CHECK_EQ(ishidatami_viewport_set_text(&v, "a\nb\nc\nd\ne\nf\ng"), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.lines, 7);
    IT_CHECK_EQ(v.top, 4); /* kept */
    IT_CHECK_EQ(ishidatami_viewport_set_text(&v, "a\nb"), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.top, 1); /* clamped to the last line */
    IT_CHECK_EQ(ishidatami_viewport_set_text(&v, ""), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.top, 0);
    IT_CHECK_EQ(ishidatami_viewport_set_text(&v, NULL), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_set_text(NULL, "x"), ISHIDATAMI_ERR_ARG);
}

TEST(set_size_validates_and_clamps_the_position)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, "0123456789\n1\n2\n3\n4\n5");
    cf_script(&d, "end right right");
    IT_CHECK_EQ(v.top, 5);
    IT_CHECK_EQ(v.left, 8);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, 6, 4), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.top, 2);
    IT_CHECK_EQ(v.left, 4);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, -1, 4), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, 4, -1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, ISHIDATAMI_MAX_VIEW_WIDTH + 1, 4), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, 4, ISHIDATAMI_MAX_VIEW_HEIGHT + 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_set_size(NULL, 4, 4), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(v.width, 6); /* rejected calls change nothing */
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, ISHIDATAMI_MAX_VIEW_WIDTH, ISHIDATAMI_MAX_VIEW_HEIGHT),
                ISHIDATAMI_OK);
}

TEST(scroll_to_clamps_and_reaches_the_end)
{
    IshidatamiViewport v;

    IT_CHECK_EQ(ishidatami_viewport_init(&v, "0123456789\nb\nc\nd\ne"), ISHIDATAMI_OK);
    ishidatami_viewport_set_size(&v, 4, 2);
    IT_CHECK_EQ(ishidatami_viewport_scroll_to(&v, 1, 2), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.top, 1);
    IT_CHECK_EQ(v.left, 2);
    IT_CHECK_EQ(ishidatami_viewport_scroll_to(&v, INT_MAX, INT_MAX), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.top, 3);
    IT_CHECK_EQ(v.left, 6);
    IT_CHECK_EQ(ishidatami_viewport_scroll_to(&v, 0, 0), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_viewport_scroll_to(&v, -1, 0), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_scroll_to(&v, 0, -1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_viewport_scroll_to(NULL, 0, 0), ISHIDATAMI_ERR_ARG);
}

TEST(reinit_resets_the_scroll_position_and_focus)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, k_five);
    ishidatami_viewport_set_size(&v, 3, 2);
    cf_script(&d, "end");
    v.focused = false;
    IT_CHECK_EQ(ishidatami_viewport_init(&v, "x\ny"), ISHIDATAMI_OK);
    IT_CHECK_EQ(v.top, 0);
    IT_CHECK_EQ(v.height, 0);
    IT_CHECK(v.focused);
    IT_CHECK_EQ(v.lines, 2);
}

TEST(inconsistent_state_is_ignored_not_fatal)
{
    IshidatamiViewport v;
    CfDriver d;

    setup(&v, &d, k_five);
    v.top = 99; /* beyond the text */
    cf_script(&d, "down up end");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_VIEWPORT_NONE), 3);
    IT_CHECK_EQ(ishidatami_viewport_set_size(&v, 4, 4), ISHIDATAMI_ERR_STATE);
    IT_CHECK_EQ(ishidatami_viewport_scroll_to(&v, 1, 1), ISHIDATAMI_ERR_STATE);
    IT_CHECK_EQ(ishidatami_viewport_set_text(&v, "x"), ISHIDATAMI_ERR_STATE);
    v.top = 0;
    v.text = NULL;
    cf_script(&d, "down");
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
    v.text = k_five;
    v.left = -1;
    cf_script(&d, "down");
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_NONE);
    v.left = 0;
    cf_script(&d, "down");
    IT_CHECK_EQ(d.last, ISHIDATAMI_VIEWPORT_SCROLLED);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(init_scans_the_text_and_sets_defaults),
        IT_CASE(line_counting_rules),
        IT_CASE(widest_line_is_measured_in_display_columns),
        IT_CASE(down_and_up_scroll_one_line_and_clamp_while_the_size_is_unknown),
        IT_CASE(known_height_stops_scrolling_when_the_last_line_is_visible),
        IT_CASE(page_keys_move_by_the_height),
        IT_CASE(home_end_g_and_capital_g_jump),
        IT_CASE(vim_keys_scroll_both_axes),
        IT_CASE(horizontal_scrolling_is_bounded_by_the_widest_line),
        IT_CASE(unfocused_viewport_ignores_keys),
        IT_CASE(null_arguments_are_ignored),
        IT_CASE(non_key_modified_and_unknown_keys_are_ignored),
        IT_CASE(an_empty_text_has_nothing_to_scroll),
        IT_CASE(init_rejects_bad_arguments_and_keeps_the_struct),
        IT_CASE(a_text_with_too_many_lines_is_rejected),
        IT_CASE(set_text_keeps_the_position_clamped_to_the_new_text),
        IT_CASE(set_size_validates_and_clamps_the_position),
        IT_CASE(scroll_to_clamps_and_reaches_the_end),
        IT_CASE(reinit_resets_the_scroll_position_and_focus),
        IT_CASE(inconsistent_state_is_ignored_not_fatal),
    };
    return it_main("test_viewport_update", cases, sizeof cases / sizeof cases[0], argc, argv);
}
