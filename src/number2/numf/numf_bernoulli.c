/**
 * @file numf_bernoulli.c
 * @brief Exact Stirling coefficients and immutable, precision-aware finite generations.
 *
 * A small exact integer seed table and independent Bernoulli numerator recovery provide exact fractions.
 * Later, small finite requests use an enclosed factorial/zeta formula without constructing an
 * unnecessarily large rational. Both paths share native evaluation and preserve process-lifetime
 * cache owners; finite gamma-family consumers never receive mutable storage.
 */
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMF_ARITHMETIC_INTERNAL_ACCESS
#include "numf_arithmetic.h"
#define MARS_NUMF_MATHS_INTERNAL_ACCESS
#include "numf_maths.h"

typedef struct _coefficient_generation_t {
    numf_t *value;
    size_t precision;
    struct _coefficient_generation_t *previous;
} coefficient_generation_t;

typedef struct {
    number2_t coefficient;
    coefficient_generation_t *finite;
} bernoulli_entry_t;

static pthread_mutex_t coefficient_lock = PTHREAD_MUTEX_INITIALIZER;
static bernoulli_entry_t *coefficients;
static size_t coefficient_capacity;

/* Only prime divisors of the theorem's denominator contribute; small native candidates are exact. */
static bool include_prime(number2_t *denominator, size_t prime)
{
    number2_t candidate = num2_create_from_long((long)prime);
    if (!num2_is_valid(candidate))
        return false;
    errno = 0;
    bool included = num2_is_prime(candidate);
    if (!included && errno) {
        num2_destroy(&candidate);
        return false;
    }
    number2_t next = included ? num2_mul(*denominator, candidate) : (number2_t){0};
    num2_destroy(&candidate);
    if (included) {
        num2_destroy(denominator);
        *denominator = next;
    }
    return num2_is_valid(*denominator);
}

static number2_t bernoulli_denominator(size_t degree)
{
    number2_t result = num2_clone(NUM2_ONE);
    for (size_t divisor = 1; num2_is_valid(result) && divisor <= degree / divisor; ++divisor) {
        if (degree % divisor)
            continue;
        size_t paired = degree / divisor;
        if (!include_prime(&result, divisor + 1) ||
            (paired != divisor && !include_prime(&result, paired + 1))) {
            num2_destroy(&result);
            break;
        }
    }
    return result;
}

/* For U=2^q and the first K with floor(U/K^degree)=0, the omitted tail is below
 * 1+K/(degree-1) grid units. At most K-2 preceding quotients each lose less than one.
 * Therefore 0<=U*zeta(degree)-sum<K+ceil(K/(degree-1)). */
static number2_t zeta_lower(size_t degree, size_t precision, uint64_t *radius)
{
    number2_t unit = num2_shl(NUM2_ONE, (long)precision);
    number2_t sum = num2_is_valid(unit) ? num2_clone(unit) : (number2_t){0};
    if (!num2_is_valid(sum)) {
        num2_destroy(&unit);
        return sum;
    }
    bool finished = false;
    for (unsigned long base = 2; base < LONG_MAX; ++base) {
        number2_t argument = num2_create_from_long((long)base);
        number2_t power = num2_is_valid(argument) ? num2_pow_int(argument, degree) : (number2_t){0};
        number2_t quotient = {0}, remainder = {0};
        bool valid = num2_is_valid(power) && !num2_divmod(unit, power, &quotient, &remainder);
        num2_destroy(&argument);
        num2_destroy(&power);
        num2_destroy(&remainder);
        bool done = valid && num2_is_zero(quotient);
        number2_t next = valid ? num2_add(sum, quotient) : (number2_t){0};
        num2_destroy(&quotient);
        num2_destroy(&sum);
        sum = next;
        if (!num2_is_valid(sum))
            break;
        if (done) {
            *radius = base + (base + degree - 2) / (degree - 1);
            finished = true;
            break;
        }
    }
    num2_destroy(&unit);
    if (num2_is_valid(sum) && !finished) {
        num2_destroy(&sum);
        errno = EOVERFLOW;
    }
    return sum;
}

