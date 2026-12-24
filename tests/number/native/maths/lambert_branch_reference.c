/**
 * @file lambert_branch_reference.c
 * @brief Independent directed-MPFR phase intervals for selected non-real Lambert roots.
 *
 * For positive phase phi=Arg(z)+2*pi*k, put x=y*cot(phi-y). The equation
 * x+log(y/sin(phi-y))=log(|z|) has derivative ((x+1)^2+y^2)/y>0 on
 * max(0,phi-pi)<y<phi. Safeguarded scalar Newton supplies trial ordinates;
 * directed signs at neighbouring ordinates enclose the unique phase root, and
 * Cartesian intervals must round alike. Negative phases use conjugation. This
 * test-only reference shares neither native refinement nor its phase-window test.
 */
#include <limits.h>
#include <mpc.h>
#include <mpfr.h>

#define MARS_NUMBER2_LAMBERT_BRANCH_REFERENCE_ACCESS
#include "lambert_branch_reference.h"

typedef struct {
    mpfr_t phase_low, phase_high, pi_low, pi_high, half_low, half_high;
    mpfr_t norm_low, norm_high, theta_low, theta_high;
    mpfr_t sine_low, sine_high, cosine_low, cosine_high;
    mpfr_t temporary, other, ratio_low, ratio_high;
} phase_context_t;

/* Directed elementary intervals remain valid even when the cotangent crosses zero. */
static bool evaluate_interval(phase_context_t *context, mpfr_srcptr y_low, mpfr_srcptr y_high,
                              mpfr_ptr x_low, mpfr_ptr x_high, mpfr_ptr f_low, mpfr_ptr f_high)
{
    if (mpfr_sgn(y_low) <= 0)
        return false;
    mpfr_sub(context->theta_low, context->phase_low, y_high, MPFR_RNDD);
    mpfr_sub(context->theta_high, context->phase_high, y_low, MPFR_RNDU);
    if (mpfr_sgn(context->theta_low) <= 0 || mpfr_cmp(context->theta_high, context->pi_low) >= 0)
        return false;
    mpfr_sin(context->sine_low, context->theta_low, MPFR_RNDD);
    mpfr_sin(context->temporary, context->theta_high, MPFR_RNDD);
    mpfr_min(context->sine_low, context->sine_low, context->temporary, MPFR_RNDD);
    mpfr_sin(context->sine_high, context->theta_low, MPFR_RNDU);
    mpfr_sin(context->temporary, context->theta_high, MPFR_RNDU);
    mpfr_max(context->sine_high, context->sine_high, context->temporary, MPFR_RNDU);
    if (mpfr_cmp(context->theta_low, context->half_high) <= 0 &&
        mpfr_cmp(context->theta_high, context->half_low) >= 0)
        mpfr_set_ui(context->sine_high, 1, MPFR_RNDU);
    if (mpfr_sgn(context->sine_low) <= 0)
        return false;
    mpfr_cos(context->cosine_low, context->theta_high, MPFR_RNDD);
    mpfr_cos(context->cosine_high, context->theta_low, MPFR_RNDU);
    bool negative = mpfr_sgn(context->cosine_low) < 0;
    mpfr_mul(x_low, negative ? y_high : y_low, context->cosine_low, MPFR_RNDD);
    mpfr_div(x_low, x_low, negative ? context->sine_low : context->sine_high, MPFR_RNDD);
    negative = mpfr_sgn(context->cosine_high) < 0;
    mpfr_mul(x_high, negative ? y_low : y_high, context->cosine_high, MPFR_RNDU);
    mpfr_div(x_high, x_high, negative ? context->sine_high : context->sine_low, MPFR_RNDU);
    mpfr_div(context->ratio_low, y_low, context->sine_high, MPFR_RNDD);
    mpfr_div(context->ratio_high, y_high, context->sine_low, MPFR_RNDU);
    mpfr_log(context->ratio_low, context->ratio_low, MPFR_RNDD);
    mpfr_log(context->ratio_high, context->ratio_high, MPFR_RNDU);
    mpfr_add(f_low, x_low, context->ratio_low, MPFR_RNDD);
    mpfr_sub(f_low, f_low, context->norm_high, MPFR_RNDD);
    mpfr_add(f_high, x_high, context->ratio_high, MPFR_RNDU);
    mpfr_sub(f_high, f_high, context->norm_low, MPFR_RNDU);
    return true;
}

