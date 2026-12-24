/**
 * @file bench_reference_values.c
 * @brief Identical-precision established-Number fixtures for native numerical developer benchmarks.
 *
 * Native short constructors preserve their real backend policies. Decimal transport is used only
 * outside timed work for wider inputs, with an independent round-trip verification of the captured bits.
 */
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>

#include "number-t.h"
#include "string-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

/* Read native short components directly; decimal transport belongs only to general MPFR owners. */
bool bench_number_to_mpfr(number_t input, mpfr_ptr output)
{
    if (!num_is_finite(input))
        return false;
    if (num_is_exact(input)) {
        number_t numerator = {0}, denominator = {0};
        bool ok = num_get_fraction_parts(input, &numerator, &denominator);
        string_t *n = ok ? num_to_string(numerator) : NULL, *d = ok ? num_to_string(denominator) : NULL;
        mpq_t rational;
        mpq_init(rational);
        ok = n && d && !mpz_set_str(mpq_numref(rational), string_c_str(n), 10) &&
             !mpz_set_str(mpq_denref(rational), string_c_str(d), 10) && mpz_sgn(mpq_denref(rational));
        if (ok) { mpq_canonicalize(rational); mpfr_set_q(output, rational, MPFR_RNDN); }
        mpq_clear(rational); string_free(n); string_free(d);
        num_destroy(&numerator); num_destroy(&denominator);
        return ok;
    }
    size_t precision = num_get_effective_prec_bits(input);
    if (num_is_zero(input) && (precision != 106 || num_is_inexact_real_backend(input))) {
        mpfr_set_zero(output, signbit(num_to_double(input)) ? -1 : 1);
        return true;
    }
    if (precision == 53 && !num_is_inexact_real_backend(input)) {
        mpfr_set_d(output, num_to_double(input), MPFR_RNDN);
        return true;
    }
    if (precision == 106 && !num_is_inexact_real_backend(input)) {
        qfloat_t value = num_to_qfloat(input);
        if (value.hi == 0 && value.lo == 0) {
            mpfr_set_zero(output, signbit(value.hi) ? -1 : 1);
            return true;
        }
        mpfr_t exact;
        mpfr_init2(exact, 2200);
        mpfr_set_d(exact, value.hi, MPFR_RNDN);
        mpfr_add_d(exact, exact, value.lo, MPFR_RNDN);
        mpfr_set(output, exact, MPFR_RNDN);
        mpfr_clear(exact);
        return true;
    }
    number_t copy = num_clone(input);
    bool ok = num_is_finite(copy) && !num_set_prec_bits(&copy, precision + 64);
    string_t *decimal = ok ? num_to_string(copy) : NULL;
    ok = decimal && !mpfr_set_str(output, string_c_str(decimal), 10, MPFR_RNDN);
    string_free(decimal);
    num_destroy(&copy);
    return ok;
}

/* Select storage deliberately, then verify actual bits rather than trusting constructor precision alone. */
number_t bench_number_from_mpfr(mpfr_srcptr input, size_t precision)
{
    if (!mpfr_number_p(input) || mpfr_get_prec(input) != (mpfr_prec_t)precision ||
        num_set_default_prec_bits(precision))
        abort();
    number_t value = {0};
    bool native = false;
    if (mpfr_zero_p(input) && precision != 53 && precision != 106) {
        number_t original = num_create_from_double(mpfr_signbit(input) ? -0.0 : 0.0);
        value = num_as_inexact_real_prec(original, precision);
        num_destroy(&original);
        native = true;
    } else if (precision == 53) {
        double short_value = mpfr_get_d(input, MPFR_RNDN);
        native = isfinite(short_value) && mpfr_cmp_d(input, short_value) == 0;
        if (native)
            value = num_create_from_double(short_value);
    } else if (precision == 106) {
        double high = mpfr_get_d(input, MPFR_RNDN);
        mpfr_t remainder;
        mpfr_init2(remainder, precision + 64);
        mpfr_sub_d(remainder, input, high, MPFR_RNDN);
        double low = mpfr_get_d(remainder, MPFR_RNDN);
        mpfr_set_d(remainder, high, MPFR_RNDN);
        mpfr_add_d(remainder, remainder, low, MPFR_RNDN);
        native = isfinite(high) && isfinite(low) && mpfr_equal_p(input, remainder);
        if (native)
            value = num_create_from_qfloat((qfloat_t){high, low});
        mpfr_clear(remainder);
    }
    if (!native) {
        char *text = NULL;
        if (mpfr_asprintf(&text, "%.*Re", (int)(precision * .3010299956639812) + 16, input) < 0 ||
            num_set_default_prec_bits(precision < 256 ? 256 : precision))
            abort();
        value = num_create_from_string(text);
        mpfr_free_str(text);
        number_t captured = num_as_inexact_real_prec(value, precision);
        num_destroy(&value);
        value = captured;
        if (num_set_prec_bits(&value, precision) || num_set_default_prec_bits(precision)) {
            fprintf(stderr, "Number fixture precision assignment failed p=%zu\n", precision);
            abort();
        }
    }
    if (!num_is_finite(value) || num_get_effective_prec_bits(value) != precision) {
        fprintf(stderr, "Number fixture storage p=%zu requested=%zu finite=%u\n",
                num_get_effective_prec_bits(value), precision, num_is_finite(value));
        abort();
    }
    mpfr_t verify;
    mpfr_init2(verify, precision);
    if (!bench_number_to_mpfr(value, verify) || !mpfr_equal_p(verify, input)) {
        mpfr_fprintf(stderr, "Number fixture p=%zu input=%Ra recovered=%Ra\n", precision, input, verify);
        abort();
    }
    mpfr_clear(verify);
    return value;
}

