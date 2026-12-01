/* The keyboard marker word and the keyboard form of the hint rows. */

#include <string.h>

#include <robco/kbd.h>
#include "dg_fmt.h"
#include "kbdtext.h"
#include "maintscr.h"
#include "menulines.h"
#include "mt_ui.h"
#include "rc_test.h"

#define ROWS 11

/* Copies of the literals of maint/t_*.c, each named by its file and line. */
static const char *const clock_keys =   /* maint/t_clock.c, the key row of the form */
    "LEFT/RIGHT: field  UP/DOWN: change  0-9: type  ENTER: write  ESC: cancel";
static const char *const clock_ask =    /* maint/t_clock.c, the question, with a time from dt_format_iso() */
    "Write 2026-11-30T14:15:00 to the clock chip? ENTER or Y: yes. Other keys: no.";
static const char *const users_ask =    /* maint/t_users.c, the question */
    "Every account goes back to the default. ENTER or Y: yes. Other keys: no.";
static const char *const view_pick =    /* maint/t_view.c, the file list */
    "Choose a file. UP/DOWN: move   ENTER: view   ESC: back";
static const char *const view_empty =   /* maint/t_view.c, the pager of an empty file */
    "No lines.   ESC or ENTER: close";
static const char *const view_page =    /* maint/t_view.c, the pager, with three numbers */
    "Lines 1-20 of 300.   UP/DOWN: page   ESC or ENTER: close";

/* The eleven rows, the screen width each must fit, and their keyboard form. */
static const char *row_text(unsigned i, char *buf, size_t size)
{
    switch (i) {
    case 0: return mfb_line_help();
    case 1: mfb_line_status(buf, size, 0, 1, 0, "UOS", 0); return buf;
    case 2: return mfb_ms_help();
    case 3: return mt_line_help();
    case 4: return clock_keys;
    case 5: return clock_ask;
    case 6: return users_ask;
    case 7: return view_pick;
    case 8: return view_empty;
    case 9: return view_page;
    default: return dg_line_help();
    }
}

static const char *const forms[ROWS] = {
    "ALT+I/K or 1-8: select   RETURN: boot   M: maintenance   R: reboot",
    "Countdown stopped. Press RETURN to boot.",
    "ALT+I/K: move   RETURN: run   ESC or Q: back to the boot menu",
    "ALT+I/K, 1-6: select   RETURN: start   ESC: stop or cancel",
    "ALT+J/L: field  ALT+I/K: change  0-9: type  RETURN: write  ESC: cancel",
    "Write 2026-11-30T14:15:00 to the clock chip? RETURN or Y: yes. Other keys: no.",
    "Every account goes back to the default. RETURN or Y: yes. Other keys: no.",
    "Choose a file. ALT+I/K: move   RETURN: view   ESC: back",
    "No lines.   ESC or RETURN: close",
    "Lines 1-20 of 300.   ALT+I/K: page   ESC or RETURN: close",
    "ALT+I/K, 0-9, A, R: select   RETURN: start   ESC: stop a test",
};

TEST(result_names)
{
    CHECK_STR(mfb_kbd_result(0, 0), "active");
    CHECK_STR(mfb_kbd_result(0, KBD_ERR_ABSENT), "active");
    CHECK_STR(mfb_kbd_result(INPUT_ERR_NO_CHIP, KBD_ERR_ABSENT), "absent");
    CHECK_STR(mfb_kbd_result(INPUT_ERR_NO_CHIP, KBD_ERR_BUS), "error");
    CHECK_STR(mfb_kbd_result(INPUT_ERR_NO_CHIP, KBD_ERR_ID), "error");
    CHECK_STR(mfb_kbd_result(INPUT_ERR_NO_CHIP, 0), "error");
    CHECK_STR(mfb_kbd_result(INPUT_ERR_STATE, KBD_ERR_ABSENT), "error");
    CHECK_STR(mfb_kbd_result(INPUT_ERR_SPACE, 0), "error");
}

TEST(hint_stays_without_the_keyboard)
{
    char row[160];
    char out[160];
    unsigned i;

    for (i = 0; i < ROWS; i++) {
        const char *text = row_text(i, row, sizeof(row));

        mfb_key_hint(out, sizeof(out), text, 0);
        CHECK_STR(out, text);
    }
}

