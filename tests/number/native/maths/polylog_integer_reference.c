/**
 * @file polylog_integer_reference.c
 * @brief Independent ascending sums, exact endpoints and widened integer-polylogarithm continuation.
 *
 * Original stored source coordinates are imported before independent MPFR/MPC work. Real cut values
 * are approached from an exponentially small reference ordinate and checked at two widening budgets.
 * The candidate's Horner coefficients, logarithmic expansion and native work are never reused here.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <mpc.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "polylog_integer_reference.h"

static bool series(mpc_ptr output, mpc_srcptr source, unsigned order, bool chi, size_t working)
{
    mpc_t power, term, sum;
    mpc_init2(power, working); mpc_init2(term, working); mpc_init2(sum, working);
    mpfr_t denominator, magnitude, threshold;
    mpfr_inits2(working, denominator, magnitude, threshold, (mpfr_ptr)0);
    mpc_set(power, source, MPC_RNDNN); mpc_set_ui(sum, 0, MPC_RNDNN);
    bool ok = false;
    for (unsigned k = 1; k < 100000; ++k) {
        if (!chi || (k & 1)) {
            mpfr_ui_pow_ui(denominator, k, order, MPFR_RNDN);
            mpc_div_fr(term, power, denominator, MPC_RNDNN); mpc_add(sum, sum, term, MPC_RNDNN);
            mpc_abs(magnitude, term, MPFR_RNDU);
            mpfr_set_ui_2exp(threshold, 1, -(mpfr_exp_t)working - 32, MPFR_RNDN);
            if (k > 2 && mpfr_less_p(magnitude, threshold)) { ok = true; break; }
        }
        mpc_mul(power, power, source, MPC_RNDNN);
    }
    if (ok) mpc_set(output, sum, MPC_RNDNN);
    mpc_clear(power); mpc_clear(term); mpc_clear(sum);
    mpfr_clears(denominator, magnitude, threshold, (mpfr_ptr)0);
    return ok;
}

/* Ascending Jonquiere powers use independent MPFR zeta values and factorials, never native rows. */
static bool continuation(mpc_ptr output, mpc_srcptr source, unsigned order, size_t working)
{
    mpc_t u, negative, logarithm, power, square, term, sum;
    mpc_init2(u, working); mpc_init2(negative, working); mpc_init2(logarithm, working);
    mpc_init2(power, working); mpc_init2(square, working); mpc_init2(term, working); mpc_init2(sum, working);
    mpfr_t coefficient, factorial, integer, harmonic, magnitude, threshold, period, weight;
    mpfr_inits2(working, coefficient, factorial, integer, harmonic, magnitude, threshold, period, weight, (mpfr_ptr)0);
    mpc_log(u, source, MPC_RNDNN); mpc_abs(magnitude, u, MPFR_RNDU);
    bool ok = mpfr_cmp_ui(magnitude, 4) < 0;
    mpc_set_ui(sum, 0, MPC_RNDNN); mpc_set_ui(power, 1, MPC_RNDNN);
    mpfr_set_ui(factorial, 1, MPFR_RNDN); mpfr_set_zero(harmonic, 1);
    for (unsigned k = 0; ok && k <= order - 2; ++k) {
        mpfr_zeta_ui(coefficient, order - k, MPFR_RNDN);
        mpfr_div(coefficient, coefficient, factorial, MPFR_RNDN);
        mpc_mul_fr(term, power, coefficient, MPC_RNDNN); mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_mul(power, power, u, MPC_RNDNN); mpfr_mul_ui(factorial, factorial, k + 1, MPFR_RNDN);
        mpfr_set_ui(integer, k + 1, MPFR_RNDN); mpfr_ui_div(integer, 1, integer, MPFR_RNDN);
        mpfr_add(harmonic, harmonic, integer, MPFR_RNDN);
    }
    if (ok) {
        mpc_neg(negative, u, MPC_RNDNN); mpc_log(logarithm, negative, MPC_RNDNN);
        mpc_neg(logarithm, logarithm, MPC_RNDNN);
        mpfr_add(mpc_realref(logarithm), mpc_realref(logarithm), harmonic, MPFR_RNDN);
        mpc_mul(term, power, logarithm, MPC_RNDNN); mpc_div_fr(term, term, factorial, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_mul(power, power, u, MPC_RNDNN); mpfr_mul_ui(factorial, factorial, order, MPFR_RNDN);
        mpfr_mul_2ui(coefficient, factorial, 1, MPFR_RNDN); mpfr_ui_div(coefficient, 1, coefficient, MPFR_RNDN);
        mpc_mul_fr(term, power, coefficient, MPC_RNDNN); mpc_sub(sum, sum, term, MPC_RNDNN);
        mpc_mul(square, u, u, MPC_RNDNN);
        mpc_mul(power, power, u, MPC_RNDNN); mpfr_mul_ui(factorial, factorial, order + 1, MPFR_RNDN);
        mpfr_const_pi(period, MPFR_RNDN); mpfr_sqr(period, period, MPFR_RNDN);
        mpfr_mul_2ui(period, period, 2, MPFR_RNDN);
        mpfr_mul(weight, factorial, period, MPFR_RNDN); mpfr_si_div(weight, -2, weight, MPFR_RNDN);
        mpfr_set_ui_2exp(threshold, 1, -(mpfr_exp_t)working - 32, MPFR_RNDN);
        ok = false;
        for (unsigned j = 1; j < 22000; ++j) {
            /* The zeta functional equation avoids repeated negative-argument Gamma evaluations. */
            mpfr_zeta_ui(coefficient, 2 * j, MPFR_RNDN);
            mpfr_mul(coefficient, coefficient, weight, MPFR_RNDN);
            mpc_mul_fr(term, power, coefficient, MPC_RNDNN); mpc_add(sum, sum, term, MPC_RNDNN);
            mpc_abs(magnitude, term, MPFR_RNDU);
            if (mpfr_less_p(magnitude, threshold)) { ok = true; break; }
            mpc_mul(power, power, square, MPC_RNDNN);
            mpfr_mul_ui(weight, weight, 2 * j, MPFR_RNDN);
            mpfr_mul_ui(weight, weight, 2 * j + 1, MPFR_RNDN);
            mpfr_div_ui(weight, weight, order + 2 * j, MPFR_RNDN);
            mpfr_div_ui(weight, weight, order + 2 * j + 1, MPFR_RNDN);
            mpfr_div(weight, weight, period, MPFR_RNDN); mpfr_neg(weight, weight, MPFR_RNDN);
        }
    }
    if (ok) mpc_set(output, sum, MPC_RNDNN);
    mpc_clear(u); mpc_clear(negative); mpc_clear(logarithm); mpc_clear(power);
    mpc_clear(square); mpc_clear(term); mpc_clear(sum);
    mpfr_clears(coefficient, factorial, integer, harmonic, magnitude, threshold, period, weight, (mpfr_ptr)0);
    return ok;
}

/* For n>working+64 and real |x|<1, the entire omitted full/odd sum is smaller than
 * 2^(-working-60). Directed source-point endpoints separated by a much wider2^(-working+4)
 * interval therefore enclose it without constructing powers beyond MPFR's exponent range. */
static bool leading_reference(mpc_ptr output, mpc_srcptr input, size_t working, size_t precision)
{
    mpfr_t lower, upper, delta, a, b;
    mpfr_inits2(working, lower, upper, delta, (mpfr_ptr)0);
    mpfr_inits2(precision, a, b, (mpfr_ptr)0);
    mpfr_set_ui_2exp(delta, 1, 4 - (mpfr_exp_t)working, MPFR_RNDN);
    mpfr_sub(lower, mpc_realref(input), delta, MPFR_RNDD);
    mpfr_add(upper, mpc_realref(input), delta, MPFR_RNDU);
    mpfr_set(a, lower, MPFR_RNDN); mpfr_set(b, upper, MPFR_RNDN);
    bool ok = mpfr_equal_p(a, b);
    if (ok) {
        mpfr_set(mpc_realref(output), a, MPFR_RNDN);
        mpfr_set(mpc_imagref(output), mpc_imagref(input), MPFR_RNDN);
    }
    mpfr_clears(lower, upper, delta, a, b, (mpfr_ptr)0);
    return ok;
}

/* Independent reference work has separate precision/default ownership and no candidate calculations. */
bool test_polylog_integer_reference(mpfr_ptr real, mpfr_ptr imaginary, number_t source, unsigned order,
                                    bool chi, bool cartesian, size_t extra)
{
    if (!real || !imaginary || real == imaginary || mpfr_get_prec(real) != mpfr_get_prec(imaginary) ||
        !num_is_valid(source) || extra < 256 || order > INT_MAX ||
        extra > (size_t)MPFR_PREC_MAX - (size_t)mpfr_get_prec(real)) { errno = EINVAL; return false; }
    size_t working = (size_t)mpfr_get_prec(real) + extra, saved = legacy_num_get_default_prec_bits();
    number_t parts[2] = {num_real_part(source), num_imag_part(source)};
    mpc_t input, value;
    mpc_init2(input, working); mpc_init2(value, working);
    mpfr_t magnitude, factor;
    mpfr_inits2(working, magnitude, factor, (mpfr_ptr)0);
    bool ok = num_is_valid(parts[0]) && num_is_valid(parts[1]) &&
              test_num_real_to_mpfr(parts[0], mpc_realref(input)) &&
              test_num_real_to_mpfr(parts[1], mpc_imagref(input));
    bool axis = ok && mpfr_zero_p(mpc_imagref(input));
    bool cut = axis && (mpfr_cmp_ui(mpc_realref(input), 1) > 0 ||
                         (chi && mpfr_cmp_si(mpc_realref(input), -1) < 0));
    if (ok) mpc_abs(magnitude, input, MPFR_RNDU);
    if (ok && mpfr_zero_p(magnitude)) {
        mpc_set(value, input, MPC_RNDNN);
    } else if (ok && axis && order >= 2 && mpfr_cmpabs_ui(mpc_realref(input), 1) == 0) {
        mpfr_zeta_ui(mpc_realref(value), order, MPFR_RNDN);
        mpfr_set_ui_2exp(factor, 1, chi ? -(long)order : 1 - (long)order, MPFR_RNDN);
        if (chi || mpfr_sgn(mpc_realref(input)) < 0) {
            mpfr_ui_sub(factor, 1, factor, MPFR_RNDN);
            mpfr_mul(mpc_realref(value), mpc_realref(value), factor, MPFR_RNDN);
        }
        if (mpfr_sgn(mpc_realref(input)) < 0) mpfr_neg(mpc_realref(value), mpc_realref(value), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(value), mpfr_signbit(mpc_imagref(input)) ? -1 : 1);
    } else if (ok && axis && order > working + 64 && mpfr_cmp_ui(magnitude, 1) < 0) {
        ok = leading_reference(value, input, working, (size_t)mpfr_get_prec(real));
    } else if (ok && (mpfr_cmp_d(magnitude, .5) < 0 || (order >= 65 && mpfr_cmp_ui(magnitude, 1) < 0))) {
        ok = series(value, input, order, chi, working);
    } else if (ok && order >= 3) {
        if (!cartesian && axis) mpfr_set_zero(mpc_imagref(input), -1);
        ok = continuation(value, input, order, working);
        if (ok && chi) {
            mpc_t negative, other;
            mpc_init2(negative, working); mpc_init2(other, working);
            mpc_neg(negative, input, MPC_RNDNN);
            if (!cartesian && axis) mpfr_set_zero(mpc_imagref(negative), -1);
            ok = continuation(other, negative, order, working);
            if (ok) { mpc_sub(value, value, other, MPC_RNDNN); mpc_div_ui(value, value, 2, MPC_RNDNN); }
            mpc_clear(negative); mpc_clear(other);
        }
    } else if (ok) {
        if (cut) {
            bool negative = cartesian ? mpfr_signbit(mpc_imagref(input)) : mpfr_sgn(mpc_realref(input)) > 0;
            mpfr_set_ui_2exp(mpc_imagref(input), 1, -(mpfr_exp_t)working + 64, MPFR_RNDN);
            if (negative) mpfr_neg(mpc_imagref(input), mpc_imagref(input), MPFR_RNDN);
        }
        legacy_number_t input_value = axis && !cut ? bench_number_from_mpfr(mpc_realref(input), working) :
                                             bench_number_from_mpc(input, working);
        legacy_number_t index = legacy_num_create_from_long(order);
        legacy_number_t answer = chi ? legacy_num_legendre_chi(index, input_value) : legacy_num_polylog(index, input_value);
        ok = legacy_num_is_finite(answer) && bench_number_to_mpc(answer, value);
        if (!ok) fprintf(stderr, "reference diagnostic: order=%u chi=%u working=%zu finite=%u\n",
                         order, chi, working, legacy_num_is_finite(answer));
        legacy_num_destroy(&input_value); legacy_num_destroy(&index); legacy_num_destroy(&answer);
    }
    if (ok && axis && !cut)
        mpfr_set_zero(mpc_imagref(value), cartesian && mpfr_signbit(mpc_imagref(input)) ? -1 : 1);
    if (ok && chi && order >= 1 && mpfr_zero_p(mpc_realref(input)))
        mpfr_set_zero(mpc_realref(value), mpfr_signbit(mpc_realref(input)) ? -1 : 1);
    if (legacy_num_set_default_prec_bits(saved)) ok = false;
    if (ok) { mpfr_set(real, mpc_realref(value), MPFR_RNDN); mpfr_set(imaginary, mpc_imagref(value), MPFR_RNDN); }
    num_destroy(parts); num_destroy(parts + 1); mpc_clear(input); mpc_clear(value);
    mpfr_clears(magnitude, factor, (mpfr_ptr)0);
    return ok;
}
