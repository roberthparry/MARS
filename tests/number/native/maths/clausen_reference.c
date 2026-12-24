/**
 * @file clausen_reference.c
 * @brief Independent MPFR even-zeta summation for real Clausen fixtures.
 *
 * Direct positive-term sums use independently computed even zeta values rather than the native
 * Bernoulli cache or Horner evaluation. Original source and period uncertainty, convergent geometric
 * tails and widened arithmetic are enclosed before final nearest-even agreement. This reference
 * links only into local developer executables and never the numerical implementation.
 */
#include <limits.h>
#include <stdint.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_CLAUSEN_REFERENCE_ACCESS
#include "clausen_reference.h"

static bool named(number2_t source, number2_t identity)
{
    return num2_is_immortal(source) && source.storage[0] == identity.storage[0];
}

static bool capture(number2_t source, mpfr_ptr lower, mpfr_ptr upper)
{
    unsigned divisor = named(source, NUM2_PI_2) ? 2 : named(source, NUM2_PI_3) ? 3 : 0;
    if (divisor) {
        mpfr_const_pi(lower, MPFR_RNDD);
        mpfr_const_pi(upper, MPFR_RNDU);
        mpfr_div_ui(lower, lower, divisor, MPFR_RNDD);
        mpfr_div_ui(upper, upper, divisor, MPFR_RNDU);
        return true;
    }
    return test_num2_real_enclose_mpfr(source, lower, upper);
}

/* The reduced positive term ratio is at most1/4. After stopping below2^(-q-24),
 * the remaining positive geometric sum contributes less than2^(-q-23) before its final factor.
 * q arithmetic steps and correctly rounded zeta/logarithm work fit comfortably inside q^2*2^(32-q).
 * Source and range-reduction uncertainty use an absolute margin, independently of result cancellation. */
bool test_clausen2_reference(number2_t source, size_t extra, mpfr_ptr output)
{
    if (extra < 128)
        return false;
    if (named(source, NUM2_PI) || named(source, NUM2_2PI)) {
        mpfr_set_zero(output, 1);
        return true;
    }
    mpfr_t trial, trial_upper;
    mpfr_inits2(64, trial, trial_upper, (mpfr_ptr)0);
    bool captured = capture(source, trial, trial_upper);
    mpfr_exp_t exponent = captured && !mpfr_zero_p(trial) ? mpfr_get_exp(trial) : 0;
    mpfr_clears(trial, trial_upper, (mpfr_ptr)0);
    if (!captured || exponent > 100000 || extra > 100000)
        return false;
    size_t q = 2 * (size_t)mpfr_get_prec(output) + extra + (exponent > 0 ? (size_t)exponent : 0);
    mpfr_t x, lower, upper, pi, period, square, power, sum, term, zeta, scratch, quarter, error, other;
    mpfr_inits2(q, x, lower, upper, pi, period, square, power, sum, term, zeta, scratch,
                quarter, error, other, trial, (mpfr_ptr)0);
    bool ok = capture(source, lower, upper);
    if (!ok)
        goto finish;
    mpfr_add(x, lower, upper, MPFR_RNDN);
    mpfr_div_2ui(x, x, 1, MPFR_RNDN);
    if (mpfr_zero_p(x)) {
        mpfr_set(output, x, MPFR_RNDN);
        goto finish;
    }
    mpfr_const_pi(pi, MPFR_RNDN);
    mpfr_mul_2ui(period, pi, 1, MPFR_RNDN);
    mpfr_remainder(x, x, period, MPFR_RNDN);
    bool negative = mpfr_signbit(x);
    mpfr_abs(x, x, MPFR_RNDN);
    bool endpoint = mpfr_cmp_ui(x, 2) >= 0;
    if (endpoint) {
        mpfr_sub(x, pi, x, MPFR_RNDN);
        mpfr_div(square, x, pi, MPFR_RNDN);
        mpfr_const_log2(sum, MPFR_RNDN);
    } else {
        mpfr_div(square, x, period, MPFR_RNDN);
        mpfr_log(sum, x, MPFR_RNDN);
        mpfr_ui_sub(sum, 1, sum, MPFR_RNDN);
    }
    mpfr_sqr(square, square, MPFR_RNDN);
    mpfr_set(power, square, MPFR_RNDN);
    mpfr_set_ui_2exp(quarter, 1, -2, MPFR_RNDN);
    ok = false;
    for (unsigned long index = 1; index <= q + 128; ++index) {
        mpfr_zeta_ui(zeta, 2 * index, MPFR_RNDN);
        if (endpoint) {
            mpfr_ui_sub(scratch, 1, quarter, MPFR_RNDN);
            mpfr_mul(term, zeta, scratch, MPFR_RNDN);
        } else
            mpfr_mul_2ui(term, zeta, 1, MPFR_RNDN);
        mpfr_mul(term, term, power, MPFR_RNDN);
        mpfr_div_ui(term, term, endpoint ? index : 2 * index, MPFR_RNDN);
        mpfr_div_ui(term, term, 2 * index + 1, MPFR_RNDN);
        if (endpoint)
            mpfr_sub(sum, sum, term, MPFR_RNDN);
        else
            mpfr_add(sum, sum, term, MPFR_RNDN);
        if (!mpfr_zero_p(term) && mpfr_get_exp(term) < -(mpfr_exp_t)q - 24) {
            ok = true;
            break;
        }
        mpfr_mul(power, power, square, MPFR_RNDN);
        mpfr_div_2ui(quarter, quarter, 2, MPFR_RNDN);
    }
    if (!ok)
        goto finish;
    mpfr_mul(sum, sum, x, MPFR_RNDN);
    if (negative)
        mpfr_neg(sum, sum, MPFR_RNDN);
    unsigned length = 64u - (unsigned)__builtin_clzll(q);
    mpfr_exp_t logarithm_top = 1;
    if (!mpfr_zero_p(x)) {
        mpfr_abs(scratch, x, MPFR_RNDN);
        mpfr_log(scratch, scratch, MPFR_RNDN);
        if (!mpfr_zero_p(scratch) && mpfr_get_exp(scratch) > logarithm_top)
            logarithm_top = mpfr_get_exp(scratch);
    }
    mpfr_exp_t scale = exponent <= 0 ? exponent : 0;
    mpfr_set_ui_2exp(error, 1, scale + 48 + 2 * length + 2 * logarithm_top - (mpfr_exp_t)q, MPFR_RNDU);
    mpfr_sub(lower, sum, error, MPFR_RNDD);
    mpfr_add(upper, sum, error, MPFR_RNDU);
    mpfr_set_prec(other, mpfr_get_prec(output));
    mpfr_set_prec(trial, mpfr_get_prec(output));
    mpfr_set(other, lower, MPFR_RNDN);
    mpfr_set(trial, upper, MPFR_RNDN);
    ok = mpfr_equal_p(other, trial);
    if (ok)
        mpfr_set(output, other, MPFR_RNDN);
finish:
    mpfr_clears(x, lower, upper, pi, period, square, power, sum, term, zeta, scratch,
                quarter, error, other, trial, (mpfr_ptr)0);
    return ok;
}

