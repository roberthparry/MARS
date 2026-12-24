/**
 * @file dilog_reference.c
 * @brief Independent complex continuation and real inverse rounding-cell references for dilogarithms.
 *
 * A path in the original half-plane avoids the logarithmic branch point. Short analytic disks
 * generate coefficients from the differential equation, without the implementation's Bernoulli
 * cache or reciprocal/reflection identities. Directed final margins contain truncated tails and
 * widened arithmetic; reference work remains outside every timed owning operation. Wide sources
 * use a separately summed MPC reciprocal power series, retaining the term omitted by native
 * asymptotic work. No native Bernoulli coefficients or acceptance decisions enter the reference.
 * Bounded near-negative-axis sources instead map to z/(z-1) and sum independent MPC powers with
 * separate component tails; this retains corrections omitted by the native real-centre expansion.
 * Small imaginary sources retain cubic/quartic corrections at an independently enlarged budget.
 * Other sufficiently small real-centred sources use direct powers, avoiding irrelevant near-unit
 * logarithms; every reduced degree retains its independently proved component tail.
 * The selected real inverse uses MPFR trial roots and directed Li2 values at exact output-cell
 * boundaries. Tiny targets use a direct quadratic trial and a separately bounded forward series,
 * avoiding unrelated wide-precision ordinary bracket work. No native root decision is reused.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <mpc.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"

typedef struct {
    __int128 real_tail;
    __int128 imaginary_tail;
    bool wide;
    bool scaled;
} reference_work_t;

static __int128 maximum(__int128 left, __int128 right)
{
    return left > right ? left : right;
}

/* |h|<=min(|c|,|1-c|)/8 gives a Taylor ratio at most1/4 in the half-radius analytic disk.
 * The derivative is bounded there by2*(|Log(1-c)|+1)/|c|. The chosen degree leaves64 extra
 * absolute tail bits on all bounded fixtures; a wider arithmetic enclosure is applied after the path. */
static bool reference_step(mpc_ptr value, mpc_ptr centre, mpc_srcptr target, size_t working)
{
    mpc_t h, offset, r, q, logarithm, term, power, temporary, sum;
    mpc_init2(h, working);
    mpc_init2(offset, working);
    mpc_init2(r, working);
    mpc_init2(q, working);
    mpc_init2(logarithm, working);
    mpc_init2(term, working);
    mpc_init2(power, working);
    mpc_init2(temporary, working);
    mpc_init2(sum, working);
    mpfr_t distance, other, size, fraction;
    mpfr_inits2(working, distance, other, size, fraction, (mpfr_ptr)0);
    mpc_ui_sub(offset, 1, centre, MPC_RNDNN);
    mpc_abs(distance, centre, MPFR_RNDN);
    mpc_abs(other, offset, MPFR_RNDN);
    mpfr_min(distance, distance, other, MPFR_RNDN);
    mpfr_div_2ui(distance, distance, 3, MPFR_RNDN);
    mpc_sub(h, target, centre, MPC_RNDNN);
    mpc_abs(size, h, MPFR_RNDN);
    bool finished = mpfr_cmp(size, distance) <= 0;
    if (!finished) {
        mpfr_div(fraction, distance, size, MPFR_RNDN);
        mpc_mul_fr(h, h, fraction, MPC_RNDNN);
    }
    mpc_div(r, h, centre, MPC_RNDNN);
    mpc_div(q, h, offset, MPC_RNDNN);
    mpc_log(logarithm, offset, MPC_RNDNN);
    mpc_neg(logarithm, logarithm, MPC_RNDNN);
    mpc_mul(term, r, logarithm, MPC_RNDNN);
    mpc_set(sum, term, MPC_RNDNN);
    mpc_set_ui(power, 1, MPC_RNDNN);
    size_t count = (working + 96) / 2;
    for (size_t index = 1; index <= count; ++index) {
        mpc_mul(power, power, q, MPC_RNDNN);
        mpc_div_ui(temporary, power, index, MPC_RNDNN);
        mpc_sub(temporary, temporary, term, MPC_RNDNN);
        mpc_mul(term, r, temporary, MPC_RNDNN);
        mpc_div_ui(temporary, term, index + 1, MPC_RNDNN);
        mpc_add(sum, sum, temporary, MPC_RNDNN);
    }
    mpc_add(value, value, sum, MPC_RNDNN);
    mpc_add(centre, centre, h, MPC_RNDNN);
    if (finished)
        mpc_set(centre, target, MPC_RNDNN);
    mpfr_clears(distance, other, size, fraction, (mpfr_ptr)0);
    mpc_clear(h);
    mpc_clear(offset);
    mpc_clear(r);
    mpc_clear(q);
    mpc_clear(logarithm);
    mpc_clear(term);
    mpc_clear(power);
    mpc_clear(temporary);
    mpc_clear(sum);
    return finished;
}

static bool coordinate_reference(number2_t value, mpfr_ptr output)
{
    if (num2_is_immortal(value) && value.storage[0] == NUM2_PI.storage[0]) {
        mpfr_const_pi(output, MPFR_RNDN);
        return true;
    }
    if (num2_is_immortal(value) && value.storage[0] == NUM2_LN2.storage[0]) {
        mpfr_const_log2(output, MPFR_RNDN);
        return true;
    }
    return test_num2_real_to_mpfr(value, output);
}

