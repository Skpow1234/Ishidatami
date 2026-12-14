/*
 * Irodori-backed clipping (Irodori >= v0.2.0): the right-edge cut of list, confirm, input and
 * viewport rows is irodori_truncate / irodori_fit, so these tests check
 *  - the optional ellipsis of the list items and the confirm prompt,
 *  - wide characters, combining marks and clusters (ZWJ, skin tone, flags) at the boundary,
 *  - exact-width rows, and
 *  - that the widgets agree with calling Irodori directly (the "Irodori truncate verified" item).
 */
#include <ishidatami/confirm.h>
#include <ishidatami/input.h>
#include <ishidatami/list.h>
#include <ishidatami/viewport.h>

#include "ishidatami_test.h"

#define NICHI "\xE6\x97\xA5" /* U+65E5, width 2 */
#define HON   "\xE6\x9C\xAC" /* U+672C, width 2 */
#define GO    "\xE8\xAA\x9E" /* U+8A9E, width 2 */
#define ACUTE "\xCC\x81"     /* U+0301, width 0 */
#define DOTS  "\xE2\x80\xA6" /* U+2026 HORIZONTAL ELLIPSIS, width 1 (narrow policy) */
#define ZWJ   "\xE2\x80\x8D" /* U+200D */
/* man ZWJ woman ZWJ girl: one unit of width 6 */
#define FAMILY "\xF0\x9F\x91\xA8" ZWJ "\xF0\x9F\x91\xA9" ZWJ "\xF0\x9F\x91\xA7"
#define THUMB_TONE "\xF0\x9F\x91\x8D\xF0\x9F\x8F\xBD" /* thumbs up + skin tone 4: one unit of width 4 */
#define FLAG_JP "\xF0\x9F\x87\xAF\xF0\x9F\x87\xB5"     /* regional indicators J P: one unit of width 2 */

static int columns(const char *s)
{
    return irodori_width(s, IRODORI_NPOS);
}

/* Remove every "ESC [ <digits ; digits> H". Returns 0 if any other ESC remains. */
static int strip_moves(const char *s, char *out, size_t cap)
{
    size_t n = 0;

    while (*s != '\0') {
        if (s[0] == 0x1b && s[1] == '[') {
            const char *p = s + 2;

            while ((*p >= '0' && *p <= '9') || *p == ';') {
                p++;
            }
            if (*p != 'H') {
                return 0;
            }
            s = p + 1;
            continue;
        }
        if (n + 2 > cap) {
            return 0;
        }
        out[n++] = *s++;
    }
    out[n] = '\0';
    return 1;
}

