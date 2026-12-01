/* The diagnostics lines, markers, progress rate and verdicts: exact texts and limits. */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <robco/audio.h>

#include "dg_fmt.h"
#include "dg_menu.h"
#include "rc_test.h"

static char buf[DG_LINE_MAX + DG_KEYS_MAX];

TEST(result_names)
{
    CHECK_STR(dg_result_name(DG_OK), "ok");
    CHECK_STR(dg_result_name(DG_FAIL), "fail");
    CHECK_STR(dg_result_name(DG_ABSENT), "absent");
    CHECK_STR(dg_result_name(DG_SKIPPED), "skipped");
    CHECK_STR(dg_result_name(DG_NONE), "none");
    CHECK_STR(dg_result_name(-1), "none");
    CHECK_STR(dg_result_word(DG_OK), "OK");
    CHECK_STR(dg_result_word(DG_FAIL), "FAILED");
    CHECK_STR(dg_result_word(DG_ABSENT), "ABSENT");
    CHECK_STR(dg_result_word(DG_SKIPPED), "SKIPPED");
    CHECK_STR(dg_result_word(DG_NONE), "");
}

TEST(counts_and_markers)
{
    dg_counts_t c;

    dg_counts_init(&c);
    dg_counts_add(&c, DG_OK);
    dg_counts_add(&c, DG_OK);
    dg_counts_add(&c, DG_FAIL);
    dg_counts_add(&c, DG_ABSENT);
    dg_counts_add(&c, DG_SKIPPED);
    dg_counts_add(&c, DG_NONE);
    dg_counts_add(&c, -1);
    dg_counts_add(NULL, DG_OK);
    dg_line_done(buf, sizeof(buf), &c);
    CHECK_STR(buf, "diag_done ok=2 fail=1 absent=1 skipped=1");
    dg_line_status_all(buf, sizeof(buf), &c);
    CHECK_STR(buf, "Run all: 2 OK, 1 FAILED, 1 ABSENT, 1 SKIPPED.");
    dg_line_diag(buf, sizeof(buf), "mem", DG_OK, "bytes=4096");
    CHECK_STR(buf, "diag name=mem result=ok bytes=4096");
    dg_line_diag(buf, sizeof(buf), "rtc", DG_ABSENT, "");
    CHECK_STR(buf, "diag name=rtc result=absent");
    dg_line_diag(buf, sizeof(buf), "rtc", DG_SKIPPED, NULL);
    CHECK_STR(buf, "diag name=rtc result=skipped");
    /* A short buffer cuts the line and ends it. */
    dg_line_diag(buf, 10, "mem", DG_OK, "bytes=4096");
    CHECK_STR(buf, "diag name");
}

TEST(run_all_result)
{
    dg_counts_t c;

    dg_counts_init(&c);
    CHECK_EQ(dg_counts_result(&c, 0), DG_ABSENT);
    dg_counts_add(&c, DG_ABSENT);
    CHECK_EQ(dg_counts_result(&c, 0), DG_ABSENT);
    dg_counts_add(&c, DG_OK);
    CHECK_EQ(dg_counts_result(&c, 0), DG_OK);
    /* A stopped run is never OK, even when every test before the stop passed. */
    dg_counts_add(&c, DG_SKIPPED);
    CHECK_EQ(dg_counts_result(&c, 1), DG_SKIPPED);
    dg_counts_add(&c, DG_FAIL);
    CHECK_EQ(dg_counts_result(&c, 1), DG_FAIL);
    CHECK_EQ(dg_counts_result(&c, 0), DG_FAIL);
}

