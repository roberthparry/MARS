/**
 * @file test_expr_series_readme.c
 * @brief Runnable approximation README programmes with explicit accuracy checks.
 *
 * Keeps the programmes and their displayed output synchronised with docs/expression.md. The owning suite runs
 * them after ordinary checks; the standalone Markdown runner also verifies their output.
 * Coefficients are calculated at runtime using public APIs, with all owned values released locally.
 */
#include <stdio.h>

#include "format-t.h"
#include "expression-t.h"
#include "number-t.h"
#include "qcomplex-t.h"
#include "qfloat-t.h"
#include "test_harness.h"
#define MARS_TEST_EXPR_SERIES_INTERNAL_ACCESS
#include "test_expr_series_readme.h"

static bool exact_complex(number_t value)
{
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool exact = num_is_exact(real) && num_is_exact(imaginary);
    num_destroy(&real);
    num_destroy(&imaginary);
    return exact;
}

static bool taylor_coefficients(number_t *c, size_t count)
{
    enum { CAPACITY = 37 };
    if (!count || count > CAPACITY)
        return false;
    number_t a[CAPACITY], cosine[CAPACITY];
    for (size_t n = 0; n < count; ++n)
        a[n] = cosine[n] = NUM_ZERO;
    a[0] = cosine[0] = c[0] = NUM_ONE;
    for (size_t n = 2; n < count; n += 2) {
        number_t divisor = num_create_from_long(-(long)(n * (n - 1)));
        cosine[n] = num_div(cosine[n - 2], divisor);
        num_destroy(&divisor);
    }
    number_t half_i = num_mul(NUM_I, NUM_HALF);
    bool exact = true;
    for (size_t n = 1; n < count; ++n) {
        number_t sum = NUM_ZERO;
        for (size_t k = 0; k < n; k += 2) {
            number_t term = num_mul(cosine[k], a[n - 1 - k]);
            number_t next = num_add(sum, term);
            num_destroy(&term);
            num_destroy(&sum);
            sum = next;
        }
        number_t divisor = num_create_from_long((long)n);
        a[n] = num_div(sum, divisor);
        num_destroy(&divisor);
        num_destroy(&sum);
        number_t previous = num_mul(half_i, c[n - 1]);
        c[n] = num_add(a[n], previous);
        num_destroy(&previous);
        exact = exact && exact_complex(c[n]);
    }
    num_destroy(&half_i);
    for (size_t n = 0; n < count; ++n) {
        num_destroy(&a[n]);
        num_destroy(&cosine[n]);
    }
    return exact;
}

static int series_readme_taylor(void)
{
    enum { SYMBOLIC_DEGREE = 6, DEGREE = 36 };
    expr_bindings_t *bindings = NULL;
    expr_t *function = expr_from_string("{exp(sin(z))/(1-i*z/2) | z=0}", &bindings);
    expr_t *z = bindings ? expr_bindings_get(bindings, "z") : NULL;
    expr_t *derivative = function ? expr_clone(function) : NULL;
    number_t factorial = NUM_ONE;
    number_t coefficients[DEGREE + 1];
    for (size_t n = 0; n <= DEGREE; ++n)
        coefficients[n] = NUM_ZERO;
    int status = 1;
    if (!z || !derivative || !taylor_coefficients(coefficients, DEGREE + 1))
        goto done;
    if (fmt_print("f(z) = exp(sin(z))/(1-i*z/2); centre = 0\nFirst 7 coefficients, checked by symbolic differentiation\n") < 0)
        goto done;
    for (size_t n = 0; n <= SYMBOLIC_DEGREE; ++n) {
        number_t value = expr_eval(derivative);
        number_t coefficient = num_div(value, factorial);
        bool agrees = exact_complex(coefficient) && num_eq(coefficient, coefficients[n]);
        num_destroy(&value);
        num_destroy(&coefficient);
        if (!agrees || fmt_print("c[{n}] = {coefficient}\n", FMT(n), FMT(coefficient, coefficients[n])) < 0)
            goto done;
        if (n < SYMBOLIC_DEGREE) {
            expr_t *next = expr_create_deriv(derivative, z);
            expr_free(derivative);
            derivative = next;
            number_t next_factorial = num_mul_long(factorial, (long)n + 1);
            num_destroy(&factorial);
            factorial = next_factorial;
            if (!derivative)
                goto done;
        }
    }
    number_t direction = num_add(NUM_ONE, NUM_I);
    number_t quarter = num_create_from_frac(1, 4);
    number_t point = num_mul(direction, quarter);
    num_destroy(&direction);
    num_destroy(&quarter);
    number_t polynomial = num_clone(coefficients[DEGREE]);
    for (size_t n = DEGREE; n > 0; --n) {
        number_t product = num_mul(polynomial, point);
        number_t next = num_add(product, coefficients[n - 1]);
        num_destroy(&product);
        num_destroy(&polynomial);
        polynomial = next;
    }
    expr_set_val(z, point);
    number_t actual = expr_eval(function);
    number_t difference = num_sub(polynomial, actual);
    number_t absolute_error = num_abs(difference);
    qfloat_t error = num_to_qfloat(absolute_error);
    number_t real = num_real_part(polynomial), imaginary = num_imag_part(polynomial);
    qcomplex_t value = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
    status = !num_is_finite(actual) || !num_is_finite(absolute_error) || qf_gt(error, qf_from_double(1e-25)) ||
             fmt_print("p36((1+i)/4) = {value:.20f}\nf((1+i)/4)   = {actual:.21n}\n"
                       "Absolute error = {error:.3e}\nAccuracy target: 1e-25\n", FMT(value), FMT(actual), FMT(error)) < 0;
    num_destroy(&imaginary);
    num_destroy(&real);
    num_destroy(&absolute_error);
    num_destroy(&difference);
    num_destroy(&actual);
    num_destroy(&polynomial);
    num_destroy(&point);
done:
    for (size_t n = 0; n <= DEGREE; ++n)
        num_destroy(&coefficients[n]);
    num_destroy(&factorial);
    expr_free(derivative);
    expr_free(function);
    expr_bindings_free(bindings);
    return status;
}

