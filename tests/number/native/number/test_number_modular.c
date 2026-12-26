/**
 * @file test_number_modular.c
 * @brief Stateful differential checks for batched extended GCD and modular inverse ownership.
 *
 * Deterministic random, consecutive Fibonacci, unequal-length and common-factor
 * inputs exercise coefficient batches and full-division fallback through 262144
 * bits. Independent reference arithmetic checks every Bezout identity and inverse.
 * Explicit fixtures also verify input/output aliases, scope ownership, allocation
 * failure transactions and the borrowed kernel's exact workspace boundaries.
 */
#include <errno.h>
#include <stdio.h>
#include <gmp.h>
#include <stdlib.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMZ_GCD_INTERNAL_ACCESS
#include "numz_gcd.h"

static size_t assertions;
static uint64_t state = UINT64_C(0x265a730981ad);
static long allocation_budget = -1;

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *pointer, size_t size);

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

void *__wrap_realloc(void *pointer, size_t size)
{
    return allocation_allowed() ? __real_realloc(pointer, size) : NULL;
}

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Extended reduction failure after %zu assertions, random state %llx\n",
                assertions, (unsigned long long)state);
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
    size_t count = mpz_size(value);
    uint64_t words[4096];
    require(count <= 4096);
    for (size_t i = 0; i < count; ++i)
        words[i] = mpz_getlimbn(value, (mp_size_t)i);
    number_t result = num_new();
    require(num_set_words(&result, words, count, mpz_sgn(value) < 0));
    return result;
}

static void to_reference(number_t value, mpz_ptr output)
{
    require(num_is_valid(value));
    mpz_set_ui(output, 0);
    for (size_t i = num_word_count(&value); i-- > 0;) {
        mpz_mul_2exp(output, output, 64);
        mpz_add_ui(output, output, num_word(&value, i));
    }
    if (num_sign(value) < 0)
        mpz_neg(output, output);
}

static void check_pair(mpz_srcptr a, mpz_srcptr b)
{
    number_t left = from_reference(a), right = from_reference(b), gcd = {0}, x = {0}, y = {0};
    mpz_t g, s, t, sum, expected, actual;
    mpz_inits(g, s, t, sum, expected, actual, NULL);
    require(num_gcdext(left, right, &gcd, &x, &y) == 0);
    to_reference(gcd, g);
    to_reference(x, s);
    to_reference(y, t);
    mpz_gcd(expected, a, b);
    require(mpz_cmp(g, expected) == 0);
    mpz_mul(sum, s, a);
    mpz_addmul(sum, t, b);
    require(mpz_cmp(sum, g) == 0);
    if (mpz_sgn(b)) {
        bool invertible = mpz_invert(expected, a, b) != 0;
        number_t inverse = num_modinv(left, right);
        require(num_is_valid(inverse) == invertible);
        if (invertible) {
            to_reference(inverse, actual);
            require(mpz_cmp(actual, expected) == 0);
        }
        num_destroy(&inverse);
    }
    to_reference(left, actual);
    require(mpz_cmp(actual, a) == 0);
    to_reference(right, actual);
    require(mpz_cmp(actual, b) == 0);
    require(num_gcdext(left, right, &gcd, &left, &right) == 0);
    to_reference(left, actual);
    require(mpz_cmp(actual, s) == 0);
    to_reference(right, actual);
    require(mpz_cmp(actual, t) == 0);
    num_destroy(&left);
    num_destroy(&right);
    num_destroy(&gcd);
    num_destroy(&x);
    num_destroy(&y);

    size_t na = mpz_size(a), nb = mpz_size(b), count = na > nb ? na : nb;
    size_t words = numz_gcdext_storage_words(count), stride = 2 * count + 2;
    uint64_t *guarded = malloc((words + 2) * sizeof(*guarded));
    require(guarded != NULL);
    guarded[0] = guarded[words + 1] = UINT64_C(0x3d71ba9876ca5012);
    uint64_t *storage = guarded + 1;
    for (size_t i = 0; i < words; ++i)
        storage[i] = UINT64_C(0x8ba7c65f204d319e);
    for (size_t i = 0; i < na; ++i)
        storage[i] = mpz_getlimbn(a, (mp_size_t)i);
    for (size_t i = 0; i < nb; ++i)
        storage[stride + i] = mpz_getlimbn(b, (mp_size_t)i);
    numz_gcdext_view_t view = numz_gcdext_magnitudes(storage, na, nb);
    mpz_import(g, view.gcd_count, -1, sizeof(uint64_t), 0, 0, view.gcd);
    mpz_import(s, view.coefficient_count, -1, sizeof(uint64_t), 0, 0, view.coefficient);
    if (view.negative)
        mpz_neg(s, s);
    mpz_abs(actual, a);
    mpz_mul(sum, s, actual);
    mpz_sub(sum, g, sum);
    if (mpz_sgn(b))
        require(mpz_divisible_p(sum, b));
    else
        require(mpz_sgn(sum) == 0);
    mpz_gcd(expected, a, b);
    require(mpz_cmp(g, expected) == 0);
    require(guarded[0] == UINT64_C(0x3d71ba9876ca5012) && guarded[words + 1] == guarded[0]);
    free(guarded);
    mpz_clears(g, s, t, sum, expected, actual, NULL);
}

