/**
 * @file test_numeric_reference.c
 * @brief Reusable exact reference calculations and fixture bridges for local numerical checks.
 *
 * Tests and benchmarks share rational/dyadic capture, exact decimal rounding, polynomial recurrences and power sums here. These
 * developer-only facilities never enter libnumber2.a and never supply a numerical implementation result.
 * Caller-owned GMP destinations and ordinary Number2 ownership keep the two engines' storage separate.
 */
#include <errno.h>
#include <gmp.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"

static int decimal_compare_power(mpq_srcptr magnitude, long exponent)
{
    mpz_t power, scaled;
    mpz_inits(power, scaled, NULL);
    mpz_ui_pow_ui(power, 10, exponent < 0 ? (unsigned long)-exponent : (unsigned long)exponent);
    if (exponent < 0) mpz_mul(scaled, mpq_numref(magnitude), power);
    else mpz_mul(scaled, mpq_denref(magnitude), power);
    int comparison = exponent < 0 ? mpz_cmp(scaled, mpq_denref(magnitude)) :
                                    mpz_cmp(mpq_numref(magnitude), scaled);
    mpz_clears(power, scaled, NULL);
    return comparison;
}

/* Decimal lengths propose a bound only; exact integer comparisons certify the source order. */
long test_decimal_rounding_order(mpq_srcptr source)
{
    mpq_t magnitude;
    mpq_init(magnitude);
    mpq_abs(magnitude, source);
    long order = (long)mpz_sizeinbase(mpq_numref(magnitude), 10) -
                 (long)mpz_sizeinbase(mpq_denref(magnitude), 10);
    while (decimal_compare_power(magnitude, order) < 0) --order;
    while (decimal_compare_power(magnitude, order + 1) >= 0) ++order;
    mpq_clear(magnitude);
    return order;
}

/* All decimal halves are decided before the caller's sole floating capture. */
void test_decimal_rounding_reference(mpq_ptr output, mpq_srcptr source, bool significant, int64_t parameter)
{
    if (!mpq_sgn(source)) {
        mpq_set(output, source);
        return;
    }
    size_t numerator_bits = mpz_sizeinbase(mpq_numref(source), 2);
    size_t denominator_bits = mpz_sizeinbase(mpq_denref(source), 2);
    bool dyadic = mpz_popcount(mpq_denref(source)) == 1;
    /* A dyadic has a finite decimal spelling. These bounds settle extreme requests exactly. */
    if (dyadic && (significant ? parameter >= (int64_t)(numerator_bits + denominator_bits + 1) :
                                parameter >= (int64_t)denominator_bits - 1)) {
        mpq_set(output, source);
        return;
    }
    if (!significant && parameter < 0 && (uint64_t)-parameter > numerator_bits + 2) {
        mpq_set_ui(output, 0, 1);
        return;
    }
    long places = significant ? (long)parameter - 1 - test_decimal_rounding_order(source) : (long)parameter;
    mpz_t power, quotient, remainder;
    mpq_t scaled, factor;
    mpz_inits(power, quotient, remainder, NULL);
    mpq_inits(scaled, factor, NULL);
    mpz_ui_pow_ui(power, 10, places < 0 ? (unsigned long)-places : (unsigned long)places);
    mpq_set_z(factor, power);
    if (places < 0) mpq_div(scaled, source, factor);
    else mpq_mul(scaled, source, factor);
    mpz_tdiv_qr(quotient, remainder, mpq_numref(scaled), mpq_denref(scaled));
    mpz_abs(remainder, remainder);
    mpz_mul_2exp(remainder, remainder, 1);
    if (mpz_cmp(remainder, mpq_denref(scaled)) >= 0) {
        if (mpq_sgn(source) < 0) mpz_sub_ui(quotient, quotient, 1);
        else mpz_add_ui(quotient, quotient, 1);
    }
    mpq_set_z(output, quotient);
    if (places < 0) mpq_mul(output, output, factor);
    else mpq_div(output, output, factor);
    mpq_clears(scaled, factor, NULL);
    mpz_clears(power, quotient, remainder, NULL);
}

