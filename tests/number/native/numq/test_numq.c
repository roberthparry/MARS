/**
 * @file test_numq.c
 * @brief Differential canonical rational ownership and allocation-failure tests.
 *
 * Independent rational expectations cover signs, zero, common factors, wide integer
 * inputs and immutable borrowed digits. Clones and reciprocals must survive release
 * of the original owner. Allocator injection checks failure cleanup without changing
 * borrowed integer inputs. This executable tests the private first numq increment.
 */
#include <errno.h>
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMBER_RATIONAL_INTERNAL_ACCESS
#include "number_rational.h"
#define MARS_NUMBER_SCOPE_INTERNAL_ACCESS
#include "number_scope.h"

static size_t assertions;
static long allocation_budget = -1;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__real_realloc(void *pointer, size_t bytes);

static bool allocation_allowed(void)
{
    if (allocation_budget < 0)
        return true;
    if (!allocation_budget) {
        errno = ENOMEM;
        return false;
    }
    --allocation_budget;
    return true;
}

void *__wrap_malloc(size_t bytes)
{
    return allocation_allowed() ? __real_malloc(bytes) : NULL;
}

void *__wrap_calloc(size_t count, size_t bytes)
{
    return allocation_allowed() ? __real_calloc(count, bytes) : NULL;
}

void *__wrap_realloc(void *pointer, size_t bytes)
{
    return allocation_allowed() ? __real_realloc(pointer, bytes) : NULL;
}

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Rational failure at assertion %zu; errno=%d\n", assertions, errno);
        exit(1);
    }
}

static number_t from_reference(mpz_srcptr value)
{
    char *text = mpz_get_str(NULL, 10, value);
    require(text != NULL);
    number_t result = num_create_from_string(text);
    free(text);
    require(num_is_valid(result));
    return result;
}

static void check(const numq_t *value, mpq_srcptr expected)
{
    numq_view_t view;
    require(value && numq_borrow(value, &view));
    require(view.denominator_count && view.denominator[view.denominator_count - 1]);
    require(!view.numerator_count || (view.numerator && view.numerator[view.numerator_count - 1]));
    require(view.numerator_count || (!view.negative && view.denominator_count == 1 && view.denominator[0] == 1));
    mpz_t numerator, denominator, common;
    mpz_inits(numerator, denominator, common, NULL);
    mpz_import(numerator, view.numerator_count, -1, sizeof(uint64_t), 0, 0, view.numerator);
    mpz_import(denominator, view.denominator_count, -1, sizeof(uint64_t), 0, 0, view.denominator);
    if (view.negative)
        mpz_neg(numerator, numerator);
    require(!mpz_cmp(numerator, mpq_numref(expected)) && !mpz_cmp(denominator, mpq_denref(expected)));
    mpz_gcd(common, numerator, denominator);
    require(mpz_cmp_ui(common, 1) == 0);
    require(numq_sign(value) == mpq_sgn(expected));
    char *text = numq_to_c_string(value), *want = mpq_get_str(NULL, 10, expected);
    require(text && want && !strcmp(text, want));
    free(text);
    free(want);
    mpz_clears(numerator, denominator, common, NULL);
}

static void check_pair(mpz_srcptr numerator, mpz_srcptr denominator)
{
    number_t n = from_reference(numerator), d = from_reference(denominator);
    mpq_t expected, inverse;
    mpq_inits(expected, inverse, NULL);
    mpq_set_num(expected, numerator);
    mpq_set_den(expected, denominator);
    mpq_canonicalize(expected);
    numq_t *value = numq_create(n, d);
    check(value, expected);
    numq_t *copy = numq_clone(value);
    require(copy != value);
    numq_t *reciprocal = NULL;
    if (mpq_sgn(expected)) {
        mpq_inv(inverse, expected);
        reciprocal = numq_reciprocal(value);
    } else {
        errno = 0;
        require(!numq_reciprocal(value) && errno == EDOM);
    }
    number_t owned_n = numq_numerator(value), owned_d = numq_denominator(value);
    numq_free(value);
    check(copy, expected);
    if (reciprocal)
        check(reciprocal, inverse);
    char *n_text = num_to_c_string(owned_n), *d_text = num_to_c_string(owned_d);
    char *want_n = mpz_get_str(NULL, 10, mpq_numref(expected)), *want_d = mpz_get_str(NULL, 10, mpq_denref(expected));
    require(n_text && d_text && want_n && want_d && !strcmp(n_text, want_n) && !strcmp(d_text, want_d));
    free(n_text);
    free(d_text);
    free(want_n);
    free(want_d);
    num_destroy(&owned_n);
    num_destroy(&owned_d);
    numq_free(copy);
    numq_free(reciprocal);
    num_destroy(&n);
    num_destroy(&d);
    mpq_clears(expected, inverse, NULL);
}

