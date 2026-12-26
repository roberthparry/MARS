/**
 * @file test_numz_modular_power.c
 * @brief Stateful differential and guarded-span checks for buffered modular exponentiation.
 *
 * Independent reference arithmetic checks signed bases, odd/even moduli,
 * arbitrary-width exponents and Montgomery carry boundaries. Poisoned scratch
 * and exact output aliases protect native kernels. Injected allocation failures
 * exercise final ownership and scope registration without weakening normal tests.
 * Fixed-width table selection and masked cancellation also receive direct
 * sentinel checks, including every table digit and maximal admissible products.
 * Binary-boundary moduli cover every final-word bit position, signed and oversized
 * bases, long exponent windows and result scopes independently of the historical seed.
 */
#include <errno.h>
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMZ_MODULAR_INTERNAL_ACCESS
#include "numz_modular.h"

static size_t assertions;
static uint64_t state = UINT64_C(0x951a432d1f7850c3);
static long allocation_budget = -1;

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);

/* Restrict only this executable's project allocation calls, preserving independent reference allocations. */
void *__wrap_malloc(size_t size)
{
    if (allocation_budget == 0) {
        errno = ENOMEM;
        return NULL;
    }
    if (allocation_budget > 0)
        --allocation_budget;
    return __real_malloc(size);
}

/* Scope bookkeeping uses the same deterministic failure budget as numerical payload storage. */
void *__wrap_calloc(size_t count, size_t size)
{
    if (allocation_budget == 0) {
        errno = ENOMEM;
        return NULL;
    }
    if (allocation_budget > 0)
        --allocation_budget;
    return __real_calloc(count, size);
}

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Modular power failure at assertion %zu, state %llx\n", assertions, (unsigned long long)state);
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

static number_t from_reference(mpz_srcptr value)
{
    uint64_t words[260];
    size_t count = mpz_size(value);
    require(count <= sizeof(words) / sizeof(*words));
    for (size_t i = 0; i < count; ++i)
        words[i] = mpz_getlimbn(value, (mp_size_t)i);
    number_t result = num_new();
    require(num_is_valid(result) && num_set_words(&result, words, count, mpz_sgn(value) < 0));
    return result;
}

static void equal(number_t value, mpz_srcptr reference)
{
    require(num_is_valid(value) && num_sign(value) == mpz_sgn(reference));
    size_t count = mpz_size(reference);
    require(num_word_count(&value) == count);
    for (size_t i = 0; i < count; ++i)
        require(num_word(&value, i) == mpz_getlimbn(reference, (mp_size_t)i));
}

static void check_pair_products(void)
{
    const uint64_t marker = UINT64_C(0x39a162dfe743850b);
    mpz_t a, b, m, radix, inverse_radix, expected, ordinary;
    mpz_inits(a, b, m, radix, inverse_radix, expected, ordinary, NULL);
    mpz_setbit(radix, 128);
    for (size_t sample = 0; sample < 3000; ++sample) {
        uint64_t modulus[2] = {random_word() | 1, random_word() | 1};
        if (!(sample % 7))
            modulus[0] = modulus[1] = UINT64_MAX;
        if (!(sample % 11))
            modulus[1] = 1;
        mpz_import(m, 2, -1, sizeof(*modulus), 0, 0, modulus);
        uint64_t raw[2] = {random_word(), random_word()};
        mpz_import(a, 2, -1, sizeof(*raw), 0, 0, raw);
        mpz_mod(a, a, m);
        raw[0] = random_word();
        raw[1] = random_word();
        mpz_import(b, 2, -1, sizeof(*raw), 0, 0, raw);
        mpz_mod(b, b, m);
        if (!(sample % 5)) {
            mpz_sub_ui(a, m, 1);
            mpz_set(b, a);
        }
        if (!(sample % 17))
            mpz_set_ui(a, 0);
        require(mpz_invert(inverse_radix, radix, m) != 0);
        mpz_mul(expected, a, b);
        mpz_mul(expected, expected, inverse_radix);
        mpz_mod(expected, expected, m);
        mpz_mul(ordinary, expected, inverse_radix);
        mpz_mod(ordinary, ordinary, m);
        uint64_t inverse = (3 * modulus[0]) ^ 2;
        for (unsigned i = 0; i < 4; ++i)
            inverse *= 2 - modulus[0] * inverse;
        for (unsigned alias = 0; alias < 3; ++alias) {
            uint64_t left[4] = {marker, mpz_getlimbn(a, 0), mpz_getlimbn(a, 1), marker};
            uint64_t right[4] = {marker, mpz_getlimbn(b, 0), mpz_getlimbn(b, 1), marker};
            uint64_t result[4] = {marker, marker, marker, marker};
            uint64_t *output = alias == 1 ? left + 1 : alias == 2 ? right + 1 : result + 1;
            numz_montgomery_pair(output, left + 1, right + 1, modulus, 0 - inverse);
            require(output[0] == mpz_getlimbn(expected, 0) && output[1] == mpz_getlimbn(expected, 1));
            numz_montgomery_pair_exit(output, output, modulus, 0 - inverse);
            require(output[0] == mpz_getlimbn(ordinary, 0) && output[1] == mpz_getlimbn(ordinary, 1));
            require(left[0] == marker && left[3] == marker && right[0] == marker && right[3] == marker &&
                    result[0] == marker && result[3] == marker);
        }
    }
    mpz_clears(a, b, m, radix, inverse_radix, expected, ordinary, NULL);
}

