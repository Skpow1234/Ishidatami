/*
 * Colour degrading (Irodori >= v0.2.0): irodori_render degrades a style to the colour level, so
 * the widgets' styled output at 16 / 256 colours no longer omits RGB colours (Irodori v0.1.0
 * dropped a colour the level could not show). The widgets never degrade by hand; these tests
 * check the result through every widget.
 *
 * Reference values: pure red (255,0,0) is exactly xterm palette entry 196 and exactly base colour 9
 * (bright red); pure green (0,255,0) is entry 46 and base colour 10 (bright green).
 */
#include <ishidatami/confirm.h>
#include <ishidatami/input.h>
#include <ishidatami/list.h>
#include <ishidatami/viewport.h>

#include "ishidatami_test.h"

static IrodoriStyle red_fg(void)
{
    return irodori_style_with_fg(irodori_style_plain(), irodori_color_rgb(255, 0, 0));
}

static void list_with(IrodoriStyle cursor, irodori_color_level lv, char *out, size_t cap)
{
    static const char *const items[] = {"abc"};
    IshidatamiList l;

    IT_CHECK_EQ(ishidatami_list_init(&l, items, 1), ISHIDATAMI_OK);
    l.cursor_style = cursor;
    IT_CHECK(ishidatami_list_view(&l, 0, 0, 6, 1, lv, out, cap) >= 0);
}

