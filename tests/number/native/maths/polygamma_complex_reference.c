/**
 * @file polygamma_complex_reference.c
 * @brief Independent MPC Gamma derivatives using MPFR-zeta coefficients and direct shifted reciprocal powers.
 *
 * Exact original coordinate ratios determine a separately widened source capture. Full numerator and
 * denominator spans retain the established arithmetic margin through severe coordinate cancellation.
 * Direct MPC products,
 * unnormalised factorial scaling and MPFR zeta coefficients differ from the candidate's factored native
 * coefficient cache and original-offset recurrence. Right-half-plane real/imaginary remainder majorants
 * control truncation; two caller-selected guard budgets must agree before accepting reference digits.
 * Remote negative low orders use independently widened MPC reflection. An independent exact rational
 * reduction removes the integer part; exact integer and half-integer phases retain their structural zeros.
 */
#include <limits.h>
#include <stdint.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "polygamma_complex_reference.h"

static mpfr_exp_t exponent(mpfr_srcptr value)
{
    return mpfr_zero_p(value) ? LONG_MIN : mpfr_get_exp(value);
}

/* The oracle needs a guarded approximation, not the power function's complete ternary certification.
 * A direct product chain remains independent of the native inverse-first binary powers. Output and
 * source must be distinct. Low orders retain direct products; larger orders use a guarded binary
 * product of the original base before reciprocation, independently of the native inverse-first
 * recurrence. At most24 products/squares cover the admitted order4096; existing source-span and
 * guard margins remain unchanged, and callers still require two widened final roundings to agree. */
static void reference_power(mpc_ptr output, mpc_srcptr source, unsigned power)
{
    if (power > 32) {
        mpc_set(output, source, MPC_RNDNN);
        unsigned highest = 0, remaining = power;
        while (remaining >>= 1)
            ++highest;
        for (unsigned bit = highest; bit--;) {
            mpc_sqr(output, output, MPC_RNDNN);
            if ((power >> bit) & 1u)
                mpc_mul(output, output, source, MPC_RNDNN);
        }
        return;
    }
    mpc_set_ui(output, 1, MPC_RNDNN);
    for (unsigned index = 0; index < power; ++index) mpc_mul(output, output, source, MPC_RNDNN);
}

/* A shifted high-order sum can contain terms larger than its unshifted answer by roughly
 * (|z|/|Im(z)|)^(m+1). Extra bits select reference work only; callers still require two
 * independently widened roundings. Near-axis pole-dominated inputs retain the original policy. */
static size_t reference_shift_guard(mpq_t *source, unsigned order)
{
    if (order < 16 || mpq_sgn(source[0]) >= 0 ||
        (mpq_cmp_si(source[1], 1, 1) < 0 && mpq_cmp_si(source[1], -1, 1) > 0)) return 0;
    mpfr_t real, imaginary, ratio;
    mpfr_inits2(128, real, imaginary, ratio, (mpfr_ptr)0);
    mpfr_set_q(real, source[0], MPFR_RNDN);
    mpfr_set_q(imaginary, source[1], MPFR_RNDN);
    mpfr_hypot(ratio, real, imaginary, MPFR_RNDU);
    mpfr_abs(imaginary, imaginary, MPFR_RNDD);
    mpfr_div(ratio, ratio, imaginary, MPFR_RNDU);
    mpfr_log2(ratio, ratio, MPFR_RNDU);
    mpfr_mul_ui(ratio, ratio, (unsigned long)order + 1, MPFR_RNDU);
    mpfr_add_ui(ratio, ratio, 64, MPFR_RNDU);
    size_t extra = mpfr_number_p(ratio) && mpfr_cmp_ui(ratio, 32768) <= 0 ?
        (size_t)mpfr_get_ui(ratio, MPFR_RNDU) : SIZE_MAX;
    mpfr_clears(real, imaginary, ratio, (mpfr_ptr)0);
    return extra;
}

