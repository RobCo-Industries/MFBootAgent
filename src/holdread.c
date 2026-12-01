/* The reader of the port's hold: see porthold.h. Not pure: it reads the input queue. */

#include "porthold.h"

/*
 * The port's `go` runs inside input_wait(), in the script handler. So a
 * wait during a hold runs in slices of this length, and a `go` that
 * leaves kept events ends the wait after the slice.
 */
#define HOLD_SLICE_MS 50u

/* One wait of up to ms while the hold is on. Returns 1 with an event in *in. */
static int hold_wait(mfb_hold_t *h, input_event_t *in, uint32_t ms)
{
    while (h->on) {
        uint32_t slice = ms < HOLD_SLICE_MS ? ms : HOLD_SLICE_MS;

        if (input_wait(in, slice)) {
            return 1;
        }
        ms -= slice;
        if (ms == 0) {
            return 0;
        }
    }
    if (mfb_hold_count(h) != 0) {
        return input_poll(in);
    }
    return input_wait(in, ms);
}

int mfb_hold_next(mfb_hold_t *h, input_event_t *ev, uint32_t ms)
{
    input_event_t in;

    if (mfb_hold_reads(h)) {
        int ready = !h->on && mfb_hold_count(h) != 0;
        int got;

        if (ready || ms == 0) {
            got = input_poll(&in);
        } else if (h->on) {
            got = hold_wait(h, &in, ms);
        } else {
            got = input_wait(&in, ms);
        }
        if (got) {
            (void)mfb_hold_keep(h, &in);
        }
    }
    return mfb_hold_take(h, ev);
}
