/**
 * @file expint_reference.c
 * @brief Independent MPC entire-series Ei/E1 references for native tests and timings.
 *
 * Both budgets reconstruct all stored Cartesian input bits before evaluation. The native candidate
 * never calls this file or receives its coefficients. Real axes follow the documented real principal
 * value, while non-real inputs retain the logarithm's principal cut.
 */
#include <limits.h>
#include <mpc.h>
#include <mpfr.h>

#include "expint_reference.h"

static bool reference(mpc_ptr output, mpc_srcptr input, unsigned extra, bool complement)
{
    if (extra < 128)
        return false;
    mpfr_prec_t precision = mpc_get_prec(output) + extra;
    mpc_t source, term, sum, contribution, logarithm;
    mpc_init2(source, precision);
    mpc_init2(term, precision);
    mpc_init2(sum, precision);
    mpc_init2(contribution, precision);
    mpc_init2(logarithm, precision);
    mpfr_t euler;
    mpfr_init2(euler, precision);
    if (complement)
        mpc_neg(source, input, MPC_RNDNN);
    else
        mpc_set(source, input, MPC_RNDNN);
    bool ok = false;
    if (mpfr_zero_p(mpc_imagref(source))) {
        mpfr_eint(mpc_realref(sum), mpc_realref(source), MPFR_RNDN);
        if (complement)
            mpfr_neg(mpc_realref(sum), mpc_realref(sum), MPFR_RNDN);
        bool negative = mpfr_sgn(mpc_realref(input)) < 0;
        if (complement)
            negative = !negative;
        if (mpfr_signbit(mpc_imagref(input)))
            negative = !negative;
        mpfr_set_zero(mpc_imagref(sum), negative ? -1 : 1);
        mpc_set(output, sum, MPC_RNDNN);
        ok = mpfr_number_p(mpc_realref(sum));
        goto finish;
    }
    mpc_set(term, source, MPC_RNDNN);
    mpc_set(sum, term, MPC_RNDNN);
    for (unsigned index = 2; index <= 100000; ++index) {
        mpc_mul(term, term, source, MPC_RNDNN);
        mpc_div_ui(term, term, index, MPC_RNDNN);
        mpc_div_ui(contribution, term, index, MPC_RNDNN);
        mpc_add(sum, sum, contribution, MPC_RNDNN);
        mpfr_exp_t real_top = mpfr_zero_p(mpc_realref(term)) ? LONG_MIN : mpfr_get_exp(mpc_realref(term));
        mpfr_exp_t imaginary_top = mpfr_zero_p(mpc_imagref(term)) ? LONG_MIN : mpfr_get_exp(mpc_imagref(term));
        if (index >= 256 && real_top < -precision - 64 && imaginary_top < -precision - 64) {
            mpc_log(logarithm, input, MPC_RNDNN);
            mpfr_const_euler(euler, MPFR_RNDN);
            mpc_add_fr(sum, sum, euler, MPC_RNDNN);
            mpc_add(sum, sum, logarithm, MPC_RNDNN);
            if (complement)
                mpc_neg(output, sum, MPC_RNDNN);
            else
                mpc_set(output, sum, MPC_RNDNN);
            ok = true;
            break;
        }
    }
finish:
    mpc_clear(source);
    mpc_clear(term);
    mpc_clear(sum);
    mpc_clear(contribution);
    mpc_clear(logarithm);
    mpfr_clear(euler);
    return ok;
}

/* Keep each reference budget independent while sharing the entire-series oracle. */
bool expint_Ei_reference(mpc_ptr output, mpc_srcptr input, unsigned extra)
{
    return reference(output, input, extra, false);
}

/* The principal logarithm at the original argument independently determines E1's non-real branch. */
bool expint_E1_reference(mpc_ptr output, mpc_srcptr input, unsigned extra)
{
    return reference(output, input, extra, true);
}