/* A coordinate of magnitude at least128 gives |1/z|<=1/128. Direct powers have a geometric
 * tail below twice the next power. This differs from the native logarithmic Bernoulli germ;
 * even enormous-source reference work retains the first reciprocal term before reconstruction. */
static bool reference_wide(mpc_ptr output, mpc_srcptr input, size_t working, reference_work_t *enclosure)
{
    mpc_t inverse, power, term, sum, logarithm;
    mpc_init2(inverse, working);
    mpc_init2(power, working);
    mpc_init2(term, working);
    mpc_init2(sum, working);
    mpc_init2(logarithm, working);
    mpfr_t constant;
    mpfr_init2(constant, working);
    mpc_ui_div(inverse, 1, input, MPC_RNDNN);
    mpc_set(power, inverse, MPC_RNDNN);
    mpc_set(sum, inverse, MPC_RNDNN);
    mpfr_exp_t inverse_real_top = mpfr_zero_p(mpc_realref(inverse)) ? INT64_MIN :
        mpfr_get_exp(mpc_realref(inverse));
    mpfr_exp_t inverse_imaginary_top = mpfr_zero_p(mpc_imagref(inverse)) ? INT64_MIN :
        mpfr_get_exp(mpc_imagref(inverse));
    __int128 decay = maximum(6, -maximum(inverse_real_top, inverse_imaginary_top) - 1);
    size_t count = (working + 191) / 6 + 1;
    size_t used = 1;
    for (size_t index = 2; index <= count; ++index) {
        mpc_mul(power, power, inverse, MPC_RNDNN);
        mpc_div_ui(term, power, index * index, MPC_RNDNN);
        mpc_add(sum, sum, term, MPC_RNDNN);
        used = index;
        mpfr_exp_t real_top = mpfr_zero_p(mpc_realref(power)) ? INT64_MIN : mpfr_get_exp(mpc_realref(power));
        mpfr_exp_t imaginary_top = mpfr_zero_p(mpc_imagref(power)) ? INT64_MIN : mpfr_get_exp(mpc_imagref(power));
        if (real_top < -(mpfr_exp_t)working - 128 && imaginary_top < -(mpfr_exp_t)working - 128 &&
            (inverse_imaginary_top == INT64_MIN || decay * used >= (__int128)working + 160))
            break;
    }
    mpc_neg(logarithm, input, MPC_RNDNN);
    mpc_log(logarithm, logarithm, MPC_RNDNN);
    mpc_sqr(output, logarithm, MPC_RNDNN);
    mpc_div_2ui(output, output, 1, MPC_RNDNN);
    mpc_neg(output, output, MPC_RNDNN);
    mpfr_const_pi(constant, MPFR_RNDN);
    mpfr_sqr(constant, constant, MPFR_RNDN);
    mpfr_div_ui(constant, constant, 6, MPFR_RNDN);
    mpfr_sub(mpc_realref(output), mpc_realref(output), constant, MPFR_RNDN);
    mpc_sub(output, output, sum, MPC_RNDNN);
    bool valid = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output));
    if (valid) {
        enclosure->wide = true;
        /* |Im(r^n)|<=n*|Im(r)|*|r|^(n-1), so the unsummed imaginary tail is below
         * 2*|Im(r)|*|r|^used. The rounded reciprocal has norm at most1/64. Its
         * stored component exponents can strengthen that contraction for enormous inputs. The
         * stopping degree must also resolve this relative tail; a small absolute power alone
         * does not establish accuracy of a far smaller imaginary coordinate. */
        enclosure->imaginary_tail = inverse_imaginary_top == INT64_MIN ? INT64_MIN :
            (__int128)inverse_imaginary_top + 1 - decay * used;
    }
    mpfr_clear(constant);
    mpc_clear(inverse);
    mpc_clear(power);
    mpc_clear(term);
    mpc_clear(sum);
    mpc_clear(logarithm);
    return valid;
}

/* Near the bounded negative axis use w=z/(z-1) and Li2(z)=-Li2(w)-Log(1-z)^2/2.
 * For -2<=Re(z)<0 and |Im(z)|/|Re(z)|<2^-64, |w|<3/4. Direct MPC powers,
 * unlike the implementation's scalar-centre Taylor expansion, retain every correction. With
 * N=3*(working+160), the real tail is below4*|w|*(3/4)^N; conjugation bounds the
 * imaginary tail by4*|Im(w)|*(3/4)^N. All reconstruction terms have matching component signs,
 * so separate relative arithmetic margins remain valid even when either coordinate is tiny.
 * Captured component exponents can prove a stronger binary contraction for tiny mapped inputs;
 * the retained degree then follows that contraction while preserving the same relative tail budget. */
