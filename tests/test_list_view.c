/* List widget: view (region rendering, clipping, scrolling, styles, buffer handling). */
#include <ishidatami/list.h>

#include "ishidatami_test.h"

static const char *const k_items3[] = {"alpha", "beta", "gamma"};

/* UTF-8 spelled out in bytes so the test does not depend on the source encoding. */
#define NICHI "\xE6\x97\xA5"   /* U+65E5, width 2 */
#define HON   "\xE6\x9C\xAC"   /* U+672C, width 2 */
#define GO    "\xE8\xAA\x9E"   /* U+8A9E, width 2 */

static int render(const IshidatamiList *l, int x, int y, int w, int h, irodori_color_level lv, char *buf,
                  size_t cap)
{
    return ishidatami_list_view(l, x, y, w, h, lv, buf, cap);
}

TEST(plain_view_golden_at_color_none)
{
    IshidatamiList l;
    char out[512];
    int n;

    ishidatami_list_init(&l, k_items3, 3);
    n = render(&l, 0, 0, 8, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> alpha " ESC "[2;1H  beta  " ESC "[3;1H  gamma ");
    IT_CHECK_EQ(n, (int)strlen(out));
}

TEST(region_origin_is_applied_to_every_row)
{
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, k_items3, 3);
    render(&l, 4, 2, 7, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[3;5H> alpha" ESC "[4;5H  beta ");
}

TEST(cursor_marker_follows_the_cursor)
{
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, k_items3, 3);
    l.cursor = 1;
    render(&l, 0, 0, 7, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H  alpha" ESC "[2;1H> beta " ESC "[3;1H  gamma");
}

TEST(rows_below_the_last_item_are_blank)
{
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, k_items3, 3);
    render(&l, 0, 0, 6, 5, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> alph" ESC "[2;1H  beta" ESC "[3;1H  gamm" ESC "[4;1H      " ESC "[5;1H      ");
}

TEST(empty_list_renders_blank_rows)
{
    IshidatamiList l;
    char out[128];

    ishidatami_list_init(&l, NULL, 0);
    IT_CHECK_EQ(render(&l, 1, 1, 3, 2, IRODORI_COLOR_NONE, out, sizeof out), (int)strlen(out));
    IT_CHECK_STR(out, ESC "[2;2H   " ESC "[3;2H   ");
}

TEST(view_scrolls_to_keep_the_cursor_inside_the_height)
{
    static const char *const items[] = {"i0", "i1", "i2", "i3", "i4", "i5", "i6", "i7", "i8", "i9"};
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, items, 10);
    l.cursor = 9; /* offset left at 0 on purpose: view must still show the cursor */
    render(&l, 0, 0, 5, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H  i7 " ESC "[2;1H  i8 " ESC "[3;1H> i9 ");
    l.cursor = 0;
    l.offset = 5; /* stale offset below the cursor is pulled back */
    render(&l, 0, 0, 5, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> i0 " ESC "[2;1H  i1 " ESC "[3;1H  i2 ");
}

TEST(view_honours_the_retained_offset)
{
    static const char *const items[] = {"i0", "i1", "i2", "i3", "i4", "i5"};
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, items, 6);
    l.offset = 2;
    l.cursor = 3;
    render(&l, 0, 0, 5, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H  i2 " ESC "[2;1H> i3 " ESC "[3;1H  i4 ");
}

TEST(long_text_is_clipped_to_the_width)
{
    static const char *const items[] = {"abcdefghij"};
    IshidatamiList l;
    char out[128];

    ishidatami_list_init(&l, items, 1);
    render(&l, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abcd");
    render(&l, 0, 0, 12, 1, IRODORI_COLOR_NONE, out, sizeof out); /* exact fit */
    IT_CHECK_STR(out, ESC "[1;1H> abcdefghij");
    render(&l, 0, 0, 1, 1, IRODORI_COLOR_NONE, out, sizeof out); /* narrower than the marker */
    IT_CHECK_STR(out, ESC "[1;1H>");
}

TEST(wide_characters_are_clipped_by_display_width)
{
    static const char *const items[] = {NICHI HON GO "abc"};
    IshidatamiList l;
    char out[256];

    ishidatami_list_init(&l, items, 1);
    render(&l, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, sizeof out); /* 2 + 6 columns = 3 wide chars */
    IT_CHECK_STR(out, ESC "[1;1H> " NICHI HON GO);
    render(&l, 0, 0, 7, 1, IRODORI_COLOR_NONE, out, sizeof out); /* 5 columns: a wide char is never split */
    IT_CHECK_STR(out, ESC "[1;1H> " NICHI HON " ");
    render(&l, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out); /* one column left: padded, not cut */
    IT_CHECK_STR(out, ESC "[1;1H>  ");
    render(&l, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> " NICHI HON GO "ab"); /* 2 + 6 + 2 columns: "abc" is cut after "ab" */
}

TEST(combining_marks_stay_with_their_base)
{
    static const char *const items[] = {"e\xCC\x81x"}; /* e + U+0301, x */
    IshidatamiList l;
    char out[128];

    ishidatami_list_init(&l, items, 1);
    render(&l, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> e\xCC\x81x");
    render(&l, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> e\xCC\x81");
}

TEST(control_characters_and_invalid_utf8_are_sanitized)
{
    static const char *const items[] = {"a" ESC "[31mb", "x\ty\n", "p\xFF" "q", "r\xC3"};
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, items, 4);
    render(&l, 0, 0, 8, 4, IRODORI_COLOR_NONE, out, sizeof out);
    /* ESC / TAB / LF dropped (the text stays inert); each invalid byte becomes U+FFFD (1 column) */
    IT_CHECK_STR(out, ESC "[1;1H> a[31mb" ESC "[2;1H  xy    " ESC "[3;1H  p\xEF\xBF\xBDq   " ESC "[4;1H  r\xEF\xBF\xBD    ");
    {
        const char *p = out;
        int escapes = 0;

        for (; *p != '\0'; p++) {
            escapes += (*p == 0x1b);
        }
        IT_CHECK_EQ(escapes, 4); /* only the positioning escapes remain: one per row */
    }
}

TEST(null_item_entry_is_an_empty_row)
{
    static const char *const items[] = {"a", NULL, "c"};
    IshidatamiList l;
    char out[128];

    ishidatami_list_init(&l, items, 3);
    l.cursor = 1;
    render(&l, 0, 0, 4, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H  a " ESC "[2;1H>   " ESC "[3;1H  c ");
}

TEST(styled_golden_at_color_16)
{
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, k_items3, 3);
    render(&l, 0, 0, 8, 2, IRODORI_COLOR_16, out, sizeof out);
    /* cursor row: reverse + cyan (7;36), padded inside the style so it is a solid bar */
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[7;36m> alpha " ESC "[0m" ESC "[2;1H  beta  ");
}

TEST(styled_levels_256_and_truecolor_match_for_indexed_colors)
{
    IshidatamiList l;
    char a[512];
    char b[512];

    ishidatami_list_init(&l, k_items3, 3);
    render(&l, 0, 0, 8, 3, IRODORI_COLOR_256, a, sizeof a);
    render(&l, 0, 0, 8, 3, IRODORI_COLOR_TRUE, b, sizeof b);
    IT_CHECK_STR(a, b);
    IT_CHECK(strstr(a, ESC "[7;36m> alpha ") != NULL);
}

TEST(custom_styles_are_used_and_degraded_to_the_level)
{
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, k_items3, 3);
    l.item_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_ITALIC);
    l.cursor_style = irodori_style_with_fg(irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_BOLD),
                                           irodori_color_rgb(1, 2, 3));
    render(&l, 0, 0, 6, 2, IRODORI_COLOR_TRUE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1;38;2;1;2;3m> alph" ESC "[0m" ESC "[2;1H" ESC "[3m  beta" ESC "[0m");
    /* Irodori >= v0.2.0 degrades the style: rgb(1,2,3) is nearest to base colour 0 (black) at 16 colours
     * (Irodori v0.1.0 omitted it), and to palette entry 16 (the cube's black) at 256 colours */
    render(&l, 0, 0, 6, 2, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1;30m> alph" ESC "[0m" ESC "[2;1H" ESC "[3m  beta" ESC "[0m");
    render(&l, 0, 0, 6, 2, IRODORI_COLOR_256, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1;38;5;16m> alph" ESC "[0m" ESC "[2;1H" ESC "[3m  beta" ESC "[0m");
    render(&l, 0, 0, 6, 2, IRODORI_COLOR_NONE, out, sizeof out); /* no colour, no attributes at all */
    IT_CHECK_STR(out, ESC "[1;1H> alph" ESC "[2;1H  beta");
}

TEST(unfocused_cursor_row_uses_the_blur_style)
{
    IshidatamiList l;
    char out[512];

    ishidatami_list_init(&l, k_items3, 3);
    l.focused = false;
    render(&l, 0, 0, 8, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[2m> alpha " ESC "[0m");
    render(&l, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, sizeof out); /* the marker still shows it */
    IT_CHECK_STR(out, ESC "[1;1H> alpha ");
}

TEST(size_query_matches_the_rendered_length)
{
    IshidatamiList l;
    char out[512];
    int need;

    ishidatami_list_init(&l, k_items3, 3);
    need = render(&l, 0, 0, 8, 3, IRODORI_COLOR_16, NULL, 0);
    IT_CHECK_EQ(render(&l, 0, 0, 8, 3, IRODORI_COLOR_16, out, sizeof out), need);
    IT_CHECK_EQ((int)strlen(out), need);
}

TEST(small_buffer_fails_all_or_nothing)
{
    IshidatamiList l;
    char out[512];
    char tiny[8];
    int need;

    ishidatami_list_init(&l, k_items3, 3);
    need = render(&l, 0, 0, 8, 3, IRODORI_COLOR_NONE, NULL, 0);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(&l, 0, 0, 8, 3, IRODORI_COLOR_NONE, out, (size_t)need), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(out[0], '\0');
    IT_CHECK_EQ(render(&l, 0, 0, 8, 3, IRODORI_COLOR_NONE, out, (size_t)need + 1), need); /* exact fit */
    memset(tiny, 'Z', sizeof tiny);
    IT_CHECK_EQ(render(&l, 0, 0, 8, 3, IRODORI_COLOR_NONE, tiny, sizeof tiny), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(tiny[0], '\0');
}

TEST(zero_sized_region_draws_nothing)
{
    IshidatamiList l;
    char out[64];

    ishidatami_list_init(&l, k_items3, 3);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(&l, 0, 0, 0, 3, IRODORI_COLOR_NONE, out, sizeof out), 0);
    IT_CHECK_STR(out, "");
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(&l, 0, 0, 5, 0, IRODORI_COLOR_NONE, out, sizeof out), 0);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&l, 0, 0, 5, 0, IRODORI_COLOR_NONE, NULL, 0), 0);
}

TEST(invalid_arguments_are_rejected)
{
    IshidatamiList l;
    char out[64];

    ishidatami_list_init(&l, k_items3, 3);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(NULL, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&l, -1, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, -1, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, 0, -5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, 0, 5, -1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, ISHIDATAMI_MAX_COORD + 1, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH + 1, 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, 0, 5, ISHIDATAMI_MAX_VIEW_HEIGHT + 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, 0, 5, 1, (irodori_color_level)9, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, 0, 5, 1, IRODORI_COLOR_NONE, NULL, 10), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&l, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, 0), ISHIDATAMI_ERR_ARG);
}

TEST(inconsistent_state_is_reported)
{
    IshidatamiList l;
    char out[64];

    ishidatami_list_init(&l, k_items3, 3);
    l.cursor = 7;
    IT_CHECK_EQ(render(&l, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
    IT_CHECK_STR(out, "");
    ishidatami_list_init(&l, k_items3, 3);
    l.items = NULL;
    IT_CHECK_EQ(render(&l, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
}

TEST(view_is_pure_and_repeatable)
{
    IshidatamiList l;
    IshidatamiList before;
    char a[512];
    char b[512];

    ishidatami_list_init(&l, k_items3, 3);
    l.cursor = 2;
    memcpy(&before, &l, sizeof l);
    render(&l, 3, 1, 9, 3, IRODORI_COLOR_16, a, sizeof a);
    render(&l, 3, 1, 9, 3, IRODORI_COLOR_16, b, sizeof b);
    IT_CHECK_STR(a, b);
    IT_CHECK(memcmp(&before, &l, sizeof l) == 0);
}

TEST(widest_region_is_accepted)
{
    static char big[ISHIDATAMI_MAX_VIEW_WIDTH * 4 + 256];
    static const char *const items[] = {"x"};
    IshidatamiList l;
    int n;

    ishidatami_list_init(&l, items, 1);
    n = render(&l, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH, 1, IRODORI_COLOR_16, big, sizeof big);
    IT_CHECK(n > ISHIDATAMI_MAX_VIEW_WIDTH);
    IT_CHECK_EQ(n, (int)strlen(big));
}

/* Regression: padding is written in 32-column chunks; rows around that boundary must be exactly
 * as wide as requested and must never contain a NUL byte (found with GCC 15, which rejects an
 * unterminated 32-char array initializer). */
TEST(blank_rows_are_exact_around_the_chunk_boundary)
{
    static const int widths[] = {31, 32, 33, 64, 65, 100};
    static char out[512];
    static const char *const items[] = {"x"};
    IshidatamiList l;
    size_t i;

    ishidatami_list_init(&l, items, 1);
    for (i = 0; i < sizeof widths / sizeof widths[0]; i++) {
        const int w = widths[i];
        const char *row2;
        int n = render(&l, 0, 0, w, 2, IRODORI_COLOR_NONE, out, sizeof out);
        int spaces = 0;

        IT_CHECK_EQ(n, (int)strlen(out));
        row2 = strstr(out, ESC "[2;1H");
        IT_CHECK(row2 != NULL);
        for (row2 += 6; *row2 != '\0'; row2++) {
            IT_CHECK(*row2 == ' ');
            spaces++;
        }
        IT_CHECK_EQ(spaces, w);
    }
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(plain_view_golden_at_color_none),
        IT_CASE(region_origin_is_applied_to_every_row),
        IT_CASE(cursor_marker_follows_the_cursor),
        IT_CASE(rows_below_the_last_item_are_blank),
        IT_CASE(empty_list_renders_blank_rows),
        IT_CASE(view_scrolls_to_keep_the_cursor_inside_the_height),
        IT_CASE(view_honours_the_retained_offset),
        IT_CASE(long_text_is_clipped_to_the_width),
        IT_CASE(wide_characters_are_clipped_by_display_width),
        IT_CASE(combining_marks_stay_with_their_base),
        IT_CASE(control_characters_and_invalid_utf8_are_sanitized),
        IT_CASE(null_item_entry_is_an_empty_row),
        IT_CASE(styled_golden_at_color_16),
        IT_CASE(styled_levels_256_and_truecolor_match_for_indexed_colors),
        IT_CASE(custom_styles_are_used_and_degraded_to_the_level),
        IT_CASE(unfocused_cursor_row_uses_the_blur_style),
        IT_CASE(size_query_matches_the_rendered_length),
        IT_CASE(small_buffer_fails_all_or_nothing),
        IT_CASE(zero_sized_region_draws_nothing),
        IT_CASE(invalid_arguments_are_rejected),
        IT_CASE(inconsistent_state_is_reported),
        IT_CASE(view_is_pure_and_repeatable),
        IT_CASE(widest_region_is_accepted),
        IT_CASE(blank_rows_are_exact_around_the_chunk_boundary),
    };
    return it_main("test_list_view", cases, sizeof cases / sizeof cases[0], argc, argv);
}
