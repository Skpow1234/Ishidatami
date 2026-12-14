/* Confirm widget: view (region rendering, clipping, styles, buffer handling). */
#include <ishidatami/confirm.h>

#include "ishidatami_test.h"

#define NICHI "\xE6\x97\xA5" /* U+65E5, width 2 */
#define HON   "\xE6\x9C\xAC" /* U+672C, width 2 */
#define GO    "\xE8\xAA\x9E" /* U+8A9E, width 2 */

static int render(const IshidatamiConfirm *c, int x, int y, int w, int h, irodori_color_level lv, char *buf,
                  size_t cap)
{
    return ishidatami_confirm_view(c, x, y, w, h, lv, buf, cap);
}

TEST(golden_with_no_highlighted)
{
    IshidatamiConfirm c;
    char out[512];
    int n;

    ishidatami_confirm_init(&c, "Delete file?", false);
    n = render(&c, 0, 0, 20, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDelete file?        " ESC "[2;1H Yes   [No]         ");
    IT_CHECK_EQ(n, (int)strlen(out));
}

TEST(golden_with_yes_highlighted_and_region_origin)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Delete file?", true);
    render(&c, 5, 3, 20, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[4;6HDelete file?        " ESC "[5;6H[Yes]   No          ");
}

TEST(extra_rows_are_blank)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Go?", true);
    render(&c, 0, 0, 12, 4, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HGo?         " ESC "[2;1H[Yes]   No  " ESC "[3;1H            " ESC "[4;1H            ");
}

TEST(single_row_shares_prompt_and_buttons)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Delete?", true);
    render(&c, 0, 0, 30, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDelete? [Yes]   No " "           "); /* 19 columns + 11 pad */
    /* too narrow for both: the prompt alone is shown (the buttons would not fit) */
    render(&c, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDelete?   ");
    /* a long prompt gives way to the buttons */
    ishidatami_confirm_init(&c, "Really delete everything?", true);
    render(&c, 0, 0, 20, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HReally d [Yes]   No ");
}

TEST(narrow_widths_clip_prompt_and_buttons)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Overwrite the existing file?", true);
    render(&c, 0, 0, 10, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HOverwrite " ESC "[2;1H[Yes]   N ");
    render(&c, 0, 0, 1, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HO" ESC "[2;1H[");
}

TEST(wide_prompt_is_clipped_by_display_width)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, NICHI HON GO, true);
    render(&c, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out); /* too narrow for the buttons: prompt only */
    IT_CHECK_STR(out, ESC "[1;1H" NICHI HON " ");
    render(&c, 0, 0, 6, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" NICHI HON GO ESC "[2;1H[Yes] ");
}

TEST(control_characters_in_texts_are_dropped)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "a" ESC "[2Jb\n", true);
    c.yes_label = "Y" ESC "es";
    render(&c, 0, 0, 12, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1Ha[2Jb       " ESC "[2;1H[Y" "es]   No  ");
}

TEST(custom_labels)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Quit?", false);
    c.yes_label = "OK";
    c.no_label = "Cancel";
    render(&c, 0, 0, 20, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HQuit?               " ESC "[2;1H OK   [Cancel]      ");
}

TEST(styled_golden_at_color_16)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Delete file?", true);
    render(&c, 0, 0, 20, 2, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1mDelete file?        " ESC "[0m"
                      ESC "[2;1H" ESC "[7;36m[Yes]" ESC "[0m" "   No          ");
}

TEST(styled_levels_256_and_truecolor_match_for_indexed_colors)
{
    IshidatamiConfirm c;
    char a[512];
    char b[512];

    ishidatami_confirm_init(&c, "Delete file?", false);
    render(&c, 0, 0, 20, 2, IRODORI_COLOR_256, a, sizeof a);
    render(&c, 0, 0, 20, 2, IRODORI_COLOR_TRUE, b, sizeof b);
    IT_CHECK_STR(a, b);
    IT_CHECK(strstr(a, ESC "[7;36m[No]" ESC "[0m") != NULL);
    IT_CHECK(strstr(a, " Yes ") != NULL);
}

TEST(color_none_emits_only_positioning_escapes)
{
    IshidatamiConfirm c;
    char out[512];
    const char *p;
    int escapes = 0;

    ishidatami_confirm_init(&c, "Delete file?", true);
    render(&c, 0, 0, 20, 2, IRODORI_COLOR_NONE, out, sizeof out);
    for (p = out; *p != '\0'; p++) {
        escapes += (*p == 0x1b);
    }
    IT_CHECK_EQ(escapes, 2); /* the two row positions; no SGR even though styles are set */
}

TEST(unfocused_highlight_uses_the_blur_style)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Go?", false);
    c.focused = false;
    render(&c, 0, 0, 12, 2, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[1mGo?         " ESC "[0m" ESC "[2;1H" " Yes   " ESC "[2m[No]" ESC "[0m" " ");
}

TEST(answered_state_is_shown)
{
    IshidatamiConfirm c;
    char out[512];

    ishidatami_confirm_init(&c, "Go?", true);
    c.result = ISHIDATAMI_CONFIRM_NO;
    c.choice_yes = false;
    render(&c, 0, 0, 12, 2, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HGo?         " ESC "[2;1H Yes   [No] ");
}

TEST(size_query_and_all_or_nothing_buffer)
{
    IshidatamiConfirm c;
    char out[512];
    char tiny[6];
    int need;

    ishidatami_confirm_init(&c, "Go?", true);
    need = render(&c, 0, 0, 12, 2, IRODORI_COLOR_16, NULL, 0);
    IT_CHECK(need > 0);
    IT_CHECK_EQ(render(&c, 0, 0, 12, 2, IRODORI_COLOR_16, out, sizeof out), need);
    IT_CHECK_EQ((int)strlen(out), need);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(&c, 0, 0, 12, 2, IRODORI_COLOR_16, out, (size_t)need), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(out[0], '\0');
    IT_CHECK_EQ(render(&c, 0, 0, 12, 2, IRODORI_COLOR_16, out, (size_t)need + 1), need);
    memset(tiny, 'Z', sizeof tiny);
    IT_CHECK_EQ(render(&c, 0, 0, 12, 2, IRODORI_COLOR_16, tiny, sizeof tiny), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(tiny[0], '\0');
}

TEST(zero_sized_region_draws_nothing)
{
    IshidatamiConfirm c;
    char out[64];

    ishidatami_confirm_init(&c, "Go?", true);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(&c, 0, 0, 0, 2, IRODORI_COLOR_NONE, out, sizeof out), 0);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&c, 0, 0, 10, 0, IRODORI_COLOR_NONE, NULL, 0), 0);
}

TEST(invalid_arguments_are_rejected)
{
    IshidatamiConfirm c;
    char out[64];

    ishidatami_confirm_init(&c, "Go?", true);
    memset(out, 'Z', sizeof out);
    IT_CHECK_EQ(render(NULL, 0, 0, 10, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&c, -1, 0, 10, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, -1, 10, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, 0, -10, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, 0, 10, -2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, 0, ISHIDATAMI_MAX_VIEW_WIDTH + 1, 2, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, 0, 10, ISHIDATAMI_MAX_VIEW_HEIGHT + 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, 0, 10, 2, (irodori_color_level)-1, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, 0, 10, 2, IRODORI_COLOR_NONE, NULL, 5), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&c, 0, 0, 10, 2, IRODORI_COLOR_NONE, out, 0), ISHIDATAMI_ERR_ARG);
}

TEST(inconsistent_state_is_reported)
{
    IshidatamiConfirm c;
    char out[64];

    ishidatami_confirm_init(&c, "Go?", true);
    c.no_label = NULL;
    IT_CHECK_EQ(render(&c, 0, 0, 10, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
    IT_CHECK_STR(out, "");
    ishidatami_confirm_init(&c, "Go?", true);
    c.prompt = NULL;
    IT_CHECK_EQ(render(&c, 0, 0, 10, 2, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
}

TEST(view_is_pure_and_repeatable)
{
    IshidatamiConfirm c;
    IshidatamiConfirm before;
    char a[512];
    char b[512];

    ishidatami_confirm_init(&c, "Go?", false);
    memcpy(&before, &c, sizeof c);
    render(&c, 2, 2, 14, 3, IRODORI_COLOR_TRUE, a, sizeof a);
    render(&c, 2, 2, 14, 3, IRODORI_COLOR_TRUE, b, sizeof b);
    IT_CHECK_STR(a, b);
    IT_CHECK(memcmp(&before, &c, sizeof c) == 0);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(golden_with_no_highlighted),
        IT_CASE(golden_with_yes_highlighted_and_region_origin),
        IT_CASE(extra_rows_are_blank),
        IT_CASE(single_row_shares_prompt_and_buttons),
        IT_CASE(narrow_widths_clip_prompt_and_buttons),
        IT_CASE(wide_prompt_is_clipped_by_display_width),
        IT_CASE(control_characters_in_texts_are_dropped),
        IT_CASE(custom_labels),
        IT_CASE(styled_golden_at_color_16),
        IT_CASE(styled_levels_256_and_truecolor_match_for_indexed_colors),
        IT_CASE(color_none_emits_only_positioning_escapes),
        IT_CASE(unfocused_highlight_uses_the_blur_style),
        IT_CASE(answered_state_is_shown),
        IT_CASE(size_query_and_all_or_nothing_buffer),
        IT_CASE(zero_sized_region_draws_nothing),
        IT_CASE(invalid_arguments_are_rejected),
        IT_CASE(inconsistent_state_is_reported),
        IT_CASE(view_is_pure_and_repeatable),
    };
    return it_main("test_confirm_view", cases, sizeof cases / sizeof cases[0], argc, argv);
}