TEST(hint_names_the_keys_of_the_keyboard)
{
    char row[160];
    char out[160];
    unsigned i;

    for (i = 0; i < ROWS; i++) {
        mfb_key_hint(out, sizeof(out), row_text(i, row, sizeof(row)), 1);
        CHECK_STR(out, forms[i]);
        CHECK(strstr(out, "UP/DOWN") == NULL);
        CHECK(strstr(out, "LEFT/RIGHT") == NULL);
        CHECK(strstr(out, "ENTER") == NULL);
        /* The agent and MAINT.SYS draw 79 columns, DIAG.SYS fewer than DG_MIN_COLS. */
        CHECK(strlen(out) < (i == ROWS - 1 ? DG_MIN_COLS : 80u));
    }
}

TEST(hint_takes_whole_words_only)
{
    char out[64];

    mfb_key_hint(out, sizeof(out), "ENTERED CENTER ENTER", 1);
    CHECK_STR(out, "ENTERED CENTER RETURN");
    mfb_key_hint(out, sizeof(out), "ENTER or ENTER", 1);
    CHECK_STR(out, "RETURN or RETURN");
    mfb_key_hint(out, sizeof(out), "XUP/DOWN UP/DOWNS UP/DOWN.", 1);
    CHECK_STR(out, "XUP/DOWN UP/DOWNS ALT+I/K.");
    mfb_key_hint(out, 8, "A: ENTER now", 1);
    CHECK_STR(out, "A: RETU");
    mfb_key_hint(out, 4, "ENTER", 0);
    CHECK_STR(out, "ENT");
    mfb_key_hint(out, 1, "ENTER", 1);
    CHECK_STR(out, "");
}

/* Data in a row keeps its words: only the fixed text names the keyboard's keys. */
TEST(status_keeps_the_entry_name)
{
    char b[MFB_LINE_MAX];
    int kbd;

    for (kbd = 0; kbd <= 1; kbd++) {
        mfb_line_status(b, sizeof(b), 1, 0, 3, "ENTER", kbd);
        CHECK_STR(b, "Booting ENTER in 3 s. Press any key to stop.");
        mfb_line_status(b, sizeof(b), 1, 0, 3, "ENTER2", kbd);
        CHECK_STR(b, "Booting ENTER2 in 3 s. Press any key to stop.");
        mfb_line_status(b, sizeof(b), 1, 0, 3, "UP/DOWN", kbd);
        CHECK_STR(b, "Booting UP/DOWN in 3 s. Press any key to stop.");
    }
    mfb_line_status(b, sizeof(b), 0, 1, 0, "ENTER", 1);
    CHECK_STR(b, "Countdown stopped. Press RETURN to boot.");
    mfb_line_status(b, sizeof(b), 0, 1, 0, "ENTER", 0);
    CHECK_STR(b, "Countdown stopped. Press ENTER to boot.");
}

TEST(clock_ask_keeps_the_time_text)
{
    char b[MT_LINE_MAX];

    mt_line_clock_ask(b, sizeof(b), "ENTER", 1);
    CHECK_STR(b, "Write ENTER to the clock chip? RETURN or Y: yes. Other keys: no.");
    mt_line_clock_ask(b, sizeof(b), "LEFT/RIGHT", 1);
    CHECK_STR(b, "Write LEFT/RIGHT to the clock chip? RETURN or Y: yes. Other keys: no.");
    mt_line_clock_ask(b, sizeof(b), "ENTER", 0);
    CHECK_STR(b, "Write ENTER to the clock chip? ENTER or Y: yes. Other keys: no.");
}

TEST(view_foot_rows)
{
    char b[MT_LINE_MAX];

    mt_line_view_foot(b, sizeof(b), 1, 20, 300, 1);
    CHECK_STR(b, "Lines 1-20 of 300.   ALT+I/K: page   ESC or RETURN: close");
    mt_line_view_foot(b, sizeof(b), 1, 20, 300, 0);
    CHECK_STR(b, "Lines 1-20 of 300.   UP/DOWN: page   ESC or ENTER: close");
    mt_line_view_foot(b, sizeof(b), 0, 0, 0, 1);
    CHECK_STR(b, "No lines.   ESC or RETURN: close");
}
