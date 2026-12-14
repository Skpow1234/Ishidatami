/* List widget: state + update (scripted messages in, state and events out). */
#include <ishidatami/list.h>

#include "ishidatami_test.h"

static const char *const k_items3[] = {"alpha", "beta", "gamma"};
static const char *const k_items10[] = {"i0", "i1", "i2", "i3", "i4", "i5", "i6", "i7", "i8", "i9"};
static const char *const k_one[] = {"only"};

static int list_adapter(void *w, const ChakaiMsg *m)
{
    return (int)ishidatami_list_update((IshidatamiList *)w, m);
}

static void setup(IshidatamiList *l, CfDriver *d, const char *const *items, int count)
{
    IT_CHECK_EQ(ishidatami_list_init(l, items, count), ISHIDATAMI_OK);
    cf_driver_init(d, list_adapter, l);
}

TEST(init_sets_defaults)
{
    IshidatamiList l;

    memset(&l, 0xAB, sizeof l);
    IT_CHECK_EQ(ishidatami_list_init(&l, k_items3, 3), ISHIDATAMI_OK);
    IT_CHECK(l.items == k_items3);
    IT_CHECK_EQ(l.count, 3);
    IT_CHECK_EQ(l.cursor, 0);
    IT_CHECK_EQ(l.offset, 0);
    IT_CHECK_EQ(l.selected, -1);
    IT_CHECK_EQ(l.height, 0);
    IT_CHECK(l.focused);
    IT_CHECK(!l.wrap);
}

TEST(down_and_up_move_the_cursor)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    IT_CHECK_EQ(cf_script(&d, "down"), 1);
    IT_CHECK_EQ(l.cursor, 1);
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_MOVED);
    IT_CHECK_EQ(cf_script(&d, "down up up"), 3);
    IT_CHECK_EQ(l.cursor, 0);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_MOVED), 4);
    IT_CHECK_EQ(l.selected, -1);
}

TEST(cursor_clamps_at_both_ends_by_default)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    cf_script(&d, "up");
    IT_CHECK_EQ(l.cursor, 0);
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_NONE);
    cf_script(&d, "down down down down");
    IT_CHECK_EQ(l.cursor, 2);
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_NONE);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_MOVED), 2);
}

TEST(wrap_mode_wraps_around)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    l.wrap = true;
    cf_script(&d, "up");
    IT_CHECK_EQ(l.cursor, 2);
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_MOVED);
    cf_script(&d, "down");
    IT_CHECK_EQ(l.cursor, 0);
    cf_script(&d, "down down down");
    IT_CHECK_EQ(l.cursor, 0);
}

TEST(enter_selects_the_item_under_the_cursor)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    cf_script(&d, "down enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_SELECTED);
    IT_CHECK_EQ(l.selected, 1);
    IT_CHECK_EQ(l.cursor, 1);
    cf_script(&d, "down"); /* moving does not change the selection */
    IT_CHECK_EQ(l.selected, 1);
    cf_script(&d, "enter");
    IT_CHECK_EQ(l.selected, 2);
}

TEST(repeated_enter_reports_the_same_selection)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    cf_script(&d, "enter enter enter");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_SELECTED), 3);
    IT_CHECK_EQ(l.selected, 0);
    IT_CHECK_EQ(l.cursor, 0);
}

TEST(vim_keys_home_and_end)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items10, 10);
    cf_script(&d, "j j j");
    IT_CHECK_EQ(l.cursor, 3);
    cf_script(&d, "k");
    IT_CHECK_EQ(l.cursor, 2);
    cf_script(&d, "G");
    IT_CHECK_EQ(l.cursor, 9);
    cf_script(&d, "g");
    IT_CHECK_EQ(l.cursor, 0);
    cf_script(&d, "end");
    IT_CHECK_EQ(l.cursor, 9);
    cf_script(&d, "home");
    IT_CHECK_EQ(l.cursor, 0);
}

TEST(empty_list_is_inert)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, NULL, 0);
    IT_CHECK_EQ(cf_script(&d, "down up enter home end pgdn pgup j"), 8);
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_NONE), 8);
    IT_CHECK_EQ(l.cursor, 0);
    IT_CHECK_EQ(l.selected, -1);
}

TEST(single_item_list)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_one, 1);
    cf_script(&d, "down up end home");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_NONE), 4);
    IT_CHECK_EQ(l.cursor, 0);
    l.wrap = true; /* wrapping onto itself is not a move either */
    cf_script(&d, "down up");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_MOVED), 0);
    cf_script(&d, "enter");
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_SELECTED);
    IT_CHECK_EQ(l.selected, 0);
}

