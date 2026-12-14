/* Input widget: update (typing, caret movement, deletion, UTF-8, limits, focus, robustness). */
#include <ishidatami/input.h>

#include "ishidatami_test.h"

/* UTF-8 spelled out in bytes so the test does not depend on the source encoding. */
#define EACUTE "\xC3\xA9"           /* U+00E9, 1 column */
#define NICHI  "\xE6\x97\xA5"       /* U+65E5, 2 columns */
#define SMILE  "\xF0\x9F\x98\x80"   /* U+1F600, 4 bytes */
#define ACUTE  "\xCC\x81"           /* U+0301 combining acute, 0 columns */

static int adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_input_update((IshidatamiInput *)w, m);
}

static void setup(IshidatamiInput *in, CfDriver *d, char *buf, size_t cap)
{
    IT_CHECK_EQ(ishidatami_input_init(in, buf, cap), ISHIDATAMI_OK);
    cf_driver_init(d, adapter, in);
}

TEST(init_sets_defaults)
{
    IshidatamiInput in;
    char buf[16];

    memset(buf, 'Z', sizeof buf);
    IT_CHECK_EQ(ishidatami_input_init(&in, buf, sizeof buf), ISHIDATAMI_OK);
    IT_CHECK(in.buf == buf);
    IT_CHECK_EQ(in.cap, sizeof buf);
    IT_CHECK_EQ(buf[0], '\0'); /* init clears the text */
    IT_CHECK_EQ(in.len, 0);
    IT_CHECK_EQ(in.cursor, 0);
    IT_CHECK_EQ(in.scroll, 0);
    IT_CHECK_EQ(in.width, 0);
    IT_CHECK_EQ(in.max_chars, 0);
    IT_CHECK(in.focused);
    IT_CHECK(in.placeholder == NULL);
}

TEST(typing_inserts_characters_at_the_end)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "h i space S");
    IT_CHECK_STR(buf, "hi S");
    IT_CHECK_EQ(in.len, 4);
    IT_CHECK_EQ(in.cursor, 4);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_INPUT_CHANGED), 4);
}

TEST(left_and_right_move_the_caret_and_typing_inserts_there)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b c left left");
    IT_CHECK_EQ(in.cursor, 1);
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_MOVED);
    cf_script(&d, "X");
    IT_CHECK_STR(buf, "aXbc");
    IT_CHECK_EQ(in.cursor, 2);
    cf_script(&d, "right right right");
    IT_CHECK_EQ(in.cursor, 4);
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE); /* already at the end */
}

TEST(backspace_deletes_before_the_caret_and_stops_at_the_start)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b c left bs");
    IT_CHECK_STR(buf, "ac");
    IT_CHECK_EQ(in.cursor, 1);
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_CHANGED);
    cf_script(&d, "bs bs");
    IT_CHECK_STR(buf, "c");
    IT_CHECK_EQ(in.cursor, 0);
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE); /* nothing before the caret */
}

TEST(delete_removes_the_character_under_the_caret)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b c home del");
    IT_CHECK_STR(buf, "bc");
    IT_CHECK_EQ(in.cursor, 0);
    cf_script(&d, "end del");
    IT_CHECK_STR(buf, "bc");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE); /* nothing under the caret at the end */
}

TEST(home_end_and_ctrl_a_ctrl_e_jump)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b c d home");
    IT_CHECK_EQ(in.cursor, 0);
    cf_script(&d, "end");
    IT_CHECK_EQ(in.cursor, 4);
    cf_script(&d, "ctrl+a");
    IT_CHECK_EQ(in.cursor, 0);
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_MOVED);
    cf_script(&d, "ctrl+a"); /* already there */
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    cf_script(&d, "ctrl+e");
    IT_CHECK_EQ(in.cursor, 4);
    IT_CHECK_STR(buf, "abcd");
}

TEST(ctrl_u_ctrl_k_and_ctrl_w_delete_ranges)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[32];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "h e l l o space w o r l d left left left left left");
    IT_CHECK_EQ(in.cursor, 6);
    cf_script(&d, "ctrl+k");
    IT_CHECK_STR(buf, "hello ");
    IT_CHECK_EQ(in.cursor, 6);
    cf_script(&d, "ctrl+w"); /* the blank, then the word */
    IT_CHECK_STR(buf, "");
    cf_script(&d, "a b c left ctrl+u");
    IT_CHECK_STR(buf, "c");
    IT_CHECK_EQ(in.cursor, 0);
    cf_script(&d, "ctrl+u"); /* nothing before the caret */
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    cf_script(&d, "end ctrl+k"); /* nothing after it */
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    cf_script(&d, "home ctrl+w");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    IT_CHECK_STR(buf, "c");
}

