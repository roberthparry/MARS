/**
 * @file number2_modular.c
 * @brief Exact LCM, Bezout coefficients, modular inverses and modular powers.
 *
 * Extended reduction reuses verified GCD batches and caller-owned word buffers,
 * materialising only final results. Odd-modulus powers reuse scaled residue buffers
 * and cancel low words instead of dividing at every bit. Even moduli retain the
 * exact division-based path without creating unreduced large powers.
 * Multi-result ownership is committed only after all independent results exist.
 */
#include <errno.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMZ_MODULAR_INTERNAL_ACCESS
#include "numz_modular.h"
#define MARS_NUMZ_GCD_INTERNAL_ACCESS
#include "numz_gcd.h"
#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"
#define MARS_NUMZ_MULTIPLY_INTERNAL_ACCESS
#include "numz_multiply.h"

static bool same_output(number2_t *a, number2_t *b)
{
    return a == b || (num2_payload(a) && num2_payload(a) == num2_payload(b));
}

/* Select bounded concrete products while retaining exact divide-before-multiply behaviour at every width. */
number2_t num2_lcm(const number2_t a, const number2_t b)
{
    if (!num2_integer_storage(a) || !num2_integer_storage(b))
        return (number2_t){0};
    return numz_lcm_owned(a, b);
}

/* Borrow integer spans and materialise only the non-negative residue, without an owning quotient. */
number2_t num2_mod(const number2_t number, const number2_t modulus)
{
    if (!num2_integer_storage(number) || !num2_integer_storage(modulus)) {
        errno = EDOM;
        return (number2_t){0};
    }
    return numz_mod_owned(number, modulus);
}

static bool reduce_coefficient(number2_t a, number2_t b, uint64_t *storage, size_t na, size_t nb,
                                number2_t *gcd, number2_t *coefficient)
{
    size_t count = na > nb ? na : nb, stride = 2 * count + 2;
    for (size_t i = 0; i < na; ++i)
        storage[i] = num2_word(&a, i);
    for (size_t i = 0; i < nb; ++i)
        storage[stride + i] = num2_word(&b, i);
    numz_gcdext_view_t view = numz_gcdext_magnitudes(storage, na, nb);
    if (!gcd && (view.gcd_count != 1 || view.gcd[0] != 1)) {
        errno = EDOM;
        return false;
    }
    bool negative = view.negative != (num2_sign(a) < 0);
    if (gcd) {
        *gcd = num2_integer_from_words(view.gcd, view.gcd_count, false);
    } else if (negative && view.coefficient_count) {
        uint64_t *modulus = storage + 9 * stride, *difference = modulus + stride;
        for (size_t i = 0; i < nb; ++i)
            modulus[i] = num2_word(&b, i);
        bool sign;
        view.coefficient_count = numz_multiply_difference(difference, modulus, nb,
                                                          view.coefficient, view.coefficient_count, &sign);
        view.coefficient = difference;
        negative = false;
    }
    *coefficient = num2_integer_from_words(view.coefficient, view.coefficient_count, negative);
    return (!gcd || num2_is_valid(*gcd)) && num2_is_valid(*coefficient);
}

/* Small reductions use bounded automatic storage; wider inputs allocate one shared workspace. */
static bool extended_coefficient(number2_t a, number2_t b, number2_t *gcd, number2_t *coefficient)
{
    size_t na = num2_word_count(&a), nb = num2_word_count(&b), count = na > nb ? na : nb;
    if (count <= 1) {
        numz_gcdext_word_t result = numz_gcdext_word(num2_word(&a, 0), num2_word(&b, 0));
        if (!gcd && result.gcd != 1) {
            errno = EDOM;
            return false;
        }
        if (gcd)
            *gcd = num2_integer_from_u128(result.gcd, false);
        *coefficient = num2_integer_from_u128(result.coefficient, result.negative != (num2_sign(a) < 0));
        return (!gcd || num2_is_valid(*gcd)) && num2_is_valid(*coefficient);
    }
    size_t required = numz_gcdext_storage_words(count);
    if (required == SIZE_MAX) {
        errno = EOVERFLOW;
        return false;
    }
    uint64_t small[198];
    uint64_t *storage = required <= sizeof(small) / sizeof(*small) ? small : malloc(required * sizeof(*storage));
    if (!storage)
        return false;
    bool ok = reduce_coefficient(a, b, storage, na, nb, gcd, coefficient);
    if (storage != small)
        free(storage);
    return ok;
}

/* The word-input identity needs only one double-width product and one exact bounded division. */
static number2_t word_second_coefficient(number2_t a, number2_t b, number2_t gcd, number2_t x)
{
    __uint128_t product = (__uint128_t)num2_word(&a, 0) * num2_word(&x, 0);
    uint64_t g = num2_word(&gcd, 0), divisor = num2_word(&b, 0);
    bool negative_product = (num2_sign(a) < 0) != (num2_sign(x) < 0);
    bool negative = !negative_product && product > g;
    __uint128_t numerator = negative_product ? product + g : (negative ? product - g : g - product);
    uint64_t high = (uint64_t)(numerator >> 64), low = (uint64_t)numerator;
    uint64_t magnitude = high ? numz_divide_digit(high, low, divisor).quotient : low / divisor;
    return num2_integer_from_u128(magnitude, negative != (num2_sign(b) < 0));
}

