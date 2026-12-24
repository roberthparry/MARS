/**
 * @file number2_error.c
 * @brief Owning error-function dispatch with source-preserving real enclosures and entire complex continuation.
 *
 * Every retry recaptures its original exact, named or stored finite source. The finite work kernel's
 * absolute radius is converted to the established integer endpoint decision; agreement between two
 * cancelled zeros cannot terminate the calculation. No public intermediate result or reference engine
 * supplies numerical digits. Only the final independent real or complex owner is published.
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

typedef struct {
    numr_t source;
    size_t precision;
    bool complement;
    size_t extra;
} error_request_t;

static void *error_workspace(void *context)
{
    const error_request_t *request = context;
    size_t extra = request->extra ? request->extra : 80;
    for (;;) {
        if (extra > SIZE_MAX - request->precision || !num2_precision_valid(request->precision + extra)) {
            errno = EOVERFLOW;
            return NULL;
        }
        size_t working = request->precision + extra;
        numf_t *owned = NULL, *rounded = NULL;
        const numf_t *input = numr_float_operand(&request->source, working, &owned);
        __int128 error;
        numf_t *approximation = input ? numf_error_work(input, request->complement, working,
                                                             request->precision, &error) : NULL;
        numf_free(owned);
        if (!approximation)
            return NULL;
        int status;
        if (error == INT64_MIN) {
            rounded = numf_with_precision(approximation, request->precision);
            status = rounded ? 1 : -1;
        } else {
            __int128 top = numf_top(approximation), allowance = error - top + working;
            status = top == INT64_MIN || allowance > UINT_MAX ? 0 :
                     numf_round_relative(approximation, allowance < 0 ? 0 : (unsigned)allowance,
                                          request->precision, &rounded);
        }
        numf_free(approximation);
        if (status < 0)
            return NULL;
        if (status > 0) {
            if (!numf_escape(&rounded)) {
                numf_free(rounded);
                return NULL;
            }
            return rounded;
        }
        if (extra > SIZE_MAX / 2) {
            errno = EOVERFLOW;
            return NULL;
        }
        extra *= 2;
    }
}

/* Finite scratch is absent from the discrete scalar limit entry's call frame. */
static __attribute__((noinline)) number2_t finite_error_family(const number2_t source, bool complement,
                                                              const number2_backend_t *backend)
{
    size_t extra = 80;
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&source);
        return num2_complex_publish(numc_error(numc_component(value, NUMC_REAL),
                                                numc_component(value, NUMC_IMAGINARY), complement,
                                                num2_get_effective_prec_bits(source)));
    }
    if (backend->kind == NUMBER2_FLOAT && !numf_is_named(num2_payload(&source))) {
        const numf_t *input = num2_payload(&source);
        numf_t *answer = NULL;
        numf_view_t view;
        if (!numf_borrow(input, &view))
            return (number2_t){0};
        if (!view.count)
            return num2_float_publish(complement ? numf_small(1, view.precision) :
                                                  numf_with_precision(input, view.precision));
        __int128 top = (__int128)view.scale + (view.count - 1) * 64 +
                       64u - (unsigned)__builtin_clzll(view.words[view.count - 1]);
        if (complement && top < -(__int128)view.precision - 3)
            return num2_float_publish(numf_small(1, view.precision));
        size_t threshold = view.precision + 1 - (view.precision + 1) / 4;
        unsigned limit = threshold > 1 ? 64u - (unsigned)__builtin_clzll(threshold - 1) : 0;
        /* x*x>=3*(p+1)/4 implies exp(-x*x)<2^(-p-1), since3/4>ln(2). */
        if ((!complement || view.negative) && top > 0 && 2 * (top - 1) >= limit) {
            return num2_float_publish(numf_small(complement ? 2 : view.negative ? -1 : 1, view.precision));
        }
        int status = numf_error_short(input, complement, view.precision, &answer);
        if (status)
            return num2_float_publish(answer);
        if (complement && !view.negative && top >= 3 && view.precision <= 128)
            extra = view.precision <= 16 ? 32 : 56;
    }
    error_request_t request = {num2_real_borrow(source), num2_get_effective_prec_bits(source), complement, extra};
    if (num2_is_zero(source))
        return num2_float_publish(complement ? numf_small(1, request.precision) :
                                              numr_float_copy(&request.source, request.precision));
    return num2_float_publish(numf_workspace_run(error_workspace, &request));
}

