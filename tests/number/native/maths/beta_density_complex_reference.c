/**
 * @file beta_density_complex_reference.c
 * @brief Independent exact-source MPC beta-density continuations with analytic normalisation.
 *
 * Reference rational components retain endpoint and conjugacy identities before MPC capture.
 * Principal MPC logarithms and the independent widened Beta reference supply the result. No native
 * density result, Gamma coefficient or numerical implementation helper enters the calculation.
 */
#include <limits.h>
#include <stdint.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "beta_complex_reference.h"
#include "beta_density_reference.h"

/* The nested oracle already captures the original shapes. Its output needs extra bits only when
 * their use in this composition amplifies rounding; avoid padding that output by the source span twice. */
static size_t normalisation_budget(mpc_srcptr answer, mpc_srcptr normalisation, bool logarithmic,
                                     bool imaginary_zero, size_t target, size_t guard, size_t limit)
{
    size_t needed = target + guard + 160;
    mpfr_exp_t largest = LONG_MIN;
    for (unsigned part = 0; part < 2; ++part) {
        mpfr_srcptr component = part ? mpc_imagref(answer) : mpc_realref(answer);
        if (!mpfr_zero_p(component) && mpfr_get_exp(component) > largest) largest = mpfr_get_exp(component);
    }
    for (unsigned part = 0; part < 2; ++part) {
        if (part && imaginary_zero) continue;
        mpfr_srcptr result = part ? mpc_imagref(answer) : mpc_realref(answer);
        mpfr_srcptr norm = part ? mpc_imagref(normalisation) : mpc_realref(normalisation);
        if (logarithmic && mpfr_zero_p(norm)) continue;
        if (mpfr_zero_p(result)) return limit;
        __int128 peak = logarithmic ? mpfr_get_exp(norm) : largest;
        __int128 gap = peak - mpfr_get_exp(result);
        if (gap > 0) {
            __int128 requirement = (__int128)target + guard + 96 + gap;
            if (requirement >= (__int128)limit) return limit;
            if (requirement > (__int128)needed) needed = (size_t)requirement;
        }
    }
    return needed > limit ? limit : needed;
}