TEST(list_rgb_foreground_is_degraded_at_every_level)
{
    char out[256];

    list_with(red_fg(), IRODORI_COLOR_TRUE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[38;2;255;0;0m> abc " ESC "[0m");
    list_with(red_fg(), IRODORI_COLOR_256, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[38;5;196m> abc " ESC "[0m");
    list_with(red_fg(), IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[91m> abc " ESC "[0m");
    list_with(red_fg(), IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abc ");
}

TEST(list_rgb_background_and_attributes_survive_the_degrade)
{
    char out[256];
    IrodoriStyle s = irodori_style_with_attrs(
        irodori_style_with_bg(irodori_style_plain(), irodori_color_rgb(0, 255, 0)), IRODORI_ATTR_BOLD);

    list_with(s, IRODORI_COLOR_256, out, sizeof out);
    IT_CHECK(strstr(out, ESC "[1;48;5;46m> abc ") != NULL);
    list_with(s, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK(strstr(out, ESC "[1;102m> abc ") != NULL);
}

TEST(indexed_256_colours_degrade_to_the_16_base_colours)
{
    char out[256];
    IrodoriStyle s = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(196));

    list_with(s, IRODORI_COLOR_256, out, sizeof out); /* unchanged */
    IT_CHECK(strstr(out, ESC "[38;5;196m> abc ") != NULL);
    list_with(s, IRODORI_COLOR_16, out, sizeof out); /* the nearest base colour of (255,0,0) */
    IT_CHECK(strstr(out, ESC "[91m> abc ") != NULL);
}

TEST(base_colours_and_default_styles_are_not_changed_by_the_degrade)
{
    char a[256];
    char b[256];
    static const char *const items[] = {"abc"};
    IshidatamiList l;

    ishidatami_list_init(&l, items, 1); /* default cursor style: reverse + ANSI cyan (index 6) */
    IT_CHECK(ishidatami_list_view(&l, 0, 0, 6, 1, IRODORI_COLOR_16, a, sizeof a) >= 0);
    IT_CHECK(ishidatami_list_view(&l, 0, 0, 6, 1, IRODORI_COLOR_TRUE, b, sizeof b) >= 0);
    IT_CHECK_STR(a, b);
    IT_CHECK(strstr(a, ESC "[7;36m> abc ") != NULL);
}

TEST(a_widget_at_a_level_equals_the_degraded_style_at_true_colour)
{
    static const irodori_color_level levels[] = {IRODORI_COLOR_16, IRODORI_COLOR_256};
    static const uint32_t colors[] = {0x020000FFu, 0x02123456u, 0x02FFFFFFu, 0x01000000u | 130u};
    size_t i;
    size_t j;

    for (i = 0; i < sizeof levels / sizeof levels[0]; i++) {
        for (j = 0; j < sizeof colors / sizeof colors[0]; j++) {
            IrodoriStyle s = irodori_style_with_fg(irodori_style_plain(), colors[j]);
            char at_level[256];
            char degraded[256];

            list_with(s, levels[i], at_level, sizeof at_level);
            list_with(irodori_degrade(s, levels[i]), IRODORI_COLOR_TRUE, degraded, sizeof degraded);
            IT_CHECK_STR(at_level, degraded);
        }
    }
}

TEST(confirm_styles_are_degraded)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Go?", true);
    c.active_style = irodori_style_with_attrs(red_fg(), IRODORI_ATTR_REVERSE);
    c.prompt_style = irodori_style_with_bg(irodori_style_plain(), irodori_color_rgb(0, 255, 0));
    IT_CHECK(ishidatami_confirm_view(&c, 0, 0, 12, 2, IRODORI_COLOR_256, out, sizeof out) >= 0);
    IT_CHECK(strstr(out, ESC "[48;5;46mGo?") != NULL);
    IT_CHECK(strstr(out, ESC "[7;38;5;196m[Yes]" ESC "[0m") != NULL);
    IT_CHECK(ishidatami_confirm_view(&c, 0, 0, 12, 2, IRODORI_COLOR_16, out, sizeof out) >= 0);
    IT_CHECK(strstr(out, ESC "[102mGo?") != NULL);
    IT_CHECK(strstr(out, ESC "[7;91m[Yes]" ESC "[0m") != NULL);
}

TEST(input_text_and_caret_styles_are_degraded)
{
    IshidatamiInput in;
    char buf[32];
    char out[512];

    ishidatami_input_init(&in, buf, sizeof buf);
    ishidatami_input_set_text(&in, "hi");
    in.text_style = red_fg();
    in.cursor_style = irodori_style_with_attrs(irodori_style_with_bg(irodori_style_plain(),
                                                                      irodori_color_rgb(0, 255, 0)),
                                               IRODORI_ATTR_REVERSE);
    IT_CHECK(ishidatami_input_view(&in, 0, 0, 8, 1, IRODORI_COLOR_256, out, sizeof out) >= 0);
    IT_CHECK(strstr(out, ESC "[38;5;196mhi" ESC "[0m") != NULL);
    IT_CHECK(strstr(out, ESC "[7;48;5;46m " ESC "[0m") != NULL); /* the caret cell at the end */
    IT_CHECK(ishidatami_input_view(&in, 0, 0, 8, 1, IRODORI_COLOR_16, out, sizeof out) >= 0);
    IT_CHECK(strstr(out, ESC "[91mhi" ESC "[0m") != NULL);
    IT_CHECK(strstr(out, ESC "[7;102m " ESC "[0m") != NULL);
}

TEST(viewport_text_style_is_degraded_and_none_emits_no_colour)
{
    IshidatamiViewport v;
    char out[512];

    ishidatami_viewport_init(&v, "one\ntwo");
    v.text_style = red_fg();
    IT_CHECK(ishidatami_viewport_view(&v, 0, 0, 4, 2, IRODORI_COLOR_16, out, sizeof out) >= 0);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[91mone " ESC "[0m" ESC "[2;1H" ESC "[91mtwo " ESC "[0m");
    IT_CHECK(ishidatami_viewport_view(&v, 0, 0, 4, 2, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK_STR(out, ESC "[1;1Hone " ESC "[2;1Htwo ");
}

TEST(malformed_colours_fall_back_to_the_default_without_breaking_the_view)
{
    char out[256];
    IrodoriStyle s = irodori_style_plain();

    s.fg = 0x7F000001u; /* unknown tag: treated as the default colour */
    s.attrs = IRODORI_ATTR_BOLD;
    list_with(s, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1m> abc " ESC "[0m");
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(list_rgb_foreground_is_degraded_at_every_level),
        IT_CASE(list_rgb_background_and_attributes_survive_the_degrade),
        IT_CASE(indexed_256_colours_degrade_to_the_16_base_colours),
        IT_CASE(base_colours_and_default_styles_are_not_changed_by_the_degrade),
        IT_CASE(a_widget_at_a_level_equals_the_degraded_style_at_true_colour),
        IT_CASE(confirm_styles_are_degraded),
        IT_CASE(input_text_and_caret_styles_are_degraded),
        IT_CASE(viewport_text_style_is_degraded_and_none_emits_no_colour),
        IT_CASE(malformed_colours_fall_back_to_the_default_without_breaking_the_view),
    };
    return it_main("test_degrade", cases, sizeof cases / sizeof cases[0], argc, argv);
}
