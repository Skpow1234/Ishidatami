/* Progress widget: view (bar goldens, rounding, widths, label / percent layout, glyph sets, styles). */
#include <ishidatami/progress.h>

#include "ishidatami_test.h"
#include "view_check.h"

#define WIDE_A "\xE6\x97\xA5" /* U+65E5, width 2 */
#define WIDE_B "\xE6\x9C\xAC" /* U+672C, width 2 */

#define FULL  "\xE2\x96\x88" /* U+2588 */
#define SHADE "\xE2\x96\x91" /* U+2591 */

static int render(const IshidatamiProgress *p, int x, int y, int w, int h, irodori_color_level lv, char *buf,
                  size_t cap)
{
    return ishidatami_progress_view(p, x, y, w, h, lv, buf, cap);
}

static void make(IshidatamiProgress *p, int total, int value)
{
    IT_CHECK_EQ(ishidatami_progress_init(p, total), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_progress_set_value(p, value), ISHIDATAMI_OK);
}

TEST(golden_at_0_50_and_100_percent)
{
    IshidatamiProgress p;
    char out[256];
    int n;

    make(&p, 100, 0);
    n = render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H----------");
    IT_CHECK_EQ(n, (int)strlen(out));
    ishidatami_progress_set_value(&p, 50);
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H#####-----");
    ishidatami_progress_set_value(&p, 100);
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H##########");
}

TEST(rounding_is_down_so_the_bar_is_full_only_when_done)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 3, 1); /* 3.33 cells -> 3 */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H###-------");
    ishidatami_progress_set_value(&p, 2); /* 6.67 cells -> 6, not 7 */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H######----");
    make(&p, 100, 99); /* 9.9 cells -> 9: never full before the end */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H#########-");
    make(&p, 100, 5); /* half a cell -> 0 */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H----------");
    make(&p, 10, 5); /* an odd width: 50% of 5 cells is 2.5 -> 2 */
    render(&p, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H##---");
}

TEST(every_width_from_1_to_80_is_exact_and_monotonic)
{
    IshidatamiProgress p;
    int w;

    for (w = 1; w <= 80; w++) {
        int total;
        int prev_filled = -1;

        for (total = 1; total <= 7; total += 3) {
            int v;

            prev_filled = -1;
            for (v = 0; v <= total; v++) {
                char out[512];
                char plain[512];
                VcRow rows[1] = {0};
                int filled = 0;
                int i;

                make(&p, total, v);
                IT_CHECK(render(&p, 0, 0, w, 1, IRODORI_COLOR_NONE, out, sizeof out) > 0);
                IT_CHECK_EQ(vc_parse(out, rows, 1), 1);
                IT_CHECK_EQ(vc_cols(&rows[0]), w);
                vc_plain(&rows[0], plain, sizeof plain);
                for (i = 0; plain[i] != '\0'; i++) {
                    filled += plain[i] == '#';
                    IT_CHECK(plain[i] == '#' || plain[i] == '-');
                }
                IT_CHECK_EQ(filled, v * w / total); /* floor */
                IT_CHECK(filled >= prev_filled);
                prev_filled = filled;
            }
            IT_CHECK_EQ(prev_filled, w); /* v == total: full */
        }
    }
}

TEST(rows_equal_irodori_fit_of_the_expected_text_at_every_width)
{
    /* The widgets cut and pad with Irodori: a row never differs from irodori_fit of its own text. */
    IshidatamiProgress p;
    int w;

    for (w = 1; w <= 40; w++) {
        char out[512];
        char plain[512];
        char fitted[512];
        VcRow rows[1] = {0};

        make(&p, 100, 37);
        p.label = "Install"; /* wider than most of the regions: cut to what is left */
        p.show_percent = true;
        IT_CHECK(render(&p, 0, 0, w, 1, IRODORI_COLOR_NONE, out, sizeof out) > 0);
        IT_CHECK_EQ(vc_parse(out, rows, 1), 1);
        vc_plain(&rows[0], plain, sizeof plain);
        IT_CHECK(irodori_fit(fitted, sizeof fitted, plain, strlen(plain), w, NULL, IRODORI_ALIGN_LEFT) >= 0);
        IT_CHECK_STR(plain, fitted);
        IT_CHECK_EQ(irodori_width(plain, strlen(plain)), w);
    }
}

