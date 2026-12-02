#ifndef LIB_MEASURE_H
#define LIB_MEASURE_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <lib/string.h>

/* Unit Formatting
 * Tick counts, base-1000 suffixes: k, M, G, T, P, E (up to uint64_t max ~18.4E).
 */
typedef struct {
    uint8_t decimals;      /* Decimal places shown below threshold (0..3).
                            * 0 => "1k", "2M"
                            * 1 => "1.5k", "2.0M" */
    bool trim_trailing_0;  /* If true, "1.0k" becomes "1k" (keeps "." only if needed). */
    bool append_unit;      /* If true, appends " tick" or " ticks". */
} msr_fmt_t;

/* Default format: 1 decimal place, e.g. "950", "1.5k", "12.0M". */
#define MSR_FMT_DEFAULT ((msr_fmt_t){ \
    .decimals = 1, \
    .trim_trailing_0 = false, \
    .append_unit = false \
})

/* Compact format: no decimals, e.g. "950", "1k", "12M". */
#define MSR_FMT_COMPACT ((msr_fmt_t){ \
    .decimals = 0, \
    .trim_trailing_0 = false, \
    .append_unit = false \
})

/* Format `ticks` into `buf` of capacity `cap` bytes using `fmt`.
 * If `fmt` is NULL, MSR_FMT_DEFAULT is used.
 * Returns the number of characters that would be written (excluding '\0'),
 * matching snprintf return conventions. Always NUL-terminates if cap > 0. */
size_t ticks_format(char *buf, size_t cap, uint64_t ticks, const msr_fmt_t *fmt);

/* Signed convenience wrapper: prefixes '-' when ticks < 0.
 * Handles INT64_MIN safely without signed overflow. */
size_t ticks_format_i64(char *buf, size_t cap, int64_t ticks, const msr_fmt_t *fmt);

#endif
