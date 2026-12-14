/*
 * Clip verification across the widgets: the width-correct clipping (over irodori_width, M0 / M1) must
 * give exactly `w` columns for every width, never split a character, keep zero-width marks with their
 * base, sanitize the same way everywhere, and agree between the list, the input and the viewport.
 *
 * All widgets are rendered at IRODORI_COLOR_NONE with one row; the positioning escape is stripped
 * and what is left is the row content.
 */
#include <ishidatami/input.h>
#include <ishidatami/list.h>
#include <ishidatami/viewport.h>

#include "ishidatami_test.h"

#define NICHI "\xE6\x97\xA5" /* U+65E5, width 2 */
#define HON   "\xE6\x9C\xAC" /* U+672C, width 2 */
#define GO    "\xE8\xAA\x9E" /* U+8A9E, width 2 */
#define ACUTE "\xCC\x81"     /* U+0301, width 0 */
#define REPL  "\xEF\xBF\xBD" /* U+FFFD */

/* "a" + three wide characters + "e" + accent + "bc": 10 columns, 14 bytes */
#define SAMPLE "a" NICHI HON GO "e" ACUTE "bc"
#define SAMPLE_COLS 10

/* Remove every "ESC [ <digits ; digits> H" from s. Returns 0 if any other ESC remains. */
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

/* A complete, well-formed UTF-8 string (no truncated sequences, no control characters). */
static int well_formed(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;

    while (*p != '\0') {
        int extra;
        int i;

        if (*p < 0x20 || *p == 0x7F) {
            return 0;
        }
        if (*p < 0x80) {
            extra = 0;
        } else if (*p >= 0xC2 && *p <= 0xDF) {
            extra = 1;
        } else if (*p >= 0xE0 && *p <= 0xEF) {
            extra = 2;
        } else if (*p >= 0xF0 && *p <= 0xF4) {
            extra = 3;
        } else {
            return 0;
        }
        for (i = 1; i <= extra; i++) {
            if ((p[i] & 0xC0) != 0x80) {
                return 0;
            }
        }
        p += 1 + extra;
    }
    return 1;
}

static int columns(const char *s)
{
    return irodori_width(s, IRODORI_NPOS);
}

