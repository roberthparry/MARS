/**
 * @file sampler_adaptive.c
 * @brief Global error-priority refinement with ordered, precision-preserving samples.
 *
 * Seeds every initial interval before selecting the largest normalised chord/tangent/curvature discrepancy.
 * Pending records borrow stable point indices; linked indices preserve parameter order across reallocations.
 * Completion reorders owned records in place. Limits, gaps and stationary-point heuristics retain their meaning;
 * sampled errors are drawing heuristics, not certified bounds or proofs of continuity.
 */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "number-t.h"
#include "priority_queue-t.h"
#define MARS_SHARED_COMPUTATION_INTERNAL_ACCESS
#include "computation_internal.h"
#define MARS_SAMPLER_INTERNAL_ACCESS
#include "sampler_internal.h"

typedef struct {
    size_t left, middle, right;
    unsigned depth;
    number_t error;
} sample_segment_t;

typedef struct {
    sampler_t *sampler;
    size_t *next;
    size_t capacity;
    priority_queue_t *pending;
} refinement_t;

static number_t midpoint(number_t a, number_t b)
{
    number_t half_a = num_mul(a, NUM_HALF), half_b = num_mul(b, NUM_HALF);
    number_t value = num_add(half_a, half_b);
    num_destroy(&half_b);
    num_destroy(&half_a);
    return value;
}

static bool finite_real(number_t value)
{
    return num_is_real(value) && num_is_finite(value);
}

static number_t coordinate_tolerance(const sampler_t *sampler, number_t a, number_t m, number_t b)
{
    NUM_SCOPE(numbers);
    number_t aa = num_abs(a), ab = num_abs(b), am = num_abs(m);
    number_t scale = num_gt(aa, ab) ? aa : ab;
    if (num_gt(am, scale))
        scale = am;
    return num_scope_detach(num_add(sampler->absolute, num_mul(sampler->relative, scale)));
}

static number_t coordinate_error(const sampler_t *sampler, number_t a, number_t m, number_t b,
                                 number_t da, number_t dm, number_t db, number_t dda, number_t ddm, number_t ddb,
                                 number_t width, number_t fraction, bool *flat)
{
    NUM_SCOPE(numbers);
    number_t change = num_sub(b, a), centre = num_add(a, num_mul(fraction, change));
    number_t tolerance = coordinate_tolerance(sampler, a, m, b);
    if (!num_is_finite(tolerance)) {
        num_destroy(&tolerance);
        *flat = false;
        return num_scope_detach(num_clone(NUM_INF));
    }
    number_t deviation = num_abs(num_sub(m, centre));
    if (!num_is_finite(deviation)) {
        deviation = NUM_INF;
    }
    bool resolved = num_le(deviation, tolerance);
    const number_t slopes[] = {da, dm, db}, curvatures[] = {dda, ddm, ddb};
    number_t slope = NUM_ZERO, curvature = NUM_ZERO, squared_width = NUM_NAN;
    for (size_t i = 0; i < 3; ++i) {
        if (finite_real(slopes[i])) {
            number_t mismatch = num_abs(num_sub(num_mul(slopes[i], width), change));
            if (!num_is_finite(mismatch)) {
                mismatch = NUM_INF;
            }
            if (num_gt(mismatch, slope))
                slope = mismatch;
        }
        if (finite_real(curvatures[i])) {
            if (num_is_nan(squared_width))
                squared_width = num_mul(width, width);
            number_t magnitude = num_abs(num_mul(curvatures[i], squared_width));
            if (!num_is_finite(magnitude)) {
                magnitude = NUM_INF;
            }
            if (num_gt(magnitude, curvature))
                curvature = magnitude;
        }
    }
    if (!num_is_zero(slope) && !num_le(slope, num_mul(num_create_from_long(4), tolerance)))
        resolved = false;
    if (!num_is_zero(curvature) && !num_le(curvature, num_mul(num_create_from_long(8), tolerance)))
        resolved = false;
    /* A resolved coordinate cannot outrank the other coordinate or an unresolved stationary bracket. */
    if (resolved) {
        num_destroy(&tolerance);
        return num_scope_detach(num_clone(NUM_ZERO));
    }
    *flat = false;
    number_t scaled_slope = num_is_zero(slope) ? NUM_ZERO : num_mul(slope, NUM_QUARTER);
    number_t scaled_curvature = num_is_zero(curvature) ? NUM_ZERO : num_mul(curvature, NUM_ONE_EIGHTH);
    if (num_gt(scaled_slope, deviation))
        deviation = scaled_slope;
    if (num_gt(scaled_curvature, deviation))
        deviation = scaled_curvature;
    number_t error = num_is_zero(deviation) ? num_clone(NUM_ZERO) :
        num_is_zero(tolerance) || !num_is_finite(deviation) ? num_clone(NUM_INF) : num_div(deviation, tolerance);
    num_destroy(&tolerance);
    if (!num_is_real(error) || num_is_nan(error)) {
        *flat = false;
        return num_scope_detach(num_clone(NUM_INF));
    }
    return num_scope_detach(error);
}