TEST(menu_lines)
{
    dg_line_title(buf, sizeof(buf), "0.1.0");
    CHECK_STR(buf, "TERMINAL DIAGNOSTICS V0.1.0");
    CHECK_STR(dg_line_sub(), "Tests for this terminal. Each result also goes to the serial port.");
    CHECK_STR(dg_line_rule(), "========================================");
    CHECK_STR(dg_line_help(), "UP/DOWN, 0-9, A, R: select   ENTER: start   ESC: stop a test");
    CHECK_STR(dg_line_status_idle(), "Choose a test.");
    dg_line_item(buf, sizeof(buf), DG_T_MEM, 1, DG_NONE, "");
    CHECK_STR(buf, "> 1  MEM       RAM write and read");
    dg_line_item(buf, sizeof(buf), DG_T_EXPANDER, 0, DG_NONE, NULL);
    CHECK_STR(buf, "  9  EXPANDER  I/O expanders, read only");
    dg_line_item(buf, sizeof(buf), DG_T_KBD, 0, DG_NONE, NULL);
    CHECK_STR(buf, "  0  KEYBOARD  Every key, one by one");
    dg_line_item(buf, sizeof(buf), DG_ITEM_ALL, 0, DG_NONE, NULL);
    CHECK_STR(buf, "  A  RUN ALL   Every test without a person");
    dg_line_item(buf, sizeof(buf), DG_ITEM_REBOOT, 0, DG_NONE, NULL);
    CHECK_STR(buf, "  R  REBOOT    Restart the board");
    dg_line_item(buf, sizeof(buf), DG_T_RTC, 0, DG_ABSENT, "No clock chip at 0x68.");
    CHECK_STR(buf, "  8  RTC       Clock chip, read only        ABSENT   No clock chip at 0x68.");
    dg_line_item(buf, sizeof(buf), DG_ITEMS, 0, DG_OK, "x");
    CHECK_STR(buf, "");
    dg_line_item(buf, sizeof(buf), DG_T_MEM, 0, DG_OK, NULL);
    CHECK_STR(buf, "  1  MEM       RAM write and read           OK       ");
    dg_line_status_one(buf, sizeof(buf), DG_T_SD, DG_FAIL, "1 read errors, 0 bad images");
    CHECK_STR(buf, "SD: FAILED. 1 read errors, 0 bad images");
    dg_line_status_one(buf, sizeof(buf), DG_T_SD, DG_OK, "");
    CHECK_STR(buf, "SD: OK.");
    CHECK_STR(dg_item_title(DG_T_VIDEO), "VIDEO");
    CHECK_STR(dg_item_title(DG_ITEMS), "");
}

TEST(every_menu_row_fits_the_screen)
{
    unsigned i;
    char text[DG_TEXT_MAX];

    /* A full-length detail still fits in the line buffer, cut at its end. */
    memset(text, 'x', sizeof(text) - 1);
    text[sizeof(text) - 1] = '\0';
    for (i = 0; i < DG_ITEMS; i++) {
        dg_line_item(buf, DG_LINE_MAX, i, 1, DG_SKIPPED, text);
        /* 53 columns before the detail. */
        CHECK_EQ(strlen(buf), 53 + DG_TEXT_MAX - 1);
        dg_line_item(buf, DG_LINE_MAX, i, 1, DG_NONE, NULL);
        CHECK(strlen(buf) < DG_MIN_COLS);
    }
    CHECK(strlen(dg_line_sub()) < DG_MIN_COLS);
    CHECK(strlen(dg_line_help()) < DG_MIN_COLS);
    CHECK(DG_ROW_WORK + DG_WORK_ROWS == DG_MIN_ROWS);
    CHECK(DG_ROW_ITEM0 + DG_ITEMS <= DG_ROW_HELP);
}

static unsigned attach_calls;
static int attach_result;

static int fake_attach(unsigned chip, uint8_t addr)
{
    (void)chip;
    (void)addr;
    attach_calls++;
    return attach_result;
}

