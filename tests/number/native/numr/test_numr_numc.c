/**
 * @file test_numr_numc.c
 * @brief Real arithmetic, ownership, exact rational roots and two-real-component complex regressions.
 *
 * Independent exact rational and directed floating references check conversion and principal real-root
 * promotion across precision changes and signs. Stateful fixtures check mixed component kinds, temporary
 * scope escape and every allocation-failure point in complex capture. Allocator injection is ordinary
 * deterministic test logic; no memory-tool runtime is used. No private layout is duplicated here.
 */
#include <errno.h>
#include <gmp.h>
#include <stdint.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_SCOPE_INTERNAL_ACCESS
#include "number_scope.h"
#define MARS_NUMBER_FLOAT_INTERNAL_ACCESS
#include "number_float.h"
#define MARS_NUMBER_REAL_INTERNAL_ACCESS
#include "number_real.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex.h"
#define MARS_NUMBER_MATH_INTERNAL_ACCESS
#include "number_math.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMZ_TEST_INTERNAL_ACCESS
#include "numz_test.h"

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *value, size_t size);
void __real_free(void *value);

static size_t fail_at = SIZE_MAX, allocation_requests, live_allocations, assertions;
static const char *context;

static bool fail_allocation(void)
{
    if (allocation_requests++ != fail_at)
        return false;
    errno = ENOMEM;
    return true;
}

void *__wrap_malloc(size_t size)
{
    void *value = fail_allocation() ? NULL : __real_malloc(size);
    live_allocations += value != NULL;
    return value;
}

void *__wrap_calloc(size_t count, size_t size)
{
    void *value = fail_allocation() ? NULL : __real_calloc(count, size);
    live_allocations += value != NULL;
    return value;
}

void *__wrap_realloc(void *previous, size_t size)
{
    if (fail_allocation())
        return NULL;
    void *value = __real_realloc(previous, size);
    if (value && !previous)
        ++live_allocations;
    if (!value && !size && previous)
        --live_allocations;
    return value;
}

void __wrap_free(void *value)
{
    if (value)
        --live_allocations;
    __real_free(value);
}

static void require(bool ok)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "Real/complex failure: %s; assertion %zu; errno %d\n", context, assertions, errno);
        exit(1);
    }
}

static number_t from_integer(mpz_srcptr integer)
{
    char *text = mpz_get_str(NULL, 10, integer);
    require(text != NULL);
    number_t value = num_create_from_string(text);
    /* The oracle owns this C allocation, so it did not pass through the numerical allocation counter. */
    __real_free(text);
    require(num_is_valid(value));
    return value;
}

static void check_float(const numf_t *value, mpfr_srcptr expected, size_t precision)
{
    numf_view_t view;
    require(value && numf_borrow(value, &view) && view.precision == precision);
    require(view.negative == (mpfr_signbit(expected) != 0));
    mpz_t magnitude;
    mpz_init(magnitude);
    mpz_import(magnitude, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    mpfr_set_z_2exp(actual, magnitude, view.scale, MPFR_RNDN);
    if (view.negative)
        mpfr_neg(actual, actual, MPFR_RNDN);
    require(mpfr_equal_p(actual, expected));
    mpfr_clear(actual);
    mpz_clear(magnitude);
}

static void check_real(const numr_t *value, mpfr_srcptr expected, size_t precision)
{
    require(numr_kind(value) != NUMR_INVALID);
    numf_t *floating = numr_float_copy(value, precision);
    check_float(floating, expected, precision);
    numf_free(floating);
}

static void check_exact(const numr_t *value, const char *expected)
{
    require(numr_kind(value) == NUMR_INTEGER || numr_kind(value) == NUMR_RATIONAL);
    number_t number = numr_exact_copy(value);
    require(num_is_valid(number));
    char *text = num_to_c_string(number);
    require(text && !strcmp(text, expected));
    free(text);
    num_destroy(&number);
}

static void reference_root(mpfr_ptr expected, mpq_srcptr source, size_t precision)
{
    size_t work = precision + mpz_sizeinbase(mpq_numref(source), 2) + 64;
    mpfr_t low, high, rounded;
    mpfr_init2(low, work);
    mpfr_init2(high, work);
    mpfr_init2(rounded, precision);
    for (;;) {
        mpfr_set_prec(low, work);
        mpfr_set_prec(high, work);
        mpfr_set_q(low, source, MPFR_RNDD);
        mpfr_set_q(high, source, MPFR_RNDU);
        mpfr_sqrt(low, low, MPFR_RNDD);
        mpfr_sqrt(high, high, MPFR_RNDU);
        mpfr_set(expected, low, MPFR_RNDN);
        mpfr_set(rounded, high, MPFR_RNDN);
        if (mpfr_equal_p(expected, rounded))
            break;
        require(work < 1048576);
        work *= 2;
    }
    mpfr_clears(low, high, rounded, (mpfr_ptr)0);
}

static void rational_roots(void)
{
    const size_t precisions[] = {1, 2, 3, 24, 53, 64, 106, 107, 128, 256, 1024, 4096};
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1281);
    mpq_t source, absolute;
    mpq_inits(source, absolute, NULL);
    mpfr_t expected, zero;
    mpfr_inits2(2, expected, zero, (mpfr_ptr)0);
    char label[160];
    for (unsigned trial = 0; trial < 96; ++trial) {
        size_t bits = 1 + trial * 137 % 1024;
        mpz_urandomb(mpq_numref(source), random, bits);
        mpz_urandomb(mpq_denref(source), random, bits);
        mpz_setbit(mpq_denref(source), bits - 1);
        if (trial < 16) {
            mpz_set_ui(mpq_numref(source), trial * trial);
            mpz_set_ui(mpq_denref(source), (trial + 1) * (trial + 1));
        }
        if (trial & 1)
            mpq_neg(source, source);
        mpq_canonicalize(source);
        mpq_abs(absolute, source);
        number_t n = from_integer(mpq_numref(source)), d = from_integer(mpq_denref(source));
        number_t ratio = num_div(n, d);
        numr_t real = numr_from_exact(ratio);
        require(numr_kind(&real) != NUMR_INVALID && !numr_precision(&real));
        bool exact_root = mpz_perfect_square_p(mpq_numref(absolute)) && mpz_perfect_square_p(mpq_denref(absolute));
        for (size_t j = 0; j < sizeof(precisions) / sizeof(*precisions); ++j) {
            size_t precision = precisions[j];
            snprintf(label, sizeof(label), "exact ratio/root trial %u, precision %zu", trial, precision);
            context = label;
            mpfr_set_prec(expected, precision);
            mpfr_set_q(expected, source, MPFR_RNDN);
            numf_t *converted = numf_from_fraction(n, d, precision);
            check_float(converted, expected, precision);
            numf_free(converted);
            converted = numr_float_copy(&real, precision);
            check_float(converted, expected, precision);
            numf_free(converted);
            reference_root(expected, absolute, precision);
            number_t positive = num_abs(n);
            converted = numf_sqrt_fraction(positive, d, precision);
            check_float(converted, expected, precision);
            numf_free(converted);
            num_destroy(&positive);
            numc_t *root = numc_sqrt_real(&real, precision);
            require(root != NULL && numc_is_exact(root) == exact_root);
            bool negative = mpq_sgn(source) < 0;
            require(numc_is_real(root) == !negative);
            mpfr_set_zero(zero, 1);
            const numr_t *r = numc_component(root, NUMC_REAL), *i = numc_component(root, NUMC_IMAGINARY);
            check_real(negative ? i : r, expected, precision);
            check_real(negative ? r : i, zero, precision);
            require(numr_precision(negative ? i : r) == (exact_root ? 0 : precision));
            numc_free(root);
            if (negative) {
                errno = 0;
                numr_t rejected = numr_sqrt(&real, precision);
                require(numr_kind(&rejected) == NUMR_INVALID && errno == EDOM);
            }
        }
        numr_destroy(&real);
        num_destroy(&ratio);
        num_destroy(&n);
        num_destroy(&d);
    }
    mpfr_clears(expected, zero, (mpfr_ptr)0);
    mpq_clears(source, absolute, NULL);
    gmp_randclear(random);
}

