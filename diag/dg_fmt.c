/* Results, lines, progress and verdicts. Pure: see dg_fmt.h. */

#include <stdint.h>

#include <robco/audio.h>
#include <robco/klibc.h>

#include "dg_fmt.h"
#include "dg_menu.h"

static const char *const titles[DG_ITEMS] = {
    "MEM", "SD", "VIDEO", "AUDIO", "INPUT", "TIMER", "RNG", "RTC", "EXPANDER",
    "KEYBOARD", "RUN ALL", "REBOOT",
};

static const char *const what[DG_ITEMS] = {
    "RAM write and read",
    "Card reads, image checks",
    "Screen patterns",
    "Tones and a short tune",
    "Live view of every key",
    "Timer against the tick",
    "Random number generator",
    "Clock chip, read only",
    "I/O expanders, read only",
    "Every key, one by one",
    "Every test without a person",
    "Restart the board",
};

const char *dg_result_name(int r)
{
    switch (r) {
    case DG_OK:      return "ok";
    case DG_FAIL:    return "fail";
    case DG_ABSENT:  return "absent";
    case DG_SKIPPED: return "skipped";
    default:         return "none";
    }
}

const char *dg_result_word(int r)
{
    switch (r) {
    case DG_OK:      return "OK";
    case DG_FAIL:    return "FAILED";
    case DG_ABSENT:  return "ABSENT";
    case DG_SKIPPED: return "SKIPPED";
    default:         return "";
    }
}

void dg_counts_init(dg_counts_t *c)
{
    k_memset(c, 0, sizeof(*c));
}

void dg_counts_add(dg_counts_t *c, int r)
{
    if (c != NULL && r >= DG_OK && r < DG_RESULTS) {
        c->n[r]++;
    }
}

int dg_counts_result(const dg_counts_t *c, int stopped)
{
    if (c->n[DG_FAIL] != 0) {
        return DG_FAIL;
    }
    if (stopped) {
        return DG_SKIPPED;
    }
    return c->n[DG_OK] != 0 ? DG_OK : DG_ABSENT;
}

void dg_line_title(char *buf, size_t size, const char *version)
{
    k_snprintf(buf, size, "TERMINAL DIAGNOSTICS V%s", version);
}

const char *dg_line_sub(void)
{
    return "Tests for this terminal. Each result also goes to the serial port.";
}

const char *dg_line_rule(void)
{
    return "========================================";
}

const char *dg_line_help(void)
{
    return "UP/DOWN, 0-9, A, R: select   ENTER: start   ESC: stop a test";
}

const char *dg_item_title(unsigned item)
{
    return item < DG_ITEMS ? titles[item] : "";
}

static char item_key(unsigned item)
{
    if (item == DG_T_KBD) {
        return '0';
    }
    if (item < DG_TESTS) {
        return (char)('1' + item);
    }
    return item == DG_ITEM_ALL ? 'A' : 'R';
}

void dg_line_item(char *buf, size_t size, unsigned item, int selected, int result,
                  const char *text)
{
    if (item >= DG_ITEMS) {
        if (size > 0) {
            buf[0] = '\0';
        }
        return;
    }
    if (result == DG_NONE || result < 0 || result > DG_NONE) {
        k_snprintf(buf, size, "%c %c  %-9s %s", selected ? '>' : ' ', item_key(item),
                   titles[item], what[item]);
    } else {
        k_snprintf(buf, size, "%c %c  %-9s %-28s %-8s %s", selected ? '>' : ' ', item_key(item),
                   titles[item], what[item], dg_result_word(result), text != NULL ? text : "");
    }
}

void dg_line_status_one(char *buf, size_t size, unsigned test, int result, const char *text)
{
    k_snprintf(buf, size, "%s: %s.%s%s", dg_item_title(test), dg_result_word(result),
               text != NULL && text[0] != '\0' ? " " : "", text != NULL ? text : "");
}

void dg_line_status_all(char *buf, size_t size, const dg_counts_t *c)
{
    k_snprintf(buf, size, "Run all: %u OK, %u FAILED, %u ABSENT, %u SKIPPED.", c->n[DG_OK],
               c->n[DG_FAIL], c->n[DG_ABSENT], c->n[DG_SKIPPED]);
}

const char *dg_line_status_idle(void)
{
    return "Choose a test.";
}

void dg_line_diag(char *buf, size_t size, const char *name, int result, const char *keys)
{
    k_snprintf(buf, size, "diag name=%s result=%s%s%s", name, dg_result_name(result),
               keys != NULL && keys[0] != '\0' ? " " : "", keys != NULL ? keys : "");
}

