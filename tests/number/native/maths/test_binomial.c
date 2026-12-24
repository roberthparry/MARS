/**
 * @file test_binomial.c
 * @brief Independent exact Cartesian references for integral-order real and complex binomial coefficients.
 *
 * Stateful fixtures retain exact fractions, dense finite dyadics, named inputs and tiny distances from
 * polynomial roots. Sequential rational reference products are rounded only once. The candidate uses
 * balanced native products and source refinement. Hardware rounding, scope and precision are checked.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__real_realloc(void *value, size_t bytes);

static size_t fail_at = SIZE_MAX, allocation_requests;
static size_t assertions;

static bool allocation_failure(void)
{
    if (allocation_requests++ != fail_at)
        return false;
    errno = ENOMEM;
    return true;
}

void *__wrap_malloc(size_t bytes)
{
    return allocation_failure() ? NULL : __real_malloc(bytes);
}

void *__wrap_calloc(size_t count, size_t bytes)
{
    return allocation_failure() ? NULL : __real_calloc(count, bytes);
}

void *__wrap_realloc(void *value, size_t bytes)
{
    return allocation_failure() ? NULL : __real_realloc(value, bytes);
}

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL binomial: %s errno=%d\n", message, errno);
        abort();
    }
}

static void check(number2_t source, mpq_srcptr r, mpq_srcptr i, unsigned order, size_t precision)
{
    mpq_t expected[2], actual, rounded;
    mpq_inits(expected[0], expected[1], actual, rounded, (mpq_ptr)0);
    mpfr_t finite;
    mpfr_init2(finite, precision ? precision : 64);
    test_binomial_reference(expected[0], expected[1], r, i, order);
    number2_t k = num2_create_from_long(order);
    number2_t snapshot = num2_clone(source);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    size_t defaults = num2_get_default_prec_bits();
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "select hardware rounding direction");
        number2_t result = num2_binomial(source, k);
        require(num2_is_valid(result), "produce finite coefficient");
        number2_t parts[] = {num2_real_part(result), num2_imag_part(result)};
        for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
            require(test_num2_to_q(parts[coordinate], actual), "capture exact returned component");
            if (precision && !num2_is_exact(result)) {
                mpfr_set_q(finite, expected[coordinate], MPFR_RNDN);
                mpfr_get_q(rounded, finite);
            } else
                mpq_set(rounded, expected[coordinate]);
            if (!mpq_equal(actual, rounded)) {
                gmp_fprintf(stderr, "order=%u precision=%zu coordinate=%u actual=%Qd expected=%Qd\n",
                            order, precision, coordinate, actual, rounded);
            }
            require(mpq_equal(actual, rounded), "exact reference with one final component rounding");
            num2_destroy(parts + coordinate);
        }
        require(fegetround() == modes[mode], "preserve hardware rounding");
        require(num2_get_default_prec_bits() == defaults, "preserve default precision");
        require(num2_eq(source, snapshot), "preserve borrowed source");
        if (precision && order > 1)
            require(num2_get_effective_prec_bits(result) == precision, "retain requested result precision");
        num2_destroy(&result);
    }
    require(!fesetround(saved), "restore hardware rounding");
    num2_destroy(&k);
    num2_destroy(&snapshot);
    mpq_clears(expected[0], expected[1], actual, rounded, (mpq_ptr)0);
    mpfr_clear(finite);
}

static void ordinary(void)
{
    const size_t precisions[] = {2, 24, 53, 106, 256, 1024, 4096};
    const unsigned orders[] = {0, 1, 2, 3, 8, 17, 32};
    mpq_t r, i;
    mpq_inits(r, i, (mpq_ptr)0);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        require(!num2_set_default_prec_bits(precisions[p]), "set finite precision");
        mpfr_t real, imaginary;
        mpfr_inits2(precisions[p], real, imaginary, (mpfr_ptr)0);
        for (unsigned variant = 0; variant < 3; ++variant) {
            mpfr_set_si(real, variant ? -23 : 17, MPFR_RNDN);
            mpfr_div_ui(real, real, 43, MPFR_RNDN);
            mpfr_set_si(imaginary, variant == 2 ? 0 : 11, MPFR_RNDN);
            mpfr_div_ui(imaginary, imaginary, 47, MPFR_RNDN);
            mpfr_get_q(r, real);
            mpfr_get_q(i, imaginary);
            number2_t parts[] = {test_num2_from_mpfr(real), test_num2_from_mpfr(imaginary)};
            number2_t complex = num2_create_from_parts(parts[0], parts[1]);
            for (size_t k = 0; k < sizeof(orders) / sizeof(*orders); ++k) {
                check(complex, r, i, orders[k], precisions[p]);
                mpq_set_ui(i, 0, 1);
                check(parts[0], r, i, orders[k], precisions[p]);
                mpfr_get_q(i, imaginary);
            }
            num2_destroy(&complex);
            num2_destroy(parts);
            num2_destroy(parts + 1);
        }
        mpfr_clears(real, imaginary, (mpfr_ptr)0);
    }
    mpq_clears(r, i, (mpq_ptr)0);
}

static void exact_and_roots(void)
{
    mpq_t r, i;
    mpq_inits(r, i, (mpq_ptr)0);
    const unsigned offsets[] = {128, 512, 2048};
    const size_t precisions[] = {2, 53, 256};
    for (size_t p = 0; p < 3; ++p) {
        require(!num2_set_default_prec_bits(precisions[p]), "set root-neighbour precision");
        for (size_t offset = 0; offset < 3; ++offset) {
            mpz_set_ui(mpq_denref(r), 1);
            mpz_mul_2exp(mpq_denref(r), mpq_denref(r), offsets[offset]);
            mpz_set(mpq_numref(r), mpq_denref(r));
            mpz_add_ui(mpq_numref(r), mpq_numref(r), 1);
            mpq_set_ui(i, 0, 1);
            number2_t real = test_num2_from_q(r);
            number2_t zero = num2_create_from_double(0);
            number2_t axis = num2_create_from_parts(real, zero);
            for (unsigned order = 2; order <= 5; ++order) {
                check(real, r, i, order, 0);
                check(axis, r, i, order, precisions[p]);
            }
            num2_destroy(&axis);
            num2_destroy(&zero);
            num2_destroy(&real);
        }
    }
    mpq_set_si(r, -5, 7);
    mpq_set_si(i, 11, 13);
    number2_t real = test_num2_from_q(r), imaginary = test_num2_from_q(i);
    number2_t complex = num2_create_from_parts(real, imaginary);
    for (unsigned order = 0; order <= 12; ++order)
        check(complex, r, i, order, 0);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    num2_destroy(&complex);
    mpq_clears(r, i, (mpq_ptr)0);
}

static void indices(void)
{
    require(!num2_set_default_prec_bits(53), "set index precision");
    number2_t n = num2_create_from_frac(1, 2), k = num2_create_from_double(2);
    number2_t result = num2_binomial(n, k), expected = num2_create_from_frac(-1, 8);
    require(num2_eq(result, expected), "accept exactly integral finite lower argument");
    num2_destroy(&result);
    number2_t zero = num2_create_from_double(-0.0), complex_index = num2_create_from_parts(k, zero);
    result = num2_binomial(n, complex_index);
    require(num2_eq(result, expected), "accept integral real complex lower argument");
    num2_destroy(&result);
    num2_destroy(&complex_index);
    num2_destroy(&zero);
    num2_destroy(&k);
    number2_t invalid = {0};
    const number2_t rejected[] = {invalid, NUM2_HALF, NUM2_PI, NUM2_I};
    for (unsigned j = 0; j < 4; ++j) {
        errno = 0;
        result = num2_binomial(n, rejected[j]);
        require(!num2_is_valid(result) && errno == EINVAL, "reject invalid or non-integral index");
        num2_destroy(&result);
    }
    k = num2_create_from_long(4097);
    errno = 0;
    result = num2_binomial(NUM2_PI, k);
    require(!num2_is_valid(result) && errno == EOVERFLOW, "report current finite order limit");
    num2_destroy(&result);
    num2_destroy(&k);
    num2_destroy(&n);
    num2_destroy(&expected);
}

static void mixed_cancellation(void)
{
    const size_t precisions[] = {2, 53, 256};
    const unsigned offsets[] = {128, 512, 2048};
    mpq_t r, i;
    mpq_inits(r, i, (mpq_ptr)0);
    mpq_set_ui(i, 1, 1);
    for (unsigned p = 0; p < 3; ++p) {
        require(!num2_set_default_prec_bits(precisions[p]), "set mixed cancellation precision");
        for (unsigned offset = 0; offset < 3; ++offset) {
            mpz_set_ui(mpq_denref(r), 1);
            mpz_mul_2exp(mpq_denref(r), mpq_denref(r), offsets[offset]);
            mpz_fdiv_q_2exp(mpq_numref(r), mpq_denref(r), 1);
            mpz_add_ui(mpq_numref(r), mpq_numref(r), 1);
            number2_t real = test_num2_from_q(r), imaginary = num2_create_from_double(1);
            number2_t source = num2_create_from_parts(real, imaginary);
            check(source, r, i, 2, precisions[p]);
            num2_destroy(&source);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
    }
    mpq_clears(r, i, (mpq_ptr)0);
}

static void named(void)
{
    const size_t precisions[] = {2, 53, 256, 1024};
    const unsigned orders[] = {2, 3, 8};
    for (unsigned p = 0; p < 4; ++p) {
        require(!num2_set_default_prec_bits(precisions[p]), "set named precision");
        mpfr_t real, imaginary, rounded[2];
        mpfr_inits2(precisions[p] + 640, real, imaginary, (mpfr_ptr)0);
        mpfr_init2(rounded[0], precisions[p]);
        mpfr_init2(rounded[1], precisions[p]);
        mpq_t input[2][2], reference[2][2];
        for (unsigned level = 0; level < 2; ++level)
            for (unsigned coordinate = 0; coordinate < 2; ++coordinate)
                mpq_inits(input[level][coordinate], reference[level][coordinate], (mpq_ptr)0);
        for (unsigned domain = 0; domain < 2; ++domain) {
            number2_t source = domain ? num2_create_from_parts(NUM2_PI, NUM2_LN2) : num2_clone(NUM2_PI);
            for (unsigned level = 0; level < 2; ++level) {
                mpfr_set_prec(real, precisions[p] + 512 + 128 * level);
                mpfr_set_prec(imaginary, precisions[p] + 512 + 128 * level);
                mpfr_const_pi(real, MPFR_RNDN);
                if (domain)
                    mpfr_const_log2(imaginary, MPFR_RNDN);
                else
                    mpfr_set_zero(imaginary, 1);
                mpfr_get_q(input[level][0], real);
                mpfr_get_q(input[level][1], imaginary);
            }
            for (unsigned k = 0; k < 3; ++k) {
                for (unsigned level = 0; level < 2; ++level)
                    test_binomial_reference(reference[level][0], reference[level][1],
                                            input[level][0], input[level][1], orders[k]);
                for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
                    mpfr_set_q(rounded[0], reference[0][coordinate], MPFR_RNDN);
                    mpfr_set_q(rounded[1], reference[1][coordinate], MPFR_RNDN);
                    require(mpfr_equal_p(rounded[0], rounded[1]), "two wider named references agree");
                }
                check(source, input[1][0], input[1][1], orders[k], precisions[p]);
            }
            num2_destroy(&source);
        }
        for (unsigned level = 0; level < 2; ++level)
            for (unsigned coordinate = 0; coordinate < 2; ++coordinate)
                mpq_clears(input[level][coordinate], reference[level][coordinate], (mpq_ptr)0);
        mpfr_clears(real, imaginary, rounded[0], rounded[1], (mpfr_ptr)0);
        require(num2_is_immortal(NUM2_PI) && num2_is_immortal(NUM2_LN2), "preserve shared named inputs");
    }
}

static void scopes(void)
{
    require(!num2_set_default_prec_bits(128), "set scope precision");
    number2_t escaped = {0};
    {
        NUM2_SCOPE(scope);
        require(scope != NULL, "enter automatic owner scope");
        number2_t r = num2_create_from_double(2), i = num2_create_from_double(1);
        number2_t source = num2_create_from_parts(r, i), k = num2_create_from_long(3);
        escaped = num2_scope_detach(num2_binomial(source, k));
        require(num2_is_valid(escaped), "detach complete coefficient owner");
    }
    mpq_t actual;
    mpq_init(actual);
    number2_t r = num2_real_part(escaped), i = num2_imag_part(escaped);
    require(test_num2_to_q(r, actual) && !mpq_cmp_si(actual, -1, 2), "real component survives source scope");
    mpfr_t expected;
    mpfr_init2(expected, 128);
    mpfr_set_ui(expected, 1, MPFR_RNDN);
    mpfr_div_ui(expected, expected, 6, MPFR_RNDN);
    mpq_t rounded;
    mpq_init(rounded);
    mpfr_get_q(rounded, expected);
    require(test_num2_to_q(i, actual) && mpq_equal(actual, rounded), "imaginary component survives source scope");
    num2_destroy(&r);
    num2_destroy(&i);
    num2_destroy(&escaped);
    mpq_clears(actual, rounded, (mpq_ptr)0);
    mpfr_clear(expected);
}

static void allocation_failures(void)
{
    require(!num2_set_default_prec_bits(128), "set allocation fixture precision");
    number2_t real = num2_create_from_string("1/3"), imaginary = num2_create_from_double(1);
    number2_t source = num2_create_from_parts(real, imaginary), order = num2_create_from_long(3);
    number2_t baseline = num2_binomial(source, order);
    require(num2_is_valid(baseline), "prepare mixed coefficient failure reference");
    bool completed = false;
    for (size_t failure = 0; failure < 512 && !completed; ++failure) {
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        number2_t result = num2_binomial(source, order);
        int error = errno;
        completed = allocation_requests <= failure;
        fail_at = SIZE_MAX;
        if (!num2_is_valid(result) && error != ENOMEM)
            fprintf(stderr, "allocation index=%zu calls=%zu errno=%d\n", failure, allocation_requests, error);
        require(num2_is_valid(result) ? num2_eq(result, baseline) : error == ENOMEM,
                "allocation failure preserves ENOMEM or a complete independent result");
        num2_destroy(&result);
        require(num2_is_valid(source) && num2_is_valid(order), "allocation failure preserves borrowed arguments");
    }
    require(completed, "exercise every mixed coefficient allocation");
    num2_destroy(&baseline);
    num2_destroy(&source);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    num2_destroy(&order);
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "ordinary") && strcmp(argv[1], "roots") &&
                     strcmp(argv[1], "indices") && strcmp(argv[1], "named") && strcmp(argv[1], "scopes") &&
                     strcmp(argv[1], "mixed") && strcmp(argv[1], "allocation")))
        return 2;
    size_t saved = num2_get_default_prec_bits();
    if (argc == 1 || !strcmp(argv[1], "ordinary"))
        ordinary();
    if (argc == 1 || !strcmp(argv[1], "roots"))
        exact_and_roots();
    if (argc == 1 || !strcmp(argv[1], "indices"))
        indices();
    if (argc == 1 || !strcmp(argv[1], "named"))
        named();
    if (argc == 1 || !strcmp(argv[1], "scopes"))
        scopes();
    if (argc == 1 || !strcmp(argv[1], "mixed"))
        mixed_cancellation();
    if (argc == 1 || !strcmp(argv[1], "allocation"))
        allocation_failures();
    require(!num2_set_default_prec_bits(saved), "restore precision");
    printf("PASS generalised binomial domains: %zu assertions\n", assertions);
    return 0;
}
