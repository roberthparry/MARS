/**
 * @file test_named_circular.c
 * @brief Exact named-angle identities, ordinary rounded-angle controls and complex continuations.
 *
 * MPFR sinpi/cospi evaluate independent rational angle coefficients. Two wider references settle
 * non-zero algebraic components and Cartesian continuations before comparison. Rounded ordinary
 * approximations of pi and their neighbours remain numerical inputs; no small residual is suppressed.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t assertions;
static unsigned current_angle, current_function;
static size_t current_precision;
static number2_t (*const functions[])(number2_t) = {
    num2_sin, num2_cos, num2_tan, num2_cot, num2_sec, num2_cosec
};
void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__real_realloc(void *value, size_t bytes);

static size_t fail_at = SIZE_MAX, allocation_requests;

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
        fprintf(stderr, "FAIL named circular p=%zu angle=%u function=%u assertion=%zu errno=%d\n",
                current_precision, current_angle, current_function, assertions, errno);
        abort();
    }
}

static bool import(mpfr_ptr destination, number2_t source)
{
    mpq_t fraction;
    mpq_init(fraction);
    bool valid = test_num2_to_q(source, fraction);
    if (valid)
        mpfr_set_q(destination, fraction, MPFR_RNDN);
    mpq_clear(fraction);
    return valid;
}

static void reference(mpfr_ptr output, long numerator, unsigned denominator, unsigned operation, size_t work)
{
    mpfr_t angle, sine, cosine, one;
    mpfr_inits2(work, angle, sine, cosine, one, (mpfr_ptr)0);
    mpfr_set_si(angle, numerator, MPFR_RNDN);
    mpfr_div_ui(angle, angle, denominator, MPFR_RNDN);
    mpfr_sinpi(sine, angle, MPFR_RNDN);
    mpfr_cospi(cosine, angle, MPFR_RNDN);
    mpfr_set_ui(one, 1, MPFR_RNDN);
    if (operation == 0)
        mpfr_set(one, sine, MPFR_RNDN);
    else if (operation == 1)
        mpfr_set(one, cosine, MPFR_RNDN);
    else if (operation == 2)
        mpfr_div(one, sine, cosine, MPFR_RNDN);
    else if (operation == 3)
        mpfr_div(one, cosine, sine, MPFR_RNDN);
    else
        mpfr_div(one, one, operation == 4 ? cosine : sine, MPFR_RNDN);
    mpfr_set(output, one, MPFR_RNDN);
    mpfr_clears(angle, sine, cosine, one, (mpfr_ptr)0);
}

static void named_cases(size_t precision)
{
    const number2_t angles[] = {
        NUM2_PI, NUM2_2PI, NUM2_PI_2, NUM2_NEG_PI_2, NUM2_PI_4, NUM2_3PI_4, NUM2_PI_6, NUM2_PI_3
    };
    const long numerators[] = {1, 2, 1, -1, 1, 3, 1, 1};
    const unsigned denominators[] = {1, 1, 2, 2, 4, 4, 6, 3};
    mpfr_t expected, confirm, actual;
    mpfr_inits2(precision, expected, confirm, actual, (mpfr_ptr)0);
    for (unsigned angle = 0; angle < sizeof(angles) / sizeof(*angles); ++angle) {
        current_angle = angle;
        number2_t sources[] = {angles[angle], num2_const_prec(angles[angle], precision)};
        require(num2_is_valid(sources[1]));
        for (unsigned operation = 0; operation < sizeof(functions) / sizeof(*functions); ++operation) {
            current_function = operation;
            reference(expected, numerators[angle], denominators[angle], operation, precision + 128);
            reference(confirm, numerators[angle], denominators[angle], operation, precision + 256);
            require(mpfr_equal_p(expected, confirm) || (mpfr_inf_p(expected) && mpfr_inf_p(confirm)));
            for (unsigned source = 0; source < 2; ++source) {
                number2_t before = num2_clone(sources[source]);
                errno = 0;
                number2_t result = functions[operation](sources[source]);
                if (mpfr_inf_p(expected))
                    require(!num2_is_valid(result) && errno == EDOM);
                else {
                    require(num2_is_valid(result) && import(actual, result));
                    require(mpfr_equal_p(expected, actual));
                    require(num2_get_effective_prec_bits(result) == precision);
                }
                require(num2_eq(sources[source], before));
                require(num2_get_default_prec_bits() == precision);
                num2_destroy(&before);
                num2_destroy(&result);
            }
        }
        num2_destroy(sources + 1);
    }
    mpfr_clears(expected, confirm, actual, (mpfr_ptr)0);
}

static void precision_and_scope(void)
{
    const number2_t angles[] = {NUM2_PI, NUM2_PI_2, NUM2_PI_4, NUM2_3PI_4, NUM2_PI_6, NUM2_PI_3};
    const long numerators[] = {1, 1, 1, 3, 1, 1};
    const unsigned denominators[] = {1, 2, 4, 4, 6, 3};
    const size_t precisions[] = {53, 106, 256, 1024};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    require(!num2_set_default_prec_bits(17));
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        mpfr_t expected, actual;
        mpfr_inits2(precisions[p], expected, actual, (mpfr_ptr)0);
        for (unsigned angle = 0; angle < sizeof(angles) / sizeof(*angles); ++angle) {
            current_angle = 300 + angle;
            number2_t source = num2_const_prec(angles[angle], precisions[p]);
            require(num2_is_valid(source));
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]));
                num2_scope_t *scope = num2_scope_enter();
                require(scope != NULL);
                number2_t pair[2] = {0};
                require(!num2_sincos(source, pair, pair + 1));
                for (unsigned operation = 0; operation < 2; ++operation) {
                    current_function = operation;
                    reference(expected, numerators[angle], denominators[angle], operation, precisions[p] + 256);
                    require(import(actual, pair[operation]) && mpfr_equal_p(expected, actual));
                    require(num2_is_exact(pair[operation]) || num2_get_prec_bits(pair[operation]) == precisions[p]);
                    number2_t scalar = functions[operation](source);
                    require(num2_is_valid(scalar) && num2_eq(scalar, pair[operation]));
                    num2_destroy(&scalar);
                }
                number2_t escaped = num2_scope_detach(pair[0]);
                pair[0] = (number2_t){0};
                num2_destroy(pair + 1);
                num2_scope_leave(&scope);
                require(!num2_scope_is_active() && !scope);
                require(num2_is_valid(escaped) && import(actual, escaped));
                require(num2_get_default_prec_bits() == 17 && fegetround() == modes[mode]);
                require(num2_get_prec_bits(source) == precisions[p]);
                num2_destroy(&escaped);
            }
            num2_destroy(&source);
        }
        mpfr_clears(expected, actual, (mpfr_ptr)0);
    }
    require(!fesetround(previous));
}

static void ordinary_controls(size_t precision)
{
    mpfr_t angle, expected, actual;
    mpfr_inits2(precision, angle, expected, actual, (mpfr_ptr)0);
    for (unsigned variant = 0; variant < 3; ++variant) {
        current_angle = 100 + variant;
        mpfr_const_pi(angle, MPFR_RNDN);
        if (variant == 1)
            mpfr_nextbelow(angle);
        if (variant == 2)
            mpfr_nextabove(angle);
        mpfr_sin(expected, angle, MPFR_RNDN);
        number2_t source = test_num2_from_mpfr(angle), result = num2_sin(source);
        require(num2_is_valid(source) && num2_is_valid(result) && import(actual, result));
        require(mpfr_equal_p(expected, actual) && !num2_is_zero(result));
        num2_destroy(&result);
        num2_destroy(&source);
    }
    mpfr_clears(angle, expected, actual, (mpfr_ptr)0);
}

static void allocation_cases(void)
{
    const number2_t angles[] = {NUM2_PI_4, NUM2_3PI_4, NUM2_PI_6};
    require(!num2_set_default_prec_bits(17));
    current_precision = 106;
    for (unsigned angle = 0; angle < sizeof(angles) / sizeof(*angles); ++angle) {
        current_angle = 400 + angle;
        number2_t source = num2_const_prec(angles[angle], current_precision);
        number2_t before = num2_clone(source);
        require(num2_is_valid(source) && num2_is_valid(before));
        for (unsigned operation = 0; operation <= 6; ++operation) {
            current_function = operation;
            number2_t expected[2] = {0};
            if (operation < 6)
                expected[0] = functions[operation](source);
            else
                require(!num2_sincos(source, expected, expected + 1));
            require(num2_is_valid(expected[0]));
            allocation_requests = 0;
            number2_t baseline[2] = {0};
            if (operation < 6)
                baseline[0] = functions[operation](source);
            else
                require(!num2_sincos(source, baseline, baseline + 1));
            size_t requests = allocation_requests;
            require(num2_is_valid(baseline[0]));
            num2_destroy(baseline);
            num2_destroy(baseline + 1);
            for (size_t failure = 0; failure <= requests + 1; ++failure) {
                number2_t result[2] = {0};
                allocation_requests = 0;
                fail_at = failure;
                errno = 0;
                int status = 0;
                if (operation < 6)
                    result[0] = functions[operation](source);
                else
                    status = num2_sincos(source, result, result + 1);
                int reported = errno;
                bool injected = allocation_requests > failure;
                fail_at = SIZE_MAX;
                if (injected) {
                    require(!num2_is_valid(result[0]) && !num2_is_valid(result[1]) && reported == ENOMEM);
                    require(operation < 6 || status == -1);
                } else {
                    require(!status && num2_eq(result[0], expected[0]));
                    require(operation < 6 || num2_eq(result[1], expected[1]));
                }
                num2_destroy(result);
                num2_destroy(result + 1);
                require(num2_eq(source, before) && num2_get_prec_bits(source) == current_precision);
                require(num2_get_default_prec_bits() == 17 && !num2_scope_is_active());
            }
            num2_destroy(expected);
            num2_destroy(expected + 1);
        }
        num2_destroy(&source);
        num2_destroy(&before);
    }
}

static void complex_cases(size_t precision)
{
    const number2_t angles[] = {NUM2_PI, NUM2_PI_2};
    mpfr_t ordinate, hyperbolic, actual;
    mpfr_init2(ordinate, precision);
    mpfr_init2(actual, precision);
    mpfr_init2(hyperbolic, precision + 256);
    mpfr_set_ui(ordinate, 17, MPFR_RNDN);
    mpfr_div_ui(ordinate, ordinate, 43, MPFR_RNDN);
    number2_t imaginary = test_num2_from_mpfr(ordinate);
    require(num2_is_valid(imaginary));
    for (unsigned angle = 0; angle < 2; ++angle) {
        current_angle = 200 + angle;
        number2_t source = num2_create_from_parts(angles[angle], imaginary);
        require(num2_is_valid(source));
        for (unsigned cosine = 0; cosine < 2; ++cosine) {
            current_function = cosine;
            number2_t result = cosine ? num2_cos(source) : num2_sin(source);
            require(num2_is_valid(result));
            number2_t real = num2_real_part(result), imag = num2_imag_part(result);
            bool pure_imaginary = angle == cosine;
            number2_t zero = pure_imaginary ? real : imag;
            number2_t component = pure_imaginary ? imag : real;
            require(num2_is_zero(zero));
            if (pure_imaginary)
                mpfr_sinh(hyperbolic, ordinate, MPFR_RNDN);
            else
                mpfr_cosh(hyperbolic, ordinate, MPFR_RNDN);
            if (!angle || cosine)
                mpfr_neg(hyperbolic, hyperbolic, MPFR_RNDN);
            mpfr_prec_round(hyperbolic, precision, MPFR_RNDN);
            require(import(actual, component) && mpfr_equal_p(actual, hyperbolic));
            mpfr_set_prec(hyperbolic, precision + 256);
            num2_destroy(&real);
            num2_destroy(&imag);
            num2_destroy(&result);
        }
        num2_destroy(&source);
    }
    num2_destroy(&imaginary);
    mpfr_clears(ordinate, hyperbolic, actual, (mpfr_ptr)0);
}

int main(void)
{
    size_t saved = num2_get_default_prec_bits();
    const size_t precisions[] = {1, 53, 106, 256, 1024, 4096};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        require(!num2_set_default_prec_bits(precisions[p]));
        named_cases(precisions[p]);
        ordinary_controls(precisions[p]);
        complex_cases(precisions[p]);
        printf("PASS named circular precision=%zu\n", precisions[p]);
        fflush(stdout);
    }
    precision_and_scope();
    allocation_cases();
    require(!num2_set_default_prec_bits(saved));
    mpfr_free_cache();
    printf("PASS named circular: %zu assertions\n", assertions);
    return 0;
}