static bool reference_axis(mpc_ptr output, mpc_srcptr input, size_t working, reference_work_t *enclosure)
{
    mpc_t mapped, power, term, logarithm;
    mpc_init2(mapped, working);
    mpc_init2(power, working);
    mpc_init2(term, working);
    mpc_init2(logarithm, working);
    mpc_sub_ui(mapped, input, 1, MPC_RNDNN);
    mpc_div(mapped, input, mapped, MPC_RNDNN);
    mpc_set(power, mapped, MPC_RNDNN);
    mpc_set(output, mapped, MPC_RNDNN);
    mpfr_exp_t mapped_real_top = mpfr_zero_p(mpc_realref(mapped)) ? INT64_MIN : mpfr_get_exp(mpc_realref(mapped));
    mpfr_exp_t mapped_imaginary_top = mpfr_zero_p(mpc_imagref(mapped)) ? INT64_MIN :
        mpfr_get_exp(mpc_imagref(mapped));
    __int128 thirds = maximum(1, 3 * (-maximum(mapped_real_top, mapped_imaginary_top) - 1));
    size_t count = (size_t)((3 * (__int128)(working + 160) + thirds - 1) / thirds);
    for (size_t index = 2; index <= count; ++index) {
        mpc_mul(power, power, mapped, MPC_RNDNN);
        mpc_div_ui(term, power, index * index, MPC_RNDNN);
        mpc_add(output, output, term, MPC_RNDNN);
    }
    mpc_ui_sub(logarithm, 1, input, MPC_RNDNN);
    mpc_log(logarithm, logarithm, MPC_RNDNN);
    mpc_sqr(logarithm, logarithm, MPC_RNDNN);
    mpc_div_2ui(logarithm, logarithm, 1, MPC_RNDNN);
    mpc_add(output, output, logarithm, MPC_RNDNN);
    mpc_neg(output, output, MPC_RNDNN);
    bool valid = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output)) &&
        !mpfr_zero_p(mpc_realref(mapped)) && !mpfr_zero_p(mpc_imagref(mapped));
    if (valid) {
        enclosure->scaled = true;
        __int128 contraction = thirds * count / 3;
        enclosure->real_tail = (__int128)mapped_real_top + 3 - contraction;
        enclosure->imaginary_tail = (__int128)mapped_imaginary_top + 3 - contraction;
    }
    mpc_clear(mapped);
    mpc_clear(power);
    mpc_clear(term);
    mpc_clear(logarithm);
    return valid;
}

/* Direct small-source powers avoid a near-unit-modulus logarithm. Pure imaginary inputs use
 * an independently enlarged budget to retain cubic/quartic corrections. Small real centres with
 * a much smaller ordinate have no deep component cancellation; |Im(z^n)|<=n*|Im(z)|*|z|^(n-1)
 * supplies their separate imaginary tail. Both variants retain relative arithmetic margins. */
static bool reference_small(mpc_ptr output, mpc_srcptr input, size_t working, reference_work_t *enclosure)
{
    mpc_t power, term;
    mpc_init2(power, working);
    mpc_init2(term, working);
    mpc_set(power, input, MPC_RNDNN);
    mpc_set(output, input, MPC_RNDNN);
    bool imaginary_axis = mpfr_zero_p(mpc_realref(input));
    mpfr_exp_t real_top = imaginary_axis ? INT64_MIN : mpfr_get_exp(mpc_realref(input));
    mpfr_exp_t imaginary_top = mpfr_get_exp(mpc_imagref(input));
    __int128 decay = -maximum(real_top, imaginary_top) - 1;
    size_t count = (size_t)((working + 128) / decay) + 4;
    for (size_t index = 2; index <= count; ++index) {
        mpc_mul(power, power, input, MPC_RNDNN);
        mpc_div_ui(term, power, index * index, MPC_RNDNN);
        mpc_add(output, output, term, MPC_RNDNN);
    }
    bool valid = mpfr_number_p(mpc_realref(output)) && mpfr_number_p(mpc_imagref(output)) &&
        !mpfr_zero_p(mpc_realref(output)) && !mpfr_zero_p(mpc_imagref(output));
    if (valid) {
        enclosure->scaled = true;
        if (imaginary_axis)
            enclosure->real_tail = enclosure->imaginary_tail = 1 - decay * (count + 1);
        else {
            enclosure->real_tail = (__int128)real_top + 3 - decay * count;
            enclosure->imaginary_tail = (__int128)imaginary_top + 3 - decay * count;
        }
    }
    mpc_clear(power);
    mpc_clear(term);
    return valid;
}

