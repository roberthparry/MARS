/**
 * @file test_numz_binomial.c
 * @brief Differential, guarded-span and ownership checks for buffered binomial products.
 *
 * Independent reference coefficients cover signs, symmetry, denominator-size
 * boundaries and recursive multiplication. Poisoned scratch, output sentinels
 * and injected allocation failures exercise exact spans and transactional ownership.
 * These stateful fixtures remain executable C and run before README examples.
 */
#include <errno.h>
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_PRODUCTS_INTERNAL_ACCESS
#include "numz_products.h"

static size_t assertions;
static uint64_t state = UINT64_C(0x43905b8c21f965ad);
static long allocation_budget = -1;

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);

/* Leave independent shared-library reference allocations outside this executable's failure injection. */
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

/* Scope registration participates in the same deterministic allocation-failure transaction. */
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
        fprintf(stderr, "Binomial failure at assertion %zu, state %llx\n", assertions, (unsigned long long)state);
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

static number2_t from_reference(mpz_srcptr value)
{
    size_t count = mpz_size(value);
    uint64_t *words = malloc((count + 1) * sizeof(*words));
    require(words != NULL);
    for (size_t i = 0; i < count; ++i)
        words[i] = mpz_getlimbn(value, (mp_size_t)i);
    number2_t result = num2_new();
    require(num2_is_valid(result) && num2_set_words(&result, words, count, mpz_sgn(value) < 0));
    free(words);
    return result;
}

static void equal(number2_t value, mpz_srcptr reference)
{
    require(num2_is_valid(value) && num2_sign(value) == mpz_sgn(reference));
    size_t count = mpz_size(reference);
    require(num2_word_count(&value) == count);
    for (size_t i = 0; i < count; ++i)
        require(num2_word(&value, i) == mpz_getlimbn(reference, (mp_size_t)i));
}

static void check_case(mpz_srcptr upper, unsigned long lower, bool raw)
{
    mpz_t expected;
    mpz_init(expected);
    mpz_bin_ui(expected, upper, lower);
    number2_t n = from_reference(upper), k = num2_create_from_long((long)lower);
    number2_t result = num2_binomial(n, k);
    equal(result, expected);
    equal(n, upper);
    num2_destroy(&result);
    num2_destroy(&n);
    num2_destroy(&k);
    if (raw && lower && mpz_sgn(upper) > 0 && mpz_cmp_ui(upper, lower) >= 0) {
        const uint64_t marker = UINT64_C(0x4261a96d7843b50f);
        size_t count = mpz_size(upper), capacity = count * lower;
        size_t required = numz_binomial_storage_words(count, lower);
        require(required != SIZE_MAX);
        uint64_t *storage = malloc((count + capacity + required + 4) * sizeof(*storage));
        require(storage != NULL);
        memset(storage, 0xa5, (count + capacity + required + 4) * sizeof(*storage));
        uint64_t *output = storage + count + 1, *workspace = output + capacity + 2;
        for (size_t i = 0; i < count; ++i)
            storage[i] = mpz_getlimbn(upper, (mp_size_t)i);
        output[-1] = output[capacity] = workspace[-1] = workspace[required] = marker;
        size_t used = numz_binomial_words(output, storage, count, lower, workspace);
        require(used == mpz_size(expected));
        for (size_t i = 0; i < used; ++i)
            require(output[i] == mpz_getlimbn(expected, (mp_size_t)i));
        require(output[-1] == marker && output[capacity] == marker &&
                workspace[-1] == marker && workspace[required] == marker);
        for (size_t i = 0; i < count; ++i)
            require(storage[i] == mpz_getlimbn(upper, (mp_size_t)i));
        free(storage);
    }
    mpz_clear(expected);
}

static void check_coefficients(void)
{
    static const size_t widths[] = {1, 2, 3, 4, 7, 8, 15, 16, 31, 32, 64};
    static const unsigned long lowers[] = {0, 1, 2, 3, 4, 5, 7, 8, 15, 16, 20, 21, 31, 32, 37, 63, 64,
                                           65, 100, 127, 128, 129, 255, 256, 257};
    uint64_t words[64];
    mpz_t upper;
    mpz_init(upper);
    for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
        size_t count = widths[width];
        for (unsigned pattern = 0; pattern < 3; ++pattern) {
            for (size_t i = 0; i < count; ++i)
                words[i] = pattern == 1 ? UINT64_MAX : (pattern == 2 ? 0 : random_word());
            words[count - 1] |= UINT64_C(1) << 63;
            mpz_import(upper, count, -1, sizeof(*words), 0, 0, words);
            for (size_t i = 0; i < sizeof(lowers) / sizeof(*lowers); ++i) {
                check_case(upper, lowers[i], true);
                mpz_neg(upper, upper);
                check_case(upper, lowers[i], false);
                mpz_neg(upper, upper);
            }
        }
    }
    for (long n = -32; n <= 100; ++n) {
        mpz_set_si(upper, n);
        for (unsigned long k = 0; k <= 102; ++k)
            check_case(upper, k, true);
    }
    for (unsigned bit = 64; bit <= 256; bit += 64) {
        mpz_set_ui(upper, 1);
        mpz_mul_2exp(upper, upper, bit);
        number2_t n = from_reference(upper);
        for (long delta = 0; delta < 4; ++delta) {
            mpz_t lower, expected;
            mpz_inits(lower, expected, NULL);
            mpz_sub_ui(lower, upper, (unsigned long)delta);
            mpz_bin_ui(expected, upper, (unsigned long)delta);
            number2_t k = from_reference(lower), result = num2_binomial(n, k);
            equal(result, expected);
            num2_destroy(&result);
            num2_destroy(&k);
            mpz_clears(lower, expected, NULL);
        }
        num2_destroy(&n);
    }
    require(numz_binomial_storage_words(0, 1) == SIZE_MAX);
    require(numz_binomial_storage_words(1, 0) == SIZE_MAX);
    require(numz_binomial_storage_words(SIZE_MAX, 2) == SIZE_MAX);
    require(numz_binomial_storage_words(2, (unsigned long)SIZE_MAX) == SIZE_MAX);
    mpz_clear(upper);
}

static void check_failures(void)
{
    mpz_t upper, expected;
    mpz_inits(upper, expected, NULL);
    mpz_setbit(upper, 4095);
    mpz_add_ui(upper, upper, 17);
    mpz_bin_ui(expected, upper, 37);
    number2_t n = from_reference(upper), k = num2_create_from_long(37);
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        bool succeeded = false;
        for (long budget = 0; budget < 10 && !succeeded; ++budget) {
            num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
            require(!scoped || scope);
            allocation_budget = budget;
            number2_t result = num2_binomial(n, k);
            allocation_budget = -1;
            succeeded = num2_is_valid(result);
            if (succeeded) {
                equal(result, expected);
                if (scope)
                    result = num2_scope_detach(result);
            }
            if (scope)
                num2_scope_leave(&scope);
            num2_destroy(&result);
            equal(n, upper);
        }
        require(succeeded);
    }
    num2_destroy(&n);
    num2_destroy(&k);
    mpz_clears(upper, expected, NULL);
}

/* Exercise ordinary and raw coefficients before the module's README examples. */
int main(void)
{
    check_coefficients();
    check_failures();
    printf("PASS buffered binomial products: %zu assertions\n", assertions);
    return 0;
}