TEST(multibyte_characters_move_and_delete_as_one_step)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[32];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "U+E9 U+65E5 U+1F600");
    IT_CHECK_STR(buf, EACUTE NICHI SMILE);
    IT_CHECK_EQ(in.len, 9);
    IT_CHECK_EQ(in.cursor, 9);
    cf_script(&d, "left");
    IT_CHECK_EQ(in.cursor, 5);
    cf_script(&d, "left");
    IT_CHECK_EQ(in.cursor, 2);
    cf_script(&d, "bs"); /* removes the two-byte letter before the caret */
    IT_CHECK_STR(buf, NICHI SMILE);
    IT_CHECK_EQ(in.cursor, 0);
    cf_script(&d, "del");
    IT_CHECK_STR(buf, SMILE);
    cf_script(&d, "U+41 right bs");
    IT_CHECK_STR(buf, "A");
    IT_CHECK_EQ(in.len, 1);
}

TEST(combining_marks_stay_with_their_base_character)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[32];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "e U+301 x");
    IT_CHECK_STR(buf, "e" ACUTE "x");
    cf_script(&d, "left");
    IT_CHECK_EQ(in.cursor, 3); /* before x */
    cf_script(&d, "left");
    IT_CHECK_EQ(in.cursor, 0); /* e and its accent are one step */
    cf_script(&d, "right");
    IT_CHECK_EQ(in.cursor, 3);
    cf_script(&d, "bs");
    IT_CHECK_STR(buf, "x");
    cf_script(&d, "q U+301 left del");
    IT_CHECK_STR(buf, "x"); /* "q" + accent were one cluster, Delete removed both */
}

TEST(enter_submits_and_esc_cancels_without_changing_the_text)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "o k enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_SUBMITTED);
    IT_CHECK_STR(buf, "ok");
    cf_script(&d, "enter"); /* repeatable */
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_SUBMITTED);
    cf_script(&d, "esc");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_CANCELLED);
    IT_CHECK_STR(buf, "ok");
    IT_CHECK_EQ(in.cursor, 2);
}

TEST(a_full_buffer_drops_further_characters)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[4]; /* room for 3 bytes + NUL */

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b c d");
    IT_CHECK_STR(buf, "abc");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    cf_script(&d, "bs U+65E5"); /* 3 bytes do not fit after "ab" + NUL */
    IT_CHECK_STR(buf, "ab");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    cf_script(&d, "z");
    IT_CHECK_STR(buf, "abz");
}

TEST(max_chars_counts_characters_not_bytes)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[64];

    setup(&in, &d, buf, sizeof buf);
    in.max_chars = 3;
    cf_script(&d, "U+65E5 U+65E5 U+65E5 U+65E5 a");
    IT_CHECK_STR(buf, NICHI NICHI NICHI);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_INPUT_CHANGED), 3);
    cf_script(&d, "bs a");
    IT_CHECK_STR(buf, NICHI NICHI "a");
}

TEST(control_and_invalid_characters_are_not_inserted)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];
    ChakaiMsg big = cf_char(0x110000, 0);
    ChakaiMsg surrogate = cf_char(0xD800, 0);

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "U+7 U+1B U+7F U+85 U+0");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_INPUT_NONE), 5);
    cf_feed(&d, &big);
    cf_feed(&d, &surrogate);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_INPUT_NONE), 7);
    IT_CHECK_STR(buf, "");
    cf_script(&d, "U+A0 U+FFFD"); /* no-break space and the replacement character are ordinary */
    IT_CHECK_EQ(in.len, 5);
}

TEST(unfocused_input_ignores_keys_until_focused_again)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a");
    in.focused = false;
    cf_script(&d, "b enter esc left bs");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_INPUT_NONE), 5);
    IT_CHECK_STR(buf, "a");
    in.focused = true;
    cf_script(&d, "c");
    IT_CHECK_STR(buf, "ac");
}

