/**
 * @file error_inverse_reference.c
 * @brief Independent bracketed-MPFR inverse-error oracle for local developer checks.
 *
 * Global bracketing and Newton corrections are separate from native Halley iteration and its
 * residual certificate. Two wider restarted budgets establish the fixture's expected rounding.
 * This source links only into reference executables, never the native numerical archive.
 */
#include <stdbool.h>
#include <mpfr.h>

#define MARS_ERROR_INVERSE_REFERENCE_ACCESS
#include "error_inverse_reference.h"

/* Maintain an independent monotone bracket and assign the caller's destination only on success. */
bool error_inverse_reference(mpfr_ptr output, mpfr_srcptr target, bool complement, unsigned extra)
{
    mpfr_prec_t precision = mpfr_get_prec(output) + extra;
    mpfr_t q, lower, upper, point, forward, derivative, residual, next, scratch, constant, correction;
    mpfr_inits2(precision, q, lower, upper, point, forward, derivative, residual, next, scratch,
                constant, correction, (mpfr_ptr)0);
    bool negative = complement ? mpfr_cmp_ui(target, 1) > 0 : mpfr_signbit(target);
    mpfr_abs(q, target, MPFR_RNDN);
    if (complement && negative)
        mpfr_ui_sub(q, 2, q, MPFR_RNDN);
    bool tail = complement ? mpfr_cmp_d(q, .5) <= 0 : mpfr_cmp_d(q, .5) > 0;
    if (mpfr_cmp_d(q, .5) > 0)
        mpfr_ui_sub(q, 1, q, MPFR_RNDN);
    bool accepted = false;
    if (mpfr_zero_p(q)) {
        if (tail)
            mpfr_set_inf(output, negative ? -1 : 1);
        else
            mpfr_set_zero(output, negative ? -1 : 1);
        accepted = true;
        goto finish;
    }
    mpfr_set_zero(lower, 1);
    if (tail) {
        mpfr_log(upper, q, MPFR_RNDN);
        mpfr_neg(upper, upper, MPFR_RNDN);
        mpfr_sqrt(upper, upper, MPFR_RNDN);
        mpfr_add_ui(upper, upper, 1, MPFR_RNDN);
    } else
        mpfr_set_ui(upper, 1, MPFR_RNDN);
    mpfr_div_2ui(point, upper, 1, MPFR_RNDN);
    mpfr_const_pi(constant, MPFR_RNDN);
    mpfr_sqrt(constant, constant, MPFR_RNDN);
    mpfr_ui_div(constant, 2, constant, MPFR_RNDN);
    if (!tail)
        mpfr_div(point, q, constant, MPFR_RNDN);
    for (unsigned iteration = 0; iteration < 256; ++iteration) {
        if (tail)
            mpfr_erfc(forward, point, MPFR_RNDN);
        else
            mpfr_erf(forward, point, MPFR_RNDN);
        mpfr_sub(residual, forward, q, MPFR_RNDN);
        if (mpfr_zero_p(residual)) {
            accepted = true;
            break;
        }
        bool above = mpfr_sgn(residual) > 0;
        mpfr_set(above != tail ? upper : lower, point, MPFR_RNDN);
        mpfr_sqr(derivative, point, MPFR_RNDN);
        mpfr_neg(derivative, derivative, MPFR_RNDN);
        mpfr_exp(derivative, derivative, MPFR_RNDN);
        mpfr_mul(derivative, derivative, constant, MPFR_RNDN);
        if (tail)
            mpfr_neg(derivative, derivative, MPFR_RNDN);
        mpfr_div(correction, residual, derivative, MPFR_RNDN);
        mpfr_sub(next, point, correction, MPFR_RNDN);
        if (mpfr_equal_p(next, point)) {
            accepted = true;
            break;
        }
        bool inside = mpfr_cmp(next, lower) > 0 && mpfr_cmp(next, upper) < 0;
        if (inside && tail && iteration < 16) {
            mpfr_sub(scratch, upper, lower, MPFR_RNDN);
            mpfr_div_2ui(scratch, scratch, 4, MPFR_RNDN);
            mpfr_add(forward, lower, scratch, MPFR_RNDN);
            mpfr_sub(derivative, upper, scratch, MPFR_RNDN);
            inside = mpfr_cmp(next, forward) > 0 && mpfr_cmp(next, derivative) < 0;
        }
        if (!inside) {
            mpfr_add(next, lower, upper, MPFR_RNDN);
            mpfr_div_2ui(next, next, 1, MPFR_RNDN);
        }
        if (mpfr_equal_p(next, point)) {
            accepted = true;
            break;
        }
        mpfr_set(point, next, MPFR_RNDN);
    }
    if (accepted) {
        if (negative)
            mpfr_neg(point, point, MPFR_RNDN);
        mpfr_set(output, point, MPFR_RNDN);
    }
finish:
    mpfr_clears(q, lower, upper, point, forward, derivative, residual, next, scratch, constant,
                correction, (mpfr_ptr)0);
    return accepted;
}
