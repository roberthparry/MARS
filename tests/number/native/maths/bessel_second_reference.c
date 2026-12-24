/**
 * @file bessel_second_reference.c
 * @brief Independent widened MPFR/MPC references for principal Bessel Y and K.
 *
 * Positive-real integer Y uses MPFR directly. Cartesian integer cases accumulate exact rational
 * harmonic coefficients with independent MPC series and finite-polynomial work. Other orders use
 * the existing independent J/I oracle or finite half-order identities. Native Y/K values never
 * contribute to reference results; all work remains outside measured numerical calls.
 */
#include <limits.h>
#include <math.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "bessel_reference.h"

static bool capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = test_num2_real_to_mpfr(real, mpc_realref(output)) &&
              test_num2_real_to_mpfr(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

static bool integer_reference(mpc_ptr output, unsigned long order, mpc_srcptr z, bool modified, size_t working)
{
    mpc_t half, square, coefficient, term, sum, weighted, contribution, back, polynomial, logarithm, answer;
    mpc_init2(half, working); mpc_init2(square, working); mpc_init2(coefficient, working);
    mpc_init2(term, working); mpc_init2(sum, working); mpc_init2(weighted, working);
    mpc_init2(contribution, working); mpc_init2(back, working); mpc_init2(polynomial, working);
    mpc_init2(logarithm, working); mpc_init2(answer, working);
    mpfr_t scalar, norm, threshold, qnorm, temporary;
    mpfr_inits2(working, scalar, norm, threshold, qnorm, temporary, (mpfr_ptr)0);
    mpq_t harmonic, increment;
    mpq_inits(harmonic, increment, NULL);
    bool complete = false;
    mpc_div_2ui(half, z, 1, MPC_RNDNN);
    mpc_sqr(square, half, MPC_RNDNN);
    if (!modified) mpc_neg(square, square, MPC_RNDNN);
    mpc_pow_ui(coefficient, half, order, MPC_RNDNN);
    mpfr_fac_ui(scalar, order, MPFR_RNDN);
    mpc_div_fr(coefficient, coefficient, scalar, MPC_RNDNN);
    mpc_set(term, coefficient, MPC_RNDNN); mpc_set(sum, coefficient, MPC_RNDNN);
    for (unsigned long j = 1; j <= order; ++j) {
        mpq_set_ui(increment, 1, j); mpq_add(harmonic, harmonic, increment);
    }
    mpfr_set_q(scalar, harmonic, MPFR_RNDN);
    mpc_mul_fr(weighted, coefficient, scalar, MPC_RNDNN);
    mpc_abs(qnorm, square, MPFR_RNDU);
    for (unsigned long k = 1; k <= 50000; ++k) {
        unsigned long denominator = k * (k + order);
        mpc_mul(term, term, square, MPC_RNDNN);
        mpc_div_ui(term, term, denominator, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
        mpq_set_ui(increment, order + 2 * k, denominator);
        mpq_add(harmonic, harmonic, increment);
        mpfr_set_q(scalar, harmonic, MPFR_RNDN);
        mpc_mul_fr(contribution, term, scalar, MPC_RNDNN);
        mpc_add(weighted, weighted, contribution, MPC_RNDNN);
        if (k < 64 || mpfr_cmp_ui(qnorm, (k + 1) * (k + 1 + order) / 8) > 0) continue;
        mpc_abs(norm, contribution, MPFR_RNDU);
        mpc_abs(threshold, sum, MPFR_RNDD); mpc_abs(temporary, weighted, MPFR_RNDD);
        if (mpfr_cmp(threshold, temporary) < 0) mpfr_set(threshold, temporary, MPFR_RNDD);
        if (mpfr_cmp_ui(threshold, 1) < 0) mpfr_set_ui(threshold, 1, MPFR_RNDN);
        mpfr_mul_2si(threshold, threshold, -(long)working + 16, MPFR_RNDD);
        if (mpfr_number_p(norm) && mpfr_cmp(norm, threshold) < 0) { complete = true; break; }
    }
    if (complete) {
        mpc_set(back, coefficient, MPC_RNDNN); mpc_set_ui(polynomial, 0, MPC_RNDNN);
        for (unsigned long r = 1; r <= order; ++r) {
            long multiplier = r == 1 ? (long)order : -(long)(r - 1) * (long)(order - r + 1);
            mpc_mul_si(back, back, multiplier, MPC_RNDNN);
            mpc_div(back, back, square, MPC_RNDNN);
            mpc_add(polynomial, polynomial, back, MPC_RNDNN);
        }
        mpc_log(logarithm, half, MPC_RNDNN);
        mpfr_const_euler(scalar, MPFR_RNDN);
        mpc_add_fr(logarithm, logarithm, scalar, MPC_RNDNN);
        mpc_mul(answer, logarithm, sum, MPC_RNDNN);
        mpc_mul_2ui(answer, answer, 1, MPC_RNDNN);
        mpc_sub(answer, answer, weighted, MPC_RNDNN);
        mpc_add(answer, answer, polynomial, MPC_RNDNN);
        if (modified) {
            mpc_div_2ui(answer, answer, 1, MPC_RNDNN);
            if (!(order & 1)) mpc_neg(answer, answer, MPC_RNDNN);
        } else {
            mpfr_const_pi(scalar, MPFR_RNDN);
            mpc_div_fr(answer, answer, scalar, MPC_RNDNN);
        }
        complete = mpfr_number_p(mpc_realref(answer)) && mpfr_number_p(mpc_imagref(answer));
        if (complete) mpc_set(output, answer, MPC_RNDNN);
    }
    mpq_clears(harmonic, increment, NULL);
    mpfr_clears(scalar, norm, threshold, qnorm, temporary, (mpfr_ptr)0);
    mpc_clear(half); mpc_clear(square); mpc_clear(coefficient); mpc_clear(term); mpc_clear(sum);
    mpc_clear(weighted); mpc_clear(contribution); mpc_clear(back); mpc_clear(polynomial);
    mpc_clear(logarithm); mpc_clear(answer);
    return complete;
}

static bool half_k_reference(mpc_ptr output, long twice, mpc_srcptr z, size_t working)
{
    unsigned long magnitude = twice < 0 ? 0ul - (unsigned long)twice : (unsigned long)twice;
    unsigned long degree = (magnitude - 1) / 2;
    mpc_t term, sum, denominator, root, normaliser, exponential;
    mpc_init2(term, working); mpc_init2(sum, working); mpc_init2(denominator, working);
    mpc_init2(root, working); mpc_init2(normaliser, working); mpc_init2(exponential, working);
    mpfr_t scale;
    mpfr_init2(scale, working);
    mpc_set_ui(term, 1, MPC_RNDNN); mpc_set_ui(sum, 1, MPC_RNDNN);
    for (unsigned long k = 1; k <= degree; ++k) {
        mpc_mul_ui(term, term, (degree + k) * (degree - k + 1), MPC_RNDNN);
        mpc_mul_ui(denominator, z, 2 * k, MPC_RNDNN);
        mpc_div(term, term, denominator, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
    }
    mpfr_const_pi(scale, MPFR_RNDN); mpfr_div_2ui(scale, scale, 1, MPFR_RNDN);
    mpfr_sqrt(scale, scale, MPFR_RNDN);
    mpc_sqrt(root, z, MPC_RNDNN); mpc_set_fr(normaliser, scale, MPC_RNDNN);
    mpc_div(normaliser, normaliser, root, MPC_RNDNN);
    mpc_neg(exponential, z, MPC_RNDNN); mpc_exp(exponential, exponential, MPC_RNDNN);
    mpc_mul(output, normaliser, exponential, MPC_RNDNN); mpc_mul(output, output, sum, MPC_RNDNN);
    bool ok = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output));
    mpfr_clear(scale);
    mpc_clear(term); mpc_clear(sum); mpc_clear(denominator); mpc_clear(root); mpc_clear(normaliser); mpc_clear(exponential);
    return ok;
}

/* Independent source captures, two distinct guard budgets and separate engines precede candidate work. */
bool test_bessel_second_reference(number2_t order, number2_t argument, bool modified, size_t guard, mpc_ptr output)
{
    if (!output || !guard || guard > 32768) return false;
    number2_t re = num2_real_part(argument), im = num2_imag_part(argument);
    double size = fabs(num2_to_double(re)) + fabs(num2_to_double(im));
    num2_destroy(&re); num2_destroy(&im);
    if (!isfinite(size) || size > 2000) return false;
    size_t working = (size_t)mpc_get_prec(output) + guard + 512 + (size_t)ceil(4 * size);
    if (working > 131072) return false;
    mpc_t nu, z, a, b, sine, cosine, phase, answer;
    mpc_init2(nu, working); mpc_init2(z, working); mpc_init2(a, working); mpc_init2(b, working);
    mpc_init2(sine, working); mpc_init2(cosine, working); mpc_init2(phase, working); mpc_init2(answer, working);
    mpfr_t pi, twice;
    mpfr_inits2(working, pi, twice, (mpfr_ptr)0);
    bool ok = capture(order, nu) && capture(argument, z), complete = false;
    bool real_order = ok && mpfr_zero_p(mpc_imagref(nu));
    bool integral = real_order && mpfr_integer_p(mpc_realref(nu)) && mpfr_fits_slong_p(mpc_realref(nu), MPFR_RNDN);
    long index = integral ? mpfr_get_si(mpc_realref(nu), MPFR_RNDN) : 0, half_index = 0;
    bool half = false;
    if (real_order && !integral) {
        mpfr_mul_2ui(twice, mpc_realref(nu), 1, MPFR_RNDN);
        half = mpfr_integer_p(twice) && mpfr_fits_slong_p(twice, MPFR_RNDN);
        if (half) { half_index = mpfr_get_si(twice, MPFR_RNDN); half = half_index % 2 != 0; }
    }
    if (ok && mpfr_zero_p(mpc_realref(z)) && mpfr_zero_p(mpc_imagref(z))) {
        complete = !modified && half && half_index < 0;
        if (complete) mpc_set_ui(answer, 0, MPC_RNDNN);
    } else if (ok && !modified && integral && mpfr_zero_p(mpc_imagref(z)) && mpfr_sgn(mpc_realref(z)) > 0) {
        mpfr_yn(mpc_realref(answer), index, mpc_realref(z), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(answer), 1); complete = true;
    } else if (ok && integral) {
        unsigned long magnitude = index < 0 ? 0ul - (unsigned long)index : (unsigned long)index;
        complete = magnitude <= 1000 && integer_reference(answer, magnitude, z, modified, working);
        if (complete && !modified && index < 0 && (magnitude & 1)) mpc_neg(answer, answer, MPC_RNDNN);
    } else if (ok && half && modified) complete = half_k_reference(answer, half_index, z, working);
    else if (ok) {
        number2_t opposite = num2_neg(order);
        if (half) {
            complete = num2_is_valid(opposite) && test_bessel_reference(opposite, argument, false, 128, answer);
            if (complete && (half_index % 4 + 4) % 4 == 1) mpc_neg(answer, answer, MPC_RNDNN);
        } else {
            complete = num2_is_valid(opposite) && test_bessel_reference(order, argument, modified, 128, a) &&
                       test_bessel_reference(opposite, argument, modified, 128, b);
            if (complete) {
                mpfr_const_pi(pi, MPFR_RNDN); mpc_mul_fr(phase, nu, pi, MPC_RNDNN);
                mpc_sin_cos(sine, cosine, phase, MPC_RNDNN, MPC_RNDNN);
                if (modified) {
                    mpc_sub(answer, b, a, MPC_RNDNN); mpc_div(answer, answer, sine, MPC_RNDNN);
                    mpc_mul_fr(answer, answer, pi, MPC_RNDNN); mpc_div_2ui(answer, answer, 1, MPC_RNDNN);
                } else {
                    mpc_mul(answer, cosine, a, MPC_RNDNN); mpc_sub(answer, answer, b, MPC_RNDNN);
                    mpc_div(answer, answer, sine, MPC_RNDNN);
                }
            }
        }
        num2_destroy(&opposite);
    }
    complete = complete && mpfr_number_p(mpc_realref(answer)) && mpfr_number_p(mpc_imagref(answer));
    if (complete) mpc_set(output, answer, MPC_RNDNN);
    mpc_clear(nu); mpc_clear(z); mpc_clear(a); mpc_clear(b); mpc_clear(sine); mpc_clear(cosine);
    mpc_clear(phase); mpc_clear(answer); mpfr_clears(pi, twice, (mpfr_ptr)0);
    return complete;
}
