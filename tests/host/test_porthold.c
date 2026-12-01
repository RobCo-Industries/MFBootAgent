/* The port's hold: its ring, its `hold` and `go` commands and its reader. */

#include <robco/input.h>

#include "porthold.h"
#include "rc_test.h"

/* The fake input queue of the reader's tests. */
static input_event_t fifo[4 * MFB_HOLD_MAX];
static unsigned fifo_head;
static unsigned fifo_tail;
static unsigned polls;      /* calls of input_poll() */
static unsigned waits;      /* calls of input_wait() */

static int fifo_pop(input_event_t *ev)
{
    if (fifo_head == fifo_tail) {
        return 0;
    }
    *ev = fifo[fifo_head++];
    return 1;
}

int input_poll(input_event_t *ev)
{
    polls++;
    return fifo_pop(ev);
}

/*
 * Fake time: a wait with no event takes its whole timeout. When go_hold
 * is set, the port's `go` turns that hold off at go_at, inside a wait.
 */
static uint32_t now_ms;
static mfb_hold_t *go_hold;
static uint32_t go_at;

int input_wait(input_event_t *ev, uint32_t timeout_ms)
{
    waits++;
    if (fifo_pop(ev)) {
        return 1;
    }
    if (go_hold && go_at <= now_ms + timeout_ms) {
        (void)mfb_hold_set(go_hold, 0);
        go_hold = 0;
    }
    now_ms += timeout_ms;
    return 0;
}

#include "holdread.c"

static mfb_hold_t h;

static void hold_keep(unsigned code, int want)
{
    input_event_t ev = { 0 };

    ev.type = INPUT_EV_KEY;
    ev.code = (uint16_t)code;
    CHECK_EQ(mfb_hold_keep(&h, &ev), want);
}

/* The code of the next event the hold gives back, or -1 for none. */
static int hold_take(void)
{
    input_event_t ev = { 0 };

    if (!mfb_hold_take(&h, &ev)) {
        return -1;
    }
    return ev.code;
}

TEST(hold_off_passes_events)
{
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_reads(&h), 1);
    CHECK_EQ(hold_take(), -1);
    hold_keep(7, 0);
    CHECK_EQ(hold_take(), 7);
    CHECK_EQ(hold_take(), -1);
}

TEST(hold_set_twice_fails)
{
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 0), -1);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    CHECK_EQ(mfb_hold_set(&h, 1), -1);
    CHECK_EQ(mfb_hold_set(&h, 0), 0);
}

TEST(hold_keeps_events_until_release)
{
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    hold_keep(1, 0);
    CHECK_EQ(hold_take(), -1);
    hold_keep(2, 0);
    CHECK_EQ(hold_take(), -1);
    hold_keep(3, 0);
    CHECK_EQ(hold_take(), -1);
    CHECK_EQ(mfb_hold_reads(&h), 1);
    CHECK_EQ(mfb_hold_count(&h), 3u);
    CHECK_EQ(mfb_hold_set(&h, 0), 0);
    CHECK_EQ(mfb_hold_reads(&h), 1);
    CHECK_EQ(hold_take(), 1);
    CHECK_EQ(mfb_hold_reads(&h), 1);
    CHECK_EQ(hold_take(), 2);
    CHECK_EQ(hold_take(), 3);
    CHECK_EQ(hold_take(), -1);
    CHECK_EQ(mfb_hold_reads(&h), 1);
}

TEST(hold_clear_forgets_events)
{
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    hold_keep(1, 0);
    hold_keep(2, 0);
    hold_keep(3, 0);
    mfb_hold_clear(&h);
    CHECK_EQ(mfb_hold_count(&h), 0u);
    CHECK_EQ(mfb_hold_set(&h, 1), -1);
    CHECK_EQ(mfb_hold_set(&h, 0), 0);
    CHECK_EQ(hold_take(), -1);
}

TEST(full_hold_ends_by_itself)
{
    unsigned i;

    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    for (i = 0; i < MFB_HOLD_MAX; i++) {
        hold_keep(100 + i, 0);
    }
    CHECK_EQ(h.on, 0);
    CHECK_EQ(mfb_hold_set(&h, 0), -1);
    hold_keep(999, -1);
    CHECK_EQ(mfb_hold_count(&h), MFB_HOLD_MAX);
    for (i = 0; i < MFB_HOLD_MAX; i++) {
        CHECK_EQ(hold_take(), (int)(100 + i));
    }
    CHECK_EQ(hold_take(), -1);
}