TEST(expander_attach_raw_ok_or_error)
{
    int rc = 99;

    /* Polarity not 0: the attach would write it, so it never runs. Not an error. */
    attach_calls = 0;
    attach_result = -3;
    CHECK_EQ(dg_x_attach(0x01, fake_attach, 0, 0x20, &rc), DG_X_RAW);
    CHECK_EQ(attach_calls, 0);
    CHECK_EQ(rc, 0);
    /* Polarity 0, attach succeeds. */
    attach_result = 0;
    CHECK_EQ(dg_x_attach(0x00, fake_attach, 0, 0x20, &rc), DG_X_ATTACHED);
    CHECK_EQ(attach_calls, 1);
    CHECK_EQ(rc, 0);
    /* Polarity 0, a read inside the attach fails: an error with its result. */
    attach_result = -3;
    CHECK_EQ(dg_x_attach(0x00, fake_attach, 1, 0x21, &rc), DG_X_ATTACH_ERR);
    CHECK_EQ(attach_calls, 2);
    CHECK_EQ(rc, -3);
}

TEST(expander_stuck_registers)
{
    uint8_t fresh[4] = { 0xff, 0xff, 0x00, 0xff };
    uint8_t stuck[4] = { 0xff, 0xff, 0xff, 0xff };
    uint8_t low[4] = { 0x00, 0x00, 0x00, 0x00 };

    CHECK_EQ(dg_x_stuck(fresh), 0);
    CHECK_EQ(dg_x_stuck(stuck), 1);
    /* Every pin an output driven low: information, not a fault. */
    CHECK_EQ(dg_x_stuck(low), 0);
    stuck[0] = 0xfe;
    CHECK_EQ(dg_x_stuck(stuck), 0);
}

TEST(expander_lines)
{
    dg_line_xrow(buf, sizeof(buf), 0, 1, 0xFE, 1, 0x01);
    CHECK_STR(buf, "X0.0  LOW           X1.0  HIGH");
    dg_line_xrow(buf, sizeof(buf), 7, 1, 0x80, 0, 0xFF);
    CHECK_STR(buf, "X0.7  HIGH          X1.7  --  ");
    dg_line_xregs(buf, sizeof(buf), 1, 0x21, 1, 0xF0, 0xFA, 0x00, 0xDA);
    CHECK_STR(buf, "X1 at 0x21: IN 0xf0  OUT 0xfa  POL 0x00  CFG 0xda");
    dg_line_xregs(buf, sizeof(buf), 0, 0x20, 0, 0, 0, 0, 0);
    CHECK_STR(buf, "X0 at 0x20: absent");
}

TEST(input_lines)
{
    input_event_t ev = { 0 };

    dg_line_button(buf, sizeof(buf), "select", 1);
    CHECK_STR(buf, "select   PRESSED");
    dg_line_button(buf, sizeof(buf), "up", 0);
    CHECK_STR(buf, "up       released");
    dg_line_button(buf, sizeof(buf), NULL, 0);
    CHECK_STR(buf, "?        released");
    ev.type = INPUT_EV_KEY;
    ev.source = INPUT_SRC_GPIO;
    ev.code = INPUT_KEY_BACK;
    ev.value = INPUT_PRESS;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "gpio    key   back      press");
    ev.source = INPUT_SRC_SCRIPT;
    ev.code = INPUT_KEY_DIAL_PUSH;
    ev.value = INPUT_RELEASE;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "script  key   dial_push release");
    ev.code = 200;
    ev.value = INPUT_REPEAT;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "script  key   unknown   repeat");
    ev.type = INPUT_EV_CHAR;
    ev.source = INPUT_SRC_SERIAL;
    ev.code = 'q';
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "serial  char  0x71 'q'");
    ev.code = 0x1b;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "serial  char  0x1b");
    ev.code = 0xffff;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "serial  char  0xffff");
    ev.type = INPUT_EV_DIAL;
    ev.source = 9;
    ev.code = 1;
    ev.value = -3;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "other   dial  1 steps -3");
    ev.type = 77;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "other   type 77");
    ev.type = INPUT_EV_SWITCH;
    ev.source = INPUT_SRC_SCRIPT;
    ev.code = 0;
    ev.value = 2;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "script  switch 0 pos 2");
    ev.type = INPUT_EV_KEY;
    ev.source = INPUT_SRC_GPIO;
    ev.code = INPUT_KEY_UP;
    ev.value = INPUT_LOST;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "gpio    key   up        lost");
    ev.source = INPUT_SRC_GPIOX;
    ev.code = INPUT_KEY_LIGHT;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "gpiox   key   light     lost");
    CHECK_STR(dg_source_name(INPUT_SRC_GPIOX), "gpiox");
    CHECK_STR(dg_source_name(INPUT_SRC_KEYBOARD), "kbd");
    ev.type = INPUT_EV_CHAR;
    ev.source = INPUT_SRC_KEYBOARD;
    ev.code = 'a';
    ev.value = 0;
    dg_line_event(buf, sizeof(buf), &ev);
    CHECK_STR(buf, "kbd     char  0x61 'a'");
    CHECK_STR(dg_source_name(9), "other");
    CHECK_STR(dg_type_name(INPUT_EV_KEY), "key");
    CHECK_STR(dg_type_name(INPUT_EV_CHAR), "char");
    CHECK_STR(dg_type_name(INPUT_EV_DIAL), "dial");
    CHECK_STR(dg_type_name(INPUT_EV_SWITCH), "switch");
    CHECK_STR(dg_type_name(77), "other");
    CHECK_STR(dg_key_name(INPUT_KEY_UP), "up");
    CHECK_STR(dg_key_name(INPUT_KEY_COUNT), "unknown");
    CHECK_STR(dg_key_name(INPUT_KEY_LIGHT), "light");
    CHECK_STR(dg_key_name(INPUT_KEY_POWER), "power");
    for (unsigned code = 0; code < INPUT_KEY_COUNT; code++) {
        CHECK(dg_key_name(code) != NULL && dg_key_name(code)[0] != '\0');
    }
}