static bool brackets_stationary(const sampler_point_t *left, const sampler_point_t *right)
{
    return left->valid && right->valid && finite_real(left->dy) && finite_real(right->dy) &&
        ((num_lt(left->dy, NUM_ZERO) && num_gt(right->dy, NUM_ZERO)) ||
         (num_gt(left->dy, NUM_ZERO) && num_lt(right->dy, NUM_ZERO)));
}

static bool near_stationary(const sampler_t *sampler, const sampler_point_t *left,
                            const sampler_point_t *middle, const sampler_point_t *right, number_t width)
{
    NUM_SCOPE(numbers);
    if (!brackets_stationary(left, right) || !middle->valid || !finite_real(middle->dy))
        return false;
    number_t tolerance = coordinate_tolerance(sampler, left->y, middle->y, right->y);
    bool near = num_le(num_abs(num_mul(middle->dy, width)), tolerance);
    num_destroy(&tolerance);
    return near;
}

static void segment_clear(void *value, void *context)
{
    (void)context;
    sample_segment_t *segment = value;
    num_destroy(&segment->error);
}

static int segment_priority(const void *left, const void *right, void *context)
{
    const sample_segment_t *a = left, *b = right;
    const refinement_t *state = context;
    int order = num_cmp(a->error, b->error);
    return order ? order : num_cmp(state->sampler->points[b->left].parameter,
                                   state->sampler->points[a->left].parameter);
}

static bool store_point(refinement_t *state, const sampler_point_t *point, size_t *index)
{
    sampler_t *sampler = state->sampler;
    if (sampler->count == state->capacity) {
        size_t limit = sampler->options.max_evaluations;
        size_t capacity = state->capacity > limit / 2 ? limit : state->capacity * 2;
        if (capacity <= state->capacity || capacity > SIZE_MAX / sizeof(*state->next)) {
            errno = EOVERFLOW;
            return false;
        }
        size_t *next = realloc(state->next, capacity * sizeof(*next));
        if (!next)
            return false;
        state->next = next;
        state->capacity = capacity;
    }
    *index = sampler->count;
    if (!sampler_append(sampler, point, false))
        return false;
    state->next[*index] = SIZE_MAX;
    return true;
}

static void finish_segment(sampler_t *sampler, size_t left, size_t middle, size_t right, bool flat)
{
    sampler_point_t *points = sampler->points;
    points[middle].break_before = !flat || !points[left].valid || !points[middle].valid;
    points[right].break_before = !flat || !points[middle].valid || !points[right].valid;
}

static bool classify_segment(refinement_t *state, size_t left, size_t middle, size_t right,
                              unsigned depth, number_t width)
{
    sampler_t *sampler = state->sampler;
    const sampler_point_t *l = &sampler->points[left], *m = &sampler->points[middle], *r = &sampler->points[right];
    bool empty = !l->valid && !m->valid && !r->valid;
    bool flat = l->valid && m->valid && r->valid;
    number_t error = NUM_INF;
    if (flat) {
        number_t offset = num_sub(m->parameter, l->parameter), fraction = num_div(offset, width);
        num_destroy(&offset);
        number_t x_error = coordinate_error(sampler, l->x, m->x, r->x, l->dx, m->dx, r->dx,
                                             l->ddx, m->ddx, r->ddx, width, fraction, &flat);
        number_t y_error = coordinate_error(sampler, l->y, m->y, r->y, l->dy, m->dy, r->dy,
                                             l->ddy, m->ddy, r->ddy, width, fraction, &flat);
        num_destroy(&fraction);
        bool x_worse = num_gt(x_error, y_error);
        error = x_worse ? x_error : y_error;
        num_destroy(x_worse ? &y_error : &x_error);
        if (brackets_stationary(l, r) && !m->stationary) {
            flat = false;
            if (num_lt(error, NUM_TWO)) {
                num_destroy(&error);
                error = num_clone(NUM_TWO);
            }
        }
    }
    if (flat || empty || depth == sampler->options.max_depth) {
        finish_segment(sampler, left, middle, right, flat);
        num_destroy(&error);
        return true;
    }
    sample_segment_t segment = {left, middle, right, depth, num_scope_detach(error)};
    if (!pq_push(state->pending, &segment)) {
        num_destroy(&segment.error);
        return false;
    }
    return true;
}

