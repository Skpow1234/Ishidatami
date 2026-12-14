/* Spinner widget: view (frames, label, idle text, frame sets, styles, clipping, buffers). */
#include <ishidatami/spinner.h>

#include "ishidatami_test.h"
#include "view_check.h"

#define WIDE_A "\xE6\x97\xA5" /* U+65E5, width 2 */

static int render(const IshidatamiSpinner *s, int x, int y, int w, int h, irodori_color_level lv, char *buf,
                  size_t cap)
{
    return ishidatami_spinner_view(s, x, y, w, h, lv, buf, cap);
}

static void make_running(IshidatamiSpinner *s)
{
    ishidatami_spinner_init(s, 1, 80);
    ishidatami_spinner_start(s, NULL);
}

static void advance(IshidatamiSpinner *s, int ticks)
{
    ChakaiMsg msg = cf_tick(s->tick_id);
    int i;

    for (i = 0; i < ticks; i++) {
        IT_CHECK_EQ(ishidatami_spinner_update(s, &msg), ISHIDATAMI_SPINNER_EVENT_ADVANCED);
    }
}

TEST(ascii_frames_golden_in_order_and_back_to_the_first)
{
    IshidatamiSpinner s;
    char out[128];
    int n;

    make_running(&s);
    n = render(&s, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H|  ");
    IT_CHECK_EQ(n, (int)strlen(out));
    advance(&s, 1);
    render(&s, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H/  ");
    advance(&s, 1);
    render(&s, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H-  ");
    advance(&s, 1);
    render(&s, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H\\  ");
    advance(&s, 1); /* wrapped */
    render(&s, 0, 0, 3, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H|  ");
}

TEST(a_stopped_spinner_is_blank_or_shows_the_idle_text)
{
    IshidatamiSpinner s;
    char out[128];

    ishidatami_spinner_init(&s, 1, 80);
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H     ");
    s.idle = "+";
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H+    ");
    s.idle = "";
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H     ");
    s.idle = "longer than the frame area";
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out); /* cut to the frame area (1 column) */
    IT_CHECK_STR(out, ESC "[1;1Hl    ");
    ishidatami_spinner_start(&s, NULL); /* running: the frame replaces the idle text */
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H|    ");
}

TEST(label_follows_the_frame_after_one_space_and_is_clipped)
{
    IshidatamiSpinner s;
    char out[128];

    make_running(&s);
    s.label = "Working";
    render(&s, 0, 0, 12, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H| Working   ");
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H| Wor");
    render(&s, 0, 0, 2, 1, IRODORI_COLOR_NONE, out, sizeof out); /* a label needs a space and a column */
    IT_CHECK_STR(out, ESC "[1;1H| ");
    render(&s, 0, 0, 1, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H|");
    s.label = WIDE_A WIDE_A; /* wide characters are cut by display width */
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H| " WIDE_A " ");
    ishidatami_spinner_stop(&s, NULL); /* the label stays while stopped */
    s.label = "Done";
    s.idle = "+";
    render(&s, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H+ Done  ");
}

TEST(braille_frames_are_one_column_each_and_golden)
{
    static const char *const expected[] = {"\xE2\xA0\x8B", "\xE2\xA0\x99", "\xE2\xA0\xB9", "\xE2\xA0\xB8",
                                           "\xE2\xA0\xBC", "\xE2\xA0\xB4", "\xE2\xA0\xA6", "\xE2\xA0\xA7",
                                           "\xE2\xA0\x87", "\xE2\xA0\x8F"};
    IshidatamiSpinner s;
    char out[128];
    char want[128];
    int i;

    make_running(&s);
    IT_CHECK_EQ(ishidatami_spinner_set_frames(&s, ISHIDATAMI_SPINNER_DOTS), ISHIDATAMI_OK);
    s.label = "x";
    for (i = 0; i < 10; i++) {
        VcRow rows[1] = {0};

        render(&s, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out);
        snprintf(want, sizeof want, ESC "[1;1H%s x ", expected[i]);
        IT_CHECK_STR(out, want);
        IT_CHECK_EQ(vc_parse(out, rows, 1), 1);
        IT_CHECK_EQ(vc_cols(&rows[0]), 4); /* the Braille frame counts as 1 column */
        advance(&s, 1);
    }
    IT_CHECK_EQ(s.frame, 0);
}

TEST(custom_frames_of_different_widths_keep_the_label_in_place)
{
    static const char *const frames[] = {"a", "bcd", WIDE_A, NULL};
    IshidatamiSpinner s;
    char out[128];
    int i;
    static const char *const want[] = {
        ESC "[1;1Ha   L    ", ESC "[1;1Hbcd L    ", ESC "[1;1H" WIDE_A "  L    ", ESC "[1;1H    L    "};

    make_running(&s);
    IT_CHECK_EQ(ishidatami_spinner_set_custom_frames(&s, frames, 4), ISHIDATAMI_OK);
    s.label = "L";
    for (i = 0; i < 4; i++) { /* the frame area is as wide as the widest frame (3), every frame */
        render(&s, 0, 0, 9, 1, IRODORI_COLOR_NONE, out, sizeof out);
        IT_CHECK_STR(out, want[i]);
        advance(&s, 1);
    }
    s.frame = 1;
    render(&s, 0, 0, 2, 1, IRODORI_COLOR_NONE, out, sizeof out); /* narrower than the area: the frame is cut */
    IT_CHECK_STR(out, ESC "[1;1Hbc");
}

TEST(styles_per_color_level_golden)
{
    IshidatamiSpinner s;
    char out[128];

    make_running(&s);
    s.label = "go";
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H| go ");
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[36m|" ESC "[0m go ");
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_256, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[36m|" ESC "[0m go ");
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_TRUE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[36m|" ESC "[0m go ");
    ishidatami_spinner_stop(&s, NULL);
    s.idle = "+";
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_TRUE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[2m+" ESC "[0m go ");
    render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H+ go ");
}

TEST(custom_styles_are_degraded_to_the_level)
{
    IshidatamiSpinner s;
    char out[128];

    make_running(&s);
    s.label = "ok";
    s.frame_style = irodori_style_with_fg(irodori_style_plain(), irodori_color_rgb(255, 0, 0));
    s.label_style = irodori_style_with_attrs(irodori_style_plain(), IRODORI_ATTR_ITALIC);
    render(&s, 0, 0, 4, 1, IRODORI_COLOR_TRUE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[38;2;255;0;0m|" ESC "[0m " ESC "[3mok" ESC "[0m");
    render(&s, 0, 0, 4, 1, IRODORI_COLOR_256, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[38;5;196m|" ESC "[0m " ESC "[3mok" ESC "[0m");
    render(&s, 0, 0, 4, 1, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[91m|" ESC "[0m " ESC "[3mok" ESC "[0m");
    render(&s, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H| ok");
}

TEST(texts_are_sanitized_and_cannot_inject_escapes)
{
    IshidatamiSpinner s;
    static const char *const frames[] = {"a" ESC "[2Jb"};
    char out[128];

    make_running(&s);
    s.label = "x" ESC "[31my\n";
    render(&s, 0, 0, 10, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H| x[31my  ");
    ishidatami_spinner_set_custom_frames(&s, frames, 1);
    render(&s, 0, 0, 14, 1, IRODORI_COLOR_NONE, out, sizeof out); /* the frame area is its own 5 columns: a[2Jb */
    IT_CHECK_STR(out, ESC "[1;1Ha[2Jb x[31my  ");
    IT_CHECK_EQ(vc_count(out, ESC "[2J"), 0);
    ishidatami_spinner_stop(&s, NULL);
    s.idle = "\x01z";
    render(&s, 0, 0, 8, 1, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK(strstr(out, "\x01") == NULL);
}

TEST(region_origin_extra_rows_and_exact_widths)
{
    IshidatamiSpinner s;
    char out[256];
    VcRow rows[8] = {0};
    int w;

    make_running(&s);
    s.label = "work";
    render(&s, 3, 1, 6, 3, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[2;4H| work" ESC "[3;4H      " ESC "[4;4H      ");
    for (w = 1; w <= 12; w++) {
        IT_CHECK(render(&s, 0, 0, w, 2, IRODORI_COLOR_NONE, out, sizeof out) > 0);
        IT_CHECK_EQ(vc_parse(out, rows, 8), 2);
        IT_CHECK_EQ(vc_cols(&rows[0]), w);
        IT_CHECK_EQ(vc_cols(&rows[1]), w);
    }
}

TEST(argument_errors_and_empty_regions)
{
    IshidatamiSpinner s;
    char out[64] = "junk";

    make_running(&s);
    IT_CHECK_EQ(render(NULL, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&s, 0, -1, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&s, 0, 0, 5, ISHIDATAMI_MAX_VIEW_HEIGHT + 1, IRODORI_COLOR_NONE, out, sizeof out),
                ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&s, 0, 0, 5, 1, (irodori_color_level)(-1), out, sizeof out), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, 0), ISHIDATAMI_ERR_ARG);
    strcpy(out, "junk");
    IT_CHECK_EQ(render(&s, 0, 0, 0, 1, IRODORI_COLOR_NONE, out, sizeof out), 0);
    IT_CHECK_STR(out, "");
    IT_CHECK_EQ(render(&s, 0, 0, 5, 0, IRODORI_COLOR_NONE, out, sizeof out), 0);
    s.frame = 9;
    IT_CHECK_EQ(render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
    s.frame = 0;
    s.frames = ISHIDATAMI_SPINNER_CUSTOM;
    IT_CHECK_EQ(render(&s, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out), ISHIDATAMI_ERR_STATE);
}

TEST(size_query_and_all_or_nothing_buffers)
{
    IshidatamiSpinner s;
    char out[256];
    char tiny[256];
    int need;
    int cap;

    make_running(&s);
    s.label = "Working";
    need = render(&s, 0, 0, 14, 2, IRODORI_COLOR_TRUE, NULL, 0);
    IT_CHECK(need > 0);
    IT_CHECK_EQ(render(&s, 0, 0, 14, 2, IRODORI_COLOR_TRUE, out, sizeof out), need);
    IT_CHECK_EQ(strlen(out), (size_t)need);
    for (cap = 1; cap <= need; cap++) {
        memset(tiny, 'x', sizeof tiny);
        IT_CHECK_EQ(render(&s, 0, 0, 14, 2, IRODORI_COLOR_TRUE, tiny, (size_t)cap), ISHIDATAMI_ERR_BUFFER);
        IT_CHECK_EQ(tiny[0], '\0');
    }
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(ascii_frames_golden_in_order_and_back_to_the_first),
        IT_CASE(a_stopped_spinner_is_blank_or_shows_the_idle_text),
        IT_CASE(label_follows_the_frame_after_one_space_and_is_clipped),
        IT_CASE(braille_frames_are_one_column_each_and_golden),
        IT_CASE(custom_frames_of_different_widths_keep_the_label_in_place),
        IT_CASE(styles_per_color_level_golden),
        IT_CASE(custom_styles_are_degraded_to_the_level),
        IT_CASE(texts_are_sanitized_and_cannot_inject_escapes),
        IT_CASE(region_origin_extra_rows_and_exact_widths),
        IT_CASE(argument_errors_and_empty_regions),
        IT_CASE(size_query_and_all_or_nothing_buffers),
    };
    return it_main("test_spinner_view", cases, sizeof cases / sizeof cases[0], argc, argv);
}
