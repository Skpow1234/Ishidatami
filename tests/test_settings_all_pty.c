/*
 * Integration test (label: integration, Linux): runs examples/settings_all (list + input + viewport +
 * progress + spinner + confirm, no raw VT in the app) inside a pseudo-terminal that this test creates,
 * drives it with keys and checks what it drew over time: the spinner frames change on Chakai ticks, the
 * progress advances, the quit paths, the terminal restore, and that nothing is written after quitting.
 * See pty_harness.h for the mechanics. Every step waits (bounded) for specific output.
 *
 * usage: test_settings_all_pty <path-to-settings_all> <scenario>
 *   scenarios: apply_yes, progress_advances, spinner_animates, apply_no, cancel_esc, edit_name, edit_cancel,
 *              read_notes, quit_esc, quit_q, quit_ctrl_c, quit_ctrl_c_while_applying,
 *              quit_q_while_applying, not_a_tty
 *
 * Screen is 80 x 24, colour level TRUE (the harness sets COLORTERM=truecolor). Rows are 1-based on the
 * wire: the spinner is at row 17, column 3 (cyan frame), the progress bar on row 16.
 */
#include "pty_harness.h"

#define KEY_DOWN "\x1b[B"
/* the spinner's frame cell: absolute move, then the cyan SGR, then the frame */
#define FRAME0 "\x1b[17;3H\x1b[36m|"
#define FRAME1 "\x1b[17;3H\x1b[36m/"
#define FRAME2 "\x1b[17;3H\x1b[36m-"
#define FRAME3 "\x1b[17;3H\x1b[36m\\"

/* Spawn, wait for the alt screen and the first frame (the list has the focus). The widgets are drawn
 * in this order: title, list, ..., status, hint, and the input (placeholder) last. */
static int start_and_wait_first_frame(void)
{
    if (start(80, 24) != 0) {
        return 0;
    }
    if (!expect(ALT_ENTER) || !expect("Settings - all five widgets (Ishidatami demo)") ||
        !expect("> Edit profile name") || !expect("Pick a setting.") ||
        !expect("Up/Down move, Enter pick, q quit") || !expect("your name")) {
        return 0;
    }
    CHECK(termios_is_raw());
    return 1;
}

/* Down, Down, Enter on "Apply settings" -> the confirm is on screen. */
static int open_confirm(const char *name)
{
    char prompt[64];

    send_keys(KEY_DOWN KEY_DOWN);
    if (!expect("> Apply settings")) {
        return 0;
    }
    send_keys("\r");
    snprintf(prompt, sizeof prompt, "Apply settings for %s?", name);
    return expect(prompt) && expect("y yes, n no");
}

/* "y": the run starts, the first frame of the spinner is drawn. */
static int answer_yes_and_start(void)
{
    send_keys("y");
    return expect(FRAME0) && expect("Applying settings for Guest..."); /* the spinner is drawn before the status */
}

/* Read what the child printed after the alt screen was left and check it is only its summary line. */
static void check_nothing_after_the_summary(const char *summary)
{
    size_t i;

    CHECK(expect(ALT_LEAVE));
    CHECK(expect(summary));
    CHECK(wait_exit());
    for (i = S.mark; i < S.len; i++) { /* the line ending (CR LF) is all that may follow */
        CHECK(S.buf[i] == '\r' || S.buf[i] == '\n');
    }
}

/* Pump `ms` and report whether any new byte arrived. */
static int output_arrives_within(int ms)
{
    const size_t before = S.len;
    const int64_t until = now_ms() + ms;

    while (now_ms() < until) {
        pump(50);
    }
    return S.len != before;
}

static void quit_with(const char *keys, const char *summary)
{
    send_keys(keys);
    CHECK(expect(ALT_LEAVE));
    CHECK(expect(summary));
    check_clean_exit();
    finish_session();
}

static void scenario_apply_yes(void)
{
    if (!start_and_wait_first_frame() || !open_confirm("Guest") || !answer_yes_and_start()) {
        CHECK(0);
        finish_session();
        return;
    }
    CHECK(expect("Done"));                        /* the spinner label, drawn before the status */
    CHECK(expect("Applied settings for Guest.")); /* the status after the last step */
    send_keys("q");
    CHECK(expect(ALT_LEAVE));
    CHECK(expect("settings_all: Applied settings for Guest."));
    check_clean_exit();
    finish_session();
}

static void scenario_progress_advances(void)
{
    static const char *const steps[] = {" 10%", " 20%", " 30%", " 40%", " 50%",
                                        " 60%", " 70%", " 80%", " 90%", "100%"};
    size_t i;

    if (!start_and_wait_first_frame() || !open_confirm("Guest")) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("y");
    CHECK(expect("   0%")); /* the bar starts empty */
    for (i = 0; i < sizeof steps / sizeof steps[0]; i++) {
        CHECK(expect(steps[i])); /* each step arrives on its own tick, in order */
    }
    CHECK(expect("Applied settings for Guest."));
    send_keys("\x03");
    check_nothing_after_the_summary("settings_all: Applied settings for Guest.");
    check_clean_exit();
    finish_session();
}

static void scenario_spinner_animates(void)
{
    if (!start_and_wait_first_frame() || !open_confirm("Guest") || !answer_yes_and_start()) {
        CHECK(0);
        finish_session();
        return;
    }
    /* the frames follow each other on Chakai ticks (80 ms apart), wrapping around after the fourth */
    CHECK(expect(FRAME1));
    CHECK(expect(FRAME2));
    CHECK(expect(FRAME3));
    CHECK(expect(FRAME0));
    CHECK(expect(FRAME1));
    /* finished: the spinner asked for no more ticks, so the screen stays still */
    CHECK(expect("Done"));
    CHECK(expect("Applied settings for Guest."));
    (void)output_arrives_within(300); /* drain the last frame */
    CHECK(!output_arrives_within(600));
    quit_with("q", "settings_all: Applied settings for Guest.");
}

