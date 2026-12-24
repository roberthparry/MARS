/**
 * @file bench_original_values.c
 * @brief Complete original Number2 inputs captured and verified in the established benchmark API.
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
#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL original benchmark input: %s\n", message); abort(); }
}

static size_t fraction_budget(number2_t numerator, number2_t denominator, size_t precision)
{
    size_t budget = precision < 256 ? 256 : precision;
    size_t numerator_bits = num2_bit_length(numerator), denominator_bits = num2_bit_length(denominator);
    if (numerator_bits > budget) budget = numerator_bits;
    if (denominator_bits > budget) budget = denominator_bits;
    return budget;
}

/* Complete fractions are imported as exact integers before resetting the requested query budget. */
static number_t exact_operand(number2_t source, size_t precision)
{
    number2_t numerator = {0}, denominator = {0};
    require(num2_get_fraction_parts(source, &numerator, &denominator), "extract complete exact source");
    char *n = num2_to_c_string(numerator), *d = num2_to_c_string(denominator);
    size_t transport = fraction_budget(numerator, denominator, precision);
    require(n && d && !num_set_default_prec_bits(transport), "exact source transport");
    number_t a = num_create_from_string(n), b = num_create_from_string(d), result = num_div(a, b);
    number_t confirmed_n = {0}, confirmed_d = {0};
    bool parts = num_get_fraction_parts(result, &confirmed_n, &confirmed_d);
    bool same_n = parts && num_eq(a, confirmed_n), same_d = parts && num_eq(b, confirmed_d);
    bool complete = num_is_exact(a) && num_is_exact(b) && num_is_exact(result) && parts && same_n && same_d;
    if (!complete) fprintf(stderr, "exact transport: a=%u b=%u result=%u parts=%u numerator=%u denominator=%u\n",
                           num_is_exact(a), num_is_exact(b), num_is_exact(result), parts, same_n, same_d);
    require(complete, "reference retains complete reduced source");
    require(!num_set_default_prec_bits(precision), "restore requested reference budget");
    num_destroy(&a); num_destroy(&b); num_destroy(&confirmed_n); num_destroy(&confirmed_d);
    num2_destroy(&numerator); num2_destroy(&denominator); free(n); free(d);
    return result;
}

static number_t scalar_operand(number2_t source, size_t precision)
{
    if (num2_is_exact(source)) return exact_operand(source, precision);
    mpfr_t point;
    mpfr_init2(point, precision);
    require(test_num2_to_mpfr(source, point), "export complete stored source");
    number_t result = bench_number_from_mpfr(point, precision);
    mpfr_clear(point);
    return result;
}

/* Complex precision assignment may materialise a budgeted rational. Accept this only when the
 * complete original rational equals the exact binary point, never merely its rounded prefix. */
static bool identical_dyadic(number_t actual, number_t original, size_t precision)
{
    if (num_is_exact(actual) || !num_is_exact(original) || num_get_effective_prec_bits(actual) != precision)
        return false;
    number_t n = {0}, d = {0};
    bool ok = num_get_fraction_parts(original, &n, &d);
    string_t *numerator = ok ? num_to_string(n) : NULL, *denominator = ok ? num_to_string(d) : NULL;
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
    num_destroy(&n); num_destroy(&d); string_free(numerator); string_free(denominator);
    if (ok) fputs("source transport: exact dyadic retained losslessly in floating reference storage\n", stderr);
    return ok;
}

static bool identical_scalar(number_t left, number_t right, size_t precision)
{
    if (num_is_exact(left) != num_is_exact(right)) return identical_dyadic(left, right, precision);
    if (num_is_exact(left)) {
        number_t a = {0}, b = {0}, c = {0}, d = {0};
        bool ok = num_get_fraction_parts(left, &a, &b) && num_get_fraction_parts(right, &c, &d) &&
                  num_eq(a, c) && num_eq(b, d);
        num_destroy(&a); num_destroy(&b); num_destroy(&c); num_destroy(&d);
        return ok;
    }
    mpfr_t a, b;
    mpfr_init2(a, precision); mpfr_init2(b, precision);
    bool ok = num_get_effective_prec_bits(left) == num_get_effective_prec_bits(right) &&
              bench_number_to_mpfr(left, a) && bench_number_to_mpfr(right, b) && !mpfr_cmp(a, b);
    if (ok && mpfr_zero_p(a)) ok = mpfr_signbit(a) == mpfr_signbit(b);
    mpfr_clear(a); mpfr_clear(b);
    return ok;
}

/* Record unsupported reference source policies separately from valid untimed construction. */
bool bench_number_try_from_num2(number2_t source, size_t precision, bool cartesian, number_t *output)
{
    require(output != NULL, "reference destination");
    *output = (number_t){0};
    if (!cartesian) {
        if (!num2_is_exact(source) && num2_constant_name(source)) return false;
        *output = scalar_operand(source, precision);
        return true;
    }
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    if ((!num2_is_exact(real) && num2_constant_name(real)) ||
        (!num2_is_exact(imaginary) && num2_constant_name(imaginary))) {
        /* A finite Cartesian reference cannot retain an independently regenerating coordinate. */
        num2_destroy(&real); num2_destroy(&imaginary);
        return false;
    }
    number_t a = scalar_operand(real, precision), b = scalar_operand(imaginary, precision);
    size_t transport = precision;
    const number2_t components[] = {real, imaginary};
    for (unsigned part = 0; part < 2; ++part) {
        if (!num2_is_exact(components[part])) continue;
        number2_t numerator = {0}, denominator = {0};
        require(num2_get_fraction_parts(components[part], &numerator, &denominator), "complete Cartesian source");
        transport = fraction_budget(numerator, denominator, transport);
        num2_destroy(&numerator); num2_destroy(&denominator);
    }
    require(!num_set_default_prec_bits(transport), "retain exact coordinates during Cartesian construction");
    number_t result = bench_number_from_parts(a, b, precision);
    number_t actual_real = num_real_part(result), actual_imaginary = num_imag_part(result);
    bool complete = num_is_finite(result) && identical_scalar(actual_real, a, precision) &&
                    identical_scalar(actual_imaginary, b, precision);
    num2_destroy(&real); num2_destroy(&imaginary);
    num_destroy(&a); num_destroy(&b);
    num_destroy(&actual_real); num_destroy(&actual_imaginary);
    require(!num_set_default_prec_bits(precision), "restore Cartesian query budget before timing");
    if (!complete) { num_destroy(&result); return false; }
    *output = result;
    return true;
}

/* Strict original-source callers retain their existing abort-on-incompatibility policy. */
number_t bench_number_from_num2(number2_t source, size_t precision, bool cartesian)
{
    number_t result = {0};
    require(bench_number_try_from_num2(source, precision, cartesian, &result),
            "complex reference retains its independently captured source coordinates");
    return result;
}

/* Keep fixed-width reference returns separate from requested-precision performance qualifications. */
bool bench_result_precision_equal(number2_t native, number_t reference, size_t precision)
{
    if (!num2_is_valid(native) || !num_is_finite(reference)) return false;
    bool native_exact = num2_is_exact(native), reference_exact = num_is_exact(reference);
    if (native_exact || reference_exact) return native_exact && reference_exact;
    return num2_get_prec_bits(native) == precision && num_get_prec_bits(reference) == precision;
}
