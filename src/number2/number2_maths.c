/**
 * @file number2_maths.c
 * @brief Public elementary functions and real-to-complex branch dispatch.
 *
 * Family identities select native finite kernels and their principal complex continuations. Exact square
 * roots retain integer/rational storage. Domain promotion never conceals allocation or exponent failure.
 * The public value layer keeps mathematical names together rather than hiding inverses in an add-on.
 */
#include <complex.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

/* Both ordinary domain promotion and the direct root row share one complex ownership path. */
static number2_t principal_complex(number2_t value, numf_math_t operation, size_t precision)
{
    numr_t real = num2_real_borrow(value);
    return num2_complex_publish(numc_elementary_real(&real, operation, precision));
}

static number2_t floating_copy(number2_t value, size_t precision)
{
    if (num2_backend_of(&value)->kind == NUMBER2_COMPLEX)
        return num2_complex_publish(numc_with_precision(num2_payload(&value), precision));
    numr_t source = num2_real_borrow(value);
    return num2_float_publish(numr_float_copy(&source, precision));
}

/* A mixed exact/dyadic Cartesian source is rational in both coordinates. Keep that captured argument
 * exact throughout the polynomial, then round components once; intermediate floating products can
 * otherwise erase an arbitrarily small exact distance from a component's zero curve. */
number2_t num2_exact_mixed_polynomial(number2_t source_value, unsigned long degree,
                                      number2_t (*evaluate)(unsigned long, number2_t),
                                      size_t precision, bool *handled)
{
    *handled = false;
    if (num2_backend_of(&source_value)->kind != NUMBER2_COMPLEX)
        return (number2_t){0};
    const numc_t *source = num2_payload(&source_value);
    const numr_t *parts[2] = {numc_component(source, NUMC_REAL), numc_component(source, NUMC_IMAGINARY)};
    bool real_float = numr_kind(parts[0]) == NUMR_FLOAT, imaginary_float = numr_kind(parts[1]) == NUMR_FLOAT;
    unsigned floating = real_float ? 0 : 1;
    if (real_float == imaginary_float || numr_is_named(parts[floating]))
        return (number2_t){0};
    *handled = true;
    numr_t zero = num2_real_borrow(NUM2_ZERO);
    number2_t component = floating ? num2_imag_part(source_value) : num2_real_part(source_value);
    number2_t numerator = {0}, denominator = {0}, rational = {0};
    if (num2_is_valid(component) && num2_get_fraction_parts(component, &numerator, &denominator))
        rational = num2_div(numerator, denominator);
    numr_t captured = num2_is_valid(rational) ? num2_real_borrow(rational) : (numr_t){0};
    parts[floating] = &captured;
    number2_t input = numr_kind(&captured) ? num2_complex_publish(numc_create(parts[0], parts[1])) :
                                           (number2_t){0};
    number2_t exact = num2_is_valid(input) ? evaluate(degree, input) : (number2_t){0};
    number2_t result = {0};
    numr_t rounded[2] = {0};
    if (num2_is_valid(exact)) {
        bool cartesian = num2_backend_of(&exact)->kind == NUMBER2_COMPLEX;
        numr_t real_value = cartesian ? (numr_t){0} : num2_real_borrow(exact);
        const numr_t *r = cartesian ? numc_component(num2_payload(&exact), NUMC_REAL) : &real_value;
        const numr_t *i = cartesian ? numc_component(num2_payload(&exact), NUMC_IMAGINARY) : &zero;
        numf_t *real = numr_float_copy(r, precision);
        numf_t *imaginary = real ? numr_float_copy(i, precision) : NULL;
        if (real && imaginary) {
            rounded[0] = numr_take_float(&real);
            if (numr_kind(rounded))
                rounded[1] = numr_take_float(&imaginary);
            if (numr_kind(rounded + 1))
                result = num2_complex_publish(numc_take(rounded, rounded + 1));
        }
        numf_free(real);
        numf_free(imaginary);
    }
    numr_destroy(rounded);
    numr_destroy(rounded + 1);
    num2_destroy(&exact);
    num2_destroy(&input);
    num2_destroy(&component);
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    num2_destroy(&rational);
    return result;
}

/* Mathematical families retain their original inputs for every guarded evaluation. */
number2_t num2_refine_math(const void *context, size_t precision, num2_math_work_t evaluate)
{
    return num2_refine_math_guarded(context, precision, 64, evaluate);
}

/* NaNs compare unordered publicly. Only refinement may recognise two NaN coordinates as stable;
 * every remaining finite coordinate must still agree after the requested rounding. */
static bool refinement_same(number2_t previous, number2_t result)
{
    if (num2_eq(previous, result))
        return true;
    if ((errno && errno != EDOM) || !num2_is_nan(previous) || !num2_is_nan(result))
        return false;
    errno = 0;
    number2_t left[2] = {num2_real_part(previous), num2_imag_part(previous)};
    number2_t right[2] = {num2_real_part(result), num2_imag_part(result)};
    bool same = true;
    for (unsigned part = 0; part < 2; ++part) {
        if (!num2_is_valid(left[part]) || !num2_is_valid(right[part])) {
            same = false;
            break;
        }
        bool nan_left = num2_is_nan(left[part]), nan_right = num2_is_nan(right[part]);
        if (nan_left || nan_right) {
            if (nan_left != nan_right)
                same = false;
        } else if (!num2_eq(left[part], right[part]))
            same = false;
    }
    int error = errno;
    for (unsigned part = 0; part < 2; ++part) {
        num2_destroy(left + part);
        num2_destroy(right + part);
    }
    errno = error;
    return same;
}