static void operand_lifetimes(void)
{
    context = "floating operands borrow unchanged sources and own only precision or exact conversions";
    const uint64_t words[] = {UINT64_C(0x123456789abcdef1), 7};
    numf_t *original = numf_from_words(words, 2, -70, true, 80);
    require(original != NULL);
    const numf_t *identity = original;
    numr_t source = numr_take_float(&original);
    require(numr_kind(&source) == NUMR_FLOAT && !original);
    const size_t precisions[] = {16, 53, 80, 106, 256};
    for (size_t i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        size_t p = precisions[i], before = allocation_requests;
        numf_t *owned = NULL;
        const numf_t *operand = numr_float_operand(&source, p, &owned);
        require(operand != NULL);
        require(operand == identity && !owned && allocation_requests == before);
        numf_free(owned);
        numf_view_t unchanged;
        require(numr_borrow_float(&source, &unchanged) && unchanged.precision == 80 && unchanged.negative &&
                unchanged.count == 2 && !memcmp(unchanged.words, words, sizeof(words)));
    }
    numr_destroy(&source);
    numf_t *owned = NULL;
    number_t fraction = num_create_from_frac(2, 3);
    require(num_is_valid(fraction));
    source = numr_from_exact(fraction);
    const numf_t *operand = numr_float_operand(&source, 256, &owned);
    require(operand && operand == owned && numf_precision(operand) == 256);
    numf_free(owned);
    numr_destroy(&source);
    num_destroy(&fraction);
}

static void packed_components(void)
{
    context = "packed complex floats retain independent values, clones and one transactional allocation";
    const size_t counts[] = {0, 1, 2, 5, 17};
    for (size_t a = 0; a < sizeof(counts) / sizeof(*counts); ++a) {
        for (size_t b = 0; b < sizeof(counts) / sizeof(*counts); ++b) {
            uint64_t words[17];
            for (size_t i = 0; i < 17; ++i)
                words[i] = UINT64_C(0x123456789abcdef1) + 2 * i;
            numf_t *real = numf_from_words(words, counts[a], -1300, true, 1088);
            numf_t *imaginary = numf_from_words(words, counts[b], 10000, false, 1088);
            require(real && imaginary);
            size_t before = live_allocations;
            allocation_requests = 0;
            numc_t *value = numc_capture_floats(real, imaginary);
            require(value && allocation_requests == 1 && live_allocations == before + 1);
            numf_free(real);
            numf_free(imaginary);
            numc_t *clone = numc_clone(value), *rounded = numc_with_precision(value, 53);
            require(clone && rounded);
            numc_free(value);
            for (numc_component_t part = NUMC_REAL; part < NUMC_COMPONENT_COUNT; ++part) {
                numf_view_t view;
                size_t n = part == NUMC_REAL ? counts[a] : counts[b];
                require(numr_borrow_float(numc_component(clone, part), &view) && view.count == n &&
                        view.precision == 1088 && view.negative == (part == NUMC_REAL) &&
                        (!n || (!memcmp(view.words, words, n * sizeof(uint64_t)) &&
                                view.scale == (part == NUMC_REAL ? -1300 : 10000))));
            }
            numc_free(clone);
            numc_free(rounded);
        }
    }
    numf_t *real = numf_from_qfloat((qfloat_t){.125, 0}, 53);
    require(real != NULL);
    size_t before = live_allocations;
    allocation_requests = 0;
    fail_at = 0;
    errno = 0;
    require(!numc_capture_floats(real, real) && errno == ENOMEM && live_allocations == before);
    fail_at = SIZE_MAX;
    numf_view_t unchanged;
    require(numf_borrow(real, &unchanged) && unchanged.count == 1 && unchanged.words[0] == 1 &&
            unchanged.scale == -3);
    numf_free(real);
}