/* Public exact construction retains every numerator and denominator digit. */
number2_t test_num2_from_q(mpq_srcptr value)
{
    if (!value) {
        errno = EINVAL;
        return (number2_t){0};
    }
    char *n = malloc(mpz_sizeinbase(mpq_numref(value), 10) + 2);
    char *d = malloc(mpz_sizeinbase(mpq_denref(value), 10) + 2);
    number2_t result = {0};
    if (n && d) {
        mpz_get_str(n, 10, mpq_numref(value));
        mpz_get_str(d, 10, mpq_denref(value));
        number2_t numerator = num2_create_from_string(n), denominator = num2_create_from_string(d);
        if (num2_is_valid(numerator) && num2_is_valid(denominator))
            result = num2_div(numerator, denominator);
        num2_destroy(&numerator);
        num2_destroy(&denominator);
    } else
        errno = ENOMEM;
    free(n);
    free(d);
    return result;
}

/* Import a dyadic mantissa directly, with no decimal round-trip or source precision loss. */
number2_t test_num2_from_mpfr(mpfr_srcptr value)
{
    if (!value || !mpfr_number_p(value)) {
        errno = value ? EDOM : EINVAL;
        return (number2_t){0};
    }
    mpz_t integer;
    mpz_init(integer);
    mpfr_exp_t scale = mpfr_get_z_2exp(integer, value);
    bool negative = mpfr_signbit(value);
    mpz_abs(integer, integer);
    size_t count, capacity = (mpfr_get_prec(value) + 63) / 64;
    uint64_t words[capacity];
    mpz_export(words, &count, -1, sizeof(*words), 0, 0, integer);
    number2_t result = num2_float_publish(numf_from_words(words, count, count ? scale : 0,
                                                          negative, mpfr_get_prec(value)));
    mpz_clear(integer);
    return result;
}

/* Preserve the destination if any candidate-side export or text allocation fails. */
bool test_num2_to_q(number2_t value, mpq_ptr output)
{
    number2_t numerator = {0}, denominator = {0};
    if (!output) {
        errno = EINVAL;
        return false;
    }
    if (!num2_get_fraction_parts(value, &numerator, &denominator))
        return false;
    char *n = num2_to_c_string(numerator), *d = num2_to_c_string(denominator);
    mpq_t result;
    mpq_init(result);
    bool ok = n && d && !mpz_set_str(mpq_numref(result), n, 10) &&
              !mpz_set_str(mpq_denref(result), d, 10);
    if (ok) {
        mpq_canonicalize(result);
        mpq_set(output, result);
    }
    mpq_clear(result);
    free(n);
    free(d);
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    return ok;
}

/* Keep the dyadic exponent compact, including results with billions of integer or fractional places. */
static bool floating_to_mpfr(number2_t value, mpfr_ptr output, mpfr_rnd_t rounding, bool allow_named)
{
    if (!output || !num2_is_valid(value)) {
        errno = EINVAL;
        return false;
    }
    numr_t real = num2_real_borrow(value);
    if (numr_kind(&real) != NUMR_FLOAT || (!allow_named && numr_is_named(&real))) {
        errno = EDOM;
        return false;
    }
    numf_t *owned = NULL;
    const numf_t *floating = allow_named ? numr_float_borrow(&real) :
        numr_float_operand(&real, num2_get_effective_prec_bits(value), &owned);
    numf_view_t view;
    if (!floating || !numf_borrow(floating, &view)) {
        numf_free(owned);
        return false;
    }
    mpz_t mantissa;
    mpz_init(mantissa);
    mpz_import(mantissa, view.count, -1, sizeof(*view.words), 0, 0, view.words);
    if (view.negative)
        mpz_neg(mantissa, mantissa);
    mpfr_t converted;
    mpfr_init2(converted, mpfr_get_prec(output));
    if (view.count)
        mpfr_set_z_2exp(converted, mantissa, view.scale, rounding);
    else
        mpfr_set_zero(converted, view.negative ? -1 : 1);
    bool valid = mpfr_number_p(converted) && (!view.count || !mpfr_zero_p(converted));
    if (valid)
        mpfr_set(output, converted, MPFR_RNDN);
    else
        errno = EOVERFLOW;
    mpfr_clear(converted);
    mpz_clear(mantissa);
    numf_free(owned);
    return valid;
}