static bool reference(mpc_ptr output, number2_t real, number2_t imaginary, size_t working,
                        bool reciprocal, reference_work_t *enclosure)
{
    mpc_t centre, waypoint, power, term;
    mpc_init2(centre, working);
    mpc_init2(waypoint, working);
    mpc_init2(power, working);
    mpc_init2(term, working);
    bool ok = coordinate_reference(real, mpc_realref(waypoint)) &&
              coordinate_reference(imaginary, mpc_imagref(waypoint));
    if (!ok)
        goto finish;
    mpfr_exp_t real_top = mpfr_zero_p(mpc_realref(waypoint)) ? INT64_MIN : mpfr_get_exp(mpc_realref(waypoint));
    mpfr_exp_t imaginary_top = mpfr_zero_p(mpc_imagref(waypoint)) ? INT64_MIN : mpfr_get_exp(mpc_imagref(waypoint));
    if (reciprocal && real_top == INT64_MIN && imaginary_top != INT64_MIN && imaginary_top <= -4) {
        ok = reference_small(output, waypoint, working, enclosure);
        goto finish;
    }
    if (reciprocal && real_top != INT64_MIN && real_top <= -4 && imaginary_top != INT64_MIN &&
        (__int128)imaginary_top - real_top < -64) {
        ok = reference_small(output, waypoint, working, enclosure);
        goto finish;
    }
    if (reciprocal && (real_top >= 8 || imaginary_top >= 8)) {
        ok = reference_wide(output, waypoint, working, enclosure);
        goto finish;
    }
    if (reciprocal && mpfr_sgn(mpc_realref(waypoint)) < 0 &&
        mpfr_cmp_si(mpc_realref(waypoint), -2) >= 0 && imaginary_top != INT64_MIN &&
        (__int128)imaginary_top - real_top < -64) {
        ok = reference_axis(output, waypoint, working, enclosure);
        goto finish;
    }
    int sign = mpfr_signbit(mpc_imagref(waypoint)) ? -1 : 1;
    mpc_set_si_si(centre, 0, sign, MPC_RNDNN);
    mpc_div_2ui(centre, centre, 2, MPC_RNDNN);
    mpc_set(power, centre, MPC_RNDNN);
    mpc_set(output, centre, MPC_RNDNN);
    for (size_t index = 2; index <= (working + 96) / 2; ++index) {
        mpc_mul(power, power, centre, MPC_RNDNN);
        mpc_div_ui(term, power, index * index, MPC_RNDNN);
        mpc_add(output, output, term, MPC_RNDNN);
    }
    mpfr_set_si_2exp(mpc_imagref(waypoint), sign, -2, MPFR_RNDN);
    for (unsigned stage = 0; stage < 2; ++stage) {
        if (stage)
            ok = coordinate_reference(imaginary, mpc_imagref(waypoint));
        bool reached = false;
        for (size_t step = 0; ok && !reached && step < 8192; ++step)
            reached = reference_step(output, centre, waypoint, working);
        ok = ok && reached;
    }
finish:
    mpc_clear(centre);
    mpc_clear(waypoint);
    mpc_clear(power);
    mpc_clear(term);
    return ok;
}

/* Resolve both reference components through independent directed endpoint roundings. */
static bool enclosed_reference(number2_t real, number2_t imaginary, size_t working,
                                mpfr_ptr output_real, mpfr_ptr output_imaginary, bool reciprocal)
{
    if (!output_real || !output_imaginary || output_real == output_imaginary ||
        mpfr_get_prec(output_real) != mpfr_get_prec(output_imaginary) || working < 192) {
        errno = EINVAL;
        return false;
    }
    size_t precision = mpfr_get_prec(output_real);
    if (reciprocal && num2_is_zero(real)) {
        mpfr_t captured;
        mpfr_init2(captured, 32);
        bool valid = coordinate_reference(imaginary, captured);
        mpfr_exp_t top = valid && !mpfr_zero_p(captured) ? mpfr_get_exp(captured) : 0;
        mpfr_clear(captured);
        if (valid && top <= -4) {
            __int128 expanded = (__int128)working - 2 * top + 64;
            if (expanded > 4194304) {
                errno = ERANGE;
                return false;
            }
            working = (size_t)expanded;
        }
    }
    mpc_t approximate;
    mpc_init2(approximate, working);
    reference_work_t enclosure = {0};
    bool ok = reference(approximate, real, imaginary, working, reciprocal, &enclosure);
    mpfr_t lower, upper, radius, a, b, rounded[2];
    mpfr_inits2(working, lower, upper, radius, (mpfr_ptr)0);
    mpfr_inits2(precision, a, b, rounded[0], rounded[1], (mpfr_ptr)0);
    unsigned bits = 64u - (unsigned)__builtin_clzll(working);
    ok = ok && mpfr_number_p(mpc_realref(approximate)) && mpfr_number_p(mpc_imagref(approximate));
    mpfr_exp_t real_top = !ok || mpfr_zero_p(mpc_realref(approximate)) ? 0 : mpfr_get_exp(mpc_realref(approximate));
    mpfr_exp_t imaginary_top = !ok || mpfr_zero_p(mpc_imagref(approximate)) ? 0 : mpfr_get_exp(mpc_imagref(approximate));
    mpfr_exp_t result_top = real_top > imaginary_top ? real_top : imaginary_top;
    /* Wide reconstruction error scales with the logarithm squared. At |z|>=128 its norm
     * dominates pi^2/6, so the larger output coordinate bounds that scale within four bits. */
    mpfr_exp_t amplification = result_top > 10 ? result_top - 10 : 0;
    for (unsigned component = 0; ok && component < 2; ++component) {
        mpfr_srcptr value = component ? mpc_imagref(approximate) : mpc_realref(approximate);
        __int128 exponent = 80 + 2 * bits + amplification - (__int128)working;
        if ((component && enclosure.wide) || enclosure.scaled) {
            if (mpfr_zero_p(value)) {
                ok = false;
                break;
            }
            /* Wide reciprocal reconstruction has a dominant imaginary logarithm product;
             * bounded negative-axis reconstruction has matching component signs. Both retain
             * relative MPC arithmetic budgets without a shared real norm radius. */
            exponent = maximum((__int128)mpfr_get_exp(value) + 80 + 2 * bits - (__int128)working,
                                component ? enclosure.imaginary_tail : enclosure.real_tail) + 1;
        }
        mpfr_set_ui_2exp(radius, 1, (mpfr_exp_t)exponent, MPFR_RNDU);
        mpfr_sub(lower, value, radius, MPFR_RNDD);
        mpfr_add(upper, value, radius, MPFR_RNDU);
        mpfr_set(a, lower, MPFR_RNDN);
        mpfr_set(b, upper, MPFR_RNDN);
        ok = mpfr_equal_p(a, b);
        mpfr_set(rounded[component], a, MPFR_RNDN);
    }
    if (ok) {
        mpfr_set(output_real, rounded[0], MPFR_RNDN);
        mpfr_set(output_imaginary, rounded[1], MPFR_RNDN);
    } else
        errno = ERANGE;
    mpfr_clears(lower, upper, radius, a, b, rounded[0], rounded[1], (mpfr_ptr)0);
    mpc_clear(approximate);
    return ok;
}

