/**
 * @file number2_hurwitz.c
 * @brief Original-source dispatch for Hurwitz zeta and its analytic exponent derivative.
 *
 * Positive real shifts reuse the native zeta Euler--Maclaurin family, including its coupled derivative
 * and Bernoulli caches. Integer exponents use the normalised reciprocal-power kernel when only the value
 * is required. Original exponent distances from one are captured before finite conversion. Successive
 * guarded expansions must agree; this experimental policy is not universal correct-rounding certification.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_ZETA_INTERNAL_ACCESS
#include "number2_zeta_internal.h"

typedef struct {
    numr_t scalar, zero;
    const numr_t *parts[2];
} original_t;

typedef struct {
    number2_t exponent, shift;
    size_t precision;
    bool derivative, cartesian;
    unsigned integral;
} request_t;

static void original(number2_t source, original_t *view)
{
    if (num2_backend_of(&source)->kind == NUMBER2_COMPLEX) {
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

static bool capture(const original_t *exponent, const numr_t *shift, size_t working, numf_t *values[5])
{
    numr_t one = num2_real_borrow(NUM2_ONE);
    numr_t offset = numr_binary(exponent->parts[0], &one, NUMR_SUBTRACT, working + 64);
    if (numr_kind(&offset) == NUMR_INVALID) return false;
    const numr_t *sources[] = {exponent->parts[0], exponent->parts[1], &offset, exponent->parts[1], shift};
    bool ok = true;
    for (unsigned c = 0; ok && c < 5; ++c) {
        values[c] = numr_float_copy(sources[c], working + 32);
        ok = values[c] != NULL;
    }
    numr_destroy(&offset);
    return ok;
}

static bool expansion(const request_t *request, const original_t *exponent, const numr_t *shift,
                       size_t working, numf_t *result[2])
{
    numf_t *input[5] = {0}, *value[2] = {0}, *slope[2] = {0};
    bool ok = capture(exponent, shift, working, input);
    if (ok) {
        const numf_t *source[] = {input[0], input[1]}, *offset[] = {input[2], input[3]};
        ok = numc_hurwitz_work_parts(source, offset, input[4], working, value,
                                     request->derivative ? slope : NULL);
    }
    numf_t **chosen = request->derivative ? slope : value;
    for (unsigned c = 0; ok && c < 2; ++c) {
        result[c] = numf_with_precision(chosen[c], request->precision);
        ok = result[c] != NULL;
    }
    numf_clear(input, 5); numf_clear(value, 2); numf_clear(slope, 2);
    return ok;
}

/* Original exact distances choose work before a short capture can turn a nearby zero into an identity. */
static bool offset_guard(const numr_t *source, number2_t anchor, size_t precision, bool cartesian, size_t *working)
{
    numr_t centre = num2_real_borrow(anchor);
    numr_t distance = numr_binary(source, &centre, NUMR_SUBTRACT, 64);
    if (numr_kind(&distance) == NUMR_INVALID) return false;
    numf_t *point = numr_float_copy(&distance, 64);
    numr_destroy(&distance);
    if (!point) return false;
    __int128 exponent = numf_top(point);
    numf_free(point);
    if (exponent != INT64_MIN && exponent < -24) {
        __int128 required = (__int128)precision + 96 - exponent * (cartesian ? 2 : 1);
        if (required + 64 > 32768) { errno = ERANGE; return false; }
        if (required > (__int128)*working) *working = (size_t)required;
    }
    return true;
}

static bool initial_work(const request_t *request, const original_t *source, const numr_t *shift, size_t *working)
{
    numf_t *trial = numr_float_copy(source->parts[0], 64);
    if (!trial) return false;
    double real = numf_to_double(trial); numf_free(trial);
    if (isfinite(real) && real < 0 && real >= -64) {
        /* Finite powers grow like N^(-Re(s)) on the left strip. Budget their cancellation
         * before attempting short work, rather than accepting an accidentally rounded zero. */
        size_t growth = (size_t)ceil(-real * (log2((double)request->precision + 128) + 2));
        size_t surplus = growth + 32;
        if (surplus < 64) surplus = 64;
        size_t required = request->precision + surplus;
        if (required > *working) *working = required;
    }
    if (isfinite(real) && real < 0 && real >= -64 && fabs(real - round(real)) < .125) {
        number2_t anchor = num2_create_from_long((long)round(real));
        bool ok = num2_is_valid(anchor) &&
                  offset_guard(source->parts[0], anchor, request->precision, request->cartesian, working);
        num2_destroy(&anchor);
        if (!ok) return false;
        trial = numr_float_copy(shift, 64);
        if (!trial) return false;
        double a = numf_to_double(trial); numf_free(trial);
        if (fabs(a - .5) < .125 && !offset_guard(shift, NUM2_HALF, request->precision, request->cartesian, working))
            return false;
        if (fabs(a - 1) < .125 && !offset_guard(shift, NUM2_ONE, request->precision, request->cartesian, working))
            return false;
    }
    return true;
}