/* Publish one independent real or Cartesian owner after limit recognition or final finite rounding. */
static number2_t error_family(const number2_t source, bool complement)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    number2_t limit = {0};
    int limited = num2_special_limit(source, complement ? NUM2_LIMIT_ERFC : NUM2_LIMIT_ERF,
                                     num2_get_effective_prec_bits(source), &limit);
    return limited ? limited > 0 ? limit : (number2_t){0} : finite_error_family(source, complement, backend);
}

/* Evaluate the entire error function at the original source's effective precision. */
number2_t num2_erf(const number2_t number)
{
    return error_family(number, false);
}

/* Retain small real complements through direct tail evaluation rather than unit subtraction. */
number2_t num2_erfc(const number2_t number)
{
    return error_family(number, true);
}

typedef struct {
    numr_t source;
    size_t precision;
    bool complement;
    bool exact;
} inverse_request_t;

static void *inverse_workspace(void *context)
{
    const inverse_request_t *request = context;
    for (size_t extra = 80; extra <= 32768; extra *= 2) {
        if (request->precision > 65500 - extra)
            break;
        size_t working = request->precision + extra;
        numf_t *owned = NULL, *result = NULL;
        const numf_t *target = numr_float_operand(&request->source, working, &owned);
        int status = target ? numf_error_inverse_work(target, request->complement, request->exact,
                                                       working, request->precision, &result) : -1;
        numf_free(owned);
        if (status < 0)
            return NULL;
        if (status > 0) {
            if (!numf_escape(&result)) {
                numf_free(result);
                return NULL;
            }
            return result;
        }
    }
    errno = ERANGE;
    return NULL;
}

static number2_t inverse_family(const number2_t source, bool complement)
{
    const number2_backend_t *backend = num2_backend_of(&source);
    if (!backend) {
        errno = EINVAL;
        return (number2_t){0};
    }
    size_t precision = num2_get_effective_prec_bits(source);
    number2_t limit = {0};
    int limited = num2_special_limit(source, complement ? NUM2_LIMIT_ERFCINV : NUM2_LIMIT_ERFINV,
                                     precision, &limit);
    if (limited)
        return limited > 0 ? limit : (number2_t){0};
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&source);
        return num2_complex_publish(numc_error_inverse(numc_component(value, NUMC_REAL),
                                                       numc_component(value, NUMC_IMAGINARY),
                                                       complement, precision));
    }
    numr_t real = num2_real_borrow(source);
    bool exact = backend->kind == NUMBER2_FLOAT && !numf_is_named(num2_payload(&source));
    if (exact && precision <= 106) {
        numf_t *answer = NULL;
        int status = numf_error_inverse_short(num2_payload(&source), complement, precision, &answer);
        if (status)
            return status > 0 ? num2_float_publish(answer) : (number2_t){0};
    }
    inverse_request_t request = {real, precision, complement, exact};
    numf_t *answer = numf_workspace_run(inverse_workspace, &request);
    if (answer || errno != EDOM)
        return num2_float_publish(answer);
    numr_t zero = numr_from_exact(NUM2_ZERO);
    numc_t *result = numr_kind(&zero) ? numc_error_inverse(&real, &zero, complement, precision) : NULL;
    numr_destroy(&zero);
    return num2_complex_publish(result);
}

/* Invert the original erf source and promote real arguments beyond the finite real branch. */
number2_t num2_erfinv(const number2_t number)
{
    return inverse_family(number, false);
}

/* Retain small complementary probabilities through original-source inverse refinement. */
number2_t num2_erfcinv(const number2_t number)
{
    return inverse_family(number, true);
}
