/*
 * The maintenance port's hold, shared by the boot agent, the diagnostics
 * image and the maintenance image. A reader puts every event it reads in
 * this ring and takes its events from it, oldest first. While the hold
 * is on, it takes none. A hold that keeps MFB_HOLD_MAX events ends by
 * itself. After the release the reader goes on reading behind the kept
 * events, so the pollers run during the replay and the order holds.
 * Pure code, but for mfb_hold_next() in holdread.c.
 */
#ifndef MFB_PORTHOLD_H
#define MFB_PORTHOLD_H

#include <stdint.h>

#include <robco/input.h>

#define MFB_HOLD_MAX INPUT_QUEUE_LEN

typedef struct {
    input_event_t ev[MFB_HOLD_MAX];
    unsigned head;      /* index of the oldest kept event */
    unsigned count;     /* kept events */
    int on;
} mfb_hold_t;

void mfb_hold_init(mfb_hold_t *h);
/* Turns the hold on or off. Returns 0, or -1 when it is already so. */
int mfb_hold_set(mfb_hold_t *h, int on);
/* Keeps a copy behind the others. Returns 0, or -1 when MFB_HOLD_MAX are kept. */
int mfb_hold_keep(mfb_hold_t *h, const input_event_t *ev);
/* With the hold off, the oldest kept event into *ev. Returns 1, or 0. */
int mfb_hold_take(mfb_hold_t *h, input_event_t *ev);
/* 1 when the ring has room, so a reader reads the input queue. */
int mfb_hold_reads(const mfb_hold_t *h);
unsigned mfb_hold_count(const mfb_hold_t *h);
/* Forgets the kept events, as input_flush() does for the queue. The hold stays as it is. */
void mfb_hold_clear(mfb_hold_t *h);

/*
 * The port's `hold` and `go`, the same in every image. `menu` is 1 when
 * the image is in its menu phase and may hold. Returns 0 when argv is
 * neither command. Else returns 1 with the handler's result in *rc: 0,
 * or -1 with reply->reason "busy", "held" or "not held".
 */
int mfb_hold_command(mfb_hold_t *h, int argc, char *argv[], int menu,
                     input_script_reply_t *reply, int *rc);

/*
 * Not pure, in holdread.c: one turn of a reader. Reads one event from
 * the input queue into the ring while it has room, then takes the oldest
 * for the caller. The read waits up to ms. It does not wait when ms is 0
 * or when kept events are ready, so a replay takes no wait per event.
 * During a hold it waits in steps of 50 ms, so a `go` inside the wait
 * starts the replay within 50 ms. The whole wait stays at most ms.
 * Returns 1 with the event, or 0.
 */
int mfb_hold_next(mfb_hold_t *h, input_event_t *ev, uint32_t ms);

#endif
