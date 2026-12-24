/**
 * @file gamma_complex_reference.c
 * @brief Independent MPC Gamma compositions with zeta-derived Stirling coefficients and explicit branch sums.
 *
 * Each recurrence factor is logged independently, including negative-real factors. The reference
 * normalisation and coefficients are computed with MPFR pi, zeta and factorial operations instead of
 * Number2's native Bernoulli cache. Extra working bits and a separately reduced tail support paired
 * widening checks; every reference allocation is released and no candidate mathematics is called.
 */
#include <limits.h>
#include <stdint.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"

/* Compute at wider precision than either the requested reference or its retained tail. */
bool test_gamma_complex_reference(number2_t source, bool logarithmic, size_t guard, mpc_ptr output)
{
    if (!guard || guard > 65536 || !output || !num2_is_valid(source) || num2_is_real(source))
        return false;
    size_t target = (size_t)mpfr_get_prec(mpc_realref(output)), working = target + guard + 96;
    if (working > 131072)
        return false;
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    mpfr_t probe;
    mpfr_init2(probe, 64);
    bool probed = test_num2_real_to_mpfr(imaginary, probe);
    mpfr_exp_t exponent = probed && !mpfr_zero_p(probe) ? mpfr_get_exp(probe) : 0;
    mpfr_clear(probe);
    if (!probed || exponent < -60000) {
        num2_destroy(&real);
        num2_destroy(&imaginary);
        return false;
    }
    if (exponent < 0)
        working += 2 * (size_t)-exponent;
    if (working > 131072) {
        num2_destroy(&real);
        num2_destroy(&imaginary);
        return false;
    }
    mpc_t input, z, correction, term, inverse, square, power, sum, final;
    mpc_init2(input, working); mpc_init2(z, working); mpc_init2(correction, working);
    mpc_init2(term, working); mpc_init2(inverse, working); mpc_init2(square, working);
    mpc_init2(power, working); mpc_init2(sum, working); mpc_init2(final, working);
    mpfr_t pi, denominator, coefficient, factorial, zeta, norm;
    mpfr_inits2(working, pi, denominator, coefficient, factorial, zeta, norm, (mpfr_ptr)0);
    bool ok = test_num2_real_to_mpfr(real, mpc_realref(input)) &&
              test_num2_real_to_mpfr(imaginary, mpc_imagref(input));
    num2_destroy(&real);
    num2_destroy(&imaginary);
    if (!ok)
        goto finish;
    mpc_set(z, input, MPC_RNDNN);
    mpc_set_ui(correction, 0, MPC_RNDNN);
    unsigned long shift = 0, minimum = (unsigned long)working / 2 + 32;
    while (mpfr_cmp_ui(mpc_realref(z), minimum) < 0) {
        if (++shift > 100000) {
            ok = false;
            goto finish;
        }
        mpc_log(term, z, MPC_RNDNN);
        mpc_add(correction, correction, term, MPC_RNDNN);
        mpc_add_ui(z, z, 1, MPC_RNDNN);
    }
    mpc_log(term, z, MPC_RNDNN);
    mpc_set(sum, z, MPC_RNDNN);
    mpfr_sub_d(mpc_realref(sum), mpc_realref(sum), .5, MPFR_RNDN);
    mpc_mul(sum, sum, term, MPC_RNDNN);
    mpc_sub(sum, sum, z, MPC_RNDNN);
    mpfr_const_pi(pi, MPFR_RNDN);
    mpfr_mul_2ui(denominator, pi, 1, MPFR_RNDN);
    mpfr_log(coefficient, denominator, MPFR_RNDN);
    mpfr_div_2ui(coefficient, coefficient, 1, MPFR_RNDN);
    mpc_add_fr(sum, sum, coefficient, MPC_RNDNN);
    mpc_ui_div(inverse, 1, z, MPC_RNDNN);
    mpc_mul(square, inverse, inverse, MPC_RNDNN);
    mpc_set(power, inverse, MPC_RNDNN);
    bool converged = false;
    for (unsigned long index = 1; index < working; ++index) {
        mpfr_fac_ui(factorial, 2 * index - 2, MPFR_RNDN);
        mpfr_zeta_ui(zeta, 2 * index, MPFR_RNDN);
        mpfr_mul(coefficient, factorial, zeta, MPFR_RNDN);
        mpfr_mul_2ui(coefficient, coefficient, 1, MPFR_RNDN);
        mpfr_pow_ui(norm, denominator, 2 * index, MPFR_RNDN);
        mpfr_div(coefficient, coefficient, norm, MPFR_RNDN);
        if (!(index & 1))
            mpfr_neg(coefficient, coefficient, MPFR_RNDN);
        mpc_mul_fr(term, power, coefficient, MPC_RNDNN);
        mpc_abs(norm, term, MPFR_RNDU);
        mpfr_mul_2ui(norm, norm, index + 2, MPFR_RNDU);
        if (mpfr_zero_p(norm) || mpfr_get_exp(norm) < -(mpfr_exp_t)(target + guard + 32)) {
            converged = true;
            break;
        }
        mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_mul(power, power, square, MPC_RNDNN);
    }
    ok = converged;
    if (ok) {
        mpc_sub(final, sum, correction, MPC_RNDNN);
        if (!logarithmic)
            mpc_exp(final, final, MPC_RNDNN);
        ok = mpfr_number_p(mpc_realref(final)) && mpfr_number_p(mpc_imagref(final));
        if (ok)
            mpc_set(output, final, MPC_RNDNN);
    }
finish:
    mpfr_clears(pi, denominator, coefficient, factorial, zeta, norm, (mpfr_ptr)0);
    mpc_clear(input); mpc_clear(z); mpc_clear(correction); mpc_clear(term); mpc_clear(inverse);
    mpc_clear(square); mpc_clear(power); mpc_clear(sum); mpc_clear(final);
    return ok;
}
