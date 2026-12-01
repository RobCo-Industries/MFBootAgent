/* The port's hold ring and its `hold` and `go` commands: see porthold.h. Pure code. */

#include <robco/klibc.h>

#include "porthold.h"

void mfb_hold_init(mfb_hold_t *h)
{
    h->head = 0;
    h->count = 0;
    h->on = 0;
}

int mfb_hold_set(mfb_hold_t *h, int on)
{
    on = on != 0;
    if (h->on == on) {
        return -1;
    }
    h->on = on;
    return 0;
}

int mfb_hold_keep(mfb_hold_t *h, const input_event_t *ev)
{
    if (h->count >= MFB_HOLD_MAX) {
        return -1;
    }
    h->ev[(h->head + h->count) % MFB_HOLD_MAX] = *ev;
    h->count++;
    if (h->count == MFB_HOLD_MAX) {
        h->on = 0;
    }
    return 0;
}

int mfb_hold_take(mfb_hold_t *h, input_event_t *ev)
{
    if (h->on || h->count == 0) {
        return 0;
    }
    *ev = h->ev[h->head];
    h->head = (h->head + 1u) % MFB_HOLD_MAX;
    h->count--;
    return 1;
}

int mfb_hold_reads(const mfb_hold_t *h)
{
    return h->count < MFB_HOLD_MAX;
}

unsigned mfb_hold_count(const mfb_hold_t *h)
{
    return h->count;
}

void mfb_hold_clear(mfb_hold_t *h)
{
    h->head = 0;
    h->count = 0;
}

int mfb_hold_command(mfb_hold_t *h, int argc, char *argv[], int menu,
                     input_script_reply_t *reply, int *rc)
{
    if (argc != 1) {
        return 0;
    }
    if (k_strcmp(argv[0], "hold") == 0) {
        /* The menu takes no event until `go`: it takes the lines between as one. */
        *rc = -1;
        if (!menu) {
            reply->reason = "busy";
        } else if (mfb_hold_set(h, 1) != 0) {
            reply->reason = "held";
        } else {
            *rc = 0;
        }
        return 1;
    }
    if (k_strcmp(argv[0], "go") == 0) {
        *rc = mfb_hold_set(h, 0);
        if (*rc != 0) {
            reply->reason = "not held";
        }
        return 1;
    }
    return 0;
}