/* Select an initial work budget while preserving the shared widened-agreement acceptance policy. */
number2_t num2_refine_math_guarded(const void *context, size_t precision, size_t extra, num2_math_work_t evaluate)
{
    if (!evaluate || !extra || !num2_precision_valid(precision)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    number2_t previous = {0};
    for (;;) {
        if (extra > SIZE_MAX - precision || !num2_precision_valid(precision + extra)) {
            errno = EOVERFLOW;
            break;
        }
        number2_t result = evaluate(context, precision + extra);
        if (!num2_is_valid(result))
            break;
        if (num2_is_immortal(result)) {
            number2_t snapshot = num2_const_prec(result, precision);
            num2_destroy(&result);
            result = snapshot;
        } else if (num2_set_prec_bits(&result, precision)) {
            num2_destroy(&result);
            break;
        }
        if (!num2_is_valid(result))
            break;
        if (num2_is_valid(previous)) {
            int saved = errno;
            errno = 0;
            bool same = refinement_same(previous, result);
            int comparison_error = errno;
            if (comparison_error) {
                num2_destroy(&result);
                errno = comparison_error;
                break;
            }
            errno = saved;
            if (same) {
                num2_destroy(&previous);
                return result;
            }
        }
        num2_destroy(&previous);
        previous = result;
        if (extra > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            break;
        }
        extra *= 2;
    }
    num2_destroy(&previous);
    return (number2_t){0};
}

typedef struct {
    number2_t left, right;
    number2_t (*evaluate)(number2_t, number2_t, size_t);
} binary_refinement_t;

static number2_t binary_refinement_work(const void *context, size_t precision)
{
    const binary_refinement_t *request = context;
    return request->evaluate(request->left, request->right, precision);
}

/* Binary powers and Cartesian arguments use the same owning refinement as other mathematical families. */
static number2_t refine_binary_result(number2_t left, number2_t right, size_t precision,
                                       number2_t (*evaluate)(number2_t, number2_t, size_t))
{
    binary_refinement_t request = {left, right, evaluate};
    return num2_refine_math(&request, precision, binary_refinement_work);
}

/* Exact complex components carry no finite budget; guarded compositions supply their working budget explicitly. */
static number2_t unary_work(number2_t value, numf_math_t operation, size_t precision)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!backend || !num2_precision_valid(precision) || (unsigned)operation >= NUMF_MATH_COUNT) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (backend->kind == NUMBER2_COMPLEX)
        return num2_complex_publish(numc_elementary(num2_payload(&value), operation, precision));
    if (backend->kind == NUMBER2_FLOAT && numf_precision(num2_payload(&value)) == precision)
        return num2_numeric_unary(value, operation);
    numr_t source = num2_real_borrow(value);
    numf_t *owned = NULL;
    const numf_t *input = num2_math_operand(&source, operation, false, precision, &owned);
    errno = input ? 0 : errno;
    numf_t *result = input ? numf_elementary(operation, input, precision) : NULL;
    numf_free(owned);
    return !result && errno == EDOM ? principal_complex(value, operation, precision) : num2_float_publish(result);
}

/* Guarded compositions retain their requested budget even when an intermediate remains exact. */
number2_t num2_unary_math_work(number2_t value, numf_math_t operation, size_t precision)
{
    return unary_work(value, operation, precision);
}

static number2_t complex_argument_work(number2_t ordinate, number2_t abscissa, size_t precision)
{
    number2_t y = floating_copy(ordinate, precision), x = floating_copy(abscissa, precision);
    number2_t ratio = num2_is_valid(y) && num2_is_valid(x) ? num2_div(y, x) : (number2_t){0};
    number2_t result = num2_is_valid(ratio) ? unary_work(ratio, NUMF_ATAN, precision) : (number2_t){0};
    num2_destroy(&y);
    num2_destroy(&x);
    num2_destroy(&ratio);
    return result;
}

typedef struct {
    numr_t ordinate;
    numr_t abscissa;
    size_t precision;
} argument_request_t;

static void *argument_workspace(void *context)
{
    const argument_request_t *request = context;
    size_t extra = 32 + 64u - (unsigned)__builtin_clzll(request->precision);
    for (;;) {
        if (extra > SIZE_MAX - request->precision || !num2_precision_valid(request->precision + extra)) {
            errno = EOVERFLOW;
            return NULL;
        }
        size_t working = request->precision + extra;
        numf_t *owned_y = NULL, *owned_x = NULL, *result = NULL;
        const numf_t *y = numr_float_operand(&request->ordinate, working, &owned_y);
        const numf_t *x = y ? numr_float_operand(&request->abscissa, working, &owned_x) : NULL;
        int status = x ? numf_atan2_enclosed(y, x, working, request->precision, &result) : -1;
        numf_free(owned_y);
        numf_free(owned_x);
        if (status < 0)
            return NULL;
        if (status) {
            if (!numf_escape(&result)) {
                numf_free(result);
                return NULL;
            }
            return result;
        }
        if (extra > SIZE_MAX - 32) {
            errno = EOVERFLOW;
            return NULL;
        }
        extra += 32;
    }
}

static number2_t argument_of_components(numr_t y, numr_t x, size_t precision)
{
    argument_request_t request = {y, x, precision};
    return num2_float_publish(numf_workspace_run(argument_workspace, &request));
}

static numr_t real_coordinate(number2_t value)
{
    if (num2_backend_of(&value)->kind == NUMBER2_COMPLEX)
        return *numc_component(num2_payload(&value), NUMC_REAL);
    return num2_real_borrow(value);
}

typedef struct {
    numr_t source;
    size_t precision;
    bool hyperbolic;
    numf_t *results[2];
} real_pair_request_t;

