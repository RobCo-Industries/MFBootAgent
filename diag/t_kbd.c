/*
 * The keyboard test: a live view of the key matrix. A tap of the
 * keyboard backend gets every key position going down or up, before the
 * keymap, so the modifiers and the lock show too. The grid marks each
 * key down now and each key that went down and came up. ESC and BACK are
 * keys under test and both send BACK, so the view leaves on the ESC key
 * itself pressed twice within a second, as the tap sees it. Events from
 * another source keep the input view's rule. "Run all" skips it: it needs
 * a person.
 */

#include <stdint.h>

#include <robco/input.h>
#include <robco/kbd.h>
#include <robco/klibc.h>
#include <robco/timer.h>

#include "dg.h"
#include "dg_kbd.h"
#include "dg_menu.h"

#define IDLE_MS     20000u
#define ROW_GRID    1u
#define ROW_COUNT   (ROW_GRID + DG_KBD_ROWS)
#define ROW_LAST    (ROW_COUNT + 1u)
#define RING        32u

typedef struct {
    uint8_t key;
    uint8_t down;
    uint32_t ms;
} tap_t;

/* Written by the tap in the backend's poller, read by the view's loop: both main context. */
static tap_t ring[RING];
static unsigned ring_head;
static unsigned ring_tail;
static unsigned ring_lost;
static dg_kbd_t state;

static void tap(unsigned key, int down)
{
    unsigned next = (ring_head + 1u) % RING;

    if (next == ring_tail) {
        ring_lost++;
        return;
    }
    ring[ring_head].key = (uint8_t)key;
    ring[ring_head].down = (uint8_t)(down != 0);
    ring[ring_head].ms = timer_now_ms();
    ring_head = next;
}

static void draw_head(int status)
{
    char line[DG_LINE_MAX];

    k_snprintf(line, sizeof(line),
               "Keyboard: %s. Press each key. ESC ESC leaves. Idle %u s leaves.",
               input_kbd_status_name(status), IDLE_MS / 1000u);
    dg_work_line(0, line, 1);
}

static void draw_row(unsigned row)
{
    char line[DG_LINE_MAX];

    dg_kbd_line(line, sizeof(line), &state, row);
    dg_work_line(ROW_GRID + row, line, 0);
}

static void draw_count(int lock)
{
    char line[DG_LINE_MAX];

    dg_kbd_line_count(line, sizeof(line), &state, lock);
    dg_work_line(ROW_COUNT, line, 0);
}

void dg_test_kbd(dg_run_t *r)
{
    dg_live_t live;
    input_event_t ev;
    char line[DG_LINE_MAX];
    int status = input_kbd_status();
    int lock = input_kbd_lock();
    int why = DG_LIVE_STAY;
    int esc2 = 0;
    int attach;
    unsigned row;
    unsigned seen;

    ring_head = 0;
    ring_tail = 0;
    ring_lost = 0;
    dg_kbd_init(&state);
    draw_head(status);
    for (row = 0; row < DG_KBD_ROWS; row++) {
        draw_row(row);
    }
    draw_count(lock);
    dg_work_line(ROW_LAST, "", 0);
    dg_mark("kbd_view state=open status=%s keys=%u idle_ms=%u", input_kbd_status_name(status),
            dg_kbd_keys(), IDLE_MS);
    dg_live_init(&live, timer_now_ms(), IDLE_MS);
    input_kbd_set_tap(tap);
    while (why == DG_LIVE_STAY && !esc2) {
        int now_status;
        int now_lock;

        if (dg_wait_event(&ev, 50)) {
            if (ev.source != INPUT_SRC_KEYBOARD) {
                why = dg_live_event(&live, &ev, timer_now_ms());
            } else {
                /* The tap already told its key. */
                live.last_ms = timer_now_ms();
            }
        }
        while (ring_tail != ring_head) {
            tap_t t = ring[ring_tail];
            unsigned res;

            ring_tail = (ring_tail + 1u) % RING;
            live.last_ms = timer_now_ms();
            res = dg_kbd_event(&state, t.key, t.down, t.ms);
            dg_mark("kbd_key key=%u down=%u seen=%u%s", t.key, t.down, dg_kbd_seen(&state),
                    res == 0 ? " spare=1" : "");
            if (t.key >= 1 && t.key <= KBD_KEYS) {
                row = (t.key - 1u) / 10u;
                if (row < DG_KBD_ROWS) {
                    draw_row(row);
                }
            }
            draw_count(input_kbd_lock());
            dg_kbd_line_last(line, sizeof(line), t.key, t.down);
            dg_work_line(ROW_LAST, line, 0);
            if (res & DG_KBD_EV_LEAVE) {
                esc2 = 1;
                break;
            }
        }
        now_status = input_kbd_status();
        now_lock = input_kbd_lock();
        if (now_status != status) {
            status = now_status;
            draw_head(status);
            draw_count(now_lock);
        }
        if (now_lock != lock) {
            lock = now_lock;
            draw_count(lock);
        }
        if (why == DG_LIVE_STAY && !esc2) {
            why = dg_live_poll(&live, timer_now_ms());
        }
    }
    input_kbd_set_tap(NULL);
    status = input_kbd_status();
    attach = input_kbd_attach_rc();
    seen = dg_kbd_seen(&state);
    r->result = dg_kbd_judge(status, attach, &state);
    dg_keys(r, "status=%s attach=%d seen=%u of=%u stray=%u events=%u lost=%u why=%s",
            input_kbd_status_name(status), attach, seen, dg_kbd_keys(), state.stray,
            state.events, ring_lost, esc2 ? "esc2" : dg_live_why(why));
    if (r->result == DG_ABSENT) {
        dg_text(r, DG_TX_KBD_NOCHIP);
    } else if (status == INPUT_KBD_ABSENT) {
        dg_text(r, DG_TX_KBD_SETUP, attach);
    } else if (status == INPUT_KBD_LOST) {
        dg_text(r, DG_TX_KBD_LOST, seen, dg_kbd_keys());
    } else if (state.stray != 0) {
        dg_text(r, DG_TX_KBD_STRAY, state.stray > 99u ? 99u : state.stray, seen,
                dg_kbd_keys());
    } else {
        dg_text(r, DG_TX_KBD_SEEN, seen, dg_kbd_keys());
    }
}