static numf_t *power_unsigned(const numf_t *base, unsigned long exponent, size_t precision)
{
    numf_t *result = numf_small(1, precision), *factor = numf_with_precision(base, precision);
    if (!result || !factor)
        goto failure;
    while (result && factor && exponent) {
        if ((exponent & 1) && !numf_replace(&result, numf_binary(result, factor, NUMF_MULTIPLY, precision)))
            goto failure;
        exponent >>= 1;
        if (exponent && !numf_replace(&factor, numf_binary(factor, factor, NUMF_MULTIPLY, precision)))
            goto failure;
    }
    numf_free(factor);
    return result;
failure:
    numf_free(result);
    numf_free(factor);
    return NULL;
}

/* Factorial and multiplier are exact, positive integers. The positive even zeta enclosure
 * contributes at most zeta_radius grid units; repeated squaring and pi capture contribute O(n) ulps. */
static numf_t *bernoulli_magnitude(size_t index, number2_t factorial, number2_t multiplier,
                                  size_t precision, unsigned *radius)
{
    size_t degree = 2 * index;
    uint64_t zeta_radius = 0;
    number2_t sum = zeta_lower(degree, precision, &zeta_radius);
    const numf_t *pi = num2_is_valid(sum) ? numf_constant_borrow(NUMF_CONST_2PI, precision) : NULL;
    numf_t *v[5] = {pi ? power_unsigned(pi, degree, precision) : NULL};
    v[1] = v[0] ? numf_from_fraction(sum, NUM2_ONE, precision) : NULL;
    if (v[1])
        v[1] = numf_scaled_take(v[1], -(int64_t)precision, false);
    v[2] = v[1] ? numf_from_fraction(factorial, NUM2_ONE, precision) : NULL;
    v[3] = v[2] ? numf_from_fraction(multiplier, NUM2_ONE, precision) : NULL;
    if (v[3] && numf_replace(v + 1, numf_binary(v[1], v[2], NUMF_MULTIPLY, precision)) &&
        numf_replace(v + 1, numf_binary(v[1], v[3], NUMF_MULTIPLY, precision))) {
        v[1] = numf_scaled_take(v[1], 1, false);
        v[4] = v[1] ? numf_binary(v[1], v[0], NUMF_DIVIDE, precision) : NULL;
    }
    num2_destroy(&sum);
    numf_t *result = v[4];
    v[4] = NULL;
    numf_clear(v, 5);
    if (result) {
        unsigned __int128 allowance = (unsigned __int128)8 * degree + (unsigned __int128)2 * zeta_radius + 64;
        *radius = 2;
        while (allowance) {
            ++*radius;
            allowance >>= 1;
        }
    }
    return result;
}

typedef struct {
    number2_t factorial;
    number2_t denominator;
    number2_t numerator;
    size_t index;
    size_t precision;
} recovery_request_t;

static void *recover_work(void *context)
{
    recovery_request_t *request = context;
    size_t precision = request->precision;
    for (;;) {
        unsigned radius = 0;
        numf_t *v[3] = {bernoulli_magnitude(request->index, request->factorial,
                                          request->denominator, precision, &radius)};
        if (!v[0])
            return NULL;
        __int128 error = numf_top(v[0]) - precision + radius;
        number2_t integer = numf_nearest_integer(v[0]);
        v[1] = num2_is_valid(integer) ? numf_from_fraction(integer, NUM2_ONE, precision) : NULL;
        v[2] = v[1] ? numf_binary(v[0], v[1], NUMF_SUBTRACT, precision) : NULL;
        bool valid = v[2] != NULL;
        bool accepted = valid && error < -2 && numf_top(v[2]) <= -2;
        numf_clear(v, 3);
        if (accepted) {
            request->numerator = integer;
            return request;
        }
        num2_destroy(&integer);
        if (!valid)
            return NULL;
        if (precision > SIZE_MAX - 64 || !num2_precision_valid(precision + 64)) {
            errno = EOVERFLOW;
            return NULL;
        }
        precision += 64;
    }
}

