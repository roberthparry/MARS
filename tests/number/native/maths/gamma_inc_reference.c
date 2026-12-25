/**
 * @file gamma_inc_reference.c
 * @brief Independent MPC defining-series and exact-integer incomplete-Gamma compositions.
 *
 * A negative-coordinate series uses powers divided by factorials and a+n, independently of the
 * native positive-coordinate Pochhammer recurrence and continued fraction. Finite integer upper
 * polynomials preserve exact Cartesian zeros. Source dyadic spans and small-coordinate powers are
 * retained before reference rounding. Complete non-real Gamma uses the separately widened zeta
 * reference rather than the candidate's Bernoulli cache.
 */
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"
#include "gamma_inc_reference.h"

static bool capture(number_t source, mpfr_ptr destination)
{
    const char *name = num_constant_name(source);
    if (name && !strcmp(name, "π")) {
        mpfr_const_pi(destination, MPFR_RNDN);
        return true;
    }
    if (name && !strcmp(name, "e")) {
        mpfr_set_ui(destination, 1, MPFR_RNDN);
        mpfr_exp(destination, destination, MPFR_RNDN);
        return true;
    }
    if (name && !strcmp(name, "ln(2)")) {
        mpfr_const_log2(destination, MPFR_RNDN);
        return true;
    }
    return test_num_real_to_mpfr(source, destination);
}

static bool import(number_t source, mpc_ptr destination)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = num_is_valid(real) && num_is_valid(imaginary) &&
        capture(real, mpc_realref(destination)) && capture(imaginary, mpc_imagref(destination));
    num_destroy(&real);
    num_destroy(&imaginary);
    return ok;
}

static size_t source_budget(number_t source)
{
    size_t budget = num_get_prec_bits(source);
    if (num_constant_name(source) && !num_is_exact(source))
        return budget;
    number_t parts[] = {num_real_part(source), num_imag_part(source)};
    for (unsigned part = 0; part < 2; ++part) {
        number_t numerator = {0}, denominator = {0};
        if (number_real_fraction_parts(parts[part], &numerator, &denominator)) {
            size_t a = num_bit_length(numerator), b = num_bit_length(denominator);
            if (a != SIZE_MAX && b != SIZE_MAX && a + b > budget)
                budget = a + b;
        }
        num_destroy(&numerator);
        num_destroy(&denominator);
        num_destroy(parts + part);
    }
    return budget;
}

static bool e1(mpc_srcptr z, mpc_ptr result)
{
    mpfr_prec_t working = mpc_get_prec(result);
    mpc_t term, contribution, sum, negative, logarithm;
    mpc_init2(term, working); mpc_init2(contribution, working); mpc_init2(sum, working);
    mpc_init2(negative, working); mpc_init2(logarithm, working);
    mpfr_t norm, scale, euler;
    mpfr_inits2(working, norm, scale, euler, (mpfr_ptr)0);
    mpc_neg(negative, z, MPC_RNDNN);
    mpc_set_ui(term, 1, MPC_RNDNN); mpc_set_ui(sum, 0, MPC_RNDNN);
    bool converged = false;
    for (unsigned long index = 1; index < 200000; ++index) {
        mpc_mul(term, term, negative, MPC_RNDNN);
        mpc_div_ui(term, term, index, MPC_RNDNN);
        mpc_div_ui(contribution, term, index, MPC_RNDNN);
        mpc_add(sum, sum, contribution, MPC_RNDNN);
        mpc_abs(norm, contribution, MPFR_RNDU);
        mpc_abs(scale, sum, MPFR_RNDD);
        if (index > 32 && !mpfr_zero_p(scale) &&
            mpfr_get_exp(norm) < mpfr_get_exp(scale) - working + 32) {
            converged = true;
            break;
        }
    }
    if (converged) {
        mpc_log(logarithm, z, MPC_RNDNN);
        mpfr_const_euler(euler, MPFR_RNDN);
        mpc_add_fr(sum, sum, euler, MPC_RNDNN);
        mpc_add(sum, sum, logarithm, MPC_RNDNN);
        mpc_neg(result, sum, MPC_RNDNN);
    }
    mpc_clear(term); mpc_clear(contribution); mpc_clear(sum); mpc_clear(negative); mpc_clear(logarithm);
    mpfr_clears(norm, scale, euler, (mpfr_ptr)0);
    return converged;
}