TEST(percent_label_is_right_aligned_in_four_columns)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 100, 0);
    p.show_percent = true;
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H---------------   0%");
    ishidatami_progress_set_value(&p, 5);
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H---------------   5%");
    ishidatami_progress_set_value(&p, 50); /* 7.5 cells of 15 -> 7 */
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H#######--------  50%");
    ishidatami_progress_set_value(&p, 99);
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H##############-  99%");
    ishidatami_progress_set_value(&p, 100);
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H############### 100%");
}

TEST(percent_label_gives_way_when_the_region_is_too_narrow)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 100, 100);
    p.show_percent = true;
    render(&p, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out); /* 1 bar column + the 5 of the label */
    IT_CHECK_STR(out, ESC "[1;1H# 100%");
    render(&p, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out); /* too narrow for both: only the bar */
    IT_CHECK_STR(out, ESC "[1;1H#####");
    render(&p, 0, 0, 1, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H#");
}

TEST(label_takes_its_own_width_or_label_width_and_is_cut_last)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 100, 50);
    p.label = "Disk";
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDisk #######--------");
    p.label_width = 8; /* a fixed block: padded, so bars line up */
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDisk     #####------");
    p.label_width = 2; /* ... or cut */
    render(&p, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDi ########---------");
    p.label_width = 0;
    p.show_percent = true;
    render(&p, 0, 0, 30, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDisk ##########----------  50%");
}

TEST(a_long_label_is_cut_to_what_the_bar_and_percent_leave)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 100, 0);
    p.label = "Disk";
    p.show_percent = true;
    render(&p, 0, 0, 9, 1, IRODORI_COLOR_NONE, out, sizeof out); /* bar 1, percent 5, label "Di" + space */
    IT_CHECK_STR(out, ESC "[1;1HDi -   0%");
    render(&p, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, sizeof out); /* "D" + space */
    IT_CHECK_STR(out, ESC "[1;1HD -   0%");
    render(&p, 0, 0, 7, 1, IRODORI_COLOR_NONE, out, sizeof out); /* no room for a label column + space */
    IT_CHECK_STR(out, ESC "[1;1H--   0%");
    p.show_percent = false;
    render(&p, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HD -");
    render(&p, 0, 0, 2, 1, IRODORI_COLOR_NONE, out, sizeof out); /* 1 label column + space would leave no bar */
    IT_CHECK_STR(out, ESC "[1;1H--");
}

TEST(wide_and_hostile_labels_are_clipped_by_display_width_and_sanitized)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 10, 5);
    p.label = WIDE_A WIDE_B; /* 4 columns */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" WIDE_A WIDE_B " ##---");
    p.label_width = 3; /* a wide character that does not fit is dropped and the cell padded */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" WIDE_A "  ###---");
    p.label_width = 0;
    p.label = "a" ESC "[2Jb\n";
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha[2Jb ##--"); /* the control characters are gone: the text is inert */
    IT_CHECK_EQ(vc_count(out, ESC "[2J"), 0);
}

TEST(block_glyph_set_uses_eighths_and_the_exact_width)
{
    IshidatamiProgress p;
    char out[512];
    int w;

    make(&p, 100, 50);
    p.glyphs = ISHIDATAMI_PROGRESS_BLOCKS;
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" FULL FULL FULL FULL FULL SHADE SHADE SHADE SHADE SHADE);
    ishidatami_progress_set_value(&p, 25); /* 2.5 cells = 2 full + a half block + 7 empty */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" FULL FULL "\xE2\x96\x8C" SHADE SHADE SHADE SHADE SHADE SHADE SHADE);
    ishidatami_progress_set_value(&p, 99); /* 9 full + 7/8: not full before the end */
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" FULL FULL FULL FULL FULL FULL FULL FULL FULL "\xE2\x96\x89");
    ishidatami_progress_set_value(&p, 100);
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" FULL FULL FULL FULL FULL FULL FULL FULL FULL FULL);
    for (w = 1; w <= 30; w++) { /* every width is exactly w columns, at every value */
        int v;

        for (v = 0; v <= 100; v += 7) {
            VcRow rows[1] = {0};

            ishidatami_progress_set_value(&p, v);
            IT_CHECK(render(&p, 0, 0, w, 1, IRODORI_COLOR_NONE, out, sizeof out) > 0);
            IT_CHECK_EQ(vc_parse(out, rows, 1), 1);
            IT_CHECK_EQ(vc_cols(&rows[0]), w);
        }
    }
}