/* Each retry recaptures the original exact source; neither answer can escape on its own. */
static void *real_pair_workspace(void *context)
{
    static bool (*const evaluate[])(const numf_t *, size_t, numf_t **, numf_t **) = {
        numf_sincos_work, numf_sinhcosh_work
    };
    real_pair_request_t *request = context;
    size_t precision = request->precision;
    size_t extra = 32 + 64u - (unsigned)__builtin_clzll(precision);
    numf_t *previous[2] = {0}, *rounded[2] = {0};
    for (;;) {
        if (extra > SIZE_MAX - precision || !num2_precision_valid(precision + extra)) {
            errno = EOVERFLOW;
            break;
        }
        size_t working = precision + extra;
        numf_t *owned = NULL, *values[2] = {0};
        const numf_t *input = numr_float_operand(&request->source, working, &owned);
        if (!input)
            break;
        int direct = numf_reduced_pair(input, request->hyperbolic, precision, rounded, rounded + 1);
        if (direct) {
            numf_free(owned);
            if (direct < 0 || !numf_escape(rounded) || !numf_escape(rounded + 1))
                break;
            numf_clear(previous, 2);
            request->results[0] = rounded[0];
            request->results[1] = rounded[1];
            return request;
        }
        __int128 top = numf_top(input);
        bool binary_reduction = working >= 64 && top > 0 && top <= 8;
        bool moderate = (working >= 512 && top > 0 && top <= 8) ||
                        (precision >= 32 && top > 0 && top <= 3);
        /* Moderate paired kernels scale by an exact power of two. Only the pi-reduced route
         * needs the separate range-reduction guards; its final enclosure remains unchanged. */
        if (!request->hyperbolic && top > 0 && !binary_reduction && (__int128)extra < top + 64) {
            numf_free(owned);
            if (top > SIZE_MAX - 64) {
                errno = EOVERFLOW;
                break;
            }
            extra = (size_t)top + 64;
            continue;
        }
        bool evaluated = evaluate[request->hyperbolic](input, working, values, values + 1);
        numf_free(owned);
        if (!evaluated)
            break;
        bool accepted = top == INT64_MIN || (top >= -16 && top <= 0) || moderate;
        int status = 1;
        for (unsigned i = 0; i < 2 && accepted; ++i) {
            __int128 output_top = numf_top(values[i]);
            unsigned allowance = numf_pair_error_bits(top, output_top, request->hyperbolic, working);
            if (top == INT64_MIN && output_top == INT64_MIN) {
                rounded[i] = numf_with_precision(values[i], precision);
                status = rounded[i] ? 1 : -1;
            } else if (allowance)
                status = numf_round_relative(values[i], allowance, precision, rounded + i);
            else
                status = 0;
            accepted = status > 0;
        }
        if (status < 0) {
            numf_clear(values, 2);
            break;
        }
        if (!accepted) {
            numf_clear(rounded, 2);
            for (unsigned i = 0; i < 2; ++i)
                rounded[i] = numf_with_precision(values[i], precision);
            accepted = rounded[0] && rounded[1] && numf_same_rounding(previous[0], rounded[0]) &&
                       numf_same_rounding(previous[1], rounded[1]);
        }
        numf_clear(values, 2);
        if (!rounded[0] || !rounded[1])
            break;
        if (accepted) {
            if (!numf_escape(rounded) || !numf_escape(rounded + 1))
                break;
            numf_clear(previous, 2);
            request->results[0] = rounded[0];
            request->results[1] = rounded[1];
            return request;
        }
        numf_clear(previous, 2);
        previous[0] = rounded[0];
        previous[1] = rounded[1];
        rounded[0] = rounded[1] = NULL;
        if (extra > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            break;
        }
        extra *= 2;
    }
    numf_clear(previous, 2);
    numf_clear(rounded, 2);
    return NULL;
}

/* Named results publish together; a failed second owner cannot leave half a pair behind. */
static int named_circular_pair(number2_t number, size_t precision, number2_t *sine, number2_t *cosine)
{
    bool handled = false;
    number2_t first = numf_named_circular(num2_payload(&number), NUMF_SIN, precision, &handled);
    if (!handled)
        return 0;
    if (!num2_is_valid(first))
        return -1;
    number2_t second = numf_named_circular(num2_payload(&number), NUMF_COS, precision, &handled);
    if (!num2_is_valid(second)) {
        num2_destroy(&first);
        return -1;
    }
    *sine = first;
    *cosine = second;
    return 1;
}

static int elementary_pair(number2_t number, bool hyperbolic, number2_t *sine, number2_t *cosine)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend || !sine || !cosine || sine == cosine) {
        errno = EINVAL;
        return -1;
    }
    size_t precision = num2_get_effective_prec_bits(number);
    if (!hyperbolic && backend->kind == NUMBER2_FLOAT && numf_is_named(num2_payload(&number))) {
        int named = named_circular_pair(number, precision, sine, cosine);
        if (named)
            return named > 0 ? 0 : -1;
    }
    number2_t results[2] = {0};
    if (backend->kind == NUMBER2_COMPLEX) {
        numc_t *s = NULL, *c = NULL;
        if (!numc_elementary_pair(num2_payload(&number), hyperbolic, precision, &s, &c))
            return -1;
        results[0] = num2_complex_publish(s);
        results[1] = num2_complex_publish(c);
    } else {
        real_pair_request_t request = {.source = num2_real_borrow(number), .precision = precision,
                                         .hyperbolic = hyperbolic};
        size_t capacity = precision < 512 * 1024 / 8 ? precision * 8 : 512 * 1024;
        if (capacity < 16 * 1024) capacity = 16 * 1024;
        if (!numf_workspace_run_sized(real_pair_workspace, &request, capacity))
            return -1;
        results[0] = num2_float_publish(request.results[0]);
        results[1] = num2_float_publish(request.results[1]);
    }
    if (!num2_is_valid(results[0]) || !num2_is_valid(results[1])) {
        num2_destroy(results);
        num2_destroy(results + 1);
        return -1;
    }
    *sine = results[0];
    *cosine = results[1];
    return 0;
}

