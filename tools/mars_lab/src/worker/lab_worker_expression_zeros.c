/**
 * @file lab_worker_expression_zeros.c
 * @brief Set-valued zero-target evaluation for the Lab's Expression worksheet.
 *
 * Recognises a top-level inverse-zeta expression structurally and presents its exact trivial-zero family
 * alongside a bounded numerical sample of non-trivial zeroes. Uses the native equation search internally;
 * no worksheet mode, authored expression, binding or scalar inverse domain is changed. Sampled roots are
 * refined at the worker's guarded precision and are never advertised as an exhaustive inverse.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

#include "number-t.h"
#include "string-t.h"
#include "expression-t.h"
#include "equation-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_LAB_WORKER_INTERNAL_ACCESS
#include "lab_worker_internal.h"

static int expression_zeta_zero_target(const expr_t *expression)
{
    expr_t *zero = expr_new_const(NUM_ZERO);
    expr_t *prototype = zero ? expr_zetainv(zero) : NULL;
    if (!prototype) {
        expr_free(zero);
        errno = ENOMEM;
        return -1;
    }
    const expr_t *argument = NULL;
    bool matches = prototype && expr_match_same_reapplicable_unary_function(expression, prototype, &argument);
    number_t value = matches ? expr_eval(argument) : NUM_NAN;
    bool result = matches && num_is_finite(value) && num_is_zero(value);
    num_destroy(&value);
    expr_free(prototype);
    expr_free(zero);
    return result;
}

static int compare_zero_heights(const void *left, const void *right)
{
    number_t a = num_imag_part(*(const number_t *)left), b = num_imag_part(*(const number_t *)right);
    int order = num_cmp(a, b);
    num_destroy(&b);
    num_destroy(&a);
    return order;
}

static equation_t *zeta_zero_equation(void)
{
    expr_t *coordinate = expr_new_named_var(NUM_NAN, "s");
    expr_t *zeta = coordinate ? expr_zeta(coordinate) : NULL;
    expr_t *zero = expr_new_const(NUM_ZERO);
    equation_t *equation = zeta && zero ? equ_new_with_inferred_bindings(zeta, zero) : NULL;
    expr_free(zero);
    expr_free(zeta);
    expr_free(coordinate);
    return equation;
}

/* Print one Expression-mode value collection without changing the scalar numerical inverse. */
int lab_worker_expression_zero_values(const expr_t *expression, int precision)
{
    int target = expression_zeta_zero_target(expression);
    if (target <= 0)
        return target;
    enum { SAMPLE_PAIRS = 3 };
    equation_t *equation = zeta_zero_equation();
    number_t upper = num_create_from_long(26);
    errno = 0;
    equation_solutions_t *solutions = equation
        ? equ_search_zeta_zeros(equation, NUM_ZERO, upper, SAMPLE_PAIRS, NULL) : NULL;
    int error = solutions ? 0 : errno;
    number_t roots[SAMPLE_PAIRS] = {0};
    size_t count = equ_solutions_count(solutions);
    if (solutions && count != SAMPLE_PAIRS)
        error = EAGAIN;
    string_t *values = solutions && count == SAMPLE_PAIRS ? string_new_with("[") : NULL;
    bool ok = values != NULL;
    for (size_t i = 0; i < count && i < SAMPLE_PAIRS; ++i) {
        roots[i] = expr_eval(equ_rhs(equ_solutions_at(solutions, i)));
        ok = num_is_finite(roots[i]) && ok;
    }
    if (ok)
        qsort(roots, count, sizeof(*roots), compare_zero_heights);
    /* The sample has exactly three conjugate pairs; its bounded traversal does not enumerate the zero set. */
    for (size_t i = 0; ok && i < count; ++i) {
        number_t conjugate = num_conj(roots[i]);
        string_t *positive = lab_worker_number_text(roots[i], precision);
        string_t *negative = lab_worker_number_text(conjugate, precision);
        ok = positive && negative && (!i || string_append_cstr(values, ", ") >= 0) &&
             string_append_string(values, positive) >= 0 && string_append_cstr(values, ", ") >= 0 &&
             string_append_string(values, negative) >= 0;
        string_free(negative);
        string_free(positive);
        num_destroy(&conjugate);
    }
    ok = ok && string_append_cstr(values, "]") >= 0;
    if (ok) {
        printf("value %s\nvalue_title Nontrivial zeroes (sample)\n", string_c_str(values));
        printf("value_note Exact trivial zeroes: {−2n : n = 1, 2, 3, …}. "
               "The nontrivial zeroes below are a numerical sample, not the complete set. "
               "The search does not assume the Riemann hypothesis.\n");
    }
    for (size_t i = 0; i < SAMPLE_PAIRS; ++i)
        num_destroy(&roots[i]);
    string_free(values);
    equ_solutions_free(solutions);
    equ_free(equation);
    num_destroy(&upper);
    if (!ok)
        errno = error ? error : ENOMEM;
    return ok ? 1 : -1;
}