TEST(block_glyph_set_steps_through_all_eight_partial_blocks_in_one_cell)
{
    static const char *const expected[] = {SHADE, "\xE2\x96\x8F", "\xE2\x96\x8E", "\xE2\x96\x8D", "\xE2\x96\x8C",
                                           "\xE2\x96\x8B", "\xE2\x96\x8A", "\xE2\x96\x89", FULL};
    IshidatamiProgress p;
    char out[64];
    char want[64];
    int v;

    make(&p, 8, 0);
    p.glyphs = ISHIDATAMI_PROGRESS_BLOCKS;
    for (v = 0; v <= 8; v++) {
        ishidatami_progress_set_value(&p, v);
        render(&p, 0, 0, 1, 1, IRODORI_COLOR_NONE, out, sizeof out);
        snprintf(want, sizeof want, ESC "[1;1H%s", expected[v]);
        IT_CHECK_STR(out, want);
    }
}

TEST(styles_per_color_level_golden)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 4, 2);
    render(&p, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H##--"); /* no escapes at all */
    render(&p, 0, 0, 4, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[32m##" ESC "[0m" ESC "[2m--" ESC "[0m");
    render(&p, 0, 0, 4, 1, IRODORI_COLOR_256, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[32m##" ESC "[0m" ESC "[2m--" ESC "[0m");
    render(&p, 0, 0, 4, 1, IRODORI_COLOR_TRUE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[32m##" ESC "[0m" ESC "[2m--" ESC "[0m");
}

TEST(custom_styles_are_degraded_to_the_level)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 2, 1);
    p.label = "ab";
    p.show_percent = true;
    p.fill_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_rgb(255, 0, 0));
    p.empty_style = irodori_style_with_bg(irodori_style_plain(), irodori_color_rgb(0, 255, 0));
    p.label_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_BOLD);
    p.percent_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_UNDERLINE);
    render(&p, 0, 0, 12, 1, IRODORI_COLOR_TRUE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1mab" ESC "[0m " ESC "[38;2;255;0;0m##" ESC "[0m" ESC "[48;2;0;255;0m--" ESC "[0m"
                      " " ESC "[4m 50%" ESC "[0m");
    render(&p, 0, 0, 12, 1, IRODORI_COLOR_256, out, sizeof out);
    IT_CHECK(strstr(out, ESC "[38;5;196m##" ESC "[0m" ESC "[48;5;46m--" ESC "[0m") != NULL);
    render(&p, 0, 0, 12, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK(strstr(out, ESC "[91m##" ESC "[0m" ESC "[102m--" ESC "[0m") != NULL);
    render(&p, 0, 0, 12, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Hab ##--  50%");
}

TEST(region_origin_and_extra_rows)
{
    IshidatamiProgress p;
    char out[256];
    VcRow rows[8] = {0};

    make(&p, 10, 5);
    render(&p, 4, 2, 6, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[3;5H###---" ESC "[4;5H      " ESC "[5;5H      ");
    IT_CHECK_EQ(vc_parse(out, rows, 8), 3);
    IT_CHECK_EQ(rows[2].row, 5);
}

TEST(out_of_range_value_is_drawn_clamped)
{
    IshidatamiProgress p;
    char out[256];

    make(&p, 10, 5);
    p.value = -4;
    IT_CHECK(render(&p, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1H----");
    p.value = 99;
    IT_CHECK(render(&p, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_STR(out, ESC "[1;1H####");
    p.show_percent = true;
    render(&p, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H##### 100%");
}

TEST(argument_errors_and_empty_regions)
{
    IshidatamiProgress p;
    char out[64] = "junk";

    make(&p, 10, 5);
    IT_CHECK_EQ(render(NULL, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&p, -1, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&p, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH + 1, 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&p, 0, 0, 5, 1, (irodori_color_level)9, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&p, 0, 0, 5, 1, IRODORI_COLOR_NONE, NULL, 8), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&p, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, 0), ISHIDATAMI_ERR_ARG);
    strcpy(out, "junk");
    IT_CHECK_EQ(render(&p, 0, 0, 0, 1, IRODORI_COLOR_NONE, out, sizeof out), 0);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&p, 0, 0, 5, 0, IRODORI_COLOR_NONE, out, sizeof out), 0);
    p.total = 0;
    IT_CHECK_EQ(render(&p, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
    p.total = 10;
    p.glyphs = (IshidatamiProgressGlyphs)9;
    IT_CHECK_EQ(render(&p, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
}

TEST(size_query_and_all_or_nothing_buffers)
{
    IshidatamiProgress p;
    char out[256];
    char tiny[256];
    int need;
    int cap;

    make(&p, 10, 5);
    p.show_percent = true;
    p.label = "Disk";
    need = render(&p, 0, 0, 20, 2, IRODORI_COLOR_TRUE, NULL, 0);
    IT_CHECK(need > 0);
    IT_CHECK_EQ(render(&p, 0, 0, 20, 2, IRODORI_COLOR_TRUE, out, sizeof out), need);
    IT_CHECK_EQ(strlen(out), (size_t)need);
    for (cap = 1; cap <= need; cap++) { /* any buffer that cannot hold the NUL too fails, leaving "" */
        memset(tiny, 'x', sizeof tiny);
        IT_CHECK_EQ(render(&p, 0, 0, 20, 2, IRODORI_COLOR_TRUE, tiny, (size_t)cap), ISHIDATAMI_ERR_BUFFER);
        IT_CHECK_EQ(tiny[0], '\0');
    }
    IT_CHECK_EQ(render(&p, 0, 0, 20, 2, IRODORI_COLOR_TRUE, tiny, (size_t)need + 1), need);
}

TEST(the_widest_region_works_with_either_glyph_set)
{
    static char out[40000];
    IshidatamiProgress p;
    VcRow rows[2] = {0};

    make(&p, 1000, 999);
    p.show_percent = true;
    p.label = "x";
    IT_CHECK(render(&p, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH, 1, IRODORI_COLOR_NONE, out, sizeof out) > 0);
    IT_CHECK_EQ(vc_parse(out, rows, 2), 1);
    IT_CHECK_EQ(vc_cols(&rows[0]), ISHIDATAMI_MAX_VIEW_WIDTH);
    p.glyphs = ISHIDATAMI_PROGRESS_BLOCKS;
    IT_CHECK(render(&p, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH, 1, IRODORI_COLOR_TRUE, out, sizeof out) > 0);
    IT_CHECK_EQ(vc_parse(out, rows, 2), 1);
    IT_CHECK_EQ(vc_cols(&rows[0]), ISHIDATAMI_MAX_VIEW_WIDTH);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(golden_at_0_50_and_100_percent),
        IT_CASE(rounding_is_down_so_the_bar_is_full_only_when_done),
        IT_CASE(every_width_from_1_to_80_is_exact_and_monotonic),
        IT_CASE(rows_equal_irodori_fit_of_the_expected_text_at_every_width),
        IT_CASE(percent_label_is_right_aligned_in_four_columns),
        IT_CASE(percent_label_gives_way_when_the_region_is_too_narrow),
        IT_CASE(label_takes_its_own_width_or_label_width_and_is_cut_last),
        IT_CASE(a_long_label_is_cut_to_what_the_bar_and_percent_leave),
        IT_CASE(wide_and_hostile_labels_are_clipped_by_display_width_and_sanitized),
        IT_CASE(block_glyph_set_uses_eighths_and_the_exact_width),
        IT_CASE(block_glyph_set_steps_through_all_eight_partial_blocks_in_one_cell),
        IT_CASE(styles_per_color_level_golden),
        IT_CASE(custom_styles_are_degraded_to_the_level),
        IT_CASE(region_origin_and_extra_rows),
        IT_CASE(out_of_range_value_is_drawn_clamped),
        IT_CASE(argument_errors_and_empty_regions),
        IT_CASE(size_query_and_all_or_nothing_buffers),
        IT_CASE(the_widest_region_works_with_either_glyph_set),
    };
    return it_main("test_progress_view", cases, sizeof cases / sizeof cases[0], argc, argv);
}
