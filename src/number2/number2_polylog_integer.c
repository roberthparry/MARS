/**
 * @file number2_polylog_integer.c
 * @brief Original-source integer polylogarithm and Legendre chi representation dispatch.
 *
 * Exact order-zero identities retain integer/rational values. Existing cancellation-safe order-one
 * and dilogarithm controllers handle their respective orders. Higher orders share native finite-pair
 * work, original offsets from one, explicit Cartesian cut banks and final enclosed component rounding.
 * Order selectors never promote the argument's precision. No numerical reference enters this module.
 */
#include <errno.h>
#include <limits.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_POLYLOG_INTERNAL_ACCESS
#include "number2_polylog_internal.h"

typedef struct {
    unsigned order;
    bool chi, cartesian, real_output;
    size_t precision;
    number2_t sources[2];
} request_t;

typedef struct {
    numr_t scalar, zero;
    const numr_t *parts[2];
} original_t;

static void original(number2_t source, original_t *view)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&source);
        view->parts[0] = numc_component(value, NUMC_REAL);
        view->parts[1] = numc_component(value, NUMC_IMAGINARY);
    } else {
        view->scalar = num2_real_borrow(source);
        view->zero = num2_real_borrow(NUM2_ZERO);
        view->parts[0] = &view->scalar;
        view->parts[1] = &view->zero;
    }
}

static bool capture(const original_t *source, bool implicit, size_t working, numf_t *parts[2], numf_t *offset[2])
{
    numr_t one = num2_real_borrow(NUM2_ONE);
    numr_t difference = numr_binary(source->parts[0], &one, NUMR_SUBTRACT, working + 64);
    if (numr_kind(&difference) == NUMR_INVALID) return false;
    const numr_t *inputs[3] = {source->parts[0], source->parts[1], &difference};
    numf_t *owned[3] = {0};
    const numf_t *values[3] = {0};
    for (unsigned c = 0; c < 3; ++c) {
        values[c] = numr_float_operand(inputs[c], working + 32, owned + c);
        if (!values[c]) break;
    }
    parts[0] = values[2] ? numf_with_precision(values[0], working + 32) : NULL;
    parts[1] = parts[0] ? numf_with_precision(values[1], working + 32) : NULL;
    if (parts[1] && implicit) parts[1] = numf_scaled_take(parts[1], 0, true);
    offset[0] = parts[1] ? numf_with_precision(values[2], working + 32) : NULL;
    offset[1] = offset[0] ? numf_with_precision(parts[1], working + 32) : NULL;
    numf_clear(owned, 3); numr_destroy(&difference);
    return offset[1] != NULL;
}

