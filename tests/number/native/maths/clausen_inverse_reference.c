/**
 * @file clausen_inverse_reference.c
 * @brief Independent inverse Clausen rounding cells and Cartesian disks over bounded zeta sums.
 *
 * Each reference builds its own graded even-zeta coefficients, sums positive normalised powers,
 * and encloses the forward value's arithmetic and tail. MPFR/MPC Newton arithmetic proposes a root;
 * forward signs at exact output-cell midpoints or a complex inverse disk establish final rounding.
 * Native coefficients, trials, derivative floors and outputs never enter this reference. Only local
 * developer tests and benchmarks link this file; every reference allocation is released on return.
 */
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_CLAUSEN_REFERENCE_ACCESS
#include "clausen_reference.h"

typedef struct {
    size_t precision, count;
    mpfr_t *coefficient;
    mpfr_t period, endpoint_lower, endpoint_upper;
} reference_t;

/* Named identities select independent MPFR definitions; no captured native constant digits enter. */
static bool capture(number2_t source, mpfr_ptr lower, mpfr_ptr upper)
{
    numr_t real = num2_real_borrow(source);
    if (!numr_is_named(&real))
        return test_num2_real_enclose_mpfr(source, lower, upper);
    numf_t *owned = NULL;
    const numf_t *value = numr_float_operand(&real, 64, &owned);
    numf_constant_t identity;
    static int (*const constants[NUMF_CONST_COUNT])(mpfr_ptr, mpfr_rnd_t) = {
        [NUMF_CONST_LN2]              = mpfr_const_log2,
        [NUMF_CONST_CATALAN]          = mpfr_const_catalan,
        [NUMF_CONST_EULER_MASCHERONI] = mpfr_const_euler,
    };
    bool valid = value && numf_constant_identity(value, &identity) && constants[identity];
    if (valid) {
        constants[identity](lower, MPFR_RNDD);
        constants[identity](upper, MPFR_RNDU);
    }
    numf_free(owned);
    return valid;
}

static void release(reference_t *work)
{
    for (size_t index = 0; index < work->count; ++index)
        mpfr_clear(work->coefficient[index]);
    free(work->coefficient);
    mpfr_clears(work->period, work->endpoint_lower, work->endpoint_upper, (mpfr_ptr)0);
}

/* Real x<=pi/3 gives a squared ratio below1/32 and five-bit degree grading. The Cartesian
 * reference's larger strip uses a ratio below1/2 and one-bit grading. Both retain64 spare
 * coefficient-contribution bits and more than100 tail bits beyond the work budget. */
static bool initialise(reference_t *work, size_t precision, size_t decay)
{
    work->precision = precision;
    work->count = (precision + 128 + decay - 1) / decay;
    work->coefficient = calloc(work->count, sizeof(*work->coefficient));
    if (!work->coefficient)
        return false;
    mpfr_inits2(precision, work->period, work->endpoint_lower, work->endpoint_upper, (mpfr_ptr)0);
    mpfr_const_pi(work->period, MPFR_RNDN);
    mpfr_mul_2ui(work->period, work->period, 1, MPFR_RNDN);
    mpfr_const_pi(work->endpoint_lower, MPFR_RNDD);
    mpfr_const_pi(work->endpoint_upper, MPFR_RNDU);
    mpfr_div_ui(work->endpoint_lower, work->endpoint_lower, 3, MPFR_RNDD);
    mpfr_div_ui(work->endpoint_upper, work->endpoint_upper, 3, MPFR_RNDU);
    for (size_t index = 0; index < work->count; ++index) {
        size_t degree = index + 1, discarded = decay * degree;
        size_t local = discarded < precision ? precision - discarded + 64 : 64;
        mpfr_init2(work->coefficient[index], local);
        mpfr_zeta_ui(work->coefficient[index], 2 * degree, MPFR_RNDN);
        mpfr_div_ui(work->coefficient[index], work->coefficient[index], degree, MPFR_RNDN);
        mpfr_div_ui(work->coefficient[index], work->coefficient[index], 2 * degree + 1, MPFR_RNDN);
    }
    return true;
}

