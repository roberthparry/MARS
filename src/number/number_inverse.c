/**
 * @file number_inverse.c
 * @brief Native continuation shared by selected scalar and Cartesian inverse families.
 *
 * A direct profile table chooses the forward pair, real germ and fallback anchor. Adaptive straight
 * target segments retain the accepted branch before progressively wider native Newton corrections refine its digits.
 * Two independently guarded solves must round alike. This is the compatibility continuation path;
 * specialised enclosure kernels remain preferred where their admitted domains apply.
 */
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "number-t.h"
#define MARS_NUMBER_CONTROL_INTERNAL_ACCESS
#include "number_control.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_SCOPE_INTERNAL_ACCESS
#include "number_scope.h"
#define MARS_NUMBER_INVERSE_INTERNAL_ACCESS
#include "number_inverse.h"

typedef struct {
    number_t (*value)(number_t, number_t);
    number_t (*slope)(number_t, number_t);
    number_t (*seed)(number_t, number_t);
    number_t (*pair)(number_t, number_t, number_t *);
    bool (*enclose)(number_t, number_t, number_t, number_t, size_t);
    double anchor;
    bool second_derivative;
    number_t (*work)(number_t, number_t, number_t *);
} inverse_profile_t;

static bool small(number_t difference, number_t scale, long bits)
{
    NUM_SCOPE(scope);
    number_t magnitude = num_abs(scale);
    if (num_lt(magnitude, NUM_ONE)) magnitude = NUM_ONE;
    return num_le(num_abs(difference), num_ldexp(magnitude, -bits));
}

/* On 7/4<=Re(s)<=5/2 and |Im(s)|<=1/8, Re(zeta''(s))>1/16.
 * Terms through N=2^14 have non-negative real parts. The terms n=2..5 alone exceed
 * (31/32)*(2/27+1/16+1/18+9/224)>0.225, using elementary logarithm bounds.
 * The remaining absolute tail is below the integral of (log x)^2/x^(7/4) from N,
 * which is less than (9.8^2/(3/4)+2*9.8/(3/4)^2+2/(3/4)^3)/1400<0.120.
 * Thus any segment in this convex rectangle has |delta zeta'|>=|delta s|/16.
 * Rouche's theorem gives a unique local root when the residual radius fits inside it.
 * The forward recurrence's surplus bits and bounded positive-half-plane sums leave
 * ample room for a conservative 2^40 working-ulp allowance, including native tail uncertainty. This proves a stronger
 * distance test without evaluating another finite-difference slope at an already settled point. */
static bool zeta_slope_box(number_t point, number_t value, number_t target, number_t residual, size_t goal)
{
    NUM_SCOPE(scope);
    size_t working = num_get_effective_prec_bits(value);
    if (working < goal + 64) return false;
    number_t real = num_real_part(point), imaginary = num_abs(num_imag_part(point));
    number_t seven = num_create_from_long(7), five = num_create_from_long(5);
    if (!num_gt(num_mul_long(real, 4), seven) || !num_lt(num_mul_long(real, 2), five) ||
        !num_lt(num_ldexp(imaginary, 3), NUM_ONE)) return false;
    number_t scale = num_abs(value), other = num_abs(target);
    if (num_lt(scale, other)) scale = other;
    if (num_lt(scale, NUM_ONE)) scale = NUM_ONE;
    number_t uncertainty = num_ldexp(scale, 40 - (long)working);
    number_t radius = num_mul_long(num_add(num_abs(residual), uncertainty), 32);
    return small(radius, point, (long)goal + 24) &&
           num_gt(num_mul_long(num_sub(real, radius), 4), seven) &&
           num_lt(num_mul_long(num_add(real, radius), 2), five) &&
           num_lt(num_ldexp(num_add(imaginary, radius), 3), NUM_ONE);
}

static number_t zeta_value(number_t x, number_t parameter)
{
    (void)parameter;
    return num_zeta(x);
}

static number_t zeta_slope(number_t x, number_t parameter)
{
    (void)parameter;
    return num_zetap(x);
}

static number_t zeta_seed(number_t y, number_t parameter)
{
    (void)parameter;
    return num_gt(y, NUM_ONE) ? num_invzetah_s(y, NUM_ONE) : (number_t){0};
}

static number_t zeta_pair(number_t x, number_t parameter, number_t *slope)
{
    (void)parameter;
    return num_zeta_pair(x, slope);
}

