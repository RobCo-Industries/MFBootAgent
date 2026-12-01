/* The reader of the port's hold: see porthold.h. Not pure: it reads the input queue. */

#include "porthold.h"

int mfb_hold_next(mfb_hold_t *h, input_event_t *ev, uint32_t ms)
{
    input_event_t in;

    if (mfb_hold_reads(h)) {
        int ready = !h->on && mfb_hold_count(h) != 0;

        if ((ready || ms == 0) ? input_poll(&in) : input_wait(&in, ms)) {
            (void)mfb_hold_keep(h, &in);
        }
    }
    return mfb_hold_take(h, ev);
}
