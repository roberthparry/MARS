/**
 * @file test_polynomial.c
 * @brief Numerical polynomial arithmetic and consumer-boundary regressions.
 *
 * SQL rows provide independent exact expectations for arithmetic, calculus, evaluation and interpolation. Stateful
 * fixtures cover ownership, invalid inputs, division identities, expression bindings, precision and cancellation.
 * The runnable example from docs/polynomial.md executes last using the native MARS test harness.
 */
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "computation-t.h"
#include "json-t.h"
#include "number-t.h"
#include "expression-t.h"
#include "polynomial-t.h"
#include "test_harness.h"
#include "test_database.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static number_t read_number(const json_t *value)
{
    const string_t *text = json_string_value(value);
    return text ? num_create_from_string(string_c_str(text)) : num_clone(NUM_NAN);
}

static number_t *read_vector(const json_t *array, size_t *count)
{
    *count = json_array_size(array);
    number_t *values = calloc(*count ? *count : 1, sizeof(*values));
    if (!values)
        abort();
    for (size_t i = 0; i < *count; ++i)
        values[i] = read_number(json_array_get(array, i));
    return values;
}

static void free_vector(number_t *values, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        num_destroy(&values[i]);
    free(values);
}

static polynomial_t *read_polynomial(const json_t *array)
{
    size_t count;
    number_t *values = read_vector(array, &count);
    polynomial_t *polynomial = poly_new(values, count);
    free_vector(values, count);
    return polynomial;
}

static bool matches(const polynomial_t *polynomial, const json_t *expected)
{
    polynomial_t *reference = read_polynomial(expected);
    bool ok = polynomial && reference && poly_size(polynomial) == poly_size(reference);
    for (size_t i = 0; ok && i < poly_size(reference); ++i) {
        number_t a = poly_coefficient(polynomial, i), b = poly_coefficient(reference, i);
        ok = num_eq(a, b);
        num_destroy(&a);
        num_destroy(&b);
    }
    poly_free(reference);
    return ok;
}

static void arithmetic_case(const void *data)
{
    const test_database_case_t *row = data;
    json_t *input = json_from_text(row->input), *expected = json_from_text(row->expected);
    const char *operation = string_c_str(json_string_value(json_array_get(input, 0)));
    polynomial_t *a = read_polynomial(json_array_get(input, 1));
    polynomial_t *b = read_polynomial(json_array_get(input, 2));
    polynomial_t *result = NULL, *other = NULL;
    number_t scalar = poly_coefficient(b, 0);
    if (!strcmp(operation, "add"))
        result = poly_add(a, b);
    else if (!strcmp(operation, "sub"))
        result = poly_sub(a, b);
    else if (!strcmp(operation, "mul"))
        result = poly_mul(a, b);
    else if (!strcmp(operation, "scale"))
        result = poly_scale(a, scalar);
    else if (!strcmp(operation, "derivative"))
        result = poly_derivative(a);
    else if (!strcmp(operation, "integral"))
        result = poly_integral(a, scalar);
    else if (!strcmp(operation, "pow")) {
        unsigned long exponent;
        if (num_to_ulong(scalar, &exponent))
            result = poly_pow(a, exponent);
    } else if (!strcmp(operation, "quotient")) {
        poly_divmod(a, b, &result, &other);
    } else if (!strcmp(operation, "remainder")) {
        poly_divmod(a, b, &other, &result);
    }
    bool ok = matches(result, expected) && poly_is_exact(result);
    poly_free(result);
    poly_free(other);
    poly_free(a);
    poly_free(b);
    num_destroy(&scalar);
    json_free(input);
    json_free(expected);
    TEST_ASSERT_TRUE(ok, string_c_str(row->name));
}

static void evaluation_case(const void *data)
{
    const test_database_case_t *row = data;
    json_t *input = json_from_text(row->input), *expected = json_from_text(row->expected);
    polynomial_t *polynomial = read_polynomial(json_array_get(input, 0));
    number_t argument = read_number(json_array_get(input, 1));
    number_t value = num_new(), derivative = num_new(), separate = poly_eval(polynomial, argument);
    number_t v = read_number(json_array_get(expected, 0)), d = read_number(json_array_get(expected, 1));
    bool ok = poly_eval_derivative(polynomial, argument, &value, &derivative) && num_eq(value, v) &&
              num_eq(derivative, d) && num_eq(separate, v);
    poly_free(polynomial);
    num_destroy(&argument);
    num_destroy(&value);
    num_destroy(&derivative);
    num_destroy(&separate);
    num_destroy(&v);
    num_destroy(&d);
    json_free(input);
    json_free(expected);
    TEST_ASSERT_TRUE(ok, string_c_str(row->name));
}

