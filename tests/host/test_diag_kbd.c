/* The keyboard test's pure state: what it marks, when it leaves, its lines and its verdict. */

#include <stdio.h>
#include <string.h>

#include <robco/kbd.h>

#include "dg_fmt.h"
#include "dg_kbd.h"
#include "dg_menu.h"
#include "rc_test.h"

static dg_kbd_t k;
static char buf[DG_LINE_MAX];

static unsigned press(unsigned key, uint32_t now)
{
    return dg_kbd_event(&k, key, 1, now);
}

static unsigned release(unsigned key, uint32_t now)
{
    return dg_kbd_event(&k, key, 0, now);
}

static void see_all(void)
{
    unsigned key;

    for (key = 1; key <= KBD_KEYS; key++) {
        if (kbd_terminal_legend(key) != NULL) {
            press(key, 0);
            release(key, 0);
        }
    }
}

TEST(sixty_five_keys_and_one_esc)
{
    CHECK_EQ(dg_kbd_keys(), 65);
    dg_kbd_init(&k);
    CHECK_EQ(k.esc, 56);
    CHECK_EQ(dg_kbd_seen(&k), 0);
    CHECK_EQ(k.events, 0);
    CHECK_EQ(k.stray, 0);
}

TEST(a_key_is_seen_after_down_and_up)
{
    dg_kbd_init(&k);
    CHECK(press(22, 10) & DG_KBD_EV_KEY);
    CHECK_EQ(dg_kbd_seen(&k), 0);
    CHECK(release(22, 20) & DG_KBD_EV_KEY);
    CHECK_EQ(dg_kbd_seen(&k), 1);
    press(22, 30);
    release(22, 40);
    CHECK_EQ(dg_kbd_seen(&k), 1);
    CHECK_EQ(k.events, 4);
}

TEST(an_up_alone_marks_nothing)
{
    dg_kbd_init(&k);
    CHECK(release(22, 10) & DG_KBD_EV_KEY);
    CHECK_EQ(dg_kbd_seen(&k), 0);
}

TEST(a_spare_position_is_stray)
{
    static const unsigned spare[] = { 57, 10, 0, 81 };
    unsigned i;

    dg_kbd_init(&k);
    for (i = 0; i < 4; i++) {
        CHECK_EQ(press(spare[i], 0), 0);
        CHECK_EQ(release(spare[i], 0), 0);
    }
    CHECK_EQ(k.stray, 8);
    CHECK_EQ(k.events, 0);
    CHECK_EQ(dg_kbd_seen(&k), 0);
}

TEST(esc_twice_leaves_and_back_then_esc_does_not)
{
    dg_kbd_init(&k);
    CHECK_EQ(press(56, 100) & DG_KBD_EV_LEAVE, 0);
    CHECK_EQ(release(56, 150) & DG_KBD_EV_LEAVE, 0);
    CHECK(press(56, 900) & DG_KBD_EV_LEAVE);
    CHECK_EQ(release(56, 950) & DG_KBD_EV_LEAVE, 0);

    dg_kbd_init(&k);
    CHECK_EQ(press(56, 100) & DG_KBD_EV_LEAVE, 0);
    release(56, 150);
    CHECK_EQ(press(56, 1200) & DG_KBD_EV_LEAVE, 0);

    dg_kbd_init(&k);
    CHECK_EQ(press(45, 100) & DG_KBD_EV_LEAVE, 0);
    release(45, 150);
    CHECK_EQ(press(56, 200) & DG_KBD_EV_LEAVE, 0);
    CHECK_EQ(release(56, 250) & DG_KBD_EV_LEAVE, 0);
}

TEST(a_repeated_esc_down_does_not_leave)
{
    dg_kbd_init(&k);
    CHECK_EQ(press(56, 100) & DG_KBD_EV_LEAVE, 0);
    CHECK_EQ(press(56, 200) & DG_KBD_EV_LEAVE, 0);
    CHECK_EQ(release(56, 300) & DG_KBD_EV_LEAVE, 0);
    CHECK(press(56, 400) & DG_KBD_EV_LEAVE);
    CHECK_EQ(dg_kbd_seen(&k), 1);
    CHECK_EQ(k.events, 4);
}