/* Positive sums avoid cancellation. Coefficient, period, logarithm, O(q) powers and summation
 * errors fit q^2*2^(32-q) relative to x*max(1,abs(log(x))); the geometric tail is smaller. */
static void forward(const reference_t *work, mpfr_srcptr x, mpfr_ptr value, mpfr_ptr error)
{
    if (mpfr_zero_p(x)) {
        mpfr_set_zero(value, 1);
        mpfr_set_zero(error, 1);
        return;
    }
    mpfr_t square, power, sum, term, logarithm;
    mpfr_inits2(work->precision, square, power, sum, term, logarithm, (mpfr_ptr)0);
    mpfr_log(logarithm, x, MPFR_RNDN);
    mpfr_ui_sub(sum, 1, logarithm, MPFR_RNDN);
    mpfr_div(square, x, work->period, MPFR_RNDN);
    mpfr_sqr(square, square, MPFR_RNDN);
    mpfr_set(power, square, MPFR_RNDN);
    for (size_t index = 0; index < work->count; ++index) {
        mpfr_mul(term, power, work->coefficient[index], MPFR_RNDN);
        mpfr_add(sum, sum, term, MPFR_RNDN);
        if (index + 1 < work->count)
            mpfr_mul(power, power, square, MPFR_RNDN);
    }
    mpfr_mul(value, x, sum, MPFR_RNDN);
    unsigned length = 64u - (unsigned)__builtin_clzll(work->precision);
    mpfr_exp_t log_top = !mpfr_zero_p(logarithm) && mpfr_get_exp(logarithm) > 1 ?
                        mpfr_get_exp(logarithm) : 1;
    mpfr_exp_t exponent = mpfr_get_exp(x) + log_top + 32 + 2 * length - (mpfr_exp_t)work->precision;
    mpfr_set_ui_2exp(error, 1, exponent, MPFR_RNDU);
    mpfr_clears(square, power, sum, term, logarithm, (mpfr_ptr)0);
}

/* Strict forward signs at exact rounding-cell boundaries independently establish the chosen root. */
static bool cell(const reference_t *work, mpfr_srcptr point, mpfr_srcptr target_lower,
                  mpfr_srcptr target_upper, mpfr_ptr output)
{
    mpfr_t rounded, adjacent, boundary, value, error;
    mpfr_inits2(mpfr_get_prec(output), rounded, adjacent, (mpfr_ptr)0);
    mpfr_inits2(work->precision, boundary, value, error, (mpfr_ptr)0);
    mpfr_set(rounded, point, MPFR_RNDN);
    bool accepted = mpfr_number_p(rounded) && mpfr_sgn(rounded) > 0;
    if (accepted) {
        mpfr_set(adjacent, rounded, MPFR_RNDN);
        mpfr_nextbelow(adjacent);
        mpfr_add(boundary, rounded, adjacent, MPFR_RNDN);
        mpfr_div_2ui(boundary, boundary, 1, MPFR_RNDN);
        if (mpfr_sgn(boundary) > 0) {
            forward(work, boundary, value, error);
            mpfr_add(value, value, error, MPFR_RNDU);
            accepted = mpfr_less_p(value, target_lower);
        }
    }
    if (accepted) {
        mpfr_set(adjacent, rounded, MPFR_RNDN);
        mpfr_nextabove(adjacent);
        mpfr_add(boundary, rounded, adjacent, MPFR_RNDN);
        mpfr_div_2ui(boundary, boundary, 1, MPFR_RNDN);
        if (mpfr_less_p(boundary, work->endpoint_upper)) {
            accepted = mpfr_lessequal_p(boundary, work->endpoint_lower);
            if (accepted) {
                forward(work, boundary, value, error);
                mpfr_sub(value, value, error, MPFR_RNDD);
                accepted = mpfr_greater_p(value, target_upper);
            }
        }
    }
    if (accepted)
        mpfr_set(output, rounded, MPFR_RNDN);
    mpfr_clears(rounded, adjacent, boundary, value, error, (mpfr_ptr)0);
    return accepted;
}

