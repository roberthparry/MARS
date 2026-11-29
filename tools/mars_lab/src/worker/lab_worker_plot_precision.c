/**
 * @file lab_worker_plot_precision.c
 * @brief Range-aware working precision for isolated native Lab plotting requests.
 *
 * Ordinary curves use a 53-bit mantissa. Close bounds retain guard bits, and a
 * small independent set of higher-precision probes detects numerical instability.
 * Every pass reparses the authored formula: rounding an existing graph cannot
 * recover constants already evaluated at the wrong precision. This policy is
 * local to the Lab worker, not a change to sampler_t's precision-preserving API.
 * Framing uses a fixed 129-point exploratory pass; final curves retain the full adaptive callback budget.
 */
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <string.h>

#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "internal/number_internal.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_LAB_WORKER_INTERNAL_ACCESS
#include "lab_worker_internal.h"

static const size_t plot_precision_limit = 65536;

/* A complete adaptive tree uses intervals*2^(depth+1)+1 callbacks, including midpoint probes. */
unsigned lab_worker_plot_depth(size_t intervals, size_t max_evaluations, unsigned preferred)
{
    if (!intervals || max_evaluations <= intervals)
        return 0u;
    size_t per_interval = (max_evaluations - 1u) / intervals;
    unsigned depth = 0u;
    while (depth < preferred && per_interval >= 4u) {
        per_interval /= 2u;
        ++depth;
    }
    return depth;
}

static bool finite_real(number_t value)
{
    return num_is_real(value) && num_is_finite(value);
}

static number_t lesser(number_t a, number_t b)
{
    return num_clone(num_lt(a, b) ? a : b);
}

static number_t greater(number_t a, number_t b)
{
    return num_clone(num_gt(a, b) ? a : b);
}

size_t lab_worker_plot_range_precision(number_t lower, number_t upper)
{
    NUM_SCOPE(numbers);
    number_t span = num_sub(upper, lower);
    number_t magnitude = greater(num_abs(lower), num_abs(upper));
    if (!finite_real(span) || !num_gt(span, NUM_ZERO))
        return 0;
    /* Thirty-one subdivision bits plus guard bits keep neighbouring probes distinct. */
    long offset = num_get_exponent2(magnitude), width = num_get_exponent2(span);
    if (offset > width && (long double)offset - (long double)width > plot_precision_limit - 48)
        return plot_precision_limit + 1;
    size_t needed = offset > width ? (size_t)(offset - width) + 48 : 53;
    if ((offset > 1023 || width < -1000) && needed < 64)
        needed = 64;
    return needed > 53 ? needed : 53;
}

size_t lab_worker_plot_check_precision(number_t lower, number_t upper)
{
    NUM_SCOPE(numbers);
    /* Resolve loss against a unit-sized intermediate even when the whole range is tiny. */
    number_t magnitude = greater(num_abs(lower), num_abs(upper));
    long exponent = num_get_exponent2(magnitude);
    if (exponent >= 0)
        return 128;
    if (exponent < -(long)(plot_precision_limit - 64))
        return plot_precision_limit;
    size_t bits = (size_t)-exponent + 64;
    return bits > 128 ? bits : 128;
}

static number_t bound_value(const char *source)
{
    expr_t *expression = expr_from_string(source, NULL);
    number_t value = expression ? expr_eval(expression) : num_clone(NUM_NAN);
    expr_free(expression);
    return value;
}