/* Direct normalised powers retain every term, rather than sharing the native backward polynomial.
 * Each reduced squared norm is below1/4. The geometric remainder after the independent stopping
 * threshold is below2^(-q-20); rounded zeta values and O(q) MPC operations fit q^2*2^(40-q). */
static bool complex_series(mpc_ptr result, mpc_srcptr z, bool endpoint, mpfr_srcptr pi, size_t q,
                            mpfr_ptr log_top)
{
    mpc_t ratio, square, power, sum, term;
    mpc_init2(ratio, q);
    mpc_init2(square, q);
    mpc_init2(power, q);
    mpc_init2(sum, q);
    mpc_init2(term, q);
    mpfr_t zeta, quarter, factor, magnitude, period;
    mpfr_inits2(q, zeta, quarter, factor, magnitude, period, (mpfr_ptr)0);
    mpfr_mul_2ui(period, pi, endpoint ? 0 : 1, MPFR_RNDN);
    mpc_div_fr(ratio, z, period, MPC_RNDNN);
    mpc_sqr(square, ratio, MPC_RNDNN);
    mpc_set(power, square, MPC_RNDNN);
    if (endpoint) {
        mpfr_const_log2(mpc_realref(sum), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(sum), 1);
    } else {
        mpc_log(sum, z, MPC_RNDNN);
        mpc_abs(log_top, sum, MPFR_RNDN);
        mpc_ui_sub(sum, 1, sum, MPC_RNDNN);
    }
    mpfr_set_ui_2exp(quarter, 1, -2, MPFR_RNDN);
    bool ok = false;
    for (unsigned long index = 1; index <= q + 128; ++index) {
        mpfr_zeta_ui(zeta, 2 * index, MPFR_RNDN);
        if (endpoint) {
            mpfr_ui_sub(factor, 1, quarter, MPFR_RNDN);
            mpfr_mul(factor, factor, zeta, MPFR_RNDN);
        } else
            mpfr_mul_2ui(factor, zeta, 1, MPFR_RNDN);
        mpfr_div_ui(factor, factor, endpoint ? index : 2 * index, MPFR_RNDN);
        mpfr_div_ui(factor, factor, 2 * index + 1, MPFR_RNDN);
        mpc_mul_fr(term, power, factor, MPC_RNDNN);
        if (endpoint)
            mpc_sub(sum, sum, term, MPC_RNDNN);
        else
            mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_abs(magnitude, term, MPFR_RNDU);
        if (mpfr_zero_p(magnitude) || mpfr_get_exp(magnitude) < -(mpfr_exp_t)q - 24) {
            ok = true;
            break;
        }
        mpc_mul(power, power, square, MPC_RNDNN);
        mpfr_div_2ui(quarter, quarter, 2, MPFR_RNDN);
    }
    if (ok)
        mpc_mul(result, sum, z, MPC_RNDNN);
    mpc_clear(ratio);
    mpc_clear(square);
    mpc_clear(power);
    mpc_clear(sum);
    mpc_clear(term);
    mpfr_clears(zeta, quarter, factor, magnitude, period, (mpfr_ptr)0);
    return ok;
}

