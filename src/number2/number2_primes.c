/**
 * @file number2_primes.c
 * @brief Integer primality evidence, neighbouring prime searches and complete factorisation.
 *
 * Seven strong witnesses establish deterministic primality for native words.
 * Larger candidates use documented probable-prime evidence without claiming a
 * proof. Complete factorisation retains only proven factors, with exact trial
 * fallback when bounded native Pollard searches do not split a composite.
 * The seven-witness 64-bit bound is recorded by Forisek and Jancina:
 * https://ceur-ws.org/Vol-1326/020-Forisek.pdf. No implementation is copied.
 */
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMZ_GCD_INTERNAL_ACCESS
#include "numz_gcd.h"

static uint64_t power_mod(uint64_t base, uint64_t exponent, uint64_t modulus)
{
    uint64_t result = 1;
    while (exponent) {
        if (exponent & 1)
            result = (uint64_t)((unsigned __int128)result * base % modulus);
        exponent >>= 1;
        if (exponent)
            base = (uint64_t)((unsigned __int128)base * base % modulus);
    }
    return result;
}

static bool word_prime(uint64_t value)
{
    if (value < 2)
        return false;
    if (!(value & 1))
        return value == 2;
    static const uint64_t witnesses[] = {2, 325, 9375, 28178, 450775, 9780504, 1795265022};
    unsigned twos = (unsigned)__builtin_ctzll(value - 1);
    uint64_t odd = (value - 1) >> twos;
    for (size_t i = 0; i < sizeof(witnesses) / sizeof(*witnesses); ++i) {
        uint64_t base = witnesses[i] % value;
        if (!base)
            continue;
        uint64_t x = power_mod(base, odd, value);
        if (x == 1 || x == value - 1)
            continue;
        bool passed = false;
        for (unsigned j = 1; j < twos; ++j) {
            x = (uint64_t)((unsigned __int128)x * x % value);
            if (x == value - 1) {
                passed = true;
                break;
            }
        }
        if (!passed)
            return false;
    }
    return true;
}

static int wide_probable(number2_t number)
{
    if (!num2_test_bit(number, 0))
        return 0;
    static const long witnesses[] = {
        2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53,
        59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127, 131
    };
    number2_t last = num2_add_long(number, -1), odd = {0};
    if (!num2_is_valid(last))
        return -1;
    size_t first = 0;
    while (!num2_word(&last, first))
        ++first;
    size_t twos = first * 64 + (unsigned)__builtin_ctzll(num2_word(&last, first));
    if (twos > LONG_MAX) {
        errno = EOVERFLOW;
        num2_destroy(&last);
        return -1;
    }
    odd = num2_shr(last, (long)twos);
    int result = num2_is_valid(odd) ? 1 : -1;
    for (size_t i = 0; result == 1 && i < sizeof(witnesses) / sizeof(*witnesses); ++i) {
        number2_t base = num2_create_from_long(witnesses[i]), x = num2_powmod(base, odd, number);
        num2_destroy(&base);
        if (!num2_is_valid(x)) {
            result = -1;
        } else if (!num2_is_one(x) && !num2_eq(x, last)) {
            bool passed = false;
            for (size_t j = 1; j < twos && num2_is_valid(x); ++j) {
                number2_t square = num2_mul(x, x), reduced = num2_mod(square, number);
                num2_destroy(&square);
                if (!num2_integer_take(&x, reduced)) {
                    result = -1;
                    break;
                }
                if (num2_eq(x, last)) {
                    passed = true;
                    break;
                }
                if (num2_is_one(x))
                    break;
            }
            if (!passed && result != -1)
                result = 0;
        }
        num2_destroy(&x);
    }
    num2_destroy(&odd);
    num2_destroy(&last);
    return result;
}

/* Report probable-prime evidence honestly when the candidate exceeds the deterministic word domain. */
bool num2_is_prime(const number2_t number)
{
    if (!num2_integer_storage(number) || num2_sign(number) <= 0)
        return false;
    return num2_word_count(&number) <= 1 ? word_prime(num2_word(&number, 0)) : wide_probable(number) == 1;
}

/* A successful probable-prime test is not promoted into a mathematical proof. */
number2_primality_t num2_prove_prime(const number2_t number)
{
    if (!num2_integer_storage(number))
        return NUMBER2_PRIMALITY_UNKNOWN;
    if (num2_sign(number) <= 0)
        return NUMBER2_PRIMALITY_COMPOSITE;
    if (num2_word_count(&number) <= 1)
        return word_prime(num2_word(&number, 0)) ? NUMBER2_PRIMALITY_PRIME : NUMBER2_PRIMALITY_COMPOSITE;
    return wide_probable(number) == 0 ? NUMBER2_PRIMALITY_COMPOSITE : NUMBER2_PRIMALITY_UNKNOWN;
}

/* Search strictly upwards, retaining the documented probable-prime policy for large candidates. */
number2_t num2_next_prime(const number2_t number)
{
    if (!num2_integer_storage(number))
        return (number2_t){0};
    number2_t two = num2_create_from_long(2);
    if (!num2_is_valid(two) || num2_lt(number, two))
        return two;
    num2_destroy(&two);
    number2_t candidate = num2_add_long(number, 1);
    if (num2_is_valid(candidate) && !num2_test_bit(candidate, 0) &&
        !(num2_word_count(&candidate) == 1 && num2_word(&candidate, 0) == 2)) {
        if (!num2_integer_take(&candidate, num2_add_long(candidate, 1)))
            num2_destroy(&candidate);
    }
    while (num2_is_valid(candidate)) {
        errno = 0;
        if (num2_is_prime(candidate))
            return candidate;
        if (errno || !num2_integer_take(&candidate, num2_add_long(candidate, 2)))
            break;
    }
    num2_destroy(&candidate);
    return (number2_t){0};
}