/* Ordinary result export retains its existing nearest-even contract. */
bool test_num2_to_mpfr(number2_t value, mpfr_ptr output)
{
    return floating_to_mpfr(value, output, MPFR_RNDN, false);
}

/* Exact real components and compact floating components share conversion without recomputing a function. */
bool test_num2_real_to_mpfr(number2_t value, mpfr_ptr output)
{
    if (!output || !num2_is_valid(value)) {
        errno = EINVAL;
        return false;
    }
    if (!num2_is_exact(value))
        return test_num2_to_mpfr(value, output);
    mpq_t exact;
    mpq_init(exact);
    mpfr_t converted;
    mpfr_init2(converted, mpfr_get_prec(output));
    bool valid = test_num2_to_q(value, exact);
    if (valid) {
        mpfr_set_q(converted, exact, MPFR_RNDN);
        valid = mpfr_number_p(converted) && (!mpq_sgn(exact) || !mpfr_zero_p(converted));
        if (valid)
            mpfr_set(output, converted, MPFR_RNDN);
        else
            errno = EOVERFLOW;
    }
    mpfr_clear(converted);
    mpq_clear(exact);
    return valid;
}

/* Result observation admits named materialisations without using them as independent reference values. */
bool test_num2_snapshot_to_mpfr(number2_t value, mpfr_ptr output)
{
    return num2_is_exact(value) ? test_num2_real_to_mpfr(value, output) :
        floating_to_mpfr(value, output, MPFR_RNDN, true);
}

/* Directed capture keeps endpoint offsets even when the reference precision is below the source precision. */
bool test_num2_real_enclose_mpfr(number2_t value, mpfr_ptr lower, mpfr_ptr upper)
{
    if (!lower || !upper || lower == upper || !num2_is_valid(value)) {
        errno = EINVAL;
        return false;
    }
    mpfr_t low, high;
    mpfr_init2(low, mpfr_get_prec(lower));
    mpfr_init2(high, mpfr_get_prec(upper));
    bool valid;
    if (num2_is_exact(value)) {
        mpq_t exact;
        mpq_init(exact);
        valid = test_num2_to_q(value, exact);
        if (valid) {
            mpfr_set_q(low, exact, MPFR_RNDD);
            mpfr_set_q(high, exact, MPFR_RNDU);
            valid = mpfr_number_p(low) && mpfr_number_p(high) &&
                    (!mpq_sgn(exact) || (!mpfr_zero_p(low) && !mpfr_zero_p(high)));
            if (!valid)
                errno = EOVERFLOW;
        }
        mpq_clear(exact);
    } else
        valid = floating_to_mpfr(value, low, MPFR_RNDD, false) && floating_to_mpfr(value, high, MPFR_RNDU, false);
    if (valid) {
        mpfr_set(lower, low, MPFR_RNDN);
        mpfr_set(upper, high, MPFR_RNDN);
    }
    mpfr_clears(low, high, (mpfr_ptr)0);
    return valid;
}

