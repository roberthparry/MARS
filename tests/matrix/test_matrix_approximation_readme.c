/**
 * @file test_matrix_approximation_readme.c
 * @brief Runnable approximation README programmes with explicit accuracy checks.
 *
 * Keeps the programmes and their displayed output synchronised with docs/matrix.md. The owning suite runs
 * them after ordinary checks; the standalone Markdown runner also verifies their output.
 * Coefficients are calculated at runtime using public APIs, with all owned values released locally.
 */
#include <stdio.h>

#include "format-t.h"
#include "matrix-t.h"
#include "number-t.h"
#include "qcomplex-t.h"
#include "qfloat-t.h"
#include "test_harness.h"
#define MARS_TEST_MATRIX_APPROXIMATION_README_INTERNAL_ACCESS
#include "test_matrix_approximation_readme.h"

static bool capture(number_t value, qcomplex_t *out)
{
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool exact = num_is_exact(real) && num_is_exact(imaginary);
    *out = qc_make(num_to_qfloat(real), num_to_qfloat(imaginary));
    num_destroy(&real);
    num_destroy(&imaginary);
    return exact;
}

static qcomplex_t polynomial(const qcomplex_t *c, size_t count, qcomplex_t z)
{
    qcomplex_t value = c[count - 1];
    for (size_t k = count - 1; k > 0; --k)
        value = qc_add(qc_mul(value, z), c[k - 1]);
    return value;
}

static int series_readme_pade(void)
{
    enum { ORDER = 10 };
    number_t c[2 * ORDER + 1], p[ORDER + 1], q[ORDER + 1], rhs[ORDER];
    for (size_t k = 0; k <= 2 * ORDER; ++k)
        c[k] = NUM_ZERO;
    for (size_t k = 0; k <= ORDER; ++k)
        p[k] = q[k] = NUM_ZERO;
    for (size_t k = 0; k < ORDER; ++k)
        rhs[k] = NUM_ZERO;
    matrix_t *a = NULL, *b = NULL, *solution = NULL;
    qcomplex_t numerator[ORDER + 1], denominator[ORDER + 1];
    number_t direction = num_add(NUM_ONE, NUM_I);
    int status = 1;
    c[0] = q[0] = NUM_ONE;
    for (size_t k = 1; k <= 2 * ORDER; ++k) {
        number_t product = num_mul(c[k - 1], direction);
        number_t divisor = num_create_from_long((long)k);
        c[k] = num_div(product, divisor);
        num_destroy(&divisor);
        num_destroy(&product);
    }
    number_t entries[ORDER * ORDER];
    for (size_t row = 0; row < ORDER; ++row) {
        rhs[row] = num_neg(c[ORDER + 1 + row]);
        for (size_t col = 0; col < ORDER; ++col)
            entries[row * ORDER + col] = c[ORDER + row - col];
    }
    a = mat_create(ORDER, ORDER, entries);
    b = mat_create(ORDER, 1, rhs);
    solution = a && b ? mat_solve(a, b) : NULL;
    if (!solution)
        goto done;
    for (size_t k = 1; k <= ORDER; ++k)
        q[k] = mat_get_num(solution, k - 1, 0);
    for (size_t k = 0; k <= ORDER; ++k) {
        for (size_t j = 0; j <= k; ++j) {
            number_t term = num_mul(q[j], c[k - j]);
            number_t next = num_add(p[k], term);
            num_destroy(&term);
            num_destroy(&p[k]);
            p[k] = next;
        }
        if (!capture(p[k], &numerator[k]) || !capture(q[k], &denominator[k]))
            goto done;
    }
    for (size_t k = ORDER + 1; k <= 2 * ORDER; ++k) {
        number_t residual = num_clone(c[k]);
        for (size_t j = 1; j <= ORDER; ++j) {
            number_t term = num_mul(q[j], c[k - j]);
            number_t next = num_add(residual, term);
            num_destroy(&term);
            num_destroy(&residual);
            residual = next;
        }
        bool zero = num_is_zero(residual);
        num_destroy(&residual);
        if (!zero)
            goto done;
    }
    if (fmt_print("Exact Pade [10/10] coefficients for exp((1+i)z)\n") < 0)
        goto done;
    for (size_t k = 0; k <= ORDER; ++k) {
        if (fmt_print("p[{k}]={p}; q[{k}]={q}\n", FMT(k), FMT(p, p[k]), FMT(q, q[k])) < 0)
            goto done;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t radius = 0; radius <= 2; ++radius) {
        for (size_t j = 0; j < 64; ++j) {
            qfloat_t angle = qf_mul_double(QF_2PI, (double)j / 64.0);
            qcomplex_t z = qc_from_polar(qf_from_double((double)radius / 4.0), angle);
            qcomplex_t value = qc_div(polynomial(numerator, ORDER + 1, z), polynomial(denominator, ORDER + 1, z));
            qcomplex_t actual = qc_exp(qc_mul(qc_make(QF_ONE, QF_ONE), z));
            qfloat_t error = qc_abs(qc_sub(value, actual));
            if (qf_isnan(error) || qf_isinf(error))
                goto done;
            if (qf_gt(error, maximum_error))
                maximum_error = error;
        }
    }
    qcomplex_t z = qc_make(QF_QUARTER, QF_QUARTER);
    qcomplex_t value = qc_div(polynomial(numerator, ORDER + 1, z), polynomial(denominator, ORDER + 1, z));
    status = qf_gt(maximum_error, qf_from_double(1e-25)) ||
             fmt_print("p(z)/q(z) at (1+i)/4: {value:.20f}\n"
                       "Largest error on 192 points, |z|<=1/2: {maximum_error:.3e}\n"
                       "Accuracy target: 1e-25\n", FMT(value), FMT(maximum_error)) < 0;
done:
    mat_free(solution);
    mat_free(b);
    mat_free(a);
    num_destroy(&direction);
    for (size_t k = 0; k <= 2 * ORDER; ++k)
        num_destroy(&c[k]);
    for (size_t k = 0; k <= ORDER; ++k) {
        num_destroy(&p[k]);
        num_destroy(&q[k]);
    }
    for (size_t k = 0; k < ORDER; ++k)
        num_destroy(&rhs[k]);
    return status;
}

