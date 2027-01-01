/**
 * @file numf_gamma_inverse.c
 * @brief Enclosed positive-real Gamma, log-Gamma and factorial inverse branches.
 *
 * Guarded Newton refinement retains the complete target and proves the final root rounding from
 * log-Gamma residual bounds. Enclosed slopes and a positive trigamma bound may certify a Newton
 * correction without repeating full-width forward work. Immutable turning-point generations
 * supply branch and domain bounds; ambiguous targets request independently wider generations.
 * These private numerical facilities share the ordinary real Gamma forward kernels and never
 * retain input-dependent answers between calls.
 */
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMF_MATHS_INTERNAL_ACCESS
#include "numf_maths.h"

typedef struct _gamma_turning_t {
    numf_t *point;
    numf_t *lower;
    numf_t *upper;
    numf_t *minimum;
    __int128 minimum_error;
    size_t precision;
    struct _gamma_turning_t *previous;
} gamma_turning_t;

static pthread_mutex_t turning_lock = PTHREAD_MUTEX_INITIALIZER;
static gamma_turning_t *turning_generation;

/* All published turning-point bounds remain valid until ordinary module consumers have finished. */
static void __attribute__((destructor(101))) shutdown_gamma_inverse(void)
{
    while (turning_generation) {
        gamma_turning_t *generation = turning_generation;
        turning_generation = generation->previous;
        numf_free(generation->point);
        numf_free(generation->lower);
        numf_free(generation->upper);
        numf_free(generation->minimum);
        free(generation);
    }
}

/* The turning point is the unique positive digamma zero. Each generation starts from exact zero;
 * wider generations never widen older rounded digits. Immutable bounds outlive all callers. */
static gamma_turning_t *turning_build(size_t precision)
{
    numf_t *v[6] = {0};
    gamma_turning_t *result = NULL;
    size_t extra = 64;
    int status = 0;
    while (!status) {
        if (extra > SIZE_MAX - precision || !num_precision_valid(precision + extra)) {
            errno = EOVERFLOW;
            goto finish;
        }
        v[4] = numf_small(0, precision + extra);
        status = v[4] ? numf_polygamma_inverse_enclosed(v[4], 0, precision + extra, precision, v) : -1;
        numf_free(v[4]);
        v[4] = NULL;
        if (status < 0)
            goto finish;
        if (!status) {
            if (extra > SIZE_MAX / 2) {
                errno = EOVERFLOW;
                goto finish;
            }
            extra *= 2;
        }
    }
    bool negative = false;
    __int128 error = 0;
    v[3] = numf_lgamma_value_work(v[0], precision, &negative, &error);
    __int128 unit = numf_top(v[0]) - precision;
    if (!v[3])
        goto finish;
    if (unit < INT64_MIN || unit > INT64_MAX) {
        errno = EOVERFLOW;
        goto finish;
    }
    v[4] = numf_from_words((const uint64_t[]){1}, 1, (int64_t)unit, false, precision);
    v[1] = v[4] ? numf_binary(v[0], v[4], NUMF_SUBTRACT, precision) : NULL;
    v[2] = v[1] ? numf_binary(v[0], v[4], NUMF_ADD, precision) : NULL;
    if (!v[2])
        goto finish;
    /* On [1,2], psi'(x)<2. The critical-point displacement contributes less than one
     * squared coordinate ulp to log Gamma; ordinary forward work keeps its larger radius. */
    if (2 * unit + 2 > error)
        error = 2 * unit + 2;
    for (unsigned i = 0; i < 4; ++i)
        if (!numf_escape(v + i))
            goto finish;
    result = malloc(sizeof(*result));
    if (result) {
        *result = (gamma_turning_t){.point = v[0], .lower = v[1], .upper = v[2], .minimum = v[3],
                                   .minimum_error = error, .precision = precision};
        memset(v, 0, 4 * sizeof(*v));
    }
finish:
    numf_clear(v, 6);
    return result;
}

/* Compute outside the publication lock: forward Gamma and inverse digamma may borrow ordinary
 * coefficient/constant caches. Failed growth leaves every previous immutable generation untouched. */