/* The complete ordinate interval is mapped to an abscissa interval before rounding either component. */
static bool component_rounding(mpc_ptr result, phase_context_t *context, mpfr_srcptr y,
                               bool conjugate, mpfr_ptr low, mpfr_ptr high, mpfr_ptr radius,
                               mpfr_ptr x_low, mpfr_ptr x_high, mpfr_ptr f_low, mpfr_ptr f_high,
                               mpfr_ptr rounded_low, mpfr_ptr rounded_high)
{
    mpfr_exp_t scale = mpfr_get_exp(y);
    mpfr_set_ui_2exp(radius, 1, scale - mpfr_get_prec(y) + 128, MPFR_RNDN);
    mpfr_sub(low, y, radius, MPFR_RNDD);
    mpfr_add(high, y, radius, MPFR_RNDU);
    if (!evaluate_interval(context, low, low, x_low, x_high, f_low, f_high) || mpfr_sgn(f_high) >= 0 ||
        !evaluate_interval(context, high, high, x_low, x_high, f_low, f_high) || mpfr_sgn(f_low) <= 0 ||
        !evaluate_interval(context, low, high, x_low, x_high, f_low, f_high))
        return false;
    mpfr_set(rounded_low, x_low, MPFR_RNDN);
    mpfr_set(rounded_high, x_high, MPFR_RNDN);
    if (!mpfr_equal_p(rounded_low, rounded_high))
        return false;
    mpfr_set(mpc_realref(result), rounded_low, MPFR_RNDN);
    if (conjugate) {
        mpfr_neg(context->temporary, high, MPFR_RNDD);
        mpfr_neg(context->other, low, MPFR_RNDU);
        mpfr_set(rounded_low, context->temporary, MPFR_RNDN);
        mpfr_set(rounded_high, context->other, MPFR_RNDN);
    } else {
        mpfr_set(rounded_low, low, MPFR_RNDN);
        mpfr_set(rounded_high, high, MPFR_RNDN);
    }
    if (!mpfr_equal_p(rounded_low, rounded_high))
        return false;
    mpfr_set(mpc_imagref(result), rounded_low, MPFR_RNDN);
    return true;
}