/* Row content of the widgets, "" on failure. */
static void viewport_row(const char *text, int left, int w, char *content, size_t cap)
{
    IshidatamiViewport v;
    char out[4096];

    content[0] = '\0';
    IT_CHECK_EQ(ishidatami_viewport_init(&v, text), ISHIDATAMI_OK);
    v.left = left < v.max_cols ? left : v.max_cols;
    IT_CHECK(ishidatami_viewport_view(&v, 0, 0, w, 1, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK(strip_moves(out, content, cap));
}

static void input_row(const char *text, int w, char *content, size_t cap)
{
    IshidatamiInput in;
    char buf[256];
    char out[4096];

    content[0] = '\0';
    IT_CHECK_EQ(ishidatami_input_init(&in, buf, sizeof buf), ISHIDATAMI_OK);
    strcpy(buf, text); /* hand-written so even unsanitary text reaches the view */
    in.len = strlen(buf);
    in.cursor = in.len;
    in.focused = false; /* unfocused: the row starts at the beginning, no cursor move */
    IT_CHECK(ishidatami_input_view(&in, 0, 0, w, 1, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK(strip_moves(out, content, cap));
}

static void list_row(const char *text, int w, char *content, size_t cap)
{
    IshidatamiList l;
    const char *items[1];
    char out[4096];

    content[0] = '\0';
    items[0] = text;
    IT_CHECK_EQ(ishidatami_list_init(&l, items, 1), ISHIDATAMI_OK);
    IT_CHECK(ishidatami_list_view(&l, 0, 0, w, 1, IRODORI_COLOR_NONE, out, sizeof out) >= 0);
    IT_CHECK(strip_moves(out, content, cap));
}

TEST(viewport_rows_have_exactly_w_columns_at_every_width)
{
    int w;

    for (w = 1; w <= SAMPLE_COLS + 4; w++) {
        char row[512];

        viewport_row(SAMPLE, 0, w, row, sizeof row);
        if (columns(row) != w || !well_formed(row)) {
            fprintf(stderr, "  viewport w=%d: %d columns\n", w, columns(row));
        }
        IT_CHECK_EQ(columns(row), w);
        IT_CHECK(well_formed(row));
    }
}

TEST(input_rows_have_exactly_w_columns_at_every_width)
{
    int w;

    for (w = 1; w <= SAMPLE_COLS + 4; w++) {
        char row[512];

        input_row(SAMPLE, w, row, sizeof row);
        if (columns(row) != w || !well_formed(row)) {
            fprintf(stderr, "  input w=%d: %d columns\n", w, columns(row));
        }
        IT_CHECK_EQ(columns(row), w);
        IT_CHECK(well_formed(row));
    }
}

TEST(list_rows_have_exactly_w_columns_at_every_width)
{
    int w;

    for (w = 1; w <= SAMPLE_COLS + 6; w++) {
        char row[512];

        list_row(SAMPLE, w, row, sizeof row);
        if (columns(row) != w || !well_formed(row)) {
            fprintf(stderr, "  list w=%d: %d columns\n", w, columns(row));
        }
        IT_CHECK_EQ(columns(row), w);
        IT_CHECK(well_formed(row));
    }
}

TEST(horizontal_scroll_keeps_exact_columns_for_every_offset_and_width)
{
    int left;
    int w;

    for (w = 1; w <= 6; w++) {
        for (left = 0; left <= SAMPLE_COLS + 2; left++) {
            char row[512];

            viewport_row(SAMPLE, left, w, row, sizeof row);
            if (columns(row) != w || !well_formed(row)) {
                fprintf(stderr, "  viewport w=%d left=%d: %d columns\n", w, left, columns(row));
            }
            IT_CHECK_EQ(columns(row), w);
            IT_CHECK(well_formed(row));
        }
    }
}

TEST(an_accent_never_loses_its_base_character)
{
    int w;
    int left;

    for (w = 1; w <= SAMPLE_COLS + 2; w++) {
        for (left = 0; left <= SAMPLE_COLS; left += 1) {
            char row[512];
            const char *p;

            viewport_row(SAMPLE, left, w, row, sizeof row);
            for (p = strstr(row, ACUTE); p != NULL; p = strstr(p + 2, ACUTE)) {
                if (p == row || p[-1] != 'e') {
                    fprintf(stderr, "  orphan accent at w=%d left=%d\n", w, left);
                    it_failures++;
                }
            }
        }
        {
            char row[512];
            const char *p;

            input_row(SAMPLE, w, row, sizeof row);
            for (p = strstr(row, ACUTE); p != NULL; p = strstr(p + 2, ACUTE)) {
                IT_CHECK(p != row && p[-1] == 'e');
            }
        }
    }
}

TEST(list_input_and_viewport_clip_the_same_text_identically)
{
    int w;

    for (w = 3; w <= SAMPLE_COLS + 4; w++) {
        char lr[512];
        char ir[512];
        char vr[512];

        list_row(SAMPLE, w, lr, sizeof lr);
        input_row(SAMPLE, w - 2, ir, sizeof ir);
        viewport_row(SAMPLE, 0, w - 2, vr, sizeof vr);
        IT_CHECK(strncmp(lr, "> ", 2) == 0);
        IT_CHECK_STR(lr + 2, ir);
        IT_CHECK_STR(lr + 2, vr);
    }
}

TEST(all_widgets_sanitize_text_the_same_way)
{
    /* ESC, BEL, DEL and the C1 NEL are dropped; the invalid byte 0xFF becomes U+FFFD */
    static const char dirty[] = "a" ESC "[31mb\x07\x7f\xC2\x85" "c\xFF" "d";
    static const char clean[] = "a[31mbc" REPL "d  "; /* 9 columns padded to 11 */
    char vr[256];
    char ir[256];
    char lr[256];

    viewport_row(dirty, 0, 11, vr, sizeof vr);
    input_row(dirty, 11, ir, sizeof ir);
    list_row(dirty, 13, lr, sizeof lr);
    IT_CHECK_STR(vr, clean);
    IT_CHECK_STR(ir, clean);
    IT_CHECK_STR(lr, "> a[31mbc" REPL "d  ");
}

TEST(the_maximum_region_width_clips_and_pads_exactly)
{
    char row[4096];

    viewport_row(SAMPLE, 0, ISHIDATAMI_MAX_VIEW_WIDTH, row, sizeof row);
    IT_CHECK_EQ(columns(row), ISHIDATAMI_MAX_VIEW_WIDTH);
    input_row(SAMPLE, ISHIDATAMI_MAX_VIEW_WIDTH, row, sizeof row);
    IT_CHECK_EQ(columns(row), ISHIDATAMI_MAX_VIEW_WIDTH);
    list_row(SAMPLE, ISHIDATAMI_MAX_VIEW_WIDTH, row, sizeof row);
    IT_CHECK_EQ(columns(row), ISHIDATAMI_MAX_VIEW_WIDTH);
}

TEST(a_very_long_line_is_clipped_without_overflowing_internal_buffers)
{
    static char text[20000];
    char row[512];
    size_t i;

    for (i = 0; i + 3 < sizeof text; i += 3) {
        memcpy(text + i, NICHI, 3); /* 6666 wide characters = 13332 columns */
    }
    text[i] = '\0';
    viewport_row(text, 0, 40, row, sizeof row);
    IT_CHECK_EQ(columns(row), 40);
    IT_CHECK(well_formed(row));
    viewport_row(text, 13000, 40, row, sizeof row); /* far to the right */
    IT_CHECK_EQ(columns(row), 40);
    list_row(text, 40, row, sizeof row);
    IT_CHECK_EQ(columns(row), 40);
}

/* Regression: the marks of a base character cut by the left edge used to stay behind and land on
 * the blank that replaces it. */
TEST(marks_of_a_half_hidden_wide_character_are_dropped_with_it)
{
    static const char text[] = NICHI ACUTE "ab";
    char row[512];

    viewport_row(text, 1, 3, row, sizeof row); /* the right half of the wide character is a blank */
    IT_CHECK_STR(row, " ab");
    IT_CHECK(strstr(row, ACUTE) == NULL);
    viewport_row(text, 2, 2, row, sizeof row);
    IT_CHECK_STR(row, "ab");
    viewport_row(text, 0, 5, row, sizeof row); /* not scrolled: the mark stays with its base */
    IT_CHECK_STR(row, NICHI ACUTE "ab ");
}

/* The left edge is per character (Irodori only cuts the right edge): scrolling into a ZWJ
 * sequence shows the rest of it. Documented limitation, see docs/contract.md. */
TEST(the_left_edge_is_per_character_for_zwj_sequences)
{
    static const char text[] = "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9" "x"; /* man ZWJ woman, x */
    char row[512];

    viewport_row(text, 0, 5, row, sizeof row); /* whole sequence (4 columns) + x */
    IT_CHECK_STR(row, "\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9" "x");
    viewport_row(text, 2, 3, row, sizeof row); /* the man scrolled out: the woman and x are left */
    IT_CHECK_STR(row, "\xF0\x9F\x91\xA9" "x"); /* the ZWJ (zero width) went with the man */
}
int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(viewport_rows_have_exactly_w_columns_at_every_width),
        IT_CASE(input_rows_have_exactly_w_columns_at_every_width),
        IT_CASE(list_rows_have_exactly_w_columns_at_every_width),
        IT_CASE(horizontal_scroll_keeps_exact_columns_for_every_offset_and_width),
        IT_CASE(an_accent_never_loses_its_base_character),
        IT_CASE(list_input_and_viewport_clip_the_same_text_identically),
        IT_CASE(all_widgets_sanitize_text_the_same_way),
        IT_CASE(the_maximum_region_width_clips_and_pads_exactly),
        IT_CASE(a_very_long_line_is_clipped_without_overflowing_internal_buffers),
        IT_CASE(marks_of_a_half_hidden_wide_character_are_dropped_with_it),
        IT_CASE(the_left_edge_is_per_character_for_zwj_sequences),
    };
    return it_main("test_clip", cases, sizeof cases / sizeof cases[0], argc, argv);
}