/* The exact three-term recurrence is independent of doubling and coefficient Horner evaluation. */
void test_polynomial_reference(mpq_ptr real_output, mpq_ptr imaginary_output,
                               mpq_srcptr real_input, mpq_srcptr imaginary_input, unsigned degree, unsigned family)
{
    mpq_t previous[2], current[2], next[2], a, b, factor;
    mpq_inits(a, b, factor, (mpq_ptr)0);
    for (unsigned i = 0; i < 2; ++i)
        mpq_inits(previous[i], current[i], next[i], (mpq_ptr)0);
    if (family == 3) {
        /* Independent forward powers and rational sums, rather than the implementation's Horner form. */
        mpq_set_ui(current[0], 1, 1);
        for (unsigned k = 1; k <= degree; ++k) {
            mpq_mul(a, current[0], real_input);
            mpq_mul(b, current[1], imaginary_input);
            mpq_sub(next[0], a, b);
            mpq_mul(a, current[0], imaginary_input);
            mpq_mul(b, current[1], real_input);
            mpq_add(next[1], a, b);
            mpq_set_ui(factor, 1, k);
            for (unsigned i = 0; i < 2; ++i) {
                mpq_set(current[i], next[i]);
                mpq_mul(a, current[i], factor);
                mpq_add(previous[i], previous[i], a);
            }
        }
        mpq_set(real_output, previous[0]);
        mpq_set(imaginary_output, previous[1]);
        goto finish;
    }
    mpq_set_ui(previous[0], 1, 1);
    mpq_set(current[0], real_input);
    mpq_set(current[1], imaginary_input);
    if (family) {
        mpq_mul_2exp(current[0], current[0], 1);
        mpq_mul_2exp(current[1], current[1], 1);
    }
    for (unsigned k = 1; k < degree; ++k) {
        mpq_mul(a, real_input, current[0]);
        mpq_mul(b, imaginary_input, current[1]);
        mpq_sub(next[0], a, b);
        mpq_mul_2exp(next[0], next[0], 1);
        mpq_mul(a, real_input, current[1]);
        mpq_mul(b, imaginary_input, current[0]);
        mpq_add(next[1], a, b);
        mpq_mul_2exp(next[1], next[1], 1);
        mpq_set_ui(factor, family == 2 ? 2 * k : 1, 1);
        for (unsigned i = 0; i < 2; ++i) {
            mpq_mul(a, previous[i], factor);
            mpq_sub(next[i], next[i], a);
            mpq_swap(previous[i], current[i]);
            mpq_swap(current[i], next[i]);
        }
    }
    mpq_set(real_output, degree ? current[0] : previous[0]);
    mpq_set(imaginary_output, degree ? current[1] : previous[1]);
finish:
    for (unsigned i = 0; i < 2; ++i)
        mpq_clears(previous[i], current[i], next[i], (mpq_ptr)0);
    mpq_clears(a, b, factor, (mpq_ptr)0);
}

/* Sequential exact recurrence remains independent of balanced candidate products and finite refinement. */
void test_binomial_reference(mpq_ptr real_output, mpq_ptr imaginary_output,
                              mpq_srcptr real_input, mpq_srcptr imaginary_input, unsigned order)
{
    mpq_t r, i, next_r, next_i, factor, a, b;
    mpq_inits(r, i, next_r, next_i, factor, a, b, (mpq_ptr)0);
    mpq_set_ui(r, 1, 1);
    for (unsigned j = 0; j < order; ++j) {
        mpq_set_ui(factor, j, 1);
        mpq_sub(factor, real_input, factor);
        mpq_mul(a, r, factor);
        mpq_mul(b, i, imaginary_input);
        mpq_sub(next_r, a, b);
        mpq_mul(a, i, factor);
        mpq_mul(b, r, imaginary_input);
        mpq_add(next_i, a, b);
        mpz_mul_ui(mpq_denref(next_r), mpq_denref(next_r), j + 1u);
        mpz_mul_ui(mpq_denref(next_i), mpq_denref(next_i), j + 1u);
        mpq_canonicalize(next_r);
        mpq_canonicalize(next_i);
        mpq_set(r, next_r);
        mpq_set(i, next_i);
    }
    mpq_set(real_output, r);
    mpq_set(imaginary_output, i);
    mpq_clears(r, i, next_r, next_i, factor, a, b, (mpq_ptr)0);
}

/* Independently differentiate MPFR's digamma with symmetric finite differences. Twice the
 * requested bits plus 512 or more retain the forward value through two cancellations; h^2 is below
 * 2^(-p-256). The third derivative only locates a Newton step and may use fewer accurate bits.
 * A second, wider solve changes h as well as arithmetic precision before final rounding is compared. */