/* All mathematics belongs to the independent oracle; Number2 supplies only original stored inputs. */
bool test_polygamma_complex_reference(number2_t source, unsigned order, size_t guard, mpc_ptr output)
{
    if (!output || order > 4096 || guard < 128 || guard > 32768 || !num2_is_finite(source)) return false;
    number2_t component[] = {num2_real_part(source), num2_imag_part(source)};
    mpq_t ratio[2];
    mpq_inits(ratio[0], ratio[1], NULL);
    bool ok = true;
    size_t span = 0, target = (size_t)mpfr_get_prec(mpc_realref(output));
    for (unsigned part = 0; part < 2; ++part) {
        ok = ok && (num2_is_exact(component[part]) || !num2_constant_name(component[part])) &&
             test_num2_to_q(component[part], ratio[part]);
        if (ok) {
            size_t numerator = mpz_sizeinbase(mpq_numref(ratio[part]), 2);
            size_t denominator = mpz_sizeinbase(mpq_denref(ratio[part]), 2);
            ok = numerator <= 65000 && denominator <= 65000 - numerator;
            if (ok) {
                size_t bits = numerator + denominator;
                if (bits > span) span = bits;
            }
        }
        num2_destroy(component + part);
    }
    bool pole = !mpq_sgn(ratio[1]) && mpq_sgn(ratio[0]) <= 0 && mpz_cmp_ui(mpq_denref(ratio[0]), 1) == 0;
    bool reflected = order <= 3 && mpq_cmp_si(ratio[0], -100000, 1) < 0 &&
                     mpq_cmp_si(ratio[1], -32, 1) > 0 && mpq_cmp_si(ratio[1], 32, 1) < 0;
    size_t conditioning = ok ? reference_shift_guard(ratio, order) : 0;
    if (!ok || pole || span > 65000 || target > 32768 || conditioning == SIZE_MAX ||
        target + guard + span + conditioning + 160 > 131072) {
        mpq_clears(ratio[0], ratio[1], NULL);
        return false;
    }
    mpfr_prec_t working = (mpfr_prec_t)(target + guard + span + conditioning + 160);
    mpc_t original, point, inverse, square, power, sum, asymptotic, term, answer;
    mpc_init2(original, working); mpc_init2(point, working); mpc_init2(inverse, working);
    mpc_init2(square, working); mpc_init2(power, working); mpc_init2(sum, working);
    mpc_init2(asymptotic, working); mpc_init2(term, working); mpc_init2(answer, working);
    mpfr_t factorial, coefficient, two_pi, denominator, real_inverse, real_square, real_power, bound, imag_bound;
    mpfr_inits2(working, factorial, coefficient, two_pi, denominator, real_inverse, real_square, real_power,
                bound, imag_bound, (mpfr_ptr)0);
    mpfr_set_q(mpc_realref(original), ratio[0], MPFR_RNDN);
    mpfr_set_q(mpc_imagref(original), ratio[1], MPFR_RNDN);
    mpc_t reflection_source;
    mpc_init2(reflection_source, working);
    bool phase_axis = false, phase_half = false;
    if (reflected) {
        mpc_set(reflection_source, original, MPC_RNDNN);
        mpq_t reduced, integral;
        mpq_inits(reduced, integral, NULL);
        mpz_fdiv_q(mpq_numref(integral), mpq_numref(ratio[0]), mpq_denref(ratio[0]));
        mpq_sub(reduced, ratio[0], integral);
        phase_half = mpq_cmp_ui(reduced, 1, 2) == 0;
        phase_axis = !mpq_sgn(reduced) || phase_half;
        mpfr_set_q(mpc_realref(reflection_source), reduced, MPFR_RNDN);
        mpq_clears(reduced, integral, NULL);
        mpc_ui_sub(original, 1, original, MPC_RNDNN);
    }
    mpq_clears(ratio[0], ratio[1], NULL);
    mpc_set(point, original, MPC_RNDNN); mpc_set_ui(sum, 0, MPC_RNDNN);
    mpfr_fac_ui(factorial, order, MPFR_RNDN);
    unsigned long shifts = 0, minimum = (unsigned long)working / 2 + 32;
    if (minimum < (unsigned long)order / 2 + 32) minimum = (unsigned long)order / 2 + 32;
    /* A real-coordinate majorant at a small shifted endpoint can have no term below the tiny
     * unshifted high-order answer. Moving that endpoint beyond |z| makes the majorant useful;
     * this remains a direct positive-prefix oracle, independent of the native zero-shift sector. */
    if (conditioning) {
        mpc_abs(denominator, original, MPFR_RNDU);
        if (mpfr_cmp_ui(denominator, 100000) > 0) { ok = false; goto finish; }
        unsigned long endpoint = mpfr_get_ui(denominator, MPFR_RNDU);
        if (minimum < endpoint) minimum = endpoint;
    }
    while (mpfr_cmp_ui(mpc_realref(point), minimum) < 0) {
        if (++shifts > 100000) { ok = false; goto finish; }
        reference_power(term, point, order + 1); mpc_ui_div(term, 1, term, MPC_RNDNN);
        if (order) mpc_mul_fr(term, term, factorial, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN); mpc_add_ui(point, point, 1, MPC_RNDNN);
    }
    mpc_ui_div(inverse, 1, point, MPC_RNDNN); mpc_sqr(square, inverse, MPC_RNDNN);
    if (!order) {
        mpc_log(asymptotic, point, MPC_RNDNN); mpc_div_2ui(term, inverse, 1, MPC_RNDNN);
        mpc_sub(asymptotic, asymptotic, term, MPC_RNDNN);
    } else {
        reference_power(asymptotic, inverse, order);
        mpfr_fac_ui(coefficient, order - 1, MPFR_RNDN); mpc_mul_fr(asymptotic, asymptotic, coefficient, MPC_RNDNN);
        reference_power(term, inverse, order + 1); mpc_mul_fr(term, term, factorial, MPC_RNDNN);
        mpc_div_2ui(term, term, 1, MPC_RNDNN); mpc_add(asymptotic, asymptotic, term, MPC_RNDNN);
    }
    reference_power(power, inverse, order + 2);
    mpfr_ui_div(real_inverse, 1, mpc_realref(point), MPFR_RNDN);
    mpfr_sqr(real_square, real_inverse, MPFR_RNDN);
    mpfr_pow_ui(real_power, real_inverse, order + 2, MPFR_RNDN);
    mpfr_const_pi(two_pi, MPFR_RNDN); mpfr_mul_2ui(two_pi, two_pi, 1, MPFR_RNDN);
    bool completed = false;
    for (unsigned long index = 1; index < 100000; ++index) {
        mpfr_fac_ui(coefficient, order + 2 * index - 1, MPFR_RNDN);
        mpfr_zeta_ui(bound, 2 * index, MPFR_RNDN); mpfr_mul(coefficient, coefficient, bound, MPFR_RNDN);
        mpfr_mul_2ui(coefficient, coefficient, 1, MPFR_RNDN);
        mpfr_pow_ui(denominator, two_pi, 2 * index, MPFR_RNDN);
        mpfr_div(coefficient, coefficient, denominator, MPFR_RNDN);
        if (!(index & 1)) mpfr_neg(coefficient, coefficient, MPFR_RNDN);
        mpfr_abs(bound, coefficient, MPFR_RNDU); mpfr_mul(bound, bound, real_power, MPFR_RNDU);
        mpfr_mul_2ui(bound, bound, 4, MPFR_RNDU);
        mpfr_abs(imag_bound, mpc_imagref(original), MPFR_RNDU);
        mpfr_mul(imag_bound, imag_bound, bound, MPFR_RNDU);
        mpfr_mul_ui(imag_bound, imag_bound, order + 2 * index, MPFR_RNDU);
        mpfr_mul(imag_bound, imag_bound, real_inverse, MPFR_RNDU);
        if (order) mpc_add(answer, asymptotic, sum, MPC_RNDNN);
        else mpc_sub(answer, asymptotic, sum, MPC_RNDNN);
        mpfr_exp_t real_top = exponent(mpc_realref(answer)), imaginary_top = exponent(mpc_imagref(answer));
        bool real_done = real_top != LONG_MIN &&
                         exponent(bound) < (__int128)real_top - target - guard - 48;
        bool imaginary_done = mpfr_zero_p(mpc_imagref(original)) ||
            (imaginary_top != LONG_MIN && exponent(imag_bound) < (__int128)imaginary_top - target - guard - 48);
        if (real_done && imaginary_done) { completed = true; break; }
        mpc_mul_fr(term, power, coefficient, MPC_RNDNN);
        if (order) mpc_add(asymptotic, asymptotic, term, MPC_RNDNN);
        else mpc_sub(asymptotic, asymptotic, term, MPC_RNDNN);
        mpc_mul(power, power, square, MPC_RNDNN); mpfr_mul(real_power, real_power, real_square, MPFR_RNDN);
    }
    ok = completed;
    if (ok) {
        if (order && !(order & 1)) mpc_neg(answer, answer, MPC_RNDNN);
        if (reflected) {
            /* Exact floor reduction and MPC products are independent of the native quarter-distance
             * path. Axis identities avoid introducing a pi-rounding residual at an exact phase zero. */
            mpfr_const_pi(two_pi, MPFR_RNDN);
            mpc_mul_fr(point, reflection_source, two_pi, MPC_RNDNN);
            if (phase_axis) {
                mpfr_sinh_cosh(bound, imag_bound, mpc_imagref(point), MPFR_RNDN);
                mpfr_set_zero(mpc_realref(inverse), 1);
                mpfr_div(mpc_imagref(inverse), phase_half ? bound : imag_bound,
                    phase_half ? imag_bound : bound, MPFR_RNDN);
                mpfr_neg(mpc_imagref(inverse), mpc_imagref(inverse), MPFR_RNDN);
                mpfr_sqr(denominator, phase_half ? imag_bound : bound, MPFR_RNDN);
                mpfr_ui_div(mpc_realref(square), 1, denominator, MPFR_RNDN);
                if (!phase_half) mpfr_neg(mpc_realref(square), mpc_realref(square), MPFR_RNDN);
                mpfr_set_zero(mpc_imagref(square), 1);
            } else {
                mpc_tan(term, point, MPC_RNDNN); mpc_ui_div(inverse, 1, term, MPC_RNDNN);
                mpc_sin(term, point, MPC_RNDNN); mpc_sqr(term, term, MPC_RNDNN);
                mpc_ui_div(square, 1, term, MPC_RNDNN);
            }
            if (!order) mpc_set(term, inverse, MPC_RNDNN);
            else {
                if (order == 1) mpc_set(term, square, MPC_RNDNN);
                else if (order == 2) mpc_mul(term, inverse, square, MPC_RNDNN);
                else {
                    mpc_sqr(term, inverse, MPC_RNDNN); mpc_mul_ui(term, term, 3, MPC_RNDNN);
                    mpc_add_ui(term, term, 1, MPC_RNDNN); mpc_mul(term, term, square, MPC_RNDNN);
                }
            }
            mpfr_pow_ui(coefficient, two_pi, order + 1, MPFR_RNDN);
            if (order > 1) mpfr_mul_2ui(coefficient, coefficient, 1, MPFR_RNDN);
            mpc_mul_fr(term, term, coefficient, MPC_RNDNN);
            if (order & 1) mpc_sub(answer, term, answer, MPC_RNDNN);
            else mpc_sub(answer, answer, term, MPC_RNDNN);
        }
        ok = mpfr_number_p(mpc_realref(answer)) && mpfr_number_p(mpc_imagref(answer));
        if (ok) mpc_set(output, answer, MPC_RNDNN);
    }
finish:
    mpc_clear(original); mpc_clear(point); mpc_clear(inverse); mpc_clear(square); mpc_clear(power);
    mpc_clear(reflection_source);
    mpc_clear(sum); mpc_clear(asymptotic); mpc_clear(term); mpc_clear(answer);
    mpfr_clears(factorial, coefficient, two_pi, denominator, real_inverse, real_square, real_power,
                bound, imag_bound, (mpfr_ptr)0);
    return ok;
}
