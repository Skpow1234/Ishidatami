/* Progress widget: state (init, setters, clamping, percent rounding, argument checks). */
#include <ishidatami/progress.h>

#include "ishidatami_test.h"

#include <limits.h>

TEST(init_sets_the_documented_defaults)
{
    IshidatamiProgress p;

    memset(&p, 0xAB, sizeof p);
    IT_CHECK_EQ(ishidatami_progress_init(&p, 200), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 0);
    IT_CHECK_EQ(p.total, 200);
    IT_CHECK_EQ(p.glyphs, ISHIDATAMI_PROGRESS_ASCII);
    IT_CHECK(!p.show_percent);
    IT_CHECK(p.label == NULL);
    IT_CHECK_EQ(p.label_width, 0);
    IT_CHECK_EQ(p.fill_style.fg, irodori_color_indexed(2)); /* ANSI green */
    IT_CHECK_EQ(p.empty_style.attrs, IRODORI_ATTR_DIM);
    IT_CHECK_EQ(p.label_style.fg, 0);
    IT_CHECK_EQ(p.percent_style.attrs, 0);
}

TEST(init_rejects_bad_arguments_and_leaves_the_struct_alone)
{
    IshidatamiProgress p;
    IshidatamiProgress before;

    IT_CHECK_EQ(ishidatami_progress_init(NULL, 10), ISHIDATAMI_ERR_ARG);
    ishidatami_progress_init(&p, 10);
    ishidatami_progress_set_value(&p, 4);
    before = p;
    IT_CHECK_EQ(ishidatami_progress_init(&p, 0), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_progress_init(&p, -1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_progress_init(&p, ISHIDATAMI_PROGRESS_MAX_TOTAL + 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_progress_init(&p, INT_MAX), ISHIDATAMI_ERR_ARG);
    IT_CHECK(memcmp(&p, &before, sizeof p) == 0);
    IT_CHECK_EQ(ishidatami_progress_init(&p, ISHIDATAMI_PROGRESS_MAX_TOTAL), ISHIDATAMI_OK); /* the limit itself is fine */
    IT_CHECK_EQ(ishidatami_progress_init(&p, 1), ISHIDATAMI_OK);
}

TEST(set_value_clamps_to_zero_and_total)
{
    IshidatamiProgress p;

    ishidatami_progress_init(&p, 100);
    IT_CHECK_EQ(ishidatami_progress_set_value(&p, 40), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 40);
    IT_CHECK_EQ(ishidatami_progress_set_value(&p, -5), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 0);
    IT_CHECK_EQ(ishidatami_progress_set_value(&p, 101), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 100);
    IT_CHECK_EQ(ishidatami_progress_set_value(&p, INT_MIN), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 0);
    IT_CHECK_EQ(ishidatami_progress_set_value(&p, INT_MAX), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 100);
    IT_CHECK_EQ(ishidatami_progress_set_value(&p, 100), ISHIDATAMI_OK); /* exactly the total */
    IT_CHECK_EQ(p.value, 100);
}

TEST(set_total_clamps_the_value_and_rejects_bad_totals)
{
    IshidatamiProgress p;

    ishidatami_progress_init(&p, 100);
    ishidatami_progress_set_value(&p, 80);
    IT_CHECK_EQ(ishidatami_progress_set_total(&p, 200), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.total, 200);
    IT_CHECK_EQ(p.value, 80); /* the value is not rescaled */
    IT_CHECK_EQ(ishidatami_progress_set_total(&p, 50), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 50); /* but it is clamped */
    IT_CHECK_EQ(ishidatami_progress_set_total(&p, 0), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_progress_set_total(&p, -3), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_progress_set_total(&p, ISHIDATAMI_PROGRESS_MAX_TOTAL + 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_progress_set_total(NULL, 5), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(p.total, 50);
    IT_CHECK_EQ(p.value, 50);
}

TEST(percent_rounds_down_so_100_means_done)
{
    IshidatamiProgress p;

    ishidatami_progress_init(&p, 3);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 0);
    ishidatami_progress_set_value(&p, 1);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 33);
    ishidatami_progress_set_value(&p, 2);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 66);
    ishidatami_progress_set_value(&p, 3);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 100);

    ishidatami_progress_init(&p, 1000); /* per mille: 999 / 1000 is 99, never 100 */
    ishidatami_progress_set_value(&p, 999);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 99);
    ishidatami_progress_set_value(&p, 5); /* 0.5% rounds down to 0 */
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 0);
    ishidatami_progress_set_value(&p, 500);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 50);
}