/* README example: calculate taylor coefficients and check the documented approximation accuracy. */
void example_expression_taylor_coefficients(void)
{
    TEST_ASSERT_INT_EQ(series_readme_taylor(), 0);
}

static qcomplex_t laurent_value(const qfloat_t *c, size_t count, qcomplex_t z)
{
    qcomplex_t value = qc_make(c[count - 1], QF_ZERO);
    for (size_t k = count - 1; k > 0; --k)
        value = qc_add(qc_mul(value, z), qc_make(c[k - 1], QF_ZERO));
    return qc_div(value, qc_mul(z, z));
}

static int series_readme_laurent(void)
{
    enum { TERMS = 29 };
    qfloat_t coefficients[TERMS];
    number_t coefficient = NUM_ONE;
    int status = 1;
    if (fmt_print("Laurent: exp(z)/z^2; first 8 of 29 coefficients\n") < 0)
        goto done;
    for (size_t k = 0; k < TERMS; ++k) {
        if (k) {
            number_t divisor = num_create_from_long((long)k);
            number_t next = num_div(coefficient, divisor);
            num_destroy(&coefficient);
            num_destroy(&divisor);
            coefficient = next;
        }
        if (!num_is_exact(coefficient))
            goto done;
        coefficients[k] = num_to_qfloat(coefficient);
        if (k < 8 && fmt_print("a[{power}] = {coefficient}\n", FMT(power, (long)k - 2), FMT(coefficient)) < 0)
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    const double radii[] = {0.25, 0.5, 1.0};
    for (size_t r = 0; r < sizeof(radii) / sizeof(radii[0]); ++r) {
        for (size_t j = 0; j < 64; ++j) {
            qfloat_t angle = qf_mul_double(QF_2PI, (double)j / 64.0);
            qcomplex_t z = qc_from_polar(qf_from_double(radii[r]), angle);
            qcomplex_t actual = qc_div(qc_exp(z), qc_mul(z, z));
            qfloat_t error = qc_abs(qc_sub(laurent_value(coefficients, TERMS, z), actual));
            if (qf_isnan(error) || qf_isinf(error))
                goto done;
            if (qf_gt(error, maximum_error))
                maximum_error = error;
        }
    }
    qcomplex_t value = laurent_value(coefficients, TERMS, qc_make(QF_QUARTER, QF_QUARTER));
    status = qf_gt(maximum_error, qf_from_double(1e-26)) ||
             fmt_print("At (1+i)/4: {value:.16f}\n"
                       "Largest error on 192 points, 1/4<=|z|<=1: {maximum_error:.3e}\nAccuracy target: 1e-26\n",
                       FMT(value), FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    return status;
}

/* README example: calculate laurent coefficients and check the documented approximation accuracy. */
void example_expression_laurent_approximation(void)
{
    TEST_ASSERT_INT_EQ(series_readme_laurent(), 0);
}
