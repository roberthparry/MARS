/**
 * @file test_benchmark_sources.c
 * @brief Independent exact-value regressions for untimed established-Number benchmark construction.
 *
 * These developer tests distinguish lossless dyadic materialisation from non-dyadic narrowing.
 * Independent integer and MPFR points verify complete source digits, requested budgets and signed
 * zeros. No benchmark is run and no reference numerical implementation enters the Number2 archive.
 */
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>

#include "string-t.h"
#include "number-t.h"
#include "number2-t.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"

static unsigned assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) { fprintf(stderr, "FAIL benchmark source: %s\n", message); abort(); }
}

static void exact_integer(number_t value, mpz_srcptr expected)
{
    string_t *text = num_to_string(value);
    mpz_t actual;
    mpz_init(actual);
    require(text && !mpz_set_str(actual, string_c_str(text), 10) && !mpz_cmp(actual, expected),
            "complete independent integer digits");
    mpz_clear(actual);
    string_free(text);
}

static void point(number_t value, long coefficient, long shift, size_t precision)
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
    require(!num2_set_default_prec_bits(53) && !num_set_default_prec_bits(53), "result precision defaults");
    number2_t native = num2_new_with_prec_bits(53);
    number_t fixed = num_create_from_qfloat((qfloat_t){0.0, 0.0});
    number_t matching = num_new_with_prec_bits(53);
    require(num2_is_valid(native) && num_is_finite(fixed) && num_is_finite(matching), "live precision controls");
    require(num_get_prec_bits(fixed) == 106, "fixed-width reference control retains its actual budget");
    require(!bench_result_precision_equal(native, fixed, 53), "rounded equality cannot hide result budget mismatch");
    require(bench_result_precision_equal(native, matching, 53), "matching stored floating result budgets");
    require(!bench_result_precision_equal(native, matching, 106), "both budgets must meet the requested precision");
    number_t exact = num_create_from_long(0);
    require(bench_result_precision_equal(NUM2_ZERO, exact, 53), "exact results retain precision-independent policy");
    require(!bench_result_precision_equal(native, exact, 53), "mixed exact and floating result policies rejected");
    require(!bench_result_precision_equal((number2_t){0}, matching, 53), "invalid native result rejected");
    require(!bench_result_precision_equal(native, (number_t){0}, 53), "invalid reference result rejected");
    num2_destroy(&native); num_destroy(&fixed); num_destroy(&matching); num_destroy(&exact);
}

/* Validate source fidelity before any mathematical performance result may be counted. */
int main(void)
{
    size_t old_native = num2_get_default_prec_bits(), old_reference = num_get_default_prec_bits();
    NUM2_SCOPE(scope);
    require(scope && !num2_set_default_prec_bits(128), "native source setup");
    number2_t denominator = num2_shl(NUM2_ONE, 256);
    number2_t numerator = num2_neg(num2_sub(denominator, NUM2_ONE));
    number2_t rational = num2_div(numerator, denominator);
    number_t reference = {0};
    require(bench_number_try_from_num2(rational, 128, false, &reference) && num_is_exact(reference),
            "wide rational stays exact beyond query budget");
    number_t n = {0}, d = {0};
    require(num_get_fraction_parts(reference, &n, &d), "wide rational numerator and denominator");
    mpz_t expected_n, expected_d;
    mpz_inits(expected_n, expected_d, NULL);
    mpz_set_ui(expected_d, 1); mpz_mul_2exp(expected_d, expected_d, 256);
    mpz_sub_ui(expected_n, expected_d, 1); mpz_neg(expected_n, expected_n);
    exact_integer(n, expected_n); exact_integer(d, expected_d);
    num_destroy(&reference); num_destroy(&n); num_destroy(&d);
    mpz_clears(expected_n, expected_d, NULL);

    number2_t epsilon = num2_div(NUM2_ONE, denominator);
    number2_t complex = num2_create_from_parts(NUM2_NEG_ONE, epsilon);
    require(bench_number_try_from_num2(complex, 128, true, &reference), "lossless sparse dyadic complex source");
    n = num_real_part(reference); d = num_imag_part(reference);
    point(n, -1, 0, 128); point(d, 1, -256, 128);
    require(num_get_effective_prec_bits(reference) == 128 && num_get_default_prec_bits() == 128 &&
            num2_get_default_prec_bits() == 128, "source budgets restored outside timing");
    num_destroy(&reference); num_destroy(&n); num_destroy(&d);

    complex = num2_create_from_parts(NUM2_PI, NUM2_HALF);
    require(!bench_number_try_from_num2(complex, 128, true, &reference), "named real coordinate remains a source diagnostic");
    require(!num_is_finite(reference), "unsupported named coordinate leaves a fresh invalid result");
    complex = num2_create_from_parts(NUM2_HALF, NUM2_PI);
    require(!bench_number_try_from_num2(complex, 128, true, &reference), "named imaginary coordinate remains a source diagnostic");
    require(!bench_number_try_from_num2(NUM2_PI, 128, false, &reference), "scalar named sources need their explicit benchmark policy");
    require(num2_get_default_prec_bits() == 128 && num_get_default_prec_bits() == 128,
            "unsupported named policies preserve both defaults");

    number2_t non_dyadic = num2_div(NUM2_ONE, num2_mul_long(denominator, 3));
    complex = num2_create_from_parts(NUM2_NEG_ONE, non_dyadic);
    require(!bench_number_try_from_num2(complex, 128, true, &reference), "non-dyadic rounding is rejected");
    require(!num_is_finite(reference), "failed source capture leaves an invalid destination");

    require(!num2_set_default_prec_bits(1), "one-bit source budget");
    complex = num2_create_from_parts(NUM2_ONE_THIRD, num2_create_from_frac(1, 5));
    require(!bench_number_try_from_num2(complex, 1, true, &reference), "one-bit non-dyadic source rejected");
    complex = num2_create_from_parts(NUM2_HALF, NUM2_QUARTER);
    require(bench_number_try_from_num2(complex, 1, true, &reference), "one-bit exact dyadic source retained");
    n = num_real_part(reference); d = num_imag_part(reference);
    point(n, 1, -1, 1); point(d, 1, -2, 1);
    num_destroy(&reference); num_destroy(&n); num_destroy(&d);

    require(!num2_set_default_prec_bits(128), "signed-zero source budget");
    number2_t negative_zero = num2_neg(num2_new_with_prec_bits(128));
    complex = num2_create_from_parts(NUM2_ONE, negative_zero);
    if (bench_number_try_from_num2(complex, 128, true, &reference)) {
        d = num_imag_part(reference);
        mpfr_t zero;
        mpfr_init2(zero, 128);
        require(bench_number_to_mpfr(d, zero) && mpfr_zero_p(zero) && mpfr_signbit(zero),
                "a supported signed-zero capture preserves its branch bank");
        mpfr_clear(zero);
        num_destroy(&d); num_destroy(&reference);
    }
    result_precision();
    require(!num2_set_default_prec_bits(old_native) && !num_set_default_prec_bits(old_reference), "restore defaults");
    printf("PASS %u original-source benchmark assertions\n", assertions);
    return 0;
}