/* Parse before rounding to sampling precision, including ranges below worksheet resolution. */
bool lab_worker_plot_bounds(const char *lower, const char *upper, number_t *lo, number_t *hi)
{
    while (isspace((unsigned char)*lower))
        ++lower;
    while (isspace((unsigned char)*upper))
        ++upper;
    size_t saved_precision = num_get_default_prec_bits();
    size_t length = strlen(lower) + strlen(upper);
    size_t bits = length < (plot_precision_limit - 128) / 4 ? 128 + length * 4 : plot_precision_limit;
    bool ok = false;
    *lo = *hi = NUM_NAN;
    for (;;) {
        num_set_default_prec_bits(bits);
        num_destroy(lo);
        num_destroy(hi);
        *lo = bound_value(lower);
        *hi = bound_value(upper);
        if (!finite_real(*lo) || !finite_real(*hi) || num_gt(*lo, *hi)) {
            errno = EINVAL;
            break;
        }
        size_t needed = lab_worker_plot_range_precision(*lo, *hi);
        if (needed && needed <= bits) {
            ok = true;
            break;
        }
        if (bits == plot_precision_limit) {
            errno = num_eq(*lo, *hi) ? EINVAL : ERANGE;
            break;
        }
        bits = bits > plot_precision_limit / 2 ? plot_precision_limit : bits * 2;
    }
    int saved_error = errno;
    num_set_default_prec_bits(saved_precision);
    errno = saved_error;
    return ok;
}

typedef struct {
    const expr_t *expression;
    expr_t *axis;
    expr_t *second_derivative;
    expr_t *first_derivative;
    lab_worker_sample_t *value, *first, *second;
} plot_evaluation_t;

static sampler_status_t evaluate_plot(number_t parameter, number_t *x, number_t *y, void *argument)
{
    plot_evaluation_t *plot = argument;
    /* This freshly parsed graph is private: update its free binding, including uses inside binders.
     * Display-context snapshots deliberately do not enter summations or other scoped operations. */
    *x = num_clone(parameter);
    *y = lab_worker_sample_eval(plot->value, &parameter);
    return SAMPLER_VALUE;
}

static sampler_status_t evaluate_plot_derivatives(number_t parameter, number_t *x, number_t *y,
                                                  number_t *dx, number_t *dy, number_t *ddx, number_t *ddy,
                                                  void *argument)
{
    plot_evaluation_t *plot = argument;
    expr_set_val(plot->axis, parameter);
    *x = num_clone(parameter);
    *dx = num_clone(NUM_ONE);
    *ddx = num_clone(NUM_ZERO);
    const expr_t *variables[] = {plot->axis};
    /* Reverse mode uses this private graph's actual binding node. Unsupported
     * pullbacks leave tangents unavailable; the ordinary value remains useful. */
    if (plot->first) {
        *y = lab_worker_sample_eval(plot->value, &parameter);
        /* Tangents and curvature have no meaning outside the formula's native domain. */
        if (!finite_real(*y))
            return SAMPLER_VALUE;
        *dy = lab_worker_sample_eval(plot->first, &parameter);
    } else if (expr_eval_derivatives(plot->expression, 1, variables, y, dy) != 0 || !finite_real(*y)) {
        num_destroy(y);
        *y = lab_worker_sample_eval(plot->value, &parameter);
    }
    if (plot->second && finite_real(*y))
        *ddy = lab_worker_sample_eval(plot->second, &parameter);
    return SAMPLER_VALUE;
}

typedef enum { PLOT_CHECK, PLOT_PREVIEW, PLOT_FRAME, PLOT_FULL } plot_sampling_mode_t;

typedef struct {
    size_t intervals, evaluations;
    unsigned depth;
    sampler_method_t method;
    double relative_tolerance;
    bool derivatives;
} plot_sampling_options_t;

static const plot_sampling_options_t plot_sampling_options[] = {
    [PLOT_CHECK]   = {16u,   17u,  0u, SAMPLER_UNIFORM,  0.002, false},
    [PLOT_PREVIEW] = {16u,  513u,  4u, SAMPLER_ADAPTIVE, 0.01,  false},
    [PLOT_FRAME]   = {64u,  129u,  0u, SAMPLER_ADAPTIVE, 0.002, true },
    [PLOT_FULL]    = {64u, 8193u, 24u, SAMPLER_ADAPTIVE, 0.002, true },
};

