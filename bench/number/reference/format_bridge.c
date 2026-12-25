/**
 * @file format_bridge.c
 * @brief Benchmark-only exact-rational transport from the archived numerical oracle to native masks.
 *
 * The archived arithmetic retains its original implementation. Typed cell-mask output uses the active
 * formatter through its public word-ratio interface. Such formatting measurements therefore compare
 * adapters sharing the native mask renderer, rather than independent historical formatting algorithms.
 * Archived arithmetic setters cannot change the active renderer's significant-digit budget.
 * Neither this bridge nor the archived implementation belongs to an installed MARS library.
 */
#include <gmp.h>
#include <stdlib.h>

#include "format-t.h"
#define MARS_NUMBER_REFERENCE_FORMAT_INTERNAL_ACCESS
#include "format_bridge.h"

/* The archived arithmetic owns its precision; its notification must not alter native presentation state. */
void legacy_fmt_precision_set_bits(size_t bits)
{
    (void)bits;
}

/* Export complete oracle magnitudes before entering the native formatter's public borrowed-word boundary. */
string_t *legacy_fmt_mask_rational(const fmt_options_t *options, mpq_srcptr value, fmt_error_t *error)
{
    size_t numerator_count = 0, denominator_count = 0;
    uint64_t *numerator = mpz_export(NULL, &numerator_count, -1, sizeof(uint64_t), 0, 0, mpq_numref(value));
    uint64_t *denominator = mpz_export(NULL, &denominator_count, -1, sizeof(uint64_t), 0, 0, mpq_denref(value));
    string_t *out = denominator && (!mpz_sgn(mpq_numref(value)) || numerator) ?
        fmt_mask_ratio_words(options, numerator, numerator_count, denominator, denominator_count,
                              mpq_sgn(value) < 0, error) : NULL;
    free(numerator);
    free(denominator);
    return out;
}
