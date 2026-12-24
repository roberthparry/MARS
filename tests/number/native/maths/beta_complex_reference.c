/**
 * @file beta_complex_reference.c
 * @brief Independent exact-ratio sums and widened MPC/MPFR complex Beta references.
 *
 * Gamma compositions use the separate zeta-derived Stirling reference. Real-axis work uses MPFR
 * Gamma or log-absolute-Gamma plus explicit analytic phase turns. No candidate Beta calculation,
 * candidate Gamma result or native coefficient enters this developer-only reference.
 */
#include <math.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"
#include "beta_complex_reference.h"

static bool gamma_reference(number2_t source, bool logarithmic, mpc_ptr output)
{
    if (!num2_is_real(source)) return test_gamma_complex_reference(source, logarithmic, 160, output);
    size_t working = (size_t)mpfr_get_prec(mpc_realref(output));
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    mpfr_t x, phase, pi;
    mpfr_inits2(working, x, phase, pi, (mpfr_ptr)0);
    bool ok = test_num2_real_to_mpfr(real, x) && mpfr_number_p(x) &&
              !(mpfr_sgn(x) <= 0 && mpfr_integer_p(x));
    if (ok && logarithmic) {
        int sign;
        mpfr_lgamma(mpc_realref(output), &sign, x, MPFR_RNDN);
        if (mpfr_sgn(x) < 0) {
            mpfr_floor(phase, x); mpfr_const_pi(pi, MPFR_RNDN);
            mpfr_mul(phase, phase, pi, MPFR_RNDN);
            if (signbit(num2_to_double(imaginary))) mpfr_neg(phase, phase, MPFR_RNDN);
        } else mpfr_set_zero(phase, 1);
        mpfr_set(mpc_imagref(output), phase, MPFR_RNDN);
    } else if (ok) {
        mpfr_gamma(mpc_realref(output), x, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(output), 1);
    }
    if (ok) ok = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output));
    mpfr_clears(x, phase, pi, (mpfr_ptr)0);
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

/* Direct hyperbolic reflection is independent of the candidate's exponentially scaled denominator.
 * Its principal logarithm is unwrapped into the analytic half-plane interval centred on pi*(x-1/2). */
static void reflection_reference(mpq_srcptr real, mpq_srcptr imaginary, bool logarithmic, mpc_ptr answer)
{
    mpfr_prec_t working = mpfr_get_prec(mpc_realref(answer));
    mpfr_t x, y, sine, cosine, hyperbolic, pi, phase, turns;
    mpfr_inits2(working, x, y, sine, cosine, hyperbolic, pi, phase, turns, (mpfr_ptr)0);
    mpc_t denominator;
    mpc_init2(denominator, working);
    mpfr_set_q(x, real, MPFR_RNDN); mpfr_set_q(y, imaginary, MPFR_RNDN);
    int sign = mpfr_sgn(y);
    mpfr_sinpi(sine, x, MPFR_RNDN); mpfr_cospi(cosine, x, MPFR_RNDN);
    mpfr_const_pi(pi, MPFR_RNDN); mpfr_mul(y, y, pi, MPFR_RNDN);
    mpfr_cosh(hyperbolic, y, MPFR_RNDN);
    mpfr_mul(mpc_realref(denominator), sine, hyperbolic, MPFR_RNDN);
    mpfr_sinh(hyperbolic, y, MPFR_RNDN);
    mpfr_mul(mpc_imagref(denominator), cosine, hyperbolic, MPFR_RNDN);
    mpc_set_fr(answer, pi, MPC_RNDNN); mpc_div(answer, answer, denominator, MPC_RNDNN);
    if (logarithmic) {
        mpc_log(answer, answer, MPC_RNDNN);
        mpfr_sub_d(phase, x, .5, MPFR_RNDN); mpfr_mul(phase, phase, pi, MPFR_RNDN);
        if (sign < 0) mpfr_neg(phase, phase, MPFR_RNDN);
        mpfr_sub(turns, phase, mpc_imagref(answer), MPFR_RNDN);
        mpfr_mul_2ui(pi, pi, 1, MPFR_RNDN); mpfr_div(turns, turns, pi, MPFR_RNDN);
        mpfr_rint(turns, turns, MPFR_RNDN); mpfr_mul(turns, turns, pi, MPFR_RNDN);
        mpfr_add(mpc_imagref(answer), mpc_imagref(answer), turns, MPFR_RNDN);
    }
    mpc_clear(denominator);
    mpfr_clears(x, y, sine, cosine, hyperbolic, pi, phase, turns, (mpfr_ptr)0);
}