static const gamma_turning_t *turning_borrow(size_t precision)
{
    gamma_turning_t *current = __atomic_load_n(&turning_generation, __ATOMIC_ACQUIRE);
    if (current && current->precision >= precision)
        return current;
    if (precision > SIZE_MAX - 127) {
        errno = EOVERFLOW;
        return NULL;
    }
    size_t target = (precision + 127) & ~(size_t)127;
    gamma_turning_t *replacement = turning_build(target);
    if (!replacement)
        return NULL;
    pthread_mutex_lock(&turning_lock);
    current = __atomic_load_n(&turning_generation, __ATOMIC_RELAXED);
    if (!current || current->precision < target) {
        replacement->previous = current;
        __atomic_store_n(&turning_generation, replacement, __ATOMIC_RELEASE);
        current = replacement;
        replacement = NULL;
    }
    pthread_mutex_unlock(&turning_lock);
    if (replacement) {
        numf_free(replacement->point);
        numf_free(replacement->lower);
        numf_free(replacement->upper);
        numf_free(replacement->minimum);
        free(replacement);
    }
    return current;
}

/* The maximum of a few absolute-radius exponents bounds their sum after two spare bits.
 * A NULL residual bounds only forward/capture error, for deciding the sign of a domain difference. */
static __int128 gamma_residual_error(const numf_t *residual, const numf_t *value,
                                      const numf_t *target, __int128 value_error,
                                      __int128 target_error, size_t working)
{
    __int128 error = residual ? numf_top(residual) : value_error;
    if (value_error > error)
        error = value_error;
    if (target_error > error)
        error = target_error;
    __int128 peak = numf_top(value) > numf_top(target) ? numf_top(value) : numf_top(target);
    if (peak - working + 2 > error)
        error = peak - working + 2;
    return error + 2;
}

/* Shift an enclosed root before final rounding; subtracting from an already rounded inverse
 * would introduce an extra rounding. The unshifted branch retains its original fast path. */
static int gamma_root_round(const numf_t *point, __int128 radius, unsigned offset,
                               size_t precision, numf_t **result)
{
    size_t working = numf_precision(point);
    numf_t *shifted = offset ? numf_with_long(point, -(long)offset, NUMF_ADD, working) : NULL;
    if (offset && !shifted)
        return -1;
    if (offset) {
        __int128 arithmetic = numf_top(point) - working + 2;
        if (arithmetic > radius)
            radius = arithmetic;
        ++radius;
    }
    const numf_t *value = offset ? shifted : point;
    int status = numf_round_absolute(value, radius, precision, result);
    numf_free(shifted);
    return status;
}

/* Between 1 and 2, log Gamma exceeds its minimum by at least (x-alpha)^2/4.
 * Thus sufficiently close roots on both sides can share a proved rounding of alpha. */
static int gamma_stationary_round(const gamma_turning_t *turning, const numf_t *target,
                                     const numf_t *difference, __int128 target_error,
                                     __int128 difference_error, unsigned offset, size_t precision, numf_t **result)
{
    numf_view_t view;
    if (!numf_borrow(target, &view))
        return -1;
    if (!view.negative || !view.count || numf_top(target) - 1 <= target_error)
        return 0;
    __int128 bound = numf_top(difference) > difference_error ? numf_top(difference) : difference_error;
    bound += 1;
    __int128 radius = (bound < 0 ? bound / 2 : (bound + 1) / 2) + 1;
    __int128 coordinate_error = numf_top(turning->point) - turning->precision;
    if (coordinate_error > radius)
        radius = coordinate_error;
    radius += 1;
    return gamma_root_round(turning->point, radius, offset, precision, result);
}

/* Only a seed uses the quadratic minimum approximation. Every accepted answer subsequently
 * passes the same independent residual proof, including close approaches to the turning point. */