/* Select wide reciprocal powers while retaining the original analytic-disk reference elsewhere. */
bool test_dilog_complex_reference(number2_t real, number2_t imaginary, size_t working,
                                  mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    return enclosed_reference(real, imaginary, working, output_real, output_imaginary, true);
}

/* Cross-check the reciprocal reference by continuing directly to the original Cartesian point. */
bool test_dilog_complex_reference_path(number2_t real, number2_t imaginary, size_t working,
                                        mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    return enclosed_reference(real, imaginary, working, output_real, output_imaginary, false);
}

/* For |x|<=1/2, the omitted tail after x+x*x/4 is below |x|^3.
 * Use this independently directed polynomial only when that absolute tail is
 * below the work scale. Other arguments retain MPFR's complete Li2 routine. */
static void inverse_forward(mpfr_ptr result, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    size_t working = mpfr_get_prec(result);
    mpfr_exp_t top = mpfr_zero_p(source) ? 0 : mpfr_get_exp(source);
    if (!mpfr_zero_p(source) && top < -(mpfr_exp_t)(working / 2) - 8) {
        mpfr_t square, radius;
        mpfr_inits2(working, square, radius, (mpfr_ptr)0);
        mpfr_sqr(square, source, rounding);
        mpfr_div_2ui(square, square, 2, rounding);
        mpfr_add(result, source, square, rounding);
        mpfr_set_ui_2exp(radius, 1, 3 * top, MPFR_RNDN);
        if (rounding == MPFR_RNDD)
            mpfr_sub(result, result, radius, MPFR_RNDD);
        else if (rounding == MPFR_RNDU)
            mpfr_add(result, result, radius, MPFR_RNDU);
        mpfr_clears(square, radius, (mpfr_ptr)0);
    } else
        mpfr_li2(result, source, rounding);
}