TEST(unfocused_list_ignores_keys)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    l.focused = false;
    cf_script(&d, "down down enter end");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_NONE), 4);
    IT_CHECK_EQ(l.cursor, 0);
    IT_CHECK_EQ(l.selected, -1);
    l.focused = true;
    cf_script(&d, "down");
    IT_CHECK_EQ(l.cursor, 1);
}

TEST(null_arguments_are_ignored)
{
    IshidatamiList l;
    CfDriver d;
    ChakaiMsg m = cf_key(KUCHI_KEY_DOWN, 0);

    setup(&l, &d, k_items3, 3);
    IT_CHECK_EQ(ishidatami_list_update(NULL, &m), ISHIDATAMI_LIST_NONE);
    IT_CHECK_EQ(ishidatami_list_update(&l, NULL), ISHIDATAMI_LIST_NONE);
    IT_CHECK_EQ(ishidatami_list_update(NULL, NULL), ISHIDATAMI_LIST_NONE);
    IT_CHECK_EQ(l.cursor, 0);
}

TEST(non_key_and_modified_keys_are_ignored)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    cf_script(&d, "resize:80x24 ctrl+down alt+down ctrl+j alt+enter ctrl+c");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_NONE), d.fed);
    IT_CHECK_EQ(l.cursor, 0);
    IT_CHECK_EQ(l.selected, -1);
    cf_script(&d, "shift+down"); /* shift alone does not block a key */
    IT_CHECK_EQ(l.cursor, 1);
}

TEST(unknown_keys_are_ignored)
{
    IshidatamiList l;
    CfDriver d;
    ChakaiMsg none = cf_key(KUCHI_KEY_NONE, 0);
    ChakaiMsg f1 = cf_key(KUCHI_KEY_F1, 0);
    ChakaiMsg bogus_type = cf_key(KUCHI_KEY_DOWN, 0);

    bogus_type.type = (ChakaiMsgType)99;
    setup(&l, &d, k_items3, 3);
    cf_feed(&d, &none);
    cf_feed(&d, &f1);
    cf_feed(&d, &bogus_type);
    cf_script(&d, "x bs tab left right");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_NONE), d.fed);
    IT_CHECK_EQ(l.cursor, 0);
}

TEST(init_rejects_invalid_arguments_and_keeps_the_struct)
{
    IshidatamiList l;

    IT_CHECK_EQ(ishidatami_list_init(NULL, k_items3, 3), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_list_init(&l, k_items3, 3), ISHIDATAMI_OK);
    l.cursor = 2;
    IT_CHECK_EQ(ishidatami_list_init(&l, k_items3, -1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_list_init(&l, NULL, 3), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_list_init(&l, k_items3, ISHIDATAMI_LIST_MAX_ITEMS + 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(l.cursor, 2); /* untouched by the failed calls */
    IT_CHECK_EQ(l.count, 3);
    IT_CHECK_EQ(ishidatami_list_init(&l, NULL, 0), ISHIDATAMI_OK); /* an empty list needs no array */
    IT_CHECK_EQ(l.count, 0);
}

TEST(item_count_limit)
{
    static const char *big[ISHIDATAMI_LIST_MAX_ITEMS + 1];
    IshidatamiList l;
    CfDriver d;
    int i;

    for (i = 0; i <= ISHIDATAMI_LIST_MAX_ITEMS; i++) {
        big[i] = "x";
    }
    setup(&l, &d, big, ISHIDATAMI_LIST_MAX_ITEMS); /* exactly the maximum is fine */
    cf_script(&d, "end");
    IT_CHECK_EQ(l.cursor, ISHIDATAMI_LIST_MAX_ITEMS - 1);
    cf_script(&d, "down");
    IT_CHECK_EQ(l.cursor, ISHIDATAMI_LIST_MAX_ITEMS - 1);
    IT_CHECK_EQ(ishidatami_list_init(&l, big, ISHIDATAMI_LIST_MAX_ITEMS + 1), ISHIDATAMI_ERR_ARG);
}

TEST(reinit_resets_the_list)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items10, 10);
    l.wrap = true;
    cf_script(&d, "j j enter");
    IT_CHECK_EQ(l.selected, 2);
    IT_CHECK_EQ(ishidatami_list_init(&l, k_items3, 3), ISHIDATAMI_OK);
    IT_CHECK_EQ(l.count, 3);
    IT_CHECK_EQ(l.cursor, 0);
    IT_CHECK_EQ(l.selected, -1);
    IT_CHECK(!l.wrap); /* defaults are back */
    cf_script(&d, "end");
    IT_CHECK_EQ(l.cursor, 2);
}

TEST(page_keys_move_by_height)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items10, 10);
    cf_script(&d, "pgdn"); /* height unknown: one row */
    IT_CHECK_EQ(l.cursor, 1);
    IT_CHECK_EQ(ishidatami_list_set_height(&l, 4), ISHIDATAMI_OK);
    cf_script(&d, "pgdn");
    IT_CHECK_EQ(l.cursor, 5);
    cf_script(&d, "pgdn pgdn");
    IT_CHECK_EQ(l.cursor, 9);
    cf_script(&d, "pgup");
    IT_CHECK_EQ(l.cursor, 5);
    cf_script(&d, "pgup pgup pgup");
    IT_CHECK_EQ(l.cursor, 0);
}