static void component_kinds(void)
{
    context = "all integer/rational/float component pairs retain independent ownership and precision";
    number_t integer = num_create_from_long(7), rational = num_create_from_frac(1, 2);
    numf_t *floating = numf_from_qfloat((qfloat_t){1.0, 0x1p-80}, 96);
    numr_t values[] = {numr_from_exact(integer), numr_from_exact(rational), numr_from_float(floating)};
    numf_free(floating);
    num_destroy(&integer);
    num_destroy(&rational);
    mpfr_t expected;
    mpfr_init2(expected, 128);
    for (size_t a = 0; a < 3; ++a) {
        for (size_t b = 0; b < 3; ++b) {
            numc_t *value = numc_create(values + a, values + b);
            require(value && numc_is_exact(value) == (a != 2 && b != 2));
            numc_t *copy = numc_clone(value), *lower = numc_with_precision(value, 7);
            numc_t *higher = numc_with_precision(value, 512);
            numc_t *negative = numc_neg(value), *conjugate = numc_conjugate(value);
            require(copy && lower && higher && negative && conjugate);
            numc_t *owned_negative = numc_clone(value);
            require(owned_negative != NULL);
            size_t sign_requests = allocation_requests;
            require(numc_negate_owned(owned_negative) == owned_negative);
            if (a == 2 && b == 2)
                require(allocation_requests == sign_requests);
            numc_free(value);
            size_t kinds[] = {a + 1, b + 1};
            for (numc_component_t c = NUMC_REAL; c < NUMC_COMPONENT_COUNT; ++c) {
                const numr_t *part = numc_component(copy, c);
                require(numr_kind(part) == (numr_kind_t)kinds[c]);
                require(numr_precision(part) == (kinds[c] == NUMR_FLOAT ? 96 : 0));
                require(numr_kind(numc_component(lower, c)) == (numr_kind_t)kinds[c]);
                require(numr_precision(numc_component(lower, c)) == (kinds[c] == NUMR_FLOAT ? 7 : 0));
                require(numr_precision(numc_component(higher, c)) == (kinds[c] == NUMR_FLOAT ? 512 : 0));
                require(numr_sign(numc_component(negative, c)) == -1);
                require(numr_sign(numc_component(owned_negative, c)) == -1);
                require(numr_precision(numc_component(owned_negative, c)) == (kinds[c] == NUMR_FLOAT ? 96 : 0));
                require(numr_sign(numc_component(conjugate, c)) == (c == NUMC_REAL ? 1 : -1));
                if (kinds[c] != NUMR_FLOAT)
                    check_exact(part, kinds[c] == NUMR_INTEGER ? "7" : "1/2");
                else {
                    mpfr_set_ui(expected, 1, MPFR_RNDN);
                    mpfr_t tail;
                    mpfr_init2(tail, 128);
                    mpfr_set_ui_2exp(tail, 1, -80, MPFR_RNDN);
                    mpfr_add(expected, expected, tail, MPFR_RNDN);
                    check_real(part, expected, 128);
                    mpfr_clear(tail);
                }
            }
            numc_free(copy);
            numc_free(lower);
            numc_free(higher);
            numc_free(negative);
            numc_free(conjugate);
            numc_free(owned_negative);
        }
    }
    mpfr_clear(expected);
    for (size_t i = 0; i < 3; ++i)
        numr_destroy(values + i);
}

static void scopes(void)
{
    context = "embedded real owners survive source temporary scopes";
    const char *text = "123456789123456789123456789123456789123456789123456789123456789";
    numc_t *survivor;
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        number_t source = num_create_from_string(text);
        numr_t component = numr_from_exact(source);
        survivor = numc_create(&component, &component);
        require(survivor != NULL);
        numr_destroy(&component);
        num_scope_view_t view;
        require(num_scope_inspect(scope, &view) && view.owned_values == 1);
    }
    check_exact(numc_component(survivor, NUMC_REAL), text);
    check_exact(numc_component(survivor, NUMC_IMAGINARY), text);
    numc_free(survivor);
}

static void floating_roots(void)
{
    context = "floating real radicands promote without losing precision or extreme exponents";
    const int64_t scales[] = {-10000, -1075, -1074, -81, -1, 0, 1, 1023, 10000};
    const size_t precisions[] = {1, 24, 53, 106, 107, 256};
    const uint64_t words[] = {UINT64_C(0x123456789abcdef1), UINT64_C(0xfedcba9876543210)};
    mpz_t magnitude;
    mpz_init(magnitude);
    mpz_import(magnitude, 2, -1, sizeof(uint64_t), 0, 0, words);
    mpfr_t source, expected;
    mpfr_init2(source, 128);
    mpfr_init2(expected, 2);
    for (size_t s = 0; s < sizeof(scales) / sizeof(*scales); ++s) {
        mpfr_set_z_2exp(source, magnitude, scales[s], MPFR_RNDN);
        for (unsigned negative = 0; negative < 2; ++negative) {
            numf_t *floating = numf_from_words(words, 2, scales[s], negative, 128);
            numr_t real = numr_take_float(&floating);
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                size_t precision = precisions[p];
                mpfr_set_prec(expected, precision);
                mpfr_sqrt(expected, source, MPFR_RNDN);
                numc_t *root = numc_sqrt_real(&real, precision);
                require(root && !numc_is_exact(root) && numc_is_real(root) == !negative);
                check_real(numc_component(root, negative ? NUMC_IMAGINARY : NUMC_REAL), expected, precision);
                require(numr_is_zero(numc_component(root, negative ? NUMC_REAL : NUMC_IMAGINARY)));
                require(numr_precision(numc_component(root, negative ? NUMC_IMAGINARY : NUMC_REAL)) == precision);
                numc_free(root);
            }
            require(numr_precision(&real) == 128 && numr_signbit(&real) == (bool)negative);
            numr_destroy(&real);
        }
    }
    mpfr_clears(source, expected, (mpfr_ptr)0);
    mpz_clear(magnitude);
}

static numr_t real_from_ratio(mpq_srcptr source)
{
    number_t n = from_integer(mpq_numref(source)), d = from_integer(mpq_denref(source));
    number_t ratio = num_div(n, d);
    numr_t result = numr_from_exact(ratio);
    num_destroy(&n);
    num_destroy(&d);
    num_destroy(&ratio);
    require(numr_kind(&result) != NUMR_INVALID);
    return result;
}