/* Exact fixture components, reference powers and analytic normalisation remain independently owned. */
bool test_beta_density_complex_reference(const number2_t sources[3], bool logarithmic,
                                          size_t guard, mpc_ptr output)
{
    if (!sources || !output || !guard || guard > 65536) return false;
    number2_t components[6];
    mpq_t exact[6];
    bool ok = true;
    size_t span = 0;
    for (unsigned index = 0; index < 6; ++index) {
        components[index] = (index & 1) ? num2_imag_part(sources[index / 2]) :
                                         num2_real_part(sources[index / 2]);
        mpq_init(exact[index]);
        if (!num2_is_valid(components[index]) ||
            (num2_constant_name(components[index]) && !num2_is_exact(components[index])) ||
            !test_num2_to_q(components[index], exact[index])) ok = false;
        if (ok) {
            size_t bits = mpz_sizeinbase(mpq_numref(exact[index]), 2) +
                          mpz_sizeinbase(mpq_denref(exact[index]), 2);
            if (bits > span) span = bits;
        }
    }
    size_t target = (size_t)mpfr_get_prec(mpc_realref(output));
    size_t working = target + guard + span + 160;
    if (working > 64000 || working < target) ok = false;
    if (ok) {
        mpc_t x, a, b, opposite, first, second, normalisation, answer;
        mpc_init2(x, working); mpc_init2(a, working); mpc_init2(b, working); mpc_init2(opposite, working);
        mpc_init2(first, working); mpc_init2(second, working);
        size_t normalisation_precision = target + guard + 160;
        mpc_init2(normalisation, normalisation_precision);
        mpc_init2(answer, working);
        mpc_ptr values[] = {x, a, b};
        for (unsigned index = 0; index < 3; ++index) {
            mpfr_set_q(mpc_realref(values[index]), exact[2 * index], MPFR_RNDN);
            mpfr_set_q(mpc_imagref(values[index]), exact[2 * index + 1], MPFR_RNDN);
            if (!mpq_sgn(exact[2 * index + 1]))
                mpfr_set_zero(mpc_imagref(values[index]), num2_to_double(components[2 * index + 1]) < 0 ||
                    signbit(num2_to_double(components[2 * index + 1])) ? -1 : 1);
        }
        bool endpoint = !mpq_sgn(exact[1]) &&
                        (!mpq_sgn(exact[0]) || mpq_cmp_ui(exact[0], 1, 1) == 0);
        if (endpoint) {
            unsigned shape = !mpq_sgn(exact[0]) ? 2 : 4;
            bool unit = mpq_cmp_ui(exact[shape], 1, 1) == 0 && !mpq_sgn(exact[shape + 1]);
            if (unit) {
                mpc_set(answer, shape == 2 ? b : a, MPC_RNDNN);
                if (logarithmic) mpc_log(answer, answer, MPC_RNDNN);
            } else if (!logarithmic && mpq_cmp_ui(exact[shape], 1, 1) > 0)
                mpc_set_ui(answer, 0, MPC_RNDNN);
            else ok = false;
        } else {
            mpc_log(first, x, MPC_RNDNN); mpc_ui_sub(opposite, 1, x, MPC_RNDNN);
            mpc_log(second, opposite, MPC_RNDNN);
            mpc_sub_ui(a, a, 1, MPC_RNDNN); mpc_sub_ui(b, b, 1, MPC_RNDNN);
            mpc_mul(first, first, a, MPC_RNDNN); mpc_mul(second, second, b, MPC_RNDNN);
            bool conjugate = mpq_equal(exact[2], exact[4]);
            mpq_t sum;
            mpq_init(sum); mpq_add(sum, exact[3], exact[5]);
            conjugate &= mpq_sgn(sum) == 0;
            mpq_clear(sum);
            bool middle = mpq_cmp_ui(exact[0], 1, 2) == 0;
            bool uniform = mpq_cmp_ui(exact[2], 1, 1) == 0 && !mpq_sgn(exact[3]) &&
                           mpq_cmp_ui(exact[4], 1, 1) == 0 && !mpq_sgn(exact[5]);
            bool imaginary_zero = uniform || (conjugate && middle && (!logarithmic || mpq_sgn(exact[2]) > 0));
            mpc_add(opposite, first, second, MPC_RNDNN);
            if (!logarithmic) mpc_exp(opposite, opposite, MPC_RNDNN);
            for (;;) {
                ok = test_beta_complex_reference(sources[1], sources[2], logarithmic, guard + 64, normalisation);
                if (!ok) break;
                if (logarithmic) mpc_sub(answer, opposite, normalisation, MPC_RNDNN);
                else mpc_div(answer, opposite, normalisation, MPC_RNDNN);
                if (!mpfr_number_p(mpc_realref(answer)) || !mpfr_number_p(mpc_imagref(answer))) {
                    ok = false;
                    break;
                }
                if (imaginary_zero) mpfr_set_zero(mpc_imagref(answer), 1);
                size_t needed = normalisation_budget(answer, normalisation, logarithmic, imaginary_zero,
                                                       target, guard, working);
                if (needed <= normalisation_precision) break;
                normalisation_precision = needed;
                mpc_set_prec(normalisation, normalisation_precision);
            }
        }
        if (ok) {
            ok = mpfr_number_p(mpc_realref(answer)) && mpfr_number_p(mpc_imagref(answer));
            if (ok) mpc_set(output, answer, MPC_RNDNN);
        }
        mpc_clear(x); mpc_clear(a); mpc_clear(b); mpc_clear(opposite);
        mpc_clear(first); mpc_clear(second); mpc_clear(normalisation); mpc_clear(answer);
    }
    for (unsigned index = 0; index < 6; ++index) { num2_destroy(components + index); mpq_clear(exact[index]); }
    return ok;
}
