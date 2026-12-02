#include <lib/measure.h>

static const uint64_t MSR_SCALE_UNIT = 1000ULL;

/* Scale step: factor = 1000^i, suffix = k, M, G, T, P, E.
 * Max uint64_t is ~1.844e19, so 10^18 (E) is the highest full 1000^6 step. */
typedef struct {
    uint64_t scale;
    char suffix;
} msr_scale_t;

static const msr_scale_t SCALES[] = {
    { 1000000000000000000ULL, 'E' }, /* 10^18 */
    { 1000000000000000ULL,    'P' }, /* 10^15 */
    { 1000000000000ULL,       'T' }, /* 10^12 */
    { 1000000000ULL,          'G' }, /* 10^9  */
    { 1000000ULL,             'M' }, /* 10^6  */
    { 1000ULL,                'k' }, /* 10^3  */
};

#define MSR_NUM_SCALED (sizeof(SCALES) / sizeof(SCALES[0]))

/* Helper to append a single char into a bounded buffer while tracking
 * total required length (excluding NUL). */
static void buf_putc(char *buf, size_t cap, size_t *pos, char c)
{
    if (cap > 0 && *pos + 1 < cap) {
        buf[*pos] = c;
    }
    (*pos)++;
}

/* Helper to append a NUL-terminated string into a bounded buffer. */
static void buf_puts(char *buf, size_t cap, size_t *pos, const char *s)
{
    while (*s != '\0') {
        buf_putc(buf, cap, pos, *s++);
    }
}

/* Write unsigned decimal integer with no leading zeros. */
static void buf_put_u64(char *buf, size_t cap, size_t *pos, uint64_t val)
{
    char tmp[24]; /* max uint64_t is 20 digits */
    size_t idx = 0;

    if (val == 0) {
        buf_putc(buf, cap, pos, '0');
        return;
    }

    while (val > 0 && idx < sizeof(tmp)) {
        tmp[idx++] = (char)('0' + (val % 10ULL));
        val /= 10ULL;
    }

    while (idx > 0) {
        buf_putc(buf, cap, pos, tmp[--idx]);
    }
}

/* Write zero-padded fractional digits of length `width` (1..3). */
static void buf_put_frac(char *buf, size_t cap, size_t *pos, uint64_t frac, uint8_t width)
{
    uint64_t pow10 = 1ULL;
    for (uint8_t i = 0; i < width; i++) {
        pow10 *= 10ULL;
    }

    for (uint8_t i = 0; i < width; i++) {
        pow10 /= 10ULL;
        uint64_t digit = (frac / pow10) % 10ULL;
        buf_putc(buf, cap, pos, (char)('0' + digit));
    }
}

static uint64_t pow10_u8(uint8_t exp)
{
    uint64_t r = 1ULL;
    for (uint8_t i = 0; i < exp; i++) {
        r *= 10ULL;
    }
    return r;
}

size_t ticks_format(char *buf, size_t cap, uint64_t ticks, const msr_fmt_t *fmt_ptr)
{
    msr_fmt_t fmt = (fmt_ptr != NULL) ? *fmt_ptr : MSR_FMT_DEFAULT;
    if (fmt.decimals > 3) {
        fmt.decimals = 3;
    }

    size_t pos = 0;

    /* Below 1000 ticks: no scale suffix, exact integer count. */
    if (ticks < MSR_SCALE_UNIT) {
        buf_put_u64(buf, cap, &pos, ticks);
        if (fmt.append_unit) {
            buf_puts(buf, cap, &pos, (ticks == 1ULL) ? " tick" : " ticks");
        }
        if (cap > 0) {
            size_t end = (pos < cap) ? pos : (cap - 1);
            buf[end] = '\0';
        }
        return pos;
    }

    /* Find highest applicable scale (1000^6 down to 1000^1). */
    size_t idx = MSR_NUM_SCALED;
    for (size_t i = 0; i < MSR_NUM_SCALED; i++) {
        if (ticks >= SCALES[i].scale) {
            idx = i;
            break;
        }
    }

    uint64_t scale = SCALES[idx].scale;
    char suffix = SCALES[idx].suffix;

    uint64_t whole = ticks / scale;
    uint64_t rem = ticks % scale;

    /* Round remainder to `fmt.decimals` places:
     * scaled_rem = round(rem * 10^d / scale) */
    uint64_t frac = 0;
    if (fmt.decimals > 0) {
        uint64_t factor = pow10_u8(fmt.decimals);
        /* Avoid overflow in rem * factor: scale >= 1000, factor <= 1000,
         * rem < scale <= 10^18, factor <= 10^3 -> rem * factor <= 10^21 (can exceed UINT64_MAX).
         * Compute (rem / scale) * factor + ((rem % scale) * factor + scale / 2) / scale. */
        uint64_t rem_q = rem / scale;
        uint64_t rem_r = rem % scale;
        uint64_t num = rem_r * factor + (scale / 2ULL);
        frac = rem_q * factor + (num / scale);

        if (frac >= factor) {
            frac -= factor;
            whole += 1ULL;
        }
    } else {
        /* 0 decimals: round half up using remainder >= scale / 2. */
        if (rem >= (scale / 2ULL)) {
            whole += 1ULL;
        }
    }

    /* Check if rounding pushed `whole` to 1000 and we can step up to next suffix. */
    if (whole >= MSR_SCALE_UNIT && idx > 0) {
        idx--;
        scale = SCALES[idx].scale;
        suffix = SCALES[idx].suffix;
        whole = 1ULL;
        frac = 0;
    }

    buf_put_u64(buf, cap, &pos, whole);

    if (fmt.decimals > 0) {
        uint64_t factor = pow10_u8(fmt.decimals);
        uint8_t shown_decimals = fmt.decimals;
        uint64_t shown_frac = frac;

        if (fmt.trim_trailing_0) {
            while (shown_decimals > 0 && (shown_frac % 10ULL) == 0ULL) {
                shown_frac /= 10ULL;
                shown_decimals--;
            }
            (void)factor;
        }

        if (shown_decimals > 0) {
            buf_putc(buf, cap, &pos, '.');
            buf_put_frac(buf, cap, &pos, shown_frac, shown_decimals);
        }
    }

    buf_putc(buf, cap, &pos, suffix);

    if (fmt.append_unit) {
        /* Pluralization for humanized display: "1k ticks" (or "1 tick" only when literal 1). */
        buf_puts(buf, cap, &pos, " ticks");
    }

    if (cap > 0) {
        size_t end = (pos < cap) ? pos : (cap - 1);
        buf[end] = '\0';
    }

    return pos;
}

size_t ticks_format_i64(char *buf, size_t cap, int64_t ticks, const msr_fmt_t *fmt)
{
    size_t pos = 0;
    uint64_t mag;

    if (ticks < 0) {
        buf_putc(buf, cap, &pos, '-');
        /* Safe magnitude conversion for INT64_MIN */
        mag = (ticks == INT64_MIN) ? ((uint64_t)INT64_MAX + 1ULL) : (uint64_t)(-ticks);
        size_t rem_cap = (cap > pos) ? (cap - pos) : 0;
        size_t written = ticks_format((cap > pos) ? (buf + pos) : NULL, rem_cap, mag, fmt);
        return pos + written;
    }

    mag = (uint64_t)ticks;
    return ticks_format(buf, cap, mag, fmt);
}