TEST(progress_rate)
{
    dg_rate_t r;

    dg_rate_init(&r, 500);
    CHECK(dg_rate_due(&r, 1000));
    CHECK(!dg_rate_due(&r, 1499));
    CHECK(dg_rate_due(&r, 1500));
    CHECK(!dg_rate_due(&r, 1500));
    /* Across the wrap of the millisecond timer. */
    dg_rate_init(&r, 500);
    CHECK(dg_rate_due(&r, 0xFFFFFF00u));
    CHECK(!dg_rate_due(&r, 0x00000010u));
    CHECK(dg_rate_due(&r, 0x000001F4u));
    /* The end line: once after a good run, even one that showed no figure. */
    dg_rate_init(&r, 500);
    CHECK(dg_rate_end_due(&r, 1));
    CHECK(!dg_rate_end_due(&r, 0));
    r.pct = 100;
    CHECK(!dg_rate_end_due(&r, 1));
    dg_rate_init(&r, 500);
    CHECK(dg_rate_due(&r, 1000));
    r.pct = 79;
    CHECK(dg_rate_end_due(&r, 1));
    CHECK(!dg_rate_end_due(&r, 0));
    r.pct = 100;
    CHECK(!dg_rate_end_due(&r, 1));
    CHECK_EQ(dg_percent(0, 0), 0);
    CHECK_EQ(dg_percent(5, 0), 0);
    CHECK_EQ(dg_percent(0, 10), 0);
    CHECK_EQ(dg_percent(5, 10), 50);
    CHECK_EQ(dg_percent(10, 10), 100);
    CHECK_EQ(dg_percent(11, 10), 100);
    CHECK_EQ(dg_percent(UINT64_MAX - 1, UINT64_MAX), 99);
    CHECK_EQ(dg_percent(UINT64_MAX / 2, UINT64_MAX), 50);
}

static void keys(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    dg_keys_add(buf, size, fmt, ap);
    va_end(ap);
}