static bool lower_series(mpc_srcptr a, mpc_srcptr z, mpc_ptr result)
{
    mpfr_prec_t working = mpc_get_prec(result);
    mpc_t power, term, sum, denominator, negative, factor;
    mpc_init2(power, working); mpc_init2(term, working); mpc_init2(sum, working);
    mpc_init2(denominator, working); mpc_init2(negative, working); mpc_init2(factor, working);
    mpfr_t norm, scale, radius, order_size;
    mpfr_inits2(working, norm, scale, radius, order_size, (mpfr_ptr)0);
    mpc_abs(radius, z, MPFR_RNDU); mpc_abs(order_size, a, MPFR_RNDU);
    mpc_set_ui(power, 1, MPC_RNDNN); mpc_ui_div(sum, 1, a, MPC_RNDNN);
    mpc_neg(negative, z, MPC_RNDNN);
    bool converged = false;
    for (unsigned long index = 1; index < 200000; ++index) {
        mpc_mul(power, power, negative, MPC_RNDNN);
        mpc_div_ui(power, power, index, MPC_RNDNN);
        mpc_add_ui(denominator, a, index, MPC_RNDNN);
        mpc_div(term, power, denominator, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
        mpc_abs(norm, term, MPFR_RNDU); mpc_abs(scale, sum, MPFR_RNDD);
        if (!mpfr_zero_p(scale) && index > 32 && mpfr_cmp_ui(radius, index / 4) < 0 &&
            mpfr_cmp_ui(order_size, index / 2) < 0 &&
            mpfr_get_exp(norm) < mpfr_get_exp(scale) - working + 32) {
            converged = true;
            break;
        }
    }
    if (converged) {
        bool cut = mpfr_zero_p(mpc_imagref(a)) && mpfr_zero_p(mpc_imagref(z)) &&
                   mpfr_sgn(mpc_realref(z)) < 0;
        mpfr_mul_2ui(norm, mpc_realref(a), 1, MPFR_RNDN);
        bool half_integral = cut && mpfr_integer_p(norm) && mpfr_fits_slong_p(norm, MPFR_RNDN);
        if (half_integral) {
            long twice = mpfr_get_si(norm, MPFR_RNDN);
            mpfr_abs(scale, mpc_realref(z), MPFR_RNDN);
            mpfr_pow(scale, scale, mpc_realref(a), MPFR_RNDN);
            unsigned quadrant = (unsigned)((twice % 4 + 4) % 4);
            if (mpfr_signbit(mpc_imagref(z)) && (quadrant & 1))
                quadrant = 4 - quadrant;
            mpc_set_ui(factor, 0, MPC_RNDNN);
            mpfr_ptr component = quadrant & 1 ? mpc_imagref(factor) : mpc_realref(factor);
            mpfr_set(component, scale, MPFR_RNDN);
            if (quadrant >= 2)
                mpfr_neg(component, component, MPFR_RNDN);
        } else
            mpc_pow(factor, z, a, MPC_RNDNN);
        mpc_mul(result, sum, factor, MPC_RNDNN);
    }
    mpc_clear(power); mpc_clear(term); mpc_clear(sum); mpc_clear(denominator);
    mpc_clear(negative); mpc_clear(factor);
    mpfr_clears(norm, scale, radius, order_size, (mpfr_ptr)0);
    return converged;
}

/* Independent full-width Horner coefficients retain the exact algebraic roots of the finite polynomial. */
static void integer_upper(mpc_srcptr z, unsigned shape, mpc_ptr result)
{
    mpfr_prec_t working = mpc_get_prec(result);
    mpc_t polynomial, negative, factor;
    mpc_init2(polynomial, working); mpc_init2(negative, working); mpc_init2(factor, working);
    mpz_t coefficient;
    mpz_init_set_ui(coefficient, 1);
    mpfr_t real_coefficient;
    mpfr_init2(real_coefficient, working);
    mpc_set_ui(polynomial, 1, MPC_RNDNN);
    for (unsigned index = shape - 1; index; --index) {
        mpz_mul_ui(coefficient, coefficient, index);
        mpc_mul(polynomial, polynomial, z, MPC_RNDNN);
        mpfr_set_z(real_coefficient, coefficient, MPFR_RNDN);
        mpc_add_fr(polynomial, polynomial, real_coefficient, MPC_RNDNN);
    }
    mpc_neg(negative, z, MPC_RNDNN); mpc_exp(factor, negative, MPC_RNDNN);
    mpc_mul(result, polynomial, factor, MPC_RNDNN);
    mpz_clear(coefficient);
    mpfr_clear(real_coefficient);
    mpc_clear(polynomial); mpc_clear(negative); mpc_clear(factor);
}

/* Keep source capture, the reference construction and final output rounding independently owned. */
bool test_gamma_inc_reference(number_t shape, number_t coordinate, unsigned kind, size_t guard, mpc_ptr output)
{
    if (!output || kind >= 4 || !guard)
        return false;
    size_t target = (size_t)mpfr_get_prec(mpc_realref(output));
    size_t source = source_budget(shape), coordinate_bits = source_budget(coordinate);
    if (coordinate_bits > source)
        source = coordinate_bits;
    size_t working = target + guard + source + 128;
    mpc_t probe, shape_probe;
    mpc_init2(probe, 64); mpc_init2(shape_probe, 64);
    bool ok = import(coordinate, probe) && import(shape, shape_probe);
    mpfr_exp_t smallest = 0;
    if (ok) {
        for (unsigned part = 0; part < 2; ++part) {
            mpfr_srcptr value = part ? mpc_imagref(probe) : mpc_realref(probe);
            if (!mpfr_zero_p(value) && mpfr_get_exp(value) < smallest)
                smallest = mpfr_get_exp(value);
        }
        mpfr_t norm;
        mpfr_init2(norm, 64);
        mpc_abs(norm, probe, MPFR_RNDU);
        double radius = mpfr_get_d(norm, MPFR_RNDU);
        double shape_size = fabs(mpfr_get_d(mpc_realref(shape_probe), MPFR_RNDU));
        if (!isfinite(radius) || radius > 8000 || !isfinite(shape_size) || shape_size > 100000)
            ok = false;
        else {
            working += (size_t)ceil(4 * radius);
            working += ((size_t)ceil(shape_size) + 2) * (size_t)-smallest;
        }
        mpfr_clear(norm);
    }
    mpc_clear(probe); mpc_clear(shape_probe);
    if (!ok || smallest < -16000)
        return false;
    if (working > 131072)
        return false;
    mpc_t a, z, value, complete, factor, scratch;
    mpc_init2(a, working); mpc_init2(z, working); mpc_init2(value, working);
    mpc_init2(complete, working); mpc_init2(factor, working); mpc_init2(scratch, working);
    ok = import(shape, a) && import(coordinate, z);
    bool real_shape = mpfr_zero_p(mpc_imagref(a));
    bool integral = real_shape && mpfr_integer_p(mpc_realref(a));
    bool pole = integral && mpfr_sgn(mpc_realref(a)) <= 0;
    bool zero = !mpc_cmp_si(z, 0);
    if (!ok || (pole && (!kind || zero))) {
        ok = false;
        goto finish;
    }
    if (pole && kind >= 2) {
        mpc_set_ui(value, kind == 2 ? 1 : 0, MPC_RNDNN);
        goto publish;
    }
    bool integer_polynomial = integral && mpfr_cmp_ui(mpc_realref(a), 1) >= 0 &&
                              mpfr_cmp_ui(mpc_realref(a), 64) <= 0;
    bool need_complete = !pole && (kind || integer_polynomial);
    if (need_complete && real_shape) {
        mpfr_gamma(mpc_realref(complete), mpc_realref(a), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(complete), 1);
    } else if (need_complete && !test_gamma_complex_reference(shape, false, 160, complete)) {
        ok = false;
        goto finish;
    }
    if (zero) {
        if (kind == 1)
            mpc_set(value, complete, MPC_RNDNN);
        else
            mpc_set_ui(value, kind == 3 ? 1 : 0, MPC_RNDNN);
        goto publish;
    }
    if (pole) {
        if (!mpfr_fits_slong_p(mpc_realref(a), MPFR_RNDN)) {
            ok = false;
            goto finish;
        }
        long n = -mpfr_get_si(mpc_realref(a), MPFR_RNDN);
        ok = n <= 100000 && e1(z, value);
        if (!ok)
            goto finish;
        mpc_neg(scratch, z, MPC_RNDNN); mpc_exp(scratch, scratch, MPC_RNDNN);
        for (long index = 1; index <= n; ++index) {
            mpc_pow_si(factor, z, -index, MPC_RNDNN);
            mpc_mul(factor, factor, scratch, MPC_RNDNN);
            mpc_sub(value, value, factor, MPC_RNDNN);
            mpc_div_ui(value, value, (unsigned long)index, MPC_RNDNN);
            mpc_neg(value, value, MPC_RNDNN);
        }
        goto publish;
    }
    if (integer_polynomial) {
        integer_upper(z, (unsigned)mpfr_get_ui(mpc_realref(a), MPFR_RNDN), value);
        if (!(kind & 1))
            mpc_sub(value, complete, value, MPC_RNDNN);
    } else {
        ok = lower_series(a, z, value);
        if (!ok)
            goto finish;
        if (kind & 1)
            mpc_sub(value, complete, value, MPC_RNDNN);
    }
    if (kind >= 2)
        mpc_div(value, value, complete, MPC_RNDNN);
publish:
    ok = ok && mpfr_number_p(mpc_realref(value)) && mpfr_number_p(mpc_imagref(value));
    if (ok)
        mpc_set(output, value, MPC_RNDNN);
finish:
    mpc_clear(a); mpc_clear(z); mpc_clear(value); mpc_clear(complete); mpc_clear(factor); mpc_clear(scratch);
    return ok;
}
