/**
 * @file test_qcomplex_readme.c
 * @brief Runnable approximation README programmes with explicit accuracy checks.
 *
 * Keeps the programmes and their displayed output synchronised with docs/qcomplex.md. The owning suite runs
 * them after ordinary checks; the standalone Markdown runner also verifies their output.
 * Coefficients are calculated at runtime using public APIs, with all owned values released locally.
 */
#include <stdio.h>

#include "format-t.h"
#include "number-t.h"
#include "qcomplex-t.h"
#include "qfloat-t.h"
#include "test_harness.h"
#define MARS_TEST_QCOMPLEX_README_INTERNAL_ACCESS
#include "test_qcomplex_readme.h"

static qcomplex_t function(qcomplex_t z)
{
    qcomplex_t half_iz = qc_mul(qc_make(QF_ZERO, QF_HALF), z);
    return qc_div(qc_exp(qc_sin(z)), qc_sub(QC_ONE, half_iz));
}

static qcomplex_t chebyshev_value(const qcomplex_t *coefficients, size_t count, qfloat_t x)
{
    qcomplex_t next = QC_ZERO, after = QC_ZERO;
    qcomplex_t twice_x = qc_make(qf_mul_double(x, 2.0), QF_ZERO);
    for (size_t k = count; k-- > 1;) {
        qcomplex_t current = qc_add(coefficients[k], qc_sub(qc_mul(twice_x, next), after));
        after = next;
        next = current;
    }
    return qc_add(qc_mul(coefficients[0], QC_HALF), qc_sub(qc_mul(qc_make(x, QF_ZERO), next), after));
}

static int series_readme_chebyshev(void)
{
    enum { TERMS = 32 };
    qcomplex_t coefficients[TERMS];
    for (size_t k = 0; k < TERMS; ++k)
        coefficients[k] = QC_ZERO;
    for (size_t j = 0; j < TERMS; ++j) {
        qfloat_t theta = qf_mul_double(QF_PI, ((double)j + 0.5) / TERMS);
        qfloat_t x = qf_cos(theta);
        qcomplex_t sample = function(qc_make(x, QF_ZERO));
        qfloat_t previous = QF_ONE, current = x;
        coefficients[0] = qc_add(coefficients[0], sample);
        coefficients[1] = qc_add(coefficients[1], qc_mul(sample, qc_make(x, QF_ZERO)));
        for (size_t k = 2; k < TERMS; ++k) {
            qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0), previous);
            coefficients[k] = qc_add(coefficients[k], qc_mul(sample, qc_make(next, QF_ZERO)));
            previous = current;
            current = next;
        }
    }
    qcomplex_t scale = qc_make(qf_from_double(2.0 / TERMS), QF_ZERO);
    if (fmt_print("Degree-31 Chebyshev interpolant on [-1, 1]; first 8 coefficients\n") < 0)
        return 1;
    for (size_t k = 0; k < TERMS; ++k) {
        coefficients[k] = qc_mul(coefficients[k], scale);
        if (k < 8 && fmt_print("c[{k:02}] = {coefficient:.8e}\n", FMT(k), FMT(coefficient, coefficients[k])) < 0)
            return 1;
    }
    const double points[] = {-1.0, -0.5, 0.0, 0.5, 1.0};
    for (size_t j = 0; j < sizeof(points) / sizeof(points[0]); ++j) {
        qfloat_t x = qf_from_double(points[j]);
        qcomplex_t approximation = chebyshev_value(coefficients, TERMS, x);
        qfloat_t error = qc_abs(qc_sub(approximation, function(qc_make(x, QF_ZERO))));
        if (qf_isnan(error) || qf_isinf(error) ||
            fmt_print("x={x:+.1f}: p(x)={approximation:.10f}; error={error:.2e}\n",
                      FMT(x), FMT(approximation), FMT(error)) < 0)
            return 1;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t x = qf_from_double(-1.0 + 2.0 * (double)j / 256.0);
        qcomplex_t approximation = chebyshev_value(coefficients, TERMS, x);
        qfloat_t error = qc_abs(qc_sub(approximation, function(qc_make(x, QF_ZERO))));
        if (qf_isnan(error) || qf_isinf(error))
            return 1;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
    }
    return qf_gt(maximum_error, qf_from_double(1e-18)) ||
           fmt_print("Largest error on 257 grid points: {maximum_error:.2e}\nAccuracy target: 1e-18\n",
                     FMT(maximum_error)) < 0;
}