static void check_allocation_failures(number_t a, number_t b)
{
    bool succeeded = false;
    for (long limit = 0; limit < 40 && !succeeded; ++limit) {
        number_t g = num_create_from_long(17), x = num_create_from_long(19), y = num_create_from_long(23);
        allocation_budget = limit;
        int status = num_gcdext(a, b, &g, &x, &y);
        allocation_budget = -1;
        succeeded = status == 0;
        require(succeeded || (num_word(&g, 0) == 17 && num_word(&x, 0) == 19 && num_word(&y, 0) == 23));
        num_destroy(&g);
        num_destroy(&x);
        num_destroy(&y);
    }
    require(succeeded);
}

static void check_failures(void)
{
    number_t a = num_create_from_string("234567890123456789012345678901234567890123456789012345678901"),
              b = num_create_from_string("123456789012345678901234567890123456789012345678901234567891");
    check_allocation_failures(a, b);
    number_t large_a = number_shl_floor(a, 600), large_b = number_shl_floor(b, 600);
    require(num_is_valid(large_a) && num_is_valid(large_b));
    check_allocation_failures(large_a, large_b);
    allocation_budget = 0;
    number_t inverse = num_modinv(large_a, b);
    int failure_errno = errno;
    allocation_budget = -1;
    /* Automatic scratch and released owners may now satisfy this call without allocating. */
    if (num_is_valid(inverse)) {
        mpz_t input, modulus, expected, actual;
        mpz_inits(input, modulus, expected, actual, NULL);
        to_reference(large_a, input);
        to_reference(b, modulus);
        require(mpz_invert(expected, input, modulus) != 0);
        to_reference(inverse, actual);
        require(mpz_cmp(actual, expected) == 0);
        mpz_clears(input, modulus, expected, actual, NULL);
    } else require(failure_errno == ENOMEM);
    num_destroy(&inverse);
    number_t heap_a = number_shl_floor(large_a, 8192);
    require(num_is_valid(heap_a));
    check_allocation_failures(heap_a, large_b);
    allocation_budget = 0;
    inverse = num_modinv(heap_a, b);
    failure_errno = errno;
    allocation_budget = -1;
    require(!num_is_valid(inverse) && failure_errno == ENOMEM);
    num_destroy(&inverse);
    num_destroy(&heap_a);
    num_destroy(&large_a);
    num_destroy(&large_b);
    require(numz_gcdext_storage_words(SIZE_MAX) == SIZE_MAX);
    require(numz_gcdext_storage_words(SIZE_MAX / 64) == SIZE_MAX);
    num_destroy(&a);
    num_destroy(&b);
}

static void check_scope(mpz_srcptr a, mpz_srcptr b)
{
    num_scope_t *scope = num_scope_enter();
    require(scope != NULL);
    number_t left = from_reference(a), right = from_reference(b), gcd = {0}, x = {0}, y = {0};
    require(num_gcdext(left, right, &gcd, &x, &y) == 0);
    gcd = num_scope_detach(gcd);
    require(num_is_valid(gcd));
    num_scope_leave(&scope);
    mpz_t expected, actual;
    mpz_inits(expected, actual, NULL);
    mpz_gcd(expected, a, b);
    to_reference(gcd, actual);
    require(mpz_cmp(actual, expected) == 0);
    num_destroy(&gcd);
    mpz_clears(expected, actual, NULL);
}

