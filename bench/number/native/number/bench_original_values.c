/**
 * @file bench_original_values.c
 * @brief Complete original Number inputs captured and verified in the established benchmark API.
 *
 * Exact fractions retain their reduced digits before defaults are restored. Ordinary floating inputs
 * preserve every stored bit and their original budget; explicit Cartesian containers preserve both
 * independently typed coordinates. All construction and verification happen outside timed batches.
 */
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>

#include "string-t.h"
#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL original benchmark input: %s\n", message); abort(); }
}

static size_t fraction_budget(number_t numerator, number_t denominator, size_t precision)
{
    size_t budget = precision < 256 ? 256 : precision;
    size_t numerator_bits = num_bit_length(numerator), denominator_bits = num_bit_length(denominator);
    if (numerator_bits > budget) budget = numerator_bits;
    if (denominator_bits > budget) budget = denominator_bits;
    return budget;
}

/* Complete fractions are imported as exact integers before resetting the requested query budget. */
static legacy_number_t exact_operand(number_t source, size_t precision)
{
    number_t numerator = {0}, denominator = {0};
    require(num_get_fraction_parts(source, &numerator, &denominator), "extract complete exact source");
    char *n = num_to_c_string(numerator), *d = num_to_c_string(denominator);
    size_t transport = fraction_budget(numerator, denominator, precision);
    require(n && d && !legacy_num_set_default_prec_bits(transport), "exact source transport");
    legacy_number_t a = legacy_num_create_from_string(n), b = legacy_num_create_from_string(d), result = legacy_num_div(a, b);
    legacy_number_t confirmed_n = {0}, confirmed_d = {0};
    bool parts = legacy_num_get_fraction_parts(result, &confirmed_n, &confirmed_d);
    bool same_n = parts && legacy_num_eq(a, confirmed_n), same_d = parts && legacy_num_eq(b, confirmed_d);
    bool complete = legacy_num_is_exact(a) && legacy_num_is_exact(b) && legacy_num_is_exact(result) && parts && same_n && same_d;
    if (!complete) fprintf(stderr, "exact transport: a=%u b=%u result=%u parts=%u numerator=%u denominator=%u\n",
                           legacy_num_is_exact(a), legacy_num_is_exact(b), legacy_num_is_exact(result), parts, same_n, same_d);
    require(complete, "reference retains complete reduced source");
    require(!legacy_num_set_default_prec_bits(precision), "restore requested reference budget");
    legacy_num_destroy(&a); legacy_num_destroy(&b); legacy_num_destroy(&confirmed_n); legacy_num_destroy(&confirmed_d);
    num_destroy(&numerator); num_destroy(&denominator); free(n); free(d);
    return result;
}

static legacy_number_t scalar_operand(number_t source, size_t precision)
{
    if (num_is_exact(source)) return exact_operand(source, precision);
    mpfr_t point;
    mpfr_init2(point, precision);
    require(test_num_to_mpfr(source, point), "export complete stored source");
    legacy_number_t result = bench_number_from_mpfr(point, precision);
    mpfr_clear(point);
    return result;
}

/* Complex precision assignment may materialise a budgeted rational. Accept this only when the
 * complete original rational equals the exact binary point, never merely its rounded prefix. */
static bool identical_dyadic(legacy_number_t actual, legacy_number_t original, size_t precision)
{
    if (legacy_num_is_exact(actual) || !legacy_num_is_exact(original) || legacy_num_get_effective_prec_bits(actual) != precision)
        return false;
    legacy_number_t n = {0}, d = {0};
    bool ok = legacy_num_get_fraction_parts(original, &n, &d);
    string_t *numerator = ok ? legacy_num_to_string(n) : NULL, *denominator = ok ? legacy_num_to_string(d) : NULL;
    mpq_t expected, captured;
    mpq_inits(expected, captured, NULL);
    mpfr_t point;
    mpfr_init2(point, precision);
    ok = numerator && denominator && !mpz_set_str(mpq_numref(expected), string_c_str(numerator), 10) &&
         !mpz_set_str(mpq_denref(expected), string_c_str(denominator), 10) &&
         mpz_sgn(mpq_denref(expected)) && bench_number_to_mpfr(actual, point);
    if (ok) {
        mpq_canonicalize(expected);
        mpfr_get_q(captured, point);
        ok = mpq_equal(expected, captured) && (mpq_sgn(expected) || !mpfr_signbit(point));
    }
    mpfr_clear(point); mpq_clears(expected, captured, NULL);
    legacy_num_destroy(&n); legacy_num_destroy(&d); string_free(numerator); string_free(denominator);
    if (ok) fputs("source transport: exact dyadic retained losslessly in floating reference storage\n", stderr);
    return ok;
}

