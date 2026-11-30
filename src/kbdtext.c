#include "kbdtext.h"

#include <robco/input.h>
#include <robco/kbd.h>

const char *mfb_kbd_result(int start_rc, int attach_rc)
{
    if (start_rc == 0) {
        return "active";
    }
    if (start_rc == INPUT_ERR_NO_CHIP && attach_rc == KBD_ERR_ABSENT) {
        return "absent";
    }
    return "error";
}

static const char *const words[][2] = {
    { "UP/DOWN", "ALT+I/K" },
    { "LEFT/RIGHT", "ALT+J/L" },
    { "ENTER", "RETURN" },
};

static int is_letter(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

/* The length of `word` when it starts `text` as a whole word, else 0. */
static size_t whole_word(const char *text, const char *start, const char *word)
{
    size_t n = 0;

    while (word[n] != '\0') {
        if (start[n] != word[n]) {
            return 0;
        }
        n++;
    }
    if ((start > text && is_letter(start[-1])) || is_letter(start[n])) {
        return 0;
    }
    return n;
}

void mfb_key_hint(char *out, size_t size, const char *text, int kbd)
{
    size_t o = 0;
    const char *p = text;

    if (size == 0) {
        return;
    }
    while (*p != '\0' && o + 1 < size) {
        const char *with = NULL;
        size_t n = 0;
        unsigned i;

        for (i = 0; kbd && i < sizeof(words) / sizeof(words[0]) && with == NULL; i++) {
            n = whole_word(text, p, words[i][0]);
            if (n != 0) {
                with = words[i][1];
            }
        }
        if (with == NULL) {
            out[o++] = *p++;
            continue;
        }
        while (*with != '\0' && o + 1 < size) {
            out[o++] = *with++;
        }
        p += n;
    }
    out[o] = '\0';
}