/* Compute the complete extended Euclidean transaction before touching caller-owned outputs. */
int num2_gcdext(const number2_t a, const number2_t b,
               number2_t *gcd_out, number2_t *x_out, number2_t *y_out)
{
    if (!gcd_out || !x_out || !y_out || !num2_integer_storage(a) || !num2_integer_storage(b) ||
        same_output(gcd_out, x_out) || same_output(gcd_out, y_out) || same_output(x_out, y_out)) {
        errno = EINVAL;
        return -1;
    }
    number2_t gcd = {0}, x = {0}, y = {0};
    bool ok = extended_coefficient(a, b, &gcd, &x);
    if (ok && num2_sign(b) && num2_word_count(&a) <= 1 && num2_word_count(&b) == 1) {
        y = word_second_coefficient(a, b, gcd, x);
        ok = num2_is_valid(y);
    } else if (ok && num2_sign(b)) {
        number2_t product = num2_mul(a, x), difference = num2_sub(gcd, product), remainder = {0};
        ok = num2_is_valid(difference) && num2_divmod(difference, b, &y, &remainder) == 0;
        num2_destroy(&product);
        num2_destroy(&difference);
        num2_destroy(&remainder);
    } else if (ok) {
        y = num2_new();
        ok = num2_is_valid(y);
    }
    if (!ok) {
        num2_destroy(&gcd);
        num2_destroy(&x);
        num2_destroy(&y);
        return -1;
    }
    num2_destroy(gcd_out);
    num2_destroy(x_out);
    num2_destroy(y_out);
    *gcd_out = gcd;
    *x_out = x;
    *y_out = y;
    return 0;
}

/* An inverse exists precisely when extended GCD produces one. */
number2_t num2_modinv(const number2_t number, const number2_t modulus)
{
    if (!num2_integer_storage(number) || !num2_integer_storage(modulus) || !num2_sign(modulus)) {
        errno = EDOM;
        return (number2_t){0};
    }
    if (num2_word_count(&number) <= 1 && num2_word_count(&modulus) == 1) {
        uint64_t m = num2_word(&modulus, 0), inverse;
        if (!numz_modinv_word(num2_word(&number, 0), m, &inverse)) {
            errno = EDOM;
            return (number2_t){0};
        }
        if (inverse && num2_sign(number) < 0)
            inverse = m - inverse;
        return num2_integer_from_u128(inverse, false);
    }
    number2_t result = {0};
    if (!extended_coefficient(number, modulus, NULL, &result))
        num2_destroy(&result);
    return result;
}

static number2_t word_powmod(number2_t reduced, number2_t exponent, uint64_t modulus)
{
    uint64_t base = num2_word(&reduced, 0), result = 1 % modulus;
    size_t bits = num2_bit_length(exponent);
    for (size_t i = 0; i < bits; ++i) {
        if (num2_test_bit(exponent, i))
            result = (uint64_t)((unsigned __int128)result * base % modulus);
        if (i + 1 < bits)
            base = (uint64_t)((unsigned __int128)base * base % modulus);
    }
    return num2_integer_from_words(&result, 1, false);
}

static bool multiply_reduce(number2_t *result, number2_t a, number2_t b, number2_t modulus)
{
    number2_t product = num2_mul(a, b), reduced = num2_mod(product, modulus);
    num2_destroy(&product);
    return num2_integer_take(result, reduced);
}

static number2_t powmod_division(number2_t base, number2_t exponent, number2_t modulus)
{
    number2_t reduced = num2_mod(base, modulus);
    if (!num2_is_valid(reduced))
        return reduced;
    if (num2_word_count(&modulus) == 1) {
        number2_t result = word_powmod(reduced, exponent, num2_word(&modulus, 0));
        num2_destroy(&reduced);
        return result;
    }
    number2_t result = num2_create_from_long(1);
    size_t bits = num2_bit_length(exponent);
    bool ok = num2_is_valid(result);
    for (size_t i = 0; ok && i < bits; ++i) {
        if (num2_test_bit(exponent, i))
            ok = multiply_reduce(&result, result, reduced, modulus);
        if (ok && i + 1 < bits)
            ok = multiply_reduce(&reduced, reduced, reduced, modulus);
    }
    num2_destroy(&reduced);
    if (!ok)
        num2_destroy(&result);
    return result;
}

/* Select the reduction family once, retaining exact even-modulus behaviour and arbitrary-width exponents. */
number2_t num2_powmod(const number2_t base, const number2_t exponent, const number2_t modulus)
{
    static number2_t (*const methods[2])(number2_t, number2_t, number2_t) = {
        [0] = powmod_division,
        [1] = numz_powmod_odd_owned,
    };
    if (!num2_integer_storage(base) || !num2_integer_storage(exponent) || !num2_integer_storage(modulus) ||
        num2_sign(exponent) < 0 || num2_sign(modulus) <= 0) {
        errno = EDOM;
        return (number2_t){0};
    }
    return methods[num2_word(&modulus, 0) & 1](base, exponent, modulus);
}