static numf_t *gamma_inverse_seed(const numf_t *target, const numf_t *difference,
                                    const gamma_turning_t *turning, bool lower, size_t precision)
{
    numf_t *v[4] = {0};
    numf_t *result = NULL;
    numf_view_t view;
    if (!numf_borrow(target, &view))
        return NULL;
    if (view.negative && view.count) {
        v[0] = numf_scaled(difference, 1, false, precision);
        v[1] = v[0] ? numf_eval_work(NUMF_MATH_SQRT, v[0], precision) : NULL;
        result = v[1] ? numf_binary(turning->point, v[1], lower ? NUMF_SUBTRACT : NUMF_ADD, precision) : NULL;
    } else if (lower) {
        v[0] = numf_scaled(target, 0, true, precision);
        result = v[0] ? numf_eval_work(NUMF_EXP, v[0], precision) : NULL;
    } else if (numf_top(target) < 3)
        result = numf_with_long(target, 2, NUMF_ADD, precision);
    else {
        v[0] = numf_eval_work(NUMF_LOG, target, precision);
        result = v[0] ? numf_binary(target, v[0], NUMF_DIVIDE, precision) : NULL;
    }
    numf_clear(v, 4);
    return result;
}

/* On the retained side of alpha, psi' > 1/t bounds the magnitude of psi from below.
 * A power-of-two neighbourhood smaller than one quarter of the point's separation from alpha
 * has |psi| > delta/(2*max(x,alpha)). The forward residual therefore bounds the root displacement. */
static int gamma_inverse_round(const numf_t *x, const numf_t *distance,
                                  const gamma_turning_t *turning, __int128 residual_error,
                                  bool lower, unsigned offset, size_t precision, numf_t **result)
{
    __int128 top = numf_top(x), separation = numf_top(distance);
    __int128 delta = (top < separation ? top : separation) - 4;
    __int128 maximum = top > numf_top(turning->upper) ? top : numf_top(turning->upper);
    __int128 radius = residual_error + maximum + 1 - delta;
    /* Recurrence gives |psi(t)|>1/(4*x) throughout this neighbourhood when x<1/2.
     * For x>=4 on the increasing branch, psi(t)>=psi(3)=3/2-Euler>1/2. These
     * bounds avoid losing thousands of guard bits for very small or very large roots.
     * For x<1, psi(t)<-1/4 throughout the retained neighbourhood: psi(1)=-Euler<-1/2
     * and psi'(t)<2 above one. For x>=2, its lower edge exceeds 15/8; psi(2)>2/5
     * and psi'(t)<1/t+1/t^2<1 on [15/8,2] give psi(t)>1/4. */
    if (lower && top <= -1)
        radius = residual_error + top + 2;
    else if (lower && top <= 0)
        radius = residual_error + 2;
    else if (!lower && top >= 3)
        radius = residual_error + 1;
    else if (!lower && top >= 2)
        radius = residual_error + 2;
    if (radius >= delta)
        return 0;
    return gamma_root_round(x, radius, offset, precision, result);
}

/* Slopes need half-stage relative accuracy. They may be tiny near alpha even though x is order one;
 * widen their work independently instead of accepting cancellation in a coarse digamma value. */
static numf_t *gamma_inverse_slope(const numf_t *x, size_t stage, __int128 *radius)
{
    if (stage > SIZE_MAX - 64) {
        errno = EOVERFLOW;
        return NULL;
    }
    size_t relative = stage / 2 + 16, working = relative + 48;
    if (relative <= 96) {
        numf_t *capture = numf_with_precision(x, 112), *value = NULL;
        int compact = capture ? numf_polygamma_fixed(capture, false, 0, working, relative, &value) : -1;
        numf_free(capture);
        if (compact < 0)
            return NULL;
        if (compact) {
            *radius = numf_top(value) - relative + 2;
            return value;
        }
    }
    for (;;) {
        if (!num_precision_valid(working)) {
            errno = EOVERFLOW;
            return NULL;
        }
        __int128 error = 0;
        numf_t *value = numf_polygamma_positive_work(x, 0, working, &error);
        if (!value)
            return NULL;
        __int128 top = numf_top(value);
        if (top != INT64_MIN && error < top - relative) {
            *radius = error;
            return value;
        }
        numf_free(value);
        if (working > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return NULL;
        }
        working *= 2;
    }
}

/* For an unclipped Newton step c, division and subtraction roundoff, the old residual
 * radius and the enclosed slope bound f(x-c). Along this segment t>x/2, hence
 * psi'(t)<1/t+1/t^2<2^(max(2-top(x),4-2*top(x))+1). Five positive errors
 * fit inside their largest power-of-two radius plus three bits. */
