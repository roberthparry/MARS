/**
 * @file bessel_half_reference.c
 * @brief Independent MPC half-order identities and exact factorial coefficients for cylinder references.
 *
 * Principal roots determine negative-axis cut banks. J/I use sine/cosine identities, H/L use
 * an affine factor, and Y reflects J. K evaluates a finite polynomial by Horner's rule with
 * independently constructed exact factorial coefficients. No candidate numerical operation is called.
 */
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdbool.h>

#include "bessel_half_reference.h"

static bool cylinder(mpc_ptr output, mpc_srcptr argument, long twice, bool modified)
{
    mpfr_prec_t precision = mpfr_get_prec(mpc_realref(output));
    mpc_t root, scale, sine, cosine, factor;
    mpc_init2(root, precision); mpc_init2(scale, precision); mpc_init2(sine, precision);
    mpc_init2(cosine, precision); mpc_init2(factor, precision);
    mpfr_t coefficient;
    mpfr_init2(coefficient, precision);
    mpfr_const_pi(coefficient, MPFR_RNDN);
    mpfr_ui_div(coefficient, 2, coefficient, MPFR_RNDN);
    mpfr_sqrt(coefficient, coefficient, MPFR_RNDN);
    mpc_sqrt(root, argument, MPC_RNDNN);
    mpc_ui_div(scale, 1, root, MPC_RNDNN);
    mpc_mul_fr(scale, scale, coefficient, MPC_RNDNN);
    if (modified) {
        mpc_sinh(sine, argument, MPC_RNDNN);
        mpc_cosh(cosine, argument, MPC_RNDNN);
    } else {
        mpc_sin(sine, argument, MPC_RNDNN);
        mpc_cos(cosine, argument, MPC_RNDNN);
    }
    if (twice == 1)
        mpc_set(factor, sine, MPC_RNDNN);
    else if (twice == -1)
        mpc_set(factor, cosine, MPC_RNDNN);
    else if (twice == 3) {
        mpc_div(factor, sine, argument, MPC_RNDNN);
        if (modified)
            mpc_sub(factor, cosine, factor, MPC_RNDNN);
        else
            mpc_sub(factor, factor, cosine, MPC_RNDNN);
    } else {
        mpc_div(factor, cosine, argument, MPC_RNDNN);
        if (modified)
            mpc_sub(factor, sine, factor, MPC_RNDNN);
        else {
            mpc_add(factor, factor, sine, MPC_RNDNN);
            mpc_neg(factor, factor, MPC_RNDNN);
        }
    }
    mpc_mul(output, scale, factor, MPC_RNDNN);
    bool finite = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output));
    mpfr_clear(coefficient);
    mpc_clear(root); mpc_clear(scale); mpc_clear(sine); mpc_clear(cosine); mpc_clear(factor);
    return finite;
}

static bool finite_k(mpc_ptr output, mpc_srcptr argument, unsigned degree)
{
    mpfr_prec_t precision = mpfr_get_prec(mpc_realref(output));
    mpz_t numerator, denominator, factorial;
    mpz_inits(numerator, denominator, factorial, NULL);
    mpfr_t coefficient;
    mpfr_init2(coefficient, precision);
    mpc_t polynomial, root, exponential;
    mpc_init2(polynomial, precision); mpc_init2(root, precision); mpc_init2(exponential, precision);
    mpc_set_ui(polynomial, 0, MPC_RNDNN);
    for (unsigned step = degree + 1; step-- > 0;) {
        mpz_fac_ui(numerator, degree + step);
        mpz_fac_ui(denominator, step);
        mpz_fac_ui(factorial, degree - step);
        mpz_mul(denominator, denominator, factorial);
        mpz_mul_2exp(denominator, denominator, step);
        mpz_divexact(numerator, numerator, denominator);
        mpfr_set_z(coefficient, numerator, MPFR_RNDN);
        mpc_div(polynomial, polynomial, argument, MPC_RNDNN);
        mpc_add_fr(polynomial, polynomial, coefficient, MPC_RNDNN);
    }
    mpfr_const_pi(coefficient, MPFR_RNDN);
    mpfr_div_2ui(coefficient, coefficient, 1, MPFR_RNDN);
    mpfr_sqrt(coefficient, coefficient, MPFR_RNDN);
    mpc_sqrt(root, argument, MPC_RNDNN);
    mpc_ui_div(root, 1, root, MPC_RNDNN);
    mpc_mul_fr(root, root, coefficient, MPC_RNDNN);
    mpc_neg(exponential, argument, MPC_RNDNN);
    mpc_exp(exponential, exponential, MPC_RNDNN);
    mpc_mul(output, polynomial, root, MPC_RNDNN);
    mpc_mul(output, output, exponential, MPC_RNDNN);
    bool finite = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output));
    mpc_clear(polynomial); mpc_clear(root); mpc_clear(exponential);
    mpfr_clear(coefficient);
    mpz_clears(numerator, denominator, factorial, NULL);
    return finite;
}

/* Independent working identities are widened by their caller before final fixture rounding. */
bool bessel_half_reference(unsigned family, long twice_order, mpc_srcptr argument, mpc_ptr output)
{
    if (!argument || !output || argument == output || family >= 6 || twice_order < -33 || twice_order > 33 ||
        !(twice_order % 2) || mpfr_get_prec(mpc_realref(output)) != mpfr_get_prec(mpc_imagref(output)))
        return false;
    unsigned magnitude = (unsigned)(twice_order < 0 ? -twice_order : twice_order);
    if (family == 5)
        return finite_k(output, argument, (magnitude - 1) / 2);
    if (magnitude > 3 || ((family == 2 || family == 3) && twice_order > 1))
        return false;
    if (family == 4) {
        bool finite = cylinder(output, argument, -twice_order, false);
        if ((twice_order % 4 + 4) % 4 == 1)
            mpc_neg(output, output, MPC_RNDNN);
        return finite;
    }
    if ((family == 2 || family == 3) && twice_order < 0) {
        bool finite = cylinder(output, argument, -twice_order, family == 3);
        if (family == 2 && twice_order == -3)
            mpc_neg(output, output, MPC_RNDNN);
        return finite;
    }
    if (family < 2)
        return cylinder(output, argument, twice_order, family == 1);
    mpfr_prec_t precision = mpfr_get_prec(mpc_realref(output));
    mpc_t root, factor;
    mpc_init2(root, precision); mpc_init2(factor, precision);
    mpfr_t scale;
    mpfr_init2(scale, precision);
    mpfr_const_pi(scale, MPFR_RNDN);
    mpfr_ui_div(scale, 2, scale, MPFR_RNDN);
    mpfr_sqrt(scale, scale, MPFR_RNDN);
    mpc_sqrt(root, argument, MPC_RNDNN);
    mpc_ui_div(root, 1, root, MPC_RNDNN);
    mpc_mul_fr(root, root, scale, MPC_RNDNN);
    if (family == 2) {
        mpc_cos(factor, argument, MPC_RNDNN);
        mpc_neg(factor, factor, MPC_RNDNN);
        mpc_add_ui(factor, factor, 1, MPC_RNDNN);
    } else {
        mpc_cosh(factor, argument, MPC_RNDNN);
        mpc_sub_ui(factor, factor, 1, MPC_RNDNN);
    }
    mpc_mul(output, root, factor, MPC_RNDNN);
    bool finite = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output));
    mpfr_clear(scale);
    mpc_clear(root); mpc_clear(factor);
    return finite;
}