/* Publish two independently owned circular answers only after the complete pair succeeds. */
int num2_sincos(const number2_t number, number2_t *sin_out, number2_t *cos_out)
{
    return elementary_pair(number, false, sin_out, cos_out);
}

/* The hyperbolic pair uses the same ownership, precision and failure boundary. */
int num2_sinhcosh(const number2_t number, number2_t *sinh_out, number2_t *cosh_out)
{
    return elementary_pair(number, true, sinh_out, cosh_out);
}

static bool has_unit_endpoints(numf_math_t operation, bool imaginary)
{
    static const unsigned char endpoints[NUMF_MATH_COUNT] = {
        [NUMF_LOG]     = 1,
        [NUMF_LOG1P]   = 1,
        [NUMF_LOG2]    = 1,
        [NUMF_LOG10]   = 1,
        [NUMF_ASIN]    = 1,
        [NUMF_ACOS]    = 1,
        [NUMF_ATAN]    = 2,
        [NUMF_ASINH]   = 2,
        [NUMF_ACOSH]   = 1,
        [NUMF_ATANH]   = 1,
        [NUMF_ASEC]    = 1,
        [NUMF_ACOSEC]  = 1,
        [NUMF_ACOT]    = 2,
        [NUMF_ASECH]   = 1,
        [NUMF_ACOSECH] = 2,
        [NUMF_ACOTH]   = 1,
    };
    return (endpoints[operation] & (imaginary ? 2 : 1)) != 0;
}

/* A rational endpoint offset is (|numerator|-denominator)/denominator. Count its exact cancellation
 * without allocating a difference, so conversion retains the offset's relative working precision. */
static size_t endpoint_capture_precision(number2_t value, number2_kind_t kind,
                                         numf_math_t operation, bool imaginary, size_t working)
{
    if (kind != NUMBER2_RATIONAL || !has_unit_endpoints(operation, imaginary))
        return working;
    numq_view_t fraction;
    if (!numq_borrow(num2_payload(&value), &fraction)) {
        errno = EINVAL;
        return 0;
    }
    if (!fraction.numerator_count || (operation == NUMF_LOG1P && !fraction.negative))
        return working;
    size_t n = fraction.numerator_count, d = fraction.denominator_count;
    __int128 numerator_bits = (__int128)n * 64 - __builtin_clzll(fraction.numerator[n - 1]);
    __int128 denominator_bits = (__int128)d * 64 - __builtin_clzll(fraction.denominator[d - 1]);
    if (numerator_bits > denominator_bits + 1 || denominator_bits > numerator_bits + 1)
        return working;
    int order = (n > d) - (n < d);
    if (!order) {
        for (size_t i = n; i--;) {
            if (fraction.numerator[i] != fraction.denominator[i]) {
                order = fraction.numerator[i] > fraction.denominator[i] ? 1 : -1;
                break;
            }
        }
    }
    if (!order)
        return working;
    const uint64_t *large = order > 0 ? fraction.numerator : fraction.denominator;
    const uint64_t *small = order > 0 ? fraction.denominator : fraction.numerator;
    size_t count = order > 0 ? n : d, smaller = order > 0 ? d : n;
    uint64_t borrow = 0;
    uint64_t denominator_low = 0;
    __int128 difference_bits = 0;
    for (size_t i = 0; i < count; ++i) {
        if (i + 1 < d)
            denominator_low |= fraction.denominator[i];
        uint64_t a = large[i], b = i < smaller ? small[i] : 0;
        uint64_t difference = a - b, word = difference - borrow;
        borrow = (a < b) | (difference < borrow);
        if (word)
            difference_bits = (__int128)i * 64 + 64 - __builtin_clzll(word);
    }
    __int128 loss = numerator_bits > difference_bits ? numerator_bits - difference_bits : 0;
    __int128 required = (__int128)working + loss + 2;
    uint64_t denominator_top = fraction.denominator[d - 1];
    if (!denominator_low && !(denominator_top & (denominator_top - 1)))
        required = numerator_bits > working ? numerator_bits : working;
    if (required > SIZE_MAX || !num2_precision_valid((size_t)required)) {
        errno = EOVERFLOW;
        return 0;
    }
    return (size_t)required;
}

/* Share periodic coordinate selection between original-source capture and Cartesian range guards. */
unsigned num2_math_phase_coordinates(numf_math_t operation)
{
    static const unsigned char coordinates[NUMF_MATH_COUNT] = {
        [NUMF_EXP]    = 2,
        [NUMF_EXPM1]  = 2,
        [NUMF_EXP2]   = 2,
        [NUMF_EXP10]  = 2,
        [NUMF_SIN]    = 1,
        [NUMF_COS]    = 1,
        [NUMF_TAN]    = 1,
        [NUMF_SEC]    = 1,
        [NUMF_COSEC]  = 1,
        [NUMF_COT]    = 1,
        [NUMF_SINH]   = 2,
        [NUMF_COSH]   = 2,
        [NUMF_TANH]   = 2,
        [NUMF_SECH]   = 2,
        [NUMF_COSECH] = 2,
        [NUMF_COTH]   = 2,
    };
    return coordinates[operation];
}

/* Periodic coordinates need absolute phase digits, independently of their large integer part.
 * Exact dyadics retain their complete odd significand; other fractions compensate for their
 * positive binary exponent before capture. Ordinary floating sources already have fixed digits. */