static void check_powers(void)
{
    const size_t widths[] = {1, 2, 3, 4, 7, 8, 15, 16, 17, 31, 32, 33, 64, 65, 128, 129};
    const uint64_t marker = UINT64_C(0x982fa30dcf5174be);
    mpz_t a, e, m, expected;
    mpz_inits(a, e, m, expected, NULL);
    for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
        size_t n = widths[width];
        for (size_t pattern = 0; pattern < 18; ++pattern) {
            size_t na = pattern % 3 ? n : 2 * n + 1;
            uint64_t base[260], modulus[129], exponent[17] = {0};
            for (size_t i = 0; i < na; ++i)
                base[i] = random_word();
            base[na - 1] |= 1;
            for (size_t i = 0; i < n; ++i)
                modulus[i] = pattern % 4 ? random_word() : UINT64_MAX;
            modulus[0] |= 1;
            modulus[n - 1] |= 1;
            if (pattern == 2)
                modulus[n - 1] = 1;
            if (n == 1 && modulus[0] == 1)
                modulus[0] = 3;
            mpz_import(a, na, -1, sizeof(*base), 0, 0, base);
            if (pattern & 1)
                mpz_neg(a, a);
            mpz_import(m, n, -1, sizeof(*modulus), 0, 0, modulus);
            mpz_set_ui(e, pattern);
            if (pattern >= 4)
                mpz_setbit(e, 65 + pattern);
            if (pattern == 9)
                mpz_setbit(e, 129);
            if (pattern >= 10) {
                static const unsigned exponent_bits[] = {63, 64, 127, 128, 511, 512, 513, 1024};
                unsigned bits = exponent_bits[pattern - 10];
                mpz_set_ui(e, 1);
                mpz_mul_2exp(e, e, bits);
                mpz_sub_ui(e, e, 1);
                /* Adjacent odd windows, word-boundary zero runs and isolated final bits. */
                if (pattern & 1) {
                    mpz_clrbit(e, bits / 2);
                    mpz_clrbit(e, bits / 2 + 1);
                    mpz_clrbit(e, bits - 2);
                }
            }
            size_t ne = mpz_size(e);
            for (size_t i = 0; i < ne; ++i)
                exponent[i] = mpz_getlimbn(e, (mp_size_t)i);
            mpz_powm(expected, a, e, m);
            size_t words = numz_powmod_storage_words(na, n);
            require(words != SIZE_MAX);
            uint64_t *scratch = malloc((words + 2) * sizeof(*scratch));
            uint64_t *output = malloc((n + 2) * sizeof(*output));
            require(scratch != NULL && output != NULL);
            for (size_t i = 0; i < words + 2; ++i)
                scratch[i] = marker;
            for (size_t i = 0; i < n + 2; ++i)
                output[i] = marker;
            size_t count = numz_powmod_odd_words(output + 1, base, na, (pattern & 1) != 0,
                                                  exponent, ne, modulus, n, scratch + 1);
            require(count == mpz_size(expected));
            for (size_t i = 0; i < count; ++i)
                require(output[i + 1] == mpz_getlimbn(expected, (mp_size_t)i));
            require(scratch[0] == marker && scratch[words + 1] == marker &&
                    output[0] == marker && output[n + 1] == marker);
            number_t aa = from_reference(a), ee = from_reference(e), mm = from_reference(m);
            number_t result = num_powmod(aa, ee, mm);
            equal(result, expected);
            num_destroy(&result);
            equal(aa, a);
            equal(ee, e);
            equal(mm, m);
            num_destroy(&aa);
            num_destroy(&ee);
            num_destroy(&mm);
            free(output);
            free(scratch);
        }
    }
    require(numz_powmod_storage_words(SIZE_MAX, 2) == SIZE_MAX);
    require(numz_powmod_storage_words(1, SIZE_MAX) == SIZE_MAX);
    mpz_clears(a, e, m, expected, NULL);
}

