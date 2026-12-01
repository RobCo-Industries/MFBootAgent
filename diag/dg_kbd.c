/* The keyboard test's state. Pure: see dg_kbd.h. */

#include <robco/klibc.h>

#include "dg_fmt.h"
#include "dg_kbd.h"
#include "dg_menu.h"

#define ST_DOWN 1u
#define ST_WAS  2u
#define ST_SEEN 4u

static const char *legend(unsigned key)
{
    return key >= 1 && key <= KBD_KEYS ? kbd_terminal_legend(key) : NULL;
}

void dg_kbd_init(dg_kbd_t *k)
{
    unsigned key;

    k_memset(k, 0, sizeof(*k));
    for (key = 1; key <= KBD_KEYS; key++) {
        const char *l = legend(key);

        if (l != NULL && k_strcmp(l, "ESC") == 0) {
            k->esc = key;
            break;
        }
    }
}

unsigned dg_kbd_event(dg_kbd_t *k, unsigned key, int down, uint32_t now_ms)
{
    unsigned r = DG_KBD_EV_KEY;

    if (legend(key) == NULL) {
        k->stray++;
        return 0;
    }
    k->events++;
    if (down) {
        int was_up = (k->st[key] & ST_DOWN) == 0;

        k->st[key] |= ST_DOWN | ST_WAS;
        /* Only a press from up counts: a repeated down is not a second press. */
        if (key == k->esc && was_up) {
            if (k->esc_seen && now_ms - k->esc_ms <= DG_LIVE_DOUBLE_MS) {
                r |= DG_KBD_EV_LEAVE;
            }
            k->esc_seen = 1;
            k->esc_ms = now_ms;
        }
    } else {
        if (k->st[key] & ST_DOWN) {
            k->st[key] |= ST_SEEN;
        }
        k->st[key] &= (uint8_t)~ST_DOWN;
    }
    return r;
}

unsigned dg_kbd_keys(void)
{
    unsigned key;
    unsigned n = 0;

    for (key = 1; key <= KBD_KEYS; key++) {
        n += legend(key) != NULL;
    }
    return n;
}

unsigned dg_kbd_seen(const dg_kbd_t *k)
{
    unsigned key;
    unsigned n = 0;

    for (key = 1; key <= KBD_KEYS; key++) {
        n += legend(key) != NULL && (k->st[key] & ST_SEEN) != 0;
    }
    return n;
}

void dg_kbd_line(char *buf, size_t size, const dg_kbd_t *k, unsigned row)
{
    size_t len;
    unsigned col;

    if (size == 0) {
        return;
    }
    buf[0] = '\0';
    if (row >= DG_KBD_ROWS) {
        return;
    }
    k_snprintf(buf, size, "R%u ", row);
    for (col = 0; col < DG_KBD_COLS; col++) {
        unsigned key = row * 10u + col + 1u;
        const char *l = legend(key);
        char mark = ' ';

        len = k_strlen(buf);
        if (l == NULL) {
            k_snprintf(buf + len, size - len, "%8s", "");
            continue;
        }
        if (k->st[key] & ST_DOWN) {
            mark = '*';
        } else if (k->st[key] & ST_SEEN) {
            mark = '+';
        }
        k_snprintf(buf + len, size - len, "%c%-6s ", mark, l);
    }
    /* Positions with no key end the row: no blanks after the last key. */
    len = k_strlen(buf);
    while (len > 0 && buf[len - 1] == ' ') {
        buf[--len] = '\0';
    }
}

void dg_kbd_line_count(char *buf, size_t size, const dg_kbd_t *k, int lock)
{
    size_t len;

    k_snprintf(buf, size, "Seen %u of %u. Lock %s.", dg_kbd_seen(k), dg_kbd_keys(),
               lock ? "on" : "off");
    if (k->stray != 0) {
        len = k_strlen(buf);
        k_snprintf(buf + len, size - len, " Stray %u.", k->stray);
    }
}

void dg_kbd_line_last(char *buf, size_t size, unsigned key, int down)
{
    const char *l = legend(key);

    k_snprintf(buf, size, "Last: key %u %s %s", key, l != NULL ? l : "no key",
               down ? "down" : "up");
}

int dg_kbd_judge(int status, int attach, const dg_kbd_t *k)
{
    if ((status == INPUT_KBD_ABSENT && attach == KBD_ERR_ABSENT) || status == INPUT_KBD_OFF) {
        return DG_ABSENT;
    }
    if (status == INPUT_KBD_ACTIVE && dg_kbd_seen(k) == dg_kbd_keys() && k->stray == 0) {
        return DG_OK;
    }
    return DG_FAIL;
}
