/* Input widget: view (region rendering, caret, scrolling, clipping, styles, buffer handling). */
#include <ishidatami/input.h>

#include "ishidatami_test.h"

#define EACUTE "\xC3\xA9"
#define NICHI  "\xE6\x97\xA5"   /* U+65E5, width 2 */
#define HON    "\xE6\x9C\xAC"   /* U+672C, width 2 */
#define GO     "\xE8\xAA\x9E"   /* U+8A9E, width 2 */
#define ACUTE  "\xCC\x81"       /* U+0301, width 0 */

static int render(const IshidatamiInput *in, int x, int y, int w, int h, irodori_color_level lv, char *buf,
                  size_t cap)
{
    return ishidatami_input_view(in, x, y, w, h, lv, buf, cap);
}

/* An input holding `text` with the caret at the end. */
static void make(IshidatamiInput *in, char *buf, size_t cap, const char *text, bool focused)
{
    IT_CHECK_EQ(ishidatami_input_init(in, buf, cap), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_input_set_text(in, text), ISHIDATAMI_OK);
    in->focused = focused;
}

TEST(unfocused_text_golden_at_color_none)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];
    int n;

    make(&in, buf, sizeof buf, "abc", false);
    n = render(&in, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Habc   "); /* no caret, the terminal cursor is not moved */
    IT_CHECK_EQ(n, (int)strlen(out));
}