static sampler_t *sample_at(const char *source, const char *variable, number_t lower, number_t upper,
                             size_t bits, plot_sampling_mode_t mode, double absolute_tolerance)
{
    const plot_sampling_options_t *settings = &plot_sampling_options[mode];
    num_set_default_prec_bits(bits);
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_string(source, &bindings);
    expr_t *axis = bindings ? expr_bindings_get(bindings, variable) : NULL;
    /* Constant equation sides still need a parameter for their horizontal curve. */
    bool detached_axis = !axis;
    if (detached_axis)
        axis = expr_new_named_var(NUM_NAN, variable);
    const expr_t *axes[] = {axis};
    expr_t *reduced = settings->derivatives && bits > 53 ? expr_finite_progression_sample_form(expression, axes, 1) : NULL;
    /* Differentiate authored finite sums before reducing them. Their derivatives
     * are weighted moments with their own stable guard, rather than large nested
     * quotient derivatives with increasingly ill-conditioned cancellations. */
    const expr_t *derivative_source = expression;
    bool regular_progression = settings->derivatives &&
                               expr_finite_circular_progression_sample_regular(expression, axis, lower, upper);
    number_t inverse_lower = NUM_NAN, inverse_upper = NUM_NAN;
    if (settings->derivatives && !regular_progression)
        regular_progression = expr_finite_atan_derivative_sample_bounds(expression, axis,
                                                                         &inverse_lower, &inverse_upper);
    bool pole_progression = settings->derivatives && !regular_progression &&
                            expr_finite_circular_progression_sample_bounds(expression, axis,
                                                                             &inverse_lower, &inverse_upper);
    num_destroy(&inverse_upper);
    num_destroy(&inverse_lower);
    number_t lo = lab_worker_sample_coordinate(lower, bits), hi = lab_worker_sample_coordinate(upper, bits);
    sampler_options_t options = sampler_options_default();
    options.intervals = settings->intervals;
    options.max_evaluations = settings->evaluations;
    options.method = settings->method;
    /* Full curves may spend their unused evaluation budget on a narrow local feature.
     * A complete-tree depth allowance gives every interval the same tiny share,
     * disconnecting steep finite arcs even when most of the budget remains unused.
     * Dense circular poles outside a proved regular window retain their balanced
     * allowance; chasing each singularity would consume the whole work budget.
     * The sampler still enforces the unchanged total callback limit. */
    options.max_depth = mode == PLOT_FULL && pole_progression ?
        lab_worker_plot_depth(options.intervals, options.max_evaluations, 8u) : settings->depth;
    options.absolute_tolerance = absolute_tolerance;
    options.relative_tolerance = settings->relative_tolerance;
    plot_evaluation_t evaluation = {.expression = derivative_source, .axis = axis};
    if (settings->derivatives && !regular_progression && expression && axis) {
        evaluation.first_derivative = expr_finite_sum_sample_derivative(derivative_source, axis);
        if (evaluation.first_derivative)
            evaluation.second_derivative = expr_finite_sum_sample_derivative(evaluation.first_derivative, axis);
        if (!evaluation.second_derivative)
            evaluation.second_derivative = expr_create_2nd_deriv(derivative_source, axis, axis);
        if (!evaluation.first_derivative && (bits == 53 || reduced))
            evaluation.first_derivative = expr_create_deriv(derivative_source, axis);
    }
    evaluation.value = lab_worker_sample_new(expression, &axis, 1, bits);
    evaluation.first = lab_worker_sample_new(evaluation.first_derivative, &axis, 1, bits);
    evaluation.second = lab_worker_sample_new(evaluation.second_derivative, &axis, 1, bits);
    sampler_t *samples = NULL;
    if (expression && axis && evaluation.value)
        samples = !settings->derivatives || regular_progression ? sampler_new(evaluate_plot, &evaluation, lo, hi, &options) :
            sampler_new_with_derivatives(evaluate_plot_derivatives, &evaluation, lo, hi, &options);
    int saved_error = samples ? 0 : (errno ? errno : EINVAL);
    lab_worker_sample_free(evaluation.second);
    lab_worker_sample_free(evaluation.first);
    lab_worker_sample_free(evaluation.value);
    expr_free(evaluation.first_derivative);
    expr_free(evaluation.second_derivative);
    expr_free(reduced);
    if (detached_axis)
        expr_free(axis);
    num_destroy(&hi);
    num_destroy(&lo);
    expr_free(expression);
    expr_bindings_free(bindings);
    errno = saved_error;
    return samples;
}