/* README example: calculate pade coefficients and check the documented approximation accuracy. */
void example_matrix_pade_approximation(void)
{
    TEST_ASSERT_INT_EQ(series_readme_pade(), 0);
}

static qfloat_t minimax_value(const qfloat_t *c, size_t count, qfloat_t x)
{
    qfloat_t next = QF_ZERO, after = QF_ZERO;
    for (size_t k = count; k-- > 1;) {
        qfloat_t current = qf_add(c[k], qf_sub(qf_mul_double(qf_mul(x, next), 2.0), after));
        after = next;
        next = current;
    }
    return qf_add(c[0], qf_sub(qf_mul(x, next), after));
}

static qfloat_t error_derivative(const qfloat_t *c, size_t count, qfloat_t x)
{
    qfloat_t previous = QF_ONE, current = qf_mul_double(x, 2.0);
    qfloat_t derivative = c[1];
    for (size_t k = 2; k < count; ++k) {
        derivative = qf_add(derivative, qf_mul_double(qf_mul(c[k], current), (double)k));
        qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0), previous);
        previous = current;
        current = next;
    }
    return qf_sub(qf_exp(x), derivative);
}

static bool remez_solve(qfloat_t *c, size_t count, const qfloat_t *nodes)
{
    enum { CAPACITY = 18 };
    size_t rows = count + 1;
    if (rows > CAPACITY)
        return false;
    number_t entries[CAPACITY * CAPACITY], rhs[CAPACITY];
    for (size_t row = 0; row < rows; ++row) {
        qfloat_t x = nodes[row], previous = QF_ONE, current = x;
        entries[row * rows] = NUM_ONE;
        entries[row * rows + 1] = num_create_from_qfloat(x);
        for (size_t k = 2; k < count; ++k) {
            qfloat_t next = qf_sub(qf_mul_double(qf_mul(x, current), 2.0), previous);
            entries[row * rows + k] = num_create_from_qfloat(next);
            previous = current;
            current = next;
        }
        entries[row * rows + count] = row % 2 ? NUM_NEG_ONE : NUM_ONE;
        rhs[row] = num_create_from_qfloat(qf_exp(x));
    }
    matrix_t *a = mat_create(rows, rows, entries), *b = mat_create(rows, 1, rhs);
    matrix_t *solution = a && b ? mat_solve(a, b) : NULL;
    bool ok = solution != NULL;
    if (solution) {
        for (size_t k = 0; k < count; ++k) {
            number_t value = mat_get_num(solution, k, 0);
            c[k] = num_to_qfloat(value);
            ok = ok && num_is_finite(value);
            num_destroy(&value);
        }
    }
    mat_free(solution);
    mat_free(b);
    mat_free(a);
    for (size_t k = 0; k < rows * rows; ++k)
        num_destroy(&entries[k]);
    for (size_t k = 0; k < rows; ++k)
        num_destroy(&rhs[k]);
    return ok;
}