TEST(percent_is_exact_for_the_largest_total)
{
    IshidatamiProgress p;

    ishidatami_progress_init(&p, ISHIDATAMI_PROGRESS_MAX_TOTAL);
    ishidatami_progress_set_value(&p, ISHIDATAMI_PROGRESS_MAX_TOTAL - 1);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 99);
    ishidatami_progress_set_value(&p, ISHIDATAMI_PROGRESS_MAX_TOTAL / 2);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 50);
    ishidatami_progress_set_value(&p, ISHIDATAMI_PROGRESS_MAX_TOTAL);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 100);
}

TEST(percent_of_a_hand_edited_out_of_range_value_is_clamped)
{
    IshidatamiProgress p;

    ishidatami_progress_init(&p, 100);
    p.value = -7;
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 0);
    p.value = 4000;
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 100);
    p.value = INT_MAX;
    IT_CHECK_EQ(ishidatami_progress_percent(&p), 100);
}

TEST(null_and_inconsistent_structs_are_errors_not_crashes)
{
    IshidatamiProgress p;

    IT_CHECK_EQ(ishidatami_progress_set_value(NULL, 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_progress_percent(NULL), ISHIDATAMI_ERR_ARG);
    ishidatami_progress_init(&p, 10);
    p.total = 0; /* hand-edited: no division by zero anywhere */
    IT_CHECK_EQ(ishidatami_progress_set_value(&p, 1), ISHIDATAMI_ERR_STATE);
    IT_CHECK_EQ(ishidatami_progress_set_total(&p, 5), ISHIDATAMI_ERR_STATE);
    IT_CHECK_EQ(ishidatami_progress_percent(&p), ISHIDATAMI_ERR_STATE);
    p.total = ISHIDATAMI_PROGRESS_MAX_TOTAL + 1;
    IT_CHECK_EQ(ishidatami_progress_percent(&p), ISHIDATAMI_ERR_STATE);
    p.total = 10;
    p.glyphs = (IshidatamiProgressGlyphs)7;
    IT_CHECK_EQ(ishidatami_progress_percent(&p), ISHIDATAMI_ERR_STATE);
    p.glyphs = ISHIDATAMI_PROGRESS_BLOCKS;
    p.label_width = -1;
    IT_CHECK_EQ(ishidatami_progress_percent(&p), ISHIDATAMI_ERR_STATE);
}

TEST(init_again_resets_everything)
{
    IshidatamiProgress p;

    ishidatami_progress_init(&p, 10);
    ishidatami_progress_set_value(&p, 7);
    p.glyphs = ISHIDATAMI_PROGRESS_BLOCKS;
    p.show_percent = true;
    p.label = "x";
    p.label_width = 5;
    IT_CHECK_EQ(ishidatami_progress_init(&p, 20), ISHIDATAMI_OK);
    IT_CHECK_EQ(p.value, 0);
    IT_CHECK_EQ(p.total, 20);
    IT_CHECK_EQ(p.glyphs, ISHIDATAMI_PROGRESS_ASCII);
    IT_CHECK(!p.show_percent);
    IT_CHECK(p.label == NULL);
    IT_CHECK_EQ(p.label_width, 0);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(init_sets_the_documented_defaults),
        IT_CASE(init_rejects_bad_arguments_and_leaves_the_struct_alone),
        IT_CASE(set_value_clamps_to_zero_and_total),
        IT_CASE(set_total_clamps_the_value_and_rejects_bad_totals),
        IT_CASE(percent_rounds_down_so_100_means_done),
        IT_CASE(percent_is_exact_for_the_largest_total),
        IT_CASE(percent_of_a_hand_edited_out_of_range_value_is_clamped),
        IT_CASE(null_and_inconsistent_structs_are_errors_not_crashes),
        IT_CASE(init_again_resets_everything),
    };
    return it_main("test_progress_state", cases, sizeof cases / sizeof cases[0], argc, argv);
}
