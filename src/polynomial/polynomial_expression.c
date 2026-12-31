/**
 * @file polynomial_expression.c
 * @brief Numerical polynomial capture and expression reconstruction.
 *
 * Recognises univariate expression structure through the expression module's controlled declaration interface.
 * Captures numerical parameters without changing variable bindings, and reconstructs native symbolic monomials.
 * Symbolic coefficients and variable denominators are deliberately left to the expression and equation modules.
 */
#include <errno.h>
#include <stdint.h>

#include "computation-t.h"
#include "expression-t.h"
#include "polynomial-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "expr_internal.h"

static bool step(void)
{
    computation_t *control = computation_current();
    return !control || computation_checkpoint(control, 1);
}

static polynomial_t *bounded(polynomial_t *result, size_t maximum_degree)
{
    if (result && poly_size(result) && (size_t)poly_degree(result) > maximum_degree) {
        poly_free(result);
        errno = EOVERFLOW;
        return NULL;
    }
    return result;
}

static polynomial_t *capture(const expr_t *expression, const expr_t *variable, size_t maximum_degree)
{
    if (!step())
        return NULL;
    number_t value = num_clone(NUM_ZERO);
    polynomial_t *result = NULL;
    expr_t *variables[] = {(expr_t *)variable};
    const expr_t *left = NULL, *right = NULL, *base = NULL;
    bool used = false, subtract = false;
    size_t index = 0;

    if (expr_match_const_value(expression, &value)) {
        result = poly_new(&value, 1);
        goto cleanup;
    }
    if (expr_match_var_expr(expression, 1, variables, &index)) {
        number_t coefficients[] = {NUM_ZERO, NUM_ONE};
        result = poly_new(coefficients, 2);
        goto cleanup;
    }
    if (!expr_collect_var_usage(expression, 1, variables, &used))
        goto cleanup;
    if (!used) {
        num_destroy(&value);
        value = expr_eval(expression);
        if (num_is_finite(value))
            result = poly_new(&value, 1);
        else
            errno = ENOTSUP;
        goto cleanup;
    }
    if (expr_match_scaled_expr(expression, &value, &base) && base && base != expression) {
        polynomial_t *operand = capture(base, variable, maximum_degree);
        result = operand ? poly_scale(operand, value) : NULL;
        poly_free(operand);
        goto cleanup;
    }
    if (expr_match_pow_const(expression, &base, &value)) {
        unsigned long exponent;
        if (!num_is_integer(value) || !num_is_real(value) || !num_to_ulong(value, &exponent)) {
            errno = ENOTSUP;
            goto cleanup;
        }
        polynomial_t *operand = capture(base, variable, maximum_degree);
        if (operand && poly_degree(operand) > 0 && exponent > maximum_degree / (size_t)poly_degree(operand)) {
            errno = EOVERFLOW;
        } else if (operand) {
            result = poly_pow(operand, exponent);
        }
        poly_free(operand);
        goto cleanup;
    }
    bool additive = expr_match_add_sub_expr(expression, &left, &right, &subtract);
    if (additive || expr_match_mul_expr(expression, &left, &right)) {
        polynomial_t *a = capture(left, variable, maximum_degree);
        polynomial_t *b = a ? capture(right, variable, maximum_degree) : NULL;
        if (a && b) {
            if (additive)
                result = subtract ? poly_sub(a, b) : poly_add(a, b);
            else
                result = poly_mul(a, b);
        }
        poly_free(a);
        poly_free(b);
        goto cleanup;
    }
    errno = ENOTSUP;
cleanup:
    num_destroy(&value);
    return bounded(result, maximum_degree);
}

/* Capture finite numerical coefficients while preserving the chosen variable's identity. */
polynomial_t *poly_from_expression(const expr_t *expression, const expr_t *variable, size_t maximum_degree)
{
    if (!expression || !variable || !expr_is_variable(variable)) {
        errno = EINVAL;
        return NULL;
    }
    return capture(expression, variable, maximum_degree);
}

/* Reconstruct ordinary monomials through native expression constructors. */
expr_t *poly_to_expression(const polynomial_t *polynomial, const expr_t *argument)
{
    if (!polynomial || !argument) {
        errno = EINVAL;
        return NULL;
    }
    size_t count;
    const number_t *coefficients = poly_coefficients(polynomial, &count);
    expr_t *sum = NULL;
    for (size_t power = 0; power < count; ++power) {
        if (!step())
            goto failure;
        if (num_is_zero(coefficients[power]))
            continue;
        expr_t *coefficient = expr_new_const(coefficients[power]);
        expr_t *term = NULL;
        if (!power) {
            term = coefficient;
        } else {
            number_t exponent = num_create_from_long((long)power);
            expr_t *factor = power == 1 ? expr_clone(argument) : expr_pow(argument, &exponent);
            num_destroy(&exponent);
            term = coefficient && factor ? expr_mul(coefficient, factor) : NULL;
            expr_free(factor);
            expr_free(coefficient);
        }
        if (!term)
            goto failure;
        if (!sum) {
            sum = term;
        } else {
            expr_t *next = expr_add(sum, term);
            expr_free(term);
            expr_free(sum);
            sum = next;
            if (!sum)
                return NULL;
        }
    }
    return sum ? sum : expr_new_const(NUM_ZERO);
failure:
    expr_free(sum);
    return NULL;
}