static bool identical_scalar(legacy_number_t left, legacy_number_t right, size_t precision)
{
    if (legacy_num_is_exact(left) != legacy_num_is_exact(right)) return identical_dyadic(left, right, precision);
    if (legacy_num_is_exact(left)) {
        legacy_number_t a = {0}, b = {0}, c = {0}, d = {0};
        bool ok = legacy_num_get_fraction_parts(left, &a, &b) && legacy_num_get_fraction_parts(right, &c, &d) &&
                  legacy_num_eq(a, c) && legacy_num_eq(b, d);
        legacy_num_destroy(&a); legacy_num_destroy(&b); legacy_num_destroy(&c); legacy_num_destroy(&d);
        return ok;
    }
    mpfr_t a, b;
    mpfr_init2(a, precision); mpfr_init2(b, precision);
    bool ok = legacy_num_get_effective_prec_bits(left) == legacy_num_get_effective_prec_bits(right) &&
              bench_number_to_mpfr(left, a) && bench_number_to_mpfr(right, b) && !mpfr_cmp(a, b);
    if (ok && mpfr_zero_p(a)) ok = mpfr_signbit(a) == mpfr_signbit(b);
    mpfr_clear(a); mpfr_clear(b);
    return ok;
}

/* Record unsupported reference source policies separately from valid untimed construction. */
bool bench_number_try_from_number(number_t source, size_t precision, bool cartesian, legacy_number_t *output)
{
    require(output != NULL, "reference destination");
    *output = (legacy_number_t){0};
    if (!cartesian) {
        if (!num_is_exact(source) && num_constant_name(source)) return false;
        *output = scalar_operand(source, precision);
        return true;
    }
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    if ((!num_is_exact(real) && num_constant_name(real)) ||
        (!num_is_exact(imaginary) && num_constant_name(imaginary))) {
        /* A finite Cartesian reference cannot retain an independently regenerating coordinate. */
        num_destroy(&real); num_destroy(&imaginary);
        return false;
    }
    legacy_number_t a = scalar_operand(real, precision), b = scalar_operand(imaginary, precision);
    size_t transport = precision;
    const number_t components[] = {real, imaginary};
    for (unsigned part = 0; part < 2; ++part) {
        if (!num_is_exact(components[part])) continue;
        number_t numerator = {0}, denominator = {0};
        require(num_get_fraction_parts(components[part], &numerator, &denominator), "complete Cartesian source");
        transport = fraction_budget(numerator, denominator, transport);
        num_destroy(&numerator); num_destroy(&denominator);
    }
    require(!legacy_num_set_default_prec_bits(transport), "retain exact coordinates during Cartesian construction");
    legacy_number_t result = bench_number_from_parts(a, b, precision);
    legacy_number_t actual_real = legacy_num_real_part(result), actual_imaginary = legacy_num_imag_part(result);
    bool complete = legacy_num_is_finite(result) && identical_scalar(actual_real, a, precision) &&
                    identical_scalar(actual_imaginary, b, precision);
    num_destroy(&real); num_destroy(&imaginary);
    legacy_num_destroy(&a); legacy_num_destroy(&b);
    legacy_num_destroy(&actual_real); legacy_num_destroy(&actual_imaginary);
    require(!legacy_num_set_default_prec_bits(precision), "restore Cartesian query budget before timing");
    if (!complete) { legacy_num_destroy(&result); return false; }
    *output = result;
    return true;
}

/* Strict original-source callers retain their existing abort-on-incompatibility policy. */
legacy_number_t bench_number_from_number(number_t source, size_t precision, bool cartesian)
{
    legacy_number_t result = {0};
    require(bench_number_try_from_number(source, precision, cartesian, &result),
            "complex reference retains its independently captured source coordinates");
    return result;
}

/* Keep fixed-width reference returns separate from requested-precision performance qualifications. */
bool bench_result_precision_equal(number_t native, legacy_number_t reference, size_t precision)
{
    if (!num_is_valid(native) || !legacy_num_is_finite(reference)) return false;
    bool native_exact = num_is_exact(native), reference_exact = legacy_num_is_exact(reference);
    if (native_exact || reference_exact) return native_exact && reference_exact;
    return num_get_prec_bits(native) == precision && legacy_num_get_prec_bits(reference) == precision;
}