/* The loop reads during the replay: new events go behind the kept ones. */
TEST(hold_reads_during_replay)
{
    unsigned i;

    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    for (i = 1; i <= 5; i++) {
        hold_keep(i, 0);
    }
    CHECK_EQ(mfb_hold_set(&h, 0), 0);
    CHECK_EQ(hold_take(), 1);
    CHECK_EQ(hold_take(), 2);
    CHECK_EQ(mfb_hold_count(&h), 3u);
    CHECK_EQ(mfb_hold_reads(&h), 1);
    hold_keep(6, 0);
    CHECK_EQ(mfb_hold_reads(&h), 1);
    hold_keep(7, 0);
    for (i = 3; i <= 7; i++) {
        CHECK_EQ(hold_take(), (int)i);
    }
    CHECK_EQ(hold_take(), -1);
}

/* A full ring stops the reading for one turn: one take makes room. */
TEST(full_ring_during_replay_loses_nothing)
{
    unsigned i;
    unsigned next = 0;
    unsigned want = 0;

    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    while (mfb_hold_count(&h) < MFB_HOLD_MAX) {
        hold_keep(next++, 0);
    }
    /* The loop's turns: read when there is room, then take one. */
    for (i = 0; i < 3 * MFB_HOLD_MAX; i++) {
        if (mfb_hold_reads(&h)) {
            hold_keep(next++, 0);
        }
        CHECK_EQ(hold_take(), (int)want);
        want++;
        CHECK_EQ(mfb_hold_reads(&h), 1);
    }
    CHECK_EQ(mfb_hold_count(&h) + want, next);
}

/* A second hold during the replay stops it; `go` goes on in order. */
TEST(hold_again_during_replay)
{
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    hold_keep(1, 0);
    hold_keep(2, 0);
    CHECK_EQ(mfb_hold_set(&h, 0), 0);
    CHECK_EQ(hold_take(), 1);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    hold_keep(3, 0);
    CHECK_EQ(hold_take(), -1);
    CHECK_EQ(mfb_hold_set(&h, 0), 0);
    CHECK_EQ(hold_take(), 2);
    CHECK_EQ(hold_take(), 3);
    CHECK_EQ(hold_take(), -1);
}

TEST(hold_wraps_the_ring)
{
    unsigned round;
    unsigned i;

    mfb_hold_init(&h);
    for (round = 0; round < 2; round++) {
        CHECK_EQ(mfb_hold_set(&h, 1), 0);
        for (i = 0; i < 20; i++) {
            hold_keep(round * 100 + i, 0);
        }
        CHECK_EQ(mfb_hold_set(&h, 0), 0);
        for (i = 0; i < 20; i++) {
            CHECK_EQ(hold_take(), (int)(round * 100 + i));
        }
        CHECK_EQ(hold_take(), -1);
    }
}

/* ---- mfb_hold_command() ---------------------------------------------- */

static input_script_reply_t reply;
static int rc;

/* Runs one command line of one or two words. Returns what the function returns. */
static int hold_cmd(const char *a, const char *b, int menu)
{
    static char w0[8];
    static char w1[8];
    char *argv[2];
    unsigned i;

    for (i = 0; i + 1 < sizeof(w0) && a[i] != '\0'; i++) {
        w0[i] = a[i];
    }
    w0[i] = '\0';
    argv[0] = w0;
    if (b != 0) {
        for (i = 0; i + 1 < sizeof(w1) && b[i] != '\0'; i++) {
            w1[i] = b[i];
        }
        w1[i] = '\0';
        argv[1] = w1;
    }
    reply = (input_script_reply_t){ 0 };
    rc = 99;
    return mfb_hold_command(&h, b != 0 ? 2 : 1, argv, menu, &reply, &rc);
}

TEST(command_hold_outside_the_menu_is_busy)
{
    mfb_hold_init(&h);
    CHECK_EQ(hold_cmd("hold", 0, 0), 1);
    CHECK_EQ(rc, -1);
    CHECK_STR(reply.reason, "busy");
    CHECK_EQ(h.on, 0);
}

TEST(command_hold_twice_is_held)
{
    mfb_hold_init(&h);
    CHECK_EQ(hold_cmd("hold", 0, 1), 1);
    CHECK_EQ(rc, 0);
    CHECK_EQ(h.on, 1);
    CHECK_EQ(hold_cmd("hold", 0, 1), 1);
    CHECK_EQ(rc, -1);
    CHECK_STR(reply.reason, "held");
    CHECK_EQ(h.on, 1);
}