static void interpolation_case(const void *data)
{
    const test_database_case_t *row = data;
    json_t *input = json_from_text(row->input), *expected = json_from_text(row->expected);
    size_t count, value_count;
    number_t *arguments = read_vector(json_array_get(input, 0), &count);
    number_t *values = read_vector(json_array_get(input, 1), &value_count);
    polynomial_t *polynomial = count == value_count ? poly_interpolate(arguments, values, count) : NULL;
    bool ok = matches(polynomial, expected) && poly_is_exact(polynomial);
    for (size_t i = 0; ok && i < count; ++i) {
        number_t value = poly_eval(polynomial, arguments[i]);
        ok = num_eq(value, values[i]);
        num_destroy(&value);
    }
    poly_free(polynomial);
    free_vector(arguments, count);
    free_vector(values, value_count);
    json_free(input);
    json_free(expected);
    TEST_ASSERT_TRUE(ok, string_c_str(row->name));
}

static void test_polynomial_arithmetic(void)
{
    test_run_database_cases(__FILE__, __LINE__, "polynomial.arithmetic", "tests.test_polynomial_arithmetic", arithmetic_case);
}

static void test_polynomial_evaluation(void)
{
    test_run_database_cases(__FILE__, __LINE__, "polynomial.evaluation", "tests.test_polynomial_evaluation", evaluation_case);
}

static void test_polynomial_interpolation(void)
{
    test_run_database_cases(__FILE__, __LINE__, "polynomial.interpolation", "tests.test_polynomial_interpolation",
                            interpolation_case);
}

static void test_polynomial_ownership(void)
{
    number_t coefficients[] = {num_create_from_frac(2, 3), num_create_from_long(7), num_new()};
    polynomial_t *original = poly_new(coefficients, 3), *copy = poly_clone(original);
    for (size_t i = 0; i < 3; ++i)
        num_destroy(&coefficients[i]);
    size_t count;
    const number_t *view = poly_coefficients(original, &count);
    number_t coefficient = poly_coefficient(original, 1), absent = poly_coefficient(original, SIZE_MAX);
    bool ok = copy && count == 2 && poly_degree(original) == 1 && num_eq(view[1], coefficient) && num_is_zero(absent);
    num_destroy(&coefficient);
    num_destroy(&absent);
    poly_free(original);
    number_t argument = num_create_from_long(3), value = poly_eval(copy, argument), expected = num_create_from_frac(65, 3);
    ok = ok && num_eq(value, expected);
    poly_free(copy);
    num_destroy(&argument);
    num_destroy(&value);
    num_destroy(&expected);
    polynomial_t *zero = poly_new(NULL, 0);
    ok = ok && poly_is_zero(zero) && poly_is_exact(zero) && poly_degree(zero) == -1 && !poly_size(zero);
    poly_free(zero);
    poly_free(NULL);
    TEST_ASSERT_TRUE(ok, "coefficient ownership, canonical zero, borrowed views and independent clones");
}

static void test_polynomial_invalid(void)
{
    number_t coefficients[] = {NUM_ONE, NUM_ONE};
    polynomial_t *p = poly_new(coefficients, 2), *zero = poly_new(NULL, 0);
    polynomial_t *q = p, *r = zero;
    errno = 0;
    bool ok = !poly_divmod(p, zero, &q, &r) && errno == EDOM && q == p && r == zero;
    ok = !poly_divmod(p, p, &q, &q) && errno == EINVAL && ok;
    ok = !poly_new(NULL, 1) && errno == EINVAL && ok;
    ok = !poly_new(coefficients, SIZE_MAX) && errno == EOVERFLOW && ok;
    number_t nonfinite = NUM_NAN;
    errno = ERANGE;
    ok = !poly_new(&nonfinite, 1) && errno == EDOM && ok;
    number_t v = num_clone(NUM_ONE), d = num_clone(NUM_ONE);
    ok = !poly_eval_derivative(p, NUM_NAN, &v, &d) && num_eq(v, NUM_ONE) && num_eq(d, NUM_ONE) && ok;
    ok = !poly_eval_derivative(p, NUM_ONE, &v, &v) && errno == EINVAL && ok;
    ok = !poly_pow(p, SIZE_MAX) && errno == EOVERFLOW && ok;
    number_t xs[] = {NUM_ONE, NUM_ONE}, ys[] = {NUM_ZERO, NUM_ONE};
    errno = 0;
    ok = !poly_interpolate(xs, ys, 2) && errno == EDOM && ok;
    num_destroy(&v);
    num_destroy(&d);
    poly_free(p);
    poly_free(zero);
    TEST_ASSERT_TRUE(ok, "invalid inputs and failed operations preserve caller ownership");
}