static void check_failures(void)
{
    mpz_t a, m, e, expected;
    mpz_inits(a, m, e, expected, NULL);
    mpz_setbit(a, 4095);
    mpz_add_ui(a, a, 37);
    mpz_setbit(m, 2047);
    mpz_add_ui(m, m, 93);
    mpz_set_ui(e, 37);
    mpz_powm(expected, a, e, m);
    number_t aa = from_reference(a), mm = from_reference(m), ee = from_reference(e);
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        bool succeeded = false;
        for (long budget = 0; budget < 10 && !succeeded; ++budget) {
            num_scope_t *scope = scoped ? num_scope_enter() : NULL;
            require(!scoped || scope);
            allocation_budget = budget;
            number_t result = num_powmod(aa, ee, mm);
            allocation_budget = -1;
            succeeded = num_is_valid(result);
            if (succeeded) {
                equal(result, expected);
                if (scope)
                    result = num_scope_detach(result);
            }
            if (scope)
                num_scope_leave(&scope);
            num_destroy(&result);
            equal(aa, a);
            equal(mm, m);
            equal(ee, e);
        }
        require(succeeded);
    }
    num_destroy(&aa);
    num_destroy(&ee);
    num_destroy(&mm);
    mpz_clears(a, m, e, expected, NULL);
}

static void check_power_selection(void)
{
    uint64_t powers[64 * 19 + 2], before[64 * 19 + 2], output[22];
    const uint64_t sentinel = UINT64_C(0xa217674bb9531151);
    for (size_t count = 1; count <= 19; ++count) {
        for (unsigned entries = 1; entries <= 64; entries *= 2) {
            powers[0] = powers[(size_t)entries * count + 1] = sentinel;
            for (size_t i = 0; i < (size_t)entries * count; ++i)
                powers[i + 1] = i % 7 ? UINT64_C(0x371f4b905de34729) * (i + 1) : 0;
            memcpy(before, powers, ((size_t)entries * count + 2) * sizeof(*powers));
            for (unsigned digit = 0; digit < entries; ++digit) {
                for (size_t alignment = 0; alignment < 2; ++alignment) {
                    memset(output, 0x91, sizeof(output));
                    output[alignment + count] = sentinel;
                    numz_montgomery_select(output + alignment, powers + 1, count, entries, digit);
                    require(!memcmp(output + alignment, powers + 1 + (size_t)digit * count,
                                    count * sizeof(*output)));
                    require(output[alignment + count] == sentinel);
                    if (alignment)
                        require(output[0] == UINT64_C(0x9191919191919191));
                    require(!memcmp(before, powers, ((size_t)entries * count + 2) * sizeof(*powers)));
                }
            }
        }
    }
}