/* Preserve explicit containers, including their exact components, through the controlled Number facade. */
number_t bench_number_from_parts(number_t real, number_t imaginary, size_t precision)
{
    number_t product = num_mul(NUM_I, imaginary), combined = num_add(real, product);
    number_t result = num_as_complex_prec(combined, precision);
    num_destroy(&product); num_destroy(&combined);
    if (!num_is_finite(result)) abort();
    return result;
}

/* Component extraction remains fixture work, using the same exact public real conversions. */
bool bench_number_to_mpc(number_t input, mpc_ptr output)
{
    if (!num_is_finite(input))
        return false;
    number_t real = num_real_part(input), imaginary = num_imag_part(input);
    bool ok = bench_number_to_mpfr(real, mpc_realref(output)) &&
               bench_number_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real);
    num_destroy(&imaginary);
    return ok;
}

/* Explicitly assign and verify both component budgets after Cartesian public construction. */
number_t bench_number_from_mpc(mpc_srcptr input, size_t precision)
{
    number_t real = bench_number_from_mpfr(mpc_realref(input), precision);
    number_t imaginary = bench_number_from_mpfr(mpc_imagref(input), precision);
    number_t term = {0}, value = {0};
    if (precision == 53 && !num_is_inexact_real_backend(real) && !num_is_inexact_real_backend(imaginary))
        value = num_create_from_cdouble(CMPLX(num_to_double(real), num_to_double(imaginary)));
    else if (precision == 106 && !num_is_inexact_real_backend(real) && !num_is_inexact_real_backend(imaginary))
        value = num_create_from_qcomplex((qcomplex_t){num_to_qfloat(real), num_to_qfloat(imaginary)});
    else if (mpfr_zero_p(mpc_imagref(input))) {
        double short_real = mpfr_get_d(mpc_realref(input), MPFR_RNDN);
        bool short_axis = isfinite(short_real) && !mpfr_cmp_d(mpc_realref(input), short_real);
        if (short_axis) {
            number_t original = num_create_from_cdouble(CMPLX(short_real,
                mpfr_signbit(mpc_imagref(input)) ? -0.0 : 0.0));
            value = num_as_complex_prec(original, precision);
            num_destroy(&original);
        } else
            value = num_as_complex_prec(real, precision);
        if (!short_axis && mpfr_signbit(mpc_imagref(input))) {
            number_t conjugate = num_conj(value);
            num_destroy(&value);
            value = conjugate;
        }
    } else {
        term = num_mul(imaginary, NUM_I);
        value = num_add(real, term);
    }
    num_destroy(&term);
    if (!num_is_finite(value) || num_set_prec_bits(&value, precision) ||
        num_get_effective_prec_bits(value) != precision)
        abort();
    mpc_t verify;
    mpc_init2(verify, precision);
    bool ok = bench_number_to_mpc(value, verify) && !mpc_cmp(verify, input);
    if (ok && mpfr_zero_p(mpc_imagref(input)) &&
        !!mpfr_signbit(mpc_imagref(input)) != !!mpfr_signbit(mpc_imagref(verify))) {
        num_destroy(&value);
        value = num_as_complex_prec(real, precision);
        if (mpfr_signbit(mpc_imagref(input))) {
            number_t conjugate = num_conj(value);
            num_destroy(&value);
            value = conjugate;
        }
        ok = bench_number_to_mpc(value, verify) && !mpc_cmp(verify, input);
    }
    if (ok && mpfr_zero_p(mpc_realref(input)) &&
        !!mpfr_signbit(mpc_realref(input)) != !!mpfr_signbit(mpc_realref(verify))) {
        number_t conjugate = num_conj(value), opposite = num_neg(conjugate);
        num_destroy(&conjugate);
        num_destroy(&value);
        value = opposite;
        ok = bench_number_to_mpc(value, verify) && !mpc_cmp(verify, input);
    }
    ok = ok && (!mpfr_zero_p(mpc_realref(input)) ||
                !!mpfr_signbit(mpc_realref(input)) == !!mpfr_signbit(mpc_realref(verify))) &&
               (!mpfr_zero_p(mpc_imagref(input)) ||
                !!mpfr_signbit(mpc_imagref(input)) == !!mpfr_signbit(mpc_imagref(verify)));
    if (!ok) {
        mpfr_fprintf(stderr, "Cartesian fixture p=%zu requested=(%Ra,%Ra) recovered=(%Ra,%Ra)\n",
                precision, mpc_realref(input), mpc_imagref(input), mpc_realref(verify), mpc_imagref(verify));
        abort();
    }
    mpc_clear(verify);
    num_destroy(&imaginary);
    num_destroy(&real);
    return value;
}