/* A marker that lost keys ends with keys_cut=1; one that did not, never. */
TEST(keys_cut_is_marked)
{
    char buf[40];
    unsigned i;

    buf[0] = '\0';
    keys(buf, sizeof(buf), "a=%u", 1u);
    keys(buf, sizeof(buf), "b=%s", "two");
    CHECK_STR(buf, "a=1 b=two");
    /* 28 + 11 + 1 = 40: the last key that fits with the reserve. */
    buf[0] = '\0';
    keys(buf, sizeof(buf), "%s", "xxxxxxxxxxxxxxxxxxxxxxxxxxx");
    CHECK_EQ(strlen(buf), 27);
    keys(buf, sizeof(buf), "c=%d", 1);
    CHECK_STR(buf, "xxxxxxxxxxxxxxxxxxxxxxxxxxx keys_cut=1");
    keys(buf, sizeof(buf), "d=1");
    CHECK_STR(buf, "xxxxxxxxxxxxxxxxxxxxxxxxxxx keys_cut=1");
    /* Fill with many keys: the buffer never overflows and ends marked. */
    buf[0] = '\0';
    for (i = 0; i < 50; i++) {
        keys(buf, sizeof(buf), "k%u=%u", i, i);
        CHECK(strlen(buf) < sizeof(buf));
    }
    CHECK(strlen(buf) >= 11);
    CHECK_STR(buf + strlen(buf) - 11, " keys_cut=1");
    /* A first key too long for an empty buffer. */
    buf[0] = '\0';
    keys(buf, sizeof(buf), "%s", "yyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyyy");
    CHECK_STR(buf, "keys_cut=1");
}

TEST(u64_whole)
{
    char out[DG_U64_SIZE];

    CHECK_STR(dg_u64(out, 0), "0");
    CHECK_STR(dg_u64(out, 4294967295u), "4294967295");
    CHECK_STR(dg_u64(out, 4294967296u), "4294967296");
    CHECK_STR(dg_u64(out, 4294967297u), "4294967297");
    /* 2 TiB, and 2 TiB in 512-byte blocks. */
    CHECK_STR(dg_u64(out, (uint64_t)2 << 40), "2199023255552");
    CHECK_STR(dg_u64(out, (uint64_t)1 << 32), "4294967296");
    CHECK_STR(dg_u64(out, UINT64_MAX), "18446744073709551615");
    CHECK_EQ(strlen(dg_u64(out, UINT64_MAX)) + 1, DG_U64_SIZE);
}

TEST(percent_past_4_gib)
{
    const uint64_t g4 = (uint64_t)1 << 32;
    const uint64_t t2 = (uint64_t)2 << 40;

    CHECK_EQ(dg_percent(g4 - 1, g4 * 2), 49);
    CHECK_EQ(dg_percent(g4 + 1, g4 * 2), 50);
    CHECK_EQ(dg_percent(t2 / 4, t2), 25);
    CHECK_EQ(dg_percent(t2 - 1, t2), 99);
    CHECK_EQ(dg_percent(t2, t2), 100);
}

TEST(timer_verdict)
{
    int32_t ppm = 1;
    uint32_t limit = 0;

    CHECK_EQ(dg_timer_judge(1000000, 100, 100, 100, 0, &ppm, &limit), DG_OK);
    CHECK_EQ(ppm, 0);
    CHECK_EQ(limit, 10000);
    CHECK_EQ(dg_timer_judge(1010000, 100, 100, 100, 0, &ppm, &limit), DG_OK);
    CHECK_EQ(ppm, 10000);
    CHECK_EQ(dg_timer_judge(1010001, 100, 100, 100, 0, &ppm, &limit), DG_FAIL);
    CHECK_EQ(dg_timer_judge(989999, 100, 100, 100, 0, &ppm, &limit), DG_FAIL);
    CHECK_EQ(ppm, -10001);
    CHECK_EQ(dg_timer_judge(997484, 100, 100, 100, 0, &ppm, &limit), DG_OK);
    CHECK_EQ(ppm, -2516);
    CHECK_EQ(dg_timer_judge(1000000, 100, 100, 100, 1, &ppm, &limit), DG_FAIL);
    CHECK_EQ(dg_timer_judge(0, 100, 100, 100, 0, &ppm, &limit), DG_FAIL);
    CHECK_EQ((uint32_t)ppm, (uint32_t)-1000000);
    CHECK_EQ(dg_timer_judge(UINT64_MAX / 4, 100, 100, 100, 0, &ppm, NULL), DG_FAIL);
    CHECK_EQ(ppm, INT32_MAX);
    CHECK_EQ(dg_timer_judge(1000000, 0, 100, 100, 0, &ppm, &limit), DG_SKIPPED);
    CHECK_EQ(dg_timer_judge(1000000, 100, 0, 0, 0, &ppm, &limit), DG_SKIPPED);
    CHECK_EQ(dg_timer_judge(1000000, 1, 2000000, 2000000, 0, NULL, NULL), DG_SKIPPED);
    /* A tick that runs right at a rate other than the one asked. */
    CHECK_EQ(dg_timer_judge(2000000, 100, 100, 50, 0, &ppm, &limit), DG_FAIL);
    CHECK_EQ(ppm, 0);
    CHECK_EQ(dg_timer_judge(1000000, 100, 50, 100, 0, &ppm, &limit), DG_FAIL);
}