static void test_polynomial_identities(void)
{
    number_t ac[] = {NUM_I, NUM_ONE, NUM_NEG_ONE}, bc[] = {NUM_ONE, NUM_I};
    polynomial_t *a = poly_new(ac, 3), *b = poly_new(bc, 2), *product = poly_mul(a, b);
    polynomial_t *sum = poly_add(product, b), *q = NULL, *r = NULL;
    bool ok = poly_divmod(sum, a, &q, &r);
    polynomial_t *qa = ok ? poly_mul(q, a) : NULL, *recovered = qa ? poly_add(qa, r) : NULL;
    polynomial_t *difference = recovered ? poly_sub(sum, recovered) : NULL;
    ok = ok && difference && poly_is_zero(difference) && poly_degree(r) < poly_degree(a);
    polynomial_t *integral = poly_integral(a, NUM_I), *derivative = integral ? poly_derivative(integral) : NULL;
    polynomial_t *calculus_difference = derivative ? poly_sub(a, derivative) : NULL;
    ok = ok && calculus_difference && poly_is_zero(calculus_difference);
    poly_free(a); poly_free(b); poly_free(product); poly_free(sum); poly_free(q); poly_free(r);
    poly_free(qa); poly_free(recovered); poly_free(difference); poly_free(integral); poly_free(derivative);
    poly_free(calculus_difference);
    TEST_ASSERT_TRUE(ok, "complex exact division and calculus identities");
}

static void test_polynomial_expression(void)
{
    expr_t *x = expr_new_var(NUM_NAN), *parameter = expr_new_var(NUM_ONE);
    const char *names[] = {"x", "a"};
    expr_t *symbols[] = {x, parameter};
    expr_t *expression = expr_from_expression_string("(x+1)^3+a*x", names, symbols, 2);
    expr_set_val(x, NUM_ONE);
    polynomial_t *polynomial = poly_from_expression(expression, x, 3);
    expr_t *restored = polynomial ? poly_to_expression(polynomial, x) : NULL;
    number_t expected[] = {NUM_ONE, num_create_from_long(4), num_create_from_long(3), NUM_ONE};
    bool ok = polynomial && restored && poly_degree(polynomial) == 3;
    for (size_t i = 0; ok && i < 4; ++i) {
        number_t coefficient = poly_coefficient(polynomial, i);
        ok = num_eq(coefficient, expected[i]);
        num_destroy(&coefficient);
    }
    number_t before = restored ? expr_eval(restored) : NUM_NAN;
    expr_set_val(parameter, NUM_TWO);
    number_t after = restored ? expr_eval(restored) : NUM_NAN;
    ok = ok && num_eq(before, after);
    polynomial_t *limited = poly_from_expression(expression, x, 2);
    ok = ok && !limited && errno == EOVERFLOW;
    expr_t *unsupported = expr_from_expression_string("1/(x-1)", names, symbols, 2);
    polynomial_t *bad = poly_from_expression(unsupported, x, SIZE_MAX);
    ok = ok && !bad && errno == ENOTSUP;
    poly_free(bad);
    expr_free(unsupported);
    unsupported = expr_from_expression_string("sin(x)", names, symbols, 2);
    bad = poly_from_expression(unsupported, x, SIZE_MAX);
    ok = ok && !bad && errno == ENOTSUP;
    poly_free(limited); poly_free(bad); poly_free(polynomial);
    expr_free(expression); expr_free(restored); expr_free(unsupported); expr_free(x); expr_free(parameter);
    num_destroy(&before); num_destroy(&after);
    num_destroy(&expected[1]); num_destroy(&expected[2]);
    TEST_ASSERT_TRUE(ok, "variable identity, captured parameters, degree bounds and unsupported expressions");
}

