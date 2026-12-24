/**
 * @file number2_geometry.c
 * @brief Public Euclidean norms over exact, finite and two-real-component complex values.
 *
 * Complex operands contribute their independent real and imaginary coordinates. Exact Pythagorean
 * answers retain exact storage; dyadic coordinates share the correctly rounded native norm kernel.
 * Mixed rational sources retain exact fallback values, and named constants regenerate during refinement.
 * All result owners honour the ordinary temporary scope and no input owner is consumed.
 */
#include <errno.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

typedef struct {
    numr_t coordinates[4];
    size_t count;
    size_t precision;
    bool captured;
    bool named;
    bool fallback;
    bool exact;
} norm_request_t;

/* Ordinary finite pairs need one native result owner, without collective conversion or escape copies. */
static number2_t captured_pair(const numf_t *left, const numf_t *right)
{
    size_t a = numf_precision(left), b = numf_precision(right);
    const numf_t *coordinates[] = {left, right};
    return num2_float_publish(numf_norm(coordinates, 2, a > b ? a : b));
}

/* Every rational and captured dyadic source stays exact through the complete sum of squares. */
static number2_t exact_public_norm(const norm_request_t *request)
{
    number2_t sum = num2_clone(NUM2_ZERO);
    for (size_t i = 0; num2_is_valid(sum) && i < request->count; ++i) {
        numr_t copy = numr_clone(request->coordinates + i);
        number2_t value = numr_kind(&copy) ? num2_real_export(&copy) : (number2_t){0};
        number2_t numerator = {0}, denominator = {0}, exact = {0};
        if (num2_is_valid(value) && num2_get_fraction_parts(value, &numerator, &denominator))
            exact = num2_div(numerator, denominator);
        number2_t square = num2_is_valid(exact) ? num2_sqr(exact) : (number2_t){0};
        number2_t next = num2_is_valid(square) ? num2_add(sum, square) : (number2_t){0};
        num2_destroy(&sum);
        num2_destroy(&value);
        num2_destroy(&numerator);
        num2_destroy(&denominator);
        num2_destroy(&exact);
        num2_destroy(&square);
        sum = next;
    }
    numr_t source = num2_is_valid(sum) ? num2_real_borrow(sum) : (numr_t){0};
    numr_t root = numr_kind(&source) ? numr_sqrt(&source, request->precision) : (numr_t){0};
    number2_t result = {0};
    if (numr_kind(&root)) {
        if (request->exact)
            result = num2_real_export(&root);
        else {
            result = num2_float_publish(numr_float_copy(&root, request->precision));
            numr_destroy(&root);
        }
    }
    num2_destroy(&sum);
    return result;
}

/* Relative input enclosures propagate through the positive homogeneous norm without cancellation.
 * Captured dyadics need no input enclosure. Named/exact sources are re-read at every working budget. */
static void *norm_workspace(void *context)
{
    norm_request_t *request = context;
    size_t extra = request->captured ? 0 : 32;
    for (;;) {
        if (extra > SIZE_MAX - request->precision || !num2_precision_valid(request->precision + extra)) {
            errno = EOVERFLOW;
            return NULL;
        }
        size_t working = request->precision + extra;
        numf_t *owned[4] = {0};
        const numf_t *values[4];
        bool valid = true;
        for (size_t i = 0; valid && i < request->count; ++i) {
            values[i] = numr_float_operand(request->coordinates + i, working, owned + i);
            valid = values[i] != NULL;
        }
        numf_t *centre = valid ? numf_norm(values, request->count, working) : NULL, *result = NULL;
        for (size_t i = 0; i < request->count; ++i)
            numf_free(owned[i]);
        if (!centre)
            return NULL;
        int status = 1;
        if (request->captured)
            result = centre;
        else {
            numf_view_t view;
            if (!numf_borrow(centre, &view))
                status = -1;
            else if (!view.count)
                result = numf_from_words(NULL, 0, 0, false, request->precision);
            else
                status = numf_round_relative(centre, 4, request->precision, &result);
            numf_free(centre);
        }
        if (status < 0)
            return NULL;
        if (status) {
            if (result && !numf_escape(&result)) {
                numf_free(result);
                return NULL;
            }
            return result;
        }
        if (!request->named) {
            request->fallback = true;
            return NULL;
        }
        if (extra > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return NULL;
        }
        extra *= 2;
    }
}

/* Hypot is a real norm, including for complex operands; it never computes sqrt(x*x+y*y) there. */
number2_t num2_hypot(const number2_t left, const number2_t right)
{
    const number2_backend_t *a = num2_backend_of(&left), *b = num2_backend_of(&right);
    if (!a || !b) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (a->kind == NUMBER2_FLOAT && b->kind == NUMBER2_FLOAT &&
        !numf_is_named(num2_payload(&left)) && !numf_is_named(num2_payload(&right)))
        return captured_pair(num2_payload(&left), num2_payload(&right));
    if (a->kind == NUMBER2_COMPLEX && b->kind != NUMBER2_FLOAT && b->kind != NUMBER2_COMPLEX &&
        num2_is_zero(right)) {
        const numc_t *value = num2_payload(&left);
        const numr_t *r = numc_component(value, NUMC_REAL), *i = numc_component(value, NUMC_IMAGINARY);
        if (numr_kind(r) == NUMR_FLOAT && numr_kind(i) == NUMR_FLOAT && !numr_is_named(r) && !numr_is_named(i)) {
            numf_t *unused = NULL;
            const numf_t *real = numr_float_operand(r, 1, &unused);
            const numf_t *imaginary = numr_float_operand(i, 1, &unused);
            return captured_pair(real, imaginary);
        }
    }
    number2_t sources[2] = {left, right};
    norm_request_t request = {.captured = true};
    bool exact = true;
    for (size_t i = 0; i < 2; ++i) {
        const number2_backend_t *backend = num2_backend_of(sources + i);
        if (!backend) {
            errno = EINVAL;
            return (number2_t){0};
        }
        if (backend->kind != NUMBER2_COMPLEX && backend->kind != NUMBER2_FLOAT && num2_is_zero(sources[i]))
            continue;
        size_t precision = num2_get_effective_prec_bits(sources[i]);
        if (precision > request.precision)
            request.precision = precision;
        if (backend->kind == NUMBER2_COMPLEX) {
            const numc_t *value = num2_payload(sources + i);
            request.coordinates[request.count++] = *numc_component(value, NUMC_REAL);
            request.coordinates[request.count++] = *numc_component(value, NUMC_IMAGINARY);
        } else
            request.coordinates[request.count++] = num2_real_borrow(sources[i]);
    }
    for (size_t i = 0; i < request.count; ++i) {
        bool floating = numr_kind(request.coordinates + i) == NUMR_FLOAT;
        bool named = numr_is_named(request.coordinates + i);
        exact &= !floating;
        bool zero = !floating && !numr_sign(request.coordinates + i);
        request.captured &= !named && (floating || zero);
        request.named |= named;
    }
    if (!request.count)
        return num2_clone(NUM2_ZERO);
    request.exact = exact;
    if (exact)
        return exact_public_norm(&request);
    numf_t *value = numf_workspace_run(norm_workspace, &request);
    return request.fallback ? exact_public_norm(&request) : num2_float_publish(value);
}