typedef struct {
    number2_t factorial;
    numf_t *value;
    size_t index;
    size_t precision;
} finite_request_t;

/* |c_n| = 2*(2n-2)!*zeta(2n)/(2*pi)^(2n). Endpoints, rather than matching approximations,
 * decide its rounding. The initial work radius includes zeta truncation and every rounded operation. */
static void *finite_work(void *context)
{
    finite_request_t *request = context;
    if (request->precision > SIZE_MAX - 32) {
        errno = EOVERFLOW;
        return NULL;
    }
    size_t precision = request->precision + 32;
    for (;;) {
        unsigned radius = 0;
        numf_t *value = bernoulli_magnitude(request->index, request->factorial, NUM2_ONE, precision, &radius);
        numf_t *rounded = NULL;
        int status = value ? numf_round_relative(value, radius, request->precision, &rounded) : -1;
        numf_free(value);
        if (status > 0) {
            request->value = numf_scaled_take(rounded, 0, !(request->index & 1));
            if (request->value && !numf_escape(&request->value)) {
                numf_free(request->value);
                request->value = NULL;
            }
            return request->value ? request : NULL;
        }
        if (status < 0)
            return NULL;
        if (precision > SIZE_MAX - 64 || !num2_precision_valid(precision + 64)) {
            errno = EOVERFLOW;
            return NULL;
        }
        precision += 64;
    }
}

static numf_t *finite_recovery(size_t index, size_t precision)
{
    finite_request_t request = {.factorial = num2_factorial(2 * index - 2),
                                .index = index, .precision = precision};
    bool success = num2_is_valid(request.factorial) && numf_workspace_run(finite_work, &request);
    num2_destroy(&request.factorial);
    return success ? request.value : NULL;
}