/* Directed forward values at both exact rounding-cell midpoints certify the independent trial root. */
bool test_dilog_inverse_reference(number2_t source, size_t extra, mpfr_ptr result)
{
    if (!result || extra < 64 || !num2_is_valid(source)) {
        errno = EINVAL;
        return false;
    }
    size_t precision = (size_t)mpfr_get_prec(result);
    bool logarithm = num2_is_immortal(source) && source.storage[0] == NUM2_LN2.storage[0];
    bool third_pi = num2_is_immortal(source) && source.storage[0] == NUM2_PI_3.storage[0];
    mpfr_t probe;
    mpfr_init2(probe, 64);
    bool valid = true;
    if (logarithm)
        mpfr_const_log2(probe, MPFR_RNDN);
    else if (third_pi) {
        mpfr_const_pi(probe, MPFR_RNDN);
        mpfr_div_ui(probe, probe, 3, MPFR_RNDN);
    } else
        valid = test_num2_real_to_mpfr(source, probe);
    mpfr_exp_t exponent = !valid || mpfr_zero_p(probe) ? 0 : mpfr_get_exp(probe);
    size_t working = precision + extra + (exponent < -64 ? (size_t)-exponent : 0);
    size_t stored = num2_get_prec_bits(source);
    if (stored > precision && stored <= 4194304 - extra && stored + extra > working)
        working = stored + extra;
    mpfr_clear(probe);
    if (!valid || working > 4194304)
        return false;
    mpfr_t lower_target, upper_target, target, lower, upper, point, value, slope, correction, next, boundary;
    mpfr_inits2(working, lower_target, upper_target, target, lower, upper, point, value, slope,
                correction, next, boundary, (mpfr_ptr)0);
    if (logarithm) {
        mpfr_const_log2(lower_target, MPFR_RNDD);
        mpfr_const_log2(upper_target, MPFR_RNDU);
    } else if (third_pi) {
        mpfr_const_pi(lower_target, MPFR_RNDD);
        mpfr_const_pi(upper_target, MPFR_RNDU);
        mpfr_div_ui(lower_target, lower_target, 3, MPFR_RNDD);
        mpfr_div_ui(upper_target, upper_target, 3, MPFR_RNDU);
    } else
        valid = test_num2_real_enclose_mpfr(source, lower_target, upper_target);
    if (!valid)
        goto finish;
    mpfr_add(target, lower_target, upper_target, MPFR_RNDN);
    mpfr_div_2ui(target, target, 1, MPFR_RNDN);
    if (valid && mpfr_zero_p(target)) {
        mpfr_set(result, target, MPFR_RNDN);
        goto finish;
    }
    if (valid && exponent < -(mpfr_exp_t)precision - 32) {
        mpfr_sqr(correction, target, MPFR_RNDN);
        mpfr_div_2ui(correction, correction, 2, MPFR_RNDN);
        mpfr_sub(point, target, correction, MPFR_RNDN);
        goto check_cell;
    }
    mpfr_set_si(lower, -1, MPFR_RNDN);
    mpfr_set_ui(upper, 1, MPFR_RNDN);
    for (unsigned iteration = 0; valid && iteration < 1024; ++iteration) {
        mpfr_li2(value, lower, MPFR_RNDU);
        if (mpfr_less_p(value, lower_target))
            break;
        mpfr_mul_2ui(lower, lower, 1, MPFR_RNDN);
        if (iteration == 1023)
            valid = false;
    }
    mpfr_set_zero(point, 1);
    if (mpfr_cmp_d(target, 1.5) > 0) {
        mpfr_const_pi(boundary, MPFR_RNDN);
        mpfr_sqr(boundary, boundary, MPFR_RNDN);
        mpfr_div_ui(boundary, boundary, 6, MPFR_RNDN);
        mpfr_sub(correction, boundary, target, MPFR_RNDN);
        if (mpfr_sgn(correction) > 0 && mpfr_get_exp(correction) < -16) {
            mpfr_log(slope, correction, MPFR_RNDN);
            mpfr_neg(slope, slope, MPFR_RNDN);
            mpfr_div(correction, correction, slope, MPFR_RNDN);
            mpfr_ui_sub(point, 1, correction, MPFR_RNDN);
        }
    }
    for (unsigned iteration = 0; valid && iteration < 192; ++iteration) {
        inverse_forward(value, point, MPFR_RNDN);
        if (mpfr_less_p(value, target))
            mpfr_set(lower, point, MPFR_RNDN);
        else
            mpfr_set(upper, point, MPFR_RNDN);
        mpfr_sub(value, value, target, MPFR_RNDN);
        if (mpfr_zero_p(point))
            mpfr_set_ui(slope, 1, MPFR_RNDN);
        else {
            mpfr_neg(slope, point, MPFR_RNDN);
            mpfr_log1p(slope, slope, MPFR_RNDN);
            mpfr_div(slope, slope, point, MPFR_RNDN);
            mpfr_neg(slope, slope, MPFR_RNDN);
        }
        mpfr_div(correction, value, slope, MPFR_RNDN);
        mpfr_sub(next, point, correction, MPFR_RNDN);
        if (mpfr_equal_p(point, next))
            break;
        bool sufficiently_close = !mpfr_zero_p(point) && !mpfr_zero_p(correction) &&
            mpfr_get_exp(correction) < mpfr_get_exp(point) - (mpfr_exp_t)precision - 32;
        if (mpfr_lessequal_p(next, lower) || mpfr_greaterequal_p(next, upper)) {
            mpfr_add(next, lower, upper, MPFR_RNDN);
            mpfr_div_2ui(next, next, 1, MPFR_RNDN);
        }
        mpfr_set(point, next, MPFR_RNDN);
        if (sufficiently_close)
            break;
    }
check_cell:
    if (valid) {
        mpfr_set(result, point, MPFR_RNDN);
        mpfr_t adjacent;
        mpfr_init2(adjacent, precision);
        mpfr_set(adjacent, result, MPFR_RNDN);
        mpfr_nextbelow(adjacent);
        mpfr_add(boundary, adjacent, result, MPFR_RNDN);
        mpfr_div_2ui(boundary, boundary, 1, MPFR_RNDN);
        inverse_forward(value, boundary, MPFR_RNDU);
        valid = mpfr_less_p(value, lower_target);
        if (!valid)
            mpfr_fprintf(stderr, "lower cell extra=%zu root=%Ra edge=%Ra value=%Ra target=%Ra\n",
                          extra, point, boundary, value, lower_target);
        mpfr_set(adjacent, result, MPFR_RNDN);
        mpfr_nextabove(adjacent);
        mpfr_add(boundary, adjacent, result, MPFR_RNDN);
        mpfr_div_2ui(boundary, boundary, 1, MPFR_RNDN);
        if (mpfr_cmp_ui(boundary, 1) > 0)
            mpfr_set_ui(boundary, 1, MPFR_RNDN);
        inverse_forward(value, boundary, MPFR_RNDD);
        if (!mpfr_greater_p(value, upper_target))
            mpfr_fprintf(stderr, "upper cell extra=%zu root=%Ra edge=%Ra value=%Ra target=%Ra\n",
                          extra, point, boundary, value, upper_target);
        valid &= mpfr_greater_p(value, upper_target);
        mpfr_clear(adjacent);
    }
    if (!valid)
        errno = ERANGE;
finish:
    mpfr_clears(lower_target, upper_target, target, lower, upper, point, value, slope,
                 correction, next, boundary, (mpfr_ptr)0);
    return valid;
}