bool test_gamma_inverse_reference(mpfr_ptr output, mpfr_srcptr target, unsigned order, size_t extra)
{
    if (!output || !target || order > 2 || !mpfr_number_p(target) ||
        (order && (order == 1 ? mpfr_sgn(target) <= 0 : mpfr_sgn(target) >= 0)) || extra < 512 || extra > (size_t)MPFR_PREC_MAX ||
        mpfr_get_prec(output) > (MPFR_PREC_MAX - (mpfr_prec_t)extra) / 2)
        return false;
    mpfr_prec_t bits = 2 * mpfr_get_prec(output) + extra;
    mpfr_t x, y, h, low, high, centre, value, slope, step, next, scratch, far_low, far_high;
    mpfr_prec_t stage = bits;
    while (stage > 256)
        stage = (stage + 1) / 2;
    mpfr_inits2(stage, x, y, h, low, high, centre, value, slope, step, next, scratch, far_low, far_high, (mpfr_ptr)0);
    mpfr_set(y, target, MPFR_RNDN);
    if (!order) {
        if (mpfr_cmp_si(y, -2) < 0) {
            mpfr_const_euler(scratch, MPFR_RNDN);
            mpfr_add(scratch, scratch, y, MPFR_RNDN);
            mpfr_si_div(x, -1, scratch, MPFR_RNDN);
        } else {
            mpfr_exp(x, y, MPFR_RNDN);
            mpfr_add_d(x, x, .5, MPFR_RNDN);
        }
    } else if (order == 1) {
        mpfr_ui_div(x, 1, y, MPFR_RNDN);
        if (mpfr_cmp_ui(y, 1) > 0)
            mpfr_sqrt(x, x, MPFR_RNDN);
        else
            mpfr_add_d(x, x, .5, MPFR_RNDN);
    } else {
        mpfr_neg(scratch, y, MPFR_RNDN);
        mpfr_ui_div(x, 1, scratch, MPFR_RNDN);
        if (mpfr_cmp_ui(scratch, 2) >= 0) {
            mpfr_mul_2ui(x, x, 1, MPFR_RNDN);
            mpfr_rootn_ui(x, x, 3, MPFR_RNDN);
        } else {
            mpfr_sqrt(x, x, MPFR_RNDN);
            mpfr_add_d(x, x, .5, MPFR_RNDN);
        }
    }
    bool converged = false;
    mpfr_ptr scratch_values[] = {y, h, low, high, centre, value, slope, step, next, scratch, far_low, far_high};
    for (;;) {
        mpfr_prec_round(x, stage, MPFR_RNDN);
        for (unsigned i = 0; i < sizeof(scratch_values) / sizeof(*scratch_values); ++i)
            mpfr_set_prec(scratch_values[i], stage);
        mpfr_set(y, target, MPFR_RNDN);
        mpfr_prec_t accuracy = stage == bits ? mpfr_get_prec(output) + 64 : stage / 2 - 64;
        if (accuracy < 32)
            accuracy = 32;
        converged = false;
        for (unsigned iteration = 0; iteration < 64; ++iteration) {
            mpfr_mul_2si(h, x, -(stage / 4), MPFR_RNDN);
            mpfr_sub(scratch, x, h, MPFR_RNDN);
            mpfr_digamma(low, scratch, MPFR_RNDN);
            mpfr_add(scratch, x, h, MPFR_RNDN);
            mpfr_digamma(high, scratch, MPFR_RNDN);
            mpfr_digamma(centre, x, MPFR_RNDN);
            mpfr_sub(slope, high, low, MPFR_RNDN);
            mpfr_div(slope, slope, h, MPFR_RNDN);
            mpfr_div_2ui(slope, slope, 1, MPFR_RNDN);
            mpfr_set(value, order ? slope : centre, MPFR_RNDN);
            if (order) {
                mpfr_add(slope, high, low, MPFR_RNDN);
                mpfr_mul_2ui(scratch, centre, 1, MPFR_RNDN);
                mpfr_sub(slope, slope, scratch, MPFR_RNDN);
                mpfr_div(slope, slope, h, MPFR_RNDN);
                mpfr_div(slope, slope, h, MPFR_RNDN);
                if (order == 2) {
                    mpfr_set(value, slope, MPFR_RNDN);
                    mpfr_mul_2ui(scratch, h, 1, MPFR_RNDN);
                    mpfr_sub(far_low, x, scratch, MPFR_RNDN);
                    mpfr_add(far_high, x, scratch, MPFR_RNDN);
                    mpfr_digamma(far_low, far_low, MPFR_RNDN);
                    mpfr_digamma(far_high, far_high, MPFR_RNDN);
                    mpfr_sub(slope, far_high, far_low, MPFR_RNDN);
                    mpfr_sub(scratch, high, low, MPFR_RNDN);
                    mpfr_mul_2ui(scratch, scratch, 1, MPFR_RNDN);
                    mpfr_sub(slope, slope, scratch, MPFR_RNDN);
                    mpfr_div_2ui(slope, slope, 1, MPFR_RNDN);
                    for (unsigned power = 0; power < 3; ++power)
                        mpfr_div(slope, slope, h, MPFR_RNDN);
                }
            }
            mpfr_sub(step, value, y, MPFR_RNDN);
            mpfr_div(step, step, slope, MPFR_RNDN);
            if (mpfr_zero_p(step) || mpfr_get_exp(step) < mpfr_get_exp(x) - accuracy) {
                converged = true;
                break;
            }
            mpfr_abs(scratch, step, MPFR_RNDN);
            mpfr_mul_2ui(scratch, scratch, 1, MPFR_RNDN);
            if (mpfr_cmp(scratch, x) >= 0) {
                mpfr_div_2ui(scratch, x, 1, MPFR_RNDN);
                mpfr_copysign(step, scratch, step, MPFR_RNDN);
            }
            mpfr_sub(next, x, step, MPFR_RNDN);
            mpfr_set(x, next, MPFR_RNDN);
        }
        if (!converged || stage == bits)
            break;
        stage = stage > bits / 2 ? bits : 2 * stage;
    }
    converged = converged && mpfr_number_p(x) && mpfr_sgn(x) > 0;
    if (converged)
        mpfr_set(output, x, MPFR_RNDN);
    mpfr_clears(x, y, h, low, high, centre, value, slope, step, next, scratch, far_low, far_high, (mpfr_ptr)0);
    return converged;
}

