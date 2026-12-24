/**
 * @file invexpint_complex_reference.c
 * @brief Independent MPC Newton roots for local complex Ei/E1 and principal inverse-Li checks.
 *
 * Original sources are reconstructed at each separately widened budget. MPFR supplies the real germ,
 * a distinct MPC entire series supplies forward values, and ordinary MPC exp supplies slopes.
 * Relative coordinate stopping and the independent guard budget protect tiny output components.
 * Newton steps are independently damped into the right half-plane; no native admission domain,
 * proposal, derivative enclosure or iteration state is used by this separate series reference.
 */
#include <limits.h>
#include <string.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "expint_reference.h"
#define MARS_NUMBER2_INVEXPINT_REFERENCE_ACCESS
#include "invexpint_reference.h"
#include "invexpint_complex_reference.h"

static bool original(number2_t value, mpfr_ptr output)
{
    const char *name = num2_is_exact(value) ? NULL : num2_constant_name(value);
    if (!name) return test_num2_snapshot_to_mpfr(value, output);
    if (!strcmp(name, num2_constant_name(NUM2_PI))) mpfr_const_pi(output, MPFR_RNDN);
    else if (!strcmp(name, num2_constant_name(NUM2_EULER_MASCHERONI))) mpfr_const_euler(output, MPFR_RNDN);
    else return false;
    return true;
}

static bool slope(mpc_ptr output, mpc_srcptr point, bool complement)
{
    mpc_t argument;
    mpc_init2(argument, mpc_get_prec(output));
    if (complement) mpc_neg(argument, point, MPC_RNDNN);
    else mpc_set(argument, point, MPC_RNDNN);
    mpc_exp(output, argument, MPC_RNDNN); mpc_div(output, output, point, MPC_RNDNN);
    if (complement) mpc_neg(output, output, MPC_RNDNN);
    mpc_clear(argument);
    return mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output));
}

static bool close_component(mpfr_srcptr correction, mpfr_srcptr point, mpfr_prec_t working)
{
    return mpfr_zero_p(correction) || (!mpfr_zero_p(point) &&
        (__int128)mpfr_get_exp(correction) < (__int128)mpfr_get_exp(point) - working + 48);
}

/* The candidate supplies original representation only, never iteration data or numerical reference digits. */
bool test_invexpint_complex_reference(number2_t source, unsigned family, size_t guard, mpc_ptr output)
{
    if (!output || family > 2 || guard < 256 || !num2_is_finite(source)) return false;
    number2_t parts[] = {num2_real_part(source), num2_imag_part(source)};
    mpfr_t probe;
    mpfr_init2(probe, 128);
    bool ok = original(parts[1], probe) && !mpfr_zero_p(probe);
    mpfr_exp_t imaginary = ok ? mpfr_get_exp(probe) : 0;
    size_t separation = imaginary < 0 && imaginary >= -65000 ? (size_t)-imaginary : 0;
    size_t bits = 2 * (size_t)mpc_get_prec(output) + guard + separation + 64;
    mpfr_clear(probe);
    if (!ok || bits > 131072) {
        num2_destroy(parts); num2_destroy(parts + 1);
        return false;
    }
    mpfr_prec_t working = (mpfr_prec_t)bits;
    mpc_t target, point, value, derivative, residual, correction, trial;
    mpc_init2(target, working); mpc_init2(point, working); mpc_init2(value, working);
    mpc_init2(derivative, working); mpc_init2(residual, working); mpc_init2(correction, working);
    mpc_init2(trial, working);
    ok = original(parts[0], mpc_realref(target)) && original(parts[1], mpc_imagref(target));
    num2_destroy(parts); num2_destroy(parts + 1);
    ok = ok && invexpint_reference(mpc_realref(point), mpc_realref(target), family == 1, bits);
    mpfr_set_zero(mpc_imagref(point), 1);
    ok = ok && slope(derivative, point, family == 1);
    if (ok) mpfr_div(mpc_imagref(point), mpc_imagref(target), mpc_realref(derivative), MPFR_RNDN);
    bool converged = false;
    for (unsigned iteration = 0; ok && iteration < 128; ++iteration) {
        ok = (family == 1 ? expint_E1_reference(value, point, 128) : expint_Ei_reference(value, point, 128)) &&
             slope(derivative, point, family == 1);
        if (!ok) break;
        mpc_sub(residual, value, target, MPC_RNDNN); mpc_div(correction, residual, derivative, MPC_RNDNN);
        if (close_component(mpc_realref(correction), mpc_realref(point), working) &&
            close_component(mpc_imagref(correction), mpc_imagref(point), working)) {
            converged = true;
            break;
        }
        bool moved = false;
        for (unsigned damping = 0; damping < 64; ++damping) {
            mpc_sub(trial, point, correction, MPC_RNDNN);
            if (mpfr_number_p(mpc_realref(trial)) && mpfr_number_p(mpc_imagref(trial)) &&
                mpfr_sgn(mpc_realref(trial)) > 0) {
                mpc_set(point, trial, MPC_RNDNN);
                moved = true;
                break;
            }
            mpc_div_2ui(correction, correction, 1, MPC_RNDNN);
        }
        ok = moved;
    }
    if (converged) {
        if (family == 2) mpc_exp(output, point, MPC_RNDNN);
        else mpc_set(output, point, MPC_RNDNN);
    }
    mpc_clear(target); mpc_clear(point); mpc_clear(value); mpc_clear(derivative);
    mpc_clear(residual); mpc_clear(correction);
    mpc_clear(trial);
    return converged;
}
