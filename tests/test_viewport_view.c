/* Viewport widget: view (region rendering, scrolling, clipping on both edges, styles, buffers). */
#include <ishidatami/viewport.h>

#include "ishidatami_test.h"

#define NICHI "\xE6\x97\xA5" /* U+65E5, width 2 */
#define HON   "\xE6\x9C\xAC" /* U+672C, width 2 */
#define GO    "\xE8\xAA\x9E" /* U+8A9E, width 2 */
#define ACUTE "\xCC\x81"     /* U+0301, width 0 */

static const char k_five[] = "line1\nline2\nline3\nline4\nline5";

static int render(const IshidatamiViewport *v, int x, int y, int w, int h, irodori_color_level lv, char *buf,
                  size_t cap)
{
    return ishidatami_viewport_view(v, x, y, w, h, lv, buf, cap);
}

static void make(IshidatamiViewport *v, const char *text)
{
    IT_CHECK_EQ(ishidatami_viewport_init(v, text), ISHIDATAMI_OK);
}

TEST(plain_view_golden_at_color_none)
{
    IshidatamiViewport v;
    char out[256];
    int n;

    make(&v, k_five);
    n = render(&v, 0, 0, 7, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hline1  " ESC "[2;1Hline2  " ESC "[3;1Hline3  ");
    IT_CHECK_EQ(n, (int)strlen(out));
}

TEST(region_origin_is_applied_to_every_row)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, k_five);
    render(&v, 4, 2, 6, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[3;5Hline1 " ESC "[4;5Hline2 ");
}

TEST(view_shows_the_lines_from_top)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, k_five);
    ishidatami_viewport_set_size(&v, 5, 3);
    ishidatami_viewport_scroll_to(&v, 2, 0);
    render(&v, 0, 0, 5, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hline3" ESC "[2;1Hline4" ESC "[3;1Hline5");
    ishidatami_viewport_scroll_to(&v, 1, 0);
    render(&v, 0, 0, 5, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hline2" ESC "[2;1Hline3");
}

TEST(rows_below_the_last_line_are_blank)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, "a\nb");
    render(&v, 0, 0, 3, 4, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha  " ESC "[2;1Hb  " ESC "[3;1H   " ESC "[4;1H   ");
}

TEST(empty_text_renders_blank_rows)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, "");
    IT_CHECK_EQ(render(&v, 1, 1, 3, 2, IRODORI_COLOR_NONE, out, sizeof out), (int)strlen(out));
    IT_CHECK_STR(out, ESC "[2;2H   " ESC "[3;2H   ");
}

TEST(a_top_past_the_end_is_clamped_for_drawing_only)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, k_five);
    ishidatami_viewport_scroll_to(&v, 4, 0); /* height unknown: the last line may be at the top */
    IT_CHECK_EQ(v.top, 4);
    render(&v, 0, 0, 5, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hline3" ESC "[2;1Hline4" ESC "[3;1Hline5"); /* no blank rows */
    IT_CHECK_EQ(v.top, 4);
}

TEST(long_lines_are_clipped_to_the_width)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, "abcdefghij");
    render(&v, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Habcd");
    render(&v, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out); /* exact fit */
    IT_CHECK_STR(out, ESC "[1;1Habcdefghij");
    render(&v, 0, 0, 12, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Habcdefghij  ");
    render(&v, 0, 0, 1, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha");
}

TEST(horizontal_scroll_skips_columns_and_is_clamped_when_drawing)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, "0123456789\nab");
    v.left = 3;
    render(&v, 0, 0, 4, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H3456" ESC "[2;1H    "); /* "ab" is wholly left of the window */
    v.left = 10;
    render(&v, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out); /* never past the widest line */
    IT_CHECK_STR(out, ESC "[1;1H6789");
    IT_CHECK_EQ(v.left, 10);
}

TEST(wide_characters_are_never_split_at_the_right_edge)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, NICHI HON GO "abc");
    render(&v, 0, 0, 9, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" NICHI HON GO "abc");
    render(&v, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out); /* 1 column left for a 2-column char */
    IT_CHECK_STR(out, ESC "[1;1H" NICHI HON " ");
    render(&v, 0, 0, 1, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H ");
}

TEST(wide_characters_cut_by_the_left_edge_become_blanks)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, NICHI HON GO "abc");
    v.left = 1; /* the right half of the first character is visible */
    render(&v, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H " HON GO "abc");
    v.left = 2; /* clean boundary */
    render(&v, 0, 0, 7, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" HON GO "abc");
    v.left = 3; /* the right half of the second */
    render(&v, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H " GO "ab");
}

TEST(combining_marks_stay_with_their_base_when_scrolling)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, "e" ACUTE "xyz");
    render(&v, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1He" ACUTE "xy");
    v.left = 1; /* the base scrolled out: its accent goes with it */
    render(&v, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hxyz");
}

TEST(control_characters_and_invalid_utf8_are_sanitized)
{
    IshidatamiViewport v;
    char out[256];
    const char *p;
    int escapes = 0;

    make(&v, "a\tb\r\nc" ESC "[1mz\np\xFF" "q");
    render(&v, 0, 0, 6, 3, IRODORI_COLOR_NONE, out, sizeof out);
    /* TAB, CR and ESC dropped (the text stays inert); the invalid byte is U+FFFD (1 column) */
    IT_CHECK_STR(out, ESC "[1;1Hab    " ESC "[2;1Hc[1mz " ESC "[3;1Hp\xEF\xBF\xBDq   ");
    for (p = out; *p != '\0'; p++) {
        escapes += (*p == 0x1b);
    }
    IT_CHECK_EQ(escapes, 3); /* only the positioning escapes: one per row */
}

TEST(blank_lines_and_crlf_line_endings)
{
    IshidatamiViewport v;
    char out[256];

    make(&v, "a\n\nb");
    render(&v, 0, 0, 2, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha " ESC "[2;1H  " ESC "[3;1Hb ");
    make(&v, "a\r\nb\r\n");
    IT_CHECK_EQ(v.lines, 2);
    render(&v, 0, 0, 2, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha " ESC "[2;1Hb " ESC "[3;1H  ");
}

TEST(styled_golden_covers_the_whole_row_and_matches_at_256_and_truecolor)
{
    IshidatamiViewport v;
    char a[256];
    char b[256];

    make(&v, "a\nb");
    v.text_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_BOLD);
    render(&v, 0, 0, 3, 3, IRODORI_COLOR_16, a, sizeof a);
    IT_CHECK_STR(a, ESC "[1;1H" ESC "[1ma  " ESC "[0m" ESC "[2;1H" ESC "[1mb  " ESC "[0m" ESC "[3;1H   ");
    render(&v, 0, 0, 3, 3, IRODORI_COLOR_NONE, a, sizeof a);
    IT_CHECK_STR(a, ESC "[1;1Ha  " ESC "[2;1Hb  " ESC "[3;1H   ");
    v.text_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_indexed(2));
    render(&v, 0, 0, 3, 2, IRODORI_COLOR_256, a, sizeof a);
    render(&v, 0, 0, 3, 2, IRODORI_COLOR_TRUE, b, sizeof b);
    IT_CHECK_STR(a, b);
}

TEST(focus_does_not_change_the_picture)
{
    IshidatamiViewport v;
    char a[256];
    char b[256];

    make(&v, k_five);
    render(&v, 0, 0, 6, 3, IRODORI_COLOR_16, a, sizeof a);
    v.focused = false;
    render(&v, 0, 0, 6, 3, IRODORI_COLOR_16, b, sizeof b);
    IT_CHECK_STR(a, b);
}

TEST(size_query_matches_the_rendered_length)
{
    IshidatamiViewport v;
    char out[512];
    int need;

    make(&v, k_five);
    need = render(&v, 0, 0, 8, 4, IRODORI_COLOR_16, NULL, 0);
    IT_CHECK(need > 0);
    IT_CHECK_EQ(render(&v, 0, 0, 8, 4, IRODORI_COLOR_16, out, sizeof out), need);
    IT_CHECK_EQ((int)strlen(out), need);
}

TEST(small_buffer_fails_all_or_nothing)
{
    IshidatamiViewport v;
    char out[512];
    char tiny[8];
    int need;

    make(&v, k_five);
    need = render(&v, 0, 0, 8, 3, IRODORI_COLOR_NONE, NULL, 0);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(&v, 0, 0, 8, 3, IRODORI_COLOR_NONE, out, (size_t)need), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(out[0], '\0');
    IT_CHECK_EQ(render(&v, 0, 0, 8, 3, IRODORI_COLOR_NONE, out, (size_t)need + 1), need); /* exact fit */
    memset(tiny, 'Z', sizeof tiny);
    IT_CHECK_EQ(render(&v, 0, 0, 8, 3, IRODORI_COLOR_NONE, tiny, sizeof tiny), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(tiny[0], '\0');
}

TEST(zero_sized_regions_draw_nothing_and_bad_arguments_fail)
{
    IshidatamiViewport v;
    char out[64] = "junk";

    make(&v, k_five);
    IT_CHECK_EQ(render(&v, 0, 0, 0, 3, IRODORI_COLOR_NONE, out, sizeof out), 0);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&v, 0, 0, 3, 0, IRODORI_COLOR_NONE, NULL, 0), 0);
    IT_CHECK_EQ(render(NULL, 0, 0, 3, 3, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&v, 0, -1, 3, 3, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&v, 0, 0, 3, ISHIDATAMI_MAX_VIEW_HEIGHT + 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&v, ISHIDATAMI_MAX_COORD + 1, 0, 3, 3, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&v, 0, 0, 3, 3, (irodori_color_level)-1, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&v, 0, 0, 3, 3, IRODORI_COLOR_NONE, NULL, 5), ISHIDATAMI_ERR_ARG);
}

TEST(inconsistent_struct_is_a_state_error)
{
    IshidatamiViewport v;
    char out[64];

    make(&v, k_five);
    v.top = 5; /* past the last line */
    IT_CHECK_EQ(render(&v, 0, 0, 5, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
    IT_CHECK_STR(out, "");
    v.top = 0;
    v.text = NULL;
    IT_CHECK_EQ(render(&v, 0, 0, 5, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
    v.text = k_five;
    v.lines = -3;
    IT_CHECK_EQ(render(&v, 0, 0, 5, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
}

TEST(a_line_count_larger_than_the_text_draws_blank_rows)
{
    IshidatamiViewport v;
    char out[128];

    make(&v, "a\nb");
    v.lines = 6; /* hand-edited: more lines claimed than the text has */
    render(&v, 0, 0, 2, 4, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha " ESC "[2;1Hb " ESC "[3;1H  " ESC "[4;1H  ");
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(plain_view_golden_at_color_none),
        IT_CASE(region_origin_is_applied_to_every_row),
        IT_CASE(view_shows_the_lines_from_top),
        IT_CASE(rows_below_the_last_line_are_blank),
        IT_CASE(empty_text_renders_blank_rows),
        IT_CASE(a_top_past_the_end_is_clamped_for_drawing_only),
        IT_CASE(long_lines_are_clipped_to_the_width),
        IT_CASE(horizontal_scroll_skips_columns_and_is_clamped_when_drawing),
        IT_CASE(wide_characters_are_never_split_at_the_right_edge),
        IT_CASE(wide_characters_cut_by_the_left_edge_become_blanks),
        IT_CASE(combining_marks_stay_with_their_base_when_scrolling),
        IT_CASE(control_characters_and_invalid_utf8_are_sanitized),
        IT_CASE(blank_lines_and_crlf_line_endings),
        IT_CASE(styled_golden_covers_the_whole_row_and_matches_at_256_and_truecolor),
        IT_CASE(focus_does_not_change_the_picture),
        IT_CASE(size_query_matches_the_rendered_length),
        IT_CASE(small_buffer_fails_all_or_nothing),
        IT_CASE(zero_sized_regions_draw_nothing_and_bad_arguments_fail),
        IT_CASE(inconsistent_struct_is_a_state_error),
        IT_CASE(a_line_count_larger_than_the_text_draws_blank_rows),
    };
    return it_main("test_viewport_view", cases, sizeof cases / sizeof cases[0], argc, argv);
}