/* Direct MPFR sinh and independent MPC rising factors check the native series/scaled composition. */
static void integer_pair_reference(mpq_srcptr imaginary, const unsigned indices[2], bool logarithmic,
                                    mpc_ptr answer)
{
    mpfr_prec_t working = mpfr_get_prec(mpc_realref(answer));
    mpfr_t y, k, base, factorial, pi;
    mpfr_inits2(working, y, k, base, factorial, pi, (mpfr_ptr)0);
    mpc_t factor, term;
    mpc_init2(factor, working); mpc_init2(term, working);
    mpfr_set_q(y, imaginary, MPFR_RNDN); mpfr_abs(k, y, MPFR_RNDN);
    mpfr_const_pi(pi, MPFR_RNDN); mpfr_mul(k, k, pi, MPFR_RNDN);
    unsigned bits = 64u - (unsigned)__builtin_clzll((size_t)working + 32);
    if (mpfr_get_exp(k) > (mpfr_exp_t)bits) {
        mpfr_mul_2ui(base, k, 1, MPFR_RNDN); mpfr_log(base, base, MPFR_RNDN);
        mpfr_sub(base, base, k, MPFR_RNDN);
        if (!logarithmic) mpfr_exp(base, base, MPFR_RNDN);
    } else {
        mpfr_sinh(base, k, MPFR_RNDN); mpfr_div(base, k, base, MPFR_RNDN);
        if (logarithmic) mpfr_log(base, base, MPFR_RNDN);
    }
    if (logarithmic) mpc_set_fr(answer, base, MPC_RNDNN);
    else mpc_set_ui(answer, 1, MPC_RNDNN);
    for (unsigned side = 0; side < 2; ++side) {
        for (unsigned index = 1; index < indices[side]; ++index) {
            mpfr_set_ui(mpc_realref(factor), index, MPFR_RNDN);
            mpfr_set(mpc_imagref(factor), y, MPFR_RNDN);
            if (side) mpfr_neg(mpc_imagref(factor), mpc_imagref(factor), MPFR_RNDN);
            if (logarithmic) { mpc_log(term, factor, MPC_RNDNN); mpc_add(answer, answer, term, MPC_RNDNN); }
            else mpc_mul(answer, answer, factor, MPC_RNDNN);
        }
    }
    mpfr_fac_ui(factorial, indices[0] + indices[1] - 1, MPFR_RNDN);
    if (logarithmic) {
        mpfr_log(factorial, factorial, MPFR_RNDN);
        mpc_sub_fr(answer, answer, factorial, MPC_RNDNN);
    } else {
        mpc_mul_fr(answer, answer, base, MPC_RNDNN); mpc_div_fr(answer, answer, factorial, MPC_RNDNN);
    }
    if (indices[0] == indices[1]) mpfr_set_zero(mpc_imagref(answer), 1);
    mpc_clear(factor); mpc_clear(term);
    mpfr_clears(y, k, base, factorial, pi, (mpfr_ptr)0);
}

/* Three independent MPC powers and MPFR zeta coefficients check the native factored recurrence.
 * This reference uses unrestricted wider terms and direct rising-factor logarithms instead of the
 * candidate's sixteen-term admission, reciprocal-sum coefficients and log1p/atan corrections. */
