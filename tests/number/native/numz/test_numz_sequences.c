/**
 * @file test_numz_sequences.c
 * @brief Independent integer-sequence boundary, large-index, ownership and allocation-failure checks.
 *
 * A reference implementation verifies all small indices and large parity
 * neighbours. Stateful cases grow and reuse results whose digits share their
 * owner's allocation, exercise scope exit and detachment, and inject failures
 * into scratch, persistent storage and temporary-scope registration. Independent
 * coin counting also checks partition results after each injected allocation failure.
 */
#include <errno.h>
#include <gmp.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_SEQUENCES_INTERNAL_ACCESS
#include "numz_sequences.h"
#define MARS_NUMZ_PRODUCTS_INTERNAL_ACCESS
#include "numz_products.h"

static size_t assertions;
static long allocation_budget = -1;

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);

static bool allocation_allowed(void)
{
    if (allocation_budget < 0)
        return true;
    if (allocation_budget)
        return --allocation_budget, true;
    errno = ENOMEM;
    return false;
}

void *__wrap_malloc(size_t size)
{
    return allocation_allowed() ? __real_malloc(size) : NULL;
}

void *__wrap_calloc(size_t count, size_t size)
{
    return allocation_allowed() ? __real_calloc(count, size) : NULL;
}

static void require(bool ok)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "Sequence ownership/value failure after %zu assertions\n", assertions);
        exit(1);
    }
}

static void equal(number2_t number, mpz_srcptr expected)
{
    require(num2_is_valid(number) && num2_is_exact(number) && num2_is_integer(number));
    require(num2_sign(number) == mpz_sgn(expected) && num2_word_count(&number) == mpz_size(expected));
    for (size_t i = 0; i < mpz_size(expected); ++i)
        require(num2_word(&number, i) == mpz_getlimbn(expected, (mp_size_t)i));
}

static void check_value(unsigned long n)
{
    mpz_t expected;
    mpz_init(expected);
    mpz_fib_ui(expected, n);
    number2_t value = num2_fibonacci(n), clone = num2_clone(value);
    equal(value, expected);
    equal(clone, expected);
    num2_destroy(&value);
    equal(clone, expected);
    num2_destroy(&clone);
    mpz_clear(expected);
}

static void check_growing_owner(void)
{
    mpz_t expected, original;
    mpz_inits(expected, original, NULL);
    mpz_fib_ui(expected, 2048);
    mpz_set(original, expected);
    number2_t value = num2_fibonacci(2048), copy = num2_clone(value), q = num2_new(), r = num2_new();
    require(num2_add_into(&value, &value, &value));
    mpz_mul_ui(expected, expected, 2);
    equal(value, expected);
    require(num2_mul_into(&value, &value, &value));
    mpz_mul(expected, expected, expected);
    equal(value, expected);
    equal(copy, original);
    require(num2_divmod_into(&value, &copy, &q, &r));
    mpz_fdiv_q(expected, expected, original);
    equal(q, expected);
    require(num2_is_zero(r));
    num2_destroy(&copy);
    require(num2_divmod_into(&value, &q, &value, &r));
    equal(value, original);
    num2_destroy(&q);
    num2_destroy(&r);
    num2_destroy(&value);
    mpz_clears(expected, original, NULL);
}

static void check_output_boundaries(void)
{
    const uint64_t marker = UINT64_C(0x42a67dc98e135bf0);
    mpz_t expected;
    mpz_init(expected);
    for (unsigned long n = 187; n <= 4097; ++n) {
        size_t capacity = numz_fibonacci_storage_words(n);
        uint64_t *buffer = malloc((capacity + 2) * sizeof(*buffer));
        require(buffer != NULL);
        for (size_t i = 0; i < capacity + 2; ++i)
            buffer[i] = marker;
        size_t used = numz_fibonacci_words(n, buffer + 1);
        mpz_fib_ui(expected, n);
        require(used == mpz_size(expected) && used <= capacity);
        for (size_t i = 0; i < used; ++i)
            require(buffer[i + 1] == mpz_getlimbn(expected, (mp_size_t)i));
        require(buffer[0] == marker && buffer[capacity + 1] == marker);
        free(buffer);
    }
    mpz_clear(expected);
}

