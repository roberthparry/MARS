/**
 * @file invexpint_reference.c
 * @brief Independent widened-MPFR positive-root reference shared by inverse-integral tests and benchmarks.
 *
 * The candidate never calls this file. Independent reference budgets reconstruct each target and
 * advance clipped Newton steps until their residual correction is below 256 reference ulps.
 * More than 512 extra bits protect the final requested rounding from this stopping allowance.
 */
#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#define MARS_NUMBER2_INVEXPINT_REFERENCE_ACCESS
#include "invexpint_reference.h"

bool invexpint_reference(mpfr_ptr output, mpfr_srcptr source, bool complement, size_t working)
{
    mpfr_t target, x, prior, value, derivative, correction, temporary, euler;
    mpfr_inits2(working, target, x, prior, value, derivative, correction, temporary, euler, (mpfr_ptr)0);
    mpfr_set(target, source, MPFR_RNDN);
    mpfr_const_euler(euler, MPFR_RNDN);
    if ((complement && mpfr_cmp_ui(target, 1) >= 0) || (!complement && mpfr_sgn(target) < 0)) {
        if (complement)
            mpfr_neg(temporary, target, MPFR_RNDN);
        else
            mpfr_set(temporary, target, MPFR_RNDN);
        mpfr_sub(temporary, temporary, euler, MPFR_RNDN);
        mpfr_exp(x, temporary, MPFR_RNDN);
    } else if ((complement && mpfr_cmp_d(target, .25) < 0) || (!complement && mpfr_cmp_ui(target, 4) >= 0)) {
        mpfr_log(x, target, MPFR_RNDN);
        if (complement)
            mpfr_neg(x, x, MPFR_RNDN);
        mpfr_log(temporary, x, MPFR_RNDN);
        if (complement)
            mpfr_sub(x, x, temporary, MPFR_RNDN);
        else
            mpfr_add(x, x, temporary, MPFR_RNDN);
    } else
        mpfr_set_d(x, .5, MPFR_RNDN);
    bool stable = false;
    for (unsigned iteration = 0; iteration < 256; ++iteration) {
        mpfr_set(prior, x, MPFR_RNDN);
        if (complement)
            mpfr_neg(temporary, x, MPFR_RNDN);
        else
            mpfr_set(temporary, x, MPFR_RNDN);
        mpfr_eint(value, temporary, MPFR_RNDN);
        mpfr_exp(derivative, temporary, MPFR_RNDN);
        mpfr_div(derivative, derivative, x, MPFR_RNDN);
        if (complement) {
            mpfr_neg(value, value, MPFR_RNDN);
            mpfr_neg(derivative, derivative, MPFR_RNDN);
        }
        mpfr_sub(correction, value, target, MPFR_RNDN);
        mpfr_div(correction, correction, derivative, MPFR_RNDN);
        mpfr_div_2ui(temporary, x, 1, MPFR_RNDN);
        if (mpfr_cmpabs(correction, temporary) >= 0) {
            if (mpfr_signbit(correction))
                mpfr_neg(temporary, temporary, MPFR_RNDN);
            mpfr_set(correction, temporary, MPFR_RNDN);
        }
        mpfr_sub(x, x, correction, MPFR_RNDN);
        if (mpfr_sgn(x) <= 0 || !mpfr_number_p(x))
            break;
        if (mpfr_equal_p(x, prior) || mpfr_zero_p(correction) ||
            mpfr_get_exp(correction) < mpfr_get_exp(x) - (mpfr_exp_t)working + 8) {
            stable = true;
            break;
        }
    }
    if (stable)
        mpfr_set(output, x, MPFR_RNDN);
    mpfr_clears(target, x, prior, value, derivative, correction, temporary, euler, (mpfr_ptr)0);
    return stable;
}
