/*
 * Integration test (label: integration, Linux): runs examples/settings_screen inside a
 * pseudo-terminal that this test creates, drives it with keys, and checks what the demo drew,
 * its exit status and that the terminal modes are restored.
 *
 * Deterministic by construction: every step waits (bounded) for specific output before the
 * next input is sent; nothing relies on sleeping.
 *
 * usage: test_settings_pty <path-to-settings_screen> <scenario>
 *   scenarios: pick_yes, pick_no, quit_esc, quit_ctrl_c, not_a_tty
 */
#include "pty_harness.h"

/* Spawn, wait for the alt screen and the first frame with the cursor on the first item. */
static int start_and_wait_first_frame(void)
{
    if (start(80, 24) != 0) {
        return 0;
    }
    if (!expect(ALT_ENTER) || !expect("Settings - Ishidatami demo") || !expect("> Dark theme") ||
        !expect("Up/Down move, Enter pick, q quit")) {
        return 0;
    }
    CHECK(termios_is_raw());
    return 1;
}


/* Down, Enter -> the confirm about "Compact layout" is on screen. */
static int pick_second_item(void)
{
    send_keys("\x1b[B"); /* Down */
    if (!expect("> Compact layout")) {
        return 0;
    }
    send_keys("\r"); /* Enter */
    return expect("Apply \"Compact layout\"?") && expect("y yes, n no");
}

static void scenario_pick_yes(void)
{
    if (!start_and_wait_first_frame() || !pick_second_item()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("y");
    CHECK(expect("Applied: Compact layout"));
    CHECK(expect("Up/Down move, Enter pick, q quit")); /* focus is back on the list */
    send_keys("q");
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("settings_screen: Applied: Compact layout")); /* printed on the main screen */
    check_clean_exit();
    finish_session();
}

static void scenario_pick_no(void)
{
    if (!start_and_wait_first_frame() || !pick_second_item()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("\x1b"); /* Esc cancels the confirm; it does not quit the demo */
    CHECK(expect("Cancelled: Compact layout"));
    CHECK(expect("Up/Down move, Enter pick, q quit"));
    send_keys("q");
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("settings_screen: Cancelled: Compact layout"));
    check_clean_exit();
    finish_session();
}

static void scenario_quit_key(const char *keys)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys(keys);
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("settings_screen: Pick a setting."));
    check_clean_exit();
    finish_session();
}

static void scenario_not_a_tty(void)
{
    run_not_a_tty("settings_screen:");
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <settings_screen> <scenario>\n", argv[0]);
        return 2;
    }
    g_demo = argv[1];
    if (strcmp(argv[2], "pick_yes") == 0) {
        scenario_pick_yes();
    } else if (strcmp(argv[2], "pick_no") == 0) {
        scenario_pick_no();
    } else if (strcmp(argv[2], "quit_esc") == 0) {
        scenario_quit_key("\x1b");
    } else if (strcmp(argv[2], "quit_ctrl_c") == 0) {
        scenario_quit_key("\x03");
    } else if (strcmp(argv[2], "not_a_tty") == 0) {
        scenario_not_a_tty();
    } else {
        fprintf(stderr, "unknown scenario %s\n", argv[2]);
        return 2;
    }
    if (g_failures != 0) {
        fprintf(stderr, "test_settings_pty %s: %d checks FAILED\n", argv[2], g_failures);
        return 1;
    }
    printf("test_settings_pty %s: ok\n", argv[2]);
    return 0;
}