static size_t phase_capture_precision(const numr_t *source, numf_math_t operation, bool imaginary, size_t working)
{
    if (!(num2_math_phase_coordinates(operation) & (imaginary ? 2 : 1)))
        return working;
    numr_kind_t kind = numr_kind(source);
    if (kind != NUMR_INTEGER && kind != NUMR_RATIONAL)
        return working;
    number2_t original = numr_borrow_number(source);
    number2_integer_view_t integer;
    numq_view_t fraction;
    const uint64_t *words;
    size_t count;
    bool dyadic = true;
    __int128 denominator_bits = 1;
    if (kind == NUMR_INTEGER) {
        if (!num2_integer_borrow(&original, &integer))
            return 0;
        words = integer.words;
        count = integer.count;
    } else {
        if (!numq_borrow(num2_payload(&original), &fraction))
            return 0;
        words = fraction.numerator;
        count = fraction.numerator_count;
        size_t denominator_count = fraction.denominator_count, low = 0;
        denominator_bits = (__int128)(denominator_count - 1) * 64 + 64 -
                           __builtin_clzll(fraction.denominator[denominator_count - 1]);
        while (!fraction.denominator[low])
            ++low;
        __int128 zeros = (__int128)low * 64 + __builtin_ctzll(fraction.denominator[low]);
        dyadic = denominator_bits == zeros + 1;
    }
    if (!count)
        return working;
    __int128 bits = (__int128)(count - 1) * 64 + 64 - __builtin_clzll(words[count - 1]);
    __int128 required = working;
    if (dyadic) {
        size_t low = 0;
        while (!words[low])
            ++low;
        __int128 span = bits - ((__int128)low * 64 + __builtin_ctzll(words[low]));
        if (span > required)
            required = span;
    } else if (bits >= denominator_bits) {
        required += bits - denominator_bits + 1;
    }
    if (required > SIZE_MAX || !num2_precision_valid((size_t)required)) {
        errno = EOVERFLOW;
        return 0;
    }
    return (size_t)required;
}

/* Real and complex mathematical families share the same exact-source capture policy. */
const numf_t *num2_math_operand(const numr_t *value, numf_math_t operation, bool imaginary,
                               size_t precision, numf_t **owned)
{
    if (!owned || numr_kind(value) == NUMR_INVALID || !num2_precision_valid(precision) ||
        (unsigned)operation >= NUMF_MATH_COUNT) {
        errno = EINVAL;
        return NULL;
    }
    *owned = NULL;
    if (numr_kind(value) == NUMR_RATIONAL && has_unit_endpoints(operation, imaginary)) {
        number2_t exact = numr_exact_copy(value);
        if (!num2_is_valid(exact))
            return NULL;
        precision = endpoint_capture_precision(exact, NUMBER2_RATIONAL, operation, imaginary, precision);
        num2_destroy(&exact);
        if (!precision)
            return NULL;
    }
    precision = phase_capture_precision(value, operation, imaginary, precision);
    return precision ? numr_float_operand(value, precision, owned) : NULL;
}

/* Exact and named real paths capture the original source only after selecting its numerical budget. */
number2_t num2_numeric_real_unary(number2_t value, numf_math_t operation, size_t precision)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    numr_t source = num2_real_borrow(value);
    if (numr_kind(&source) == NUMR_INVALID)
        return (number2_t){0};
    if (operation == NUMF_MATH_SQRT) {
        if (numr_sign(&source) < 0)
            return num2_complex_publish(numc_sqrt_real(&source, precision));
        numr_t result = numr_sqrt(&source, precision);
        return numr_kind(&result) != NUMR_INVALID ? num2_real_export(&result) : (number2_t){0};
    }
    bool principal_cube = operation == NUMF_CUBRT && numr_sign(&source) < 0;
    if (operation == NUMF_CUBRT && !principal_cube && num2_is_exact(value)) {
        numr_t result = numr_root(&source, 3, precision);
        return numr_kind(&result) != NUMR_INVALID ? num2_real_export(&result) : (number2_t){0};
    }
    if (!principal_cube) {
        size_t working = numr_precision(&source);
        if (working < precision + 64)
            working = precision + 64;
        working = endpoint_capture_precision(value, backend->kind, operation, false, working);
        if (!working)
            return (number2_t){0};
        working = phase_capture_precision(&source, operation, false, working);
        if (!working)
            return (number2_t){0};
        errno = 0;
        numf_t *input = numr_float_copy(&source, working);
        if (!input)
            return (number2_t){0};
        numf_t *result = numf_elementary(operation, input, precision);
        numf_free(input);
        if (result || errno != EDOM)
            return num2_float_publish(result);
    }
    return principal_complex(value, operation, precision);
}

static number2_t exact_unary(number2_t value, numf_math_t operation)
{
    return num2_numeric_real_unary(value, operation, num2_get_effective_prec_bits(value));
}

static number2_t complex_unary(number2_t value, numf_math_t operation)
{
    size_t precision = numc_precision(num2_payload(&value));
    if (!precision)
        precision = num2_get_default_prec_bits();
    return num2_complex_publish(numc_elementary(num2_payload(&value), operation, precision));
}

/* Representation dispatch precedes concrete metadata, exact capture and workspaces. */
number2_t num2_numeric_unary(number2_t value, numf_math_t operation)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!backend || (unsigned)operation >= NUMF_MATH_COUNT) {
        errno = EINVAL;
        return (number2_t){0};
    }
    static number2_t (*const dispatch[NUMBER2_KIND_COUNT])(number2_t, numf_math_t) = {
        [NUMBER2_INTEGER]  = exact_unary,
        [NUMBER2_U16]      = exact_unary,
        [NUMBER2_I16]      = exact_unary,
        [NUMBER2_U32]      = exact_unary,
        [NUMBER2_I32]      = exact_unary,
        [NUMBER2_U64]      = exact_unary,
        [NUMBER2_I64]      = exact_unary,
        [NUMBER2_U128]     = exact_unary,
        [NUMBER2_I128]     = exact_unary,
        [NUMBER2_RATIONAL] = exact_unary,
        [NUMBER2_FLOAT]    = num2_float_unary,
        [NUMBER2_COMPLEX]  = complex_unary,
    };
    number2_t result = dispatch[backend->kind](value, operation);
    const number2_backend_t *output = num2_backend_of(&result);
    return output && (output->exact || (output->kind == NUMBER2_COMPLEX && operation != NUMF_MATH_SQRT)) ?
        num2_with_display(result, NUM2_DISPLAY_FLOATING) : result;
}