static bool remez_extrema(const qfloat_t *c, size_t count, qfloat_t *nodes)
{
    size_t found = 1;
    nodes[0] = QF_NEG_ONE;
    qfloat_t left = QF_NEG_ONE, left_value = error_derivative(c, count, left);
    for (size_t j = 1; j <= 512; ++j) {
        qfloat_t right = qf_from_double(-1.0 + (double)j / 256.0);
        qfloat_t right_value = error_derivative(c, count, right);
        if (qf_isnan(right_value) || qf_isinf(right_value))
            return false;
        if (qf_lt(left_value, QF_ZERO) != qf_lt(right_value, QF_ZERO)) {
            if (found >= count)
                return false;
            qfloat_t lo = left, hi = right, low_value = left_value;
            for (size_t step = 0; step < 40; ++step) {
                qfloat_t middle = qf_mul_double(qf_add(lo, hi), 0.5);
                qfloat_t value = error_derivative(c, count, middle);
                if (qf_lt(value, QF_ZERO) == qf_lt(low_value, QF_ZERO)) {
                    lo = middle;
                    low_value = value;
                } else {
                    hi = middle;
                }
            }
            nodes[found++] = qf_mul_double(qf_add(lo, hi), 0.5);
        }
        left = right;
        left_value = right_value;
    }
    nodes[found] = QF_ONE;
    return found == count;
}

static int series_readme_minimax(void)
{
    enum { COUNT = 17, ITERATIONS = 8 };
    qfloat_t coefficients[COUNT], nodes[COUNT + 1];
    for (size_t j = 0; j <= COUNT; ++j)
        nodes[j] = qf_neg(qf_cos(qf_mul_double(QF_PI, (double)j / COUNT)));
    for (size_t iteration = 0; iteration < ITERATIONS; ++iteration) {
        if (!remez_solve(coefficients, COUNT, nodes) || !remez_extrema(coefficients, COUNT, nodes))
            return 1;
    }
    qfloat_t smallest = QF_ONE, largest = QF_ZERO, previous = QF_ZERO;
    if (fmt_print("Degree-16 Remez approximation of exp(x) on [-1, 1]\n") < 0)
        return 1;
    for (size_t j = 0; j <= COUNT; ++j) {
        qfloat_t error = qf_sub(qf_exp(nodes[j]), minimax_value(coefficients, COUNT, nodes[j]));
        qfloat_t magnitude = qf_abs(error);
        if (qf_isnan(error) || qf_isinf(error) || (j && qf_lt(error, QF_ZERO) == qf_lt(previous, QF_ZERO)))
            return 1;
        if (qf_lt(magnitude, smallest))
            smallest = magnitude;
        if (qf_gt(magnitude, largest))
            largest = magnitude;
        previous = error;
    }
    qfloat_t spread = qf_div(qf_sub(largest, smallest), largest);
    if (qf_isnan(spread) || qf_isinf(spread) || qf_gt(spread, qf_from_double(1e-6)))
        return 1;
    for (size_t k = 0; k < COUNT; ++k) {
        if (fmt_print("c[{k:02}] = {coefficient:.12e}\n", FMT(k), FMT(coefficient, coefficients[k])) < 0)
            return 1;
    }
    qfloat_t maximum_error = QF_ZERO;
    for (size_t j = 0; j <= 4096; ++j) {
        qfloat_t x = qf_from_double(-1.0 + (double)j / 2048.0);
        qfloat_t value = minimax_value(coefficients, COUNT, x);
        qfloat_t error = qf_abs(qf_sub(qf_exp(x), value));
        if (qf_isnan(error) || qf_isinf(error))
            return 1;
        if (qf_gt(error, maximum_error))
            maximum_error = error;
        if (j % 1024 == 0 && fmt_print("x={x:+.1f}: {value:.16f}\n", FMT(x), FMT(value)) < 0)
            return 1;
    }
    return qf_gt(maximum_error, qf_from_double(1e-18)) ||
           fmt_print("Alternating extrema: 18; relative ripple spread below 1e-6\n"
                     "Largest error on 4097 points: {maximum_error:.3e}\nAccuracy target: 1e-18\n",
                     FMT(maximum_error)) < 0;
}

/* README example: calculate minimax coefficients and check the documented approximation accuracy. */
void example_matrix_minimax_approximation(void)
{
    TEST_ASSERT_INT_EQ(series_readme_minimax(), 0);
}