TEST(focused_caret_at_the_end_is_a_blank_cell_and_parks_the_cursor)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "abc", true);
    render(&in, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Habc   " ESC "[1;4H");
    render(&in, 0, 0, 6, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Habc" ESC "[7;36m " ESC "[0m  " ESC "[1;4H");
}

TEST(focused_caret_in_the_middle_styles_the_character_under_it)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "abc", true);
    in.cursor = 1;
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha" ESC "[7;36mb" ESC "[0mc  " ESC "[1;2H");
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out); /* no markup: only the cursor move */
    IT_CHECK_STR(out, ESC "[1;1Habc  " ESC "[1;2H");
}

TEST(region_origin_is_applied_to_the_row_and_the_cursor_move)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "ab", true);
    render(&in, 4, 2, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[3;5Hab   " ESC "[3;7H");
}

TEST(extra_rows_are_blank)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "ab", false);
    render(&in, 0, 0, 3, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hab " ESC "[2;1H   " ESC "[3;1H   ");
}

TEST(empty_input_shows_a_placeholder_when_unfocused)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "", false);
    render(&in, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H      "); /* no placeholder: blank */
    in.placeholder = "name";
    render(&in, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hname  ");
    render(&in, 0, 0, 6, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[2mname" ESC "[0m  "); /* dim */
    render(&in, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out); /* clipped like text */
    IT_CHECK_STR(out, ESC "[1;1Hnam");
}

TEST(empty_focused_input_puts_the_caret_on_the_first_placeholder_character)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "", true);
    render(&in, 0, 0, 3, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[7;36m " ESC "[0m  " ESC "[1;1H");
    in.placeholder = "name";
    render(&in, 0, 0, 6, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[7;36mn" ESC "[0m" ESC "[2mame" ESC "[0m  " ESC "[1;1H");
    render(&in, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hname  " ESC "[1;1H");
}

TEST(long_text_scrolls_to_keep_the_caret_visible)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "abcdefghij", true);
    IT_CHECK_EQ(in.scroll, 0); /* the app never told the width: view works it out itself */
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hghij " ESC "[1;5H");
    in.cursor = 0;
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Habcde" ESC "[1;1H");
    in.cursor = 5;
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out); /* caret on "f": window "bcdef" */
    IT_CHECK_STR(out, ESC "[1;1Hbcdef" ESC "[1;5H");
}

TEST(retained_scroll_is_honoured_and_unfocused_shows_the_beginning)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "abcdefghij", true);
    ishidatami_input_set_width(&in, 5);
    IT_CHECK_EQ(in.scroll, 6);
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hghij " ESC "[1;5H");
    in.focused = false;
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Habcde");
}

TEST(wide_characters_are_never_split)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "a" NICHI HON, false);
    render(&in, 0, 0, 7, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha" NICHI HON "  ");
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out); /* 1 column left for a 2-column char */
    IT_CHECK_STR(out, ESC "[1;1Ha" NICHI " ");
    render(&in, 0, 0, 2, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha ");
}

TEST(wide_caret_cell_and_scrolling_by_display_width)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, NICHI HON GO, true);
    render(&in, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" NICHI HON GO "  " ESC "[1;7H");
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out); /* the first character scrolls out */
    IT_CHECK_STR(out, ESC "[1;1H" HON GO " " ESC "[1;5H");
    in.cursor = 3; /* on the second character */
    render(&in, 0, 0, 8, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" NICHI ESC "[7;36m" HON ESC "[0m" GO "  " ESC "[1;3H");
}

TEST(combining_marks_are_drawn_with_their_base)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "e" ACUTE "x", true);
    in.cursor = 0;
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1He" ACUTE "x  " ESC "[1;1H");
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[7;36me" ACUTE ESC "[0mx  " ESC "[1;1H"); /* the whole cluster is the caret */
    in.cursor = 3;
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1He" ACUTE "x  " ESC "[1;2H"); /* 1 column for the accented letter */
}

TEST(control_characters_and_invalid_utf8_in_the_buffer_are_sanitized)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];
    const char *p;
    int escapes = 0;

    IT_CHECK_EQ(ishidatami_input_init(&in, buf, sizeof buf), ISHIDATAMI_OK);
    strcpy(buf, "a" ESC "[31mb\xFF" "c"); /* hand-written, bypassing the checks of update / set_text */
    in.len = strlen(buf);
    in.cursor = in.len;
    in.focused = false;
    render(&in, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha[31mb\xEF\xBF\xBD" "c  "); /* ESC dropped, 0xFF shown as U+FFFD */
    for (p = out; *p != '\0'; p++) {
        escapes += (*p == 0x1b);
    }
    IT_CHECK_EQ(escapes, 1); /* only the positioning escape */
}

TEST(styled_goldens_at_every_level)
{
    IshidatamiInput in;
    char buf[32];
    char a[256];
    char b[256];

    make(&in, buf, sizeof buf, "ab", false);
    in.text_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_BOLD);
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_16, a, sizeof a);
    IT_CHECK_STR(a, ESC "[1;1H" ESC "[1mab" ESC "[0m  ");
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_NONE, a, sizeof a);
    IT_CHECK_STR(a, ESC "[1;1Hab  ");
    in.focused = true;
    in.cursor_style = irodori_style_with_bg(irodori_style_plain(), irodori_color_rgb(1, 2, 3));
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_TRUE, a, sizeof a);
    IT_CHECK_STR(a, ESC "[1;1H" ESC "[1mab" ESC "[0m" ESC "[48;2;1;2;3m " ESC "[0m " ESC "[1;3H");
    in.cursor_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(2));
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_256, a, sizeof a);
    render(&in, 0, 0, 4, 1, IRODORI_COLOR_TRUE, b, sizeof b);
    IT_CHECK_STR(a, b); /* indexed colours are the same at 256 and true colour */
}

TEST(size_query_matches_the_rendered_length)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];
    int need;

    make(&in, buf, sizeof buf, "hello", true);
    need = render(&in, 0, 0, 8, 2, IRODORI_COLOR_16, NULL, 0);
    IT_CHECK(need > 0);
    IT_CHECK_EQ(render(&in, 0, 0, 8, 2, IRODORI_COLOR_16, out, sizeof out), need);
    IT_CHECK_EQ((int)strlen(out), need);
}

TEST(small_buffer_fails_all_or_nothing)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];
    char tiny[6];
    int need;

    make(&in, buf, sizeof buf, "hello", true);
    need = render(&in, 0, 0, 8, 1, IRODORI_COLOR_NONE, NULL, 0);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(&in, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, (size_t)need), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(out[0], '\0');
    IT_CHECK_EQ(render(&in, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, (size_t)need + 1), need); /* exact fit */
    memset(tiny, 'Z', sizeof tiny);
    IT_CHECK_EQ(render(&in, 0, 0, 8, 1, IRODORI_COLOR_NONE, tiny, sizeof tiny), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(tiny[0], '\0');
}

TEST(zero_sized_regions_draw_nothing_and_bad_arguments_fail)
{
    IshidatamiInput in;
    char buf[32];
    char out[64] = "junk";

    make(&in, buf, sizeof buf, "x", true);
    IT_CHECK_EQ(render(&in, 0, 0, 0, 1, IRODORI_COLOR_NONE, out, sizeof out), 0);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&in, 0, 0, 5, 0, IRODORI_COLOR_NONE, NULL, 0), 0);
    IT_CHECK_EQ(render(NULL, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&in, -1, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&in, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH + 1, 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&in, 0, 0, 5, 1, (irodori_color_level)99, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, 0), ISHIDATAMI_ERR_ARG); /* dst without size */
    IT_CHECK_EQ(render(&in, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH, 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_BUFFER); /* the maximum width is accepted, it just does not fit here */
}

TEST(inconsistent_struct_is_a_state_error)
{
    IshidatamiInput in;
    char buf[32];
    char out[64];

    make(&in, buf, sizeof buf, "abc", true);
    in.cursor = 10;
    IT_CHECK_EQ(render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
    IT_CHECK_STR(out, "");
    in.cursor = 3;
    in.buf = NULL;
    IT_CHECK_EQ(render(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
}

TEST(view_does_not_modify_the_widget)
{
    IshidatamiInput in;
    char buf[32];
    char out[256];

    make(&in, buf, sizeof buf, "abcdefghij", true);
    render(&in, 0, 0, 5, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_EQ(in.len, 10);
    IT_CHECK_EQ(in.cursor, 10);
    IT_CHECK_EQ(in.scroll, 0); /* view does not retain its own scrolling */
    IT_CHECK_STR(buf, "abcdefghij");
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(unfocused_text_golden_at_color_none),
        IT_CASE(focused_caret_at_the_end_is_a_blank_cell_and_parks_the_cursor),
        IT_CASE(focused_caret_in_the_middle_styles_the_character_under_it),
        IT_CASE(region_origin_is_applied_to_the_row_and_the_cursor_move),
        IT_CASE(extra_rows_are_blank),
        IT_CASE(empty_input_shows_a_placeholder_when_unfocused),
        IT_CASE(empty_focused_input_puts_the_caret_on_the_first_placeholder_character),
        IT_CASE(long_text_scrolls_to_keep_the_caret_visible),
        IT_CASE(retained_scroll_is_honoured_and_unfocused_shows_the_beginning),
        IT_CASE(wide_characters_are_never_split),
        IT_CASE(wide_caret_cell_and_scrolling_by_display_width),
        IT_CASE(combining_marks_are_drawn_with_their_base),
        IT_CASE(control_characters_and_invalid_utf8_in_the_buffer_are_sanitized),
        IT_CASE(styled_goldens_at_every_level),
        IT_CASE(size_query_matches_the_rendered_length),
        IT_CASE(small_buffer_fails_all_or_nothing),
        IT_CASE(zero_sized_regions_draw_nothing_and_bad_arguments_fail),
        IT_CASE(inconsistent_struct_is_a_state_error),
        IT_CASE(view_does_not_modify_the_widget),
    };
    return it_main("test_input_view", cases, sizeof cases / sizeof cases[0], argc, argv);
}