TEST(grid_lines)
{
    unsigned row;
    unsigned col;

    dg_kbd_init(&k);
    dg_kbd_line(buf, sizeof(buf), &k, 3);
    CHECK(strncmp(buf, "R3  SHIFT   Z      ", 19) == 0);
    press(31, 0);
    dg_kbd_line(buf, sizeof(buf), &k, 3);
    CHECK(strncmp(buf, "R3 *SHIFT ", 10) == 0);
    release(31, 0);
    dg_kbd_line(buf, sizeof(buf), &k, 3);
    CHECK(strncmp(buf, "R3 +SHIFT ", 10) == 0);

    dg_kbd_init(&k);
    dg_kbd_line(buf, sizeof(buf), &k, 5);
    /* Six keys, then three positions with no key: 3 + 6 * 8 columns of text. */
    CHECK(strlen(buf) <= 3 + 6 * 8);
    CHECK(strstr(buf, kbd_terminal_legend(56)) != NULL);
    for (row = 0; row < 8; row++) {
        dg_kbd_line(buf, sizeof(buf), &k, row);
        CHECK(strlen(buf) < 76);
        for (col = 0; col < 9; col++) {
            const char *leg = kbd_terminal_legend(row * 10 + col + 1);

            if (leg != NULL) {
                /* The legend sits in its cell, after the mark, unchanged. */
                CHECK(strncmp(buf + 3 + col * 8 + 1, leg, strlen(leg)) == 0);
            }
        }
    }
    dg_kbd_line(buf, sizeof(buf), &k, 8);
    CHECK_STR(buf, "");
}

TEST(count_and_last_lines)
{
    dg_kbd_init(&k);
    dg_kbd_line_count(buf, sizeof(buf), &k, 0);
    CHECK_STR(buf, "Seen 0 of 65. Lock off.");
    press(22, 0);
    release(22, 0);
    press(23, 0);
    release(23, 0);
    dg_kbd_line_count(buf, sizeof(buf), &k, 1);
    CHECK_STR(buf, "Seen 2 of 65. Lock on.");
    press(57, 0);
    dg_kbd_line_count(buf, sizeof(buf), &k, 1);
    CHECK_STR(buf, "Seen 2 of 65. Lock on. Stray 1.");
    CHECK(strlen(buf) < 80);
    dg_kbd_line_last(buf, sizeof(buf), 31, 1);
    CHECK_STR(buf, "Last: key 31 SHIFT down");
    dg_kbd_line_last(buf, sizeof(buf), 57, 0);
    CHECK_STR(buf, "Last: key 57 no key up");
    CHECK(strlen(buf) < 80);
}

TEST(verdict)
{
    dg_kbd_init(&k);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ABSENT, KBD_ERR_ABSENT, &k), DG_ABSENT);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_OFF, KBD_ERR_DETACHED, &k), DG_ABSENT);
    /* The chip answered and its setup failed: a fault, not a missing chip. */
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ABSENT, KBD_ERR_BUS, &k), DG_FAIL);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ABSENT, KBD_ERR_ID, &k), DG_FAIL);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ABSENT, 0, &k), DG_FAIL);
    see_all();
    CHECK_EQ(dg_kbd_seen(&k), 65);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ABSENT, KBD_ERR_ABSENT, &k), DG_ABSENT);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ABSENT, KBD_ERR_ID, &k), DG_FAIL);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_OFF, KBD_ERR_DETACHED, &k), DG_ABSENT);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ACTIVE, 0, &k), DG_OK);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_LOST, 0, &k), DG_FAIL);
    press(57, 0);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ACTIVE, 0, &k), DG_FAIL);

    dg_kbd_init(&k);
    see_all();
    k.st[77] = 0;
    CHECK_EQ(dg_kbd_seen(&k), 64);
    CHECK_EQ(dg_kbd_judge(INPUT_KBD_ACTIVE, 0, &k), DG_FAIL);
}

TEST(setup_fault_text)
{
    snprintf(buf, sizeof(buf), DG_TX_KBD_SETUP, KBD_ERR_BUS);
    CHECK_STR(buf, "Answers, setup error -42.");
    snprintf(buf, sizeof(buf), DG_TX_KBD_NOCHIP);
    CHECK_STR(buf, "No keyboard chip at 0x34.");
}