/* README example: calculate chebyshev coefficients and check the documented approximation accuracy. */
void example_qcomplex_chebyshev_approximation(void)
{
    TEST_ASSERT_INT_EQ(series_readme_chebyshev(), 0);
}

static qcomplex_t fourier_value(const qfloat_t *c, size_t count, qcomplex_t w)
{
    qcomplex_t value = qc_make(c[count - 1], QF_ZERO);
    for (size_t k = count - 1; k > 0; --k)
        value = qc_add(qc_mul(value, w), qc_make(c[k - 1], QF_ZERO));
    return value;
}

static int series_readme_fourier(void)
{
    enum { TERMS = 32 };
    qfloat_t coefficients[TERMS];
    number_t coefficient = NUM_ONE;
    int status = 1;
    if (fmt_print("Fourier: exp(exp(i theta)); first 8 of 32 coefficients\n") < 0)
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
        if (k < 8 && fmt_print("a[{k}] = {coefficient}\n", FMT(k), FMT(coefficient)) < 0)
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t theta = qf_mul_double(QF_PI, -1.0 + (double)j / 128.0);
        qcomplex_t w = qc_from_polar(QF_ONE, theta);
        qcomplex_t value = fourier_value(coefficients, TERMS, w);
        qfloat_t error = qc_abs(qc_sub(value, qc_exp(w)));
        if (qf_isnan(error) || qf_isinf(error))
            goto done;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 64 == 0 &&
            fmt_print("theta/pi={angle:+.1f}: {value:.16f}\n", FMT(angle, -1.0 + (double)j / 128.0), FMT(value)) < 0)
            goto done;
    }
    status = qf_gt(maximum_error, qf_from_double(1e-26)) ||
             fmt_print("Largest error on 257 angles: {maximum_error:.3e}\nAccuracy target: 1e-26\n",
                       FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    return status;
}

/* README example: calculate fourier coefficients and check the documented approximation accuracy. */
void example_qcomplex_fourier_approximation(void)
{
    TEST_ASSERT_INT_EQ(series_readme_fourier(), 0);
}

static qcomplex_t hermite_value(const qcomplex_t *c, size_t count, qfloat_t x, qfloat_t scale)
{
    qfloat_t previous = QF_ONE, current = qf_mul_double(x, 2.0);
    qcomplex_t value = qc_add(c[0], qc_mul(c[1], qc_make(current, QF_ZERO)));
    for (size_t k = 2; k < count; ++k) {
        qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0),
                              qf_mul_double(previous, 2.0 * (double)(k - 1)));
        value = qc_add(value, qc_mul(c[k], qc_make(next, QF_ZERO)));
        previous = current;
        current = next;
    }
    return qc_mul(value, qc_make(scale, QF_ZERO));
}

static int series_readme_hermite(void)
{
    enum { TERMS = 40 };
    qcomplex_t coefficients[TERMS];
    number_t coefficient = NUM_ONE;
    qfloat_t scale = qf_exp(qf_neg(QF_QUARTER));
    int status = 1;
    if (fmt_print("Hermite: exp(i x) = exp(-1/4) sum c[n] H_n(x)\nFirst 8 of 40 coefficients\n") < 0)
        goto done;
    for (size_t k = 0; k < TERMS; ++k) {
        if (k) {
            number_t product = num_mul(coefficient, NUM_I);
            number_t divisor = num_create_from_long(2 * (long)k);
            number_t next = num_div(product, divisor);
            num_destroy(&coefficient);
            num_destroy(&product);
            num_destroy(&divisor);
            coefficient = next;
        }
        number_t real = num_real_part(coefficient), imaginary = num_imag_part(coefficient);
        bool exact = num_is_exact(real) && num_is_exact(imaginary);
        coefficients[k] = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
        num_destroy(&real);
        num_destroy(&imaginary);
        if (!exact || (k < 8 && fmt_print("c[{k}] = {coefficient}\n", FMT(k), FMT(coefficient)) < 0))
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t x = qf_from_double(-3.0 + 6.0 * (double)j / 256.0);
        qcomplex_t value = hermite_value(coefficients, TERMS, x, scale);
        qfloat_t error = qc_abs(qc_sub(value, qc_from_polar(QF_ONE, x)));
        if (qf_isnan(error) || qf_isinf(error))
            goto done;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 64 == 0 && fmt_print("x={x:+.1f}: {value:.16f}\n", FMT(x), FMT(value)) < 0)
            goto done;
    }
    status = qf_gt(maximum_error, qf_from_double(1e-24)) ||
             fmt_print("Largest error on 257 points in [-3, 3]: {maximum_error:.3e}\nAccuracy target: 1e-24\n",
                       FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    return status;
}

