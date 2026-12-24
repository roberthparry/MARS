/**
 * @file lambert_sum_reference.c
 * @brief Independent original-source ascending Lambert-sum references for ordinary tests and timings.
 *
 * Complete stored source coordinates enter MPFR/MPC before evaluation. Ascending polylogarithm
 * powers and direct finite sections never reuse candidate coefficients or results. Rational one-term
 * midpoint identities use exact independent arithmetic. Every fixture is checked at two wider budgets;
 * no reference implementation or source layout enters the numerical archive.
 */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "lambert_sum_reference.h"

/* On the fixture disk, ascending powers are independent of the candidate's rational/logarithmic kernels. */
static bool polylog(mpc_ptr output, mpc_srcptr source, int order, bool cartesian, size_t working)
{
    mpc_t power, term, sum, denominator;
    mpc_init2(power, working); mpc_init2(term, working); mpc_init2(sum, working); mpc_init2(denominator, working);
    mpfr_t integer, magnitude, threshold;
    mpfr_inits2(working, integer, magnitude, threshold, (mpfr_ptr)0);
    mpc_set(power, source, MPC_RNDNN); mpc_set_ui(sum, 0, MPC_RNDNN);
    mpfr_set_ui_2exp(threshold, 1, 32 - (mpfr_exp_t)working, MPFR_RNDN);
    bool ok = false;
    if (!order || order == -1) {
        mpc_ui_sub(denominator, 1, source, MPC_RNDNN);
        if (order == -1) mpc_sqr(denominator, denominator, MPC_RNDNN);
        mpc_div(sum, source, denominator, MPC_RNDNN); ok = true;
    } else if (order == 1) {
        mpc_set(term, source, MPC_RNDNN);
        if (!cartesian && mpfr_zero_p(mpc_imagref(term))) mpfr_set_zero(mpc_imagref(term), -1);
        mpc_ui_sub(denominator, 1, term, MPC_RNDNN);
        mpc_log(sum, denominator, MPC_RNDNN); mpc_neg(sum, sum, MPC_RNDNN); ok = true;
    } else if (order >= 2 && mpfr_cmp_ui(mpc_realref(source), 1) == 0 && mpfr_zero_p(mpc_imagref(source))) {
        mpfr_zeta_ui(mpc_realref(sum), (unsigned)order, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(sum), 1);
        ok = true;
    } else {
        mpc_abs(magnitude, source, MPFR_RNDU);
        if (mpfr_cmp_d(magnitude, .75) > 0) goto done;
        for (unsigned k = 1; k < 100000; ++k) {
            mpfr_ui_pow_ui(integer, k, (unsigned)abs(order), MPFR_RNDN);
            if (order < 0) mpc_mul_fr(term, power, integer, MPC_RNDNN);
            else mpc_div_fr(term, power, integer, MPC_RNDNN);
            mpc_add(sum, sum, term, MPC_RNDNN); mpc_abs(magnitude, term, MPFR_RNDU);
            /* On |w|<=3/4, k>8*degree makes the negative-order term ratio at most
             * (3/4)*(1+1/k)^degree<7/8. Eight last terms bound the remaining tail;
             * the reference retains32 extra termination bits before final capture. */
            if (k > 8 * (unsigned)(order < 0 ? -order : 0) + 16 &&
                mpfr_less_p(magnitude, threshold)) { ok = true; break; }
            mpc_mul(power, power, source, MPC_RNDNN);
        }
    }
    if (ok) mpc_set(output, sum, MPC_RNDNN);
done:
    mpc_clear(power); mpc_clear(term); mpc_clear(sum); mpc_clear(denominator);
    mpfr_clears(integer, magnitude, threshold, (mpfr_ptr)0);
    return ok;
}

