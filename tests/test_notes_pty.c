/*
 * Integration test (label: integration, Linux): runs examples/notes_screen (input + viewport) inside
 * a pseudo-terminal that this test creates, types into it, scrolls it, and checks what the demo drew,
 * its exit status and that the terminal modes are restored. See pty_harness.h for the mechanics.
 *
 * usage: test_notes_pty <path-to-notes_screen> <scenario>
 *   scenarios: utf8_note, edit_keys, scroll_notes, quit_ctrl_c, not_a_tty
 */
#include "pty_harness.h"

#define KEY_DOWN "\x1b[B"
#define KEY_PAGE_DOWN    "\x1b[6~"

/* Spawn, wait for the alt screen and the first frame (the input has the focus). */
static int start_and_wait_first_frame(void)
{
    if (start(80, 24) != 0) {
        return 0;
    }
    /* in frame order: the title, the help line, then the widgets (the input last) */
    if (!expect(ALT_ENTER) || !expect("Notes - Ishidatami demo") || !expect("Enter add, Tab notes, Esc quit") ||
        !expect("ype a note, Enter adds it")) {
        return 0;
    }
    CHECK(termios_is_raw());
    return 1;
}

/* Type `text` and press Enter; wait until the demo says it added note number `n`. */
static int add_note(const char *text, int n)
{
    char status[32];

    send_keys(text);
    send_keys("\r");
    snprintf(status, sizeof status, "Added note %d.", n);
    return expect(status);
}

static void scenario_utf8_note(void)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("caf\xC3\xA9");
    CHECK(expect("caf\xC3\xA9")); /* the input echoes the multibyte text as typed */
    send_keys("\r");
    CHECK(expect("Added note 1."));
    CHECK(expect("caf\xC3\xA9")); /* now it is a line of the notes viewport */
    CHECK(expect("ype a note, Enter adds it")); /* the input is empty again */
    send_keys("\xE6\x97\xA5\xE6\x9C\xAC"); /* two wide characters */
    send_keys("\r");
    CHECK(expect("Notes: 1-2 of 2")); /* the header comes before the status in a frame */
    CHECK(expect("Added note 2."));
    CHECK(expect("\xE6\x97\xA5\xE6\x9C\xAC"));
    send_keys("\x1b"); /* Esc in the input quits */
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("notes_screen: 2 notes")); /* printed on the main screen */
    check_clean_exit();
    finish_session();
}

static void scenario_edit_keys(void)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("hello");
    send_keys("\x1b[H");  /* Home */
    send_keys("\x1b[3~"); /* Delete: removes the h */
    send_keys("\x1b[F");  /* End */
    send_keys("!");
    send_keys("\x1b[D\x1b[D"); /* Left Left: between "ell" and "o!" */
    send_keys("\x7f");         /* Backspace: removes the second l */
    send_keys("\r");
    CHECK(expect("Added note 1."));
    CHECK(expect("elo!")); /* the edited text, one line of the viewport */
    send_keys("\x03");
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("notes_screen: 1 notes"));
    check_clean_exit();
    finish_session();
}

static void scenario_scroll_notes(void)
{
    int i;

    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    for (i = 1; i <= 12; i++) {
        char text[16];

        snprintf(text, sizeof text, "line%02d", i);
        if (i == 12) { /* the header (row 4) comes before the status line in a frame */
            send_keys(text);
            send_keys("\r");
            CHECK(expect("Notes: 3-12 of 12")); /* following the tail: 10 rows show lines 3..12 */
            CHECK(expect("Added note 12."));
        } else if (!add_note(text, i)) {
            CHECK(0);
            finish_session();
            return;
        }
    }
    send_keys("\t");                    /* focus the notes */
    CHECK(expect("> Notes: 3-12 of 12"));
    send_keys("g");
    CHECK(expect("Notes: 1-10 of 12"));
    CHECK(expect("line01"));
    send_keys(KEY_DOWN);
    CHECK(expect("Notes: 2-11 of 12"));
    send_keys(KEY_PAGE_DOWN);
    CHECK(expect("Notes: 3-12 of 12")); /* clamped: the last line is at the bottom */
    CHECK(expect("line12"));
    send_keys("q"); /* q quits from the notes */
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("notes_screen: 12 notes"));
    check_clean_exit();
    finish_session();
}

static void scenario_quit_ctrl_c(void)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("\x03");
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("notes_screen: 0 notes"));
    check_clean_exit();
    finish_session();
}

static void scenario_not_a_tty(void)
{
    run_not_a_tty("notes_screen:");
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <notes_screen> <scenario>\n", argv[0]);
        return 2;
    }
    g_demo = argv[1];
    if (strcmp(argv[2], "utf8_note") == 0) {
        scenario_utf8_note();
    } else if (strcmp(argv[2], "edit_keys") == 0) {
        scenario_edit_keys();
    } else if (strcmp(argv[2], "scroll_notes") == 0) {
        scenario_scroll_notes();
    } else if (strcmp(argv[2], "quit_ctrl_c") == 0) {
        scenario_quit_ctrl_c();
    } else if (strcmp(argv[2], "not_a_tty") == 0) {
        scenario_not_a_tty();
    } else {
        fprintf(stderr, "unknown scenario %s\n", argv[2]);
        return 2;
    }
    if (g_failures != 0) {
        fprintf(stderr, "test_notes_pty %s: %d checks FAILED\n", argv[2], g_failures);
        return 1;
    }
    printf("test_notes_pty %s: ok\n", argv[2]);
    return 0;
}