static void *evaluate(void *context)
{
    const request_t *request = context;
    original_t originals[2] = {0};
    original(request->sources[0], originals);
    if (request->chi) original(request->sources[1], originals + 1);
    size_t working = request->precision + 128;
    while (working <= 15936) {
        numf_t *source[2] = {0}, *offset[2] = {0}, *value[2] = {0}, *other[2] = {0}, *rounded[2] = {0};
        __int128 error = 0, second_error = 0;
        int status = -1;
        void *result = NULL;
        if (!capture(originals, !request->cartesian, working, source, offset)) goto done;
        const numf_t *z[2] = {source[0], source[1]}, *d[2] = {offset[0], offset[1]};
        int disk = request->chi ? numc_polylog_disk_work(request->order, z, true, working, value, &error) : 0;
        if (disk < 0) goto done;
        if (!disk && !numc_polylog_integer_work(request->order, z, d, working, value, &error)) goto done;
        if (request->chi && !disk) {
            numf_clear(source, 2); numf_clear(offset, 2);
            if (!capture(originals + 1, !request->cartesian, working, source, offset)) goto done;
            const numf_t *minus[2] = {source[0], source[1]}, *minus_offset[2] = {offset[0], offset[1]};
            if (!numc_polylog_integer_work(request->order, minus, minus_offset, working, other, &second_error)) goto done;
            for (unsigned c = 0; c < 2; ++c) {
                if (!numf_replace(value + c, numf_binary(value[c], other[c], NUMF_SUBTRACT, working))) goto done;
                value[c] = numf_scaled_take(value[c], -1, false);
            }
            if (second_error > error) error = second_error;
            error += 4;
        }
        status = 1;
        for (unsigned c = 0; c < (request->real_output ? 1u : 2u) && status > 0; ++c) {
            if (num2_is_zero(request->sources[0])) {
                rounded[c] = numf_with_precision(source[c], request->precision);
                status = rounded[c] ? 1 : -1;
            } else if (!c && request->chi && numr_is_zero(originals[0].parts[0])) {
                /* The odd-power function maps the imaginary axis onto itself; its transverse
                 * derivative is positive for every admitted order, retaining the original zero side. */
                rounded[c] = numf_scaled_take(numf_small(0, request->precision), 0,
                                               numr_signbit(originals[0].parts[0]));
                status = rounded[c] ? 1 : -1;
            } else if (c && num2_is_real(request->sources[0]) &&
                !num2_gt(request->sources[0], NUM2_ONE) &&
                (!request->chi || !num2_lt(request->sources[0], NUM2_NEG_ONE))) {
                rounded[c] = numf_scaled_take(numf_small(0, request->precision), 0,
                                               numr_signbit(originals[0].parts[1]));
                status = rounded[c] ? 1 : -1;
            } else status = numf_round_absolute(value[c], error + 4, request->precision, rounded + c);
        }
        if (status > 0) {
            if (request->real_output) {
                if (numf_escape(rounded)) { result = rounded[0]; rounded[0] = NULL; }
                else status = -1;
            } else {
                result = numc_capture_floats(rounded[0], rounded[1]);
                if (!result) status = -1;
            }
        }
 done:
        numf_clear(source, 2); numf_clear(offset, 2); numf_clear(value, 2); numf_clear(other, 2); numf_clear(rounded, 2);
        if (status > 0) return result;
        if (status < 0) return NULL;
        working += working < 512 ? 64 : working / 2;
    }
    errno = ERANGE; return NULL;
}

static number2_t zero_order(number2_t source, bool chi)
{
    number2_t power = chi ? num2_sqr(source) : num2_clone(source);
    number2_t denominator = num2_is_valid(power) ? num2_sub(NUM2_ONE, power) : (number2_t){0};
    number2_t result = num2_is_valid(denominator) ? num2_div(source, denominator) : (number2_t){0};
    num2_destroy(&power); num2_destroy(&denominator);
    return result;
}

/* Chi of order two composes original-source dilogarithms outside its direct contracting disk. */
static number2_t chi_dilog_work(const void *context, size_t precision)
{
    const request_t *request = context;
    number2_t values[2] = {0}, difference = {0}, result = {0};
    for (unsigned k = 0; k < 2; ++k) {
        values[k] = num2_dilog_precision(request->sources[k], precision);
        if (!num2_is_valid(values[k])) goto done;
    }
    difference = num2_sub(values[0], values[1]);
    result = num2_is_valid(difference) ? num2_div(difference, NUM2_TWO) : (number2_t){0};
 done:
    num2_destroy(values); num2_destroy(values + 1); num2_destroy(&difference);
    return result;
}

static bool contracting(number2_t source)
{
    original_t view = {0};
    original(source, &view);
    bool result = true;
    for (unsigned c = 0; result && c < 2; ++c) {
        numf_t *owned = NULL;
        const numf_t *part = numr_float_operand(view.parts[c], 64, &owned);
        result = part && numf_top(part) <= -1;
        numf_free(owned);
    }
    return result;
}