/* For y>=1, |exp(-y+i*x)|<1/2. Direct reciprocal-square powers have a geometric remainder
 * below2^(-q-32) at the independent degree. Reconstruction never calls a native dilogarithm. */
static void complex_outer(mpc_ptr result, mpc_srcptr z, mpfr_srcptr pi, bool exact_pi, size_t q)
{
    mpc_t w, power, sum, term;
    mpc_init2(w, q);
    mpc_init2(power, q);
    mpc_init2(sum, q);
    mpc_init2(term, q);
    if (mpfr_cmp_ui(mpc_imagref(z), 4 * q) > 0)
        mpc_set_ui(sum, 0, MPC_RNDNN);
    else {
        mpfr_neg(mpc_realref(w), mpc_imagref(z), MPFR_RNDN);
        mpfr_set(mpc_imagref(w), mpc_realref(z), MPFR_RNDN);
        mpc_exp(w, w, MPC_RNDNN);
        if (exact_pi)
            mpfr_set_zero(mpc_imagref(w), 1);
        mpc_set(power, w, MPC_RNDNN);
        mpc_set(sum, w, MPC_RNDNN);
        for (unsigned long index = 2; index <= q + 80; ++index) {
            mpc_mul(power, power, w, MPC_RNDNN);
            mpc_div_ui(term, power, index * index, MPC_RNDNN);
            mpc_add(sum, sum, term, MPC_RNDNN);
        }
    }
    mpfr_t gap, square, other;
    mpfr_inits2(q, gap, square, other, (mpfr_ptr)0);
    if (exact_pi)
        mpfr_set_zero(gap, 1);
    else
        mpfr_sub(gap, pi, mpc_realref(z), MPFR_RNDN);
    mpfr_mul(mpc_realref(result), gap, mpc_imagref(z), MPFR_RNDN);
    mpfr_div_2ui(mpc_realref(result), mpc_realref(result), 1, MPFR_RNDN);
    mpfr_add(mpc_realref(result), mpc_realref(result), mpc_imagref(sum), MPFR_RNDN);
    mpfr_sqr(square, gap, MPFR_RNDN);
    mpfr_sqr(other, mpc_imagref(z), MPFR_RNDN);
    mpfr_sub(square, square, other, MPFR_RNDN);
    mpfr_div_2ui(square, square, 2, MPFR_RNDN);
    mpfr_sqr(other, pi, MPFR_RNDN);
    mpfr_div_ui(other, other, 12, MPFR_RNDN);
    mpfr_sub(square, square, other, MPFR_RNDN);
    mpfr_sub(mpc_imagref(result), square, mpc_realref(sum), MPFR_RNDN);
    mpfr_clears(gap, square, other, (mpfr_ptr)0);
    mpc_clear(w);
    mpc_clear(power);
    mpc_clear(sum);
    mpc_clear(term);
}