static void small_cases(void)
{
    mpz_t n, d;
    mpz_inits(n, d, NULL);
    for (long numerator = -64; numerator <= 64; ++numerator) {
        for (long denominator = -33; denominator <= 33; ++denominator) {
            if (!denominator)
                continue;
            mpz_set_si(n, numerator);
            mpz_set_si(d, denominator);
            check_pair(n, d);
        }
    }
    mpz_clears(n, d, NULL);
}

static void wide_cases(void)
{
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1271);
    mpz_t n, d, common;
    mpz_inits(n, d, common, NULL);
    for (unsigned bits = 16; bits <= 8192; bits *= 2) {
        for (unsigned trial = 0; trial < 4; ++trial) {
            mpz_urandomb(n, random, bits);
            mpz_setbit(n, bits - 1);
            mpz_urandomb(d, random, bits);
            mpz_setbit(d, bits - 1);
            for (unsigned shared = 0; shared < 2; ++shared) {
                if (shared) {
                    mpz_urandomb(common, random, bits / 2);
                    mpz_setbit(common, bits / 2);
                    mpz_mul(n, n, common);
                    mpz_mul(d, d, common);
                }
                for (unsigned signs = 0; signs < 4; ++signs) {
                    if (signs & 1)
                        mpz_neg(n, n);
                    if (signs & 2)
                        mpz_neg(d, d);
                    check_pair(n, d);
                    if (signs & 1)
                        mpz_neg(n, n);
                    if (signs & 2)
                        mpz_neg(d, d);
                }
            }
        }
    }
    gmp_randclear(random);
    mpz_clears(n, d, common, NULL);
}

static void failures_and_scopes(void)
{
    number_t invalid = {0}, zero = num_new(), one = num_create_from_long(1);
    errno = 0;
    require(!numq_create(invalid, one) && errno == EINVAL);
    require(!numq_create(one, invalid) && errno == EINVAL);
    require(!numq_create(one, zero) && errno == EDOM);
    require(!numq_clone(NULL) && errno == EINVAL);
    require(!numq_reciprocal(NULL) && errno == EINVAL);
    require(!numq_to_c_string(NULL) && errno == EINVAL);
    require(!num_is_valid(numq_numerator(NULL)) && errno == EINVAL);
    require(!num_is_valid(numq_denominator(NULL)) && errno == EINVAL);
    numq_view_t view;
    require(!numq_borrow(NULL, &view) && !view.numerator_count && !view.denominator_count);
    require(!numq_borrow(NULL, NULL) && !numq_sign(NULL));
    numq_free(NULL);
    num_destroy(&zero);
    num_destroy(&one);

    mpz_t n, d, common;
    mpz_inits(n, d, common, NULL);
    mpz_ui_pow_ui(n, 17, 50);
    mpz_ui_pow_ui(d, 19, 50);
    mpz_set_ui(common, 1);
    mpz_mul_2exp(common, common, 257);
    mpz_add_ui(common, common, 1);
    mpz_mul(n, n, common);
    mpz_mul(d, d, common);
    number_t left = from_reference(n), right = from_reference(d);
    mpq_t expected;
    mpq_init(expected);
    mpq_set_num(expected, n);
    mpq_set_den(expected, d);
    mpq_canonicalize(expected);
    bool succeeded = false;
    for (long budget = 0; budget <= 20; ++budget) {
        allocation_budget = budget;
        errno = 0;
        numq_t *result = numq_create(left, right);
        int error = errno;
        allocation_budget = -1;
        if (result) {
            check(result, expected);
            succeeded = true;
        } else {
            require(error == ENOMEM);
        }
        numq_free(result);
    }
    require(succeeded);
    numq_t *retained;
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        retained = numq_create(left, right);
        check(retained, expected);
    }
    check(retained, expected);
    num_owned_release_idle_storage();
    allocation_budget = 0;
    errno = 0;
    require(!numq_clone(retained) && errno == ENOMEM);
    require(!numq_reciprocal(retained) && errno == ENOMEM);
    allocation_budget = -1;
    char *want = mpq_get_str(NULL, 10, expected);
    require(want != NULL);
    bool rendered = false;
    for (long budget = 0; budget <= 10; ++budget) {
        allocation_budget = budget;
        errno = 0;
        char *text = numq_to_c_string(retained);
        int error = errno;
        allocation_budget = -1;
        require(text ? !strcmp(text, want) : error == ENOMEM);
        rendered |= text != NULL;
        free(text);
    }
    require(rendered);
    free(want);
    char *actual_n = num_to_c_string(left), *actual_d = num_to_c_string(right);
    char *want_n = mpz_get_str(NULL, 10, n), *want_d = mpz_get_str(NULL, 10, d);
    require(actual_n && actual_d && want_n && want_d && !strcmp(actual_n, want_n) && !strcmp(actual_d, want_d));
    free(actual_n);
    free(actual_d);
    free(want_n);
    free(want_d);
    numq_free(retained);
    num_destroy(&left);
    num_destroy(&right);
    mpq_clear(expected);
    mpz_clears(n, d, common, NULL);
}