void dg_line_done(char *buf, size_t size, const dg_counts_t *c)
{
    k_snprintf(buf, size, "diag_done ok=%u fail=%u absent=%u skipped=%u", c->n[DG_OK],
               c->n[DG_FAIL], c->n[DG_ABSENT], c->n[DG_SKIPPED]);
}

static const char *level(int have, uint8_t bits, unsigned pin)
{
    if (!have) {
        return "--";
    }
    return (bits >> pin) & 1u ? "HIGH" : "LOW";
}

void dg_line_xrow(char *buf, size_t size, unsigned pin, int have0, uint8_t bits0, int have1,
                  uint8_t bits1)
{
    k_snprintf(buf, size, "X0.%u  %-4s          X1.%u  %-4s", pin & 7u, level(have0, bits0, pin & 7u),
               pin & 7u, level(have1, bits1, pin & 7u));
}

void dg_line_xregs(char *buf, size_t size, unsigned chip, unsigned addr, int present,
                   uint8_t in, uint8_t out, uint8_t pol, uint8_t cfg)
{
    if (!present) {
        k_snprintf(buf, size, "X%u at 0x%02x: absent", chip, addr);
    } else {
        k_snprintf(buf, size, "X%u at 0x%02x: IN 0x%02x  OUT 0x%02x  POL 0x%02x  CFG 0x%02x", chip,
                   addr, in, out, pol, cfg);
    }
}

void dg_line_button(char *buf, size_t size, const char *key, int pressed)
{
    k_snprintf(buf, size, "%-8s %s", key != NULL ? key : "?", pressed ? "PRESSED" : "released");
}

const char *dg_key_name(unsigned code)
{
    /* The names of the script backend's key command. */
    static const char *const keys[] = {
        "none", "up", "down", "left", "right", "select", "back",
        "f1", "f2", "f3", "f4", "dial_push", "light", "power",
    };
    /* A new key code fails the build until it has a name here. */
    _Static_assert(sizeof(keys) / sizeof(keys[0]) == INPUT_KEY_COUNT, "a name per key code");

    return code < INPUT_KEY_COUNT ? keys[code] : "unknown";
}

const char *dg_type_name(unsigned type)
{
    switch (type) {
    case INPUT_EV_KEY:    return "key";
    case INPUT_EV_CHAR:   return "char";
    case INPUT_EV_DIAL:   return "dial";
    case INPUT_EV_SWITCH: return "switch";
    default:              return "other";
    }
}

const char *dg_source_name(unsigned source)
{
    switch (source) {
    case INPUT_SRC_GPIO:   return "gpio";
    case INPUT_SRC_SERIAL: return "serial";
    case INPUT_SRC_SCRIPT: return "script";
    case INPUT_SRC_GPIOX:  return "gpiox";
    case INPUT_SRC_KEYBOARD: return "kbd";
    default:               return "other";
    }
}

void dg_line_event(char *buf, size_t size, const input_event_t *ev)
{
    const char *src = dg_source_name(ev->source);

    if (ev->type == INPUT_EV_KEY) {
        const char *name = dg_key_name(ev->code);
        const char *v = ev->value == INPUT_PRESS ? "press" :
                        ev->value == INPUT_RELEASE ? "release" :
                        ev->value == INPUT_LOST ? "lost" : "repeat";

        k_snprintf(buf, size, "%-7s key   %-9s %s", src, name, v);
    } else if (ev->type == INPUT_EV_CHAR) {
        unsigned c = ev->code;

        if (c >= 0x20u && c < 0x7fu) {
            k_snprintf(buf, size, "%-7s char  0x%02x '%c'", src, c, (char)c);
        } else {
            k_snprintf(buf, size, "%-7s char  0x%02x", src, c & 0xffffu);
        }
    } else if (ev->type == INPUT_EV_DIAL) {
        k_snprintf(buf, size, "%-7s dial  %u steps %d", src, (unsigned)ev->code, (int)ev->value);
    } else if (ev->type == INPUT_EV_SWITCH) {
        k_snprintf(buf, size, "%-7s switch %u pos %d", src, (unsigned)ev->code, (int)ev->value);
    } else {
        k_snprintf(buf, size, "%-7s type %u", src, (unsigned)ev->type);
    }
}

void dg_rate_init(dg_rate_t *r, uint32_t period_ms)
{
    r->period_ms = period_ms;
    r->last_ms = 0;
    r->started = 0;
    r->pct = 0;
}

int dg_rate_due(dg_rate_t *r, uint32_t now_ms)
{
    if (!r->started || now_ms - r->last_ms >= r->period_ms) {
        r->started = 1;
        r->last_ms = now_ms;
        return 1;
    }
    return 0;
}

int dg_rate_end_due(const dg_rate_t *r, int ok)
{
    return ok && r->pct != 100u;
}