static void public_floating_pairs(void)
{
    context = "public homogeneous float columns retain pair precision and register only their result";
    const size_t precisions[] = {53, 106, 256};
    number_t (*const operations[NUMR_OPERATION_COUNT])(number_t, number_t) = {
        num_add, num_sub, num_mul, num_div
    };
    int (*const references[NUMR_OPERATION_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
    };
    size_t saved = num_get_default_prec_bits();
    require(num_set_default_prec_bits(4096) == 0);
    mpfr_t x, y, delta, expected;
    mpfr_inits2(256, x, y, delta, expected, (mpfr_ptr)0);
    for (size_t i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        size_t a_bits = precisions[i], b_bits = precisions[(i + 1) % 3];
        size_t output_bits = a_bits > b_bits ? a_bits : b_bits;
        number_t a = num_float_publish(numf_from_qfloat((qfloat_t){1.0, 0x1p-80}, a_bits));
        number_t b = num_float_publish(numf_from_qfloat((qfloat_t){3.0, 0x1p-95}, b_bits));
        require(num_is_valid(a) && num_is_valid(b));
        mpfr_set_prec(x, a_bits);
        mpfr_set_prec(y, b_bits);
        mpfr_set_prec(expected, output_bits);
        mpfr_set_ui(x, 1, MPFR_RNDN);
        mpfr_set_ui_2exp(delta, 1, -80, MPFR_RNDN);
        mpfr_add(x, x, delta, MPFR_RNDN);
        mpfr_set_ui(y, 3, MPFR_RNDN);
        mpfr_set_ui_2exp(delta, 1, -95, MPFR_RNDN);
        mpfr_add(y, y, delta, MPFR_RNDN);
        {
            NUM_SCOPE(scope);
            require(scope != NULL);
            for (unsigned op = 0; op < NUMR_OPERATION_COUNT; ++op) {
                references[op](expected, x, y, MPFR_RNDN);
                number_t answer = operations[op](a, b);
                require(num_is_valid(answer) && num_get_prec_bits(answer) == output_bits);
                numr_t real = num_real_borrow(answer);
                check_real(&real, expected, output_bits);
                num_scope_view_t view;
                require(num_scope_inspect(scope, &view) && view.owned_values == 1);
                num_destroy(&answer);
                require(num_scope_inspect(scope, &view) && view.owned_values == 0);
                require(num_get_prec_bits(a) == a_bits && num_get_prec_bits(b) == b_bits);
            }
        }
        num_destroy(&a);
        num_destroy(&b);
    }
    mpfr_clears(x, y, delta, expected, (mpfr_ptr)0);
    require(num_set_default_prec_bits(saved) == 0);
}

static void binary_arithmetic(void)
{
    const size_t precisions[] = {1, 2, 3, 24, 53, 58, 106, 128, 256, 1024};
    void (*const operations[NUMR_OPERATION_COUNT])(mpq_ptr, mpq_srcptr, mpq_srcptr) = {
        mpq_add, mpq_sub, mpq_mul, mpq_div
    };
    int (*const rounded_ops[NUMR_OPERATION_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
    };
    size_t premature_rounding_errors[NUMR_OPERATION_COUNT] = {0};
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1284);
    mpq_t sources[3], wanted;
    for (size_t i = 0; i < 3; ++i)
        mpq_init(sources[i]);
    mpq_init(wanted);
    mpfr_t expected, rounded_left, rounded_right, premature;
    mpfr_inits2(2, expected, rounded_left, rounded_right, premature, (mpfr_ptr)0);
    char label[160];
    for (unsigned trial = 0; trial < 48; ++trial) {
        size_t bits = 1 + trial * 71 % 256;
        mpz_urandomb(mpq_numref(sources[0]), random, bits);
        mpz_setbit(mpq_numref(sources[0]), bits - 1);
        mpz_set_ui(mpq_denref(sources[0]), 1);
        mpz_urandomb(mpq_numref(sources[1]), random, bits);
        mpz_setbit(mpq_numref(sources[1]), bits - 1);
        mpz_urandomb(mpq_denref(sources[1]), random, bits + 1);
        mpz_setbit(mpq_denref(sources[1]), bits);
        if (trial % 3 == 0) {
            mpz_set_ui(mpq_denref(sources[1]), 1);
            mpz_mul_2exp(mpq_denref(sources[1]), mpq_denref(sources[1]), bits + 13);
        }
        mpq_canonicalize(sources[1]);
        mpz_urandomb(mpq_numref(sources[2]), random, bits);
        mpz_setbit(mpq_numref(sources[2]), bits - 1);
        mpz_set_ui(mpq_denref(sources[2]), 1);
        for (size_t i = 0; i < 3; ++i)
            if ((trial >> i) & 1)
                mpq_neg(sources[i], sources[i]);
        uint64_t words[4] = {0};
        size_t count = 0;
        mpz_export(words, &count, -1, sizeof(*words), 0, 0, mpq_numref(sources[2]));
        int64_t scale = (int64_t)(trial % 7) * 91 - 273;
        numf_t *floating = numf_from_words(words, count, scale, mpq_sgn(sources[2]) < 0, 256);
        if (scale < 0)
            mpq_div_2exp(sources[2], sources[2], -scale);
        else
            mpq_mul_2exp(sources[2], sources[2], scale);
        numr_t values[] = {real_from_ratio(sources[0]), real_from_ratio(sources[1]), numr_take_float(&floating)};
        require(numr_kind(values + 2) == NUMR_FLOAT);
        for (size_t a = 0; a < 3; ++a) {
            for (size_t b = 0; b < 3; ++b) {
                for (numr_operation_t operation = NUMR_ADD; operation < NUMR_OPERATION_COUNT; ++operation) {
                    operations[operation](wanted, sources[a], sources[b]);
                    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                        size_t precision = precisions[p];
                        snprintf(label, sizeof(label), "binary trial %u, pair %zu/%zu, operation %u, precision %zu",
                                 trial, a, b, operation, precision);
                        context = label;
                        numr_t result = numr_binary(values + a, values + b, operation, precision);
                        if (a != 2 && b != 2) {
                            char *text = mpq_get_str(NULL, 10, wanted);
                            check_exact(&result, text);
                            __real_free(text);
                        } else {
                            mpfr_set_prec(expected, precision);
                            mpfr_set_q(expected, wanted, MPFR_RNDN);
                            require(numr_kind(&result) == NUMR_FLOAT && numr_precision(&result) == precision);
                            check_real(&result, expected, precision);
                            if (a != b) {
                                mpfr_set_prec(rounded_left, a == 2 ? 256 : precision);
                                mpfr_set_prec(rounded_right, b == 2 ? 256 : precision);
                                mpfr_set_prec(premature, precision);
                                mpfr_set_q(rounded_left, sources[a], MPFR_RNDN);
                                mpfr_set_q(rounded_right, sources[b], MPFR_RNDN);
                                rounded_ops[operation](premature, rounded_left, rounded_right, MPFR_RNDN);
                                premature_rounding_errors[operation] += !mpfr_equal_p(premature, expected);
                            }
                        }
                        numr_destroy(&result);
                    }
                }
            }
        }
        for (size_t i = 0; i < 3; ++i)
            numr_destroy(values + i);
    }
    context = "the exact oracle detects premature operand rounding in every arithmetic column";
    for (size_t i = 0; i < NUMR_OPERATION_COUNT; ++i)
        require(premature_rounding_errors[i] != 0);
    for (size_t i = 0; i < 3; ++i)
        mpq_clear(sources[i]);
    mpq_clear(wanted);
    mpfr_clears(expected, rounded_left, rounded_right, premature, (mpfr_ptr)0);
    gmp_randclear(random);
}