static void scenario_apply_no(void)
{
    if (!start_and_wait_first_frame() || !open_confirm("Guest")) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("n");
    CHECK(expect("Cancelled."));
    CHECK(expect("Up/Down move, Enter pick, q quit")); /* the list has the focus again */
    (void)output_arrives_within(300);                   /* drain the frame */
    CHECK(!output_arrives_within(500));                 /* no spinner, no ticks: the screen is still */
    quit_with("q", "settings_all: Cancelled.");
}

static void scenario_cancel_esc(void)
{
    if (!start_and_wait_first_frame() || !open_confirm("Guest")) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("\x1b"); /* Esc cancels the confirm; it does not quit the demo */
    CHECK(expect("Cancelled."));
    CHECK(expect("Up/Down move, Enter pick, q quit"));
    quit_with("q", "settings_all: Cancelled.");
}

static void scenario_edit_name(void)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("\r"); /* "Edit profile name" is under the cursor */
    CHECK(expect("Editing the profile name."));
    CHECK(expect("Type a name, Enter save, Esc cancel"));
    send_keys("\x15"); /* Ctrl+U: the input starts with the saved name "Guest" */
    send_keys("Ana");
    CHECK(expect("Ana"));
    send_keys("\r");
    CHECK(expect("Profile name: Ana"));
    CHECK(expect("Up/Down move, Enter pick, q quit"));
    if (!open_confirm("Ana")) { /* the confirm uses the new name */
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("n");
    CHECK(expect("Cancelled."));
    quit_with("q", "settings_all: Cancelled.");
}

static void scenario_edit_cancel(void)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys("\r");
    CHECK(expect("Type a name, Enter save, Esc cancel"));
    send_keys("zz");
    CHECK(expect("zz"));
    send_keys("\x1b"); /* Esc leaves the input, it does not quit */
    CHECK(expect("Edit cancelled."));
    CHECK(expect("Up/Down move, Enter pick, q quit"));
    quit_with("q", "settings_all: Edit cancelled.");
}

static void scenario_read_notes(void)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    send_keys(KEY_DOWN "\r"); /* "Read release notes" */
    CHECK(expect("> Release notes")); /* the header is drawn before the status line */
    CHECK(expect("Reading the release notes."));
    send_keys(KEY_DOWN);
    CHECK(expect("0.2.0  input and viewport")); /* the 5th line scrolls into the 4-row window */
    send_keys("G"); /* End: the last line */
    CHECK(expect("strings: the widgets do all of it."));
    send_keys("\x1b"); /* Esc goes back to the list */
    CHECK(expect("Pick a setting."));
    CHECK(expect("Up/Down move, Enter pick, q quit"));
    quit_with("q", "settings_all: Pick a setting.");
}

static void scenario_quit(const char *keys)
{
    if (!start_and_wait_first_frame()) {
        CHECK(0);
        finish_session();
        return;
    }
    quit_with(keys, "settings_all: Pick a setting.");
}

/* Quit in the middle of a run: ticks are pending; nothing may be drawn after the alt screen is left. */
static void scenario_quit_while_applying(const char *keys)
{
    if (!start_and_wait_first_frame() || !open_confirm("Guest") || !answer_yes_and_start()) {
        CHECK(0);
        finish_session();
        return;
    }
    CHECK(expect(FRAME1)); /* the animation is running */
    send_keys(keys);
    check_nothing_after_the_summary("settings_all: Applying settings for Guest...");
    check_clean_exit();
    finish_session();
}

static void scenario_not_a_tty(void)
{
    run_not_a_tty("settings_all:");
}

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: %s <settings_all> <scenario>\n", argv[0]);
        return 2;
    }
    g_demo = argv[1];
    if (strcmp(argv[2], "apply_yes") == 0) {
        scenario_apply_yes();
    } else if (strcmp(argv[2], "progress_advances") == 0) {
        scenario_progress_advances();
    } else if (strcmp(argv[2], "spinner_animates") == 0) {
        scenario_spinner_animates();
    } else if (strcmp(argv[2], "apply_no") == 0) {
        scenario_apply_no();
    } else if (strcmp(argv[2], "cancel_esc") == 0) {
        scenario_cancel_esc();
    } else if (strcmp(argv[2], "edit_name") == 0) {
        scenario_edit_name();
    } else if (strcmp(argv[2], "edit_cancel") == 0) {
        scenario_edit_cancel();
    } else if (strcmp(argv[2], "read_notes") == 0) {
        scenario_read_notes();
    } else if (strcmp(argv[2], "quit_esc") == 0) {
        scenario_quit("\x1b");
    } else if (strcmp(argv[2], "quit_q") == 0) {
        scenario_quit("q");
    } else if (strcmp(argv[2], "quit_ctrl_c") == 0) {
        scenario_quit("\x03");
    } else if (strcmp(argv[2], "quit_ctrl_c_while_applying") == 0) {
        scenario_quit_while_applying("\x03");
    } else if (strcmp(argv[2], "quit_q_while_applying") == 0) {
        scenario_quit_while_applying("q");
    } else if (strcmp(argv[2], "not_a_tty") == 0) {
        scenario_not_a_tty();
    } else {
        fprintf(stderr, "unknown scenario %s\n", argv[2]);
        return 2;
    }
    if (g_failures != 0) {
        fprintf(stderr, "test_settings_all_pty %s: %d checks FAILED\n", argv[2], g_failures);
        return 1;
    }
    printf("test_settings_all_pty %s: ok\n", argv[2]);
    return 0;
}