/* Capture the native pair directly, preserving low-component bits before the selected rounding. */
number2_t num2_create_from_qfloat(qfloat_t value)
{
    return num2_float_publish(numf_from_qfloat(value, num2_get_default_prec_bits()));
}

/* Capture binary64 exactly before applying the selected finite precision. */
number2_t num2_create_from_double(double value)
{
    return num2_create_from_qfloat((qfloat_t){value, 0.0});
}

/* Complex values own independent real-only components; nested complex components are rejected. */
number2_t num2_create_from_parts(number2_t real, number2_t imaginary)
{
    if (!num2_is_valid(real) || !num2_is_valid(imaginary) ||
        num2_backend_of(&real)->kind == NUMBER2_COMPLEX || num2_backend_of(&imaginary)->kind == NUMBER2_COMPLEX) {
        errno = EDOM;
        return (number2_t){0};
    }
    numr_t r = num2_real_borrow(real), i = num2_real_borrow(imaginary);
    return num2_complex_publish(numc_create(&r, &i));
}

static number2_t capture_native_complex(qcomplex_t value, size_t precision)
{
    numf_t *real = numf_from_qfloat(value.re, precision), *imaginary = NULL;
    if (real)
        imaginary = numf_from_qfloat(value.im, precision);
    numc_t *owner = real && imaginary ? numc_capture_floats(real, imaginary) : NULL;
    number2_t result = num2_complex_publish(owner);
    numf_free(real);
    numf_free(imaginary);
    return result;
}

/* Capture each finite qfloat Cartesian component without an intermediate public handle. */
number2_t num2_create_from_qcomplex(qcomplex_t value)
{
    return capture_native_complex(value, num2_get_default_prec_bits());
}

/* Capture each finite Cartesian binary64 component without a text round trip. */
number2_t num2_create_from_cdouble(double _Complex value)
{
    return num2_create_from_qcomplex((qcomplex_t){{creal(value), 0.0}, {cimag(value), 0.0}});
}

/* Build the complete replacement at the destination's precision before releasing any previous storage. */
static int replace_native(number2_t *number, qcomplex_t value, bool complex_input)
{
    if (!number || num2_is_immortal(*number)) {
        errno = EINVAL;
        return -1;
    }
    const number2_backend_t *backend = num2_backend_of(number);
    size_t precision = num2_get_prec_bits(*number);
    if (!precision)
        precision = num2_get_default_prec_bits();
    bool complex_result = complex_input || (backend && backend->kind == NUMBER2_COMPLEX);
    number2_t replacement = complex_result ? capture_native_complex(value, precision) :
        num2_float_publish(numf_from_qfloat(value.re, precision));
    if (!num2_is_valid(replacement))
        return -1;
    num2_destroy(number);
    *number = replacement;
    return 0;
}

/* Preserve the owning destination's precision and commit a finite native real input once. */
int num2_set_double(number2_t *number, double value)
{
    return replace_native(number, (qcomplex_t){{value, 0.0}, {0.0, 0.0}}, false);
}

/* Preserve the owning destination's precision and commit both finite binary64 components once. */
int num2_set_cdouble(number2_t *number, double _Complex value)
{
    return replace_native(number, (qcomplex_t){{creal(value), 0.0}, {cimag(value), 0.0}}, true);
}

/* Capture both real significands before the transaction's single rounding and commit. */
int num2_set_qfloat(number2_t *number, qfloat_t value)
{
    return replace_native(number, (qcomplex_t){value, {0.0, 0.0}}, false);
}

/* Capture both Cartesian pairs before committing the independent complex owner. */
int num2_set_qcomplex(number2_t *number, qcomplex_t value)
{
    return replace_native(number, value, true);
}

/* Natural-logarithm alias follows the existing Number API. */
number2_t num2_ln(const number2_t number)
{
    return num2_log(number);
}

/* Common-logarithm alias follows the existing Number API. */
number2_t num2_lg(const number2_t number)
{
    return num2_log10(number);
}

/* Return the same immortal identity at every precision; numerical digits materialise lazily. */
number2_t num2_pi(void)
{
    return NUM2_PI;
}

/* Shared e has the same lifetime policy as the named pi constant. */
number2_t num2_e(void)
{
    return NUM2_E;
}

/* Return the exponential through representation and family dispatch. */
number2_t num2_exp(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_EXP);
}

/* Return the exponential minus one, avoiding cancellation near zero through representation and family dispatch. */
number2_t num2_expm1(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_EXPM1);
}

/* Return the base-two exponential through representation and family dispatch. */
number2_t num2_exp2(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_EXP2);
}

/* Return the base-ten exponential through representation and family dispatch. */
number2_t num2_exp10(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_EXP10);
}

/* Return the principal natural logarithm through representation and family dispatch. */
number2_t num2_log(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_LOG);
}

/* Return the principal logarithm of one plus the input through representation and family dispatch. */
number2_t num2_log1p(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_LOG1P);
}

/* Return the principal base-two logarithm through representation and family dispatch. */
number2_t num2_log2(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_LOG2);
}

/* Return the principal base-ten logarithm through representation and family dispatch. */
number2_t num2_log10(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_LOG10);
}

/* Return the circular sine in radians through representation and family dispatch. */
number2_t num2_sin(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_SIN);
}

