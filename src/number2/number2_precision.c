/**
 * @file number2_precision.c
 * @brief Atomic default precision and representation-dispatched per-value precision controls.
 *
 * Exact integers and fractions retain every digit and report zero stored floating precision. Floating
 * owners supply their own query and transactional rounding methods. Ordinary values keep their stored
 * precision after default changes; immortal constants follow the new default and grow lazily as needed.
 * Effective precision gives exact inputs the current default policy.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdatomic.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"

static _Atomic size_t default_bits = 1024;

typedef struct {
    size_t (*get)(const void *);
    void *(*round)(const void *, size_t);
} precision_policy_t;

static size_t float_precision(const void *value)
{
    return numf_precision(value);
}

static void *float_round(const void *value, size_t bits)
{
    return numf_with_precision(value, bits);
}

static size_t complex_precision(const void *value)
{
    return numc_precision(value);
}

static void *complex_round(const void *value, size_t bits)
{
    return numc_with_precision(value, bits);
}

/* Precision has its own type-indexed policy, preserving the dense integer row's native ABI and stride. */
static const precision_policy_t policies[NUMBER2_KIND_COUNT] = {
    [NUMBER2_FLOAT]   = {float_precision, float_round},
    [NUMBER2_COMPLEX] = {complex_precision, complex_round},
};

/* Bound exponent and allocation arithmetic independently of the machine's available memory. */
bool num2_precision_valid(size_t bits)
{
    return bits && bits <= SIZE_MAX - 63 && bits <= (uint64_t)INT64_MAX / 4 &&
           (bits + 63) / 64 <= SIZE_MAX / sizeof(uint64_t) - 2;
}

static size_t digits_to_bits(size_t digits)
{
    long double bits = ceill((long double)digits * 3.321928094887362347870319429489390176L);
    if (!digits || bits > (long double)((uint64_t)INT64_MAX / 4)) {
        errno = EINVAL;
        return 0;
    }
    return (size_t)bits;
}

static size_t bits_to_digits(size_t bits)
{
    return (size_t)floorl((long double)bits * 0.301029995663981195213738894724493027L);
}

/* Decimal constant snapshots share the same significant-digit conversion as precision settings. */
number2_t num2_const_prec_digits(number2_t constant, size_t digits)
{
    size_t bits = digits ? digits_to_bits(digits) : num2_get_default_prec_bits();
    return bits ? num2_const_prec(constant, bits) : (number2_t){0};
}

/* Set the policy for future floating construction without mutating existing values. */
int num2_set_default_prec_bits(size_t bits)
{
    if (!num2_precision_valid(bits)) {
        errno = EINVAL;
        return -1;
    }
    atomic_store_explicit(&default_bits, bits, memory_order_relaxed);
    return 0;
}

/* Read one coherent process-wide binary precision value. */
size_t num2_get_default_prec_bits(void)
{
    return atomic_load_explicit(&default_bits, memory_order_relaxed);
}

/* Convert a decimal significant-digit budget before committing the default. */
int num2_set_default_prec_digits(size_t digits)
{
    size_t bits = digits_to_bits(digits);
    return bits ? num2_set_default_prec_bits(bits) : -1;
}

/* Report the guaranteed decimal significant-digit budget of the default binary precision. */
size_t num2_get_default_prec_digits(void)
{
    return bits_to_digits(num2_get_default_prec_bits());
}

/* Query storage precision through its concrete representation; exact values need no rounding budget. */
static size_t stored_precision(const number2_t *number, const number2_backend_t *backend)
{
    return backend && (unsigned)backend->kind < NUMBER2_KIND_COUNT && policies[backend->kind].get ?
        policies[backend->kind].get(num2_payload(number)) : 0;
}

/* Exact values have no stored finite precision; a finite owner supplies its concrete budget. */
size_t num2_get_prec_bits(number2_t number)
{
    return stored_precision(&number, num2_backend_of(&number));
}

/* Exact operands participate at the current default without losing exact storage. */
size_t num2_get_effective_prec_bits(number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    size_t stored = stored_precision(&number, backend);
    return !backend ? 0 : stored ? stored : num2_get_default_prec_bits();
}

/* Replace only after the concrete rounding operation succeeds. */
int num2_set_prec_bits(number2_t *number, size_t bits)
{
    const number2_backend_t *backend = num2_backend_of(number);
    if (!backend || !num2_precision_valid(bits) || num2_immortal_handle(number)) {
        errno = EINVAL;
        return -1;
    }
    if (backend->exact)
        return 0;
    if ((unsigned)backend->kind >= NUMBER2_KIND_COUNT || !policies[backend->kind].round) {
        errno = ENOTSUP;
        return -1;
    }
    void *payload = policies[backend->kind].round(num2_payload(number), bits);
    number2_t rounded = backend->kind == NUMBER2_FLOAT ? num2_float_publish(payload) : num2_wrap(payload, backend);
    if (!num2_is_valid(rounded))
        return -1;
    if (backend->kind == NUMBER2_FLOAT)
        rounded = num2_with_display(rounded, num2_display_override(*number));
    else if (!num2_scope_register(rounded)) {
        num2_destroy(&rounded);
        return -1;
    }
    num2_destroy(number);
    *number = rounded;
    return 0;
}

/* Use the same conversion as default precision and preserve the destination on failure. */
int num2_set_prec_digits(number2_t *number, size_t digits)
{
    size_t bits = digits_to_bits(digits);
    return bits ? num2_set_prec_bits(number, bits) : -1;
}

/* Exact values report no finite precision rather than an invented decimal budget. */
size_t num2_get_prec_digits(number2_t number)
{
    return bits_to_digits(num2_get_prec_bits(number));
}
