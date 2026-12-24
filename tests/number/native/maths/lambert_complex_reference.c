/**
 * @file lambert_complex_reference.c
 * @brief Independent MPC contraction reference for the complex principal Lambert germ near zero.
 *
 * Picard's map z*exp(-w) contracts the quarter disk by less than one quarter on the admitted source
 * rectangle. Aitken acceleration supplies faster trial points, but only the independently evaluated
 * fixed-point residual and contraction sum enclose the true root. Exact dyadic component endpoints
 * must agree at final rounding. Native candidate work uses cubic derivative refinement instead;
 * this executable support never supplies numerical implementation data.
 */
#include <limits.h>
#include <mpc.h>
#include <mpfr.h>

#define MARS_NUMBER2_LAMBERT_COMPLEX_REFERENCE_ACCESS
#include "lambert_complex_reference.h"

/* A contraction enclosure is independent of the candidate's derivative and cubic trial policy. */
bool lambert_complex_reference(mpc_ptr output, mpc_srcptr source, size_t working)
{
    mpfr_prec_t precision = mpc_get_prec(output);
    if (working < (size_t)precision + 64 || working > 65536 ||
        !mpfr_number_p(mpc_realref(source)) || !mpfr_number_p(mpc_imagref(source)) ||
        mpfr_cmp_d(mpc_realref(source), -.125) < 0 || mpfr_cmp_d(mpc_realref(source), .125) > 0 ||
        mpfr_cmp_d(mpc_imagref(source), -.125) < 0 || mpfr_cmp_d(mpc_imagref(source), .125) > 0)
        return false;
    mpc_t target, point, next, exponential, delta, second, denominator, proposal, result;
    mpc_init2(target, working);
    mpc_init2(point, working);
    mpc_init2(next, working);
    mpc_init2(exponential, working);
    mpc_init2(delta, working);
    mpc_init2(second, working);
    mpc_init2(denominator, working);
    mpc_init2(proposal, working);
    mpc_init2(result, precision);
    mpc_set(target, source, MPC_RNDNN);
    mpc_set_ui(point, 0, MPC_RNDNN);
    mpfr_t radius, lower, upper, norm, low_round, high_round;
    mpfr_inits2(working + 64, radius, lower, upper, norm, (mpfr_ptr)0);
    mpfr_inits2(precision, low_round, high_round, (mpfr_ptr)0);
    mpfr_exp_t scale = mpfr_zero_p(mpc_realref(target)) ? LONG_MIN : mpfr_get_exp(mpc_realref(target));
    mpfr_exp_t imaginary_scale = mpfr_zero_p(mpc_imagref(target)) ? LONG_MIN :
                                  mpfr_get_exp(mpc_imagref(target));
    if (imaginary_scale > scale)
        scale = imaginary_scale;
    bool ok = false;
    if (scale == LONG_MIN) {
        mpc_set(output, target, MPC_RNDNN);
        ok = true;
        goto finish;
    }
    for (size_t iteration = 0; iteration < working + 128; ++iteration) {
        mpc_neg(exponential, point, MPC_RNDNN);
        mpc_exp(exponential, exponential, MPC_RNDNN);
        mpc_mul(next, target, exponential, MPC_RNDNN);
        mpc_sub(delta, next, point, MPC_RNDNN);
        mpfr_exp_t difference = mpfr_zero_p(mpc_realref(delta)) ? LONG_MIN :
                                mpfr_get_exp(mpc_realref(delta));
        imaginary_scale = mpfr_zero_p(mpc_imagref(delta)) ? LONG_MIN : mpfr_get_exp(mpc_imagref(delta));
        if (imaginary_scale > difference)
            difference = imaginary_scale;
        /* Roundoff in each MPC exponential/product is bounded by 64 relative working ulps here.
         * The fixed-point residual has a 4/3 contraction sum. Separate norm and roundoff radii
         * receive one further power when combined; endpoint agreement alone decides acceptance. */
        mpfr_exp_t exponent = scale - (mpfr_exp_t)working + 16;
        if (difference != LONG_MIN && difference + 2 > exponent)
            exponent = difference + 2;
        mpfr_set_ui_2exp(radius, 1, exponent + 1, MPFR_RNDN);
        ok = true;
        for (unsigned component = 0; component < 2 && ok; ++component) {
            if (component && mpfr_zero_p(mpc_imagref(source))) {
                mpfr_set_zero(mpc_imagref(result), mpfr_signbit(mpc_imagref(source)) ? -1 : 1);
                continue;
            }
            mpfr_srcptr centre = component ? mpc_imagref(point) : mpc_realref(point);
            mpfr_sub(lower, centre, radius, MPFR_RNDD);
            mpfr_add(upper, centre, radius, MPFR_RNDU);
            mpfr_set(low_round, lower, MPFR_RNDN);
            mpfr_set(high_round, upper, MPFR_RNDN);
            ok = mpfr_equal_p(low_round, high_round);
            if (ok)
                mpfr_set(component ? mpc_imagref(result) : mpc_realref(result), low_round, MPFR_RNDN);
        }
        if (ok)
            break;
        /* Steffensen/Aitken acceleration is only a proposed next point. An escaped quarter
         * disk or a rounded zero denominator falls back to the ordinary contracting map. */
        mpc_neg(exponential, next, MPC_RNDNN);
        mpc_exp(exponential, exponential, MPC_RNDNN);
        mpc_mul(second, target, exponential, MPC_RNDNN);
        mpc_sub(denominator, second, next, MPC_RNDNN);
        mpc_sub(denominator, denominator, delta, MPC_RNDNN);
        bool accelerated = mpc_cmp_si(denominator, 0) != 0;
        if (accelerated) {
            mpc_sqr(exponential, delta, MPC_RNDNN);
            mpc_div(proposal, exponential, denominator, MPC_RNDNN);
            mpc_sub(proposal, point, proposal, MPC_RNDNN);
            accelerated = mpfr_number_p(mpc_realref(proposal)) && mpfr_number_p(mpc_imagref(proposal));
            if (accelerated) {
                mpc_abs(norm, proposal, MPFR_RNDU);
                accelerated = mpfr_cmp_d(norm, .25) < 0;
            }
        }
        mpc_set(point, accelerated ? proposal : next, MPC_RNDNN);
    }
    if (ok)
        mpc_set(output, result, MPC_RNDNN);
finish:
    mpfr_clears(radius, lower, upper, norm, low_round, high_round, (mpfr_ptr)0);
    mpc_clear(target);
    mpc_clear(point);
    mpc_clear(next);
    mpc_clear(exponential);
    mpc_clear(delta);
    mpc_clear(second);
    mpc_clear(denominator);
    mpc_clear(proposal);
    mpc_clear(result);
    return ok;
}