static bool integer_series_reference(mpq_t ratios[4], const unsigned indices[2], bool logarithmic,
                                       mpc_ptr answer)
{
    mpfr_prec_t working = mpfr_get_prec(mpc_realref(answer));
    mpc_t argument[3], power[3], term, temporary;
    mpq_t sum;
    mpq_init(sum); mpq_add(sum, ratios[1], ratios[3]);
    mpfr_exp_t rho = LONG_MIN;
    for (unsigned index = 0; index < 3; ++index) {
        mpc_init2(argument[index], working); mpc_init2(power[index], working);
        mpc_set_ui(argument[index], 0, MPC_RNDNN);
        mpfr_set_q(mpc_imagref(argument[index]), index == 2 ? sum : ratios[2 * index + 1], MPFR_RNDN);
        mpc_sqr(power[index], argument[index], MPC_RNDNN);
        if (!mpfr_zero_p(mpc_imagref(argument[index]))) {
            mpfr_exp_t exponent = mpfr_get_exp(mpc_imagref(argument[index])) + 1;
            if (exponent > rho) rho = exponent;
        }
    }
    mpc_init2(term, working); mpc_init2(temporary, working);
    mpfr_t coefficient;
    mpfr_init2(coefficient, working);
    mpc_set_ui(answer, 0, MPC_RNDNN);
    bool completed = false;
    for (unsigned long order = 2; order < 100000; ++order) {
        mpc_add(term, power[0], power[1], MPC_RNDNN); mpc_sub(term, term, power[2], MPC_RNDNN);
        mpfr_zeta_ui(coefficient, order, MPFR_RNDN); mpfr_div_ui(coefficient, coefficient, order, MPFR_RNDN);
        mpc_mul_fr(term, term, coefficient, MPC_RNDNN);
        if (order & 1) mpc_neg(term, term, MPC_RNDNN);
        mpc_add(answer, answer, term, MPC_RNDNN);
        if ((__int128)(order + 1) * rho + 3 < -(__int128)working - 32) { completed = true; break; }
        for (unsigned index = 0; index < 3; ++index)
            mpc_mul(power[index], power[index], argument[index], MPC_RNDNN);
    }
    const unsigned count[] = {indices[0] - 1, indices[1] - 1, indices[0] + indices[1] - 1};
    for (unsigned side = 0; side < 3 && completed; ++side) {
        for (unsigned index = 1; index <= count[side]; ++index) {
            mpc_set(temporary, argument[side], MPC_RNDNN);
            mpfr_set_ui(mpc_realref(temporary), index, MPFR_RNDN);
            mpc_log(term, temporary, MPC_RNDNN);
            if (side == 2) mpc_sub(answer, answer, term, MPC_RNDNN);
            else mpc_add(answer, answer, term, MPC_RNDNN);
        }
    }
    if (completed && !logarithmic) mpc_exp(answer, answer, MPC_RNDNN);
    for (unsigned index = 0; index < 3; ++index) { mpc_clear(argument[index]); mpc_clear(power[index]); }
    mpc_clear(term); mpc_clear(temporary); mpfr_clear(coefficient); mpq_clear(sum);
    return completed;
}

