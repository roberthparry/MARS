/**
 * @file test_benchmark_sources.c
 * @brief Independent exact-value regressions for untimed established-Number benchmark construction.
 *
 * These developer tests distinguish lossless dyadic materialisation from non-dyadic narrowing.
 * Independent integer and MPFR points verify complete source digits, requested budgets and signed
 * zeros. No benchmark is run and no reference numerical implementation enters the Number archive.
 */
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>

#include "string-t.h"
#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"

static unsigned assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) { fprintf(stderr, "FAIL benchmark source: %s\n", message); abort(); }
}

static void exact_integer(legacy_number_t value, mpz_srcptr expected)
{
    string_t *text = legacy_num_to_string(value);
    mpz_t actual;
    mpz_init(actual);
    require(text && !mpz_set_str(actual, string_c_str(text), 10) && !mpz_cmp(actual, expected),
            "complete independent integer digits");
    mpz_clear(actual);
    string_free(text);
}

static void point(legacy_number_t value, long coefficient, long shift, size_t precision)
{
    mpfr_t expected, actual;
    mpfr_init2(expected, precision); mpfr_init2(actual, precision);
    mpfr_set_si(expected, coefficient, MPFR_RNDN);
    mpfr_mul_2si(expected, expected, shift, MPFR_RNDN);
    require(bench_number_to_mpfr(value, actual) && !mpfr_cmp(expected, actual), "independent exact binary point");
    mpfr_clear(expected); mpfr_clear(actual);
}

static void result_precision(void)
{
    require(!num_set_default_prec_bits(53) && !legacy_num_set_default_prec_bits(53), "result precision defaults");
    number_t native = num_new_with_prec_bits(53);
    legacy_number_t fixed = legacy_num_create_from_qfloat((qfloat_t){0.0, 0.0});
    legacy_number_t matching = legacy_num_new_with_prec_bits(53);
    require(num_is_valid(native) && legacy_num_is_finite(fixed) && legacy_num_is_finite(matching), "live precision controls");
    require(legacy_num_get_prec_bits(fixed) == 106, "fixed-width reference control retains its actual budget");
    require(!bench_result_precision_equal(native, fixed, 53), "rounded equality cannot hide result budget mismatch");
    require(bench_result_precision_equal(native, matching, 53), "matching stored floating result budgets");
    require(!bench_result_precision_equal(native, matching, 106), "both budgets must meet the requested precision");
    legacy_number_t exact = legacy_num_create_from_long(0);
    require(bench_result_precision_equal(NUM_ZERO, exact, 53), "exact results retain precision-independent policy");
    require(!bench_result_precision_equal(native, exact, 53), "mixed exact and floating result policies rejected");
    require(!bench_result_precision_equal((number_t){0}, matching, 53), "invalid native result rejected");
    require(!bench_result_precision_equal(native, (legacy_number_t){0}, 53), "invalid reference result rejected");
    num_destroy(&native); legacy_num_destroy(&fixed); legacy_num_destroy(&matching); legacy_num_destroy(&exact);
}