static void check_reduction(void (*reduce)(uint64_t *, uint64_t *, const uint64_t *, size_t, uint64_t), bool relaxed)
{
    mpz_t modulus, radix, bound, product, inverse, expected, actual;
    mpz_inits(modulus, radix, bound, product, inverse, expected, actual, NULL);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x10451);
    const uint64_t sentinel = UINT64_C(0xa217674bb9531151);
    for (size_t count = 1; count <= 19; ++count) {
        for (unsigned width = 0; width < (relaxed ? 4u : 2u); ++width) {
            unsigned shortfall = width < 2 ? width : width == 2 ? 31 : 63;
            mpz_urandomb(modulus, random, count * 64 - shortfall);
            mpz_setbit(modulus, count * 64 - shortfall - 1);
            mpz_setbit(modulus, 0);
            if (mpz_cmp_ui(modulus, 1) == 0) mpz_setbit(modulus, 1);
            mpz_set_ui(radix, 1);
            mpz_mul_2exp(radix, radix, count * 64);
            mpz_mul(bound, radix, relaxed ? radix : modulus);
            require(mpz_invert(inverse, radix, modulus) != 0);
            for (unsigned pattern = 0; pattern < (relaxed ? 40u : 9u); ++pattern) {
                if (pattern < 2)
                    mpz_set_ui(product, pattern);
                else if (pattern == 2)
                    mpz_sub_ui(product, modulus, 1);
                else if (pattern == 3)
                    mpz_set(product, modulus);
                else if (pattern == 4) {
                    mpz_mul(product, modulus, modulus);
                    mpz_sub_ui(product, product, 1);
                } else if (pattern == 5)
                    mpz_sub_ui(product, bound, 1);
                else
                    mpz_urandomm(product, random, bound);
                mpz_mul(expected, product, inverse);
                mpz_mod(expected, expected, modulus);
                uint64_t input[42] = {0}, m[22], before[22], output[22];
                size_t used;
                mpz_export(input + 1, &used, -1, sizeof(*input), 0, 0, product);
                mpz_export(m + 1, &used, -1, sizeof(*m), 0, 0, modulus);
                require(used == count);
                uint64_t low_inverse = 1;
                for (unsigned i = 0; i < 6; ++i)
                    low_inverse *= 2 - m[1] * low_inverse;
                input[0] = input[2 * count + 2] = sentinel;
                m[0] = m[count + 1] = sentinel;
                output[0] = output[count + 1] = sentinel;
                memcpy(before, m, (count + 2) * sizeof(*m));
                reduce(output + 1, input + 1, m + 1, count, 0 - low_inverse);
                if (relaxed) {
                    mpz_import(actual, count, -1, sizeof *output, 0, 0, output + 1);
                    require(mpz_cmp(actual, radix) < 0);
                    mpz_mod(actual, actual, modulus);
                    require(mpz_cmp(actual, expected) == 0);
                } else {
                    for (size_t i = 0; i < count; ++i)
                        require(output[i + 1] == mpz_getlimbn(expected, (mp_size_t)i));
                }
                require(input[0] == sentinel && input[2 * count + 2] == sentinel);
                require(output[0] == sentinel && output[count + 1] == sentinel);
                require(!memcmp(before, m, (count + 2) * sizeof(*m)));
            }
        }
    }
    gmp_randclear(random);
    mpz_clears(modulus, radix, bound, product, inverse, expected, actual, NULL);
}

/* Sparse public moduli retain both endpoint coefficients and every intervening carry. */
static void check_sparse_powers(void)
{
    static const size_t widths[] = {3, 4, 8, 9, 17, 33, 64};
    mpz_t base, modulus, exponent, expected;
    mpz_inits(base, modulus, exponent, expected, NULL);
    for (size_t width = 0; width < sizeof widths / sizeof *widths; ++width) {
        size_t count = widths[width];
        for (unsigned pattern = 0; pattern < 8; ++pattern) {
            uint64_t words[count];
            for (size_t i = 0; i < count; ++i) words[i] = random_word();
            mpz_import(base, count, -1, sizeof *words, 0, 0, words);
            if (pattern & 1) mpz_neg(base, base);
            memset(words, 0, sizeof words);
            words[0] = pattern & 2 ? UINT64_MAX : 131;
            words[count - 1] = pattern & 4 ? UINT64_MAX : UINT64_C(1) << (pattern * 9 % 64);
            mpz_import(modulus, count, -1, sizeof *words, 0, 0, words);
            mpz_set_ui(exponent, 1);
            mpz_mul_2exp(exponent, exponent, pattern < 4 ? 129 : 513);
            mpz_sub_ui(exponent, exponent, 1);
            mpz_powm(expected, base, exponent, modulus);
            number_t a = from_reference(base), e = from_reference(exponent), m = from_reference(modulus);
            number_t result = num_powmod(a, e, m);
            equal(result, expected);
            equal(a, base); equal(e, exponent); equal(m, modulus);
            num_destroy(&result); num_destroy(&a); num_destroy(&e); num_destroy(&m);
        }
    }
    static const uint64_t small[] = {1, 2, 3, 5, 131, 65537, UINT32_MAX, UINT64_MAX};
    for (size_t width = 0; width < sizeof widths / sizeof *widths; ++width) {
        size_t count = widths[width];
        for (size_t pattern = 0; pattern < sizeof small / sizeof *small; ++pattern) {
            uint64_t words[count];
            for (size_t i = 0; i < count; ++i) words[i] = random_word();
            words[0] |= 1; words[count - 1] |= 1;
            mpz_import(modulus, count, -1, sizeof *words, 0, 0, words);
            mpz_import(base, 1, -1, sizeof *small, 0, 0, small + pattern);
            mpz_set_ui(exponent, 1);
            mpz_mul_2exp(exponent, exponent, 513);
            mpz_sub_ui(exponent, exponent, 1);
            mpz_powm(expected, base, exponent, modulus);
            number_t a = from_reference(base), e = from_reference(exponent), m = from_reference(modulus);
            number_t result = num_powmod(a, e, m);
            equal(result, expected);
            equal(a, base); equal(e, exponent); equal(m, modulus);
            num_destroy(&result); num_destroy(&a); num_destroy(&e); num_destroy(&m);
        }
    }
    mpz_clears(base, modulus, exponent, expected, NULL);
}