/* A separately evaluated turning point, monotone bracket and MPFR Newton steps provide a
 * reference independent of the candidate's coefficients, error bounds and native arithmetic. */
bool test_gamma_branch_reference(mpfr_ptr output, mpfr_srcptr target, bool lower, bool logarithmic, size_t extra)
{
    if (!output || !target || !mpfr_number_p(target) || (!logarithmic && mpfr_sgn(target) <= 0) ||
        extra < 512 || extra > (size_t)MPFR_PREC_MAX ||
        mpfr_get_prec(output) > (MPFR_PREC_MAX - (mpfr_prec_t)extra) / 2)
        return false;
    mpfr_prec_t precision = mpfr_get_prec(output), bits = 2 * precision + extra;
    mpfr_t alpha, minimum, y, difference, x, low, high, value, slope, step, next, scratch;
    mpfr_inits2(bits, minimum, y, difference, x, low, high, value, slope, step, next, scratch, (mpfr_ptr)0);
    mpfr_init2(alpha, 128);
    bool converged = false;
    mpfr_set(y, target, MPFR_RNDN);
    if (!logarithmic)
        mpfr_log(y, y, MPFR_RNDN);
    bool negative = mpfr_sgn(y) < 0;
    if (negative) {
        mpfr_set_zero(scratch, 1);
        if (!test_gamma_inverse_reference(alpha, scratch, 0, 512))
            goto finish;
        mpfr_lngamma(minimum, alpha, MPFR_RNDN);
        mpfr_sub(difference, y, minimum, MPFR_RNDN);
        /* A coarse turning point is sufficient for a widely separated bracket and seed.
         * Its squared error is below 2^-250; close targets request a fresh wider solve. */
        if (mpfr_sgn(difference) <= 0 || mpfr_get_exp(difference) < -200) {
            mpfr_set_prec(alpha, precision + extra / 2);
            if (!test_gamma_inverse_reference(alpha, scratch, 0, 512))
                goto finish;
            mpfr_lngamma(minimum, alpha, MPFR_RNDN);
            mpfr_sub(difference, y, minimum, MPFR_RNDN);
        }
        if (mpfr_sgn(difference) <= 0)
            goto finish;
    }
    if (lower) {
        mpfr_set_zero(low, 1);
        if (negative)
            mpfr_set(high, alpha, MPFR_RNDN);
        else
            mpfr_set_ui(high, 1, MPFR_RNDN);
    } else {
        if (negative)
            mpfr_set(low, alpha, MPFR_RNDN);
        else
            mpfr_set_ui(low, 1, MPFR_RNDN);
        mpfr_set_ui(high, 2, MPFR_RNDN);
        for (;;) {
            mpfr_lngamma(value, high, MPFR_RNDN);
            if (mpfr_cmp(value, y) >= 0)
                break;
            mpfr_mul_2ui(high, high, 1, MPFR_RNDN);
            if (!mpfr_number_p(high))
                goto finish;
        }
    }
    if (negative) {
        mpfr_mul_2ui(scratch, difference, 1, MPFR_RNDN);
        mpfr_sqrt(scratch, scratch, MPFR_RNDN);
        if (lower)
            mpfr_sub(x, alpha, scratch, MPFR_RNDN);
        else
            mpfr_add(x, alpha, scratch, MPFR_RNDN);
    } else if (lower) {
        mpfr_neg(scratch, y, MPFR_RNDN);
        mpfr_exp(x, scratch, MPFR_RNDN);
    } else if (mpfr_cmp_ui(y, 4) < 0)
        mpfr_add_ui(x, y, 2, MPFR_RNDN);
    else {
        mpfr_log(scratch, y, MPFR_RNDN);
        mpfr_div(x, y, scratch, MPFR_RNDN);
    }
    if (mpfr_cmp(x, low) <= 0 || mpfr_cmp(x, high) > 0) {
        mpfr_add(x, low, high, MPFR_RNDN);
        mpfr_div_2ui(x, x, 1, MPFR_RNDN);
    }
    for (unsigned iteration = 0; iteration < 128; ++iteration) {
        mpfr_lngamma(value, x, MPFR_RNDN);
        mpfr_sub(step, value, y, MPFR_RNDN);
        mpfr_digamma(slope, x, MPFR_RNDN);
        mpfr_div(step, step, slope, MPFR_RNDN);
        if (mpfr_zero_p(step) || mpfr_get_exp(step) < mpfr_get_exp(x) - precision - 96) {
            converged = true;
            break;
        }
        bool below = (mpfr_cmp(value, y) < 0) != lower;
        mpfr_set(below ? low : high, x, MPFR_RNDN);
        mpfr_sub(next, x, step, MPFR_RNDN);
        if (mpfr_sgn(next) <= 0 || mpfr_cmp(next, low) < 0 || mpfr_cmp(next, high) > 0) {
            mpfr_add(next, low, high, MPFR_RNDN);
            mpfr_div_2ui(next, next, 1, MPFR_RNDN);
        }
        mpfr_set(x, next, MPFR_RNDN);
    }
    converged = converged && mpfr_number_p(x) && mpfr_sgn(x) > 0;
    if (converged)
        mpfr_set(output, x, MPFR_RNDN);
finish:
    mpfr_clear(alpha);
    mpfr_clears(minimum, y, difference, x, low, high, value, slope, step, next, scratch, (mpfr_ptr)0);
    return converged;
}

/* Keep guard bits through the shift instead of subtracting from a root rounded to output precision. */
bool test_factorial_inverse_reference(mpfr_ptr output, mpfr_srcptr target, size_t extra)
{
    if (!output || !target || mpfr_get_prec(output) > MPFR_PREC_MAX - 64)
        return false;
    mpfr_t root;
    mpfr_init2(root, mpfr_get_prec(output) + 64);
    bool valid = test_gamma_branch_reference(root, target, false, false, extra);
    if (valid) {
        mpfr_sub_ui(root, root, 1, MPFR_RNDN);
        mpfr_set(output, root, MPFR_RNDN);
    }
    mpfr_clear(root);
    return valid;
}