/* Build a separate positive-term reference and accept only its independently enclosed rounding cell. */
bool test_clausen2_inverse_reference(number2_t source, size_t extra, mpfr_ptr output)
{
    if (!output || extra < 128 || extra > 65536 || mpfr_get_prec(output) > 16000)
        return false;
    size_t precision = 2 * (size_t)mpfr_get_prec(output) + extra;
    reference_t work;
    if (!initialise(&work, precision, 5))
        return false;
    mpfr_t lower, upper, target, maximum, uncertainty, gap, point, value, residual, derivative, next;
    mpfr_inits2(precision, lower, upper, target, maximum, uncertainty, gap, point, value,
                 residual, derivative, next, (mpfr_ptr)0);
    bool accepted = capture(source, lower, upper) && mpfr_sgn(lower) >= 0;
    if (!accepted)
        goto finish;
    if (mpfr_zero_p(lower) && mpfr_zero_p(upper)) {
        mpfr_set_zero(output, 1);
        goto finish;
    }
    forward(&work, work.endpoint_lower, maximum, uncertainty);
    mpfr_sub(gap, maximum, uncertainty, MPFR_RNDD);
    accepted = mpfr_less_p(upper, gap);
    if (!accepted)
        goto finish;
    mpfr_add(target, lower, upper, MPFR_RNDN);
    mpfr_div_2ui(target, target, 1, MPFR_RNDN);
    mpfr_sub(gap, maximum, target, MPFR_RNDN);
    if (mpfr_get_exp(gap) < -4) {
        mpfr_sqrt_ui(derivative, 3, MPFR_RNDN);
        mpfr_div(point, gap, derivative, MPFR_RNDN);
        mpfr_sqrt(point, point, MPFR_RNDN);
        mpfr_mul_2ui(point, point, 1, MPFR_RNDN);
        mpfr_sub(point, work.endpoint_lower, point, MPFR_RNDN);
    } else {
        mpfr_log(derivative, target, MPFR_RNDN);
        mpfr_ui_sub(derivative, 1, derivative, MPFR_RNDN);
        mpfr_div(point, target, derivative, MPFR_RNDN);
    }
    if (mpfr_sgn(point) <= 0 || mpfr_greaterequal_p(point, work.endpoint_lower))
        mpfr_div_2ui(point, work.endpoint_lower, 1, MPFR_RNDN);
    accepted = false;
    for (unsigned iteration = 0; iteration < 512; ++iteration) {
        if (iteration >= 2 && cell(&work, point, lower, upper, output)) {
            accepted = true;
            break;
        }
        forward(&work, point, value, uncertainty);
        mpfr_sub(residual, value, target, MPFR_RNDN);
        mpfr_div_2ui(derivative, point, 1, MPFR_RNDN);
        mpfr_sin(derivative, derivative, MPFR_RNDN);
        mpfr_mul_2ui(derivative, derivative, 1, MPFR_RNDN);
        mpfr_log(derivative, derivative, MPFR_RNDN);
        mpfr_neg(derivative, derivative, MPFR_RNDN);
        if (mpfr_sgn(derivative) <= 0)
            break;
        mpfr_div(next, residual, derivative, MPFR_RNDN);
        mpfr_sub(next, point, next, MPFR_RNDN);
        if (mpfr_sgn(next) <= 0)
            mpfr_div_2ui(next, point, 1, MPFR_RNDN);
        else if (mpfr_greaterequal_p(next, work.endpoint_lower)) {
            mpfr_add(next, point, work.endpoint_lower, MPFR_RNDN);
            mpfr_div_2ui(next, next, 1, MPFR_RNDN);
        }
        mpfr_set(point, next, MPFR_RNDN);
    }
finish:
    mpfr_clears(lower, upper, target, maximum, uncertainty, gap, point, value, residual,
                 derivative, next, (mpfr_ptr)0);
    release(&work);
    return accepted;
}

/* For0<x<pi/2,0<y<4, |z/(2pi)|^2<1/2. Independently graded zeta rows and
 * direct powers leave a geometric tail below2^(-q-100). q rounded MPC operations,
 * period/logarithm errors and coefficient grading fit q^2*2^(64-q)*min(1,2^top(z))*
 * max(1,|log(z)|)^2. Every final term retains the external factor z, including near zero. */