static void check_failure_index(unsigned long n, bool scoped)
{
    bool succeeded = false;
    for (long budget = 0; budget < 10 && !succeeded; ++budget) {
        num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
        require(!scoped || scope);
        allocation_budget = budget;
        number2_t value = num2_fibonacci(n);
        allocation_budget = -1;
        succeeded = num2_is_valid(value);
        if (succeeded) {
            mpz_t expected;
            mpz_init(expected);
            mpz_fib_ui(expected, n);
            equal(value, expected);
            value = num2_scope_detach(value);
            mpz_clear(expected);
        }
        if (scope)
            num2_scope_leave(&scope);
        num2_destroy(&value);
    }
    require(succeeded);
}

/* Fail packed recurrence storage, final ownership and scope registration independently. */
static void check_partition_failure(unsigned long n, bool scoped)
{
    mpz_t *values = malloc((n + 1) * sizeof(*values));
    require(values != NULL);
    for (unsigned long i = 0; i <= n; ++i)
        mpz_init(values[i]);
    mpz_set_ui(values[0], 1);
    for (unsigned long coin = 1; coin <= n; ++coin)
        for (unsigned long i = coin; i <= n; ++i)
            mpz_add(values[i], values[i], values[i - coin]);
    number2_t input = num2_create_from_long((long)n);
    bool succeeded = false;
    for (long budget = 0; budget < 10 && !succeeded; ++budget) {
        num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
        require(!scoped || scope);
        allocation_budget = budget;
        errno = 0;
        number2_t value = num2_partition(input);
        int error = errno;
        allocation_budget = -1;
        succeeded = num2_is_valid(value);
        if (succeeded) {
            equal(value, values[n]);
            value = num2_scope_detach(value);
        } else {
            require(error == ENOMEM);
            require(num2_is_valid(input) && num2_word(&input, 0) == n);
        }
        num2_scope_leave(&scope);
        num2_destroy(&value);
    }
    require(succeeded);
    num2_destroy(&input);
    for (unsigned long i = 0; i <= n; ++i)
        mpz_clear(values[i]);
    free(values);
}

/* Guard the shared product-tree leaves, including all carries in a three-factor native product. */
static void check_packed_products(void)
{
    const uint64_t marker = UINT64_C(0x614fc358729be0da);
    mpz_t expected, actual;
    mpz_inits(expected, actual, NULL);
    for (size_t count = 1; count <= 32; ++count) {
        size_t scratch_count = numz_binomial_storage_words(1, count);
        require(scratch_count != SIZE_MAX);
        uint64_t *scratch = malloc((scratch_count + 2) * sizeof(*scratch));
        require(scratch != NULL);
        for (unsigned pattern = 0; pattern < 8; ++pattern) {
            uint64_t factors[32], output[34];
            mpz_set_ui(expected, 1);
            for (size_t i = 0; i < count; ++i) {
                uint64_t factor = (UINT64_MAX >> (pattern * 8)) - i * (pattern + 1);
                factors[i] = factor ? factor : 1;
                mpz_mul_ui(expected, expected, factors[i]);
            }
            output[0] = output[count + 1] = scratch[0] = scratch[scratch_count + 1] = marker;
            size_t used = numz_factor_product_words(output + 1, factors, count, scratch + 1);
            require(used && used <= count);
            mpz_import(actual, used, -1, sizeof(*output), 0, 0, output + 1);
            require(mpz_cmp(actual, expected) == 0 && output[used] != 0);
            require(output[0] == marker && output[count + 1] == marker &&
                    scratch[0] == marker && scratch[scratch_count + 1] == marker);
        }
        free(scratch);
    }
    mpz_clears(expected, actual, NULL);
}

/* Independent reference checks retain every native prefix and both sides of doubling/storage transitions. */
int main(void)
{
    check_packed_products();
    for (unsigned long n = 0; n <= 1024; ++n)
        check_value(n);
    const unsigned long large[] = {2047, 2048, 2049, 4095, 4096, 4097, 8191, 8192, 8193,
                                   16383, 16384, 16385, 65535, 65536, 65537, 1000000};
    for (size_t i = 0; i < sizeof(large) / sizeof(*large); ++i)
        check_value(large[i]);
    check_growing_owner();
    check_output_boundaries();
    check_failure_index(256, false);
    check_failure_index(10000, false);
    check_failure_index(256, true);
    check_failure_index(10000, true);
    check_partition_failure(0, false);
    check_partition_failure(16, false);
    check_partition_failure(4096, false);
    check_partition_failure(4096, true);
    errno = 0;
    number2_t excessive = numz_partition(ULONG_MAX);
    require(!num2_is_valid(excessive) && errno == EOVERFLOW);
    num2_destroy(&excessive);
    printf("PASS exact Fibonacci and result ownership: %zu assertions\n", assertions);
    return 0;
}