static number_t visible_value(number_t value, number_t ymin, number_t ymax)
{
    if (finite_real(ymin) && finite_real(ymax)) {
        value = num_gt(value, ymin) ? value : ymin;
        value = num_lt(value, ymax) ? value : ymax;
    }
    /* Keep the returned temporary in the caller's numerical scope. */
    return num_clone(value);
}

/* A line plot needs a resolved edge; isolated finite samples must not produce a successful empty chart. */
static int sample_resolution_error(const sampler_t *samples)
{
    bool finite = false, previous = false;
    for (size_t i = 0; i < sampler_count(samples); ++i) {
        const sampler_point_t *point = sampler_point(samples, i);
        if (previous && point->valid && !point->break_before)
            return 0;
        finite |= point->valid;
        previous = point->valid;
    }
    return finite ? E2BIG : ENODATA;
}

static bool probes_agree(const sampler_t *low, const sampler_t *high, number_t ymin, number_t ymax,
                         double *absolute_tolerance)
{
    NUM_SCOPE(numbers);
    number_t minimum = NUM_NAN, maximum = NUM_NAN;
    /* Seventeen ordered probes: bounded traversal, not a key lookup. */
    for (size_t i = 0; i < sampler_count(high); ++i) {
        const sampler_point_t *point = sampler_point(high, i);
        if (!point->valid)
            continue;
        number_t value = visible_value(point->y, ymin, ymax);
        minimum = num_is_nan(minimum) ? value : lesser(minimum, value);
        maximum = num_is_nan(maximum) ? value : greater(maximum, value);
    }
    number_t scale = num_sub(maximum, minimum);
    /* Chord errors are visual distances: local relative error alone demands unbounded
     * refinement around a zero, even when the missing arc is far smaller than a pixel.
     * Keep the floor at one hundred-thousandth of the observed visible height; the
     * tangent, curvature and domain tests still reject unresolved poles and jumps. */
    double floor = num_to_double(num_mul(scale, num_create_from_frac(1, 100000)));
    if (isfinite(floor) && floor > *absolute_tolerance)
        *absolute_tolerance = floor;
    if (num_is_zero(scale))
        scale = num_abs(maximum);
    number_t tolerance = num_mul(scale, num_create_from_frac(1, 10000000));
    for (size_t i = 0; i < sampler_count(high); ++i) {
        const sampler_point_t *a = sampler_point(low, i), *b = sampler_point(high, i);
        if (a->valid != b->valid)
            return false;
        if (!a->valid)
            continue;
        number_t delta = num_abs(num_sub(visible_value(a->y, ymin, ymax), visible_value(b->y, ymin, ymax)));
        if (!num_le(delta, tolerance))
            return false;
    }
    return true;
}

