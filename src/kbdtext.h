/*
 * Text for the matrix keyboard: the result word of the keyboard marker
 * and the keyboard form of a hint row. Pure code: the host tests link it.
 */
#ifndef MFB_KBDTEXT_H
#define MFB_KBDTEXT_H

#include <stddef.h>

/* "active", "absent" or "error": the result word of the keyboard marker. */
const char *mfb_kbd_result(int start_rc, int attach_rc);

/*
 * Copies `text` to `out`, cut to size - 1. With `kbd` not 0 it writes each
 * whole word UP/DOWN as ALT+I/K, LEFT/RIGHT as ALT+J/L and ENTER as RETURN.
 * A word is whole when no letter stands right before or after it.
 */
void mfb_key_hint(char *out, size_t size, const char *text, int kbd);

#endif