/* Direct defining powers supply Li2 and its derivative independently of the
 * implementation's logarithmic Bernoulli germ. On |z|<=1/2 the tail contracts
 * geometrically; the quadratic work margin also dominates every rounded product,
 * scalar division and accumulated sum at the bounded reference degree. */
static bool inverse_complex_forward(mpc_ptr value, mpc_ptr slope, mpc_srcptr point, mpfr_ptr radius)
{
    size_t working = mpc_get_prec(point);
    mpfr_t norm, absolute;
    mpfr_inits2(working, norm, absolute, (mpfr_ptr)0);
    mpfr_abs(norm, mpc_realref(point), MPFR_RNDU);
    mpfr_abs(absolute, mpc_imagref(point), MPFR_RNDU);
    mpfr_add(norm, norm, absolute, MPFR_RNDU);
    bool valid = mpfr_cmp_d(norm, .5) <= 0;
    if (!valid) {
        mpfr_clears(norm, absolute, (mpfr_ptr)0);
        return false;
    }
    mpfr_exp_t exponent = mpfr_zero_p(norm) ? -1 : mpfr_get_exp(norm);
    size_t decay = exponent < -1 ? (size_t)-exponent : 1;
    size_t count = (working + 96 + decay - 1) / decay;
    mpc_t power, term;
    mpc_init2(power, working);
    mpc_init2(term, working);
    mpc_set_ui(power, 1, MPC_RNDNN);
    mpc_set_ui(value, 0, MPC_RNDNN);
    mpc_set_ui(slope, 0, MPC_RNDNN);
    for (size_t index = 1; index <= count; ++index) {
        mpc_div_ui(term, power, index, MPC_RNDNN);
        mpc_add(slope, slope, term, MPC_RNDNN);
        mpc_mul(power, power, point, MPC_RNDNN);
        mpc_div_ui(term, power, index * index, MPC_RNDNN);
        mpc_add(value, value, term, MPC_RNDNN);
    }
    unsigned length = 64u - (unsigned)__builtin_clzll(working);
    mpfr_set_ui_2exp(radius, 1, 40 + 2 * length - (mpfr_exp_t)working, MPFR_RNDU);
    mpc_clear(power);
    mpc_clear(term);
    mpfr_clears(norm, absolute, (mpfr_ptr)0);
    return true;
}

/* Reuse the defining-power reference for direct verification of native absolute work bounds. */
bool test_dilog_complex_work_reference(number2_t real, number2_t imaginary, size_t working,
                                       mpc_ptr output, mpfr_ptr radius)
{
    if (!output || !radius || working < 192 || working > 4194304 || (size_t)mpc_get_prec(output) != working) {
        errno = EINVAL;
        return false;
    }
    mpc_t point, derivative;
    mpc_init2(point, working);
    mpc_init2(derivative, working);
    mpfr_t lower, upper;
    mpfr_inits2(working, lower, upper, (mpfr_ptr)0);
    bool valid = test_num2_real_enclose_mpfr(real, lower, upper);
    mpfr_add(mpc_realref(point), lower, upper, MPFR_RNDN);
    mpfr_div_2ui(mpc_realref(point), mpc_realref(point), 1, MPFR_RNDN);
    valid &= test_num2_real_enclose_mpfr(imaginary, lower, upper);
    mpfr_add(mpc_imagref(point), lower, upper, MPFR_RNDN);
    mpfr_div_2ui(mpc_imagref(point), mpc_imagref(point), 1, MPFR_RNDN);
    if (valid)
        valid = inverse_complex_forward(output, derivative, point, radius);
    if (!valid)
        errno = ERANGE;
    mpfr_clears(lower, upper, (mpfr_ptr)0);
    mpc_clear(point);
    mpc_clear(derivative);
    return valid;
}

/* A separate direct-power Newton trial is accepted only through explicit
 * root disks and agreeing directed endpoints for both requested components. */