unsigned dg_percent(uint64_t done, uint64_t total)
{
    if (total == 0 || done >= total) {
        return total == 0 ? 0 : 100;
    }
    /* done < total: divide first when done * 100 could overflow, and stay below 100. */
    if (done > UINT64_MAX / 100u) {
        uint64_t pct = done / (total / 100u);

        return pct > 99u ? 99u : (unsigned)pct;
    }
    return (unsigned)(done * 100u / total);
}

const char *dg_u64(char out[DG_U64_SIZE], uint64_t v)
{
    char tmp[DG_U64_SIZE];
    size_t n = 0;
    size_t i;

    do {
        tmp[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v != 0);
    for (i = 0; i < n; i++) {
        out[i] = tmp[n - 1 - i];
    }
    out[n] = '\0';
    return out;
}

static int keys_cut(const char *buf, size_t n)
{
    size_t k = sizeof(DG_KEYS_CUT) - 1;

    return n >= k && k_strcmp(buf + n - k, DG_KEYS_CUT) == 0 &&
           (n == k || buf[n - k - 1] == ' ');
}

void dg_keys_add(char *buf, size_t size, const char *fmt, va_list ap)
{
    const size_t reserve = 1 + sizeof(DG_KEYS_CUT); /* " keys_cut=1" and the end */
    size_t n = k_strlen(buf);
    size_t start = n;
    int len;

    if (keys_cut(buf, n)) {
        return;
    }
    if (n != 0 && n + 1 + reserve <= size) {
        buf[start++] = ' ';
    }
    if (start + reserve <= size) {
        len = k_vsnprintf(buf + start, size - start - reserve + 1, fmt, ap);
        if (len >= 0 && start + (size_t)len + reserve <= size) {
            return;
        }
    }
    /* It does not fit: drop it whole and mark the keys as cut. */
    buf[n] = '\0';
    k_snprintf(buf + n, size - n, "%s" DG_KEYS_CUT, n != 0 ? " " : "");
}

void dg_keys_text(char *buf, size_t size, const char *key, const char *text)
{
    size_t n = k_strlen(buf);
    size_t sep = n != 0 ? 1u : 0u;
    size_t klen = k_strlen(key) + 1u;
    size_t room;

    if (keys_cut(buf, n)) {
        return;
    }
    /* "<key>=" and room for 4 bytes: one escape, or "%" and the end. */
    if (n + sep + klen + 4u > size) {
        if (n + 1u + sizeof(DG_KEYS_CUT) <= size) {
            k_snprintf(buf + n, size - n, "%s" DG_KEYS_CUT, sep != 0 ? " " : "");
        }
        return;
    }
    k_snprintf(buf + n, size - n, "%s%s=", sep != 0 ? " " : "", key);
    n += sep + klen;
    room = size - n;
    (void)dg_mval(buf + n, room < DG_MVAL_SIZE ? room : DG_MVAL_SIZE, text);
}

void dg_mark_fit(char *buf, size_t size, int len)
{
    const size_t mark = 1u + DG_STR_LEN(DG_KEYS_CUT);
    size_t n;

    if (size == 0 || (len >= 0 && (size_t)len < size) || size <= mark + 1u) {
        return;
    }
    /* Keep the whole keys that leave room for " keys_cut=1". */
    n = size - 1u - mark;
    while (n > 0 && buf[n] != ' ') {
        n--;
    }
    k_snprintf(buf + n, size - n, " " DG_KEYS_CUT);
}

static int mval_plain(unsigned char c)
{
    return c >= 0x21u && c <= 0x7eu && c != '%' && c != '=';
}

const char *dg_mval(char *out, size_t size, const char *in)
{
    static const char hex[] = "0123456789ABCDEF";
    const unsigned char *p = (const unsigned char *)(in != NULL ? in : "");
    size_t pos = 0;

    if (size < 4) {
        if (size != 0) {
            out[0] = '\0';
        }
        return out;
    }
    if (*p == '\0') {
        k_memcpy(out, "%00", 4);
        return out;
    }
    for (; *p != '\0'; p++) {
        size_t k = mval_plain(*p) ? 1u : 3u;
        /* Keep room for the cut mark while more bytes follow. */
        size_t need = pos + k + (p[1] != '\0' ? 1u : 0u);

        if (need > size - 1) {
            out[pos++] = '%';
            break;
        }
        if (k == 1) {
            out[pos++] = (char)*p;
        } else {
            out[pos++] = '%';
            out[pos++] = hex[*p >> 4];
            out[pos++] = hex[*p & 0x0fu];
        }
    }
    out[pos] = '\0';
    return out;
}

static char printable(char c)
{
    unsigned char u = (unsigned char)c;

    return u >= 0x20u && u <= 0x7eu ? c : '?';
}

const char *dg_sname(char *out, size_t size, const char *in, unsigned width)
{
    size_t n = in != NULL ? k_strlen(in) : 0;
    size_t i;

    if (size == 0) {
        return out;
    }
    if (width < 4 || size <= width) {
        out[0] = '\0';
        return out;
    }
    if (n <= width) {
        for (i = 0; i < n; i++) {
            out[i] = printable(in[i]);
        }
        out[n] = '\0';
        return out;
    }
    for (i = 0; i < width - 3u; i++) {
        out[i] = printable(in[i]);
    }
    k_memcpy(out + i, "...", 4);
    return out;
}

void dg_printable(char *text)
{
    for (; *text != '\0'; text++) {
        *text = printable(*text);
    }
}

int dg_timer_judge(uint64_t timer_us, uint32_t ticks, uint32_t asked_hz, uint32_t hz,
                   uint32_t missed, int32_t *ppm, uint32_t *limit_ppm)
{
    uint64_t want;
    int64_t diff;
    int64_t p;
    uint32_t limit;

    if (ticks == 0 || hz == 0) {
        return DG_SKIPPED;
    }
    want = (uint64_t)ticks * 1000000u / hz;
    limit = 1000000u / ticks;
    if (want == 0) {
        return DG_SKIPPED;
    }
    if (timer_us > (uint64_t)INT32_MAX * want / 1000000u + want) {
        p = INT32_MAX;     /* far too slow: no overflow below */
    } else {
        diff = (int64_t)timer_us - (int64_t)want;
        p = diff * 1000000 / (int64_t)want;
    }
    if (p > INT32_MAX) {
        p = INT32_MAX;
    } else if (p < -INT32_MAX) {
        p = -INT32_MAX;
    }
    if (ppm != NULL) {
        *ppm = (int32_t)p;
    }
    if (limit_ppm != NULL) {
        *limit_ppm = limit;
    }
    if (missed != 0 || hz != asked_hz || p > (int64_t)limit || p < -(int64_t)limit) {
        return DG_FAIL;
    }
    return DG_OK;
}

int dg_rng_judge(const uint32_t *w, uint32_t n, uint32_t *repeats, uint32_t *bits)
{
    uint32_t rep = 0;
    uint64_t set = 0;
    uint64_t half;
    uint32_t i;

    if (w == NULL || n < 2) {
        return DG_SKIPPED;
    }
    for (i = 0; i < n; i++) {
        uint32_t v = w[i];

        if (i > 0 && v == w[i - 1]) {
            rep++;
        }
        while (v != 0) {
            v &= v - 1u;
            set++;
        }
    }
    half = (uint64_t)n * 16u;
    if (repeats != NULL) {
        *repeats = rep;
    }
    if (bits != NULL) {
        *bits = (uint32_t)set;
    }
    if (rep != 0 || set + n / 2u < half || set > half + n / 2u) {
        return DG_FAIL;
    }
    return DG_OK;
}

int dg_video_judge(const dg_vmode_t *mode, const dg_vmode_t *fb)
{
    if (mode->w != fb->w || mode->h != fb->h || mode->depth != fb->depth ||
        mode->pitch != fb->pitch) {
        return DG_VID_MODE;
    }
    if (mode->order != fb->order) {
        return DG_VID_ORDER;
    }
    if (mode->has_offset && (mode->x_off != 0 || mode->y_off != 0)) {
        return DG_VID_OFFSET;
    }
    return DG_VID_OK;
}

int dg_audio_start(int init_rc)
{
    if (init_rc == 0 || init_rc == AUDIO_ERR_NO_PWM || init_rc == AUDIO_ERR_PIN) {
        return DG_AUD_PLAY;
    }
    return DG_AUD_NOINIT;
}

int dg_audio_judge(int init_rc, int trace)
{
    if (dg_audio_start(init_rc) != DG_AUD_PLAY) {
        return DG_AUD_NOINIT;
    }
    if (init_rc != 0) {
        return DG_AUD_FELLBACK;
    }
    return trace ? DG_AUD_TRACE : DG_AUD_OK;
}

int dg_audio_result(int verdict)
{
    switch (verdict) {
    case DG_AUD_OK:    return DG_OK;
    case DG_AUD_TRACE: return DG_ABSENT;
    default:           return DG_FAIL;
    }
}

int dg_x_stuck(const uint8_t reg[4])
{
    return reg[0] == 0xffu && reg[1] == 0xffu && reg[2] == 0xffu && reg[3] == 0xffu;
}

int dg_x_attach(uint8_t pol, int (*attach)(unsigned, uint8_t), unsigned chip, uint8_t addr,
                int *rc)
{
    *rc = 0;
    if (pol != 0) {
        return DG_X_RAW;
    }
    *rc = attach(chip, addr);
    return *rc == 0 ? DG_X_ATTACHED : DG_X_ATTACH_ERR;
}