/* The phase equation and directed scalar probes are independent of the native complex root solver. */
bool lambert_branch_reference(mpc_ptr output, mpc_srcptr source, int branch, size_t working)
{
    mpfr_prec_t precision = mpc_get_prec(output);
    if (working < (size_t)precision + 256 || working > 65536 ||
        !mpfr_number_p(mpc_realref(source)) || !mpfr_number_p(mpc_imagref(source)) ||
        (mpfr_zero_p(mpc_realref(source)) && mpfr_zero_p(mpc_imagref(source))))
        return false;
    phase_context_t context;
    mpfr_inits2(working, context.phase_low, context.phase_high, context.pi_low, context.pi_high,
                context.half_low, context.half_high, context.norm_low, context.norm_high,
                context.theta_low, context.theta_high, context.sine_low, context.sine_high,
                context.cosine_low, context.cosine_high, context.temporary, context.other,
                context.ratio_low, context.ratio_high, (mpfr_ptr)0);
    mpfr_t lower, upper, y, proposal, x_low, x_high, f_low, f_high, derivative, radius, trial_low, trial_high;
    mpfr_inits2(working, lower, upper, y, proposal, x_low, x_high, f_low, f_high, derivative,
                radius, trial_low, trial_high, (mpfr_ptr)0);
    mpfr_t rounded_low, rounded_high;
    mpfr_inits2(precision, rounded_low, rounded_high, (mpfr_ptr)0);
    mpc_t result;
    mpc_init2(result, precision);
    mpfr_const_pi(context.pi_low, MPFR_RNDD);
    mpfr_const_pi(context.pi_high, MPFR_RNDU);
    mpfr_div_2ui(context.half_low, context.pi_low, 1, MPFR_RNDD);
    mpfr_div_2ui(context.half_high, context.pi_high, 1, MPFR_RNDU);
    mpfr_atan2(context.phase_low, mpc_imagref(source), mpc_realref(source), MPFR_RNDD);
    mpfr_atan2(context.phase_high, mpc_imagref(source), mpc_realref(source), MPFR_RNDU);
    mpfr_mul_si(context.temporary, branch < 0 ? context.pi_high : context.pi_low, branch, MPFR_RNDD);
    mpfr_mul_2ui(context.temporary, context.temporary, 1, MPFR_RNDD);
    mpfr_add(context.phase_low, context.phase_low, context.temporary, MPFR_RNDD);
    mpfr_mul_si(context.temporary, branch < 0 ? context.pi_low : context.pi_high, branch, MPFR_RNDU);
    mpfr_mul_2ui(context.temporary, context.temporary, 1, MPFR_RNDU);
    mpfr_add(context.phase_high, context.phase_high, context.temporary, MPFR_RNDU);
    bool conjugate = mpfr_sgn(context.phase_high) < 0, ok = false;
    if (conjugate) {
        mpfr_neg(context.temporary, context.phase_high, MPFR_RNDD);
        mpfr_neg(context.phase_high, context.phase_low, MPFR_RNDU);
        mpfr_set(context.phase_low, context.temporary, MPFR_RNDD);
    }
    if (mpfr_sgn(context.phase_low) <= 0)
        goto finish;
    mpfr_hypot(context.norm_low, mpc_realref(source), mpc_imagref(source), MPFR_RNDD);
    mpfr_hypot(context.norm_high, mpc_realref(source), mpc_imagref(source), MPFR_RNDU);
    mpfr_log(context.norm_low, context.norm_low, MPFR_RNDD);
    mpfr_log(context.norm_high, context.norm_high, MPFR_RNDU);
    mpfr_sub(lower, context.phase_low, context.pi_high, MPFR_RNDD);
    if (mpfr_sgn(lower) < 0)
        mpfr_set_zero(lower, 1);
    mpfr_set(upper, context.phase_high, MPFR_RNDU);
    mpfr_add(y, lower, upper, MPFR_RNDN);
    mpfr_div_2ui(y, y, 1, MPFR_RNDN);
    for (unsigned iteration = 0; iteration < 128; ++iteration) {
        if (iteration > 1 && component_rounding(result, &context, y, conjugate, trial_low, trial_high,
                radius, x_low, x_high, f_low, f_high, rounded_low, rounded_high)) {
            ok = true;
            break;
        }
        if (!evaluate_interval(&context, y, y, x_low, x_high, f_low, f_high))
            break;
        if (mpfr_sgn(f_low) > 0)
            mpfr_set(upper, y, MPFR_RNDU);
        else if (mpfr_sgn(f_high) < 0)
            mpfr_set(lower, y, MPFR_RNDD);
        mpfr_add(context.temporary, x_low, x_high, MPFR_RNDN);
        mpfr_div_2ui(context.temporary, context.temporary, 1, MPFR_RNDN);
        mpfr_add_ui(context.temporary, context.temporary, 1, MPFR_RNDN);
        mpfr_sqr(derivative, context.temporary, MPFR_RNDN);
        mpfr_sqr(context.temporary, y, MPFR_RNDN);
        mpfr_add(derivative, derivative, context.temporary, MPFR_RNDN);
        mpfr_div(derivative, derivative, y, MPFR_RNDN);
        mpfr_add(context.temporary, f_low, f_high, MPFR_RNDN);
        mpfr_div_2ui(context.temporary, context.temporary, 1, MPFR_RNDN);
        mpfr_div(context.temporary, context.temporary, derivative, MPFR_RNDN);
        mpfr_sub(proposal, y, context.temporary, MPFR_RNDN);
        if (!mpfr_number_p(proposal) || mpfr_cmp(proposal, lower) <= 0 || mpfr_cmp(proposal, upper) >= 0 ||
            mpfr_equal_p(proposal, y)) {
            mpfr_add(proposal, lower, upper, MPFR_RNDN);
            mpfr_div_2ui(proposal, proposal, 1, MPFR_RNDN);
        }
        mpfr_set(y, proposal, MPFR_RNDN);
    }
    if (ok)
        mpc_set(output, result, MPC_RNDNN);
finish:
    mpfr_clears(context.phase_low, context.phase_high, context.pi_low, context.pi_high,
                context.half_low, context.half_high, context.norm_low, context.norm_high,
                context.theta_low, context.theta_high, context.sine_low, context.sine_high,
                context.cosine_low, context.cosine_high, context.temporary, context.other,
                context.ratio_low, context.ratio_high, (mpfr_ptr)0);
    mpfr_clears(lower, upper, y, proposal, x_low, x_high, f_low, f_high, derivative, radius,
                trial_low, trial_high, rounded_low, rounded_high, (mpfr_ptr)0);
    mpc_clear(result);
    return ok;
}