TEST(rng_verdict)
{
    static uint32_t w[1024];
    uint32_t rep = 9;
    uint32_t bits = 9;
    uint32_t x = 0x12345678u;
    unsigned i;

    for (i = 0; i < 1024; i++) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        w[i] = x;
    }
    CHECK_EQ(dg_rng_judge(w, 1024, &rep, &bits), DG_OK);
    CHECK_EQ(rep, 0);
    CHECK(bits + 512 >= 16384 && bits <= 16384 + 512);
    w[100] = w[99];
    CHECK_EQ(dg_rng_judge(w, 1024, &rep, &bits), DG_FAIL);
    CHECK_EQ(rep, 1);
    /* Half the bits exactly, then too many and too few. */
    for (i = 0; i < 1024; i++) {
        w[i] = (i & 1) ? 0x0000FFFFu : 0xFFFF0000u;
    }
    CHECK_EQ(dg_rng_judge(w, 1024, &rep, &bits), DG_OK);
    CHECK_EQ(bits, 16384);
    w[0] = 0xFFFFFFFFu;
    for (i = 1; i < 64; i++) {
        w[i] = (i & 1) ? 0xFFFFFFFEu : 0xFFFFFFFFu;
    }
    CHECK_EQ(dg_rng_judge(w, 1024, &rep, &bits), DG_FAIL);
    for (i = 0; i < 1024; i++) {
        w[i] = (i & 1) ? 1u : 2u;
    }
    CHECK_EQ(dg_rng_judge(w, 1024, &rep, &bits), DG_FAIL);
    CHECK_EQ(bits, 1024);
    /* A generator stuck at zero, or at one value with half its bits set. */
    for (i = 0; i < 1024; i++) {
        w[i] = 0;
    }
    CHECK_EQ(dg_rng_judge(w, 1024, &rep, &bits), DG_FAIL);
    CHECK_EQ(bits, 0);
    for (i = 0; i < 1024; i++) {
        w[i] = 0x5a5a5a5au;
    }
    CHECK_EQ(dg_rng_judge(w, 1024, &rep, &bits), DG_FAIL);
    CHECK_EQ(rep, 1023);
    CHECK_EQ(bits, 16384);
    CHECK_EQ(dg_rng_judge(w, 1, &rep, &bits), DG_SKIPPED);
    CHECK_EQ(dg_rng_judge(NULL, 1024, &rep, &bits), DG_SKIPPED);
}

TEST(audio_pwm_clean_run_is_ok)
{
    CHECK_EQ(dg_audio_start(0), DG_AUD_PLAY);
    CHECK_EQ(dg_audio_judge(0, 0), DG_AUD_OK);
    CHECK_EQ(dg_audio_result(dg_audio_judge(0, 0)), DG_OK);
}

TEST(audio_trace_clean_run_is_absent)
{
    /* No PWM found: init 0, the trace played. No sound could come out. */
    CHECK_EQ(dg_audio_judge(0, 1), DG_AUD_TRACE);
    CHECK_EQ(dg_audio_result(dg_audio_judge(0, 1)), DG_ABSENT);
}

