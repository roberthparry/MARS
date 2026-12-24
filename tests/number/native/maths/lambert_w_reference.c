/**
 * @file lambert_w_reference.c
 * @brief Widened-MPFR Halley reference for native real Lambert branch tests and benchmarks.
 *
 * Independently owned high-precision state performs cubic corrections. Test callers compare two
 * separately widened final roundings; native implementations never call or retain this reference.
 */
#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#define MARS_NUMBER2_LAMBERT_REFERENCE_ACCESS
#include "lambert_w_reference.h"

/* Perform a reference-only cubic iteration at the caller's independently selected work budget. */
bool lambert_w_reference(mpfr_ptr output, mpfr_srcptr source, bool lower, size_t working, size_t cancellation)
{
    if (!mpfr_number_p(source) || working <= cancellation + 64 || (lower && mpfr_sgn(source) >= 0))
        return false;
    mpfr_t z, w, exponential, value, slope, temporary, correction, prior;
    mpfr_inits2(working, z, w, exponential, value, slope, temporary, correction, prior, (mpfr_ptr)0);
    mpfr_set(z, source, MPFR_RNDN);
    bool ok = true;
    if (mpfr_zero_p(z)) {
        mpfr_set(output, z, MPFR_RNDN);
        goto finish;
    }
    if (mpfr_sgn(z) < 0) {
        mpfr_set_ui(temporary, 1, MPFR_RNDN);
        mpfr_exp(temporary, temporary, MPFR_RNDN);
        mpfr_mul(temporary, temporary, z, MPFR_RNDN);
        mpfr_add_ui(temporary, temporary, 1, MPFR_RNDN);
        if (mpfr_sgn(temporary) <= 0) {
            ok = false;
            goto finish;
        }
        if (mpfr_cmp_d(temporary, .25) < 0) {
            mpfr_mul_2ui(temporary, temporary, 1, MPFR_RNDN);
            mpfr_sqrt(w, temporary, MPFR_RNDN);
            if (lower)
                mpfr_neg(w, w, MPFR_RNDN);
            mpfr_sub_ui(w, w, 1, MPFR_RNDN);
        } else if (lower) {
            mpfr_neg(w, z, MPFR_RNDN);
            mpfr_log(w, w, MPFR_RNDN);
            mpfr_neg(temporary, w, MPFR_RNDN);
            mpfr_log(temporary, temporary, MPFR_RNDN);
            mpfr_sub(w, w, temporary, MPFR_RNDN);
        } else
            mpfr_set(w, z, MPFR_RNDN);
    } else if (mpfr_cmp_d(z, .5) < 0)
        mpfr_set(w, z, MPFR_RNDN);
    else {
        mpfr_log1p(w, z, MPFR_RNDN);
        if (mpfr_cmp_ui(w, 1) > 0) {
            mpfr_log(temporary, w, MPFR_RNDN);
            mpfr_sub(w, w, temporary, MPFR_RNDN);
        }
    }
    ok = false;
    for (unsigned iteration = 0; iteration < 256; ++iteration) {
        mpfr_set(prior, w, MPFR_RNDN);
        mpfr_exp(exponential, w, MPFR_RNDN);
        mpfr_mul(value, w, exponential, MPFR_RNDN);
        mpfr_sub(value, value, z, MPFR_RNDN);
        mpfr_add_ui(slope, w, 1, MPFR_RNDN);
        mpfr_mul(slope, slope, exponential, MPFR_RNDN);
        mpfr_add_ui(temporary, w, 2, MPFR_RNDN);
        mpfr_mul(temporary, temporary, value, MPFR_RNDN);
        mpfr_add_ui(correction, w, 1, MPFR_RNDN);
        mpfr_mul_2ui(correction, correction, 1, MPFR_RNDN);
        mpfr_div(temporary, temporary, correction, MPFR_RNDN);
        mpfr_sub(slope, slope, temporary, MPFR_RNDN);
        mpfr_div(correction, value, slope, MPFR_RNDN);
        mpfr_sub(w, w, correction, MPFR_RNDN);
        if (!mpfr_number_p(w))
            break;
        if (mpfr_equal_p(w, prior) || mpfr_zero_p(correction) ||
            mpfr_get_exp(correction) < mpfr_get_exp(w) - (mpfr_exp_t)(working - cancellation) + 16) {
            mpfr_set(output, w, MPFR_RNDN);
            ok = true;
            break;
        }
    }
finish:
    mpfr_clears(z, w, exponential, value, slope, temporary, correction, prior, (mpfr_ptr)0);
    return ok;
}