static void public_failure_inputs(const char *const texts[2])
{
    number_t a = num_create_from_string(texts[0]), b = num_create_from_string(texts[1]);
    require(num_is_valid(a) && num_is_valid(b));
    static const struct {
        number_t (*run)(number_t, number_t);
        void (*reference)(mpq_ptr, mpq_srcptr, mpq_srcptr);
    } operations[] = {{num_add, mpq_add}, {num_sub, mpq_sub}, {num_mul, mpq_mul}, {num_div, mpq_div}};
    mpq_t left, right, expected;
    mpq_inits(left, right, expected, NULL);
    require(!mpq_set_str(left, texts[0], 10) && !mpq_set_str(right, texts[1], 10));
    mpq_canonicalize(left);
    mpq_canonicalize(right);
    for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
        operations[op].reference(expected, left, right);
        char *want = mpq_get_str(NULL, 10, expected);
        require(want != NULL);
        bool succeeded = false;
        for (long budget = 0; budget < 128 && !succeeded; ++budget) {
            allocation_budget = budget;
            errno = 0;
            number_t result = operations[op].run(a, b);
            int error = errno;
            allocation_budget = -1;
            if (num_is_valid(result)) {
                char *actual = num_to_c_string(result);
                require(actual && !strcmp(actual, want));
                free(actual);
                succeeded = true;
            } else {
                if (error != ENOMEM)
                    fprintf(stderr, "Public allocation failure op=%zu budget=%ld error=%d\n", op, budget, error);
                require(error == ENOMEM);
            }
            num_destroy(&result);
        }
        require(succeeded);
        free(want);
    }
    number_t n = num_create_from_long(11), d = num_create_from_long(13);
    num_owned_release_idle_storage();
    allocation_budget = 0;
    require(!num_get_fraction_parts(a, &n, &d));
    allocation_budget = -1;
    long original;
    require(num_to_long(n, &original) && original == 11);
    require(num_to_long(d, &original) && original == 13);
    num_destroy(&n);
    num_destroy(&d);
    num_destroy(&a);
    num_destroy(&b);
    mpq_clears(left, right, expected, NULL);
}

static void public_failures(void)
{
    const char *texts[] = {"123456789012345678901234567890123456789012345678901/119",
                           "-987654321098765432109876543210987654321098765432101/247"};
    public_failure_inputs(texts);
    mpq_t left, right;
    mpq_inits(left, right, NULL);
    for (unsigned fixture = 0; fixture < 2; ++fixture) {
        mpz_set_ui(mpq_numref(left), 0);
        mpz_setbit(mpq_numref(left), 8192);
        mpz_set(mpq_denref(left), mpq_numref(left));
        mpz_set(mpq_numref(right), mpq_numref(left));
        mpz_set(mpq_denref(right), mpq_numref(left));
        if (!fixture) {
            mpz_add_ui(mpq_numref(left), mpq_numref(left), 3);
            mpz_mul_2exp(mpq_numref(left), mpq_numref(left), 1);
            mpz_add_ui(mpq_denref(left), mpq_denref(left), 5);
            mpz_add_ui(mpq_numref(right), mpq_numref(right), 7);
            mpz_add_ui(mpq_denref(right), mpq_denref(right), 9);
            mpz_mul_2exp(mpq_denref(right), mpq_denref(right), 1);
        } else {
            mpz_add_ui(mpq_numref(left), mpq_numref(left), 1);
            mpz_mul_ui(mpq_denref(left), mpq_denref(left), 3);
            mpz_add_ui(mpq_numref(right), mpq_numref(right), 3);
            mpz_mul_ui(mpq_denref(right), mpq_denref(right), 5);
        }
        mpq_canonicalize(left);
        mpq_canonicalize(right);
        char *a = mpq_get_str(NULL, 10, left), *b = mpq_get_str(NULL, 10, right);
        require(a && b);
        const char *wide[] = {a, b};
        public_failure_inputs(wide);
        free(a);
        free(b);
    }
    mpq_clears(left, right, NULL);
}

int main(void)
{
    small_cases();
    wide_cases();
    failures_and_scopes();
    public_failures();
    printf("PASS rational foundations: %zu assertions\n", assertions);
    return 0;
}