static void test_polynomial_precision(void)
{
    size_t saved = num_get_default_prec_bits();
    const size_t precisions[] = {53, 128, 256};
    bool ok = true;
    for (size_t i = 0; i < 3; ++i) {
        num_set_default_prec_bits(precisions[i]);
        number_t coefficients[] = {num_create_from_double(0.5), num_create_from_double(0.25), num_create_from_double(0.125)};
        number_t argument = num_create_from_double(0.5);
        polynomial_t *polynomial = poly_new(coefficients, 3);
        number_t value = poly_eval(polynomial, argument), v = num_new(), d = num_new();
        ok = poly_eval_derivative(polynomial, argument, &v, &d) && ok;
        ok = ok && num_to_double(value) == 0.65625 && num_to_double(v) == 0.65625 && num_to_double(d) == 0.375 &&
             num_get_default_prec_bits() == precisions[i];
        polynomial_t *q = NULL, *r = NULL;
        ok = poly_divmod(polynomial, polynomial, &q, &r) && ok;
        ok = ok && poly_is_zero(r) && poly_degree(q) == 0;
        for (size_t j = 0; j < 3; ++j)
            num_destroy(&coefficients[j]);
        num_destroy(&argument); num_destroy(&value); num_destroy(&v); num_destroy(&d);
        poly_free(polynomial); poly_free(q); poly_free(r);
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "inexact real evaluation and division preserve the selected precision");
}

static bool cancelled_polynomial(void *argument)
{
    polynomial_t *polynomial = argument;
    polynomial_t *result = poly_mul(polynomial, polynomial);
    bool ok = result != NULL;
    poly_free(result);
    return ok;
}

static void test_polynomial_cancellation(void)
{
    number_t coefficients[] = {NUM_ONE, NUM_ONE};
    polynomial_t *polynomial = poly_new(coefficients, 2);
    computation_options_t options = {.work_limit = 2};
    computation_t *control = computation_new(&options);
    bool ok = control && !computation_run(control, cancelled_polynomial, polynomial) &&
              computation_status(control) == COMPUTATION_BUDGET_EXHAUSTED;
    computation_free(control);
    control = computation_new(NULL);
    computation_cancel(control);
    ok = control && !computation_run(control, cancelled_polynomial, polynomial) &&
         computation_status(control) == COMPUTATION_CANCELLED && ok;
    computation_free(control);
    number_t value = poly_eval(polynomial, NUM_ONE);
    ok = ok && num_eq(value, NUM_TWO);
    num_destroy(&value);
    poly_free(polynomial);
    TEST_ASSERT_TRUE(ok, "budget exhaustion and cancellation discard partial results without consuming the input");
}

/* README example: docs/polynomial.md; kept as a complete runnable programme body. */
static void example_polynomial_evaluation(void)
{
    number_t coefficients[] = {num_create_from_long(1), num_create_from_long(2), num_create_from_long(3)};
    polynomial_t *polynomial = poly_new(coefficients, 3);
    for (size_t i = 0; i < 3; ++i)
        num_destroy(&coefficients[i]);
    number_t argument = num_create_from_long(2), value = num_new(), derivative = num_new();
    bool ok = polynomial && poly_eval_derivative(polynomial, argument, &value, &derivative);
    char *v = ok ? num_to_c_string(value) : NULL, *d = ok ? num_to_c_string(derivative) : NULL;
    if (v && d)
        printf("p(2) = %s\np'(2) = %s\n", v, d);
    TEST_ASSERT_TRUE(v && d && !strcmp(v, "17") && !strcmp(d, "14"), "README evaluation and derivative");
    free(v); free(d);
    num_destroy(&argument); num_destroy(&value); num_destroy(&derivative);
    poly_free(polynomial);
}

/* Execute ordinary checks before the documented example. */
int tests_main(void)
{
    TEST_RUN_IN_GROUP(test_polynomial_arithmetic, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_evaluation, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_interpolation, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_ownership, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_invalid, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_identities, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_expression, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_precision, tests, NULL);
    TEST_RUN_IN_GROUP(test_polynomial_cancellation, tests, NULL);
    TEST_RUN_OUTPUT_IN_GROUP(example_polynomial_evaluation, readme_examples);
    return 0;
}