TEST(audio_driver_error_fails)
{
    /* The PWM failed and the trace took over: the run plays, then fails. */
    CHECK_EQ(dg_audio_start(AUDIO_ERR_NO_PWM), DG_AUD_PLAY);
    CHECK_EQ(dg_audio_start(AUDIO_ERR_PIN), DG_AUD_PLAY);
    CHECK_EQ(dg_audio_judge(AUDIO_ERR_NO_PWM, 1), DG_AUD_FELLBACK);
    CHECK_EQ(dg_audio_judge(AUDIO_ERR_PIN, 1), DG_AUD_FELLBACK);
    CHECK_EQ(dg_audio_result(DG_AUD_FELLBACK), DG_FAIL);
    /* Any other init error: nothing plays. */
    CHECK_EQ(dg_audio_start(AUDIO_ERR_NO_TICK), DG_AUD_NOINIT);
    CHECK_EQ(dg_audio_start(AUDIO_ERR_TIMER), DG_AUD_NOINIT);
    CHECK_EQ(dg_audio_judge(AUDIO_ERR_TIMER, 1), DG_AUD_NOINIT);
    CHECK_EQ(dg_audio_result(DG_AUD_NOINIT), DG_FAIL);
}

TEST(audio_absent_among_ok_runs_all_ok)
{
    dg_counts_t c;
    unsigned i;

    /* Run all with every row OK except an ABSENT audio row reads OK. */
    dg_counts_init(&c);
    for (i = 0; i < 8; i++) {
        dg_counts_add(&c, DG_OK);
    }
    dg_counts_add(&c, dg_audio_result(dg_audio_judge(0, 1)));
    CHECK_EQ(c.n[DG_ABSENT], 1);
    CHECK_EQ(dg_counts_result(&c, 0), DG_OK);
}

TEST(video_verdict)
{
    dg_vmode_t fb = { 640, 480, 32, 2560, 1, 0, 0, 0 };
    dg_vmode_t m = fb;

    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_OK);
    /* An adopted framebuffer drawn in RGB while the firmware scans BGR. */
    m.order = 0;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_ORDER);
    m.order = 2;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_ORDER);
    m = fb;
    m.pitch = 2564;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_MODE);
    m = fb;
    m.depth = 16;
    m.order = 0;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_MODE);
    /* The offset counts only when the firmware gave it. */
    m = fb;
    m.y_off = 480;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_OK);
    m.has_offset = 1;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_OFFSET);
    m.y_off = 0;
    m.x_off = 1;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_OFFSET);
    m.x_off = 0;
    CHECK_EQ(dg_video_judge(&m, &fb), DG_VID_OK);
}

/*
 * Every detail text with its worst-case values fits the menu row. The
 * worst cases: 1024 MiB of RAM, 999 s, 65536 blocks read and bad, 99
 * images, a 12-character 8.3 name with the longest outcome, a 4096x4096
 * mode, the longest audio backend, error codes down to -99 (the library's
 * codes stop at -21), 99999 events, the widest ppm, 1023 repeats of 1024
 * words, a date, the widest unsigned count.
 */
static char texts[64][DG_TEXT_MAX];
static unsigned n_texts;

#define T(...) snprintf(texts[n_texts++], DG_TEXT_MAX, __VA_ARGS__)