/* Exact coordinate sums and source spans are reference computations, independent of native addition. */
bool test_beta_complex_reference(number2_t a, number2_t b, bool logarithmic, size_t guard, mpc_ptr output)
{
    if (!output || !guard || guard > 65536 || !num2_is_finite(a) || !num2_is_finite(b)) return false;
    number2_t coordinates[] = {num2_real_part(a), num2_imag_part(a), num2_real_part(b), num2_imag_part(b)};
    mpq_t ratios[4], sums[2];
    for (unsigned index = 0; index < 4; ++index) mpq_init(ratios[index]);
    mpq_inits(sums[0], sums[1], NULL);
    bool ok = true;
    size_t span = 0;
    for (unsigned index = 0; index < 4 && ok; ++index) {
        ok = (num2_is_exact(coordinates[index]) || !num2_constant_name(coordinates[index])) &&
             test_num2_to_q(coordinates[index], ratios[index]);
        if (ok) {
            size_t bits = mpz_sizeinbase(mpq_numref(ratios[index]), 2) + mpz_sizeinbase(mpq_denref(ratios[index]), 2);
            if (bits > span) span = bits;
        }
    }
    size_t target = (size_t)mpfr_get_prec(mpc_realref(output)), working = 0;
    if (target > 65000 || guard > 65000 || span > 65000) ok = false;
    if (ok) { working = target + guard + 96 + span; if (working > 65000) ok = false; }
    number2_t sum = {0};
    unsigned paired[2] = {0}, near_integer[2] = {0};
    if (ok) {
        mpq_add(sums[0], ratios[0], ratios[2]); mpq_add(sums[1], ratios[1], ratios[3]);
        number2_t real = test_num2_from_q(sums[0]), imaginary = test_num2_from_q(sums[1]);
        if (num2_is_valid(real) && num2_is_valid(imaginary)) sum = num2_create_from_parts(real, imaginary);
        num2_destroy(&real); num2_destroy(&imaginary);
        ok = num2_is_valid(sum);
        bool pair = !mpq_sgn(sums[1]) && mpq_sgn(ratios[1]);
        for (unsigned index = 0; index < 2 && pair; ++index) {
            mpq_srcptr real = ratios[2 * index];
            pair = mpz_cmp_ui(mpq_denref(real), 1) == 0 && mpq_sgn(real) > 0 && mpq_cmp_ui(real, 8, 1) <= 0;
            if (pair) paired[index] = (unsigned)mpz_get_ui(mpq_numref(real));
        }
        if (!pair || paired[0] + paired[1] > 8) paired[0] = paired[1] = 0;
        bool near = mpq_sgn(ratios[1]) && mpq_sgn(ratios[3]);
        long largest = LONG_MIN;
        for (unsigned index = 0; index < 2 && near; ++index) {
            mpq_srcptr real = ratios[2 * index], imaginary = ratios[2 * index + 1];
            near = mpz_cmp_ui(mpq_denref(real), 1) == 0 && mpq_sgn(real) > 0 && mpq_cmp_ui(real, 8, 1) <= 0;
            if (near) near_integer[index] = (unsigned)mpz_get_ui(mpq_numref(real));
            long upper = (long)mpz_sizeinbase(mpq_numref(imaginary), 2) -
                         (long)mpz_sizeinbase(mpq_denref(imaginary), 2) + 1;
            if (upper > largest) largest = upper;
        }
        if (!near || largest > -8 || near_integer[0] + near_integer[1] > 8)
            near_integer[0] = near_integer[1] = 0;
        if (near_integer[0] == 1 && near_integer[1] == 1 && largest < 0) {
            size_t required = target + guard + 160 + 2 * (size_t)-largest;
            if (required > working) working = required;
            if (working > 65000) ok = false;
        }
        if (paired[0]) {
            size_t n = mpz_sizeinbase(mpq_numref(ratios[1]), 2), d = mpz_sizeinbase(mpq_denref(ratios[1]), 2);
            size_t required = target + guard + 160 + (d > n ? 2 * (d - n + 2) : 0);
            if (required > working) working = required;
            if (working > 65000) ok = false;
        }
        bool same_sign = mpq_sgn(ratios[1]) == mpq_sgn(ratios[3]);
        long sum_upper = mpq_sgn(sums[1]) ?
            (long)mpz_sizeinbase(mpq_numref(sums[1]), 2) -
            (long)mpz_sizeinbase(mpq_denref(sums[1]), 2) + 1 : LONG_MIN;
        bool separated_unit = near_integer[0] == 1 && near_integer[1] == 1 &&
                              sum_upper != LONG_MIN && sum_upper >= largest - 16;
        if (near_integer[0] && (paired[0] || same_sign || separated_unit)) {
            /* These bounded integer neighbourhoods have separated non-zero components: equal
             * conjugates are real; unequal conjugates have a non-zero short phase; same-sign
             * phases cannot cancel. The unit pair retains its exact original imaginary sum.
             * Relative source capture needs the output budget, not numerator+denominator bit
             * lengths added again. Two tiny-coordinate widths retain quadratic logarithms. */
            size_t cancellation = largest < 0 ? 2 * (size_t)-largest : 0;
            if (sum_upper != LONG_MIN && sum_upper < largest)
                cancellation += (size_t)(largest - sum_upper) + 8;
            working = target + guard + 256 + cancellation;
            if (working > 65000) ok = false;
        }
    }
    if (ok) {
        mpc_t ga, gb, gs, answer;
        mpc_init2(ga, working); mpc_init2(gb, working); mpc_init2(gs, working); mpc_init2(answer, working);
        bool reflection = mpq_cmp_ui(sums[0], 1, 1) == 0 && !mpq_sgn(sums[1]) && mpq_sgn(ratios[1]);
        unsigned partner = 2;
        unsigned long index = 0;
        for (unsigned candidate = 0; candidate < 2; ++candidate) {
            mpq_srcptr real = ratios[2 * candidate], imaginary = ratios[2 * candidate + 1];
            if (!mpq_sgn(imaginary) && mpz_cmp_ui(mpq_denref(real), 1) == 0 &&
                mpz_sgn(mpq_numref(real)) > 0 && mpz_fits_ulong_p(mpq_numref(real))) {
                unsigned long n = mpz_get_ui(mpq_numref(real));
                if (n <= 4096 && (!index || n < index)) { partner = candidate; index = n; }
            }
        }
        if (paired[0]) integer_pair_reference(ratios[1], paired, logarithmic, answer);
        else if (near_integer[0]) ok = integer_series_reference(ratios, near_integer, logarithmic, answer);
        else if (index) {
            unsigned other = partner ? 0 : 2;
            mpfr_set_q(mpc_realref(ga), ratios[other], MPFR_RNDN);
            mpfr_set_q(mpc_imagref(ga), ratios[other + 1], MPFR_RNDN);
            if (logarithmic) {
                mpfr_set_ui(mpc_realref(answer), index, MPFR_RNDN);
                mpfr_lngamma(mpc_realref(answer), mpc_realref(answer), MPFR_RNDN);
                mpfr_set_zero(mpc_imagref(answer), 1);
            } else {
                mpfr_fac_ui(mpc_realref(answer), index - 1, MPFR_RNDN);
                mpfr_set_zero(mpc_imagref(answer), 1);
            }
            for (unsigned long term = 0; term < index; ++term) {
                mpc_add_ui(gb, ga, term, MPC_RNDNN);
                if (logarithmic) { mpc_log(gs, gb, MPC_RNDNN); mpc_sub(answer, answer, gs, MPC_RNDNN); }
                else mpc_div(answer, answer, gb, MPC_RNDNN);
            }
        } else if (reflection) {
            reflection_reference(ratios[0], ratios[1], logarithmic, answer);
        } else {
            ok = gamma_reference(a, logarithmic, ga) && gamma_reference(b, logarithmic, gb) &&
                 gamma_reference(sum, logarithmic, gs);
            if (ok && logarithmic) { mpc_add(answer, ga, gb, MPC_RNDNN); mpc_sub(answer, answer, gs, MPC_RNDNN); }
            else if (ok) { mpc_mul(answer, ga, gb, MPC_RNDNN); mpc_div(answer, answer, gs, MPC_RNDNN); }
        }
        if (ok) {
            ok = mpfr_number_p(mpc_realref(answer)) && mpfr_number_p(mpc_imagref(answer));
            if (ok) mpc_set(output, answer, MPC_RNDNN);
        }
        mpc_clear(ga); mpc_clear(gb); mpc_clear(gs); mpc_clear(answer);
    }
    num2_destroy(&sum);
    for (unsigned index = 0; index < 4; ++index) { num2_destroy(coordinates + index); mpq_clear(ratios[index]); }
    mpq_clears(sums[0], sums[1], NULL);
    return ok;
}
