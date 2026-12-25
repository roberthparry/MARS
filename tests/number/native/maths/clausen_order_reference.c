/**
 * @file clausen_order_reference.c
 * @brief Independent closed-endpoint and widened scalar references for real integer-order Clausen checks.
 *
 * Zeta/eta identities establish exact named endpoints without confusing a rounded pi snapshot with
 * mathematical pi. Other points use independent established MPFR-backed arithmetic at two wider
 * budgets. Every original scalar bit is imported before evaluation; candidate code is never reused.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <mpfr.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "clausen_order_reference.h"

/* Keep endpoint identities separate from ordinary finite pi approximations and restore reference defaults. */
bool test_clausen_order_reference(mpfr_ptr output, number_t source, const char *literal,
                                  unsigned long order, size_t extra)
{
    if (!output || !literal || !num_is_valid(source) || !num_is_real(source) || !order || extra < 256) {
        errno = EINVAL; return false;
    }
    if (extra > (size_t)MPFR_PREC_MAX - (size_t)mpfr_get_prec(output)) { errno = EOVERFLOW; return false; }
    size_t saved = legacy_num_get_default_prec_bits(), working = (size_t)mpfr_get_prec(output) + extra;
    bool zero = num_is_zero(source), pi = !strcmp(literal, "@π"), two_pi = !strcmp(literal, "@2π");
    bool negative_half = !strcmp(literal, "@-π/2");
    bool pi_half = negative_half || !strcmp(literal, "@π/2");
    mpfr_t argument, value, factor;
    mpfr_inits2((mpfr_prec_t)working, argument, value, factor, (mpfr_ptr)0);
    bool ok = true;
    if (order == 1 && !strcmp(literal, "@π/3")) mpfr_set_zero(value, 1);
    else if (order == 1 && (zero || two_pi)) ok = false;
    else if (order == 1 && (pi || pi_half)) {
        mpfr_const_log2(value, MPFR_RNDN); mpfr_neg(value, value, MPFR_RNDN);
        if (pi_half) mpfr_div_2ui(value, value, 1, MPFR_RNDN);
    } else if ((zero || pi || two_pi) && !(order & 1))
        mpfr_set_zero(value, zero && signbit(num_to_double(source)) ? -1 : 1);
    else if (zero || pi || two_pi || (pi_half && (order & 1))) {
        mpfr_zeta_ui(value, order, MPFR_RNDN);
        if (pi || pi_half) {
            mpfr_set_ui_2exp(factor, 1, 1 - (long)order, MPFR_RNDN);
            mpfr_ui_sub(factor, 1, factor, MPFR_RNDN);
            mpfr_mul(value, value, factor, MPFR_RNDN);
            mpfr_neg(value, value, MPFR_RNDN);
        }
        if (pi_half) mpfr_div_2ui(value, value, order, MPFR_RNDN);
    } else {
        if (pi_half) {
            mpfr_const_pi(argument, MPFR_RNDN); mpfr_div_2ui(argument, argument, 1, MPFR_RNDN);
            if (negative_half) mpfr_neg(argument, argument, MPFR_RNDN);
        }
        else ok = test_num_real_to_mpfr(source, argument);
        if (ok && order >= 65 && order > working / 4) {
            /* This independent direct trigonometric sum avoids the established large-order
             * shortcut. With N=2^degree its normalised tail is below2*N^(2-order). */
            unsigned long denominator = order - 2;
            size_t degree = denominator > working + 32 ? 1 : (working + 32 + denominator - 1) / denominator;
            if (degree > 5) ok = false;
            else {
                mpfr_t angle, term, power;
                mpfr_inits2((mpfr_prec_t)working, angle, term, power, (mpfr_ptr)0);
                size_t count = ((size_t)1 << degree) - 1;
                mpfr_set_zero(value, 1);
                for (size_t k = 1; k <= count; ++k) {
                    mpfr_mul_ui(angle, argument, k, MPFR_RNDN);
                    if (order & 1) mpfr_cos(term, angle, MPFR_RNDN);
                    else mpfr_sin(term, angle, MPFR_RNDN);
                    if (k != 1) {
                        mpfr_ui_pow_ui(power, k, order, MPFR_RNDN);
                        mpfr_div(term, term, power, MPFR_RNDN);
                    }
                    mpfr_add(value, value, term, MPFR_RNDN);
                }
                mpfr_clears(angle, term, power, (mpfr_ptr)0);
            }
        } else if (ok) {
            legacy_number_t input = bench_number_from_mpfr(argument, working), result = legacy_num_clausen(order, input);
            ok = legacy_num_is_finite(result) && bench_number_to_mpfr(result, value);
            legacy_num_destroy(&input); legacy_num_destroy(&result);
        }
    }
    ok = ok && mpfr_number_p(value);
    if (legacy_num_set_default_prec_bits(saved)) ok = false;
    if (ok) mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(argument, value, factor, (mpfr_ptr)0);
    return ok;
}

/* A widened established Cartesian algorithm is independent of the candidate's centred eta polynomial. */
bool test_clausen_order_complex_reference(mpfr_ptr real, mpfr_ptr imaginary, number_t source,
                                           const char *literal, unsigned long order, size_t extra)
{
    if (!real || !imaginary || !literal || !order || extra < 256 || !num_is_valid(source) ||
        mpfr_get_prec(real) != mpfr_get_prec(imaginary) ||
        extra > (size_t)MPFR_PREC_MAX - (size_t)mpfr_get_prec(real)) { errno = EINVAL; return false; }
    size_t saved = legacy_num_get_default_prec_bits(), working = (size_t)mpfr_get_prec(real) + extra;
    number_t parts[2] = {num_real_part(source), num_imag_part(source)};
    mpc_t input, value;
    mpc_init2(input, (mpfr_prec_t)working); mpc_init2(value, (mpfr_prec_t)working);
    bool named_pi = !strcmp(literal, "@π"), named_half = !strcmp(literal, "@π/2");
    bool ok;
    if (named_pi || named_half) {
        mpfr_const_pi(mpc_realref(input), MPFR_RNDN);
        if (named_half) mpfr_div_2ui(mpc_realref(input), mpc_realref(input), 1, MPFR_RNDN);
        ok = true;
    } else ok = test_num_real_to_mpfr(parts[0], mpc_realref(input));
    ok = ok && test_num_real_to_mpfr(parts[1], mpc_imagref(input));
    if (ok) {
        legacy_number_t original = bench_number_from_mpc(input, working), result = legacy_num_clausen(order, original);
        ok = legacy_num_is_finite(result) && bench_number_to_mpc(result, value);
        if (!ok) fprintf(stderr, "Clausen reference diagnostic: order=%lu working=%zu input_finite=%d result_finite=%d\n",
                         order, working, legacy_num_is_finite(original), legacy_num_is_finite(result));
        legacy_num_destroy(&original); legacy_num_destroy(&result);
    }
    if (ok && !strcmp(literal, "@π"))
        mpfr_set_zero(order & 1 ? mpc_imagref(value) : mpc_realref(value), 1);
    if (legacy_num_set_default_prec_bits(saved)) ok = false;
    if (ok) { mpfr_set(real, mpc_realref(value), MPFR_RNDN); mpfr_set(imaginary, mpc_imagref(value), MPFR_RNDN); }
    num_destroy(parts); num_destroy(parts + 1); mpc_clear(input); mpc_clear(value);
    return ok;
}