/* Recover an exact numerator before forming the final reduced Stirling coefficient. */
static number2_t stirling_recovery(size_t index)
{
    if (index < 32 || index > (size_t)INT_MAX / 2) {
        errno = EINVAL;
        return (number2_t){0};
    }
    number2_t factorial = num2_factorial(2 * index);
    number2_t denominator = num2_is_valid(factorial) ? bernoulli_denominator(2 * index) : (number2_t){0};
    if (!num2_is_valid(factorial) || !num2_is_valid(denominator)) {
        num2_destroy(&factorial);
        num2_destroy(&denominator);
        return (number2_t){0};
    }
    size_t fbits = num2_bit_length(factorial), dbits = num2_bit_length(denominator);
    unsigned __int128 budget = (unsigned __int128)fbits + dbits + 66;
    if (budget < 5 * (unsigned __int128)index ||
        budget - 5 * (unsigned __int128)index > LONG_MAX) {
        num2_destroy(&factorial);
        num2_destroy(&denominator);
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    size_t precision = (size_t)(budget - 5 * (unsigned __int128)index);
    if (!num2_precision_valid(precision)) {
        num2_destroy(&factorial);
        num2_destroy(&denominator);
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    recovery_request_t request = {.factorial = factorial, .denominator = denominator,
                                  .index = index, .precision = precision};
    bool success = numf_workspace_run(recover_work, &request) != NULL;
    number2_t scaled = success ? num2_mul_long(denominator, 2 * index) : (number2_t){0};
    number2_t divisor = num2_is_valid(scaled) ? num2_mul_long(scaled, 2 * index - 1) : (number2_t){0};
    number2_t numerator = success ? (index & 1 ? num2_clone(request.numerator) : num2_neg(request.numerator)) :
                                   (number2_t){0};
    number2_t result = num2_is_valid(numerator) && num2_is_valid(divisor) ? num2_div(numerator, divisor) :
                                                                                         (number2_t){0};
    num2_destroy(&factorial);
    num2_destroy(&denominator);
    num2_destroy(&scaled);
    num2_destroy(&divisor);
    num2_destroy(&request.numerator);
    num2_destroy(&numerator);
    return result;
}

typedef struct {
    uint64_t numerator[3];
    uint64_t denominator;
} stirling_seed_t;

/* Generated by tools/generate_numf_stirling.c using an independent exact difference recurrence.
 * Magnitudes are least-significant-first; the coefficient at order n has sign (-1)^(n-1). */
static const stirling_seed_t stirling_seeds[31] = {
    [ 0] = {{UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(          12)},
    [ 1] = {{UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(         360)},
    [ 2] = {{UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(        1260)},
    [ 3] = {{UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(        1680)},
    [ 4] = {{UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(        1188)},
    [ 5] = {{UINT64_C(0x00000000000002b3), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(      360360)},
    [ 6] = {{UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(         156)},
    [ 7] = {{UINT64_C(0x0000000000000e21), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(      122400)},
    [ 8] = {{UINT64_C(0x000000000000ab5b), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(      244188)},
    [ 9] = {{UINT64_C(0x000000000002aa13), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(      125400)},
    [10] = {{UINT64_C(0x0000000000012f73), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(        5796)},
    [11] = {{UINT64_C(0x000000000e16a13b), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(     1506960)},
    [12] = {{UINT64_C(0x00000000000a0a0b), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(         300)},
    [13] = {{UINT64_C(0x00000000ca39b773), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(       93960)},
    [14] = {{UINT64_C(0x0000019134d4ece1), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(     2492028)},
    [15] = {{UINT64_C(0x00000702f7579541), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(      505920)},
    [16] = {{UINT64_C(0x000000234dc64fcf), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(         396)},
    [17] = {{UINT64_C(0x6d32a00d9fb1c9fd), UINT64_C(0x0000000000000001), UINT64_C(0x0000000000000000)}, UINT64_C(  2418179400)},
    [18] = {{UINT64_C(0x00008c40dc8c82ed), UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)}, UINT64_C(         444)},
    [19] = {{UINT64_C(0x274025326e284f03), UINT64_C(0x000000000000000e), UINT64_C(0x0000000000000000)}, UINT64_C(    21106800)},
    [20] = {{UINT64_C(0x6797b1522cd66903), UINT64_C(0x0000000000000052), UINT64_C(0x0000000000000000)}, UINT64_C(     3109932)},
    [21] = {{UINT64_C(0x2aed98ac0799e88d), UINT64_C(0x0000000000000089), UINT64_C(0x0000000000000000)}, UINT64_C(      118680)},
    [22] = {{UINT64_C(0xcfe957e13e3a8c5f), UINT64_C(0x000000000000057d), UINT64_C(0x0000000000000000)}, UINT64_C(       25380)},
    [23] = {{UINT64_C(0xf3642920c21b3e7b), UINT64_C(0x00000000121ffd5d), UINT64_C(0x0000000000000000)}, UINT64_C(   104700960)},
    [24] = {{UINT64_C(0x31e1f3009f996f9d), UINT64_C(0x000000000010614c), UINT64_C(0x0000000000000000)}, UINT64_C(        6468)},
    [25] = {{UINT64_C(0xefa9abed27d1a4e1), UINT64_C(0x00000000c721989a), UINT64_C(0x0000000000000000)}, UINT64_C(      324360)},
    [26] = {{UINT64_C(0xc7eda8fe2a855f53), UINT64_C(0x0000016fec9cc680), UINT64_C(0x0000000000000000)}, UINT64_C(     2283876)},
    [27] = {{UINT64_C(0xfe7e0a7c3d7e975b), UINT64_C(0x000011769ea96ec5), UINT64_C(0x0000000000000000)}, UINT64_C(      382800)},
    [28] = {{UINT64_C(0x8631fc84c1a6eff9), UINT64_C(0x00008fa21b800578), UINT64_C(0x0000000000000000)}, UINT64_C(       40356)},
    [29] = {{UINT64_C(0x5047daa8a7e64393), UINT64_C(0x3fcd77896a343f43), UINT64_C(0x0000000000000df3)}, UINT64_C(201025024200)},
    [30] = {{UINT64_C(0x51554e0b6b0765f9), UINT64_C(0x004c6b68c0f21744), UINT64_C(0x0000000000000000)}, UINT64_C(         732)},
};

static number2_t seeded_coefficient(size_t index)
{
    const stirling_seed_t *seed = stirling_seeds + index - 1;
    number2_t numerator = num2_integer_from_words(seed->numerator, 3, !(index & 1));
    number2_t denominator = num2_is_valid(numerator) ?
        num2_integer_from_words(&seed->denominator, 1, false) : (number2_t){0};
    number2_t result = num2_is_valid(denominator) ? num2_div(numerator, denominator) : (number2_t){0};
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    return result;
}

/* Exact orders are independent. A request never constructs an earlier prefix merely to reach
 * one later coefficient. Zeroed spare entries can safely own finite generations before exact recovery. */
static bool reserve_coefficients(size_t index)
{
    if (index <= coefficient_capacity)
        return true;
    size_t capacity = coefficient_capacity ? coefficient_capacity : 16;
    while (capacity < index && capacity <= SIZE_MAX / 2)
        capacity *= 2;
    if (capacity < index || capacity > SIZE_MAX / sizeof(*coefficients)) {
        errno = EOVERFLOW;
        return false;
    }
    bernoulli_entry_t *next = realloc(coefficients, capacity * sizeof(*next));
    if (!next)
        return false;
    memset(next + coefficient_capacity, 0, (capacity - coefficient_capacity) * sizeof(*next));
    coefficients = next;
    coefficient_capacity = capacity;
    return true;
}

/* The caller holds coefficient_lock throughout construction and generation selection. */
static number2_t coefficient_locked(size_t index)
{
    if (!reserve_coefficients(index))
        return (number2_t){0};
    bernoulli_entry_t *entry = coefficients + index - 1;
    if (!num2_is_valid(entry->coefficient)) {
        number2_t coefficient = index <= 31 ? seeded_coefficient(index) : stirling_recovery(index);
        if (num2_is_valid(coefficient))
            entry->coefficient = num2_scope_detach(coefficient);
    }
    return entry->coefficient;
}

/* Expose only an independent coefficient owner to the independent developer reference. */
number2_t numf_stirling_coefficient(size_t index)
{
    if (!index || index > (size_t)INT_MAX / 2) {
        errno = index ? EOVERFLOW : EINVAL;
        return (number2_t){0};
    }
    pthread_mutex_lock(&coefficient_lock);
    number2_t value = coefficient_locked(index);
    pthread_mutex_unlock(&coefficient_lock);
    return num2_is_valid(value) ? num2_clone(value) : (number2_t){0};
}

/* Coefficients retain immutable precision generations, avoiding the same large quotient on every call. */
const numf_t *numf_stirling_borrow(size_t index, size_t precision)
{
    pthread_mutex_lock(&coefficient_lock);
    if (!reserve_coefficients(index)) {
        pthread_mutex_unlock(&coefficient_lock);
        return NULL;
    }
    coefficient_generation_t *old = coefficients[index - 1].finite;
    if (old && old->precision >= precision) {
        pthread_mutex_unlock(&coefficient_lock);
        return old->value;
    }
    size_t working = precision;
    if (old && old->precision <= SIZE_MAX / 2 && old->precision * 2 > working &&
        num2_precision_valid(old->precision * 2))
        working = old->precision * 2;
    numf_t *value = NULL;
    if (index >= 32 && working < 4 * index) {
        value = finite_recovery(index, working);
    } else {
        number2_t exact = coefficient_locked(index);
        if (num2_is_valid(exact)) {
            numr_t rational = num2_real_borrow(exact);
            value = numr_float_copy(&rational, working);
        }
    }
    if (value && !numf_escape(&value)) {
        numf_free(value);
        value = NULL;
    }
    coefficient_generation_t *generation = value ? malloc(sizeof(*generation)) : NULL;
    if (!generation) {
        numf_free(value);
        pthread_mutex_unlock(&coefficient_lock);
        return NULL;
    }
    *generation = (coefficient_generation_t){value, working, old};
    coefficients[index - 1].finite = generation;
    pthread_mutex_unlock(&coefficient_lock);
    return value;
}