static void mixed_limits(void)
{
    context = "mixed non-dyadic sums at extreme exponents never allocate an exponent-sized integer";
    const uint64_t word = 1;
    const int64_t scales[] = {INT64_MIN, INT64_MAX};
    number_t fraction = num_create_from_frac(2, 3);
    numr_t exact = numr_from_exact(fraction);
    num_destroy(&fraction);
    for (size_t s = 0; s < 2; ++s) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            numf_t *source = numf_from_words(&word, 1, scales[s], negative, 106);
            numr_t floating = numr_take_float(&source);
            for (numr_operation_t operation = NUMR_ADD; operation <= NUMR_SUBTRACT; ++operation) {
                for (unsigned reversed = 0; reversed < 2; ++reversed) {
                    numr_t result = numr_binary(reversed ? &exact : &floating, reversed ? &floating : &exact,
                                               operation, 53);
                    numf_view_t view;
                    require(numr_borrow_float(&result, &view));
                    bool sign = s ? negative != (reversed && operation == NUMR_SUBTRACT) :
                                    !reversed && operation == NUMR_SUBTRACT;
                    require(view.negative == sign && view.precision == 53);
                    if (s) {
                        require(view.count == 1 && view.words[0] == 1 && view.scale == INT64_MAX);
                    } else {
                        mpfr_t expected;
                        mpfr_init2(expected, 53);
                        mpfr_set_ui(expected, 2, MPFR_RNDN);
                        mpfr_div_ui(expected, expected, 3, MPFR_RNDN);
                        if (sign)
                            mpfr_neg(expected, expected, MPFR_RNDN);
                        check_real(&result, expected, 53);
                        mpfr_clear(expected);
                    }
                    numr_destroy(&result);
                }
            }
            numr_destroy(&floating);
        }
    }
    numf_t *small = numf_from_words(&word, 1, INT64_MIN, false, 106);
    numr_t low = numr_take_float(&small);
    fraction = num_create_from_frac(4, 5);
    numr_t boundary_ratio = numr_from_exact(fraction);
    num_destroy(&fraction);
    numr_t rounded = numr_binary(&low, &boundary_ratio, NUMR_MULTIPLY, 1);
    numf_view_t rounded_view;
    require(numr_borrow_float(&rounded, &rounded_view) && rounded_view.count == 1 &&
            rounded_view.words[0] == 1 && rounded_view.scale == INT64_MIN);
    numr_destroy(&rounded);
    numr_destroy(&boundary_ratio);
    rounded = numr_binary(&exact, &low, NUMR_DIVIDE, 53);
    numf_t *normal = numr_float_copy(&exact, 53);
    numf_view_t normal_view;
    require(numf_borrow(normal, &normal_view) && numr_borrow_float(&rounded, &rounded_view));
    require(rounded_view.count == normal_view.count &&
            (__int128)rounded_view.scale == (__int128)normal_view.scale - INT64_MIN &&
            !memcmp(rounded_view.words, normal_view.words, normal_view.count * sizeof(uint64_t)));
    numf_free(normal);
    numr_destroy(&rounded);
    numr_destroy(&low);
    numr_t invalid = {0};
    errno = 0;
    numr_t result = numr_binary(&exact, &invalid, NUMR_ADD, 53);
    require(numr_kind(&result) == NUMR_INVALID && errno == EINVAL);
    result = numr_binary(&exact, &exact, NUMR_OPERATION_COUNT, 53);
    require(numr_kind(&result) == NUMR_INVALID && errno == EINVAL);
    result = numr_binary(&exact, &exact, NUMR_ADD, 0);
    require(numr_kind(&result) == NUMR_INVALID && errno == EINVAL);
    numr_destroy(&exact);
}

static void mixed_cancellation(void)
{
    context = "subtracting a 256-bit approximation from exact one-third keeps the cancellation residual";
    number_t fraction = num_create_from_frac(1, 3);
    numr_t exact = numr_from_exact(fraction);
    num_destroy(&fraction);
    numf_t *converted = numr_float_copy(&exact, 256);
    numr_t floating = numr_take_float(&converted);
    mpq_t source, approximation, wanted;
    mpq_inits(source, approximation, wanted, NULL);
    mpq_set_ui(source, 1, 3);
    mpfr_t high, expected;
    mpfr_init2(high, 256);
    mpfr_init2(expected, 53);
    mpfr_set_q(high, source, MPFR_RNDN);
    mpfr_get_q(approximation, high);
    mpq_sub(wanted, approximation, source);
    mpfr_set_q(expected, wanted, MPFR_RNDN);
    numr_t result = numr_binary(&floating, &exact, NUMR_SUBTRACT, 53);
    require(!numr_is_zero(&result));
    check_real(&result, expected, 53);
    numr_destroy(&result);
    result = numr_binary(&exact, &floating, NUMR_SUBTRACT, 53);
    mpfr_neg(expected, expected, MPFR_RNDN);
    check_real(&result, expected, 53);
    numr_destroy(&result);
    numr_destroy(&exact);
    numr_destroy(&floating);
    mpfr_clears(high, expected, (mpfr_ptr)0);
    mpq_clears(source, approximation, wanted, NULL);
}