static void *evaluate(void *context)
{
    const request_t *request = context;
    original_t source = {0};
    original(request->exponent, &source);
    original_t shift_source = {0};
    original(request->shift, &shift_source);
    const numr_t *shift = shift_source.parts[0];
    /* The analytic tail radius is below2^(24-working). A48-bit surplus leaves24 target
     * guards before independent32-bit-wider agreement; retries retain the same acceptance.
     * Reciprocal-power work starts with64 surplus bits; its absolute-radius enclosure
     * still decides acceptance and unresolved roundings retain the ordinary wider retry. */
    size_t working = request->precision + (request->integral ? 64 : 48);
    if (!request->integral && !initial_work(request, &source, shift, &working)) return NULL;
    while (working + 32 <= 32768) {
        numf_t *lower[2] = {0}, *higher[2] = {0};
        bool ok = true, accepted = false;
        void *result = NULL;
        if (request->integral) {
            numf_t *point = numr_float_copy(shift, working + 32);
            if (point && numf_top(point) > 128) {
                numf_free(point); errno = ERANGE; return NULL;
            }
            __int128 error;
            numf_t *sum = point ? numf_hurwitz_integer_work(point, request->integral, working, &error) : NULL;
            int status = sum ? numf_round_absolute(sum, error + 2, request->precision, higher) : -1;
            numf_free(point); numf_free(sum);
            ok = status >= 0;
            accepted = status > 0;
            if (accepted && request->cartesian) {
                higher[1] = numf_small(0, request->precision);
                ok = higher[1] != NULL;
            }
        } else {
            ok = expansion(request, &source, shift, working, lower) &&
                 expansion(request, &source, shift, working + 32, higher);
            accepted = ok && !numf_order(lower[0], higher[0]) && !numf_order(lower[1], higher[1]);
            /* Exact zero identities are settled before this worker. Agreement of two zero
             * residues alone cannot establish a zero for original non-identity inputs. */
            if (accepted && numf_top(higher[0]) == INT64_MIN && numf_top(higher[1]) == INT64_MIN) accepted = false;
        }
        if (ok && accepted) {
            if (!request->cartesian) {
                if (numf_escape(higher)) { result = higher[0]; higher[0] = NULL; }
                else ok = false;
            } else {
                result = numc_capture_floats(higher[0], higher[1]);
                ok = result != NULL;
            }
        }
        numf_clear(lower, 2); numf_clear(higher, 2);
        if (!ok) return NULL;
        if (accepted) return result;
        working += working < 512 ? 64 : working / 2;
    }
    errno = ERANGE;
    return NULL;
}

static number2_t forward(number2_t exponent, number2_t shift, bool derivative)
{
    if (!num2_is_valid(exponent) || !num2_is_valid(shift)) { errno = EINVAL; return (number2_t){0}; }
    if (!num2_is_real(shift) || num2_sign(shift) <= 0) { errno = EDOM; return (number2_t){0}; }
    size_t precision = num2_get_prec_bits(exponent), other = num2_get_prec_bits(shift);
    if (other > precision) precision = other;
    if (!precision) precision = num2_get_default_prec_bits();
    if (precision > 8192) { errno = ERANGE; return (number2_t){0}; }
    request_t request = {.exponent = exponent, .shift = shift, .precision = precision, .derivative = derivative,
        .cartesian = num2_backend_of(&exponent)->kind == NUMBER2_COMPLEX ||
                     num2_backend_of(&shift)->kind == NUMBER2_COMPLEX};
    if (!derivative && num2_is_real(exponent)) {
        bool zero = false;
        if (num2_is_integer(exponent)) {
            double n = num2_to_double(exponent);
            zero = n < 0 && n >= -64 && !((long)n % 2) &&
                   (num2_eq(shift, NUM2_ONE) || num2_eq(shift, NUM2_HALF));
        }
        if (zero || num2_is_zero(exponent)) {
            original_t point = {0};
            original(shift, &point);
            numr_t half = num2_real_borrow(NUM2_HALF);
            numr_t difference = {0};
            numf_t *value = NULL;
            if (zero) value = numf_small(0, precision);
            else {
                difference = numr_binary(&half, point.parts[0], NUMR_SUBTRACT, precision + 64);
                if (numr_kind(&difference) != NUMR_INVALID) value = numr_float_copy(&difference, precision);
            }
            numr_destroy(&difference);
            if (!request.cartesian || !value) return num2_float_publish(value);
            numf_t *imaginary = numf_small(0, precision);
            numc_t *joined = imaginary ? numc_capture_floats(value, imaginary) : NULL;
            numf_free(value); numf_free(imaginary);
            return num2_complex_publish(joined);
        }
    }
    if (!derivative && num2_is_real(exponent) && num2_is_integer(exponent)) {
        double n = num2_to_double(exponent);
        if (n >= 2 && n <= 4096) request.integral = (unsigned)n;
    }
    void *result = numf_workspace_run(evaluate, &request);
    return request.cartesian ? num2_complex_publish(result) : num2_float_publish(result);
}

/* Evaluate the positive-real-shift native Hurwitz value without changing either operand. */
number2_t num2_zetah(const number2_t exponent, const number2_t shift)
{
    return forward(exponent, shift, false);
}

/* Differentiate the same shifted recurrence analytically with respect to its exponent. */
number2_t num2_zatahp(const number2_t exponent, const number2_t shift)
{
    return forward(exponent, shift, true);
}