/* Directed original capture and independent power tails join a generous component error window. */
bool test_clausen2_complex_reference(number2_t real, number2_t imaginary, size_t extra,
                                     mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    if (extra < 128 || mpfr_get_prec(output_real) != mpfr_get_prec(output_imaginary))
        return false;
    bool exact_pi = named(real, NUM2_PI);
    if (num2_is_zero(real) || named(real, NUM2_2PI) || num2_is_zero(imaginary))
        return false;
    mpfr_t preliminary[2];
    mpfr_inits2(64, preliminary[0], preliminary[1], (mpfr_ptr)0);
    mpfr_exp_t exponents[2] = {2, 0};
    bool ok = exact_pi || capture(real, preliminary[0], preliminary[1]);
    if (ok && !exact_pi)
        exponents[0] = mpfr_get_exp(preliminary[0]);
    ok = ok && capture(imaginary, preliminary[0], preliminary[1]);
    if (ok)
        exponents[1] = mpfr_get_exp(preliminary[0]);
    mpfr_clears(preliminary[0], preliminary[1], (mpfr_ptr)0);
    if (!ok || exponents[0] > 100000 || exponents[1] > 100000)
        return false;
    size_t q = 2 * (size_t)mpfr_get_prec(output_real) + extra;
    if (exponents[0] > 0)
        q += (size_t)exponents[0];
    if (exponents[1] > 0)
        q += 2 * (size_t)exponents[1];
    mpc_t z, argument, value;
    mpc_init2(z, q);
    mpc_init2(argument, q);
    mpc_init2(value, q);
    mpfr_t pi, period, lower, upper, radius, log_top, rounded[2];
    mpfr_inits2(q, pi, period, lower, upper, radius, log_top, (mpfr_ptr)0);
    mpfr_inits2(mpfr_get_prec(output_real), rounded[0], rounded[1], (mpfr_ptr)0);
    mpfr_set_ui(log_top, 1, MPFR_RNDN);
    mpfr_const_pi(pi, MPFR_RNDN);
    mpfr_mul_2ui(period, pi, 1, MPFR_RNDN);
    if (exact_pi)
        mpfr_set(mpc_realref(z), pi, MPFR_RNDN);
    else {
        ok = capture(real, lower, upper);
        mpfr_add(mpc_realref(z), lower, upper, MPFR_RNDN);
        mpfr_div_2ui(mpc_realref(z), mpc_realref(z), 1, MPFR_RNDN);
        mpfr_remainder(mpc_realref(z), mpc_realref(z), period, MPFR_RNDN);
    }
    ok = ok && capture(imaginary, lower, upper);
    if (!ok)
        goto finish;
    mpfr_add(mpc_imagref(z), lower, upper, MPFR_RNDN);
    mpfr_div_2ui(mpc_imagref(z), mpc_imagref(z), 1, MPFR_RNDN);
    bool reflect = mpfr_signbit(mpc_realref(z));
    if (reflect)
        mpc_neg(z, z, MPC_RNDNN);
    bool conjugate = mpfr_signbit(mpc_imagref(z));
    mpfr_abs(mpc_imagref(z), mpc_imagref(z), MPFR_RNDN);
    if (mpfr_cmp_ui(mpc_imagref(z), 1) >= 0)
        complex_outer(value, z, pi, exact_pi, q);
    else {
        bool endpoint = mpfr_cmp_ui(mpc_realref(z), 2) >= 0;
        mpc_set(argument, z, MPC_RNDNN);
        if (endpoint) {
            if (exact_pi)
                mpfr_set_zero(mpc_realref(argument), 1);
            else
                mpfr_sub(mpc_realref(argument), pi, mpc_realref(argument), MPFR_RNDN);
            mpfr_neg(mpc_imagref(argument), mpc_imagref(argument), MPFR_RNDN);
        }
        ok = complex_series(value, argument, endpoint, pi, q, log_top);
    }
    if (!ok)
        goto finish;
    if (conjugate)
        mpc_conj(value, value, MPC_RNDNN);
    if (reflect)
        mpc_neg(value, value, MPC_RNDNN);
    unsigned length = 64u - (unsigned)__builtin_clzll(q);
    mpfr_exp_t amplification = 1;
    if (!mpfr_zero_p(log_top) && mpfr_get_exp(log_top) > amplification)
        amplification = mpfr_get_exp(log_top);
    if (exponents[1] > amplification)
        amplification = exponents[1];
    mpfr_exp_t scale = exponents[0] > exponents[1] ? exponents[0] : exponents[1];
    if (scale > 0)
        scale = 0;
    mpfr_set_ui_2exp(radius, 1, scale + 64 + 2 * length + 2 * amplification - (mpfr_exp_t)q, MPFR_RNDU);
    for (unsigned c = 0; ok && c < 2; ++c) {
        if (!c && exact_pi) {
            mpfr_set_zero(rounded[0], 1);
            continue;
        }
        mpfr_srcptr part = c ? mpc_imagref(value) : mpc_realref(value);
        mpfr_sub(lower, part, radius, MPFR_RNDD);
        mpfr_add(upper, part, radius, MPFR_RNDU);
        mpfr_set(rounded[c], lower, MPFR_RNDN);
        mpfr_set_prec(period, mpfr_get_prec(output_real));
        mpfr_set(period, upper, MPFR_RNDN);
        ok = mpfr_equal_p(rounded[c], period);
    }
    if (ok) {
        mpfr_set(output_real, rounded[0], MPFR_RNDN);
        mpfr_set(output_imaginary, rounded[1], MPFR_RNDN);
    }
finish:
    mpc_clear(z);
    mpc_clear(argument);
    mpc_clear(value);
    mpfr_clears(pi, period, lower, upper, radius, log_top, rounded[0], rounded[1], (mpfr_ptr)0);
    return ok;
}