/* Row content (positioning stripped) of a one-row list with the given ellipsis. */
static void list_row(const char *text, const char *ellipsis, int w, char *content, size_t cap)
{
    IshidatamiList l;
    const char *items[1];
    char out[4096];

    content[0] = '\0';
    items[0] = text;
    IT_CHECK_EQ(ishidatami_list_init(&l, items, 1), ISHIDATAMI_OK);
    l.ellipsis = ellipsis;
    IT_CHECK(ishidatami_list_view(&l, 0, 0, w, 1, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK(strip_moves(out, content, cap));
}

static void list_view_at(const char *text, const char *ellipsis, int w, irodori_color_level lv, char *out,
                         size_t cap)
{
    IshidatamiList l;
    const char *items[1];

    items[0] = text;
    IT_CHECK_EQ(ishidatami_list_init(&l, items, 1), ISHIDATAMI_OK);
    l.ellipsis = ellipsis;
    IT_CHECK(ishidatami_list_view(&l, 0, 0, w, 1, lv, out, cap) >= 0);
}

static void confirm_view_at(const char *prompt, const char *ellipsis, int w, int h, char *out, size_t cap)
{
    IshidatamiConfirm c;

    IT_CHECK_EQ(ishidatami_confirm_init(&c, prompt, true), ISHIDATAMI_OK);
    c.ellipsis = ellipsis;
    IT_CHECK(ishidatami_confirm_view(&c, 0, 0, w, h, IRODORI_COLOR_NONE, out, cap) >= 0);
}

/* ---- ellipsis ----------------------------------------------------------------------------- */

TEST(list_item_that_does_not_fit_ends_in_the_ellipsis)
{
    char out[256];

    list_view_at("abcdefghij", DOTS, 8, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abcde" DOTS); /* 6 columns for the text: 5 letters + the ellipsis */
    list_view_at("abcdefghij", "...", 8, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abc...");
}

TEST(an_item_that_fits_exactly_gets_no_ellipsis)
{
    char out[256];

    list_view_at("abcdefghij", DOTS, 12, IRODORI_COLOR_NONE, out, sizeof out); /* 2 + 10: exact fit */
    IT_CHECK_STR(out, ESC "[1;1H> abcdefghij");
    list_view_at("abcdefghij", DOTS, 11, IRODORI_COLOR_NONE, out, sizeof out); /* one column short */
    IT_CHECK_STR(out, ESC "[1;1H> abcdefgh" DOTS); /* 9 columns for the text: 8 letters + the ellipsis */
    list_view_at("abcdefghij", DOTS, 20, IRODORI_COLOR_NONE, out, sizeof out); /* plenty of room: padded */
    IT_CHECK_STR(out, ESC "[1;1H> abcdefghij        ");
}

TEST(no_ellipsis_means_the_hard_cut_of_before)
{
    char out[256];

    list_view_at("abcdefghij", NULL, 8, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abcdef");
    list_view_at("abcdefghij", "", 8, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abcdef");
}

TEST(a_wide_character_at_the_boundary_is_dropped_whole_and_padded)
{
    char out[256];

    /* text columns 5: the ellipsis takes 1, so 4 columns of text: two wide characters */
    list_view_at(NICHI HON GO "abc", DOTS, 7, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> " NICHI HON DOTS);
    /* text columns 4: 3 left for the text, the second wide character would straddle it:
     * one wide character, the ellipsis, and a blank so the row is still exactly 6 wide */
    list_view_at(NICHI HON GO "abc", DOTS, 6, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> " NICHI DOTS " ");
}

TEST(combining_marks_stay_with_their_base_before_the_ellipsis)
{
    char out[256];

    /* four "e + acute" = 4 columns; 3 columns of text -> 2 letters (with accents) + the ellipsis */
    list_view_at("e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE, DOTS, 5, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> e" ACUTE "e" ACUTE DOTS);
}

TEST(an_ellipsis_wider_than_the_room_is_cut_to_what_fits)
{
    char out[256];

    list_view_at("abcdefghij", "...", 3, IRODORI_COLOR_NONE, out, sizeof out); /* 1 column of room */
    IT_CHECK_STR(out, ESC "[1;1H> .");
    list_view_at("abcdefghij", "...", 4, IRODORI_COLOR_NONE, out, sizeof out); /* 2 columns */
    IT_CHECK_STR(out, ESC "[1;1H> ..");
    list_view_at("abcdefghij", "...", 2, IRODORI_COLOR_NONE, out, sizeof out); /* only the marker */
    IT_CHECK_STR(out, ESC "[1;1H> ");
    list_view_at("abcdefghij", NICHI, 3, IRODORI_COLOR_NONE, out, sizeof out); /* a wide ellipsis: no room */
    IT_CHECK_STR(out, ESC "[1;1H>  ");
}

TEST(the_ellipsis_text_is_sanitized_like_item_text)
{
    char out[256];

    list_view_at("abcdefghij", ESC DOTS "\x07", 8, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abcde" DOTS); /* the control characters are gone */
    list_view_at("abcdefghij", "\xFF", 8, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> abcde\xEF\xBF\xBD"); /* an invalid byte is U+FFFD, 1 column */
}

TEST(an_overlong_ellipsis_is_limited)
{
    char row[512];

    list_row("abcdefghijklmnopqrstuvwxyz0123456789", "................................................", 60,
             row, sizeof row);
    IT_CHECK_EQ(columns(row), 60);
    IT_CHECK(strncmp(row, "> abcdefghijklmnopqrstuvwxyz0123456789", 38) == 0); /* the text fits: no ellipsis at all */
    list_row("abcdefghijklmnopqrstuvwxyz0123456789", "................................................", 30,
             row, sizeof row);
    IT_CHECK_EQ(columns(row), 30);
    IT_CHECK(strstr(row, "..........") != NULL); /* some ellipsis shows ... */
    IT_CHECK(strstr(row, "..................") == NULL); /* ... but never more than 16 columns of it */
}

TEST(the_ellipsis_is_part_of_the_styled_cursor_bar)
{
    char out[256];

    list_view_at("abcdefghij", DOTS, 8, IRODORI_COLOR_16, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H" ESC "[7;36m> abcde" DOTS ESC "[0m");
}

TEST(rows_stay_exactly_w_columns_with_an_ellipsis_at_every_width)
{
    static const char *const texts[] = {"abcdefghijklmnop", NICHI HON GO NICHI HON GO "x",
                                        "e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE,
                                        FAMILY FAMILY FAMILY, ""};
    size_t i;
    int w;

    for (i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        for (w = 1; w <= 24; w++) {
            char row[512];

            list_row(texts[i], DOTS, w, row, sizeof row);
            if (columns(row) != w) {
                fprintf(stderr, "  text %d w=%d: %d columns\n", (int)i, w, columns(row));
            }
            IT_CHECK_EQ(columns(row), w);
        }
    }
}

TEST(list_rows_equal_irodori_fit_of_the_text_at_every_width)
{
    static const char *const texts[] = {"abcdefghijklmnop", NICHI HON GO NICHI HON GO "x",
                                        "e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE "e" ACUTE,
                                        "a" FAMILY "b" THUMB_TONE "c" FLAG_JP "d"};
    static const char *const ellipses[] = {NULL, DOTS, "...", "~"};
    size_t i;
    size_t j;
    int w;

    for (i = 0; i < sizeof texts / sizeof texts[0]; i++) {
        for (j = 0; j < sizeof ellipses / sizeof ellipses[0]; j++) {
            for (w = 3; w <= 26; w++) {
                char row[512];
                char want[512];
                char expect[600];

                list_row(texts[i], ellipses[j], w, row, sizeof row);
                IT_CHECK(irodori_fit(want, sizeof want, texts[i], IRODORI_NPOS, w - 2, ellipses[j],
                                     IRODORI_ALIGN_LEFT) >= 0);
                snprintf(expect, sizeof expect, "> %s", want);
                if (strcmp(row, expect) != 0) {
                    fprintf(stderr, "  text %d ellipsis %d w=%d differs from irodori_fit\n", (int)i, (int)j, w);
                }
                IT_CHECK_STR(row, expect);
            }
        }
    }
}

/* ---- clusters Irodori never splits ---------------------------------------------------------- */

TEST(a_zwj_sequence_is_cut_whole_or_not_at_all)
{
    int w;

    for (w = 3; w <= 14; w++) {
        char row[512];

        list_row("x" FAMILY "y", NULL, w, row, sizeof row);
        IT_CHECK_EQ(columns(row), w);
        /* a ZWJ is only ever present with the whole sequence around it */
        if (strstr(row, ZWJ) != NULL) {
            IT_CHECK(strstr(row, FAMILY) != NULL);
        }
        if (strstr(row, "\xF0\x9F\x91\xA8") != NULL) { /* the man (first part) */
            IT_CHECK(strstr(row, FAMILY) != NULL);
        }
    }
}

TEST(a_skin_tone_modifier_never_loses_its_base)
{
    char out[256];

    /* 2 columns of room for a 4-column unit: it does not fit, so it is dropped whole (the
     * old per-character clip showed the bare thumb here) */
    list_view_at(THUMB_TONE, NULL, 4, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H>   ");
    list_view_at(THUMB_TONE, NULL, 6, IRODORI_COLOR_NONE, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1H> " THUMB_TONE);
}

TEST(a_flag_pair_is_one_unit)
{
    char out[256];

    list_view_at("a" FLAG_JP, NULL, 3, IRODORI_COLOR_NONE, out, sizeof out); /* 1 column for "a" + flag */
    IT_CHECK_STR(out, ESC "[1;1H> a");
    list_view_at("a" FLAG_JP, NULL, 5, IRODORI_COLOR_NONE, out, sizeof out); /* 3 columns: "a" + flag */
    IT_CHECK_STR(out, ESC "[1;1H> a" FLAG_JP);
}

TEST(viewport_right_edge_uses_the_same_cut)
{
    IshidatamiViewport v;
    char out[256];
    char row[256];

    IT_CHECK_EQ(ishidatami_viewport_init(&v, "ab" THUMB_TONE "cd"), ISHIDATAMI_OK);
    IT_CHECK(ishidatami_viewport_view(&v, 0, 0, 4, 1, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK(strip_moves(out, row, sizeof row));
    IT_CHECK_STR(row, "ab  "); /* the 4-column unit does not fit in 2: dropped whole, padded */
    IT_CHECK(ishidatami_viewport_view(&v, 0, 0, 6, 1, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK(strip_moves(out, row, sizeof row));
    IT_CHECK_STR(row, "ab" THUMB_TONE);
}

TEST(input_unfocused_view_uses_the_same_cut)
{
    IshidatamiInput in;
    char buf[64];
    char out[256];
    char row[256];

    IT_CHECK_EQ(ishidatami_input_init(&in, buf, sizeof buf), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_input_set_text(&in, NICHI HON GO), ISHIDATAMI_OK);
    in.focused = false;
    IT_CHECK(ishidatami_input_view(&in, 0, 0, 5, 1, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK(strip_moves(out, row, sizeof row));
    IT_CHECK_STR(row, NICHI HON " ");
}

/* ---- confirm ------------------------------------------------------------------------------- */

TEST(confirm_prompt_ellipsis_on_two_rows)
{
    char out[512];

    confirm_view_at("Overwrite the existing file?", DOTS, 10, 2, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HOverwrite" DOTS ESC "[2;1H[Yes]   N ");
    confirm_view_at("Overwrite the existing file?", NULL, 10, 2, out, sizeof out); /* hard cut as before */
    IT_CHECK_STR(out, ESC "[1;1HOverwrite " ESC "[2;1H[Yes]   N ");
}

TEST(confirm_prompt_ellipsis_on_the_single_row_layout)
{
    char out[512];

    /* 11 columns of buttons + a space leave 14 of 26 for the prompt: 13 letters + the ellipsis */
    confirm_view_at("Really delete everything?", DOTS, 26, 1, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HReally delete" DOTS " [Yes]   No ");
}

TEST(confirm_prompt_that_fits_has_no_ellipsis)
{
    char out[512];

    confirm_view_at("Delete?", DOTS, 30, 1, out, sizeof out);
    IT_CHECK_STR(out, ESC "[1;1HDelete? [Yes]   No " "           ");
    confirm_view_at("Delete?", DOTS, 7, 2, out, sizeof out); /* exactly the prompt width */
    IT_CHECK_STR(out, ESC "[1;1HDelete?" ESC "[2;1H[Yes]  ");
}

TEST(confirm_wide_prompt_with_an_ellipsis_is_padded_to_the_width)
{
    char out[512];

    confirm_view_at(NICHI HON GO, DOTS, 6, 2, out, sizeof out); /* 6 columns: fits as it is */
    IT_CHECK_STR(out, ESC "[1;1H" NICHI HON GO ESC "[2;1H[Yes] ");
    confirm_view_at(NICHI HON GO, DOTS, 5, 2, out, sizeof out); /* 4 columns of text + the ellipsis would be 5 */
    IT_CHECK_STR(out, ESC "[1;1H" NICHI HON DOTS ESC "[2;1H[Yes]");
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(list_item_that_does_not_fit_ends_in_the_ellipsis),
        IT_CASE(an_item_that_fits_exactly_gets_no_ellipsis),
        IT_CASE(no_ellipsis_means_the_hard_cut_of_before),
        IT_CASE(a_wide_character_at_the_boundary_is_dropped_whole_and_padded),
        IT_CASE(combining_marks_stay_with_their_base_before_the_ellipsis),
        IT_CASE(an_ellipsis_wider_than_the_room_is_cut_to_what_fits),
        IT_CASE(the_ellipsis_text_is_sanitized_like_item_text),
        IT_CASE(an_overlong_ellipsis_is_limited),
        IT_CASE(the_ellipsis_is_part_of_the_styled_cursor_bar),
        IT_CASE(rows_stay_exactly_w_columns_with_an_ellipsis_at_every_width),
        IT_CASE(list_rows_equal_irodori_fit_of_the_text_at_every_width),
        IT_CASE(a_zwj_sequence_is_cut_whole_or_not_at_all),
        IT_CASE(a_skin_tone_modifier_never_loses_its_base),
        IT_CASE(a_flag_pair_is_one_unit),
        IT_CASE(viewport_right_edge_uses_the_same_cut),
        IT_CASE(input_unfocused_view_uses_the_same_cut),
        IT_CASE(confirm_prompt_ellipsis_on_two_rows),
        IT_CASE(confirm_prompt_ellipsis_on_the_single_row_layout),
        IT_CASE(confirm_prompt_that_fits_has_no_ellipsis),
        IT_CASE(confirm_wide_prompt_with_an_ellipsis_is_padded_to_the_width),
    };
    return it_main("test_fit", cases, sizeof cases / sizeof cases[0], argc, argv);
}