bool test_dilog_complex_inverse_reference(number2_t real, number2_t imaginary, size_t working,
                                          mpfr_ptr output_real, mpfr_ptr output_imaginary)
{
    if (!output_real || !output_imaginary || output_real == output_imaginary || working < 192 ||
        working > 4194304 || mpfr_get_prec(output_real) != mpfr_get_prec(output_imaginary)) {
        errno = EINVAL;
        return false;
    }
    /* An absolute root disk must retain the inverse's quartic real correction
     * when an exact leading term is a rounding midpoint. Direct powers contract
     * faster for tiny ordinates, so wider significands require only a few terms. */
    {
        mpfr_t lower_axis, upper_axis, magnitude;
        mpfr_inits2(128, lower_axis, upper_axis, magnitude, (mpfr_ptr)0);
        mpfr_set_zero(magnitude, 1);
        number2_t coordinates[2] = {real, imaginary};
        bool captured = true;
        for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
            if (!test_num2_real_enclose_mpfr(coordinates[coordinate], lower_axis, upper_axis)) {
                captured = false;
                break;
            }
            mpfr_abs(lower_axis, lower_axis, MPFR_RNDU);
            mpfr_abs(upper_axis, upper_axis, MPFR_RNDU);
            mpfr_max(magnitude, magnitude, lower_axis, MPFR_RNDU);
            mpfr_max(magnitude, magnitude, upper_axis, MPFR_RNDU);
        }
        mpfr_exp_t top = mpfr_zero_p(magnitude) ? 0 : mpfr_get_exp(magnitude);
        mpfr_clears(lower_axis, upper_axis, magnitude, (mpfr_ptr)0);
        if (!captured || (top < -32 && (working > 4194176 ||
            top < -(mpfr_exp_t)((4194176 - working) / 4)))) {
            errno = ERANGE;
            return false;
        }
        if (top < -32)
            working += 4 * (size_t)-top + 128;
    }
    mpc_t target, point, value, derivative, residual, correction, next;
    mpc_init2(target, working);
    mpc_init2(point, working);
    mpc_init2(value, working);
    mpc_init2(derivative, working);
    mpc_init2(residual, working);
    mpc_init2(correction, working);
    mpc_init2(next, working);
    mpfr_t lower, upper, radius, norm, other, rounded[2];
    mpfr_inits2(working, lower, upper, radius, norm, other, (mpfr_ptr)0);
    mpfr_init2(rounded[0], mpfr_get_prec(output_real));
    mpfr_init2(rounded[1], mpfr_get_prec(output_real));
    bool valid = test_num2_real_enclose_mpfr(real, lower, upper);
    mpfr_add(mpc_realref(target), lower, upper, MPFR_RNDN);
    mpfr_div_2ui(mpc_realref(target), mpc_realref(target), 1, MPFR_RNDN);
    valid &= test_num2_real_enclose_mpfr(imaginary, lower, upper);
    mpfr_add(mpc_imagref(target), lower, upper, MPFR_RNDN);
    mpfr_div_2ui(mpc_imagref(target), mpc_imagref(target), 1, MPFR_RNDN);
    mpfr_abs(norm, mpc_realref(target), MPFR_RNDU);
    mpfr_abs(other, mpc_imagref(target), MPFR_RNDU);
    mpfr_add(norm, norm, other, MPFR_RNDU);
    valid &= mpfr_cmp_ui_2exp(norm, 33, -7) <= 0 && !mpfr_zero_p(mpc_imagref(target));
    mpc_set(point, target, MPC_RNDNN);
    for (unsigned iteration = 0; valid && iteration < 64; ++iteration) {
        valid = inverse_complex_forward(value, derivative, point, radius);
        if (!valid)
            break;
        mpc_sub(residual, value, target, MPC_RNDNN);
        mpc_div(correction, residual, derivative, MPC_RNDNN);
        mpc_sub(next, point, correction, MPC_RNDNN);
        mpc_abs(norm, correction, MPFR_RNDU);
        bool close = mpfr_zero_p(norm) || mpfr_get_exp(norm) < -(mpfr_exp_t)working + 32;
        mpc_set(point, next, MPC_RNDNN);
        if (close)
            break;
    }
    valid &= inverse_complex_forward(value, derivative, point, radius);
    if (valid) {
        mpc_sub(residual, value, target, MPC_RNDNN);
        mpfr_abs(norm, mpc_realref(residual), MPFR_RNDU);
        mpfr_abs(other, mpc_imagref(residual), MPFR_RNDU);
        mpfr_max(norm, norm, other, MPFR_RNDU);
        mpfr_add(radius, radius, norm, MPFR_RNDU);
        /* The forward margin exceeds original target capture and subtraction
         * error by many bits. Sixteen times their combined bound covers the
         * inverse derivative/norm factors and every final radius addition. */
        mpfr_mul_2ui(radius, radius, 4, MPFR_RNDU);
        for (unsigned coordinate = 0; valid && coordinate < 2; ++coordinate) {
            mpfr_srcptr component = coordinate ? mpc_imagref(point) : mpc_realref(point);
            mpfr_sub(lower, component, radius, MPFR_RNDD);
            mpfr_add(upper, component, radius, MPFR_RNDU);
            mpfr_set(rounded[0], lower, MPFR_RNDN);
            mpfr_set(rounded[1], upper, MPFR_RNDN);
            valid = mpfr_equal_p(rounded[0], rounded[1]);
            if (valid)
                mpfr_set(coordinate ? output_imaginary : output_real, rounded[0], MPFR_RNDN);
        }
    }
    mpc_clear(target);
    mpc_clear(point);
    mpc_clear(value);
    mpc_clear(derivative);
    mpc_clear(residual);
    mpc_clear(correction);
    mpc_clear(next);
    mpfr_clears(lower, upper, radius, norm, other, rounded[0], rounded[1], (mpfr_ptr)0);
    if (!valid)
        errno = ERANGE;
    return valid;
}
