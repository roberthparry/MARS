/**
 * @file test_norm.c
 * @brief Exact-rational norm references, midpoint neighbours and exponent-safe public magnitude checks.
 *
 * Independent rational square accumulation precedes one final MPFR root. Dense finite and exact
 * Cartesian coordinates cover real/complex hypot, absolute values, mixed ownership and hardware modes.
 * Extreme native exponents are checked through borrowed views rather than decimal conversion.
 * No memory-analysis tool or runtime is used by these ordinary numerical regressions.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <gmp.h>
#include <limits.h>
#include <mpfr.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__real_realloc(void *value, size_t bytes);

static size_t fail_at = SIZE_MAX, allocation_requests;
static size_t assertions;
static const char *context;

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

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL norm: %s assertion=%zu errno=%d\n", context, assertions, errno);
        abort();
    }
}

static void compare(number2_t result, mpq_srcptr square, size_t precision)
{
    require(num2_is_valid(result) && num2_is_real(result));
    mpfr_t high, low, actual;
    mpfr_inits2(precision, actual, (mpfr_ptr)0);
    mpfr_init2(high, precision + 512);
    mpfr_init2(low, precision + 256);
    mpfr_set_q(low, square, MPFR_RNDN);
    mpfr_sqrt(low, low, MPFR_RNDN);
    mpfr_prec_round(low, precision, MPFR_RNDN);
    mpfr_set_q(high, square, MPFR_RNDN);
    mpfr_sqrt(high, high, MPFR_RNDN);
    mpfr_prec_round(high, precision, MPFR_RNDN);
    require(mpfr_equal_p(low, high));
    mpq_t exact;
    mpq_t rounded;
    mpq_inits(exact, rounded, (mpq_ptr)0);
    require(test_num2_to_q(result, exact));
    mpfr_set_q(actual, exact, MPFR_RNDN);
    if (!mpfr_equal_p(actual, high)) {
        mpfr_fprintf(stderr, "actual=%Ra expected=%Ra\n", actual, high);
        require(false);
    }
    require(!mpfr_signbit(actual));
    mpfr_get_q(rounded, high);
    require(mpq_equal(exact, rounded));
    mpq_clears(exact, rounded, (mpq_ptr)0);
    mpfr_clears(high, low, actual, (mpfr_ptr)0);
}

static void finite_cases(void)
{
    const size_t precisions[] = {1, 2, 3, 24, 53, 106, 256, 1024, 4096, 8192};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpq_t sum, term, rational;
    mpq_inits(sum, term, rational, (mpq_ptr)0);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num2_set_default_prec_bits(precision));
        mpfr_t input;
        mpfr_init2(input, precision);
        for (unsigned variant = 0; variant < 8; ++variant) {
            require(!fesetround(modes[variant % 4]));
            number2_t parts[4] = {0};
            mpq_set_ui(sum, 0, 1);
            for (unsigned coordinate = 0; coordinate < 4; ++coordinate) {
                mpfr_set_si(input, 17 + 6 * coordinate + variant, MPFR_RNDN);
                mpfr_div_ui(input, input, 43 + 8 * coordinate, MPFR_RNDN);
                if ((coordinate + variant) % 2)
                    mpfr_neg(input, input, MPFR_RNDN);
                if (variant == 1)
                    mpfr_set_zero(input, -1);
                if (variant == 2 && coordinate)
                    mpfr_div_2ui(input, input, 2 * precision + 64, MPFR_RNDN);
                parts[coordinate] = test_num2_from_mpfr(input);
                require(num2_is_valid(parts[coordinate]));
                mpfr_get_q(rational, input);
                mpq_mul(term, rational, rational);
                mpq_add(sum, sum, term);
                if (coordinate == 1) {
                    number2_t answer = num2_hypot(parts[0], parts[1]);
                    compare(answer, sum, precision);
                    num2_destroy(&answer);
                    number2_t z = num2_create_from_parts(parts[0], parts[1]);
                    answer = num2_abs(z);
                    compare(answer, sum, precision);
                    num2_destroy(&answer);
                    num2_destroy(&z);
                }
            }
            number2_t z = num2_create_from_parts(parts[0], parts[1]);
            number2_t w = num2_create_from_parts(parts[2], parts[3]);
            number2_t answer = num2_hypot(z, w);
            compare(answer, sum, precision);
            require(fegetround() == modes[variant % 4]);
            num2_destroy(&answer);
            num2_destroy(&z);
            num2_destroy(&w);
            for (unsigned coordinate = 0; coordinate < 4; ++coordinate)
                num2_destroy(parts + coordinate);
        }
        mpfr_clear(input);
    }
    mpq_clears(sum, term, rational, (mpq_ptr)0);
    require(!fesetround(saved));
}

static void exact_and_midpoints(void)
{
    const size_t precisions[] = {1, 2, 53, 256};
    for (size_t p = 0; p < 4; ++p) {
        require(!num2_set_default_prec_bits(precisions[p]));
        number2_t a = num2_create_from_string("3/7"), b = num2_create_from_string("4/7");
        number2_t expected = num2_create_from_string("5/7"), result = num2_hypot(a, b);
        require(num2_is_valid(result) && num2_is_exact(result) && num2_eq(result, expected));
        num2_destroy(&result);
        num2_destroy(&expected);
        num2_destroy(&a);
        num2_destroy(&b);
        a = num2_create_from_long(3);
        b = num2_float_publish(numf_from_words((uint64_t[]){1}, 1, 2, false, precisions[p]));
        result = num2_hypot(a, b);
        mpq_t square;
        mpq_init(square);
        mpq_set_ui(square, 25, 1);
        compare(result, square, precisions[p]);
        require(!num2_is_exact(result));
        mpq_clear(square);
        num2_destroy(&result);
        num2_destroy(&a);
        num2_destroy(&b);
        /* sqrt(3^2+4^2)=5 is an exact target midpoint at two significant bits. */
        for (unsigned mixed = 0; mixed < 2; ++mixed) {
            a = mixed ? num2_create_from_long(3) : num2_float_publish(numf_from_words((uint64_t[]){3}, 1, 0, false, 8));
            b = num2_float_publish(numf_from_words((uint64_t[]){1}, 1, 2, false, 8));
            result = num2_hypot(a, b);
            mpq_t square;
            mpq_init(square);
            mpq_set_ui(square, 25, 1);
            compare(result, square, 8);
            mpq_clear(square);
            num2_destroy(&result);
            num2_destroy(&a);
            num2_destroy(&b);
        }
    }
    /* A tiny orthogonal component places an exact input midpoint strictly above its tie. */
    const uint64_t three = 3, one = 1;
    numf_t *a = numf_from_words(&three, 1, 0, false, 128);
    numf_t *b = numf_from_words(&one, 1, -10000, false, 128);
    const numf_t *parts[] = {a, b};
    numf_t *result = numf_norm(parts, 2, 1);
    numf_view_t view;
    require(result && numf_borrow(result, &view) && view.count == 1 && view.words[0] == 1 && view.scale == 2);
    numf_free(result);
    numf_free(a);
    numf_free(b);
    a = numf_from_words(&three, 1, 0, false, 128);
    b = numf_from_words(&one, 1, 2, false, 128);
    parts[0] = a;
    parts[1] = b;
    result = numf_norm(parts, 2, 2);
    require(result && numf_borrow(result, &view) && view.count == 1 && view.words[0] == 1 && view.scale == 2);
    numf_free(result);
    numf_free(a);
    numf_free(b);
}

