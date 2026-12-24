/**
 * @file complex_error_inverse_reference.c
 * @brief Independent MPC continuation reference for the developer inverse-error probes and timings.
 *
 * Newton iteration follows geometric target segments from the origin and evaluates an independent
 * alternating entire series. This test-only code is never part of the numerical archive; callers
 * compare separately restarted wider evaluations before accepting expected component roundings.
 */
#include <stdbool.h>
#include <stdio.h>
#include <mpc.h>
#include <mpfr.h>

#define MARS_COMPLEX_ERROR_INVERSE_REFERENCE_ACCESS
#include "complex_error_inverse_reference.h"
#define MARS_COMPLEX_ERROR_FORWARD_REFERENCE_ACCESS
#include "complex_error_forward_reference.h"

static bool forward_reference(mpc_ptr output, mpc_srcptr input, bool complement)
{
    mpfr_prec_t bits = mpfr_get_prec(mpc_realref(output));
    mpc_t step, term, contribution, sum;
    mpc_init2(step, bits);
    mpc_init2(term, bits);
    mpc_init2(contribution, bits);
    mpc_init2(sum, bits);
    mpfr_t norm, total, pi;
    mpfr_inits2(bits, norm, total, pi, (mpfr_ptr)0);
    mpc_mul(step, input, input, MPC_RNDNN);
    mpc_neg(step, step, MPC_RNDNN);
    mpc_set(term, input, MPC_RNDNN);
    mpc_set(sum, term, MPC_RNDNN);
    bool accepted = false;
    for (unsigned n = 1; n < 100000; ++n) {
        mpc_mul(term, term, step, MPC_RNDNN);
        mpc_div_ui(term, term, n, MPC_RNDNN);
        mpc_div_ui(contribution, term, 2 * n + 1, MPC_RNDNN);
        mpc_add(sum, sum, contribution, MPC_RNDNN);
        mpc_norm(norm, contribution, MPFR_RNDU);
        mpc_norm(total, sum, MPFR_RNDD);
        if (mpfr_zero_p(norm) || (!mpfr_zero_p(total) &&
            mpfr_get_exp(norm) + 2 * bits + 32 < mpfr_get_exp(total))) {
            accepted = true;
            break;
        }
    }
    if (accepted) {
        mpfr_const_pi(pi, MPFR_RNDN);
        mpfr_sqrt(pi, pi, MPFR_RNDN);
        mpc_div_fr(sum, sum, pi, MPC_RNDNN);
        mpc_mul_2ui(sum, sum, 1, MPC_RNDNN);
        if (complement)
            mpc_ui_sub(sum, 1, sum, MPC_RNDNN);
        mpc_set(output, sum, MPC_RNDNN);
    }
    mpfr_clears(norm, total, pi, (mpfr_ptr)0);
    mpc_clear(step);
    mpc_clear(term);
    mpc_clear(contribution);
    mpc_clear(sum);
    return accepted;
}

/* Share the existing independent series with explicit bounded-argument cancellation headroom. */
bool complex_error_forward_reference(mpc_ptr output, mpc_srcptr input, bool complement, unsigned extra)
{
    if (!mpfr_number_p(mpc_realref(input)) || !mpfr_number_p(mpc_imagref(input)))
        return false;
    mpfr_t absolute;
    mpfr_init2(absolute, 64);
    unsigned bounds[2];
    for (unsigned c = 0; c < 2; ++c) {
        mpfr_abs(absolute, c ? mpc_imagref(input) : mpc_realref(input), MPFR_RNDU);
        if (mpfr_cmp_ui(absolute, 256) > 0) {
            mpfr_clear(absolute);
            return false;
        }
        bounds[c] = mpfr_get_ui(absolute, MPFR_RNDU);
    }
    mpfr_clear(absolute);
    mpfr_prec_t bits = mpc_get_prec(output) + extra + 64 + 4 * (bounds[0] * bounds[0] + bounds[1] * bounds[1]);
    mpc_t point, work;
    mpc_init2(point, bits);
    mpc_init2(work, bits);
    mpc_set(point, input, MPC_RNDNN);
    bool success = forward_reference(work, point, complement);
    if (success)
        mpc_set(output, work, MPC_RNDNN);
    mpc_clear(point);
    mpc_clear(work);
    return success;
}

/* Restart the independent branch continuation without using any native candidate information. */
/* Each component needs relative convergence even when its partner is thousands of exponents larger. */
static bool component_small(mpfr_srcptr correction, mpfr_srcptr point, mpfr_prec_t required)
{
    return mpfr_zero_p(correction) || (!mpfr_zero_p(point) &&
           mpfr_get_exp(correction) < mpfr_get_exp(point) - required);
}

