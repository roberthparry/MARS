/**
 * @file numc_sinc.c
 * @brief Native Cartesian sinc work with independent original-source component refinement.
 *
 * This first complex prototype covers1/64<=|Re(z)|<2 and1/64<=|Im(z)|<1/2. The denominator
 * stays separated from zero. Circular reduction, bounded hyperbolic growth, source capture and
 * quotient reconstruction receive a conservative absolute component budget; component endpoint
 * agreement decides acceptance. The public coordinator selects real-valued axes separately; wider continuation remains unfinished.
 */
#include <errno.h>
#include <limits.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

typedef struct {
    const numr_t *source[2];
    size_t precision;
} request_t;

static int attempt(const request_t *request, size_t working, numc_t **result)
{
    numf_t *owned[2] = {0}, *angle[2] = {0}, *sine[2] = {0}, *value[2] = {0}, *rounded[2] = {0};
    const numf_t *pi = numf_constant_borrow(NUMF_CONST_PI, working + 32);
    int status = -1;
    if (!pi)
        goto finish;
    const __int128 upper[] = {1, -1};
    for (unsigned c = 0; c < 2; ++c) {
        const numf_t *captured = numr_float_operand(request->source[c], working + 32, owned + c);
        if (!captured)
            goto finish;
        __int128 top = numf_top(captured);
        if (top < -5 || top > upper[c]) {
            errno = ERANGE;
            goto finish;
        }
        angle[c] = numf_binary(pi, captured, NUMF_MULTIPLY, working);
        if (!angle[c])
            goto finish;
    }
    if (!numc_elementary_work_parts(angle[0], angle[1], NUMF_SIN, working, sine, sine + 1))
        goto finish;
    const numf_t *numerator[2] = {sine[0], sine[1]}, *denominator[2] = {angle[0], angle[1]};
    if (!numc_quotient_work_parts(numerator, denominator, working, value))
        goto finish;
    /* Here |pi*Re(z)|<8, |pi*Im(z)|<2, exp(|Im(pi*z)|)<8 and |pi*z|>2^-6.
     * Circular reduction, entire work factors, Cartesian products and the quotient contribute
     * fewer than2^(64+2*bit_length(working)) absolute working ulps in either output component.
     * This deliberately wider budget includes original-coordinate and pi capture uncertainty. */
    unsigned length = 64u - (unsigned)__builtin_clzll(working);
    for (unsigned c = 0; c < 2; ++c) {
        __int128 top = numf_top(value[c]);
        __int128 radius = 64 + 2 * length - top;
        status = top == INT64_MIN || radius > UINT_MAX ? 0 :
            numf_round_relative(value[c], radius < 0 ? 0 : (unsigned)radius,
                                request->precision, rounded + c);
        if (status <= 0)
            goto finish;
    }
    *result = numc_capture_floats(rounded[0], rounded[1]);
    status = *result ? 1 : -1;
finish:
    numf_clear(owned, 2);
    numf_clear(angle, 2);
    numf_clear(sine, 2);
    numf_clear(value, 2);
    numf_clear(rounded, 2);
    return status;
}

static void *evaluate(void *context)
{
    const request_t *request = context;
    for (size_t extra = 112; extra <= 28672; extra *= 2) {
        size_t working = request->precision + extra;
        if (working > 65504) {
            errno = ERANGE;
            return NULL;
        }
        numc_t *value = NULL;
        int status = attempt(request, working, &value);
        if (status < 0)
            return NULL;
        if (status > 0)
            return value;
    }
    errno = ERANGE;
    return NULL;
}

/* Retain independently typed original coordinates until the complete component enclosure succeeds. */
numc_t *numc_sinc(const numr_t *real, const numr_t *imaginary, size_t precision)
{
    if (numr_kind(real) == NUMR_INVALID || numr_kind(imaginary) == NUMR_INVALID ||
        !num2_precision_valid(precision)) {
        errno = EINVAL;
        return NULL;
    }
    request_t request = {.source = {real, imaginary}, .precision = precision};
    return numf_workspace_run(evaluate, &request);
}