static void dense_rounding(void)
{
    const size_t precisions[] = {1, 2, 3, 16, 24, 53, 64, 65, 106, 128, 256, 511, 512, 513, 1024, 4096};
    uint64_t state = UINT64_C(0xa0b1c2d3e4f56789);
    mpq_t sum, coordinate, term;
    mpq_inits(sum, coordinate, term, (mpq_ptr)0);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        for (unsigned trial = 0; trial < 192; ++trial) {
            numf_t *values[4] = {0};
            const numf_t *arguments[4];
            mpq_set_ui(sum, 0, 1);
            for (unsigned c = 0; c < 4; ++c) {
                uint64_t words[65];
                size_t count = (precision + 63) / 64;
                for (size_t k = 0; k < count; ++k) {
                    state ^= state << 13;
                    state ^= state >> 7;
                    state ^= state << 17;
                    words[k] = state;
                }
                words[count - 1] |= UINT64_C(1) << 63;
                int64_t scale = -(int64_t)(count * 64) - (trial % 7 ? 0 : c * (precision + 32));
                values[c] = numf_from_words(words, count, scale, c & 1, precision);
                arguments[c] = values[c];
                number2_t value = num2_float_publish(numf_with_precision(values[c], precision));
                require(num2_is_valid(value) && test_num2_to_q(value, coordinate));
                num2_destroy(&value);
                mpq_mul(term, coordinate, coordinate);
                mpq_add(sum, sum, term);
                if (c == 1 || c == 3) {
                    numf_t *answer = numf_norm(arguments, c + 1, precision);
                    number2_t public = num2_float_publish(answer);
                    compare(public, sum, precision);
                    num2_destroy(&public);
                }
            }
            for (unsigned c = 0; c < 4; ++c)
                numf_free(values[c]);
        }
    }
    mpq_clears(sum, coordinate, term, (mpq_ptr)0);
}