/* Search strictly downwards; two is the final admissible result. */
number2_t num2_prev_prime(const number2_t number)
{
    if (!num2_integer_storage(number))
        return (number2_t){0};
    number2_t two = num2_create_from_long(2);
    if (!num2_is_valid(two))
        return two;
    bool admissible = num2_gt(number, two);
    num2_destroy(&two);
    if (!admissible) {
        errno = EDOM;
        return (number2_t){0};
    }
    number2_t candidate = num2_add_long(number, -1);
    if (num2_is_valid(candidate) && !num2_test_bit(candidate, 0) &&
        !(num2_word_count(&candidate) == 1 && num2_word(&candidate, 0) == 2)) {
        if (!num2_integer_take(&candidate, num2_add_long(candidate, -1)))
            num2_destroy(&candidate);
    }
    while (num2_is_valid(candidate)) {
        errno = 0;
        if (num2_is_prime(candidate))
            return candidate;
        if (errno || !num2_integer_take(&candidate, num2_add_long(candidate, -2)))
            break;
    }
    num2_destroy(&candidate);
    return (number2_t){0};
}

static bool append(number2_factors_t *factors, number2_t prime, unsigned long exponent)
{
    size_t low = 0, high = factors->count;
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        int order = num2_cmp(factors->items[middle].prime, prime);
        if (order < 0)
            low = middle + 1;
        else
            high = middle;
    }
    if (low < factors->count && num2_eq(factors->items[low].prime, prime)) {
        if (factors->items[low].exponent > ULONG_MAX - exponent) {
            errno = EOVERFLOW;
            return false;
        }
        factors->items[low].exponent += exponent;
        return true;
    }
    if (factors->count >= SIZE_MAX / sizeof(*factors->items) - 1) {
        errno = EOVERFLOW;
        return false;
    }
    number2_t copy = num2_clone(prime);
    if (!num2_is_valid(copy))
        return false;
    number2_factor_t *items = realloc(factors->items, (factors->count + 1) * sizeof(*items));
    if (!items) {
        num2_destroy(&copy);
        return false;
    }
    factors->items = items;
    memmove(items + low + 1, items + low, (factors->count - low) * sizeof(*items));
    items[low] = (number2_factor_t){copy, exponent};
    ++factors->count;
    return true;
}

static uint64_t rho_step(uint64_t value, uint64_t constant, uint64_t modulus)
{
    return (uint64_t)(((unsigned __int128)value * value + constant) % modulus);
}

static uint64_t split_word(uint64_t number)
{
    if (!(number & 1))
        return 2;
    for (uint64_t seed = 1; seed <= 32; ++seed) {
        uint64_t x = 2, y = 2;
        for (size_t work = 0; work < 262144; ++work) {
            x = rho_step(x, seed, number);
            y = rho_step(rho_step(y, seed, number), seed, number);
            uint64_t divisor = numz_gcd_word(x > y ? x - y : y - x, number);
            if (divisor == number)
                break;
            if (divisor > 1)
                return divisor;
        }
    }
    for (uint64_t divisor = 3; divisor <= number / divisor; divisor += 2)
        if (number % divisor == 0)
            return divisor;
    return number;
}

static bool factor_word(number2_factors_t *factors, uint64_t number)
{
    if (number == 1)
        return true;
    if (word_prime(number)) {
        number2_t prime = num2_integer_from_words(&number, 1, false);
        bool ok = num2_is_valid(prime) && append(factors, prime, 1);
        num2_destroy(&prime);
        return ok;
    }
    uint64_t divisor = split_word(number);
    return factor_word(factors, divisor) && factor_word(factors, number / divisor);
}

/* Retain only complete, independently owned, mathematically proven prime factors. */
number2_factors_t *num2_factors(const number2_t number)
{
    if (!num2_integer_storage(number) || num2_sign(number) <= 0) {
        errno = EDOM;
        return NULL;
    }
    number2_factors_t *factors = calloc(1, sizeof(*factors));
    if (!factors)
        return NULL;
    number2_t remaining = num2_clone(number), divisor = num2_create_from_long(2);
    bool ok = num2_is_valid(remaining) && num2_is_valid(divisor);
    while (ok && !num2_is_one(remaining)) {
        if (num2_word_count(&remaining) <= 1) {
            ok = factor_word(factors, num2_word(&remaining, 0));
            break;
        }
        number2_t quotient = {0}, remainder = {0};
        ok = num2_divmod(remaining, divisor, &quotient, &remainder) == 0;
        if (ok && !num2_sign(remainder)) {
            ok = append(factors, divisor, 1);
            if (ok)
                ok = num2_integer_take(&remaining, num2_clone(quotient));
        } else if (ok && num2_lt(quotient, divisor)) {
            ok = append(factors, remaining, 1);
            num2_destroy(&quotient);
            num2_destroy(&remainder);
            break;
        } else if (ok) {
            long step = num2_word_count(&divisor) == 1 && num2_word(&divisor, 0) == 2 ? 1 : 2;
            ok = num2_integer_take(&divisor, num2_add_long(divisor, step));
        }
        num2_destroy(&quotient);
        num2_destroy(&remainder);
    }
    num2_destroy(&remaining);
    num2_destroy(&divisor);
    if (!ok) {
        num2_factors_free(factors);
        return NULL;
    }
    return factors;
}

/* Consume the result container and every owned prime handle. */
void num2_factors_free(number2_factors_t *factors)
{
    if (!factors)
        return;
    for (size_t i = 0; i < factors->count; ++i)
        num2_destroy(&factors->items[i].prime);
    free(factors->items);
    free(factors);
}