/* Return the circular cosine in radians through representation and family dispatch. */
number2_t num2_cos(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_COS);
}

/* Return the circular tangent in radians through representation and family dispatch. */
number2_t num2_tan(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_TAN);
}

/* Return the principal inverse sine in radians through representation and family dispatch. */
number2_t num2_asin(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ASIN);
}

/* Return the principal inverse cosine in radians through representation and family dispatch. */
number2_t num2_acos(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ACOS);
}

/* Return the principal inverse tangent in radians through representation and family dispatch. */
number2_t num2_atan(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ATAN);
}

/* Real pairs share circular reduction; non-real inputs retain Number's atan(y/x) convention. */
number2_t num2_atan2(const number2_t y, const number2_t x)
{
    if (!num2_is_valid(y) || !num2_is_valid(x)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    size_t precision_y = num2_get_effective_prec_bits(y), precision_x = num2_get_effective_prec_bits(x);
    size_t precision = precision_y > precision_x ? precision_y : precision_x;
    if (!num2_is_real(y) || !num2_is_real(x))
        return refine_binary_result(y, x, precision, complex_argument_work);
    return argument_of_components(real_coordinate(y), real_coordinate(x), precision);
}

/* Borrow both real-only components without cloning either numerical owner. */
number2_t num2_arg(const number2_t number)
{
    if (!num2_is_valid(number)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    size_t precision = num2_get_effective_prec_bits(number);
    if (num2_backend_of(&number)->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&number);
        return argument_of_components(*numc_component(value, NUMC_IMAGINARY),
                                      *numc_component(value, NUMC_REAL), precision);
    }
    return argument_of_components(num2_real_borrow(NUM2_ZERO), num2_real_borrow(number), precision);
}

/* Return the principal inverse secant through the ordinary real/complex family dispatcher. */
number2_t num2_asec(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ASEC);
}

/* Return the principal inverse cosecant through the ordinary real/complex family dispatcher. */
number2_t num2_acosec(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ACOSEC);
}

/* Return the principal inverse cotangent through the ordinary real/complex family dispatcher. */
number2_t num2_acot(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ACOT);
}

/* Return the reciprocal cosine through representation and family dispatch. */
number2_t num2_sec(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_SEC);
}

/* Return the reciprocal sine through representation and family dispatch. */
number2_t num2_cosec(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_COSEC);
}

/* Return the reciprocal tangent through representation and family dispatch. */
number2_t num2_cot(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_COT);
}

/* Return the hyperbolic sine through representation and family dispatch. */
number2_t num2_sinh(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_SINH);
}

/* Return the hyperbolic cosine through representation and family dispatch. */
number2_t num2_cosh(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_COSH);
}

/* Return the hyperbolic tangent through representation and family dispatch. */
number2_t num2_tanh(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_TANH);
}

/* Return the principal inverse hyperbolic sine through representation and family dispatch. */
number2_t num2_asinh(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ASINH);
}

/* Return the principal inverse hyperbolic cosine through representation and family dispatch. */
number2_t num2_acosh(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ACOSH);
}

/* Return the principal inverse hyperbolic tangent through representation and family dispatch. */
number2_t num2_atanh(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ATANH);
}

/* Return the principal inverse hyperbolic secant through the ordinary real/complex family dispatcher. */
number2_t num2_asech(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ASECH);
}

/* Return the principal inverse hyperbolic cosecant through the ordinary real/complex family dispatcher. */
number2_t num2_acosech(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ACOSECH);
}

/* Return the principal inverse hyperbolic cotangent through the ordinary real/complex family dispatcher. */
number2_t num2_acoth(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_ACOTH);
}

/* Return the reciprocal hyperbolic cosine through representation and family dispatch. */
number2_t num2_sech(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_SECH);
}

/* Return the reciprocal hyperbolic sine through representation and family dispatch. */
number2_t num2_cosech(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_COSECH);
}

/* Return the reciprocal hyperbolic tangent through representation and family dispatch. */
number2_t num2_coth(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_COTH);
}

/* Return the principal square root, preserving exact real roots through representation and family dispatch. */
#if !defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
number2_t num2_sqrt(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend && backend->kind == NUMBER2_FLOAT)
        return num2_float_square_root(number);
    return num2_numeric_unary(number, NUMF_MATH_SQRT);
}
#else
_Static_assert(NUMF_MATH_SQRT == 26, "native square-root family identity must match its dispatch column");
_Static_assert(NUMBER2_FLOAT == 11 && offsetof(number2_backend_t, kind) == 32,
               "native square-root dispatch recognises every finite floating row");
#endif

/* Return the principal cube root through representation and family dispatch. */
number2_t num2_cubrt(const number2_t number)
{
    return num2_numeric_unary(number, NUMF_CUBRT);
}