/* Complete binary-boundary moduli exercise both folds and ordinary base conversion at every word boundary. */
static void check_binary_boundaries(void)
{
    static const size_t counts[] = {3, 4, 8, 9, 17, 33};
    mpz_t modulus, base, exponent, expected;
    mpz_inits(modulus, base, exponent, expected, NULL);
    for (size_t length = 0; length < sizeof counts / sizeof *counts; ++length) {
        for (unsigned last = 1; last <= 64; ++last) {
            size_t bits = 64 * (counts[length] - 1) + last;
            mpz_set_ui(modulus, 1);
            mpz_mul_2exp(modulus, modulus, bits);
            mpz_sub_ui(modulus, modulus, 1);
            for (unsigned pattern = 0; pattern < 9; ++pattern) {
                if (pattern < 4) mpz_set_ui(base, pattern == 3 ? 131 : pattern);
                else if (pattern < 7) {
                    mpz_set(base, modulus);
                    if (pattern == 4) mpz_sub_ui(base, base, 1);
                    if (pattern == 6) mpz_add_ui(base, base, 1);
                } else {
                    mpz_mul_2exp(base, modulus, bits + 65);
                    mpz_add_ui(base, base, pattern == 7 ? 2 : 131);
                }
                if (pattern & 1) mpz_neg(base, base);
                for (unsigned power = 0; power < 5; ++power) {
                    mpz_set_ui(exponent, power == 2 ? 37 : power == 0 ? 0 : 1);
                    if (power >= 3) {
                        mpz_mul_2exp(exponent, exponent, power == 3 ? 129 : 513);
                        mpz_sub_ui(exponent, exponent, 1);
                    }
                    mpz_powm(expected, base, exponent, modulus);
                    NUM_SCOPE(scope);
                    number_t a = from_reference(base), e = from_reference(exponent), m = from_reference(modulus);
                    number_t result = num_powmod(a, e, m);
                    equal(result, expected);
                    equal(a, base); equal(e, exponent); equal(m, modulus);
                }
            }
        }
    }
    mpz_clears(modulus, base, exponent, expected, NULL);
}

/* Run dedicated carry, span and ownership fixtures before the existing sequence and README checks. */
int main(void)
{
    check_pair_products();
    check_power_selection();
    check_reduction(numz_montgomery_reduce, false);
    check_reduction(numz_montgomery_reduce_relaxed, true);
#if defined(MARS_NUMZ_TEST_NATIVE)
    check_reduction(numz_montgomery_reduce_baseline, false);
    __builtin_cpu_init();
    if (__builtin_cpu_supports("bmi2") && __builtin_cpu_supports("adx")) {
        check_reduction(numz_montgomery_reduce_adx, false);
        check_reduction(numz_montgomery_reduce_relaxed_adx, true);
    }
#endif
    check_powers();
    check_failures();
    check_sparse_powers();
    check_binary_boundaries();
    printf("PASS buffered modular powers: %zu assertions\n", assertions);
    return 0;
}