static number_t zeta_work_pair(number_t x, number_t parameter, number_t *slope)
{
    (void)parameter;
    return number_inverse_zeta_pair(x, slope);
}

/* Curvature remains a separate shortened proposal; this callback supplies only its guarded residual. */
static number_t zeta_slope_work(number_t x, number_t parameter, number_t *slope)
{
    (void)parameter;
    (void)slope;
    number_t derivative = {0}, value = number_inverse_zeta_pair(x, &derivative);
    num_destroy(&value);
    return derivative;
}

static number_t zeta_second(number_t x, number_t parameter)
{
    (void)parameter;
    NUM_SCOPE(scope);
    size_t precision = num_get_effective_prec_bits(x);
    number_t scale = num_abs(x);
    if (num_lt(scale, NUM_ONE)) scale = NUM_ONE;
    /* A centred step near 2^(-work/4) balances truncation and differenced rounding.
     * The slope proposes corrections; it need not have the root's full precision.
     * The original forward residual and independent guarded solves decide acceptance. */
    number_t h = num_ldexp(scale, -(long)(precision / 4 + 8));
    /* The centred difference already has O(2^(-precision/2)) truncation error.
     * Retaining three quarters of the work bits plus 48 guards keeps sampled
     * rounding below that error after division by h. Branch tracing at its short
     * budget is unchanged; the original full-budget residual still decides acceptance. */
    size_t sampled = precision > 512 ? precision - precision / 4 + 48 : precision;
    number_t high_point = num_const_prec(num_add(x, h), sampled);
    number_t low_point = num_const_prec(num_sub(x, h), sampled);
    number_t high = zeta_slope_work(high_point, parameter, NULL);
    number_t low = zeta_slope_work(low_point, parameter, NULL);
    return number_scope_result(&scope, num_div(num_sub(high, low), num_mul(NUM_TWO, h)));
}

static number_t zeta_slope_seed(number_t y, number_t parameter)
{
    (void)parameter;
    return num_zetapinv(y);
}

static number_t hurwitz_slope(number_t x, number_t parameter)
{
    return num_zatahp(x, parameter);
}

static number_t shift_value(number_t x, number_t parameter)
{
    return num_zetah(parameter, x);
}

static number_t shift_slope(number_t x, number_t parameter)
{
    NUM_SCOPE(scope);
    return number_scope_result(&scope, num_neg(num_mul(parameter, num_zetah(num_add(parameter, NUM_ONE), x))));
}

static number_t sinc_value(number_t x, number_t parameter)
{
    (void)parameter;
    return num_sinc(x);
}

static number_t sinc_slope(number_t x, number_t parameter)
{
    (void)parameter;
    NUM_SCOPE(scope);
    return number_scope_result(&scope, num_div(num_sub(num_cos(num_mul(NUM_PI, x)), num_sinc(x)), x));
}

static number_t sinc_seed(number_t y, number_t parameter)
{
    (void)parameter;
    return num_invsinc(y);
}

static number_t dilog_value(number_t x, number_t parameter)
{
    (void)parameter;
    return num_dilog(x);
}

static number_t dilog_slope(number_t x, number_t parameter)
{
    (void)parameter;
    NUM_SCOPE(scope);
    if (num_is_zero(x)) return num_clone(NUM_ONE);
    return number_scope_result(&scope, num_div(num_neg(num_ln(num_sub(NUM_ONE, x))), x));
}

static number_t dilog_seed(number_t y, number_t parameter)
{
    (void)parameter;
    return num_diloginv(y);
}

static number_t hurwitz_pair(number_t x, number_t parameter, number_t *slope)
{
    return number_inverse_hurwitz_pair(x, parameter, slope);
}

static const inverse_profile_t profiles[NUMBER_INVERSE_COUNT] = {
    [NUMBER_INVERSE_ZETA]       = {zeta_value, zeta_slope, zeta_seed, zeta_pair, NULL, 2.0, false, zeta_work_pair},
    [NUMBER_INVERSE_ZETA_SLOPE] = {zeta_slope, zeta_second, zeta_slope_seed, NULL, zeta_slope_box, 2.0, true, zeta_slope_work},
    [NUMBER_INVERSE_HURWITZ_S]  = {num_zetah,   hurwitz_slope, num_invzetah_s,  hurwitz_pair, NULL,           2.0, false, NULL},
    [NUMBER_INVERSE_HURWITZ_A]  = {shift_value, shift_slope,   num_invzetah_a,  NULL,         NULL,           1.5, false, NULL},
    [NUMBER_INVERSE_SINC]       = {sinc_value,  sinc_slope,    sinc_seed,       NULL,         NULL,           0.5, false, NULL},
    [NUMBER_INVERSE_DILOG]      = {dilog_value, dilog_slope,   dilog_seed,      NULL,         NULL,           0.5, false, NULL}
};