static number2_t power_work(number2_t base, number2_t exponent, size_t precision)
{
    number2_t source = num2_integer_storage(exponent) && num2_is_exact(base) ? num2_clone(base) :
        floating_copy(base, precision);
    number2_t result = {0}, index = {0};
    if (!num2_is_valid(source))
        return result;
    bool integral = num2_integer_storage(exponent);
    if (!integral && num2_is_real(exponent) && num2_is_integer(exponent)) {
        number2_t real = num2_real_part(exponent);
        index = num2_is_valid(real) ? num2_floor(real) : (number2_t){0};
        num2_destroy(&real);
        if (!num2_is_valid(index)) { num2_destroy(&source); return result; }
        integral = true;
    }
    if (integral) {
        number2_t integer = num2_is_valid(index) ? index : exponent;
        number2_t magnitude = num2_abs(integer);
        if (!num2_is_valid(magnitude)) {
            num2_destroy(&source);
            num2_destroy(&index);
            return result;
        }
        result = num2_create_from_long(1);
        size_t bits = num2_bit_length(magnitude);
        for (size_t i = 0; i < bits && num2_is_valid(result); ++i) {
            if (num2_test_bit(magnitude, i)) {
                number2_t product = num2_mul(result, source);
                num2_destroy(&result);
                result = product;
            }
            if (i + 1 < bits) {
                number2_t square = num2_sqr(source);
                num2_destroy(&source);
                source = square;
            }
        }
        if (num2_sign(integer) < 0) {
            number2_t reciprocal = num2_inv(result);
            num2_destroy(&result);
            result = reciprocal;
        }
        num2_destroy(&magnitude);
    } else {
        number2_t logarithm = unary_work(source, NUMF_LOG, precision);
        number2_t e = num2_is_valid(logarithm) ? floating_copy(exponent, precision) : (number2_t){0};
        number2_t product = num2_is_valid(e) ? num2_mul(logarithm, e) : (number2_t){0};
        if (num2_is_valid(product))
            result = unary_work(product, NUMF_EXP, precision);
        num2_destroy(&logarithm);
        num2_destroy(&e);
        num2_destroy(&product);
    }
    num2_destroy(&source);
    num2_destroy(&index);
    if (num2_is_valid(result) && num2_backend_of(&exponent)->kind == NUMBER2_COMPLEX &&
        num2_backend_of(&result)->kind != NUMBER2_COMPLEX) {
        number2_t combined = num2_create_from_parts(result, NUM2_ZERO);
        num2_destroy(&result);
        result = combined;
    }
    return result;
}

/* Integer powers preserve their branch; non-integral powers select the principal logarithm. */
number2_t num2_numeric_power(number2_t base, number2_t exponent)
{
    size_t p = num2_get_effective_prec_bits(base), q = num2_get_effective_prec_bits(exponent);
    if (q > p)
        p = q;
    if (num2_integer_storage(exponent) && num2_is_exact(base))
        return power_work(base, exponent, p);
    return refine_binary_result(base, exponent, p, power_work);
}

typedef struct {
    numr_t source;
    unsigned long degree;
} root_request_t;

static number2_t root_work(const void *context, size_t precision)
{
    const root_request_t *request = context;
    numf_t *owned = NULL;
    const numf_t *value = numr_float_operand(&request->source, precision, &owned);
    numf_t *root = value ? numf_root(value, request->degree, precision) : NULL;
    numf_free(owned);
    return num2_float_publish(root);
}

/* Root indices are exact real integers, even when carried by an ordinary finite or real-valued complex handle. */
static bool root_order(number2_t order, long *degree)
{
    if (!num2_is_integer(order) || !num2_is_real(order)) {
        errno = EDOM;
        return false;
    }
    bool valid;
    if (num2_integer_storage(order)) {
        valid = num2_to_long(order, degree);
    } else {
        number2_t real = num2_real_part(order), integer = {0};
        if (!num2_is_valid(real))
            return false;
        integer = num2_floor(real);
        num2_destroy(&real);
        if (!num2_is_valid(integer))
            return false;
        valid = num2_to_long(integer, degree);
        num2_destroy(&integer);
    }
    valid = valid && *degree > 1 && *degree <= INT_MAX;
    if (!valid)
        errno = EDOM;
    return valid;
}

/* Integer root indices select exact real root kernels or the ordinary principal complex power. */
number2_t num2_root(const number2_t number, const number2_t order)
{
    long degree;
    if (!num2_is_valid(number)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (!root_order(order, &degree))
        return (number2_t){0};
    if (degree == 2)
        return num2_sqrt(number);
    if (degree == 3)
        return num2_cubrt(number);
    size_t precision = num2_get_effective_prec_bits(number);
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend->kind == NUMBER2_COMPLEX && degree <= 100 && num2_is_real(number)) {
        const numc_t *value = num2_payload(&number);
        const numr_t *real = numc_component(value, NUMC_REAL);
        if (numr_sign(real) >= 0 && !numr_is_named(real)) {
            numr_t root = numr_root(real, (unsigned long)degree, precision), zero = {0};
            if (numr_kind(&root) == NUMR_INVALID)
                return (number2_t){0};
            zero = numr_with_precision(numc_component(value, NUMC_IMAGINARY), precision);
            numc_t *result = numr_kind(&zero) != NUMR_INVALID ? numc_take(&root, &zero) : NULL;
            numr_destroy(&root);
            numr_destroy(&zero);
            return num2_complex_publish(result);
        }
    }
    if (backend->kind != NUMBER2_COMPLEX && num2_sign(number) >= 0 && degree <= 100) {
        if (backend->kind == NUMBER2_FLOAT && !numf_is_named(num2_payload(&number)))
            return num2_float_publish(numf_root(num2_payload(&number), (unsigned long)degree, precision));
        if (num2_is_exact(number)) {
            numr_t source = num2_real_borrow(number);
            numr_t root = numr_root(&source, (unsigned long)degree, precision);
            return numr_kind(&root) != NUMR_INVALID ? num2_real_export(&root) : (number2_t){0};
        }
        root_request_t request = {num2_real_borrow(number), (unsigned long)degree};
        return num2_refine_math(&request, precision, root_work);
    }
    if (num2_is_zero(number)) {
        number2_t zero = num2_float_publish(numf_small(0, precision));
        if (backend->kind != NUMBER2_COMPLEX || !num2_is_valid(zero))
            return zero;
        number2_t result = num2_create_from_parts(zero, NUM2_ZERO);
        num2_destroy(&zero);
        return result;
    }
    number2_t exponent = num2_create_from_frac(1, degree);
    number2_t result = num2_is_valid(exponent) ?
        refine_binary_result(number, exponent, precision, power_work) : (number2_t){0};
    num2_destroy(&exponent);
    return result;
}