static void check_words(void)
{
    mpz_t a, b, g, s, difference;
    mpz_inits(a, b, g, s, difference, NULL);
    const uint64_t boundaries[] = {0, 1, 2, 3, UINT32_MAX, UINT64_C(1) << 32,
                                   UINT64_C(1) << 63, UINT64_MAX - 1, UINT64_MAX};
    for (size_t trial = 0; trial < 100081; ++trial) {
        uint64_t left = trial < 81 ? boundaries[trial / 9] : random_word();
        uint64_t right = trial < 81 ? boundaries[trial % 9] : random_word();
        numz_gcdext_word_t result = numz_gcdext_word(left, right);
        mpz_set_ui(a, left);
        mpz_set_ui(b, right);
        mpz_gcd(g, a, b);
        require(result.gcd == mpz_get_ui(g));
        mpz_set_ui(s, result.coefficient);
        if (result.negative)
            mpz_neg(s, s);
        mpz_mul(difference, s, a);
        mpz_sub(difference, g, difference);
        require(right ? mpz_divisible_p(difference, b) != 0 : mpz_sgn(difference) == 0);
        require(result.coefficient || !result.negative);
    }
    mpz_clears(a, b, g, s, difference, NULL);
}

/* Deterministic executable fixtures retain exact independent expectations and ownership checks. */
int main(void)
{
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    const size_t widths[] = {1, 2, 3, 4, 7, 8, 9, 16, 31, 32, 63, 64, 127, 128, 255, 256, 511, 512};
    for (size_t trial = 0; trial < 144; ++trial) {
        size_t na = widths[trial % 18], nb = trial & 4 ? widths[(trial * 7) % 18] : na;
        uint64_t words[512];
        for (size_t i = 0; i < na; ++i)
            words[i] = random_word();
        mpz_import(a, na, -1, sizeof(*words), 0, 0, words);
        for (size_t i = 0; i < nb; ++i)
            words[i] = random_word();
        mpz_import(b, nb, -1, sizeof(*words), 0, 0, words);
        if (trial & 1)
            mpz_neg(a, a);
        if (trial & 2)
            mpz_neg(b, b);
        check_pair(a, b);
        mpz_mul_ui(a, a, 30);
        mpz_mul_ui(b, b, 30);
        if (mpz_size(a) <= 512 && mpz_size(b) <= 512)
            check_pair(a, b);
    }
    for (unsigned long n = 2; n <= 16000; n *= 2) {
        mpz_fib2_ui(a, b, n);
        check_pair(a, b);
    }
    check_scope(a, b);
    for (long x = -4; x <= 4; ++x)
        for (long y = -4; y <= 4; ++y) {
            mpz_set_si(a, x);
            mpz_set_si(b, y);
            check_pair(a, b);
        }
    check_failures();
    check_words();
    /* A finishing coefficient row may use only the second prior coefficient. */
    require(mpz_set_str(a, "1d306988b1bffe89e4", 16) == 0 &&
            mpz_set_str(b, "70ff78b3f626f7de6", 16) == 0);
    check_pair(a, b);
    check_pair(b, a);
    const unsigned common_shifts[] = {1, 2, 63, 64, 65, 127, 8192};
    for (size_t i = 0; i < sizeof(common_shifts) / sizeof(*common_shifts); ++i) {
        mpz_set_ui(a, 3);
        mpz_set_ui(b, 5);
        mpz_mul_2exp(a, a, common_shifts[i]);
        mpz_mul_2exp(b, b, common_shifts[i]);
        check_pair(a, b);
        check_pair(b, a);
    }
    const size_t large_widths[] = {257, 513, 1024, 2048, 4096};
    for (size_t i = 0; i < sizeof(large_widths) / sizeof(*large_widths); ++i) {
        size_t n = large_widths[i];
        uint64_t words[4096];
        for (size_t pattern = 0; pattern < 5; ++pattern) {
            for (size_t j = 0; j < n; ++j)
                words[j] = random_word();
            words[n - 1] |= UINT64_C(1) << 63;
            mpz_import(a, n, -1, sizeof(*words), 0, 0, words);
            for (size_t j = 0; j < n; ++j)
                words[j] = random_word();
            words[n - 1] |= UINT64_C(1) << 63;
            mpz_import(b, n, -1, sizeof(*words), 0, 0, words);
            if (pattern == 1)
                mpz_fib2_ui(a, b, (unsigned long)(n * 92));
            if (pattern == 2) {
                mpz_set(b, a);
                mpz_sub_ui(b, b, 1);
            }
            if (pattern == 3) {
                mpz_fdiv_q_2exp(b, b, (mp_bitcnt_t)(n * 32));
                mpz_neg(a, a);
            }
            if (pattern == 4) {
                mpz_fdiv_q_2exp(a, a, 64);
                mpz_fdiv_q_2exp(b, b, 64);
                mpz_mul_2exp(a, a, 64);
                mpz_mul_2exp(b, b, 64);
            }
            check_pair(a, b);
            check_pair(b, a);
        }
    }
    mpz_clears(a, b, NULL);
    printf("PASS batched modular reduction: %zu assertions\n", assertions);
    return 0;
}