static void mixed_failures(void)
{
    context = "mixed arithmetic allocation failures preserve both sources and scoped result ownership";
    number_t fraction = num_create_from_string("123456789123456789123456789123456789/1777777777777777");
    numr_t exact = numr_from_exact(fraction);
    num_destroy(&fraction);
    const uint64_t words[] = {UINT64_C(0x123456789abcdef1), UINT64_C(0xfedcba9876543210)};
    numf_t *converted = numf_from_words(words, 2, -131, false, 128);
    numr_t floating = numr_take_float(&converted);
    size_t before = live_allocations;
    for (numr_operation_t operation = NUMR_ADD; operation < NUMR_OPERATION_COUNT; ++operation) {
        for (unsigned reverse = 0; reverse < 2; ++reverse) {
            const numr_t *left = reverse ? &exact : &floating, *right = reverse ? &floating : &exact;
            allocation_requests = 0;
            numr_t probe = numr_binary(left, right, operation, 106);
            require(numr_kind(&probe) == NUMR_FLOAT);
            size_t count = allocation_requests;
            numr_destroy(&probe);
            require(live_allocations == before);
            for (size_t failure = 0; failure <= count; ++failure) {
                allocation_requests = 0;
                fail_at = failure;
                errno = 0;
                numr_t result = numr_binary(left, right, operation, 106);
                fail_at = SIZE_MAX;
                if (numr_kind(&result) == NUMR_INVALID)
                    require(errno == ENOMEM);
                else
                    require(numr_precision(&result) == 106);
                numr_destroy(&result);
                require(live_allocations == before && numr_kind(&exact) == NUMR_RATIONAL);
                require(numr_precision(&floating) == 128);
            }
        }
    }
    numr_t survivor;
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        survivor = numr_binary(&exact, &exact, NUMR_MULTIPLY, 53);
        require(numr_kind(&survivor) == NUMR_RATIONAL);
        num_scope_view_t view;
        require(num_scope_inspect(scope, &view) && view.owned_values == 0);
    }
    numr_t copy = numr_clone(&survivor);
    require(numr_kind(&copy) == NUMR_RATIONAL);
    numr_destroy(&copy);
    numr_destroy(&survivor);
    numr_destroy(&exact);
    numr_destroy(&floating);
}

static void zero_and_errors(void)
{
    context = "signed zero, invalid indices, real domains and transactional component transfer";
    numr_t invalid = {0};
    require(numr_kind(NULL) == NUMR_INVALID && !numr_is_zero(NULL) && !numr_is_zero(&invalid));
    require(!numc_clone(NULL) && !numc_component(NULL, NUMC_REAL));
    require(!numc_create(&invalid, &invalid) && !numc_with_precision(NULL, 53));
    for (unsigned sign = 0; sign < 2; ++sign) {
        numf_t *zero = numf_from_words(NULL, 0, 0, sign, 106);
        numr_t real = numr_take_float(&zero);
        require(!zero && numr_kind(&real) == NUMR_FLOAT && numr_is_zero(&real) && numr_signbit(&real) == sign);
        numc_t *root = numc_sqrt_real(&real, 128);
        require(root && numc_is_real(root));
        require(numr_signbit(numc_component(root, NUMC_REAL)) == sign);
        require(numr_precision(numc_component(root, NUMC_REAL)) == 128);
        require(!numr_precision(numc_component(root, NUMC_IMAGINARY)));
        numc_t *conjugate = numc_conjugate(root);
        require(conjugate && numc_is_real(conjugate));
        numc_free(conjugate);
        numc_free(root);
        numr_t negated = numr_neg(&real);
        require(numr_signbit(&negated) != numr_signbit(&real));
        numr_destroy(&negated);
        require(!numc_sqrt_real(&real, 0) && !numc_take(&real, &real) && numr_kind(&real) == NUMR_FLOAT);
        numr_destroy(&real);
    }
    numr_destroy(NULL);
    numr_destroy(&invalid);
    numc_free(NULL);
    number_t zero = num_new(), negative = num_create_from_long(-7);
    numf_t *converted = numf_from_fraction(zero, negative, 53);
    numf_view_t view;
    require(converted && numf_borrow(converted, &view) && !view.count && !view.negative);
    numf_free(converted);
    require(!numf_from_fraction(negative, zero, 53) && errno == EDOM);
    require(!numf_sqrt_fraction(negative, zero, 53) && errno == EDOM);
    num_destroy(&zero);
    num_destroy(&negative);
}

static void scalar_complex_sums(void)
{
    context = "scalar addition/subtraction preserves complex cut sides and exact real components";
    number_t third = num_create_from_frac(1, 3), seventh = num_create_from_frac(1, 7);
    numr_t real = num_real_borrow(third), scalar = num_real_borrow(seventh);
    const size_t precisions[] = {53, 106, 256};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        for (unsigned sign = 0; sign < 2; ++sign) {
            numf_t *zero = numf_from_words(NULL, 0, 0, sign, precision);
            numr_t imaginary = numr_take_float(&zero);
            numc_t *value = numc_create(&real, &imaginary);
            require(value != NULL);
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                for (unsigned scalar_left = 0; scalar_left < 2; ++scalar_left) {
                    numr_operation_t operation = subtract ? NUMR_SUBTRACT : NUMR_ADD;
                    number_t expected = subtract ? num_sub(scalar_left ? seventh : third,
                                                              scalar_left ? third : seventh)
                                                 : num_add(third, seventh);
                    size_t before = live_allocations;
                    allocation_requests = 0;
                    numc_t *probe = numc_real_binary(value, &scalar, operation, scalar_left, precision);
                    size_t count = allocation_requests;
                    require(probe != NULL);
                    numc_free(probe);
                    require(live_allocations == before);
                    for (size_t failure = 0; failure <= count; ++failure) {
                        allocation_requests = 0;
                        fail_at = failure;
                        errno = 0;
                        numc_t *result = numc_real_binary(value, &scalar, operation, scalar_left, precision);
                        int reported = errno;
                        fail_at = SIZE_MAX;
                        require((result != NULL) == (failure == count));
                        if (result) {
                            number_t component = numr_exact_copy(numc_component(result, NUMC_REAL));
                            require(num_eq(component, expected));
                            num_destroy(&component);
                            const numr_t *im = numc_component(result, NUMC_IMAGINARY);
                            require(numr_is_zero(im) && numr_signbit(im) == (sign != (subtract && scalar_left)));
                            require(numr_precision(im) == precision);
                        } else
                            require(reported == ENOMEM);
                        numc_free(result);
                        require(live_allocations == before);
                        require(numr_signbit(numc_component(value, NUMC_IMAGINARY)) == sign);
                    }
                    num_destroy(&expected);
                }
            }
            numc_free(value);
            numr_destroy(&imaginary);
        }
    }
    num_destroy(&third);
    num_destroy(&seventh);
}

