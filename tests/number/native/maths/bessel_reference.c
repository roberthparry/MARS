/**
 * @file bessel_reference.c
 * @brief Independent integer MPFR J values and widened MPC cylinder recurrences.
 *
 * Original coordinates enter MPFR/MPC before recurrence work. Complex Gamma uses the separate
 * zeta-derived Stirling oracle; ordinary real Gamma uses MPFR. Independent guard budgets can
 * establish stable output rounding without consulting a candidate Bessel value.
 */
#include <limits.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"
#include "bessel_reference.h"

static bool capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = test_num2_real_to_mpfr(real, mpc_realref(output)) &&
              test_num2_real_to_mpfr(imaginary, mpc_imagref(output));
    num2_destroy(&real);
    num2_destroy(&imaginary);
    return ok;
}

/* All numerical reference digits come from MPFR/MPC, never the candidate's cylinder or Gamma work. */
static bool cylinder_reference(number2_t order, number2_t argument, bool modified, bool struve,
                                size_t guard, mpc_ptr output)
{
    size_t target = output ? (size_t)mpfr_get_prec(mpc_realref(output)) : 0;
    if (!target || !guard || guard > 32768 || target + guard > 131072) return false;
    size_t working = target + guard;
    mpc_t nu, z, half, square, term, sum, denominator, power, gamma, result;
    mpc_init2(nu, working); mpc_init2(z, working); mpc_init2(half, working); mpc_init2(square, working);
    mpc_init2(term, working); mpc_init2(sum, working); mpc_init2(denominator, working);
    mpc_init2(power, working); mpc_init2(gamma, working); mpc_init2(result, working);
    mpfr_t norm, bound, threshold;
    mpfr_inits2(working, norm, bound, threshold, (mpfr_ptr)0);
    bool ok = capture(order, nu) && capture(argument, z), completed = false;
    bool reflected_sign = false;
    if (ok && struve && mpfr_zero_p(mpc_imagref(nu)) && mpfr_sgn(mpc_realref(nu)) < 0) {
        mpfr_mul_2ui(norm, mpc_realref(nu), 1, MPFR_RNDN);
        if (mpfr_integer_p(norm) && mpfr_fits_slong_p(norm, MPFR_RNDN)) {
            long twice = mpfr_get_si(norm, MPFR_RNDN);
            if (twice % 2) {
                reflected_sign = !modified && (((0ul - (unsigned long)twice - 1) / 2) & 1);
                mpc_neg(nu, nu, MPC_RNDNN);
                struve = false;
            }
        }
    }
    long integral_order = 0;
    bool integral = ok && mpfr_zero_p(mpc_imagref(nu)) && mpfr_integer_p(mpc_realref(nu)) &&
                    mpfr_fits_slong_p(mpc_realref(nu), MPFR_RNDN);
    if (integral) integral_order = mpfr_get_si(mpc_realref(nu), MPFR_RNDN);
    if (ok && !struve && !modified && integral && mpfr_zero_p(mpc_imagref(z))) {
        mpfr_jn(mpc_realref(result), integral_order, mpc_realref(z), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(result), 1);
        completed = true;
    } else if (ok && mpfr_zero_p(mpc_realref(z)) && mpfr_zero_p(mpc_imagref(z))) {
        mpc_add_ui(power, nu, struve ? 1 : 0, MPC_RNDNN);
        bool zero_power = mpfr_zero_p(mpc_realref(power)) && mpfr_zero_p(mpc_imagref(power));
        ok = zero_power || (!struve && integral) || mpfr_sgn(mpc_realref(power)) > 0;
        if (ok) {
            mpc_set_ui(result, !struve && zero_power, MPC_RNDNN);
            if (struve && zero_power) {
                mpfr_const_pi(norm, MPFR_RNDN);
                mpfr_ui_div(mpc_realref(result), 2, norm, MPFR_RNDN);
            }
            completed = true;
        }
    } else if (ok) {
        bool reverse = !struve && integral && integral_order < 0 && !modified && (integral_order % 2);
        if (!struve && integral && integral_order < 0) mpc_neg(nu, nu, MPC_RNDNN);
        int rotate = 0;
        if (!integral && mpfr_zero_p(mpc_imagref(nu)) && mpfr_zero_p(mpc_imagref(z)) &&
            mpfr_sgn(mpc_realref(z)) < 0) {
            mpfr_mul_2ui(norm, mpc_realref(nu), 1, MPFR_RNDN);
            if (mpfr_integer_p(norm) && mpfr_fits_slong_p(norm, MPFR_RNDN)) {
                long twice = mpfr_get_si(norm, MPFR_RNDN) + (struve ? 2 : 0);
                if (twice % 2) {
                    int residue = (int)((twice % 4 + 4) % 4);
                    rotate = (residue == 1 ? 1 : -1) * (mpfr_signbit(mpc_imagref(z)) ? -1 : 1);
                    mpc_neg(z, z, MPC_RNDNN);
                }
            }
        }
        mpc_div_2ui(half, z, 1, MPC_RNDNN);
        mpc_sqr(square, half, MPC_RNDNN);
        if (!modified) mpc_neg(square, square, MPC_RNDNN);
        mpc_set_ui(term, 1, MPC_RNDNN); mpc_set_ui(sum, 1, MPC_RNDNN);
        for (unsigned long k = 1; k <= 200000; ++k) {
            mpc_add_ui(denominator, nu, k, MPC_RNDNN);
            if (struve) {
                mpfr_add_d(mpc_realref(denominator), mpc_realref(denominator), .5, MPFR_RNDN);
                mpc_mul_ui(denominator, denominator, 2 * k + 1, MPC_RNDNN);
                mpc_div_2ui(denominator, denominator, 1, MPC_RNDNN);
            } else mpc_mul_ui(denominator, denominator, k, MPC_RNDNN);
            mpc_mul(term, term, square, MPC_RNDNN);
            mpc_div(term, term, denominator, MPC_RNDNN);
            mpc_add(sum, sum, term, MPC_RNDNN);
            mpc_norm(norm, term, MPFR_RNDU); mpc_norm(bound, sum, MPFR_RNDD);
            if (mpfr_cmp_ui(bound, 1) < 0) mpfr_set_ui(bound, 1, MPFR_RNDN);
            mpfr_mul_2si(threshold, bound, -(long)(2 * working - 32), MPFR_RNDD);
            if (k > 32 && mpfr_number_p(norm) && mpfr_lessequal_p(norm, threshold)) {
                completed = true;
                break;
            }
            if (!mpfr_number_p(norm)) break;
        }
        mpc_add_ui(denominator, nu, 1, MPC_RNDNN);
        if (struve) mpfr_add_d(mpc_realref(denominator), mpc_realref(denominator), .5, MPFR_RNDN);
        if (completed && mpfr_zero_p(mpc_imagref(denominator))) {
            mpfr_gamma(mpc_realref(gamma), mpc_realref(denominator), MPFR_RNDN);
            mpfr_set_zero(mpc_imagref(gamma), 1);
        } else if (completed) {
            number2_t real = test_num2_from_mpfr(mpc_realref(denominator));
            number2_t imaginary = test_num2_from_mpfr(mpc_imagref(denominator));
            number2_t input = num2_create_from_parts(real, imaginary);
            ok = test_gamma_complex_reference(input, false, 128, gamma);
            num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&input);
        }
        if (completed && ok) {
            mpc_add_ui(denominator, nu, struve ? 1 : 0, MPC_RNDNN);
            mpc_pow(power, half, denominator, MPC_RNDNN);
            if (struve) {
                mpfr_const_pi(norm, MPFR_RNDN);
                mpfr_sqrt(norm, norm, MPFR_RNDN);
                mpfr_div_2ui(norm, norm, 1, MPFR_RNDN);
                mpc_mul_fr(gamma, gamma, norm, MPC_RNDNN);
            }
            mpc_mul(result, sum, power, MPC_RNDNN);
            mpc_div(result, result, gamma, MPC_RNDNN);
            if (reverse) mpc_neg(result, result, MPC_RNDNN);
            if (rotate) mpc_mul_i(result, result, rotate, MPC_RNDNN);
        }
    }
    ok = ok && completed && mpfr_number_p(mpc_realref(result)) && mpfr_number_p(mpc_imagref(result));
    if (ok && reflected_sign) mpc_neg(result, result, MPC_RNDNN);
    if (ok) mpc_set(output, result, MPC_RNDNN);
    mpc_clear(nu); mpc_clear(z); mpc_clear(half); mpc_clear(square); mpc_clear(term); mpc_clear(sum);
    mpc_clear(denominator); mpc_clear(power); mpc_clear(gamma); mpc_clear(result);
    mpfr_clears(norm, bound, threshold, (mpfr_ptr)0);
    return ok;
}

/* Retain the existing independent Bessel oracle as the non-Struve cylinder column. */
bool test_bessel_reference(number2_t order, number2_t argument, bool modified, size_t guard, mpc_ptr output)
{
    return cylinder_reference(order, argument, modified, false, guard, output);
}

/* Compute the Struve column from independent two-denominator recurrence and Gamma work. */
bool test_struve_reference(number2_t order, number2_t argument, bool modified, size_t guard, mpc_ptr output)
{
    return cylinder_reference(order, argument, modified, true, guard, output);
}
