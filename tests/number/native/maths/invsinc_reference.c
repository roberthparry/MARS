/**
 * @file invsinc_reference.c
 * @brief Widened-MPFR value/slope inversion independent of the native defect-series implementation.
 *
 * Explicit cancellation guards let ordinary sinpi/cospi resolve tiny defects. Two separately
 * widened calls establish final reference rounding; candidate iterations never use this code.
 */
#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#define MARS_NUMBER2_INVSINC_REFERENCE_ACCESS
#include "invsinc_reference.h"

bool invsinc_reference(mpfr_ptr output, mpfr_srcptr source, size_t working, size_t cancellation)
{
    if (mpfr_sgn(source) < 0 || mpfr_cmp_ui(source, 1) > 0 || working <= cancellation + 64)
        return false;
    if (mpfr_zero_p(source) || !mpfr_cmp_ui(source, 1)) {
        mpfr_set_ui(output, mpfr_zero_p(source), MPFR_RNDN);
        return true;
    }
    mpfr_t x, prior, target, value, slope, correction, angle, pi, temporary;
    mpfr_inits2(working, x, prior, target, value, slope, correction, angle, pi, temporary, (mpfr_ptr)0);
    mpfr_set(target, source, MPFR_RNDN);
    mpfr_const_pi(pi, MPFR_RNDN);
    if (mpfr_cmp_d(target, .5) > 0) {
        mpfr_ui_sub(x, 1, target, MPFR_RNDN);
        mpfr_mul_ui(x, x, 6, MPFR_RNDN);
        mpfr_sqrt(x, x, MPFR_RNDN);
        mpfr_div(x, x, pi, MPFR_RNDN);
    } else {
        mpfr_add_ui(x, target, 1, MPFR_RNDN);
        mpfr_ui_div(x, 1, x, MPFR_RNDN);
    }
    bool stable = false;
    for (unsigned iteration = 0; iteration < 256; ++iteration) {
        mpfr_set(prior, x, MPFR_RNDN);
        mpfr_mul(angle, pi, x, MPFR_RNDN);
        mpfr_sinpi(value, x, MPFR_RNDN);
        mpfr_div(value, value, angle, MPFR_RNDN);
        mpfr_cospi(slope, x, MPFR_RNDN);
        mpfr_sub(slope, slope, value, MPFR_RNDN);
        mpfr_div(slope, slope, x, MPFR_RNDN);
        mpfr_sub(correction, value, target, MPFR_RNDN);
        mpfr_div(correction, correction, slope, MPFR_RNDN);
        mpfr_div_2ui(temporary, x, 1, MPFR_RNDN);
        if (mpfr_cmpabs(correction, temporary) >= 0) {
            if (mpfr_signbit(correction))
                mpfr_neg(temporary, temporary, MPFR_RNDN);
            mpfr_set(correction, temporary, MPFR_RNDN);
        }
        mpfr_sub(x, x, correction, MPFR_RNDN);
        if (mpfr_cmp_ui(x, 1) > 0) {
            mpfr_add_ui(x, prior, 1, MPFR_RNDN);
            mpfr_div_2ui(x, x, 1, MPFR_RNDN);
        }
        if (mpfr_sgn(x) <= 0 || !mpfr_number_p(x))
            break;
        if (mpfr_equal_p(x, prior) || mpfr_zero_p(correction) ||
            mpfr_get_exp(correction) < mpfr_get_exp(x) - (mpfr_exp_t)(working - cancellation) + 8) {
            stable = true;
            break;
        }
    }
    if (stable)
        mpfr_set(output, x, MPFR_RNDN);
    mpfr_clears(x, prior, target, value, slope, correction, angle, pi, temporary, (mpfr_ptr)0);
    return stable;
}
