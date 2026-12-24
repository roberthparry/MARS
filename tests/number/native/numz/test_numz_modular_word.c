/**
 * @file test_numz_modular_word.c
 * @brief Exact native modular inverse checks against independent small and arbitrary-width references.
 *
 * Exhaustive small operands exercise odd/even moduli and absent inverses. Large
 * boundary and random words also pass through public dispatch with both signs.
 * Failed kernel calls retain sentinels; no private owning layout is inspected.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_MODULAR_INTERNAL_ACCESS
#include "numz_modular.h"

static size_t assertions;
static uint64_t state = UINT64_C(0x71304d92a5f6cb8e);

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Word modular inverse failure after %zu assertions\n", assertions);
        exit(1);
    }
}

static uint64_t random_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static bool small_reference(long value, long modulus, uint64_t *result)
{
    if (!modulus)
        return false;
    long a = value % modulus, b = modulus, x = 1, y = 0;
    while (b) {
        long quotient = a / b, remainder = a % b, next = x - quotient * y;
        a = b;
        b = remainder;
        x = y;
        y = next;
    }
    if (a != 1)
        return false;
    x %= modulus;
    *result = (uint64_t)(x < 0 ? x + modulus : x);
    return true;
}

static void check_large(uint64_t value, uint64_t modulus, mpz_ptr a, mpz_ptr m, mpz_ptr expected)
{
    mpz_import(a, 1, -1, sizeof(value), 0, 0, &value);
    mpz_import(m, 1, -1, sizeof(modulus), 0, 0, &modulus);
    bool exists = modulus && mpz_invert(expected, a, m);
    uint64_t actual = UINT64_C(0xe49a70265318bcdf);
    require(numz_modinv_word(value, modulus, &actual) == exists);
    require(exists ? actual == mpz_get_ui(expected) : actual == UINT64_C(0xe49a70265318bcdf));
    for (unsigned signs = 0; signs < 4; ++signs) {
        number2_t left = num2_new(), right = num2_new();
        require(num2_set_words(&left, &value, value != 0, signs & 1));
        require(num2_set_words(&right, &modulus, modulus != 0, signs & 2));
        number2_t result = num2_modinv(left, right);
        require(num2_is_valid(result) == exists);
        if (exists) {
            uint64_t want = mpz_get_ui(expected);
            if ((signs & 1) && want)
                want = modulus - want;
            require(num2_sign(result) >= 0 && num2_word_count(&result) == (want != 0));
            require(num2_word(&result, 0) == want);
        }
        num2_destroy(&result);
        num2_destroy(&left);
        num2_destroy(&right);
    }
}

/* Check kernel transactions and public signed residues without sharing the implementation algorithm. */
int main(void)
{
    for (long modulus = 0; modulus <= 512; ++modulus) {
        for (long value = 0; value <= 1024; ++value) {
            uint64_t wanted = 0, actual = UINT64_C(0xf15e706cba24938d);
            bool expected = small_reference(value, modulus, &wanted);
            require(numz_modinv_word((uint64_t)value, (uint64_t)modulus, &actual) == expected);
            require(expected ? actual == wanted : actual == UINT64_C(0xf15e706cba24938d));
        }
    }
    require(!numz_modinv_word(1, 7, NULL));
    mpz_t a, m, expected;
    mpz_inits(a, m, expected, NULL);
    const uint64_t boundaries[] = {0, 1, 2, 3, 4, (UINT64_C(1) << 63) - 1,
                                   UINT64_C(1) << 63, UINT64_MAX - 1, UINT64_MAX};
    for (size_t i = 0; i < sizeof(boundaries) / sizeof(*boundaries); ++i)
        for (size_t j = 0; j < sizeof(boundaries) / sizeof(*boundaries); ++j)
            check_large(boundaries[i], boundaries[j], a, m, expected);
    for (size_t i = 0; i < 20000; ++i)
        check_large(random_word(), random_word(), a, m, expected);
    mpz_clears(a, m, expected, NULL);
    printf("PASS exact word modular inverse: %zu assertions; odd/even moduli and signed dispatch\n", assertions);
    return 0;
}