static __int128 gamma_newton_residual(const numf_t *point, const numf_t *step, const numf_t *slope,
                                        __int128 residual_error, __int128 slope_error, size_t working)
{
    __int128 x = numf_top(point), c = numf_top(step), s = numf_top(slope);
    __int128 rounding = (x > c ? x : c) - working + 2;
    __int128 distance = (c > rounding ? c : rounding) + 1;
    __int128 curvature = 2 - x > 4 - 2 * x ? 2 - x : 4 - 2 * x;
    const __int128 errors[] = {
        slope_error + c,
        s + c - working + 2,
        (s > slope_error ? s : slope_error) + rounding + 1,
        curvature + 1 + 2 * distance
    };
    for (unsigned k = 0; k < sizeof(errors) / sizeof(*errors); ++k)
        if (errors[k] > residual_error) residual_error = errors[k];
    return residual_error + 3;
}

/* Both positive inverse branches use log Gamma as their defining function. Final residual
 * bounds include target capture and logarithm work, independently of the locating Newton slopes. */
int numf_gamma_inverse_enclosed(const numf_t *target, unsigned selector, size_t working,
                                  size_t precision, numf_t **result)
{
    numf_view_t input;
    if (!target || !result || selector > 4 || working < 32 || working <= precision ||
        working > SIZE_MAX - 64 || !num_precision_valid(working + 64) ||
        !num_precision_valid(precision) || !numf_borrow(target, &input)) {
        errno = EINVAL;
        return -1;
    }
    bool lower = (selector & 1) != 0, logarithmic = (selector & 2) != 0;
    unsigned offset = selector >> 2;
    if (!logarithmic && (!input.count || input.negative)) {
        errno = EDOM;
        return -1;
    }
    size_t capture = working + 64;
    numf_t *value = logarithmic ? numf_with_precision(target, capture) :
                                  numf_eval_work(NUMF_LOG, target, capture);
    numf_t *difference = NULL, *x = NULL;
    int status = -1;
    const gamma_turning_t *turning = value ? turning_borrow(128) : NULL;
    if (!turning)
        goto finish;
    __int128 target_error = numf_top(target) - working + 2;
    if (!logarithmic) {
        __int128 top = numf_top(value) > 0 ? numf_top(value) : 0;
        unsigned logarithm = 64u - (unsigned)__builtin_clzll(capture);
        target_error = top - capture + 24 + logarithm;
        if (2 - (__int128)working > target_error)
            target_error = 2 - (__int128)working;
    }
    difference = numf_binary(value, turning->minimum, NUMF_SUBTRACT, capture);
    if (!difference)
        goto finish;
    __int128 domain_error = gamma_residual_error(NULL, turning->minimum, value,
                                                   turning->minimum_error, target_error, capture);
    numf_view_t domain;
    if (!numf_borrow(difference, &domain))
        goto finish;
    if (!domain.count || numf_top(difference) - 1 <= domain_error) {
        /* A coarse immutable bracket suffices away from the minimum. Grow its
         * independent enclosure only when the target cannot yet be classified. */
        if (turning->precision < capture) {
            turning = turning_borrow(capture);
            if (!turning || !numf_replace(&difference,
                    numf_binary(value, turning->minimum, NUMF_SUBTRACT, capture))) goto finish;
            domain_error = gamma_residual_error(NULL, turning->minimum, value,
                                                  turning->minimum_error, target_error, capture);
            if (!numf_borrow(difference, &domain)) goto finish;
        }
        if (!domain.count || numf_top(difference) - 1 <= domain_error) {
            status = 0;
            goto finish;
        }
    }
    if (domain.negative) {
        errno = EDOM;
        goto finish;
    }
    status = gamma_stationary_round(turning, value, difference, target_error, domain_error, offset, precision, result);
    if (status)
        goto finish;
    status = -1;
    size_t stage = 32;
    bool reseed = true;
    for (;;) {
        size_t bits = stage + 64;
        if (reseed) {
            numf_free(x);
            x = gamma_inverse_seed(value, difference, turning, lower, bits);
            reseed = false;
        } else if (!numf_replace(&x, numf_with_precision(x, bits)))
            goto finish;
        if (!x)
            goto finish;
        bool advanced = false;
        for (unsigned iteration = 0; iteration < 64; ++iteration) {
            numf_t *v[6] = {numf_binary(lower ? turning->lower : x, lower ? x : turning->upper,
                                        NUMF_SUBTRACT, bits)};
            numf_view_t separation;
            if (!v[0] || !numf_borrow(v[0], &separation)) {
                numf_clear(v, 6);
                goto finish;
            }
            if (!separation.count || separation.negative) {
                numf_clear(v, 6);
                advanced = true;
                reseed = true;
                break;
            }
            bool negative = false;
            __int128 error = 0;
            v[1] = numf_lgamma_value_work(x, bits, &negative, &error);
            v[2] = v[1] ? numf_binary(v[1], value, NUMF_SUBTRACT, bits) : NULL;
            if (!v[2]) {
                numf_clear(v, 6);
                goto finish;
            }
            if (stage == working) {
                __int128 radius = gamma_residual_error(v[2], v[1], value, error, target_error, bits);
                status = gamma_inverse_round(x, v[0], turning, radius, lower, offset, precision, result);
                if (status) {
                    numf_clear(v, 6);
                    goto finish;
                }
                status = -1;
            }
            __int128 uncertainty = gamma_residual_error(NULL, v[1], value, error, target_error, bits);
            if (numf_top(v[2]) <= uncertainty + 1) {
                /* A coarse forward value cannot locate two roots closer than its own error.
                 * Advance arithmetic precision instead of iterating on cancellation noise. */
                numf_clear(v, 6);
                advanced = true;
                break;
            }
            __int128 slope_error = 0;
            v[3] = gamma_inverse_slope(x, stage, &slope_error);
            v[4] = v[3] ? numf_binary(v[2], v[3], NUMF_DIVIDE, bits) : NULL;
            numf_view_t correction;
            if (!v[4] || !numf_borrow(v[4], &correction)) {
                numf_clear(v, 6);
                goto finish;
            }
            size_t accuracy = stage == working ? stage : stage / 2;
            bool close = numf_top(v[4]) <= numf_top(x) - accuracy - 4;
            const numf_t *limit = numf_order(v[0], x) < 0 ? v[0] : x;
            bool limited = numf_top(v[4]) >= numf_top(limit) - 3;
            if (limited &&
                !numf_replace(v + 4, numf_scaled(limit, -2, correction.negative, bits))) {
                numf_clear(v, 6);
                goto finish;
            }
            v[5] = numf_binary(x, v[4], NUMF_SUBTRACT, bits);
            if (!v[5]) {
                numf_clear(v, 6);
                goto finish;
            }
            if (stage == working && stage >= 256 && !limited) {
                __int128 radius = gamma_newton_residual(x, v[4], v[3], uncertainty, slope_error, bits);
                numf_t *distance = numf_binary(lower ? turning->lower : v[5],
                                                lower ? v[5] : turning->upper, NUMF_SUBTRACT, bits);
                numf_view_t retained;
                if (!distance || !numf_borrow(distance, &retained)) {
                    numf_free(distance); numf_clear(v, 6);
                    goto finish;
                }
                int accepted = retained.count && !retained.negative ?
                    gamma_inverse_round(v[5], distance, turning, radius, lower, offset, precision, result) : 0;
                numf_free(distance);
                if (accepted) {
                    status = accepted;
                    numf_clear(v, 6);
                    goto finish;
                }
                status = -1;
            }
            close |= numf_same_rounding(x, v[5]);
            numf_free(x);
            x = v[5];
            v[5] = NULL;
            numf_clear(v, 6);
            if (close) {
                advanced = true;
                break;
            }
        }
        if (!advanced) {
            errno = ERANGE;
            goto finish;
        }
        if (stage == working) {
            status = 0;
            goto finish;
        }
        /* Include the complete guarded target in the ladder instead of performing an
         * almost-full power-of-two stage immediately before the final residual proof. */
        size_t next_stage = working;
        while ((next_stage + 1) / 2 > stage) next_stage = (next_stage + 1) / 2;
        stage = next_stage;
        /* Close roots carry more information in the quadratic seed than in a coarse iterate.
         * Re-form that seed when the new arithmetic can finally represent their separation. */
        if (numf_top(difference) < -32)
            reseed = true;
    }
finish:
    numf_free(x);
    numf_free(difference);
    numf_free(value);
    return status;
}