TEST(command_go_twice_is_not_held)
{
    mfb_hold_init(&h);
    CHECK_EQ(hold_cmd("hold", 0, 1), 1);
    CHECK_EQ(hold_cmd("go", 0, 1), 1);
    CHECK_EQ(rc, 0);
    CHECK_EQ(h.on, 0);
    CHECK_EQ(hold_cmd("go", 0, 1), 1);
    CHECK_EQ(rc, -1);
    CHECK_STR(reply.reason, "not held");
}

TEST(command_go_outside_the_menu_releases)
{
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    CHECK_EQ(hold_cmd("go", 0, 0), 1);
    CHECK_EQ(rc, 0);
    CHECK_EQ(h.on, 0);
}

TEST(command_other_lines_pass)
{
    mfb_hold_init(&h);
    CHECK_EQ(hold_cmd("hold", "x", 1), 0);
    CHECK_EQ(rc, 99);
    CHECK_EQ(h.on, 0);
    CHECK_EQ(hold_cmd("state", 0, 1), 0);
    CHECK_EQ(rc, 99);
    CHECK_EQ(h.on, 0);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    CHECK_EQ(hold_cmd("go", "x", 1), 0);
    CHECK_EQ(h.on, 1);
}

/* ---- mfb_hold_next() over the fake queue ----------------------------- */

static void fifo_reset(void)
{
    fifo_head = 0;
    fifo_tail = 0;
    polls = 0;
    waits = 0;
}

static void fifo_push(unsigned code)
{
    input_event_t ev = { 0 };

    ev.type = INPUT_EV_KEY;
    ev.code = (uint16_t)code;
    fifo[fifo_tail++] = ev;
}

/* The code of the event of one reader turn, or -1 for none. */
static int next(uint32_t ms)
{
    input_event_t ev = { 0 };

    if (!mfb_hold_next(&h, &ev, ms)) {
        return -1;
    }
    return ev.code;
}

TEST(next_passes_an_event_after_one_wait)
{
    fifo_reset();
    mfb_hold_init(&h);
    fifo_push(5);
    CHECK_EQ(next(50), 5);
    CHECK_EQ(waits, 1u);
    CHECK_EQ(polls, 0u);
}

TEST(next_with_ms_0_polls)
{
    fifo_reset();
    mfb_hold_init(&h);
    CHECK_EQ(next(0), -1);
    CHECK_EQ(polls, 1u);
    CHECK_EQ(waits, 0u);
}

TEST(next_keeps_events_during_a_hold_and_replays_without_waits)
{
    unsigned i;

    fifo_reset();
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    fifo_push(1);
    fifo_push(2);
    fifo_push(3);
    for (i = 0; i < 3; i++) {
        CHECK_EQ(next(50), -1);
    }
    CHECK_EQ(mfb_hold_count(&h), 3u);
    CHECK_EQ(waits, 3u);
    CHECK_EQ(mfb_hold_set(&h, 0), 0);
    fifo_push(4);
    waits = 0;
    for (i = 1; i <= 4; i++) {
        CHECK_EQ(next(50), (int)i);
    }
    CHECK_EQ(waits, 0u);
}

TEST(next_ends_a_full_hold)
{
    unsigned i;

    fifo_reset();
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    for (i = 0; i < MFB_HOLD_MAX; i++) {
        fifo_push(100 + i);
    }
    for (i = 0; i + 1 < MFB_HOLD_MAX; i++) {
        CHECK_EQ(next(50), -1);
    }
    CHECK_EQ(next(50), 100);
    for (i = 1; i < MFB_HOLD_MAX; i++) {
        CHECK_EQ(next(50), (int)(100 + i));
    }
    CHECK_EQ(next(0), -1);
    CHECK_EQ(mfb_hold_set(&h, 0), -1);
}

TEST(next_replays_at_once_when_go_arrives_inside_a_wait)
{
    fifo_reset();
    mfb_hold_init(&h);
    CHECK_EQ(mfb_hold_set(&h, 1), 0);
    fifo_push(1);
    fifo_push(2);
    CHECK_EQ(next(1000), -1);
    CHECK_EQ(next(1000), -1);
    now_ms = 0;
    go_hold = &h;
    go_at = 10;
    CHECK_EQ(next(1000), 1);
    CHECK(now_ms <= 50u);
    CHECK_EQ(next(1000), 2);
    CHECK(now_ms <= 50u);
    go_hold = 0;
}

TEST(next_without_a_hold_waits_the_whole_time)
{
    fifo_reset();
    mfb_hold_init(&h);
    now_ms = 0;
    CHECK_EQ(next(1000), -1);
    CHECK_EQ(now_ms, 1000u);
    CHECK_EQ(waits, 1u);
}