static sampler_t *sample_quality(const char *source, const char *variable, number_t lower, number_t upper,
                                  number_t ymin, number_t ymax, size_t *precision_bits, plot_sampling_mode_t mode)
{
    size_t saved_precision = num_get_default_prec_bits();
    size_t bits = lab_worker_plot_range_precision(lower, upper);
    size_t vertical = finite_real(ymin) && finite_real(ymax) ? lab_worker_plot_range_precision(ymin, ymax) : 53;
    size_t range_check = lab_worker_plot_check_precision(lower, upper);
    if (vertical > bits)
        bits = vertical;
    sampler_t *result = NULL;
    if (!bits || bits > plot_precision_limit / 2) {
        errno = ERANGE;
        return NULL;
    }
    /* Offset validation points from the dyadic sampling grid, avoiding its common pole locations. */
    size_t bound_bits = num_get_effective_prec_bits(lower);
    if (bound_bits < num_get_effective_prec_bits(upper))
        bound_bits = num_get_effective_prec_bits(upper);
    if (bound_bits < bits + 64)
        bound_bits = bits + 64;
    num_set_default_prec_bits(bound_bits);
    number_t span = num_sub(upper, lower), divisor = num_create_from_long(34);
    number_t inset = num_div(span, divisor);
    number_t probe_lower = num_add(lower, inset), probe_upper = num_sub(upper, inset);
    num_destroy(&divisor);
    num_destroy(&span);
    num_destroy(&inset);
    for (;;) {
        size_t reference_bits = bits * 2;
        if (reference_bits < 128)
            reference_bits = 128;
        if (reference_bits < range_check)
            reference_bits = range_check;
        /* Use a few worksheet-precision checks, never that precision for every ordinary sample. */
        size_t check_bits = saved_precision < 4096 ? saved_precision : 4096;
        if (reference_bits < check_bits)
            reference_bits = check_bits;
        double absolute_tolerance = 1e-5;
        sampler_t *low = sample_at(source, variable, probe_lower, probe_upper, bits, PLOT_CHECK, absolute_tolerance);
        sampler_t *high = low ? sample_at(source, variable, probe_lower, probe_upper, reference_bits, PLOT_CHECK,
                                          absolute_tolerance) : NULL;
        bool agree = low && high && probes_agree(low, high, ymin, ymax, &absolute_tolerance);
        bool failed = !low || !high;
        sampler_free(high);
        sampler_free(low);
        if (failed)
            break;
        if (agree) {
            result = sample_at(source, variable, lower, upper, bits, mode, absolute_tolerance);
            int error = result && mode != PLOT_FRAME ? sample_resolution_error(result) : 0;
            if (error) {
                sampler_free(result);
                result = NULL;
                errno = error;
            }
            if (result)
                *precision_bits = bits;
            break;
        }
        if (bits >= plot_precision_limit / 2) {
            errno = ERANGE;
            break;
        }
        bits = bits * 2 > plot_precision_limit / 2 ? plot_precision_limit / 2 : bits * 2;
    }
    int saved_error = errno;
    num_destroy(&probe_upper);
    num_destroy(&probe_lower);
    num_set_default_prec_bits(saved_precision);
    errno = saved_error;
    return result;
}

/* Final curves and equation features retain their full adaptive sampling budget. */
sampler_t *lab_worker_plot_samples(const char *source, const char *variable, number_t lower, number_t upper,
                                  number_t ymin, number_t ymax, size_t *precision_bits)
{
    return lab_worker_plot_samples_quality(source, variable, lower, upper, ymin, ymax, precision_bits, false);
}

/* Preview and final drawing share the unchanged precision checks and distinct callback budgets. */
sampler_t *lab_worker_plot_samples_quality(const char *source, const char *variable, number_t lower, number_t upper,
                                          number_t ymin, number_t ymax, size_t *precision_bits, bool preview)
{
    return sample_quality(source, variable, lower, upper, ymin, ymax, precision_bits,
                          preview ? PLOT_PREVIEW : PLOT_FULL);
}

/* Framing uses equally distributed evidence without spending a complete final drawing pass. */
sampler_t *lab_worker_plot_frame_samples(const char *source, const char *variable, number_t lower, number_t upper,
                                        size_t *precision_bits)
{
    return sample_quality(source, variable, lower, upper, NUM_NAN, NUM_NAN, precision_bits, PLOT_FRAME);
}