/* README example: calculate hermite coefficients and check the documented approximation accuracy. */
void example_qcomplex_hermite_approximation(void)
{
    TEST_ASSERT_INT_EQ(series_readme_hermite(), 0);
}

static qcomplex_t laguerre_value(const qcomplex_t *c, size_t count, qfloat_t x)
{
    qfloat_t previous = QF_ONE, current = qf_sub(QF_ONE, x);
    qcomplex_t value = qc_add(c[0], qc_mul(c[1], qc_make(current, QF_ZERO)));
    for (size_t k = 2; k < count; ++k) {
        qfloat_t factor = qf_sub(qf_from_double(2.0 * (double)k - 1.0), x);
        qfloat_t next = qf_div(qf_sub(qf_mul(factor, current), qf_mul_double(previous, (double)(k - 1))),
                              qf_from_double((double)k));
        value = qc_add(value, qc_mul(c[k], qc_make(next, QF_ZERO)));
        previous = current;
        current = next;
    }
    return value;
}

static int series_readme_laguerre(void)
{
    enum { TERMS = 80 };
    qcomplex_t coefficients[TERMS];
    number_t fifth = num_create_from_frac(1, 5);
    number_t imaginary = num_mul(fifth, NUM_I);
    number_t real = num_mul_long(fifth, 3);
    number_t coefficient = num_sub(real, imaginary);
    num_destroy(&real);
    real = num_mul_long(fifth, 2);
    number_t ratio = num_add(real, imaginary);
    num_destroy(&real);
    num_destroy(&imaginary);
    num_destroy(&fifth);
    int status = 1;
    if (fmt_print("Laguerre: exp(-(1+i)x/2); first 6 of 80 coefficients\n") < 0)
        goto done;
    for (size_t k = 0; k < TERMS; ++k) {
        if (k) {
            number_t next = num_mul(coefficient, ratio);
            num_destroy(&coefficient);
            coefficient = next;
        }
        real = num_real_part(coefficient);
        imaginary = num_imag_part(coefficient);
        bool exact = num_is_exact(real) && num_is_exact(imaginary);
        coefficients[k] = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
        num_destroy(&real);
        num_destroy(&imaginary);
        if (!exact || (k < 6 && fmt_print("a[{k}] = {coefficient}\n", FMT(k), FMT(coefficient)) < 0))
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 256; ++j) {
        qfloat_t x = qf_from_double(10.0 * (double)j / 256.0);
        qcomplex_t value = laguerre_value(coefficients, TERMS, x);
        qcomplex_t actual = qc_exp(qc_make(qf_mul_double(x, -0.5), qf_mul_double(x, -0.5)));
        qfloat_t error = qc_abs(qc_sub(value, actual));
        if (qf_isnan(error) || qf_isinf(error))
            goto done;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 64 == 0 && fmt_print("x={x:.1f}: {value:.16f}\n", FMT(x), FMT(value)) < 0)
            goto done;
    }
    status = qf_gt(maximum_error, qf_from_double(1e-23)) ||
             fmt_print("Largest error on 257 points in [0, 10]: {maximum_error:.3e}\nAccuracy target: 1e-23\n",
                       FMT(maximum_error)) < 0;
done:
    num_destroy(&coefficient);
    num_destroy(&ratio);
    return status;
}

/* README example: calculate laguerre coefficients and check the documented approximation accuracy. */
void example_qcomplex_laguerre_approximation(void)
{
    TEST_ASSERT_INT_EQ(series_readme_laguerre(), 0);
}