/* Compare independently wider original-source evaluations before accepting a fixture's final rounding. */
bool test_lambert_sum_reference(const number2_t inputs[3], unsigned weight, int order, size_t count,
                                bool cartesian, size_t extra, mpfr_ptr real, mpfr_ptr imaginary)
{
    if (!inputs || !real || !imaginary || real == imaginary || extra < 256 ||
        mpfr_get_prec(real) != mpfr_get_prec(imaginary) || weight > 64 || order < -32 || order > 32 ||
        (count != SIZE_MAX && count > 100000) || extra > SIZE_MAX - (size_t)mpfr_get_prec(real)) {
        errno = EINVAL; return false;
    }
    if (!count || num2_is_zero(inputs[0])) {
        mpfr_set_zero(real, 1); mpfr_set_zero(imaginary, 1); return true;
    }
    if (num2_is_real(inputs[0]) && num2_is_zero(inputs[2]) && !weight && !order && count == 1) {
        mpq_t source, denominator, value;
        mpq_inits(source, denominator, value, NULL);
        bool ok = test_num2_to_q(inputs[0], source);
        if (ok) {
            mpq_set_ui(denominator, 1, 1); mpq_sub(denominator, denominator, source);
            ok = mpq_sgn(denominator) != 0;
            if (ok) {
                mpq_div(value, source, denominator); mpfr_set_q(real, value, MPFR_RNDN);
                mpfr_set_zero(imaginary, 1);
            }
        }
        mpq_clears(source, denominator, value, NULL);
        return ok;
    }
    size_t working = (size_t)mpfr_get_prec(real) + extra;
    mpc_t values[3], w, polynomial, li, term, sum, coordinate, initial;
    for (unsigned k = 0; k < 3; ++k) mpc_init2(values[k], working);
    mpc_init2(w, working); mpc_init2(polynomial, working); mpc_init2(li, working); mpc_init2(term, working);
    mpc_init2(sum, working); mpc_init2(coordinate, working); mpc_init2(initial, working);
    bool ok = true;
    for (unsigned k = 0; k < 3; ++k) {
        number2_t r = num2_real_part(inputs[k]), i = num2_imag_part(inputs[k]);
        ok = ok && test_num2_real_to_mpfr(r, mpc_realref(values[k])) &&
                   test_num2_real_to_mpfr(i, mpc_imagref(values[k]));
        num2_destroy(&r); num2_destroy(&i);
    }
    if (!mpfr_zero_p(mpc_imagref(values[1])) || mpfr_cmp_ui(mpc_realref(values[1]), 1)) {
        mpc_pow(initial, values[1], values[2], MPC_RNDNN); mpc_mul(w, values[0], initial, MPC_RNDNN);
    } else {
        /* q=1 leaves the original polylogarithm argument unchanged, including its explicit
         * signed cut bank. Multiplication by a constructed1+0i would erase a negative zero. */
        mpc_set(w, values[0], MPC_RNDNN);
    }
    mpc_set(coordinate, values[2], MPC_RNDNN); mpc_set_ui(sum, 0, MPC_RNDNN);
    mpfr_t magnitude, threshold, sum_size;
    mpfr_inits2(working, magnitude, threshold, sum_size, (mpfr_ptr)0);
    bool infinite = count == SIZE_MAX, finished = !count;
    size_t limit = infinite ? 10000 : count;
    for (size_t n = 0; ok && n < limit; ++n) {
        ok = polylog(li, w, order, cartesian, working);
        if (!ok) break;
        mpc_pow_ui(polynomial, coordinate, weight, MPC_RNDNN);
        mpc_mul(term, polynomial, li, MPC_RNDNN); mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_abs(magnitude, term, MPFR_RNDU);
        mpc_abs(sum_size, sum, MPFR_RNDD);
        mpfr_mul_2si(threshold, sum_size, 64 - (mpfr_exp_t)working, MPFR_RNDD);
        /* Infinite fixtures have |q|<=1/2. After n>4*weight+16, the
         * remaining positive envelope is below four times this independent term bound. */
        if ((infinite && n > 4 * weight + 16 && mpfr_less_p(magnitude, threshold)) || (!infinite && n + 1 == count)) {
            finished = true; break;
        }
        if (!mpfr_zero_p(mpc_imagref(values[1])) || mpfr_cmp_ui(mpc_realref(values[1]), 1))
            mpc_mul(w, w, values[1], MPC_RNDNN);
        mpc_add_ui(coordinate, coordinate, 1, MPC_RNDNN);
    }
    ok = ok && finished;
    if (ok) { mpfr_set(real, mpc_realref(sum), MPFR_RNDN); mpfr_set(imaginary, mpc_imagref(sum), MPFR_RNDN); }
    for (unsigned k = 0; k < 3; ++k) mpc_clear(values[k]);
    mpc_clear(w); mpc_clear(polynomial); mpc_clear(li); mpc_clear(term); mpc_clear(sum);
    mpc_clear(coordinate); mpc_clear(initial); mpfr_clears(magnitude, threshold, sum_size, (mpfr_ptr)0);
    return ok;
}