static number_t cartesian(number_t value, size_t precision)
{
    NUM_SCOPE(scope);
    number_t re = num_const_prec(num_real_part(value), precision);
    number_t im = num_const_prec(num_imag_part(value), precision);
    number_t result = num_create_from_parts(re, im);
    if (num_set_prec_bits(&result, precision)) return (number_t){0};
    return number_scope_result(&scope, result);
}

/* Exact coordinates also need an explicit floating budget: a precision-free integer germ
 * would make the public real inverse fall back to the caller's much larger default. */
static number_t real_capture(number_t original, size_t precision)
{
    numr_t source = num_real_borrow(original);
    numf_t *owned = NULL;
    const numf_t *captured = numr_float_operand(&source, precision, &owned);
    number_t result = num_float_publish(captured ? numf_with_precision(captured, precision) : NULL);
    numf_free(owned);
    return result;
}

static number_t advance(const inverse_profile_t *profile, number_t point, number_t target,
                          number_t parameter, number_t initial, number_t limit, size_t goal, bool refining)
{
    NUM_SCOPE(scope);
    number_t guess = num_clone(initial);
    for (unsigned iteration = 0; iteration < 32; ++iteration) {
        if (!number_work_step("Inverse continuation refinement")) return (number_t){0};
        number_t slope = {0};
        bool proposal = refining && profile->second_derivative && goal > 192;
        /* Guarded Newton work must not recursively request public forward agreement at every
         * iterate. Branch tracing retains its original public callbacks; both final solves and
         * their original residual, correction and rounded-agreement checks remain mandatory. */
        number_t value = refining && profile->work ? profile->work(guess, parameter, &slope) :
            !proposal && profile->pair ? profile->pair(guess, parameter, &slope) : profile->value(guess, parameter);
        if (!num_is_finite(value)) break;
        number_t residual = num_sub(value, target);
        bool settled = small(residual, target, (long)goal + 24);
        if (refining && settled && profile->enclose && profile->enclose(guess, value, target, residual, goal))
            return number_scope_result(&scope, guess);
        if (proposal && !settled) {
            /* Short slopes only propose Newton steps after branch tracing has finished.
             * Acceptance always recomputes the original full-budget slope and residual. */
            size_t precision = (goal + 1) / 2 + 96;
            number_t at = num_const_prec(guess, precision), fixed = num_const_prec(parameter, precision);
            slope = profile->slope(at, fixed);
            if (!num_is_finite(slope) || num_is_zero(slope))
                slope = profile->slope(guess, parameter);
        } else if (!num_is_valid(slope)) slope = profile->slope(guess, parameter);
        if (!num_is_finite(slope) || num_is_zero(slope)) break;
        number_t correction = num_div(residual, slope);
        if (!num_is_finite(correction)) break;
        if (settled && small(correction, guess, (long)goal + 24))
            return number_scope_result(&scope, guess);
        guess = num_sub(guess, correction);
        if (!num_is_finite(guess) || num_gt(num_abs(num_sub(guess, point)), limit)) break;
    }
    errno = ERANGE;
    return (number_t){0};
}