/* Validate source fidelity before any mathematical performance result may be counted. */
int main(void)
{
    size_t old_native = num_get_default_prec_bits(), old_reference = legacy_num_get_default_prec_bits();
    NUM_SCOPE(scope);
    require(scope && !num_set_default_prec_bits(128), "native source setup");
    number_t denominator = number_shl_floor(NUM_ONE, 256);
    number_t numerator = num_neg(num_sub(denominator, NUM_ONE));
    number_t rational = num_div(numerator, denominator);
    legacy_number_t reference = {0};
    require(bench_number_try_from_number(rational, 128, false, &reference) && legacy_num_is_exact(reference),
            "wide rational stays exact beyond query budget");
    legacy_number_t n = {0}, d = {0};
    require(legacy_num_get_fraction_parts(reference, &n, &d), "wide rational numerator and denominator");
    mpz_t expected_n, expected_d;
    mpz_inits(expected_n, expected_d, NULL);
    mpz_set_ui(expected_d, 1); mpz_mul_2exp(expected_d, expected_d, 256);
    mpz_sub_ui(expected_n, expected_d, 1); mpz_neg(expected_n, expected_n);
    exact_integer(n, expected_n); exact_integer(d, expected_d);
    legacy_num_destroy(&reference); legacy_num_destroy(&n); legacy_num_destroy(&d);
    mpz_clears(expected_n, expected_d, NULL);

    number_t epsilon = num_div(NUM_ONE, denominator);
    number_t complex = num_create_from_parts(NUM_NEG_ONE, epsilon);
    require(bench_number_try_from_number(complex, 128, true, &reference), "lossless sparse dyadic complex source");
    n = legacy_num_real_part(reference); d = legacy_num_imag_part(reference);
    point(n, -1, 0, 128); point(d, 1, -256, 128);
    require(legacy_num_get_effective_prec_bits(reference) == 128 && legacy_num_get_default_prec_bits() == 128 &&
            num_get_default_prec_bits() == 128, "source budgets restored outside timing");
    legacy_num_destroy(&reference); legacy_num_destroy(&n); legacy_num_destroy(&d);

    complex = num_create_from_parts(NUM_PI, NUM_HALF);
    require(!bench_number_try_from_number(complex, 128, true, &reference), "named real coordinate remains a source diagnostic");
    require(!legacy_num_is_finite(reference), "unsupported named coordinate leaves a fresh invalid result");
    complex = num_create_from_parts(NUM_HALF, NUM_PI);
    require(!bench_number_try_from_number(complex, 128, true, &reference), "named imaginary coordinate remains a source diagnostic");
    require(!bench_number_try_from_number(NUM_PI, 128, false, &reference), "scalar named sources need their explicit benchmark policy");
    require(num_get_default_prec_bits() == 128 && legacy_num_get_default_prec_bits() == 128,
            "unsupported named policies preserve both defaults");

    number_t non_dyadic = num_div(NUM_ONE, num_mul_long(denominator, 3));
    complex = num_create_from_parts(NUM_NEG_ONE, non_dyadic);
    require(!bench_number_try_from_number(complex, 128, true, &reference), "non-dyadic rounding is rejected");
    require(!legacy_num_is_finite(reference), "failed source capture leaves an invalid destination");

    require(!num_set_default_prec_bits(1), "one-bit source budget");
    complex = num_create_from_parts(NUM_ONE_THIRD, num_create_from_frac(1, 5));
    require(!bench_number_try_from_number(complex, 1, true, &reference), "one-bit non-dyadic source rejected");
    complex = num_create_from_parts(NUM_HALF, NUM_QUARTER);
    require(bench_number_try_from_number(complex, 1, true, &reference), "one-bit exact dyadic source retained");
    n = legacy_num_real_part(reference); d = legacy_num_imag_part(reference);
    point(n, 1, -1, 1); point(d, 1, -2, 1);
    legacy_num_destroy(&reference); legacy_num_destroy(&n); legacy_num_destroy(&d);

    require(!num_set_default_prec_bits(128), "signed-zero source budget");
    number_t negative_zero = num_neg(num_new_with_prec_bits(128));
    complex = num_create_from_parts(NUM_ONE, negative_zero);
    if (bench_number_try_from_number(complex, 128, true, &reference)) {
        d = legacy_num_imag_part(reference);
        mpfr_t zero;
        mpfr_init2(zero, 128);
        require(bench_number_to_mpfr(d, zero) && mpfr_zero_p(zero) && mpfr_signbit(zero),
                "a supported signed-zero capture preserves its branch bank");
        mpfr_clear(zero);
        legacy_num_destroy(&d); legacy_num_destroy(&reference);
    }
    result_precision();
    require(!num_set_default_prec_bits(old_native) && !legacy_num_set_default_prec_bits(old_reference), "restore defaults");
    printf("PASS %u original-source benchmark assertions\n", assertions);
    return 0;
}