TEST(null_arguments_are_ignored)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];
    ChakaiMsg m = cf_char('x', 0);

    setup(&in, &d, buf, sizeof buf);
    IT_CHECK_EQ(ishidatami_input_update(NULL, &m), ISHIDATAMI_INPUT_NONE);
    IT_CHECK_EQ(ishidatami_input_update(&in, NULL), ISHIDATAMI_INPUT_NONE);
    IT_CHECK_EQ(ishidatami_input_update(NULL, NULL), ISHIDATAMI_INPUT_NONE);
    IT_CHECK_EQ(in.len, 0);
}

TEST(non_key_modified_and_unknown_keys_are_ignored)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];
    ChakaiMsg f5 = cf_key(KUCHI_KEY_F5, 0);

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b");
    cf_script(&d, "resize:100x40 tick:3 alt+x alt+left alt+bs ctrl+x ctrl+left ctrl+enter tab up down pgup pgdn");
    cf_feed(&d, &f5);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_INPUT_NONE), d.fed - 2);
    IT_CHECK_STR(buf, "ab");
    IT_CHECK_EQ(in.cursor, 2);
    cf_script(&d, "shift+C"); /* Shift is allowed */
    IT_CHECK_STR(buf, "abC");
}

TEST(init_rejects_bad_arguments_and_keeps_the_struct)
{
    IshidatamiInput in;
    char buf[8] = "keep";
    char big[ISHIDATAMI_INPUT_MAX_CAP + 1];

    IT_CHECK_EQ(ishidatami_input_init(NULL, buf, sizeof buf), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_input_init(&in, buf, sizeof buf), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_input_init(&in, NULL, 8), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_input_init(&in, buf, 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_input_init(&in, big, sizeof big), ISHIDATAMI_ERR_ARG);
    IT_CHECK(in.buf == buf);
    IT_CHECK_EQ(in.cap, sizeof buf);
    IT_CHECK_EQ(ishidatami_input_init(&in, big, ISHIDATAMI_INPUT_MAX_CAP), ISHIDATAMI_OK); /* maximum */
    IT_CHECK_EQ(ishidatami_input_init(&in, buf, 2), ISHIDATAMI_OK);                         /* minimum */
}

TEST(set_text_replaces_the_text_and_puts_the_caret_at_the_end)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "x y");
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "n" NICHI "m"), ISHIDATAMI_OK);
    IT_CHECK_STR(buf, "n" NICHI "m");
    IT_CHECK_EQ(in.len, 5);
    IT_CHECK_EQ(in.cursor, 5);
    cf_script(&d, "!");
    IT_CHECK_STR(buf, "n" NICHI "m!");
    IT_CHECK_EQ(ishidatami_input_set_text(&in, ""), ISHIDATAMI_OK); /* clears */
    IT_CHECK_EQ(in.len, 0);
    IT_CHECK_EQ(in.cursor, 0);
    IT_CHECK_STR(buf, "");
}

TEST(set_text_is_all_or_nothing)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[8];

    setup(&in, &d, buf, sizeof buf);
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "abc"), ISHIDATAMI_OK);
    IT_CHECK_EQ(ishidatami_input_set_text(NULL, "x"), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_input_set_text(&in, NULL), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "a\nb"), ISHIDATAMI_ERR_ARG);   /* control character */
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "a\xFF" "b"), ISHIDATAMI_ERR_ARG); /* invalid UTF-8 */
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "1234567"), ISHIDATAMI_OK);     /* exact fit: 7 + NUL */
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "12345678"), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_STR(buf, "1234567");
    in.max_chars = 2;
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "abc"), ISHIDATAMI_ERR_BUFFER);
    IT_CHECK_EQ(ishidatami_input_set_text(&in, NICHI NICHI), ISHIDATAMI_OK);
    IT_CHECK_STR(buf, NICHI NICHI);
}