static number2_t apply(number2_t order, number2_t source, bool chi, size_t precision)
{
    int index;
    if (!num2_backend_of(&source) || !num2_int_argument(order, &index)) {
        if (!num2_is_valid(source)) errno = EINVAL;
        return (number2_t){0};
    }
    if (index < 0) { errno = EDOM; return (number2_t){0}; }
    if (!index) return zero_order(source, chi);
    if (chi && index == 1) {
        number2_t result = num2_atanh(source);
        /* Scalar chi uses the lower bank of each polylogarithm separately. Cartesian atanh
         * already retains its explicit zero side; positive implicit scalar cut values need conjugation. */
        if (num2_backend_of(&source)->kind != NUMBER2_COMPLEX && num2_is_valid(result) && !num2_is_real(result) &&
            num2_gt(source, NUM2_ONE)) {
            number2_t conjugate = num2_conj(result);
            num2_destroy(&result); result = conjugate;
        }
        return result;
    }
    if (!chi && index == 1) {
        if (precision == num2_get_effective_prec_bits(source)) return num2_polylog1(source);
        number2_t negative = num2_neg(source);
        number2_t logarithm = num2_is_valid(negative) ?
            num2_unary_math_work(negative, NUMF_LOG1P, precision) : (number2_t){0};
        number2_t result = num2_is_valid(logarithm) ? num2_neg(logarithm) : (number2_t){0};
        num2_destroy(&negative); num2_destroy(&logarithm);
        return result;
    }
    if (!chi && index == 2) return num2_dilog_precision(source, precision);
    const number2_backend_t *backend = num2_backend_of(&source);
    if (index >= 3 && backend->kind != NUMBER2_COMPLEX) {
        if (num2_is_zero(source)) {
            numr_t real = num2_real_borrow(source);
            return num2_float_publish(numr_float_copy(&real, precision));
        }
        /* For |x|<1 and n>=3, the full or odd-series remainder is below4*|x|^2*2^-n.
         * At n>=p+8 it lies strictly inside a p-bit stored dyadic's rounding cell, including
         * its smaller spacing on a binade boundary. Preserve the floating result's metadata. */
        if (backend->kind == NUMBER2_FLOAT && !numf_is_named(num2_payload(&source)) &&
            (__int128)index >= (__int128)precision + 8 && numf_top(num2_payload(&source)) <= 0)
            return num2_clone(source);
    }
    request_t request = {.order = (unsigned)index, .chi = chi,
                         .cartesian = num2_backend_of(&source)->kind == NUMBER2_COMPLEX,
                         .precision = precision, .sources = {source}};
    if (chi) {
        request.sources[1] = num2_neg(source);
        if (!num2_is_valid(request.sources[1])) return (number2_t){0};
    }
    number2_t result = {0};
    if (chi && index == 2 && !contracting(source)) result = num2_refine_math(&request, precision, chi_dilog_work);
    else if (index > 4096 || precision > 8192) errno = ERANGE;
    else {
        request.real_output = !request.cartesian && !num2_gt(source, NUM2_ONE) &&
                              (!chi || !num2_lt(source, NUM2_NEG_ONE));
        void *value = numf_workspace_run(evaluate, &request);
        result = request.real_output ? num2_float_publish(value) : num2_complex_publish(value);
    }
    if (chi) num2_destroy(request.sources + 1);
    return result;
}

/* Preserve argument precision and exact low-order identities while selecting native integer work. */
number2_t num2_polylog(const number2_t order, const number2_t source)
{
    return apply(order, source, false, num2_get_effective_prec_bits(source));
}

/* Composing families retain original source offsets while selecting their own guarded result budget. */
number2_t num2_polylog_precision(unsigned order, number2_t source, size_t precision)
{
    if (order > 4096 || !num2_precision_valid(precision)) { errno = EINVAL; return (number2_t){0}; }
    number2_t selector = num2_create_from_long((long)order);
    number2_t result = num2_is_valid(selector) ? apply(selector, source, false, precision) : (number2_t){0};
    num2_destroy(&selector);
    return result;
}

/* Retain exact order zero and share original-source continuation for the odd-power polylogarithm. */
number2_t num2_legendre_chi(const number2_t order, const number2_t source)
{
    return apply(order, source, true, num2_get_effective_prec_bits(source));
}
