/**
 * @file number2_observations.c
 * @brief Representation-dispatched sign, binary exponent and floating-significand observations.
 *
 * Queries borrow original integer, rational and finite storage. Fractions compare aligned leading
 * words without constructing shifted integers; finite significands retain their canonical odd form.
 * Complex observations borrow their independently typed real component without copying its owner.
 * Named floating values retain their normal growing-snapshot policy. No precision default or host
 * rounding mode changes, and ordinary immutable observations require no numerical allocations.
 */
#include <errno.h>
#include <limits.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

typedef struct {
    long (*exponent)(number2_t);
    size_t (*bits)(const void *);
    bool (*mantissa)(const void *, uint64_t *);
} observation_policy_t;

static unsigned high_bits(uint64_t word)
{
    return 64u - (unsigned)__builtin_clzll(word);
}

static long bounded_exponent(__int128 exponent)
{
    if (exponent < LONG_MIN || exponent > LONG_MAX) {
        errno = EOVERFLOW;
        return 0;
    }
    return (long)exponent;
}

static long integer_exponent(number2_t number)
{
    number2_integer_view_t view;
    if (!num2_integer_borrow(&number, &view) || !view.count) return 0;
    return bounded_exponent((__int128)(view.count - 1) * 64 + high_bits(view.words[view.count - 1]) - 1);
}

static long rational_exponent(number2_t number)
{
    numq_view_t view;
    if (!numq_borrow(num2_payload(&number), &view) || !view.numerator_count) return 0;
    __int128 difference = ((__int128)view.numerator_count - view.denominator_count) * 64 +
        high_bits(view.numerator[view.numerator_count - 1]) -
        high_bits(view.denominator[view.denominator_count - 1]);
    if (difference < INT64_MIN || difference > INT64_MAX) {
        errno = EOVERFLOW;
        return 0;
    }
    numf_view_t numerator = {.words = view.numerator, .count = view.numerator_count};
    numf_view_t denominator = {.words = view.denominator, .count = view.denominator_count,
                               .scale = (int64_t)difference};
    return bounded_exponent(difference - (numf_order_views(&numerator, &denominator) < 0));
}

static long float_exponent(number2_t number)
{
    numf_view_t view;
    if (!numf_borrow(num2_payload(&number), &view) || !view.count) return 0;
    return bounded_exponent((__int128)view.scale + (__int128)(view.count - 1) * 64 +
                              high_bits(view.words[view.count - 1]) - 1);
}

static size_t no_bits(const void *value)
{
    (void)value;
    return 0;
}

static bool no_mantissa(const void *value, uint64_t *mantissa)
{
    (void)value; (void)mantissa;
    return false;
}

static size_t float_bits(const void *value)
{
    return numf_significand_bits(value);
}

static bool float_mantissa(const void *value, uint64_t *mantissa)
{
    return numf_significand_u64(value, mantissa);
}

static long complex_exponent(number2_t number)
{
    const numc_t *value = num2_payload(&number);
    return numc_is_real(value) ?
        num2_get_exponent2(numr_borrow_number(numc_component(value, NUMC_REAL))) : 0;
}

static size_t complex_bits(const void *value)
{
    return num2_get_mantissa_bits(numr_borrow_number(numc_component(value, NUMC_REAL)));
}

static bool complex_mantissa(const void *value, uint64_t *mantissa)
{
    return num2_get_mantissa_u64(numr_borrow_number(numc_component(value, NUMC_REAL)), mantissa);
}

static const observation_policy_t policies[NUMBER2_KIND_COUNT] = {
    [NUMBER2_INTEGER]  = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_U16]      = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_I16]      = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_U32]      = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_I32]      = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_U64]      = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_I64]      = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_U128]     = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_I128]     = {integer_exponent,  no_bits,      no_mantissa},
    [NUMBER2_RATIONAL] = {rational_exponent, no_bits,      no_mantissa},
    [NUMBER2_FLOAT]    = {float_exponent,    float_bits,   float_mantissa},
    [NUMBER2_COMPLEX]  = {complex_exponent,  complex_bits, complex_mantissa},
};

/* Preserve the existing numerical-sign rules with the corresponding short-return query signature. */
short num2_get_sign(const number2_t number)
{
    return (short)num2_sign(number);
}

/* Observe original storage through one representation policy, without a precision-losing conversion. */
long num2_get_exponent2(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    return backend ? policies[backend->kind].exponent(number) : 0;
}

/* Canonical significand width remains distinct from a value's selected precision capacity. */
size_t num2_get_mantissa_bits(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) return 0;
    const void *payload = backend->primitive ? NULL : num2_payload(&number);
    return policies[backend->kind].bits(payload);
}

/* Failed or inapplicable queries preserve the caller's output word. */
bool num2_get_mantissa_u64(const number2_t number, uint64_t *mantissa)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend || !mantissa) return false;
    const void *payload = backend->primitive ? NULL : num2_payload(&number);
    return policies[backend->kind].mantissa(payload, mantissa);
}