static void worst_texts(void)
{
    n_texts = 0;
    T(DG_TX_STOPPED);
    T(DG_TX_PERSON);
    T(DG_TX_I2C);
    T(DG_TX_ALL, 9u, 9u);
    T(DG_TX_MEM_NORAM);
    T(DG_TX_MEM_TOP);
    T(DG_TX_MEM_FAULT, 0xffffffffu);
    T(DG_TX_MEM_OK, 1024u, 4u, 999u);
    T(DG_TX_SD_NOCARD);
    T(DG_TX_SD_NOSTART);
    T(DG_TX_SD_NOVOL);
    T(DG_TX_SD_CID);
    T(DG_TX_SD_NODIR);
    T(DG_TX_SD_DIRERR, -99);
    T(DG_TX_SD_BLOCKS, 65536u, 1024u);
    T(DG_TX_SD_CHUNKS, 1024u);
    T(DG_TX_SD_BAD, "ABCDEFGH.SYS", "version");
    /* A long name is cut to 12 characters. */
    T(DG_TX_SD_BAD, "A VERY LONG FILE NAME.SYS", "version");
    T(DG_TX_SD_WRITES, 4294967295u);
    T(DG_TX_SD_OK, 65536u, 99u);
    T(DG_TX_VID_NOFB);
    T(DG_TX_VID_MBOX);
    T(DG_TX_VID_MODE);
    T(DG_TX_VID_ORDER);
    T(DG_TX_VID_OFFSET);
    T(DG_TX_VID_OK, 4096u, 4096u, 8u);
    T(DG_TX_AUD_INIT, -99);
    T(DG_TX_AUD_PWM, -99);
    T(DG_TX_AUD_LONG, "sweep");
    T(DG_TX_AUD_TONE, 4000u, -99);
    T(DG_TX_AUD_TUNE, -99);
    T(DG_TX_AUD_OK, "trace", 5u, 6u);
    T(DG_TX_AUD_NONE);
    T(DG_TX_IN_OK, 99999u, "back2");
    T(DG_TX_TMR_STOP, 100u);
    T(DG_TX_TMR_OK, 2147483647, 100u);
    T(DG_TX_TMR_OK, -1000000, 100u);
    T(DG_TX_RNG_NONE);
    T(DG_TX_RNG_READ, 1023u);
    T(DG_TX_RNG_OK, 1023u, 32768u);
    T(DG_TX_RTC_ABSENT, 0x68u);
    T(DG_TX_RTC_INIT, -99);
    T(DG_TX_RTC_HALTED);
    T(DG_TX_RTC_READ, -99);
    T(DG_TX_RTC_OK, "2099-12-31T23:59:59");
    T(DG_TX_X_OK, 2u);
    T(DG_TX_X_ERR, 2u);
    T(DG_TX_KBD_NOCHIP);
    T(DG_TX_KBD_SEEN, 65u, 65u);
    T(DG_TX_KBD_STRAY, 99u, 65u, 65u);
    T(DG_TX_KBD_LOST, 65u, 65u);
    T(DG_TX_KBD_SETUP, -99);
}

TEST(every_row_fits_the_screen)
{
    static const int res[] = { DG_OK, DG_FAIL, DG_ABSENT, DG_SKIPPED };
    unsigned i;
    unsigned t;
    unsigned k;

    CHECK_EQ(DG_TEXT_COLS, 26);
    worst_texts();
    CHECK(n_texts > 30);
    /* The fixed part of a row with a result. */
    dg_line_item(buf, sizeof(buf), DG_T_EXPANDER, 1, DG_SKIPPED, "");
    CHECK_EQ(strlen(buf), DG_ITEM_FIXED);
    for (i = 0; i < n_texts; i++) {
        if (strlen(texts[i]) > DG_TEXT_COLS) {
            printf("  too long (%u): \"%s\"\n", (unsigned)strlen(texts[i]), texts[i]);
        }
        CHECK(strlen(texts[i]) <= DG_TEXT_COLS);
        for (t = 0; t < DG_ITEMS; t++) {
            for (k = 0; k < sizeof(res) / sizeof(res[0]); k++) {
                dg_line_item(buf, sizeof(buf), t, 1, res[k], texts[i]);
                /* The whole text shows: the console keeps column 80 blank. */
                CHECK(strlen(buf) <= DG_MIN_COLS - 1u);
                CHECK(strstr(buf, texts[i]) != NULL);
                dg_line_status_one(buf, sizeof(buf), t, res[k], texts[i]);
                CHECK(strlen(buf) <= DG_MIN_COLS - 1u);
            }
        }
    }
}