TEST(set_width_keeps_the_caret_in_view_and_retains_the_scroll)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[32];

    setup(&in, &d, buf, sizeof buf);
    IT_CHECK_EQ(ishidatami_input_set_width(&in, 5), ISHIDATAMI_OK);
    cf_script(&d, "a b c d");
    IT_CHECK_EQ(in.scroll, 0); /* "abcd" and the caret cell fit in 5 columns */
    cf_script(&d, "e f g h");
    IT_CHECK_EQ(in.scroll, 4); /* "efgh" + caret */
    cf_script(&d, "left left left left left");
    IT_CHECK_EQ(in.cursor, 3);
    IT_CHECK_EQ(in.scroll, 3); /* the window follows the caret leftwards */
    cf_script(&d, "home");
    IT_CHECK_EQ(in.scroll, 0);
    cf_script(&d, "end");
    IT_CHECK_EQ(in.scroll, 4);
    IT_CHECK_EQ(ishidatami_input_set_width(&in, 0), ISHIDATAMI_OK); /* unknown again */
    IT_CHECK_EQ(in.scroll, 0);
    IT_CHECK_EQ(ishidatami_input_set_width(&in, -1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_input_set_width(&in, ISHIDATAMI_MAX_VIEW_WIDTH + 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_input_set_width(NULL, 3), ISHIDATAMI_ERR_ARG);
}

TEST(deleting_text_pulls_the_window_back)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[32];

    setup(&in, &d, buf, sizeof buf);
    ishidatami_input_set_width(&in, 5);
    cf_script(&d, "a b c d e f g h");
    IT_CHECK_EQ(in.scroll, 4);
    cf_script(&d, "bs bs bs bs");
    IT_CHECK_STR(buf, "abcd");
    IT_CHECK_EQ(in.scroll, 0); /* everything fits again: no blank space on the left */
}

TEST(reinit_starts_with_an_empty_text)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b c");
    in.max_chars = 2;
    in.focused = false;
    IT_CHECK_EQ(ishidatami_input_init(&in, buf, sizeof buf), ISHIDATAMI_OK);
    IT_CHECK_STR(buf, "");
    IT_CHECK_EQ(in.max_chars, 0);
    IT_CHECK(in.focused);
    cf_script(&d, "z");
    IT_CHECK_STR(buf, "z");
}

TEST(inconsistent_state_is_ignored_not_fatal)
{
    IshidatamiInput in;
    CfDriver d;
    char buf[16];

    setup(&in, &d, buf, sizeof buf);
    cf_script(&d, "a b");
    in.cursor = 9; /* beyond the text */
    cf_script(&d, "c bs left");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_INPUT_NONE), 3);
    in.cursor = 2;
    in.buf = NULL;
    cf_script(&d, "c");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    in.buf = buf;
    buf[2] = 'q'; /* no NUL where `len` says */
    buf[3] = '\0';
    cf_script(&d, "c");
    IT_CHECK_EQ(d.last, ISHIDATAMI_INPUT_NONE);
    IT_CHECK_EQ(ishidatami_input_set_text(&in, "x"), ISHIDATAMI_ERR_STATE);
    IT_CHECK_EQ(ishidatami_input_set_width(&in, 4), ISHIDATAMI_ERR_STATE);
    buf[2] = '\0';
    in.cursor = 1; /* back to a consistent state */
    cf_script(&d, "c");
    IT_CHECK_STR(buf, "acb");
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(init_sets_defaults),
        IT_CASE(typing_inserts_characters_at_the_end),
        IT_CASE(left_and_right_move_the_caret_and_typing_inserts_there),
        IT_CASE(backspace_deletes_before_the_caret_and_stops_at_the_start),
        IT_CASE(delete_removes_the_character_under_the_caret),
        IT_CASE(home_end_and_ctrl_a_ctrl_e_jump),
        IT_CASE(ctrl_u_ctrl_k_and_ctrl_w_delete_ranges),
        IT_CASE(multibyte_characters_move_and_delete_as_one_step),
        IT_CASE(combining_marks_stay_with_their_base_character),
        IT_CASE(enter_submits_and_esc_cancels_without_changing_the_text),
        IT_CASE(a_full_buffer_drops_further_characters),
        IT_CASE(max_chars_counts_characters_not_bytes),
        IT_CASE(control_and_invalid_characters_are_not_inserted),
        IT_CASE(unfocused_input_ignores_keys_until_focused_again),
        IT_CASE(null_arguments_are_ignored),
        IT_CASE(non_key_modified_and_unknown_keys_are_ignored),
        IT_CASE(init_rejects_bad_arguments_and_keeps_the_struct),
        IT_CASE(set_text_replaces_the_text_and_puts_the_caret_at_the_end),
        IT_CASE(set_text_is_all_or_nothing),
        IT_CASE(set_width_keeps_the_caret_in_view_and_retains_the_scroll),
        IT_CASE(deleting_text_pulls_the_window_back),
        IT_CASE(reinit_starts_with_an_empty_text),
        IT_CASE(inconsistent_state_is_ignored_not_fatal),
    };
    return it_main("test_input_update", cases, sizeof cases / sizeof cases[0], argc, argv);
}
