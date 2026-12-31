/**
 * @file equation_polynomial.c
 * @brief Polynomial coefficient extraction and reconstruction.
 *
 * Uses the polynomial module for numerical coefficient capture and rebuilds expanded
 * expressions. Root solvers depend on this representation rather than reparsing displayed mathematics.
 *
 * This belongs to the equation_t implementation. Public callers work with equations and solution collections;
 * internal matching or numerical attempts are not independent application APIs.
 */

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

#include "polynomial-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "expr_internal.h"
#define MARS_EQUATION_INTERNAL_ACCESS
#include "equation_internal.h"

static void equ_poly_canonicalize_real(number_t *poly, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        number_t imaginary = num_imag_part(poly[i]);
        if (num_is_zero(imaginary)) {
            number_t real = num_real_part(poly[i]);
            num_destroy(&poly[i]);
            poly[i] = real;
        }
        num_destroy(&imaginary);
    }
}

bool equ_match_polynomial_expr(const expr_t *expr, const expr_t *wrt, size_t max_degree, number_t *coeffs_out)
{
    if (!coeffs_out || max_degree == SIZE_MAX)
        return false;
    polynomial_t *polynomial = poly_from_expression(expr, wrt, max_degree);
    if (!polynomial)
        return false;
    size_t count;
    const number_t *coefficients = poly_coefficients(polynomial, &count);
    for (size_t i = 0; i <= max_degree; ++i) {
        num_destroy(&coeffs_out[i]);
        coeffs_out[i] = num_clone(i < count ? coefficients[i] : NUM_ZERO);
    }
    equ_poly_canonicalize_real(coeffs_out, max_degree + 1);
    poly_free(polynomial);
    return true;
}

bool equ_match_polynomial_alloc(const expr_t *expr, const expr_t *wrt, number_t **coeffs_out, size_t *degree_out)
{
    if (!coeffs_out || !degree_out)
        return false;
    polynomial_t *polynomial = poly_from_expression(expr, wrt, SIZE_MAX);
    if (!polynomial)
        return false;
    size_t count;
    const number_t *source = poly_coefficients(polynomial, &count);
    size_t output_count = count ? count : 1;
    number_t *coefficients = malloc(output_count * sizeof(*coefficients));
    if (!coefficients) {
        poly_free(polynomial);
        return false;
    }
    for (size_t i = 0; i < output_count; ++i)
        coefficients[i] = num_clone(count ? source[i] : NUM_ZERO);
    equ_poly_canonicalize_real(coefficients, output_count);
    poly_free(polynomial);
    *coeffs_out = coefficients;
    *degree_out = output_count - 1;
    return true;
}

static expr_t *equ_polynomial_expression_from_coefficients(expr_t *const *coeffs, size_t degree, const expr_t *wrt)
{
    expr_t *sum = NULL;

    for (size_t power = degree + 1u; power-- > 0u;) {
        number_t value = num_new();
        bool zero = expr_match_const_value(coeffs[power], &value) && num_is_zero(value);
        num_destroy(&value);
        if (zero)
            continue;

        expr_t *term = NULL;
        if (!power) {
            term = expr_clone(coeffs[power]);
        } else {
            number_t exponent = num_create_from_long((long)power);
            expr_t *base = power == 1u ? expr_clone(wrt) : expr_pow(wrt, &exponent);
            term = base ? expr_mul(coeffs[power], base) : NULL;
            expr_free(base);
            num_destroy(&exponent);
        }
        if (!term) {
            expr_free(sum);
            return NULL;
        }
        expr_t *next = sum ? expr_add(sum, term) : expr_clone(term);
        expr_free(term);
        expr_free(sum);
        if (!next)
            return NULL;
        sum = next;
    }

    return sum ? expr_simplify_owned(sum) : expr_new_const(NUM_ZERO);
}

static expr_t *equ_display_expanded_side(const expr_t *expr, const expr_t *wrt)
{
    expr_t **coeffs = NULL;
    size_t degree = 0u;
    expr_t *expanded = NULL;

    /* Numerical extraction is for root finding, not for replacing exact display coefficients. */
    if (expr && wrt && equ_collect_symbolic_polynomial_alloc(expr, wrt, &coeffs, &degree))
        expanded = equ_polynomial_expression_from_coefficients(coeffs, degree, wrt);

    if (coeffs) {
        for (size_t i = 0u; i <= degree; ++i)
            expr_free(coeffs[i]);
        free(coeffs);
    }
    return expanded ? expanded : expr_display_expanded(expr);
}

/* Expand both equation sides without evaluating their symbolic coefficients. */
equation_t *equ_display_expanded(const equation_t *equation, const expr_t *wrt)
{
    expr_t *lhs;
    expr_t *rhs;
    equation_t *expanded;

    if (!equation)
        return NULL;

    lhs = equ_display_expanded_side(equ_lhs(equation), wrt);
    rhs = equ_display_expanded_side(equ_rhs(equation), wrt);
    if (!lhs || !rhs) {
        expr_free(rhs);
        expr_free(lhs);
        return NULL;
    }

    expanded = equ_new(lhs, rhs);
    if (expanded &&
        (equ_set_display_TeX(expanded, equ_lhs_display_TeX(equation), equ_rhs_display_TeX(equation)) != 0 ||
         equ_set_display_unbound(expanded, equ_lhs_display_unbound(equation), equ_rhs_display_unbound(equation)) != 0)) {
        equ_free(expanded);
        expanded = NULL;
    }
    expr_free(rhs);
    expr_free(lhs);
    return expanded;
}