static void exponents(void)
{
    const int64_t scales[] = {INT64_MAX - 10, INT64_MIN + 128, -4096, 4096};
    const uint64_t three = 3, one = 1;
    for (size_t i = 0; i < 4; ++i) {
        numf_t *a = numf_from_words(&three, 1, scales[i], false, 53);
        numf_t *b = numf_from_words(&one, 1, scales[i] + 2, true, 53);
        const numf_t *parts[] = {a, b};
        numf_t *result = numf_norm(parts, 2, 53);
        numf_view_t view;
        require(result && numf_borrow(result, &view));
        require(view.count == 1 && view.words[0] == 5 && view.scale == scales[i] && !view.negative);
        numf_free(result);
        numf_free(a);
        numf_free(b);
    }
}

static void named_and_scopes(void)
{
    require(!num2_set_default_prec_bits(256));
    number2_t result = {0};
    {
        NUM2_SCOPE(scope);
        require(scope != NULL);
        result = num2_scope_detach(num2_hypot(NUM2_PI, NUM2_LN2));
    }
    require(num2_is_valid(result) && num2_is_immortal(NUM2_PI));
    mpfr_t pi, ln2, expected, actual;
    mpfr_inits2(1024, pi, ln2, (mpfr_ptr)0);
    mpfr_inits2(256, expected, actual, (mpfr_ptr)0);
    mpfr_const_pi(pi, MPFR_RNDN);
    mpfr_const_log2(ln2, MPFR_RNDN);
    mpfr_hypot(expected, pi, ln2, MPFR_RNDN);
    mpq_t q;
    mpq_init(q);
    require(test_num2_to_q(result, q));
    mpfr_set_q(actual, q, MPFR_RNDN);
    require(mpfr_equal_p(actual, expected));
    mpq_clear(q);
    mpfr_clears(pi, ln2, expected, actual, (mpfr_ptr)0);
    num2_destroy(&result);
}

static void allocation_failures(void)
{
    require(!num2_set_default_prec_bits(256));
    number2_t real = num2_create_from_double(.5), imaginary = num2_create_from_double(.75);
    number2_t point = num2_create_from_parts(real, imaginary);
    number2_t rational = num2_create_from_string("1/3");
    number2_t pairs[][2] = {{real, imaginary}, {point, NUM2_ZERO}, {point, rational},
                            {NUM2_PI, NUM2_LN2}, {rational, NUM2_ONE}};
    for (unsigned pair = 0; pair < sizeof(pairs) / sizeof(*pairs); ++pair) {
        number2_t expected = num2_hypot(pairs[pair][0], pairs[pair][1]);
        require(num2_is_valid(expected));
        bool completed = false;
        for (size_t failure = 0; !completed && failure < 512; ++failure) {
            fail_at = failure;
            allocation_requests = 0;
            errno = 0;
            number2_t result = num2_hypot(pairs[pair][0], pairs[pair][1]);
            int error = errno;
            completed = allocation_requests <= failure;
            fail_at = SIZE_MAX;
            if (!num2_is_valid(result) && error != ENOMEM)
                fprintf(stderr, "pair=%u allocation=%zu errno=%d\n", pair, failure, error);
            require(num2_is_valid(result) ? num2_eq(result, expected) : error == ENOMEM);
            num2_destroy(&result);
            require(num2_is_valid(pairs[pair][0]) && num2_is_valid(pairs[pair][1]));
        }
        require(completed);
        num2_destroy(&expected);
    }
    num2_destroy(&real);
    num2_destroy(&imaginary);
    num2_destroy(&point);
    num2_destroy(&rational);
}

int main(int argc, char **argv)
{
    if (argc > 2)
        return 2;
    size_t saved = num2_get_default_prec_bits();
    const char *names[] = {"finite", "exact", "exponents", "named", "dense", "allocation"};
    void (*const methods[])(void) = {finite_cases, exact_and_midpoints, exponents, named_and_scopes,
                                     dense_rounding, allocation_failures};
    bool selected = argc == 1;
    for (unsigned i = 0; i < 6; ++i) {
        if (argc == 1 || !strcmp(argv[1], names[i])) {
            selected = true;
            context = names[i];
            methods[i]();
        }
    }
    require(!num2_set_default_prec_bits(saved));
    if (!selected)
        return 2;
    printf("PASS public Euclidean norms: %zu assertions\n", assertions);
    return 0;
}