TEST(scroll_offset_follows_the_cursor)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items10, 10);
    IT_CHECK_EQ(ishidatami_list_set_height(&l, 3), ISHIDATAMI_OK);
    cf_script(&d, "down down");
    IT_CHECK_EQ(l.offset, 0); /* still inside the window */
    cf_script(&d, "down");
    IT_CHECK_EQ(l.cursor, 3);
    IT_CHECK_EQ(l.offset, 1);
    cf_script(&d, "end");
    IT_CHECK_EQ(l.offset, 7); /* last window, no blank rows */
    cf_script(&d, "up");
    IT_CHECK_EQ(l.offset, 7); /* retained: cursor 8 is still visible */
    cf_script(&d, "up up");
    IT_CHECK_EQ(l.cursor, 6);
    IT_CHECK_EQ(l.offset, 6);
    cf_script(&d, "home");
    IT_CHECK_EQ(l.offset, 0);
}

TEST(set_height_validates_and_reclamps)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items10, 10);
    cf_script(&d, "end");
    IT_CHECK_EQ(ishidatami_list_set_height(&l, 4), ISHIDATAMI_OK);
    IT_CHECK_EQ(l.offset, 6); /* cursor 9 pulled into view */
    IT_CHECK_EQ(ishidatami_list_set_height(&l, -1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_list_set_height(&l, ISHIDATAMI_MAX_VIEW_HEIGHT + 1), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(ishidatami_list_set_height(NULL, 3), ISHIDATAMI_ERR_ARG);
    IT_CHECK_EQ(l.height, 4);
    l.cursor = 99; /* hand-edited, inconsistent */
    IT_CHECK_EQ(ishidatami_list_set_height(&l, 2), ISHIDATAMI_ERR_STATE);
}

TEST(inconsistent_state_is_ignored_not_fatal)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    l.cursor = 99;
    cf_script(&d, "down enter");
    IT_CHECK_EQ(cf_count_event(&d, ISHIDATAMI_LIST_NONE), 2);
    IT_CHECK_EQ(l.cursor, 99);
    IT_CHECK_EQ(l.selected, -1);
    l.cursor = 0;
    l.count = ISHIDATAMI_LIST_MAX_ITEMS + 5;
    cf_script(&d, "down");
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_NONE);
    l.count = 3;
    l.items = NULL;
    cf_script(&d, "down");
    IT_CHECK_EQ(d.last, ISHIDATAMI_LIST_NONE);
}

TEST(script_driver_rejects_a_bad_token)
{
    IshidatamiList l;
    CfDriver d;

    setup(&l, &d, k_items3, 3);
    IT_CHECK_EQ(cf_script(&d, "down bogus down"), -1); /* the fake itself is checked too */
    IT_CHECK_EQ(l.cursor, 1);
    IT_CHECK_EQ(cf_script(&d, ""), 0);
    IT_CHECK_EQ(cf_script(&d, "resize:80x24x"), -1);
}

int main(int argc, char **argv)
{
    static const it_case cases[] = {
        IT_CASE(init_sets_defaults),
        IT_CASE(down_and_up_move_the_cursor),
        IT_CASE(cursor_clamps_at_both_ends_by_default),
        IT_CASE(wrap_mode_wraps_around),
        IT_CASE(enter_selects_the_item_under_the_cursor),
        IT_CASE(repeated_enter_reports_the_same_selection),
        IT_CASE(vim_keys_home_and_end),
        IT_CASE(empty_list_is_inert),
        IT_CASE(single_item_list),
        IT_CASE(unfocused_list_ignores_keys),
        IT_CASE(null_arguments_are_ignored),
        IT_CASE(non_key_and_modified_keys_are_ignored),
        IT_CASE(unknown_keys_are_ignored),
        IT_CASE(init_rejects_invalid_arguments_and_keeps_the_struct),
        IT_CASE(item_count_limit),
        IT_CASE(reinit_resets_the_list),
        IT_CASE(page_keys_move_by_height),
        IT_CASE(scroll_offset_follows_the_cursor),
        IT_CASE(set_height_validates_and_reclamps),
        IT_CASE(inconsistent_state_is_ignored_not_fatal),
        IT_CASE(script_driver_rejects_a_bad_token),
    };
    return it_main("test_list_update", cases, sizeof cases / sizeof cases[0], argc, argv);
}