static bool assess_segment(refinement_t *state, size_t left, size_t right, unsigned depth)
{
    sampler_t *sampler = state->sampler;
    if (!computation_poll_current())
        return false;
    number_t a = sampler->points[left].parameter, b = sampler->points[right].parameter;
    number_t parameter = midpoint(a, b), width = num_sub(b, a);
    bool ok = true;
    if (!num_gt(parameter, a) || !num_lt(parameter, b)) {
        sampler->points[right].break_before = true;
    } else {
        /* Callback-owned expression caches must outlive this individual probe. */
        sampler_point_t point;
        ok = sampler_evaluate(sampler, parameter, &point);
        if (ok)
            point.stationary = near_stationary(sampler, &sampler->points[left], &point, &sampler->points[right], width);
        size_t middle = 0;
        if (ok)
            ok = store_point(state, &point, &middle);
        sampler_point_clear(&point);
        if (ok) {
            state->next[left] = middle;
            state->next[middle] = right;
            ok = classify_segment(state, left, middle, right, depth, width);
        }
    }
    num_destroy(&parameter);
    num_destroy(&width);
    return ok;
}

static bool order_points(refinement_t *state)
{
    sampler_t *sampler = state->sampler;
    size_t at = 0;
    /* Turn next links into each original record's destination position without another point array. */
    for (size_t position = 0; position < sampler->count; ++position) {
        if ((position & 63u) == 0 && !computation_poll_current())
            return false;
        if (at >= sampler->count) {
            errno = EINVAL;
            return false;
        }
        size_t next = state->next[at];
        state->next[at] = position;
        at = next;
    }
    if (at != SIZE_MAX) {
        errno = EINVAL;
        return false;
    }
    size_t swaps = 0;
    for (size_t i = 0; i < sampler->count; ++i) {
        while (state->next[i] != i) {
            if ((swaps++ & 63u) == 0 && !computation_poll_current())
                return false;
            size_t destination = state->next[i];
            sampler_point_t temporary = sampler->points[destination];
            sampler->points[destination] = sampler->points[i];
            sampler->points[i] = temporary;
            state->next[i] = state->next[destination];
            state->next[destination] = destination;
        }
    }
    sampler->points[0].break_before = true;
    return true;
}

/* Refine all initial intervals globally, then retain the dataset in parameter order. */
bool sampler_refine(sampler_t *sampler)
{
    refinement_t state = {.sampler = sampler, .capacity = sampler->capacity};
    state.next = malloc(state.capacity * sizeof(*state.next));
    state.pending = pq_new(sizeof(sample_segment_t), segment_priority, segment_clear, &state);
    bool ok = state.next && state.pending && pq_reserve(state.pending, sampler->options.intervals);
    size_t initial = sampler->count;
    for (size_t i = 0; ok && i < initial; ++i)
        state.next[i] = i + 1 < initial ? i + 1 : SIZE_MAX;
    for (size_t i = 1; ok && i < initial; ++i)
        ok = assess_segment(&state, i - 1, i, 0);
    while (ok && pq_size(state.pending)) {
        sample_segment_t segment;
        ok = computation_poll_current() && pq_pop(state.pending, &segment);
        if (!ok)
            break;
        ok = assess_segment(&state, segment.left, segment.middle, segment.depth + 1) &&
             assess_segment(&state, segment.middle, segment.right, segment.depth + 1);
        num_destroy(&segment.error);
    }
    if (ok)
        ok = order_points(&state);
    int saved = errno;
    pq_free(state.pending);
    free(state.next);
    errno = saved;
    return ok;
}