bool complex_inverse_reference(mpc_ptr output, mpc_srcptr input, bool complement, unsigned extra)
{
    mpfr_prec_t bits = mpfr_get_prec(mpc_realref(output)) + extra;
    mpc_t canonical, probability;
    mpc_init2(canonical, mpc_get_prec(input) + 32);
    mpc_init2(probability, mpc_get_prec(input) + 32);
    mpc_set(canonical, input, MPC_RNDNN);
    if (complement)
        mpc_ui_sub(canonical, 1, canonical, MPC_RNDNN);
    bool negative_real = mpfr_signbit(mpc_realref(canonical));
    bool negative_imaginary = mpfr_signbit(mpc_imagref(canonical));
    if (complement) {
        if (negative_real)
            mpc_ui_sub(probability, 2, input, MPC_RNDNN);
        else
            mpc_set(probability, input, MPC_RNDNN);
    } else if (negative_real)
        mpc_add_ui(probability, input, 1, MPC_RNDNN);
    else
        mpc_ui_sub(probability, 1, input, MPC_RNDNN);
    mpfr_abs(mpc_imagref(probability), mpc_imagref(input), MPFR_RNDN);
    mpfr_neg(mpc_imagref(probability), mpc_imagref(probability), MPFR_RNDN);
    mpfr_abs(mpc_realref(canonical), mpc_realref(canonical), MPFR_RNDN);
    mpfr_abs(mpc_imagref(canonical), mpc_imagref(canonical), MPFR_RNDN);
    mpfr_t input_size;
    mpfr_init2(input_size, 64);
    mpc_abs(input_size, probability, MPFR_RNDU);
    bool tail = !mpfr_zero_p(input_size) && mpfr_get_exp(input_size) < -8;
    if (tail)
        bits += 3 * -mpfr_get_exp(input_size) + 128;
    mpfr_clear(input_size);
    mpfr_prec_t stage = tail || bits <= 128 ? bits : 128;
    mpc_t point, target, local, value, derivative, correction, square;
    mpc_init2(point, stage);
    mpc_init2(target, bits);
    mpc_init2(local, stage);
    mpc_init2(value, stage);
    mpc_init2(derivative, stage);
    mpc_init2(correction, stage);
    mpc_init2(square, stage);
    mpfr_t pi, norm;
    mpfr_inits2(stage, pi, norm, (mpfr_ptr)0);
    mpfr_const_pi(pi, MPFR_RNDN);
    mpfr_sqrt(pi, pi, MPFR_RNDN);
    mpc_set(target, tail ? probability : canonical, MPC_RNDNN);
    mpc_set_ui(point, 0, MPC_RNDNN);
    if (tail) {
        mpc_log(point, target, MPC_RNDNN);
        mpc_neg(point, point, MPC_RNDNN);
        /* Independent logarithmic tail seed. Newton and the wider alternating series decide
         * the digits; this only avoids an unnecessarily distant sqrt(-log(q)) starting point. */
        mpc_log(square, point, MPC_RNDNN);
        mpc_div_2ui(square, square, 1, MPC_RNDNN);
        mpc_sub(point, point, square, MPC_RNDNN);
        mpfr_log(norm, pi, MPFR_RNDN);
        mpfr_sub(mpc_realref(point), mpc_realref(point), norm, MPFR_RNDN);
        mpc_sqrt(point, point, MPC_RNDNN);
    }
    mpc_abs(norm, target, MPFR_RNDU);
    unsigned levels = !tail && !mpfr_zero_p(norm) && mpfr_get_exp(norm) > 0 ?
                          (unsigned)mpfr_get_exp(norm) + 2 : 2;
    bool success = false;
    for (unsigned path = tail ? levels : 0; path <= levels; ++path) {
        mpc_div_2ui(local, target, levels - path, MPC_RNDNN);
        if (!tail && path < levels && mpfr_cmp_d(mpc_realref(target), .75) > 0 &&
            mpfr_cmp_d(mpc_imagref(target), .125) < 0) {
            mpfr_set_ui_2exp(norm, 1, -(long)(levels - path), MPFR_RNDN);
            mpfr_ui_sub(mpc_realref(square), 1, norm, MPFR_RNDN);
            mpfr_mul(norm, norm, mpc_realref(square), MPFR_RNDN);
            mpfr_add(mpc_imagref(local), mpc_imagref(local), norm, MPFR_RNDN);
        }
        /* The final target's exact symmetry makes this component identically zero. Project
         * away transient continuation-arc noise before requiring relative convergence. Genuine
         * non-zero tiny coordinates retain the full per-component correction threshold. */
        if (path == levels) {
            if (mpfr_zero_p(mpc_realref(canonical)))
                mpfr_set_zero(mpc_realref(point), 1);
            if (mpfr_zero_p(mpc_imagref(canonical)) && mpfr_sgn(mpc_realref(probability)) > 0)
                mpfr_set_zero(mpc_imagref(point), 1);
        }
        bool accepted = false;
        for (unsigned iteration = 0; iteration < 96; ++iteration) {
            if (!forward_reference(value, point, tail)) {
                fprintf(stderr, "independent forward failed at path%u/%u, iteration%u, bits%ld: ",
                        path, levels, iteration, bits);
                mpc_out_str(stderr, 10, 12, point, MPC_RNDNN);
                fputc('\n', stderr);
                goto finish;
            }
            mpc_sub(value, value, local, MPC_RNDNN);
            mpc_sqr(square, point, MPC_RNDNN);
            mpc_neg(square, square, MPC_RNDNN);
            mpc_exp(derivative, square, MPC_RNDNN);
            mpc_mul_2ui(derivative, derivative, 1, MPC_RNDNN);
            mpc_div_fr(derivative, derivative, pi, MPC_RNDNN);
            if (tail)
                mpc_neg(derivative, derivative, MPC_RNDNN);
            mpc_div(correction, value, derivative, MPC_RNDNN);
            mpc_abs(norm, correction, MPFR_RNDU);
            if (!mpfr_number_p(norm))
                goto finish;
            while (mpfr_cmp_d(norm, .25) > 0) {
                mpc_div_2ui(correction, correction, 1, MPC_RNDNN);
                mpfr_div_2ui(norm, norm, 1, MPFR_RNDU);
            }
            mpc_sub(point, point, correction, MPC_RNDNN);
            mpc_norm(norm, correction, MPFR_RNDU);
            mpfr_prec_t required = stage == bits ? mpfr_get_prec(mpc_realref(output)) + extra - 64 : stage - 48;
            if (component_small(mpc_realref(correction), mpc_realref(point), required) &&
                component_small(mpc_imagref(correction), mpc_imagref(point), required)) {
                if (path == levels && stage < bits) {
                    stage = stage > bits / 2 ? bits : 2 * stage;
                    mpfr_prec_round(mpc_realref(point), stage, MPFR_RNDN);
                    mpfr_prec_round(mpc_imagref(point), stage, MPFR_RNDN);
                    mpc_set_prec(local, stage);
                    mpc_set_prec(value, stage);
                    mpc_set_prec(derivative, stage);
                    mpc_set_prec(correction, stage);
                    mpc_set_prec(square, stage);
                    mpfr_set_prec(pi, stage);
                    mpfr_set_prec(norm, stage);
                    mpfr_const_pi(pi, MPFR_RNDN);
                    mpfr_sqrt(pi, pi, MPFR_RNDN);
                    mpc_set(local, target, MPC_RNDNN);
                    continue;
                }
                accepted = true;
                break;
            }
        }
        if (!accepted) {
            fprintf(stderr, "independent inverse continuation failed at path%u/%u, bits%ld: ", path, levels, bits);
            mpc_out_str(stderr, 10, 12, point, MPC_RNDNN);
            fputc('\n', stderr);
            goto finish;
        }
    }
    if (mpfr_zero_p(mpc_realref(canonical)))
        mpfr_set_zero(mpc_realref(point), 1);
    if (mpfr_zero_p(mpc_imagref(canonical)) && mpfr_sgn(mpc_realref(probability)) > 0)
        mpfr_set_zero(mpc_imagref(point), 1);
    if (negative_real)
        mpfr_neg(mpc_realref(point), mpc_realref(point), MPFR_RNDN);
    if (negative_imaginary)
        mpfr_neg(mpc_imagref(point), mpc_imagref(point), MPFR_RNDN);
    mpc_set(output, point, MPC_RNDNN);
    success = true;
finish:
    mpfr_clears(pi, norm, (mpfr_ptr)0);
    mpc_clear(point);
    mpc_clear(target);
    mpc_clear(local);
    mpc_clear(value);
    mpc_clear(derivative);
    mpc_clear(correction);
    mpc_clear(square);
    mpc_clear(canonical);
    mpc_clear(probability);
    return success;
}