static void arithmetic_failures(void)
{
    context = "every complex binary allocation failure retains ENOMEM and both live operands";
    number_t inputs[] = {num_create_from_frac(17, 43), num_create_from_frac(103, 43),
                           num_create_from_frac(-2, 7), num_create_from_frac(1, 3)};
    numr_t coordinates[4] = {0};
    for (unsigned i = 0; i < 4; ++i) {
        require(num_is_valid(inputs[i]));
        coordinates[i] = numr_from_exact(inputs[i]);
        require(numr_kind(coordinates + i) != NUMR_INVALID);
        num_destroy(inputs + i);
    }
    for (unsigned floating = 0; floating < 2; ++floating) {
        numr_t converted = {0};
        if (floating) {
            numf_t *value = numf_from_qfloat((qfloat_t){1.0, 0x1p-80}, 106);
            converted = numr_take_float(&value);
            require(numr_kind(&converted) == NUMR_FLOAT);
        }
        numc_t *a = numc_create(floating ? &converted : coordinates, coordinates + 1);
        numc_t *b = numc_create(coordinates + 2, coordinates + 3);
        require(a != NULL && b != NULL);
        size_t before = live_allocations;
        for (numr_operation_t operation = NUMR_ADD; operation < NUMR_OPERATION_COUNT; ++operation) {
            allocation_requests = 0;
            numc_t *probe = numc_binary(a, b, operation, 106);
            size_t count = allocation_requests;
            require(probe != NULL);
            numc_free(probe);
            require(live_allocations == before);
            for (size_t failure = 0; failure <= count; ++failure) {
                allocation_requests = 0;
                fail_at = failure;
                errno = 0;
                numc_t *result = numc_binary(a, b, operation, 106);
                int reported = errno;
                fail_at = SIZE_MAX;
                require((result != NULL) == (failure == count));
                if (!result)
                    require(reported == ENOMEM);
                numc_free(result);
                require(live_allocations == before);
                require(numr_kind(numc_component(a, NUMC_REAL)) == (floating ? NUMR_FLOAT : NUMR_RATIONAL));
                require(numr_kind(numc_component(a, NUMC_IMAGINARY)) == NUMR_RATIONAL);
            }
        }
        numc_free(a);
        numc_free(b);
        numr_destroy(&converted);
    }
    for (unsigned i = 0; i < 4; ++i)
        numr_destroy(coordinates + i);
}

static void failures(void)
{
    context = "every complex-capture allocation failure preserves source ownership";
    number_t fraction = num_create_from_frac(2, 7);
    numr_t real = numr_from_exact(fraction);
    num_destroy(&fraction);
    numf_t *floating = numf_from_qfloat((qfloat_t){1.0, 0x1p-80}, 106);
    numr_t imaginary = numr_take_float(&floating);
    size_t before = live_allocations;
    allocation_requests = 0;
    numc_t *probe = numc_create(&real, &imaginary);
    require(probe != NULL);
    size_t count = allocation_requests;
    numc_free(probe);
    require(live_allocations == before && count >= 3);
    for (size_t failure = 0; failure <= count; ++failure) {
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        numc_t *result = numc_create(&real, &imaginary);
        fail_at = SIZE_MAX;
        require((result != NULL) == (failure == count));
        if (!result)
            require(errno == ENOMEM);
        numc_free(result);
        require(live_allocations == before);
        check_exact(&real, "2/7");
        require(numr_kind(&imaginary) == NUMR_FLOAT && numr_precision(&imaginary) == 106);
    }
    allocation_requests = 0;
    fail_at = 0;
    require(!numc_take(&real, &imaginary));
    fail_at = SIZE_MAX;
    require(live_allocations == before && numr_kind(&real) == NUMR_RATIONAL && numr_kind(&imaginary) == NUMR_FLOAT);
    numc_t *taken = numc_take(&real, &imaginary);
    require(taken && numr_kind(&real) == NUMR_INVALID && numr_kind(&imaginary) == NUMR_INVALID);
    numc_free(taken);
}

static numc_t *change_precision(const numc_t *value)
{
    return numc_with_precision(value, 256);
}

static numc_t *owned_negative_copy(const numc_t *value)
{
    numc_t *copy = numc_clone(value);
    return copy ? numc_negate_owned(copy) : NULL;
}

static void operation_failures(void)
{
    context = "allocation failures in complex copies, signs and roots preserve all live owners";
    number_t fraction = num_create_from_frac(-2, 7);
    numr_t real = numr_from_exact(fraction);
    num_destroy(&fraction);
    numf_t *floating = numf_from_qfloat((qfloat_t){1.0, 0x1p-80}, 106);
    numr_t imaginary = numr_take_float(&floating);
    numc_t *source = numc_create(&real, &imaginary);
    numc_t *(*const operations[])(const numc_t *) = {
        numc_clone, change_precision, numc_neg, numc_conjugate, owned_negative_copy
    };
    size_t before = live_allocations;
    for (size_t operation = 0; operation < sizeof(operations) / sizeof(*operations); ++operation) {
        allocation_requests = 0;
        numc_t *probe = operations[operation](source);
        require(probe != NULL);
        size_t count = allocation_requests;
        numc_free(probe);
        for (size_t failure = 0; failure <= count; ++failure) {
            allocation_requests = 0;
            fail_at = failure;
            errno = 0;
            numc_t *result = operations[operation](source);
            fail_at = SIZE_MAX;
            require((result != NULL) == (failure == count));
            if (!result)
                require(errno == ENOMEM);
            numc_free(result);
            require(live_allocations == before);
            check_exact(numc_component(source, NUMC_REAL), "-2/7");
            require(numr_precision(numc_component(source, NUMC_IMAGINARY)) == 106);
        }
    }
    mpq_t ratio;
    mpq_init(ratio);
    mpq_set_ui(ratio, 2, 7);
    mpfr_t expected;
    mpfr_init2(expected, 128);
    reference_root(expected, ratio, 128);
    allocation_requests = 0;
    numc_t *probe = numc_sqrt_real(&real, 128);
    require(probe != NULL);
    size_t count = allocation_requests;
    numc_free(probe);
    for (size_t failure = 0; failure <= count; ++failure) {
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        numc_t *result = numc_sqrt_real(&real, 128);
        fail_at = SIZE_MAX;
        if (result) {
            require(numr_is_zero(numc_component(result, NUMC_REAL)));
            check_real(numc_component(result, NUMC_IMAGINARY), expected, 128);
        }
        else
            require(errno == ENOMEM);
        numc_free(result);
        require(live_allocations == before);
        check_exact(&real, "-2/7");
    }
    mpfr_clear(expected);
    mpq_clear(ratio);
    numc_free(source);
    numr_destroy(&real);
    numr_destroy(&imaginary);
}