static number_t solve(number_t original, number_t original_parameter, const inverse_profile_t *profile,
                        size_t goal, number_t predictor_seed)
{
    NUM_SCOPE(scope);
    size_t guard = profile->second_derivative ? 128 : 96;
    /* The final answer limit is not the working limit: both independent solves
     * need surplus bits, and each Newton stage needs its own residual guards. */
    if (goal > 16384 - guard) { errno = ERANGE; return (number_t){0}; }
    if (num_is_valid(predictor_seed)) {
        size_t working = goal + guard;
        number_t target = cartesian(original, working), parameter = num_const_prec(original_parameter, working);
        number_t point = cartesian(predictor_seed, working), limit = num_add(NUM_ONE, num_abs(point));
        /* The first pass establishes the continuation branch. Its rounded output is only a
         * predictor for this independent higher-budget residual and correction calculation. */
        return number_scope_result(&scope,
            advance(profile, point, target, parameter, point, limit, goal, true));
    }
    number_t original_real = num_real_part(original);
    number_t distance = num_abs(num_sub(original_real, NUM_ONE));
    bool near_one = !num_is_zero(distance) && num_get_exponent2(distance) < -32;
    size_t path_goal = near_one || goal <= 192 ? goal : 96, working = path_goal + guard;
    number_t target = cartesian(original, working), parameter = num_const_prec(original_parameter, working);
    size_t seed_precision = near_one ? working : 64;
    /* Near-one germs retain the original exact-distance policy. Ordinary short germs need
     * explicit floating owners so integral coordinates cannot request the default budget. */
    number_t real_target = near_one ? num_const_prec(original_real, seed_precision) :
                                     real_capture(original_real, seed_precision);
    number_t parameter_real = num_real_part(original_parameter);
    number_t real_parameter = near_one ? num_const_prec(parameter_real, 64) : real_capture(parameter_real, 64);
    number_t seed = profile->seed(real_target, real_parameter);
    if (!num_is_finite(seed)) seed = num_create_from_double(profile->anchor);
    number_t point = cartesian(seed, working);
    number_t anchor = profile->value(point, parameter), delta = num_sub(target, anchor);
    if (!num_is_finite(anchor) || !num_is_finite(delta)) return (number_t){0};
    uint64_t position = 0, step = UINT64_C(1) << 29, end = UINT64_C(1) << 32;
    for (unsigned segment = 0; segment < 1024; ++segment) {
        if (!number_work_step("Inverse continuation segment")) return (number_t){0};
        uint64_t next = position + step < end ? position + step : end;
        number_t stage = next == end ? target : num_add(anchor, num_ldexp(num_mul_long(delta, (long)next), -32));
        number_t slope = profile->slope(point, parameter);
        if (!num_is_finite(slope) || num_is_zero(slope)) break;
        number_t predictor = num_div(num_ldexp(num_mul_long(delta, (long)(next - position)), -32), slope);
        number_t limit = num_add(NUM_ONE, num_mul_long(num_abs(predictor), 8));
        number_t candidate = advance(profile, point, stage, parameter, num_add(point, predictor), limit, path_goal, false);
        if (!num_is_finite(candidate)) {
            if (!number_work_poll()) return (number_t){0};
            step /= 2;
            if (!step) break;
            continue;
        }
        point = candidate;
        position = next;
        if (position == end) break;
        if (step < end / 4) step *= 2;
    }
    if (position == end) {
        /* Branch tracing needs a reliable local root, not the final thousands of bits.
         * Recapture both original sources at every wider stage. The endpoint retains
         * the full correction/residual checks and the independent wider solve. */
        for (size_t budget = path_goal; budget < goal;) {
            /* Work backwards from the guarded goal so the penultimate solve uses half its
             * precision, rather than an unnecessarily large power-of-two multiple of the seed. */
            size_t next_budget = goal;
            while ((next_budget + 1) / 2 > budget) next_budget = (next_budget + 1) / 2;
            budget = next_budget;
            working = budget + guard;
            target = cartesian(original, working);
            parameter = num_const_prec(original_parameter, working);
            point = cartesian(point, working);
            number_t limit = num_add(NUM_ONE, num_abs(point));
            point = advance(profile, point, target, parameter, point, limit, budget, true);
            if (!num_is_finite(point)) return (number_t){0};
        }
        return number_scope_result(&scope, point);
    }
    errno = ERANGE;
    return (number_t){0};
}

/* Retain original targets for both independent solves and publish only their common final rounding. */
number_t number_inverse_continued(number_t target, number_t parameter,
                                   number_inverse_kind_t kind, size_t precision)
{
    if ((unsigned)kind >= NUMBER_INVERSE_COUNT || !precision || precision > 8192 ||
        !num_is_finite(target) || !num_is_finite(parameter)) { errno = EINVAL; return (number_t){0}; }
    NUM_SCOPE(scope);
    for (size_t extra = 48; extra <= 768; extra *= 2) {
        number_t first = solve(target, parameter, profiles + kind, precision + extra, (number_t){0});
        if (!num_is_finite(first)) return (number_t){0};
        number_t seed = num_const_prec(first, precision);
        number_t second = solve(target, parameter, profiles + kind, precision + extra + 32, seed);
        if (!num_is_finite(second)) return (number_t){0};
        first = num_const_prec(first, precision);
        second = num_const_prec(second, precision);
        if (num_eq(first, second)) return number_scope_result(&scope, second);
    }
    errno = ERANGE;
    return (number_t){0};
}