static void complex_forward(const reference_t *work, mpc_srcptr point, mpc_ptr result, mpfr_ptr error)
{
    mpc_t square, power, sum, term;
    mpc_init2(square, work->precision);
    mpc_init2(power, work->precision);
    mpc_init2(sum, work->precision);
    mpc_init2(term, work->precision);
    mpfr_t magnitude;
    mpfr_init2(magnitude, work->precision);
    mpc_log(sum, point, MPC_RNDNN);
    mpc_abs(magnitude, sum, MPFR_RNDU);
    mpfr_exp_t log_top = !mpfr_zero_p(magnitude) && mpfr_get_exp(magnitude) > 1 ? mpfr_get_exp(magnitude) : 1;
    mpc_ui_sub(sum, 1, sum, MPC_RNDNN);
    mpc_div_fr(square, point, work->period, MPC_RNDNN);
    mpc_sqr(square, square, MPC_RNDNN);
    mpc_set(power, square, MPC_RNDNN);
    for (size_t index = 0; index < work->count; ++index) {
        mpc_mul_fr(term, power, work->coefficient[index], MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
        if (index + 1 < work->count)
            mpc_mul(power, power, square, MPC_RNDNN);
    }
    mpc_mul(result, point, sum, MPC_RNDNN);
    unsigned length = 64u - (unsigned)__builtin_clzll(work->precision);
    mpfr_exp_t scale = mpfr_get_exp(mpc_realref(point));
    if (mpfr_get_exp(mpc_imagref(point)) > scale)
        scale = mpfr_get_exp(mpc_imagref(point));
    if (scale > 0)
        scale = 0;
    mpfr_set_ui_2exp(error, 1, scale + 64 + 2 * length + 2 * log_top - (mpfr_exp_t)work->precision, MPFR_RNDU);
    mpc_clear(square);
    mpc_clear(power);
    mpc_clear(sum);
    mpc_clear(term);
    mpfr_clear(magnitude);
}

static bool complex_interior(mpc_srcptr point, mpfr_srcptr endpoint)
{
    return mpfr_sgn(mpc_realref(point)) > 0 && mpfr_less_p(mpc_realref(point), endpoint) &&
           mpfr_sgn(mpc_imagref(point)) > 0 && mpfr_cmp_ui(mpc_imagref(point), 4) < 0;
}

/* A separately evaluated residual and analytic strip bounds enclose an entire inverse disk.
 * This reference uses directed MPFR norms, powers and final coordinate endpoints; neither
 * native trials nor the native acceptance routine or numeric derivative enters the proof. */
static bool complex_cell(mpc_srcptr point, mpc_srcptr value, mpc_srcptr target, mpfr_srcptr forward_error,
                          mpfr_srcptr capture_error, size_t q, mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    mpc_t residual;
    mpc_init2(residual, q);
    mpfr_t error, radius, derivative, curvature, check, lower, upper, a, b;
    mpfr_inits2(q, error, radius, derivative, curvature, check, lower, upper, (mpfr_ptr)0);
    mpfr_inits2(mpfr_get_prec(output_real), a, b, (mpfr_ptr)0);
    mpc_sub(residual, value, target, MPC_RNDNN);
    mpc_abs(error, residual, MPFR_RNDU);
    mpfr_add(error, error, forward_error, MPFR_RNDU);
    mpfr_add(error, error, capture_error, MPFR_RNDU);
    /* Extra factors cover both component radii and residual arithmetic rounding. */
    mpfr_mul_2ui(error, error, 3, MPFR_RNDU);
    mpfr_exp_t floor = mpfr_get_exp(mpc_imagref(point)) - 4;
    if (floor > -4)
        floor = -4;
    mpfr_set_ui_2exp(derivative, 1, floor, MPFR_RNDD);
    mpfr_div(radius, error, derivative, MPFR_RNDU);
    mpfr_mul_2ui(radius, radius, 2, MPFR_RNDU);
    mpfr_mul_2ui(check, radius, 3, MPFR_RNDU);
    bool accepted = mpfr_less_p(check, mpc_realref(point)) && mpfr_less_p(check, mpc_imagref(point));
    mpfr_exp_t bound = 6 - mpfr_get_exp(mpc_realref(point));
    mpfr_set_ui_2exp(curvature, 1, bound > 1 ? bound : 1, MPFR_RNDU);
    mpfr_mul(check, radius, curvature, MPFR_RNDU);
    mpfr_mul_2ui(check, check, 3, MPFR_RNDU);
    accepted = accepted && mpfr_less_p(check, derivative);
    for (unsigned coordinate = 0; accepted && coordinate < 2; ++coordinate) {
        mpfr_srcptr centre = coordinate ? mpc_imagref(point) : mpc_realref(point);
        mpfr_sub(lower, centre, radius, MPFR_RNDD);
        mpfr_add(upper, centre, radius, MPFR_RNDU);
        mpfr_set(a, lower, MPFR_RNDN);
        mpfr_set(b, upper, MPFR_RNDN);
        accepted = mpfr_equal_p(a, b);
        if (accepted)
            mpfr_set(coordinate ? output_imaginary : output_real, a, MPFR_RNDN);
    }
    mpc_clear(residual);
    mpfr_clears(error, radius, derivative, curvature, check, lower, upper, a, b, (mpfr_ptr)0);
    return accepted;
}

/* This separate near-axis reference obtains its real root from exact output-cell signs,
 * bounds both slope endpoints with directed MPFR sine/logarithm, and then uses the analytic
 * inverse disk's even/odd tails. It never needs a unit absolute radius around a tiny ordinate. */
static int axis_reference_attempt(number2_t real, number2_t imaginary, size_t q,
                                   mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    mpfr_t root, x_lower, x_upper, b_lower, b_upper, d_lower, d_upper, endpoint, gap, ulp, tail, lower, upper, a, b;
    mpfr_inits2(q, root, x_lower, x_upper, b_lower, b_upper, d_lower, d_upper, endpoint, gap,
                 ulp, tail, lower, upper, (mpfr_ptr)0);
    mpfr_inits2(mpfr_get_prec(output_real), a, b, (mpfr_ptr)0);
    int status = -1;
    bool accepted = capture(imaginary, b_lower, b_upper) && !mpfr_zero_p(b_lower), conjugate = false;
    if (!accepted)
        goto finish;
    conjugate = mpfr_signbit(b_upper);
    if (conjugate) {
        mpfr_swap(b_lower, b_upper);
        mpfr_neg(b_lower, b_lower, MPFR_RNDD);
        mpfr_neg(b_upper, b_upper, MPFR_RNDU);
    }
    accepted = mpfr_sgn(b_lower) > 0 && mpfr_get_exp(b_upper) <= -16;
    if (!accepted)
        goto finish;
    accepted = test_clausen2_inverse_reference(real, 160, root) && mpfr_sgn(root) > 0;
    if (!accepted)
        goto finish;
    status = 0;
    mpfr_set_ui_2exp(ulp, 1, mpfr_get_exp(root) - (mpfr_exp_t)q, MPFR_RNDU);
    mpfr_sub(x_lower, root, ulp, MPFR_RNDD);
    mpfr_add(x_upper, root, ulp, MPFR_RNDU);
    mpfr_const_pi(endpoint, MPFR_RNDD);
    mpfr_div_ui(endpoint, endpoint, 3, MPFR_RNDD);
    mpfr_sub(gap, endpoint, x_upper, MPFR_RNDD);
    accepted = mpfr_sgn(x_lower) > 0 && mpfr_sgn(gap) > 0;
    if (!accepted)
        goto finish;
    mpfr_div_2ui(d_lower, x_upper, 1, MPFR_RNDU);
    mpfr_sin(d_lower, d_lower, MPFR_RNDU);
    mpfr_mul_2ui(d_lower, d_lower, 1, MPFR_RNDU);
    mpfr_log(d_lower, d_lower, MPFR_RNDU);
    mpfr_neg(d_lower, d_lower, MPFR_RNDD);
    mpfr_div_2ui(d_upper, x_lower, 1, MPFR_RNDD);
    mpfr_sin(d_upper, d_upper, MPFR_RNDD);
    mpfr_mul_2ui(d_upper, d_upper, 1, MPFR_RNDD);
    mpfr_log(d_upper, d_upper, MPFR_RNDD);
    mpfr_neg(d_upper, d_upper, MPFR_RNDU);
    accepted = mpfr_sgn(d_lower) > 0;
    if (!accepted)
        goto finish;
    mpfr_exp_t derivative = mpfr_get_exp(d_lower) - 1, curvature = 6 - mpfr_get_exp(root);
    if (curvature < 1)
        curvature = 1;
    mpfr_exp_t radius = mpfr_get_exp(x_lower) - 5;
    if (radius > mpfr_get_exp(gap) - 5)
        radius = mpfr_get_exp(gap) - 5;
    if (radius > derivative - curvature - 4)
        radius = derivative - curvature - 4;
    mpfr_exp_t rho = derivative + radius - 2, ratio = mpfr_get_exp(b_upper) - rho;
    accepted = ratio <= -2;
    if (!accepted) {
        status = -1;
        goto finish;
    }
    mpfr_set_ui_2exp(tail, 1, radius + 2 * ratio + 1, MPFR_RNDU);
    /* Further arithmetic refinement cannot lower a fixed omitted even inverse term. */
    if (mpfr_get_exp(tail) >= mpfr_get_exp(root) - mpfr_get_prec(output_real) - 8) {
        status = -1;
        goto finish;
    }
    mpfr_sub(lower, x_lower, tail, MPFR_RNDD);
    mpfr_add(upper, x_upper, tail, MPFR_RNDU);
    mpfr_set(a, lower, MPFR_RNDN);
    mpfr_set(b, upper, MPFR_RNDN);
    accepted = mpfr_equal_p(a, b);
    if (!accepted) {
        if (mpfr_get_exp(tail) >= mpfr_get_exp(ulp) + 4)
            status = -1;
        goto finish;
    }
    mpfr_set(root, a, MPFR_RNDN);
    mpfr_div(lower, b_lower, d_upper, MPFR_RNDD);
    mpfr_div(upper, b_upper, d_lower, MPFR_RNDU);
    mpfr_set_ui_2exp(tail, 1, radius + 3 * ratio + 1, MPFR_RNDU);
    mpfr_sub(lower, lower, tail, MPFR_RNDD);
    mpfr_add(upper, upper, tail, MPFR_RNDU);
    mpfr_set(a, lower, MPFR_RNDN);
    mpfr_set(b, upper, MPFR_RNDN);
    accepted = mpfr_equal_p(a, b);
    if (accepted) {
        mpfr_set(output_real, root, MPFR_RNDN);
        if (conjugate)
            mpfr_neg(a, a, MPFR_RNDN);
        mpfr_set(output_imaginary, a, MPFR_RNDN);
        status = 1;
    }
finish:
    mpfr_clears(root, x_lower, x_upper, b_lower, b_upper, d_lower, d_upper, endpoint, gap,
                 ulp, tail, lower, upper, a, b, (mpfr_ptr)0);
    return status;
}

/* A stationary inverse has a small slope even when its real coordinate is already well
 * resolved. Refine the directed root/slope intervals independently until both coordinates
 * round alike; an analytically insufficient Taylor model still declines to the MPC solver. */
static bool axis_reference(number2_t real, number2_t imaginary, size_t extra,
                            mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    for (size_t q = (size_t)mpfr_get_prec(output_real) + extra + 32; q <= 16000;) {
        int status = axis_reference_attempt(real, imaginary, q, output_real, output_imaginary);
        if (status)
            return status > 0;
        size_t next = q * 2;
        if (next > 16000 && q < 16000)
            next = 16000;
        if (next > 16000 || next <= q)
            break;
        q = next;
    }
    return false;
}

/* Direct MPC proposals are accepted only by the independently enclosed inverse disk. */
bool test_clausen2_complex_inverse_reference(number2_t real, number2_t imaginary, size_t extra,
                                             mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    if (!output_real || !output_imaginary || output_real == output_imaginary || extra < 128 || extra > 65536 ||
        mpfr_get_prec(output_real) != mpfr_get_prec(output_imaginary) || mpfr_get_prec(output_real) > 16000)
        return false;
    if (axis_reference(real, imaginary, extra, output_real, output_imaginary))
        return true;
    size_t q = 2 * (size_t)mpfr_get_prec(output_real) + extra;
    reference_t work;
    if (!initialise(&work, q, 1))
        return false;
    mpc_t target, point, value, logarithm, derivative, correction, next;
    mpc_init2(target, q);
    mpc_init2(point, q);
    mpc_init2(value, q);
    mpc_init2(logarithm, q);
    mpc_init2(derivative, q);
    mpc_init2(correction, q);
    mpc_init2(next, q);
    mpfr_t lower, upper, capture_error, error, radius, endpoint, rounded[2];
    mpfr_inits2(q, lower, upper, capture_error, error, radius, endpoint, (mpfr_ptr)0);
    mpfr_inits2(mpfr_get_prec(output_real), rounded[0], rounded[1], (mpfr_ptr)0);
    bool accepted = false, conjugate = false;
    mpfr_set_zero(capture_error, 1);
    for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
        if (!capture(coordinate ? imaginary : real, lower, upper))
            goto finish;
        mpfr_add(coordinate ? mpc_imagref(target) : mpc_realref(target), lower, upper, MPFR_RNDN);
        mpfr_div_2ui(coordinate ? mpc_imagref(target) : mpc_realref(target),
                     coordinate ? mpc_imagref(target) : mpc_realref(target), 1, MPFR_RNDN);
        mpfr_sub(radius, upper, lower, MPFR_RNDU);
        mpfr_add(capture_error, capture_error, radius, MPFR_RNDU);
    }
    if (mpfr_sgn(mpc_realref(target)) <= 0 || mpfr_zero_p(mpc_imagref(target)))
        goto finish;
    conjugate = mpfr_signbit(mpc_imagref(target));
    mpfr_abs(mpc_imagref(target), mpc_imagref(target), MPFR_RNDN);
    mpfr_const_pi(endpoint, MPFR_RNDD);
    mpfr_div_2ui(endpoint, endpoint, 1, MPFR_RNDD);
    mpc_log(logarithm, target, MPC_RNDNN);
    mpc_ui_sub(logarithm, 1, logarithm, MPC_RNDNN);
    mpc_div(point, target, logarithm, MPC_RNDNN);
    if (!complex_interior(point, endpoint))
        mpc_set_d_d(point, .5, .25, MPC_RNDNN);
    for (unsigned iteration = 0; iteration < 256; ++iteration) {
        complex_forward(&work, point, value, error);
        if (complex_cell(point, value, target, error, capture_error, q, rounded[0], rounded[1])) {
            accepted = true;
            break;
        }
        mpc_div_2ui(derivative, point, 1, MPC_RNDNN);
        mpc_sin(derivative, derivative, MPC_RNDNN);
        mpc_mul_2ui(derivative, derivative, 1, MPC_RNDNN);
        mpc_log(derivative, derivative, MPC_RNDNN);
        mpc_neg(derivative, derivative, MPC_RNDNN);
        mpc_sub(correction, value, target, MPC_RNDNN);
        mpc_div(correction, correction, derivative, MPC_RNDNN);
        bool inside = false;
        for (unsigned reduction = 0; reduction < 128; ++reduction) {
            mpc_div_2ui(next, correction, reduction, MPC_RNDNN);
            mpc_sub(next, point, next, MPC_RNDNN);
            if (complex_interior(next, endpoint)) {
                inside = true;
                break;
            }
        }
        if (!inside || !mpfr_number_p(mpc_realref(next)) || !mpfr_number_p(mpc_imagref(next)))
            break;
        mpc_set(point, next, MPC_RNDNN);
    }
    if (accepted) {
        mpfr_set(output_real, rounded[0], MPFR_RNDN);
        if (conjugate)
            mpfr_neg(rounded[1], rounded[1], MPFR_RNDN);
        mpfr_set(output_imaginary, rounded[1], MPFR_RNDN);
    }
finish:
    mpc_clear(target);
    mpc_clear(point);
    mpc_clear(value);
    mpc_clear(logarithm);
    mpc_clear(derivative);
    mpc_clear(correction);
    mpc_clear(next);
    mpfr_clears(lower, upper, capture_error, error, radius, endpoint, rounded[0], rounded[1], (mpfr_ptr)0);
    release(&work);
    return accepted;
}