typedef struct {
    size_t count;
    bool nested;
    size_t capacity;
} workspace_case_t;

static void *workspace_values(void *context)
{
    const workspace_case_t *row = context;
    numf_t *last = NULL;
    for (uint64_t word = 1; word <= row->count; ++word) {
        numf_t *next = numf_from_words(&word, 1, 0, false, 128);
        numf_free(last);
        last = next;
        if (!last)
            return NULL;
    }
    if (row->nested) {
        workspace_case_t inner = {17, false, 0};
        numf_t *child = numf_workspace_run(workspace_values, &inner);
        if (!child) {
            numf_free(last);
            return NULL;
        }
        numf_free(child);
    }
    if (!numf_escape(&last)) {
        numf_free(last);
        return NULL;
    }
    return last;
}

/* A one-byte region forces the heap path independently of temporary free-list reuse. */
static numf_t *run_workspace_case(workspace_case_t *row)
{
    return row->capacity ? numf_workspace_run_sized(workspace_values, row, row->capacity) :
                           numf_workspace_run(workspace_values, row);
}

typedef struct {
    number_t public;
    numr_t real;
} workspace_publication_t;

static void *workspace_publication(void *context)
{
    workspace_publication_t *out = context;
    uint64_t word = 7;
    numf_t *value = numf_from_words(&word, 1, 0, false, 128);
    if (!value)
        return NULL;
    out->real = numr_take_float(&value);
    numf_free(value);
    if (numr_kind(&out->real) == NUMR_INVALID)
        return NULL;
    out->public = num_create_from_double(.25);
    if (!num_is_valid(out->public)) {
        numr_destroy(&out->real);
        return NULL;
    }
    return out;
}

static void finite_workspaces(void)
{
    context = "temporary finite regions, nesting, heap fallback and every escaping allocation failure";
    const workspace_case_t rows[] = {{16, false, 0}, {16, true, 0}, {1000, false, 1}, {1000, true, 1}};
    mpfr_t expected;
    mpfr_init2(expected, 128);
    for (size_t i = 0; i < sizeof(rows) / sizeof(*rows); ++i) {
        workspace_case_t row = rows[i];
        mpfr_set_ui(expected, row.count, MPFR_RNDN);
        size_t before = live_allocations;
        allocation_requests = 0;
        numf_t *probe = run_workspace_case(&row);
        require(probe != NULL);
        size_t count = allocation_requests;
        require(count >= 1 && (row.count < 1000 || count > 1));
        check_float(probe, expected, 128);
        numf_free(probe);
        require(live_allocations == before);
        for (size_t failure = 0; failure <= count; ++failure) {
            allocation_requests = 0;
            fail_at = failure;
            errno = 0;
            numf_t *result = run_workspace_case(&row);
            fail_at = SIZE_MAX;
            require((result != NULL) == (failure == count));
            if (result)
                check_float(result, expected, 128);
            else
                require(errno == ENOMEM);
            numf_free(result);
            require(live_allocations == before);
            uint64_t word = 9;
            numf_t *outside = numf_from_words(&word, 1, 0, false, 128);
            require(outside && live_allocations == before + 1);
            numf_free(outside);
            require(live_allocations == before);
        }
    }
    size_t before = live_allocations;
    allocation_requests = 0;
    workspace_publication_t published = {0};
    require(numf_workspace_run(workspace_publication, &published) == &published);
    size_t count = allocation_requests;
    num_destroy(&published.public);
    numr_destroy(&published.real);
    require(live_allocations == before);
    for (size_t failure = 0; failure <= count; ++failure) {
        published = (workspace_publication_t){0};
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        bool ok = numf_workspace_run(workspace_publication, &published) != NULL;
        fail_at = SIZE_MAX;
        require(ok == (failure == count));
        if (ok) {
            workspace_case_t overwrite = {1000, false, 0};
            numf_t *temporary = numf_workspace_run(workspace_values, &overwrite);
            require(temporary != NULL);
            numf_free(temporary);
            numr_t borrowed = num_real_borrow(published.public);
            mpfr_set_d(expected, .25, MPFR_RNDN);
            check_real(&borrowed, expected, num_get_effective_prec_bits(published.public));
            mpfr_set_ui(expected, 7, MPFR_RNDN);
            check_real(&published.real, expected, 128);
        } else
            require(errno == ENOMEM);
        num_destroy(&published.public);
        numr_destroy(&published.real);
        require(live_allocations == before);
    }
    errno = 0;
    require(!numf_workspace_run(NULL, NULL) && errno == EINVAL);
    numf_t *empty = NULL;
    errno = 0;
    require(!numf_escape(&empty) && errno == EINVAL);
    mpfr_clear(expected);
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "arithmetic")) {
        arithmetic_failures();
        require(!live_allocations);
        printf("PASS isolated complex arithmetic failures: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "signs")) {
        operation_failures();
        require(!live_allocations);
        printf("PASS isolated owning signs and failures: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "workspace")) {
        finite_workspaces();
        require(!live_allocations);
        printf("PASS isolated finite workspace ownership: %zu assertions\n", assertions);
        return 0;
    }
    context = "initial real/complex storage state";
    require(!live_allocations);
    zero_and_errors();
    operand_lifetimes();
    packed_components();
    component_kinds();
    scopes();
    rational_roots();
    floating_roots();
    binary_arithmetic();
    public_floating_pairs();
    mixed_limits();
    mixed_cancellation();
    mixed_failures();
    scalar_complex_sums();
    arithmetic_failures();
    failures();
    operation_failures();
    finite_workspaces();
    numz_test_release_idle_storage();
    require(!live_allocations);
    printf("PASS real arithmetic, complex component ownership and roots: %zu assertions\n", assertions);
    return 0;
}
