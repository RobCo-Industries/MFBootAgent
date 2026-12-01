/*
 * The keyboard test's state: which key positions went down and came up,
 * the ESC rule that ends the view, the screen lines and the verdict.
 * Pure: the host tests link it.
 */
#ifndef DG_KBD_H
#define DG_KBD_H

#include <stddef.h>
#include <stdint.h>

#include <robco/kbd.h>

#define DG_KBD_ROWS     8u      /* the terminal's matrix */
#define DG_KBD_COLS     9u

typedef struct {
    uint8_t st[KBD_KEYS + 1];   /* per key number: down now, was down, seen */
    unsigned esc;               /* the key whose legend is ESC, 0 for none */
    uint32_t esc_ms;            /* its last press */
    int esc_seen;               /* esc_ms is valid */
    unsigned events;            /* events of keys with a legend */
    unsigned stray;             /* events of positions with no key */
} dg_kbd_t;

/* Nothing seen. esc comes from the library's table. */
void dg_kbd_init(dg_kbd_t *k);

#define DG_KBD_EV_KEY   1       /* a key with a legend */
#define DG_KBD_EV_LEAVE 2       /* the second ESC press from up within DG_LIVE_DOUBLE_MS */

/*
 * One key position going down (1) or up (0). A position with no legend,
 * or outside 1 to KBD_KEYS, counts as stray and returns 0. A key is seen
 * when it comes up after it went down. Returns DG_KBD_EV_* bits.
 */
unsigned dg_kbd_event(dg_kbd_t *k, unsigned key, int down, uint32_t now_ms);
/* Keys with a legend: 65. */
unsigned dg_kbd_keys(void);
/* Keys that went down and came up. */
unsigned dg_kbd_seen(const dg_kbd_t *k);

/*
 * Matrix row `row` of the grid: "R<row>", a blank, then nine cells of a
 * mark, the legend padded to 6 columns and a blank. The mark is '*' for
 * a key down now, '+' for a key seen, else a blank. A position with no
 * key is 8 blanks. A row past the matrix is an empty line.
 */
void dg_kbd_line(char *buf, size_t size, const dg_kbd_t *k, unsigned row);
/* "Seen <n> of <keys>. Lock on." or "Lock off.", then " Stray <n>." when not 0. */
void dg_kbd_line_count(char *buf, size_t size, const dg_kbd_t *k, int lock);
/* "Last: key <n> <legend> down" or "up", "no key" for a position without one. */
void dg_kbd_line_last(char *buf, size_t size, unsigned key, int down);

/*
 * `attach` is input_kbd_attach_rc(). INPUT_KBD_ABSENT with KBD_ERR_ABSENT,
 * where nothing answered, or INPUT_KBD_OFF: DG_ABSENT. INPUT_KBD_ABSENT
 * with any other attach result is a setup that failed, a bus error or a
 * chip that did not read back: DG_FAIL. INPUT_KBD_ACTIVE with every key
 * seen and no stray event: DG_OK. Else DG_FAIL.
 */
int dg_kbd_judge(int status, int attach, const dg_kbd_t *k);

#endif
