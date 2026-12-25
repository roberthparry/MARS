/**
 * @file test_equation.c
 * @brief Algebraic equation and solution regression suite.
 *
 * Checks parsing, bindings, exact polynomial or surd solutions and supported numerical solving. Expected output
 * and solver boundaries are exercised through the common equation API.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "format-t.h"
#include "string-t.h"
#include "computation-t.h"
#include "equation-t.h"
#include "expression-t.h"
#include "json-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_SHARED_EQUATION_INTERNAL_ACCESS
#include "internal/equation_internal.h"
#include "test_harness.h"
#include "test_database.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/*
 * Readme example worth keeping visible:
 *
 *   num_set_default_prec_digits(64);
 *
 *   equation_t *kepler =
 *       equ_from_string("{ M = E - e*sin(E) | E = 1.5; M = 1.5, e = 0.0167 }");
 *
 * This demonstrates the current equation model:
 * - the equation text carries both variable and constant bindings
 * - symbolic solving is tried first
 * - numeric fallback reuses the supplied variable value as its starting point
 * - precision can be fixed up front in significant decimal digits
 */

typedef equation_solutions_t equation_solve_result_t;

static int test_equation_derive_solutions_call(const equation_t *equation, equation_solutions_t **out)
{
    *out = equ_derive_solutions(equation);
    return *out ? 0 : -1;
}

#define ASSERT_NEW_RESULT(name) equation_solutions_t *(name) = NULL
#define RESULT_COUNT(result_ptr) equ_solutions_count((result_ptr))
#define RESULT_IS_SOLVED(result_ptr) (equ_solutions_count((result_ptr)) > 0u)
#define RESULT_SOLUTION(result_ptr, index) equ_solutions_at((result_ptr), (index))
#define equ_solve_result_free(ptr) equ_solutions_free((ptr))
#define equ_solve_for(equation, wrt, result_ptr) test_equation_derive_solutions_call((equation), &(result_ptr))
#define equ_solve_numeric(equation, bindings, options, result_ptr)                                                     \
    test_equation_derive_solutions_call((equation), &(result_ptr))

static expr_t *test_equation_const_d(double value)
{
    number_t number = num_create_from_double(value);
    expr_t *expr = expr_new_const(number);

    num_destroy(&number);
    return expr;
}

static expr_t *test_equation_named_var_d(double value, const char *name)
{
    number_t number = num_create_from_double(value);
    expr_t *expr = expr_new_named_var(number, name);

    num_destroy(&number);
    return expr;
}

static bool test_number_equals_long(number_t got, long want_value)
{
    number_t want = num_create_from_long(want_value);
    bool ok = num_eq(got, want);

    num_destroy(&want);
    return ok;
}

static bool test_equation_result_contains_long(const equation_solve_result_t *result, long want_value)
{
    for (size_t i = 0u; i < RESULT_COUNT(result); ++i) {
        number_t value = expr_eval(equ_rhs(RESULT_SOLUTION(result, i)));
        bool match = test_number_equals_long(value, want_value);

        num_destroy(&value);
        if (match)
            return true;
    }

    return false;
}

static bool test_equation_result_contains_number_text(const equation_solve_result_t *result, const char *want_text)
{
    number_t want = num_create_from_string(want_text);
    bool found = false;

    for (size_t i = 0u; i < RESULT_COUNT(result); ++i) {
        number_t value = expr_eval(equ_rhs(RESULT_SOLUTION(result, i)));

        found = num_eq(value, want);
        num_destroy(&value);
        if (found)
            break;
    }

    num_destroy(&want);
    return found;
}

static bool test_equation_result_has_solution_for(const equation_solve_result_t *result, const expr_t *wrt)
{
    for (size_t i = 0u; i < RESULT_COUNT(result); ++i) {
        if (equ_is_solved_for(RESULT_SOLUTION(result, i), wrt))
            return true;
    }

    return false;
}

static bool test_equation_all_solutions_satisfy(const equation_t *equation, const expr_t *wrt,
                                                const equation_solve_result_t *result, const char *tolerance_text)
{
    expr_t *residual = equ_residual(equation);
    number_t tolerance = num_create_from_string(tolerance_text);
    bool ok = residual != NULL;

    for (size_t i = 0u; ok && i < RESULT_COUNT(result); ++i) {
        const expr_t *rhs = equ_rhs(RESULT_SOLUTION(result, i));
        expr_t *substituted = expr_substitute(residual, wrt, rhs);
        number_t value = substituted ? expr_eval(substituted) : num_new();
        number_t magnitude = num_abs(value);

        ok = substituted && num_is_finite(magnitude) && num_le(magnitude, tolerance);
        if (!ok) {
            string_t *error = num_to_string(magnitude);
            number_t root_value = expr_eval(rhs);
            printf("Root %zu residual %s (root precision %zu bits), expected at most %s\n", i,
                   error ? string_c_str(error) : "unavailable", num_get_prec_bits(root_value), tolerance_text);
            num_destroy(&root_value);
            string_free(error);
        }
        num_destroy(&magnitude);
        num_destroy(&value);
        expr_free(substituted);
    }

    num_destroy(&tolerance);
    expr_free(residual);
    return ok;
}

static bool test_equation_nonreal_solutions_have_conjugates(const equation_solve_result_t *result)
{
    for (size_t i = 0u; i < RESULT_COUNT(result); ++i) {
        number_t value = expr_eval(equ_rhs(RESULT_SOLUTION(result, i)));
        number_t conjugate;
        bool found = false;

        if (num_is_real(value)) {
            num_destroy(&value);
            continue;
        }
        conjugate = num_conj(value);
        for (size_t j = 0u; j < RESULT_COUNT(result); ++j) {
            number_t candidate = expr_eval(equ_rhs(RESULT_SOLUTION(result, j)));

            found = num_eq(candidate, conjugate);
            num_destroy(&candidate);
            if (found)
                break;
        }
        num_destroy(&conjugate);
        num_destroy(&value);
        if (!found)
            return false;
    }
    return true;
}

static bool test_equation_rhs_string_equals(const equation_t *equation, const char *want)
{
    string_t *text;
    bool ok;

    if (!equation)
        return false;

    text = expr_to_text(equ_rhs(equation), style_EXPRESSION);
    if (!text)
        return false;

    ok = strcmp(string_c_str(text), want) == 0;
    string_free(text);
    return ok;
}

static bool test_equation_result_has_rhs_string(const equation_solve_result_t *result, const char *want)
{
    for (size_t i = 0u; i < RESULT_COUNT(result); ++i) {
        string_t *text = expr_to_text(equ_rhs(RESULT_SOLUTION(result, i)), style_UNBOUND);
        bool ok = text && strcmp(string_c_str(text), want) == 0;

        string_free(text);
        if (ok)
            return true;
    }

    return false;
}

static bool test_equation_rhs_text_contains(const equation_t *equation, style_t style, const char *want)
{
    string_t *text;
    bool ok;

    if (!equation)
        return false;

    text = expr_to_text(equ_rhs(equation), style);
    if (!text)
        return false;

    ok = strstr(string_c_str(text), want) != NULL;
    string_free(text);
    return ok;
}

static bool test_equation_result_has_rhs_text_containing(const equation_solve_result_t *result, style_t style,
                                                         const char *want)
{
    for (size_t i = 0u; i < RESULT_COUNT(result); ++i) {
        if (test_equation_rhs_text_contains(RESULT_SOLUTION(result, i), style, want))
            return true;
    }

    return false;
}

static bool test_equation_result_has_rhs_text_containing_either(const equation_solve_result_t *result, style_t style,
                                                                const char *left, const char *right)
{
    return test_equation_result_has_rhs_text_containing(result, style, left) ||
           test_equation_result_has_rhs_text_containing(result, style, right);
}

static void example_equation_quadratic_solve(void)
{
    size_t saved_digits = num_get_default_prec_digits();

    num_set_default_prec_digits(72u);

    equation_t *equation = equ_from_string("x^2 - x - 1 = 0");
    equation_solutions_t *solutions = equ_derive_solutions(equation);

    for (size_t i = 0; i < equ_solutions_count(solutions); ++i) {
        const equation_t *solution = equ_solutions_at(solutions, i);
        if (solution)
            fmt_print("solution[{i}] = {solution:unbound}\n", FMT(i), FMT(solution));
    }

    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_digits(saved_digits);
}

static void example_equation_sextic_solve(void)
{
    /* README example: docs/equation.md; retain 72 working digits and show 50-digit approximations. */
    size_t saved_digits = num_get_default_prec_digits();

    num_set_default_prec_digits(72u);

    equation_t *equation = equ_from_string("x^6 - 3x^5 + 2x^2 + x + 5 = 0");
    equation_solutions_t *solutions = equ_derive_solutions(equation);

    for (size_t i = 0; i < equ_solutions_count(solutions); ++i) {
        const equation_t *solution = equ_solutions_at(solutions, i);
        if (solution) {
            number_t root = expr_eval(equ_rhs(solution));
            fmt_print("solution[{i}] = x ≈ {root:.50n}\n", FMT(i), FMT(root));
            num_destroy(&root);
        }
    }

    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_digits(saved_digits);
}

static void example_equation_kepler(void)
{
    size_t saved_digits = num_get_default_prec_digits();
    equation_t *kepler;
    equation_solutions_t *solutions;
    const equation_t *first;

    num_set_default_prec_digits(64u);

    kepler = equ_from_string("{ M = E - e*sin(E) | E = 1.5; M = 1.5, e = 0.0167 }");
    solutions = equ_derive_solutions(kepler);
    first = equ_solutions_at(solutions, 0u);

    if (first)
        fmt_print("{first}\n", FMT(first));

    equ_solutions_free(solutions);
    equ_free(kepler);
    num_set_default_prec_digits(saved_digits);
}

static void example_equation_output_form(void)
{
    equation_t *equation = equ_from_string("2*x + 3 = 7");
    string_t *text = equ_to_text(equation, style_UNBOUND);

    if (text)
        fmt_print("{text}\n", FMT(text));

    string_free(text);
    equ_free(equation);
}

static void test_equation_infers_existing_binding_nodes(void)
{
    expr_t *x = expr_new_named_var(NUM_NAN, "x");
    number_t two = num_create_from_long(2);
    number_t three = num_create_from_long(3);
    expr_t *a = expr_new_named_const(two, "a");
    expr_t *b = expr_new_named_const(three, "b");
    expr_t *lhs = expr_mul(a, x);
    expr_t *rhs = expr_add(x, b);
    equation_t *equation = equ_new_with_inferred_bindings(lhs, rhs);

    ASSERT_NOT_NULL(equation);
    ASSERT_TRUE(equ_binding(equation, "x") == x);
    ASSERT_TRUE(equ_binding(equation, "a") == a);
    ASSERT_TRUE(equ_binding(equation, "b") == b);
    ASSERT_EQ_INT((int)expr_bindings_count(equ_bindings(equation)), 3);
    for (size_t i = 0u; i < expr_bindings_count(equ_bindings(equation)); ++i)
        ASSERT_TRUE(expr_bindings_is_constant_at(equ_bindings(equation), i) ==
                    (expr_bindings_expr_at(equ_bindings(equation), i) != x));
    expr_free(rhs);
    expr_free(lhs);
    expr_free(b);
    expr_free(a);
    expr_free(x);
    num_destroy(&three);
    num_destroy(&two);

    equation_solutions_t *solutions = equ_derive_solutions(equation);
    ASSERT_NOT_NULL(solutions);
    ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
    ASSERT_TRUE(test_equation_result_contains_long(solutions, 3));
    equ_solutions_free(solutions);
    number_t five = num_create_from_long(5);
    expr_set_val(equ_binding(equation, "b"), five);
    num_destroy(&five);
    solutions = equ_derive_solutions(equation);
    ASSERT_NOT_NULL(solutions);
    ASSERT_TRUE(test_equation_result_contains_long(solutions, 5));
    equ_solutions_free(solutions);
    equ_free(equation);
    ASSERT_TRUE(equ_new_with_inferred_bindings(NULL, NULL) == NULL);
}

static void test_equation_from_string_shares_symbols_across_sides(void)
{
    equation_t *equation = equ_from_string("{ x = x + 1 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_FALSE(equ_is_solved_for(equation, x));
    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_FALSE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 0);

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_from_string_accepts_bare_equation(void)
{
    equation_t *equation = equ_from_string("2*x + 3 = 7");
    equation_t *multi = equ_from_string("x + y = z");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    ASSERT_NOT_NULL(multi);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);
    ASSERT_EQ_INT((int)expr_bindings_count(equ_bindings(multi)), 3);
    ASSERT_NOT_NULL(equ_binding(multi, "x"));
    ASSERT_NOT_NULL(equ_binding(multi, "y"));
    ASSERT_NOT_NULL(equ_binding(multi, "z"));

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(multi);
    equ_free(equation);
}

static void test_equation_expands_algebraic_sequence_ellipsis(void)
{
    {
        const char *scoped_equations[] = {
            "sum(k, 1, 3, k^s) = 14 | s = 2",
            "Σ_(k=1)^3 k^s = 14 | s = 2",
            "product(k, 1, 3, k^s) = 36 | s = 2",
            "Π_(k=1)^3 k^s = 36 | s = 2",
            "2^s + 3^s + 5^s + ... + 7^s = 87 | s = 2",
        };

        for (size_t i = 0u; i < sizeof(scoped_equations)/sizeof(scoped_equations[0]); ++i) {
            equation_t *equation = equ_from_string(scoped_equations[i]);
            expr_t *residual;
            number_t value;

            ASSERT_NOT_NULL(equation);
            ASSERT_EQ_INT((int)expr_bindings_count(equ_bindings(equation)), 1);
            residual = equ_residual(equation);
            ASSERT_NOT_NULL(residual);
            value = expr_eval(residual);
            ASSERT_TRUE(num_is_zero(value));
            num_destroy(&value);
            expr_free(residual);
            equ_free(equation);
        }
        equation_t *prime_equation = equ_from_string(
            "0.6243299885435508709929363831008372441796426201805292869735519024956380888551132544624602761955398688691404103940627431"
            " = 1/2^s + 1/3^s + 1/5^s + 1/7^s + 1/11^s + 1/13^s + 1/17^s + ... + 1/99991^s");

        ASSERT_NOT_NULL(prime_equation);
        ASSERT_EQ_INT((int)expr_bindings_count(equ_bindings(prime_equation)), 1);
        ASSERT_NOT_NULL(equ_binding(prime_equation, "s"));
        equ_free(prime_equation);
    }
    const char *linear_input = "x + 2x + 3x + ... + 10x = 100";
    const char *arithmetic_inputs[] = {
        "x + 3x + ... + 9x = 25",
        "x+4x+7x+10x+13x+16x+19x+22x+...+64x = 1430",
        "x + 4*x + 7*x + … + 64*x = 1430",
    };
    const long arithmetic_solutions[] = {
        1L,
        2L,
        2L,
    };
    const char *quadratic_inputs[] = {
        "x+4x+9x+...+100x = 20",
        "x + 4*x + 9*x + 16*x + … + 100*x = 20",
    };
    const char *cubic_inputs[] = {
        "x + 8x + 27x + ... + 1000x = 2000",
        "x + 8x + 27x + 64x + ... + 1000x = 2000",
    };
    const char *quartic_input = "x + 16x + 81x + 256x + ... + 10000x = 2000";
    const char *sparse_polynomial_inputs[] = {
        "x + 17x + 83x + 259x + ... + 10009x = 10000",
        "6x + 15x + 36x + ... + 1023x = 3165",
        "7x + 41x + 259x + 1051x + 3167x + ... + 100177x = 221500",
    };
    const char *lagrange_input = "x + 21x + 92x + 275x + ... + 10109x = 10000";
    const char *harmonic_input = "x + x/2 + x/3 + x/4 + ... + x/10 = 1";
    const char *geometric_input = "x + 2x + 4x + ... + 64x = 127";
    const char *large_input = "100000000000000000000x+100000000000000000003x+100000000000000000008x+"
                              "...+100000000000000000099x = 1";

    {
        equation_t *equation = equ_from_string(linear_input);
        equation_solutions_t *solutions;
        string_t *TeX;
        string_t *expanded_text;

        ASSERT_NOT_NULL(equation);
        expanded_text = equ_to_text(equation, style_UNBOUND);
        TeX = equ_to_text(equation, style_LATEX);
        ASSERT_NOT_NULL(expanded_text);
        ASSERT_NOT_NULL(TeX);
        ASSERT_TRUE(strcmp(string_c_str(expanded_text), "55x = 100") == 0);
        ASSERT_TRUE(strstr(string_c_str(TeX), "\\sum_{n=1}^{10}") != NULL);
        ASSERT_TRUE(strstr(string_c_str(TeX), "n\\mkern-2mu x") != NULL);

        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "20/11"));

        equ_solutions_free(solutions);
        string_free(TeX);
        string_free(expanded_text);
        equ_free(equation);
    }

    for (size_t i = 0u; i < sizeof(arithmetic_inputs) / sizeof(arithmetic_inputs[0]); ++i) {
        equation_t *equation = equ_from_string(arithmetic_inputs[i]);
        equation_solutions_t *solutions;

        ASSERT_NOT_NULL(equation);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_long(solutions, arithmetic_solutions[i]));

        equ_solutions_free(solutions);
        equ_free(equation);
    }

    for (size_t i = 0u; i < sizeof(cubic_inputs) / sizeof(cubic_inputs[0]); ++i) {
        equation_t *equation = equ_from_string(cubic_inputs[i]);
        equation_solutions_t *solutions;

        ASSERT_NOT_NULL(equation);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "80/121"));

        equ_solutions_free(solutions);
        equ_free(equation);
    }

    {
        equation_t *equation = equ_from_string(quartic_input);
        equation_solutions_t *solutions;

        ASSERT_NOT_NULL(equation);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "2000/25333"));

        equ_solutions_free(solutions);
        equ_free(equation);
    }

    for (size_t i = 0u; i < sizeof(sparse_polynomial_inputs) / sizeof(sparse_polynomial_inputs[0]); ++i) {
        equation_t *equation = equ_from_string(sparse_polynomial_inputs[i]);
        equation_solutions_t *solutions;

        ASSERT_NOT_NULL(equation);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        if (i == 0u)
            ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "5000/12689"));
        else
            ASSERT_TRUE(test_equation_result_contains_long(solutions, 1L));

        equ_solutions_free(solutions);
        equ_free(equation);
    }

    {
        equation_t *equation = equ_from_string(lagrange_input);
        equation_solutions_t *solutions;
        string_t *TeX;

        ASSERT_NOT_NULL(equation);
        TeX = equ_to_text(equation, style_LATEX);
        ASSERT_NOT_NULL(TeX);
        ASSERT_TRUE(strstr(string_c_str(TeX), "\\sum_{n=1}^{10}") != NULL);
        ASSERT_TRUE(strstr(string_c_str(TeX), "n^{4}") != NULL);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "625/1611"));

        equ_solutions_free(solutions);
        string_free(TeX);
        equ_free(equation);
    }

    {
        equation_t *equation = equ_from_string(harmonic_input);
        equation_solutions_t *solutions;
        string_t *TeX;

        ASSERT_NOT_NULL(equation);
        TeX = equ_to_text(equation, style_LATEX);
        ASSERT_NOT_NULL(TeX);
        ASSERT_TRUE(strstr(string_c_str(TeX), "\\sum_{n=1}^{10}") != NULL);
        ASSERT_TRUE(strstr(string_c_str(TeX), "\\frac{x}{n}") != NULL);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "2520/7381"));

        equ_solutions_free(solutions);
        string_free(TeX);
        equ_free(equation);
    }

    {
        equation_t *equation = equ_from_string(geometric_input);
        equation_solutions_t *solutions;

        ASSERT_NOT_NULL(equation);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_long(solutions, 1L));

        equ_solutions_free(solutions);
        equ_free(equation);
    }

    for (size_t i = 0u; i < sizeof(quadratic_inputs) / sizeof(quadratic_inputs[0]); ++i) {
        equation_t *equation = equ_from_string(quadratic_inputs[i]);
        equation_solutions_t *solutions;

        ASSERT_NOT_NULL(equation);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "4/77"));

        equ_solutions_free(solutions);
        equ_free(equation);
    }

    {
        equation_t *equation = equ_from_string(large_input);
        equation_solutions_t *solutions;

        ASSERT_NOT_NULL(equation);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT((int)equ_solutions_count(solutions), 1);
        ASSERT_TRUE(test_equation_result_contains_number_text(solutions, "1/1000000000000000000375"));

        equ_solutions_free(solutions);
        equ_free(equation);
    }

    ASSERT_NULL(equ_from_string("x + 16x + 81x + 256x + ... + 10001x = 2000"));
    ASSERT_NULL(equ_from_string("x + 2x + 4x + ... + 67x = 1430"));
}

static void test_equation_numeric_solves_all_variable_bindings(void)
{
    equation_t *equation = equ_from_string("{ x^2 + y^2 - 5 = 0 | x = 1, y = 1 }");
    expr_t *x;
    expr_t *y;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    y = equ_binding(equation, "y");
    ASSERT_NOT_NULL(x);
    ASSERT_NOT_NULL(y);

    ASSERT_EQ_INT(equ_solve_numeric(equation, NULL, NULL, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 4);
    ASSERT_TRUE(test_equation_result_has_solution_for(result, x));
    ASSERT_TRUE(test_equation_result_has_solution_for(result, y));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "√(5 - y²)"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "√(5 - x²)"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_numeric_rejects_unresolved_parameter_residual(void)
{
    equation_t *equation = equ_from_string("{ a*x^2 + b*x + c = 0 | x = 0 }");
    expr_t *x;
    number_t x_value;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_numeric(equation, NULL, NULL, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "√(b² - 4ac)"));

    x_value = expr_eval(x);
    ASSERT_TRUE(test_number_equals_long(x_value, 0L));

    num_destroy(&x_value);
    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_to_text_round_trips_through_parser(void)
{
    equation_t *equation = equ_from_string("{ 2*x + 3 = 7 | x = 4 }");
    string_t *text;
    equation_t *roundtrip;
    expr_t *x;
    ASSERT_NEW_RESULT(result);
    number_t x_value;

    ASSERT_NOT_NULL(equation);

    text = equ_to_text(equation, style_EXPRESSION);
    ASSERT_NOT_NULL(text);
    roundtrip = equ_from_text(text);
    ASSERT_NOT_NULL(roundtrip);

    x = equ_binding(roundtrip, "x");
    ASSERT_NOT_NULL(x);
    x_value = expr_eval(x);
    ASSERT_TRUE(test_number_equals_long(x_value, 4L));
    num_destroy(&x_value);

    ASSERT_EQ_INT(equ_solve_for(roundtrip, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(roundtrip);
    string_free(text);
    equ_free(equation);
}

static void test_equation_function_style_preserves_both_sides(void)
{
    equation_t *equation = equ_from_string("{ x + y = a*z | x = 1, y = 2, z = 3; a = 4 }");
    string_t *text;
    string_t *formatted;

    ASSERT_NOT_NULL(equation);

    text = equ_to_text(equation, style_FUNCTION);
    ASSERT_NOT_NULL(text);
    ASSERT_TRUE(strstr(string_c_str(text), "equation equ(x, y, z, const a)") != NULL);
    ASSERT_TRUE(strstr(string_c_str(text), "return equation(x + y = a.z).") != NULL);
    ASSERT_TRUE(strstr(string_c_str(text), "return x + y - a.z.") == NULL);
    ASSERT_TRUE(strstr(string_c_str(text), "outputa(solve(equ(x, y, z, a))).") != NULL);
    ASSERT_TRUE(strstr(string_c_str(text), "constant[] solve") == NULL);
    ASSERT_TRUE(strstr(string_c_str(text), "print(") == NULL);
    ASSERT_TRUE(strstr(string_c_str(text), "equ_eval") == NULL);
    ASSERT_TRUE(strstr(string_c_str(text), "equ_values") == NULL);

    formatted = equ_sprintf_text("%nf", equation);
    ASSERT_NOT_NULL(formatted);
    ASSERT_TRUE(strcmp(string_c_str(text), string_c_str(formatted)) == 0);

    string_free(formatted);
    string_free(text);
    equ_free(equation);
}

static void test_equation_display_expansion_distributes_sum_products(void)
{
    equation_t *equation = equ_from_string("(x^9 - 10x^8 + 27x^7 + 10x^6 - 125x^5 + 130x^4 - "
                                           "27x^3 - 10x^2 + 124x - 120)(x + 10) = 0");
    expr_t *x;
    equation_t *expanded;
    string_t *unbound;
    string_t *function;

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);
    expanded = equ_display_expanded(equation, x);
    ASSERT_NOT_NULL(expanded);
    unbound = equ_to_text(expanded, style_UNBOUND);
    function = equ_to_text(expanded, style_FUNCTION);
    ASSERT_NOT_NULL(unbound);
    ASSERT_NOT_NULL(function);

    ASSERT_TRUE(strstr(string_c_str(unbound), "x¹⁰ - 73x⁸ + 280x⁷ - 25x⁶") != NULL);
    ASSERT_TRUE(strstr(string_c_str(unbound), "+ 24x² + 1120x - 1200 = 0") != NULL);
    ASSERT_TRUE(strstr(string_c_str(unbound), "(x + 10)") == NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "x^10") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "(x + 10).") == NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "return equation(") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "x^10 - 73.x^8 + 280.x^7 - 25.x^6") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "24.x^2") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "1120.x - 1200 = 0") != NULL);

    string_free(function);
    string_free(unbound);
    equ_free(expanded);
    equ_free(equation);
}

static void test_equation_display_preserves_symbolic_coefficients(void)
{
    const char *sources[] = {"pi^2*x/3 = 0", "(sqrt(2)/3)*(x+1) = 0", "log(2)*(x+1) = 0",
                             "{y*x = 0 | x=2, y=3}"};
    const char *symbols[] = {"π", "√", "lg", "y"};
    const style_t styles[] = {style_EXPRESSION, style_FUNCTION, style_LATEX};
    const char *pi_symbols[] = {"π", "@pi", "\\pi"};
    for (size_t i = 0; i < 4; ++i) {
        equation_t *equation = equ_from_string(sources[i]);
        ASSERT_NOT_NULL(equation);
        expr_t *x = equ_binding(equation, "x");
        ASSERT_NOT_NULL(x);
        number_t two = num_create_from_long(2);
        expr_set_val(x, two);
        equation_t *expanded = equ_display_expanded(equation, x);
        ASSERT_NOT_NULL(expanded);
        string_t *text = equ_to_text(expanded, style_UNBOUND);
        ASSERT_NOT_NULL(text);
        if (!strstr(string_c_str(text), symbols[i]))
            fmt_print("Symbolic coefficient lost in {:s}: {:s}\n", FMT(sources[i]), FMT(text));
        ASSERT_TRUE(strstr(string_c_str(text), symbols[i]) != NULL);
        string_free(text);
        if (!i) {
            for (size_t style = 0; style < 3; ++style) {
                text = equ_to_text(expanded, styles[style]);
                ASSERT_NOT_NULL(text);
                ASSERT_TRUE(strstr(string_c_str(text), pi_symbols[style]) != NULL);
                ASSERT_TRUE(strstr(string_c_str(text), "3.289868") == NULL);
                string_free(text);
            }
        }
        number_t original = expr_eval(equ_lhs(equation)), displayed = expr_eval(equ_lhs(expanded));
        number_t delta = num_sub(original, displayed), error = num_abs(delta);
        number_t tolerance = num_create_from_double(1e-12);
        ASSERT_TRUE(num_lt(error, tolerance));
        num_destroy(&tolerance);
        num_destroy(&error);
        num_destroy(&delta);
        num_destroy(&displayed);
        num_destroy(&original);
        num_destroy(&two);
        equ_free(expanded);
        equ_free(equation);
    }
}

static void test_equation_expands_conjugate_factors_and_solves_all_roots(void)
{
    equation_t *equation = equ_from_string("(x-(1+i))(x-(1-i))(x-(1+5i))(x-(1-5i))"
                                           "(x-1)(x+1)(x-2)(x+2)(x+5) = 0");
    equation_t *expanded;
    expr_t *x;
    string_t *unbound;
    string_t *function;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);
    expanded = equ_display_expanded(equation, x);
    ASSERT_NOT_NULL(expanded);
    unbound = equ_to_text(expanded, style_UNBOUND);
    function = equ_to_text(expanded, style_FUNCTION);
    ASSERT_NOT_NULL(unbound);
    ASSERT_NOT_NULL(function);

    ASSERT_TRUE(strcmp(string_c_str(unbound), "x⁹ + x⁸ + 7x⁷ + 99x⁶ - 284x⁵ - 256x⁴ + "
                                              "1188x³ - 884x² - 912x + 1040 = 0") == 0);
    ASSERT_TRUE(strstr(string_c_str(function), "x^9 + x^8 + 7.x^7 + 99.x^6") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "884.x^2") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "912.x") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "1040 = 0") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "`` x = ?\noutputa(solve(equ(x))).") != NULL);
    ASSERT_TRUE(strstr(string_c_str(function), "(x - (1 + i))") == NULL);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 9);
    ASSERT_TRUE(test_equation_result_contains_long(result, -5L));
    ASSERT_TRUE(test_equation_result_contains_long(result, -2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, -1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));
    ASSERT_TRUE(test_equation_nonreal_solutions_have_conjugates(result));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-28"));

    equ_solve_result_free(result);
    string_free(function);
    string_free(unbound);
    equ_free(expanded);
    equ_free(equation);
}

static void test_equation_detects_already_solved_form(void)
{
    expr_t *x = test_equation_named_var_d(0.0, "x");
    expr_t *two = test_equation_const_d(2.0);
    equation_t *equation = equ_new(x, two);
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    ASSERT_TRUE(equ_lhs(equation) == x);
    ASSERT_TRUE(equ_rhs(equation) == two);
    ASSERT_TRUE(equ_is_solved_for(equation, x));

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));

    equ_solve_result_free(result);
    equ_free(equation);
    expr_free(two);
    expr_free(x);
}

static void test_equation_rejects_rhs_containing_solve_variable(void)
{
    expr_t *x = test_equation_named_var_d(0.0, "x");
    expr_t *one = test_equation_const_d(1.0);
    expr_t *x_plus_one = expr_add(x, one);
    equation_t *equation = equ_new(x, x_plus_one);
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    ASSERT_FALSE(equ_is_solved_for(equation, x));
    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_FALSE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 0);

    equ_solve_result_free(result);
    equ_free(equation);
    expr_free(x_plus_one);
    expr_free(one);
    expr_free(x);
}

static void test_equation_solves_simple_affine_equation(void)
{
    equation_t *equation = equ_from_string("{ 2*x + 3 = 7 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_symbolic_affine_equation(void)
{
    equation_t *equation = equ_from_string("{ b*x + c = 0 | x = NAN; b = NAN, c = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(test_equation_rhs_text_contains(RESULT_SOLUTION(result, 0u), style_UNBOUND, "-c/b"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_affine_variable_from_rhs(void)
{
    equation_t *equation = equ_from_string("{ 7 = 2*x + 3 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_symbolic_quadratic_formula(void)
{
    equation_t *equation = equ_from_string("{ a*x^2 + b*x + c = 0 | x = NAN; a = NAN, b = NAN, c = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 1u), x));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(
        result, style_LATEX, "\\sqrt{b^{2} - 4\\mkern-2mu a\\mkern-2mu c}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(
        result, style_LATEX, "\\frac{\\sqrt{b^{2} - 4\\mkern-2mu a\\mkern-2mu c} - b}{2\\mkern-2mu a}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(
        result, style_LATEX, "\\frac{-\\sqrt{b^{2} - 4\\mkern-2mu a\\mkern-2mu c} - b}{2\\mkern-2mu a}"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_quadratic_two_roots(void)
{
    equation_t *equation = equ_from_string("{ x^2 = 4 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(test_equation_result_contains_long(result, -2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_quadratic_complex_roots(void)
{
    equation_t *equation = equ_from_string("{ x*x = -3 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 1u), x));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "i"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "-"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_renders_exact_complex_quadratic_roots_as_surds(void)
{
    equation_t *equation = equ_from_string("{ u^2 + 5*u + 21 = 0 | u = NAN }");
    expr_t *u;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    u = equ_binding(equation, "u");
    ASSERT_NOT_NULL(u);

    ASSERT_EQ_INT(equ_solve_for(equation, u, result), 0);
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt{59}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\frac{-5 + i\\,\\sqrt{59}}{2}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\frac{-5 - i\\,\\sqrt{59}}{2}"));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, u, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_atan_sum_as_branch_valid_surd(void)
{
    equation_t *equation = equ_from_string("atan(2x) + atan(x) = pi/4");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(test_equation_rhs_text_contains(RESULT_SOLUTION(result, 0u), style_LATEX, "\\sqrt{17}"));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-24"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_self_power_with_lambert_w(void)
{
    equation_t *equation = equ_from_string("{ x^x = -3 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "Wₙ(k, ln(-3) + 2iπn)"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "ln(-3) + 2iπn"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_repeated_exponential_power_polynomial(void)
{
    equation_t *equation = equ_from_string("2^m + 2^(2m) + 2^(3m) = 84");
    expr_bindings_t *bindings;
    expr_t *m;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    bindings = equ_bindings(equation);
    m = equ_binding(equation, "m");
    ASSERT_NOT_NULL(bindings);
    ASSERT_NOT_NULL(m);
    ASSERT_FALSE(expr_bindings_is_constant_at(bindings, 0u));

    ASSERT_EQ_INT(equ_solve_for(equation, m, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "2 + i"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt{59}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\pi"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "n"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_simplifies_real_repeated_power_roots(void)
{
    equation_t *equation = equ_from_string("3^(3u) - 4*3^(2u) + 3^u + 6 = 0");
    expr_t *u;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    u = equ_binding(equation, "u");
    ASSERT_NOT_NULL(u);

    ASSERT_EQ_INT(equ_solve_for(equation, u, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\frac{\\ln(2)}{\\ln(3)}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "2\\mkern-2mu n + 1"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt{-"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "0 + i"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_repeated_exp_polynomial(void)
{
    equation_t *equation = equ_from_string("e^(3u) - 4*e^(2u) + e^u + 6 = 0");
    expr_t *u;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    u = equ_binding(equation, "u");
    ASSERT_NOT_NULL(u);

    ASSERT_EQ_INT(equ_solve_for(equation, u, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\ln(2)"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\ln(3)"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "2\\mkern-2mu n + 1"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt{-"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_simplifies_negative_real_quartic_power_root(void)
{
    equation_t *equation = equ_from_string("5^(4u) - 8*5^(3u) + 17*5^(2u) + 2*5^u = 24");
    expr_t *u;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    u = equ_binding(equation, "u");
    ASSERT_NOT_NULL(u);

    ASSERT_EQ_INT(equ_solve_for(equation, u, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 4);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(
        result, style_LATEX,
        "i\\mkern-2mu \\frac{\\pi\\mkern-2mu \\left(2\\mkern-2mu n + 1\\right)}{\\ln(5)}"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\ln(-1)"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "ln(-1)"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_normalises_shifted_repeated_power_exponents(void)
{
    equation_t *equation = equ_from_string("5^(4u) - 5^(3u+1) - 2*5^(2u+1) + 16*5^(u+1) = 96");
    expr_t *u;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    u = equ_binding(equation, "u");
    ASSERT_NOT_NULL(u);

    ASSERT_EQ_INT(equ_solve_for(equation, u, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 4);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\frac{\\ln(2)}{\\ln(5)}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\frac{\\ln(3)}{\\ln(5)}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\frac{\\ln(4)}{\\ln(5)}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(
        result, style_LATEX,
        "i\\,\\frac{\\pi\\mkern-2mu \\left(2\\mkern-2mu n + 1\\right)}{\\ln(5)}"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\ln(-4)"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_avoids_existing_branch_parameter_name(void)
{
    equation_t *equation = equ_from_string("{ 5^(2u) - 10*5^u + 25 = 0 | u = NAN; n = 7 }");
    expr_t *u;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    u = equ_binding(equation, "u");
    ASSERT_NOT_NULL(u);

    ASSERT_EQ_INT(equ_solve_for(equation, u, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "2πm"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "2πn"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_quadratic_zero_product(void)
{
    equation_t *equation = equ_from_string("{ (x - 2)*(x + 3) = 0 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(test_equation_result_contains_long(result, -3L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_symbolic_zero_product_factors(void)
{
    equation_t *equation = equ_from_string("{ (x-a)(x-b)(x-c) = 0 | x = NAN; a = NAN, b = NAN, c = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "a"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "b"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "c"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_quadratic_double_root_once(void)
{
    equation_t *equation = equ_from_string("{ x^2 - 4*x + 4 = 0 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_cubic_three_real_roots(void)
{
    equation_t *equation = equ_from_string("{ x^3 - 6*x^2 + 11*x - 6 = 0 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 3L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_cubic_complex_pair(void)
{
    equation_t *equation = equ_from_string("{ x^3 - 1 = 0 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_cubic_preserves_certified_surds(void)
{
    const struct {
        const char *source;
        bool surds;
    } cases[] = {
        {"x^3+x=30", true},
        {"-2x^3-2x=-60", true},
        {"x^3/7+x/7=30/7", true},
        {"2x^3+x^2+3x-2=0", true},
        {"x^3-3x^2-2x+6=0", true},
        {"x^3+x=3000000000000000000001/100000000000000000000", true},
        {"x^3+3x^2+4x+6=0", true},
        {"-2x^3-6x^2-8x-12=0", true},
        {"x^3-3x+1=0", true},
        {"x^3-2=0", true},
        {"x^3+2=0", true},
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        equation_t *equation = equ_from_string(cases[i].source);
        ASSERT_NOT_NULL(equation);
        equation_solutions_t *result = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(result);
        ASSERT_EQ_INT((int)equ_solutions_count(result), 3);
        ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, equ_binding(equation, "x"), result, "1e-35"));
        ASSERT_EQ_INT(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt{"), cases[i].surds);
        if (i < 3u) {
            ASSERT_TRUE(test_equation_result_has_rhs_string(result, "3"));
            ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(-3 + i·√(31))/2"));
            ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(-3 - i·√(31))/2"));
        }
        equ_solutions_free(result);
        equ_free(equation);
    }
}

static bool test_relation_fraction_sum(const expr_t *expression)
{
    const expr_t *left = NULL, *right = NULL, *numerator = NULL, *denominator = NULL;
    bool subtract = false;
    return expr_match_add_sub_expr(expression, &left, &right, &subtract) &&
           expr_match_div_expr(left, &numerator, &denominator) &&
           expr_match_div_expr(right, &numerator, &denominator);
}

static void rational_relation_row(const void *data)
{
    const test_database_case_t *row = data;
    equation_t *source = equ_from_text(row->input), *expected = equ_from_text(row->expected);
    string_t *before = source ? equ_to_text(source, style_UNBOUND) : NULL;
    equation_t *reduced = source ? equ_simplify_with_context(source, NULL) : NULL;
    string_t *after = source ? equ_to_text(source, style_UNBOUND) : NULL;
    string_t *plain = reduced ? equ_to_text(reduced, style_UNBOUND) : NULL;
    bool ok = expected && reduced && before && after && plain && !strcmp(string_c_str(before), string_c_str(after));
    const expr_t *actual_sides[] = {equ_lhs(reduced), equ_rhs(reduced)};
    const expr_t *expected_sides[] = {equ_lhs(expected), equ_rhs(expected)};
    for (size_t side = 0u; ok && side < 2u; ++side) {
        expr_t *linked = expr_clone_linked_symbols(expected_sides[side], actual_sides[side]);
        expr_t *raw_difference = expr_sub(actual_sides[side], linked);
        expr_t *difference = expr_simplify(raw_difference);
        number_t value = difference ? expr_eval(difference) : num_clone(NUM_NAN);
        ok = num_is_zero(value);
        if (test_relation_fraction_sum(expected_sides[side]))
            ok = ok && test_relation_fraction_sum(actual_sides[side]);
        num_destroy(&value);
        expr_free(difference);
        expr_free(raw_difference);
        expr_free(linked);
    }
    fmt_print("{:s} -> {:s}\n", FMT(row->input), FMT(plain));
    string_free(plain);
    string_free(after);
    string_free(before);
    equ_free(reduced);
    equ_free(expected);
    equ_free(source);
    ASSERT_TRUE(ok);
}

static void test_equation_rational_relations(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.rational_relations", NULL, rational_relation_row);
}

static void algebraic_cubic_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    json_t *expected = json_from_text(row->expected);
    equation_t *problem = equ_from_text(row->input);
    equation_solutions_t *solutions = problem ? equ_derive_solutions(problem) : NULL;
    string_t *count_key = string_new_with("count"), *real_key = string_new_with("real");
    string_t *roots_key = string_new_with("roots"), *compact_key = string_new_with("compact_limit");
    number_t count = NUM_NAN, real_count = NUM_NAN;
    bool ok = expected && json_number_value(json_object_get(expected, count_key), &count) &&
              json_number_value(json_object_get(expected, real_key), &real_count) &&
              solutions && equ_solutions_count(solutions) == (size_t)num_to_double(count);
    size_t real = 0;
    string_t *tolerance_text = string_sprintf("1e-%zu", row->precision / 2u);
    number_t tolerance = num_create_from_text(tolerance_text);
    for (size_t i = 0; ok && i < equ_solutions_count(solutions); ++i) {
        const expr_t *rhs = equ_rhs(equ_solutions_at(solutions, i));
        number_t value = expr_eval(rhs);
        ok = num_is_finite(value);
        real += num_is_real(value);
        num_destroy(&value);
    }
    string_t *numeric_key = string_new_with("numerical_fallback");
    bool numerical_fallback = false;
    (void)json_bool_value(json_object_get(expected, numeric_key), &numerical_fallback);
    string_free(numeric_key);
    ok = ok && real == (size_t)num_to_double(real_count) &&
         test_equation_all_solutions_satisfy(problem, equ_binding(problem, "x"), solutions,
                                             string_c_str(tolerance_text)) &&
         (numerical_fallback || test_equation_result_has_rhs_text_containing(solutions, style_LATEX, "\\sqrt{"));
    if (!ok) printf("%s: algebraic root validation failed\n", string_c_str(row->name));
    const json_t *roots = json_object_get(expected, roots_key);
    string_t *trig_key = string_new_with("trigonometric");
    bool trig = false;
    if (json_bool_value(json_object_get(expected, trig_key), &trig)) {
        bool has_cos = test_equation_result_has_rhs_text_containing(solutions, style_LATEX, "\\cos");
        bool has_cube = test_equation_result_has_rhs_text_containing(solutions, style_LATEX, "\\sqrt[3]");
        ok = ok && has_cos == trig && (!trig || !has_cube);
        if (!ok) printf("%s: trigonometric=%d cosine=%d cube=%d\n", string_c_str(row->name), trig, has_cos, has_cube);
    }
    string_free(trig_key);
    string_t *centre_key = string_new_with("centre");
    const string_t *centre_source = json_string_value(json_object_get(expected, centre_key));
    expr_t *centre = centre_source ? expr_from_text(centre_source, NULL) : NULL;
    char *centre_plain = centre ? expr_to_string(centre, style_UNBOUND) : NULL;
    char *centre_TeX = centre ? expr_to_TeX_body(centre) : NULL;
    for (size_t i = 0u; ok && centre_source && i < equ_solutions_count(solutions); ++i) {
        const expr_t *rhs = equ_rhs(equ_solutions_at(solutions, i));
        char *plain = expr_to_string(rhs, style_UNBOUND), *TeX = expr_to_TeX_body(rhs);
        ok = centre_plain && centre_TeX && plain && TeX && !strncmp(plain, centre_plain, strlen(centre_plain)) &&
             !strncmp(TeX, centre_TeX, strlen(centre_TeX));
        if (!ok) printf("%s: shared centre is not leading: %s\n", string_c_str(row->name), plain ? plain : "NULL");
        free(TeX);
        free(plain);
    }
    free(centre_TeX);
    free(centre_plain);
    expr_free(centre);
    string_free(centre_key);
    /* At most three independently specified roots; match each once rather than accepting repeated branches. */
    unsigned matched = 0;
    size_t order[3] = {0};
    for (size_t i = 0; ok && i < json_array_size(roots); ++i) {
        const string_t *text = json_string_value(json_array_get(roots, i));
        expr_t *reference = text ? expr_from_text(text, NULL) : NULL;
        number_t wanted = reference ? expr_eval(reference) : num_clone(NUM_NAN);
        bool found = false;
        for (size_t j = 0; !found && j < equ_solutions_count(solutions); ++j) {
            number_t actual = expr_eval(equ_rhs(equ_solutions_at(solutions, j)));
            number_t error = num_sub(actual, wanted), magnitude = num_abs(error);
            found = !(matched & (1u << j)) && num_is_finite(magnitude) && num_le(magnitude, tolerance);
            if (found) {
                matched |= 1u << j;
                order[i] = j;
            }
            num_destroy(&magnitude);
            num_destroy(&error);
            num_destroy(&actual);
        }
        ok = found;
        if (!found) printf("%s: independent root %zu not matched\n", string_c_str(row->name), i);
        num_destroy(&wanted);
        expr_free(reference);
    }
    number_t compact_limit = NUM_NAN;
    if (ok && json_number_value(json_object_get(expected, compact_key), &compact_limit)) {
        /* The independently specified root order models the Lab's numerical sort before native pairing. */
        string_t *compact = equ_solutions_compact_text(solutions, order, style_LATEX);
        if (!compact) {
            compact = string_new();
            for (size_t i = 0u; compact && i < equ_solutions_count(solutions); ++i) {
                char *text = expr_to_TeX_body(equ_rhs(equ_solutions_at(solutions, order[i])));
                if (!text || string_append_cstr(compact, text) < 0) {
                    string_free(compact);
                    compact = NULL;
                }
                free(text);
            }
        }
        ok = compact && string_length(compact) <= (size_t)num_to_double(compact_limit);
        if (!ok) printf("%s: compact layout failed\n", string_c_str(row->name));
        string_free(compact);
        if (trig && json_array_size(roots) == 3u) {
            string_t *pair = equ_solution_pair_rhs_text(equ_solutions_at(solutions, order[0]),
                                                       equ_solutions_at(solutions, order[1]), style_LATEX);
            ok = ok && pair && strstr(string_c_str(pair), "\\pm") && !strstr(string_c_str(pair), "\\pm -");
            if (!ok) printf("%s: paired layout failed\n", string_c_str(row->name));
            string_free(pair);
        }
    }
    num_destroy(&compact_limit);
    if (!ok) {
        string_t *text = solutions ? equ_solutions_compact_text(solutions, NULL, style_UNBOUND) : NULL;
        printf("%s: %s; real roots %zu\n", string_c_str(row->name), text ? string_c_str(text) : "no solutions", real);
        string_free(text);
    }
    num_destroy(&tolerance);
    num_destroy(&real_count);
    num_destroy(&count);
    string_free(tolerance_text);
    string_free(compact_key);
    string_free(roots_key);
    string_free(real_key);
    string_free(count_key);
    equ_solutions_free(solutions);
    equ_free(problem);
    json_free(expected);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "authored radical coefficients retain exact, distinct branches satisfying the original cubic");
}

static void test_equation_algebraic_cubics(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.algebraic_cubics", NULL, algebraic_cubic_row);
}

static void test_equation_cubic_opaque_coefficients(void)
{
    number_t supplied = num_create_from_string("1.25");
    expr_t *x = expr_new_named_var(NUM_NAN, "x"), *coefficient = expr_new_const(supplied);
    number_t exponent = num_create_from_long(3);
    expr_t *cube = expr_pow(x, &exponent), *linear = expr_mul(coefficient, x);
    expr_t *left = expr_add(cube, linear), *right = expr_new_const(NUM_NEG_ONE);
    equation_t *problem = equ_new_with_inferred_bindings(left, right);
    equation_solutions_t *solutions = problem ? equ_derive_solutions(problem) : NULL;
    number_t retained = expr_eval(coefficient);
    bool ok = !num_is_exact(supplied) && solutions && equ_solutions_count(solutions) == 3 && num_eq(supplied, retained) &&
              !test_equation_result_has_rhs_text_containing(solutions, style_LATEX, "\\sqrt") &&
              test_equation_all_solutions_satisfy(problem, equ_binding(problem, "x"), solutions, "1e-20");
    if (!ok) {
        string_t *text = solutions ? equ_solutions_compact_text(solutions, NULL, style_UNBOUND) : NULL;
        printf("Opaque coefficient exact=%d retained=%d count=%zu radical=%d residual=%d; %s\n",
               num_is_exact(supplied), num_eq(supplied, retained), equ_solutions_count(solutions),
               test_equation_result_has_rhs_text_containing(solutions, style_LATEX, "\\sqrt"),
               test_equation_all_solutions_satisfy(problem, equ_binding(problem, "x"), solutions, "1e-20"),
               text ? string_c_str(text) : "no solutions");
        string_free(text);
    }
    num_destroy(&retained);
    num_destroy(&exponent);
    num_destroy(&supplied);
    equ_solutions_free(solutions);
    equ_free(problem);
    expr_free(right);
    expr_free(left);
    expr_free(linear);
    expr_free(cube);
    expr_free(coefficient);
    expr_free(x);
    TEST_ASSERT_TRUE(ok, "an opaque floating coefficient keeps numerical roots without an invented exact surd");
}

static void test_equation_solves_cubic_repeated_root_once(void)
{
    equation_t *equation = equ_from_string("{ x^3 - 3*x + 2 = 0 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(test_equation_result_contains_long(result, -2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_cubic_with_numeric_parameter_bindings(void)
{
    equation_t *equation = equ_from_string("{ a*x^3 + b*x^2 + c*x + d = 0 | x = NAN; "
                                           "a = 1, b = -6, c = 11, d = -6 }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 3L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_symbolic_cubic_cardano(void)
{
    equation_t *equation = equ_from_string("{ a*x^3 + b*x^2 + c*x + d = 0 | x = NAN; "
                                           "a = NAN, b = NAN, c = NAN, d = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 3);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), x));
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 1u), x));
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 2u), x));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt[3]{"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt{"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(
        result, style_LATEX, "3\\mkern-2mu a\\mkern-2mu c - b^{2}"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(
        result, style_LATEX, "27\\mkern-2mu a\\mkern-2mu d - 9\\mkern-2mu b\\mkern-2mu c"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_expanded_quartic_four_real_roots(void)
{
    equation_t *equation = equ_from_string("x^4 - 5*x^2 + 4 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 4);
    ASSERT_TRUE(test_equation_result_contains_long(result, -2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, -1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_surd_conjugate_cancellation(void)
{
    const size_t precisions[] = {40u, 86u, 164u};
    const struct {
        const char *source;
        size_t count;
        bool real;
    } cases[] = {
        {"x^4-x^3-26x^2+4x+8=0", 4u, true},
        {"x^4-5x^2+x+1=0", 4u, true},
        {"x^3-3x+1=0", 3u, true},
        {"x^4+x^3+x^2+x+1=0", 4u, false},
    };
    size_t saved_bits = num_get_default_prec_bits();
    bool ok = true;

    for (size_t p = 0u; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        num_set_default_prec_digits(precisions[p]);
        for (size_t c = 0u; c < sizeof(cases) / sizeof(*cases); ++c) {
            equation_t *equation = equ_from_string(cases[c].source);
            equation_solutions_t *solutions = equation ? equ_derive_solutions(equation) : NULL;
            ok = ok && solutions && equ_solutions_count(solutions) == cases[c].count;
            for (size_t i = 0u; solutions && i < equ_solutions_count(solutions); ++i) {
                number_t value = expr_eval(equ_rhs(equ_solutions_at(solutions, i)));
                ok = num_is_finite(value) && num_is_real(value) == cases[c].real && ok;
                num_destroy(&value);
            }
            if (solutions)
                ok = test_equation_all_solutions_satisfy(equation, equ_binding(equation, "x"),
                                                        solutions, "1e-30") && ok;
            equ_solutions_free(solutions);
            equ_free(equation);
        }
    }
    num_set_default_prec_bits(saved_bits);
    ASSERT_TRUE(ok);
}

static void test_equation_solves_expanded_quartic_complex_roots(void)
{
    equation_t *equation = equ_from_string("x^4 + 5*x^2 + 4 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 4);
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "i"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-i"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "2i"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-2i"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_deduplicates_repeated_quartic_root(void)
{
    equation_t *equation = equ_from_string("x^4 - 4*x^3 + 6*x^2 - 4*x + 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_deduplicates_repeated_irrational_quartic_roots(void)
{
    size_t saved_digits = num_get_default_prec_digits();
    equation_t *equation;
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    num_set_default_prec_digits(40u);
    equation = equ_from_string("x^4 - 4*x^2 + 4 = 0");

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-30"));

    equ_solve_result_free(result);
    equ_free(equation);
    num_set_default_prec_digits(saved_digits);
}

static void test_equation_quartic_roots_satisfy_original_polynomial(void)
{
    equation_t *equation = equ_from_string("x^4 + x + 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 4);
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_quartic_preserves_certified_surds(void)
{
    const struct {
        const char *source;
        size_t count;
        bool surds;
    } cases[] = {
        {"x^4+x^3+3x^2+4x+6=0", 4u, true},
        {"2x^4+2x^3+6x^2+8x+12=0", 4u, true},
        {"x^4-x^3/3+13x^2/3+6=0", 4u, true},
        {"x^4+2x^3+3x^2+2x+1=0", 2u, true},
        {"x^4+2000001x^3/1000000+3000001x^2/1000000+2000001x/1000000+1=0", 4u, true},
        {"x^4+x^3+3x^2+4x+600000000000000000001/100000000000000000000=0", 4u, true},
        {"x^4+x+1=0", 4u, true},
        {"6x^4+x^3+3x^2+4x+6=0", 4u, true},
        {"-12x^4-2x^3-6x^2-8x-12=0", 4u, true},
        {"x^4+x^3/6+x^2/2+2x/3+1=0", 4u, true},
        {"x^4-5x^2+x+1=0", 4u, true},
        {"x^4+x-1=0", 4u, true},
        {"x^4-3x^2+x-3/4=0", 4u, true},
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        equation_t *equation = equ_from_string(cases[i].source);
        ASSERT_NOT_NULL(equation);
        equation_solutions_t *result = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(result);
        ASSERT_EQ_INT((int)equ_solutions_count(result), (int)cases[i].count);
        ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, equ_binding(equation, "x"), result, "1e-35"));
        ASSERT_EQ_INT(test_equation_result_has_rhs_text_containing(result, style_LATEX, "\\sqrt{"), cases[i].surds);
        if (i < 2u) {
            ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-1 + i"));
            ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-1 - i"));
            ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(1 + i·√(11))/2"));
            ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(1 - i·√(11))/2"));
        }
        equ_solutions_free(result);
        equ_free(equation);
    }
}

static void test_equation_solves_expanded_quintic_five_real_roots(void)
{
    equation_t *equation = equ_from_string("x^5 - 5*x^3 + 4*x = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 5);
    ASSERT_TRUE(test_equation_result_contains_long(result, -2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, -1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 0L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_quintic_complex_roots(void)
{
    equation_t *equation = equ_from_string("x^5 - 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 5);
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_deduplicates_repeated_quintic_root(void)
{
    equation_t *equation = equ_from_string("x^5 - 5*x^4 + 10*x^3 - 10*x^2 + 5*x - 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_quintic_roots_satisfy_original_polynomial(void)
{
    equation_t *equation = equ_from_string("x^5 + x + 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 5);
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_sextic_six_real_roots(void)
{
    equation_t *equation = equ_from_string("x^6 - 14*x^4 + 49*x^2 - 36 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 6);
    ASSERT_TRUE(test_equation_result_contains_long(result, -3L));
    ASSERT_TRUE(test_equation_result_contains_long(result, -2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, -1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 2L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 3L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_degree_twelve_complex_roots(void)
{
    equation_t *equation = equ_from_string("x^12 - 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 12);
    ASSERT_TRUE(test_equation_result_contains_long(result, -1L));
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "i"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-i"));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_solves_geometric_sum_with_exact_roots(void)
{
    equation_t *equation = equ_from_string("x^7 + x^6 + x^5 + x^4 + x^3 + x^2 + x + 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 7);
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-1"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "i"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-i"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(-1 + i)·√(2)/2"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(-1 - i)·√(2)/2"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(1 + i)·√(2)/2"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "(1 - i)·√(2)/2"));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_geometric_sum_uses_degree_and_scale_rule(void)
{
    equation_t *equation = equ_from_string("3*x^4 + 3*x^3 + 3*x^2 + 3*x + 3 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 4);
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_general_polynomial_roots_satisfy_original(void)
{
    equation_t *equation = equ_from_string("x^6 + x + 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 6);
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_real_polynomial_returns_exact_conjugate_pairs(void)
{
    equation_t *equation = equ_from_string("x^6 - 3*x^5 + 2*x^2 + x + 5 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 6);
    ASSERT_TRUE(test_equation_nonreal_solutions_have_conjugates(result));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, x, result, "1e-40"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_deduplicates_repeated_high_degree_root(void)
{
    equation_t *equation = equ_from_string("x^6 - 6*x^5 + 15*x^4 - 20*x^3 + 15*x^2 - 6*x + 1 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_result_contains_long(result, 1L));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_collects_high_degree_composite_power(void)
{
    equation_t *equation = equ_from_string("(x^2 + 1)^4 = 0");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 2);
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "i"));
    ASSERT_TRUE(test_equation_result_has_rhs_string(result, "-i"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_derives_kepler_solution_from_bindings(void)
{
    equation_t *equation = equ_from_string("{ M = E - e*sin(E) | E = 1.5; M = 1.5, e = 0.0167 }");
    expr_t *residual;
    expr_t *E;
    expr_t *M;
    expr_t *e;
    ASSERT_NEW_RESULT(result);
    number_t E_value;
    number_t residual_value;
    number_t residual_mag;
    number_t tolerance;

    ASSERT_NOT_NULL(equation);
    E = equ_binding(equation, "E");
    M = equ_binding(equation, "M");
    e = equ_binding(equation, "e");
    ASSERT_NOT_NULL(E);
    ASSERT_NOT_NULL(M);
    ASSERT_NOT_NULL(e);

    ASSERT_EQ_INT(equ_solve_for(equation, E, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(equ_is_solved_for(RESULT_SOLUTION(result, 0u), E));

    E_value = expr_eval(E);
    residual = equ_residual(equation);
    ASSERT_NOT_NULL(residual);
    residual_value = expr_eval(residual);
    residual_mag = num_abs(residual_value);
    tolerance = num_create_from_string("1e-24");

    ASSERT_TRUE(num_lt(residual_mag, tolerance));
    ASSERT_FALSE(num_is_nan(E_value));
    ASSERT_TRUE(test_equation_rhs_text_contains(RESULT_SOLUTION(result, 0u), style_UNBOUND, "1.516"));

    num_destroy(&tolerance);
    num_destroy(&residual_mag);
    num_destroy(&residual_value);
    num_destroy(&E_value);
    expr_free(residual);
    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_inverts_log(void)
{
    equation_t *equation = equ_from_string("{ ln(x) = 3 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_rhs_string_equals(RESULT_SOLUTION(result, 0u), "exp(3)"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_inverts_exp(void)
{
    equation_t *equation = equ_from_string("{ exp(x) = 5 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_EQ_INT((int)RESULT_COUNT(result), 1);
    ASSERT_TRUE(test_equation_rhs_string_equals(RESULT_SOLUTION(result, 0u), "ln(5)"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_solves_sin_family(void)
{
    equation_t *equation = equ_from_string("{ sin(x) = 1 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "π/2"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "4n + 1"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_reduces_exp_sin_to_periodic_family(void)
{
    equation_t *equation = equ_from_string("{ exp(sin(x)) = e | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "π/2"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "4n + 1"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_keeps_periodic_sin_family_symbolic(void)
{
    const char *residuals[] = {"cos(z)-sin(pi-x*y)=0", "0=cos(z)-sin(pi-x*y)",
                              "sin(pi-x*y)-cos(z)=0"};
    for (size_t i = 0; i < sizeof(residuals) / sizeof(*residuals); ++i) {
        equation_t *problem = equ_from_string(residuals[i]);
        equation_solutions_t *family = equ_derive_solutions(problem);
        ASSERT_NOT_NULL(family);
        ASSERT_TRUE(equ_solutions_count(family) >= 2);
        ASSERT_TRUE(test_equation_result_has_solution_for(family, equ_binding(problem, "z")));
        ASSERT_TRUE(test_equation_result_has_rhs_text_containing(family, style_UNBOUND, "acos"));
        for (size_t row = 0u; row + 1u < equ_solutions_count(family); row += 2u) {
            string_t *paired = equ_solution_pair_rhs_text(equ_solutions_at(family, row),
                                                          equ_solutions_at(family, row + 1u), style_UNBOUND);
            ASSERT_TRUE(paired && string_find(paired, "±") >= 0);
            ASSERT_TRUE(string_find(paired, "2n + 1") < 0);
            string_t *TeX = equ_solution_pair_rhs_text(equ_solutions_at(family, row),
                                                       equ_solutions_at(family, row + 1u), style_LATEX);
            ASSERT_TRUE(TeX && string_find(TeX, "\\pm") >= 0);
            ASSERT_TRUE(string_find(TeX, "$") < 0 && string_find(TeX, "\\[") < 0);
            string_free(TeX);
            string_free(paired);
        }
        const char *names[] = {"x", "y", "z"};
        for (unsigned j = 0; j < 3; ++j) {
            number_t value = expr_get_val(equ_binding(problem, names[j]));
            ASSERT_TRUE(num_is_nan(value));
            num_destroy(&value);
        }
        equ_solutions_free(family);
        equ_free(problem);
    }
    equation_t *implicit = equ_from_string("sin(x*y)+x+y=0");
    equation_solutions_t *unsolved = equ_derive_solutions(implicit);
    ASSERT_NOT_NULL(unsolved);
    ASSERT_EQ_INT((int)equ_solutions_count(unsolved), 0);
    ASSERT_TRUE(!equ_solutions_proven_empty(unsolved));
    equ_solutions_free(unsolved);
    equ_free(implicit);
    equation_t *equation = equ_from_string("{ sin(x) = sqrt(0.2) | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "2π"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "asin"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "π·(2n + 1) - asin"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_simplifies_schoolbook_periodic_sin_families(void)
{
    equation_t *equation = equ_from_string("{ sin(x) = 1/sqrt(2) | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing_either(result, style_UNBOUND, "π/4", "¼π"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "π"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "asin"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_simplifies_schoolbook_periodic_cos_families(void)
{
    equation_t *equation = equ_from_string("{ cos(x) = 1/2 | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing_either(result, style_UNBOUND, "π/3", "⅓π"));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "π"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "acos"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_simplifies_schoolbook_periodic_tan_families(void)
{
    equation_t *equation = equ_from_string("{ tan(x) = 1/sqrt(3) | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing_either(result, style_UNBOUND, "π/6", "⅙π"));
    ASSERT_FALSE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "atan"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_future_keeps_tan_sqrt_three_family_symbolic(void)
{
    equation_t *equation = equ_from_string("{ tan(x) = sqrt(3) | x = NAN }");
    expr_t *x;
    ASSERT_NEW_RESULT(result);

    ASSERT_NOT_NULL(equation);
    x = equ_binding(equation, "x");
    ASSERT_NOT_NULL(x);

    ASSERT_EQ_INT(equ_solve_for(equation, x, result), 0);
    ASSERT_TRUE(RESULT_IS_SOLVED(result));
    ASSERT_TRUE(test_equation_result_has_rhs_text_containing(result, style_UNBOUND, "1/3·π·(3n + 1)"));

    equ_solve_result_free(result);
    equ_free(equation);
}

static void test_equation_zeta_nontrivial_search(void)
{
    size_t previous_digits = num_get_default_prec_digits();
    equation_t *equation;
    equation_solutions_t *solutions;
    expr_t *s;
    number_t binding_value;
    size_t positive_count = 0u;
    static const double heights[] = {
        14.134725141734694, 21.022039638771555, 25.010857580145689, 30.424876125859513,
        32.935061587739190, 37.586178158825671, 40.918719012147495, 43.327073280914999,
        48.005150881167159, 49.773832477672302, 52.970321477714461, 56.446247697063395,
        59.347044002602353, 60.831778524609810, 65.112544048081607, 67.079810529494174,
        69.546401711173979, 72.067157674481908, 75.704690699083933, 77.144840068874805
    };
    bool found[sizeof(heights) / sizeof(heights[0])] = {false};

    num_set_default_prec_digits(78u);
    equation = equ_from_string("0=zeta(s)");
    ASSERT_NOT_NULL(equation);
    s = equ_binding(equation, "s");
    ASSERT_NOT_NULL(s);
    ASSERT_NULL(equ_interpretation_note(equation));
    solutions = equ_derive_solutions(equation);
    ASSERT_NOT_NULL(solutions);
    ASSERT_EQ_INT(equ_solutions_count(solutions), 40);
    ASSERT_NOT_NULL(equ_solutions_search_note(solutions));
    ASSERT_NOT_NULL(equ_solutions_family_note(solutions));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, s, solutions, "1e-70"));
    ASSERT_TRUE(test_equation_nonreal_solutions_have_conjugates(solutions));
    ASSERT_FALSE(test_equation_result_contains_long(solutions, -2L));
    binding_value = expr_eval(s);
    ASSERT_TRUE(num_is_nan(binding_value));
    num_destroy(&binding_value);
    for (size_t i = 0u; i < equ_solutions_count(solutions); ++i) {
        number_t root = expr_eval(equ_rhs(equ_solutions_at(solutions, i)));
        number_t real = num_real_part(root);
        number_t imaginary = num_imag_part(root);
        double height = num_to_double(imaginary);

        ASSERT_TRUE(num_gt(real, NUM_ZERO) && num_lt(real, NUM_ONE));
        ASSERT_TRUE(height >= -80.0 && height <= 80.0);
        if (height > 0.0) {
            positive_count++;
            for (size_t j = 0u; j < sizeof(heights) / sizeof(heights[0]); ++j)
                if (height > heights[j] - 1e-12 && height < heights[j] + 1e-12)
                    found[j] = true;
        }
        num_destroy(&imaginary);
        num_destroy(&real);
        num_destroy(&root);
    }
    ASSERT_EQ_INT(positive_count, 20);
    for (size_t j = 0u; j < sizeof(found) / sizeof(found[0]); ++j)
        ASSERT_TRUE(found[j]);
    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_digits(previous_digits);
}

typedef struct _test_equation_zeta_search_t {
    equation_t *equation;
    equation_solutions_t *solutions;
    computation_t *control;
    size_t seed_count;
    bool cancel;
    bool window;
    bool trivial;
} test_equation_zeta_search_t;

static void test_equation_zeta_progress(const computation_progress_t *progress, void *argument)
{
    test_equation_zeta_search_t *search = argument;

    const char *stage = search->trivial ? "equation.zeta_trivial_window" :
                        search->window ? "equation.zeta_window_seed" : "equation.zeta_seed";
    if (strcmp(progress->stage, stage) != 0)
        return;
    search->seed_count++;
    if (search->cancel && search->seed_count == 2u)
        computation_cancel(search->control);
}

static bool test_equation_zeta_solve(void *argument)
{
    test_equation_zeta_search_t *search = argument;

    if (search->window) {
        number_t lower = num_create_from_long(search->trivial ? -10 : 80);
        number_t upper = num_create_from_long(search->trivial ? -1 : 100);
        search->solutions = search->trivial
            ? equ_search_zeta_trivial_zeros(search->equation, lower, upper, 64, NULL)
            : equ_search_zeta_zeros(search->equation, lower, upper, 64, NULL);
        num_destroy(&lower);
        num_destroy(&upper);
    } else {
        search->solutions = equ_derive_solutions(search->equation);
    }
    return search->solutions != NULL;
}

static void test_equation_zeta_high_precision_starts(void)
{
    static const size_t precisions[] = {156u, 312u};
    static const char *const sources[] = {"3*zeta(s)+2=2", "0=zeta(s)"};
    size_t saved_bits = num_get_default_prec_bits();

    for (size_t i = 0u; i < sizeof precisions / sizeof *precisions; ++i) {
        num_set_default_prec_digits(precisions[i]);
        size_t working_bits = num_get_default_prec_bits();
        test_equation_zeta_search_t search = {.equation = equ_from_string(sources[i])};
        computation_options_t options = {.progress = test_equation_zeta_progress, .argument = &search};

        search.control = computation_new(&options);
        ASSERT_NOT_NULL(search.equation);
        ASSERT_NOT_NULL(search.control);
        ASSERT_TRUE(computation_run(search.control, test_equation_zeta_solve, &search));
        ASSERT_EQ_INT(equ_solutions_count(search.solutions), 40);
        /* Twenty distinct conjugate pairs must come from twenty starts, without scanning the fallback grid. */
        ASSERT_EQ_INT(search.seed_count, 20);
        ASSERT_TRUE(test_equation_all_solutions_satisfy(search.equation, equ_binding(search.equation, "s"),
                                                       search.solutions, i == 0u ? "1e-156" : "1e-312"));
        ASSERT_TRUE(test_equation_nonreal_solutions_have_conjugates(search.solutions));
        number_t binding = expr_eval(equ_binding(search.equation, "s"));

        ASSERT_TRUE(num_is_nan(binding));
        ASSERT_EQ_INT(num_get_default_prec_bits(), working_bits);
        num_destroy(&binding);
        equ_solutions_free(search.solutions);
        computation_free(search.control);
        equ_free(search.equation);
    }
    num_set_default_prec_bits(saved_bits);
}

static void test_equation_zeta_search_cancellation(void)
{
    size_t saved_bits = num_get_default_prec_bits();

    num_set_default_prec_digits(78u);
    test_equation_zeta_search_t search = {.equation = equ_from_string("zeta(s)=0"), .cancel = true};
    computation_options_t options = {.progress = test_equation_zeta_progress, .argument = &search};

    search.control = computation_new(&options);
    ASSERT_NOT_NULL(search.control);
    ASSERT_NOT_NULL(search.equation);
    ASSERT_FALSE(computation_run(search.control, test_equation_zeta_solve, &search));
    ASSERT_EQ_INT(computation_status(search.control), COMPUTATION_CANCELLED);
    ASSERT_EQ_INT(search.seed_count, 2);
    ASSERT_NULL(search.solutions);
    number_t binding = expr_eval(equ_binding(search.equation, "s"));

    ASSERT_TRUE(num_is_nan(binding));
    num_destroy(&binding);
    computation_free(search.control);
    equ_free(search.equation);
    num_set_default_prec_bits(saved_bits);
}

static void test_equation_zeta_window_search(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(31);
    equation_t *equation = equ_from_string("{3*zeta(s)+2=2 | s=0.5+14i}");
    expr_t *variable = equation ? equ_binding(equation, "s") : NULL;
    number_t original = variable ? expr_eval(variable) : NUM_NAN;
    const long lows[] = {80, -100, 1000};
    const long highs[] = {100, -80, 1005};
    for (size_t i = 0; i < 3; ++i) {
        number_t lo = num_create_from_long(lows[i]), hi = num_create_from_long(highs[i]);
        bool limited = true;
        struct timespec start, end;
        clock_gettime(CLOCK_MONOTONIC, &start);
        equation_solutions_t *solutions = equ_search_zeta_zeros(equation, lo, hi, 64, &limited);
        clock_gettime(CLOCK_MONOTONIC, &end);
        printf("Zeta window [%ld, %ld]: %zu roots in %.4fs\n", lows[i], highs[i],
               equ_solutions_count(solutions), end.tv_sec - start.tv_sec + (end.tv_nsec - start.tv_nsec) * 1e-9);
        ASSERT_NOT_NULL(solutions);
        ASSERT_FALSE(limited);
        if (i < 2)
            ASSERT_EQ_INT(equ_solutions_count(solutions), 8);
        else
            ASSERT_TRUE(equ_solutions_count(solutions) > 0);
        num_set_default_prec_digits(60);
        ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, variable, solutions, "1e-25"));
        num_set_default_prec_digits(31);
        for (size_t j = 0; j < equ_solutions_count(solutions); ++j) {
            number_t root = expr_eval(equ_rhs(equ_solutions_at(solutions, j)));
            number_t real = num_real_part(root), imaginary = num_imag_part(root);
            ASSERT_TRUE(num_ge(imaginary, lo) && num_le(imaginary, hi));
            ASSERT_TRUE(num_gt(real, NUM_ZERO) && num_lt(real, NUM_ONE));
            num_destroy(&imaginary); num_destroy(&real); num_destroy(&root);
        }
        number_t restored = expr_eval(variable);
        ASSERT_TRUE(num_eq(original, restored));
        num_destroy(&restored);
        equ_solutions_free(solutions);
        num_destroy(&lo); num_destroy(&hi);
    }
    num_destroy(&original);
    equ_free(equation);
    num_set_default_prec_bits(saved);
}

static void test_equation_zeta_window_limits(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(16);
    number_t low = num_create_from_long(80), high = num_create_from_long(100);
    equation_t *equation = equ_from_string("zeta(s)=0");
    bool limited = false;
    equation_solutions_t *solutions = equ_search_zeta_zeros(equation, low, high, 1, &limited);
    ASSERT_NOT_NULL(solutions);
    ASSERT_EQ_INT(equ_solutions_count(solutions), 1);
    ASSERT_TRUE(limited);
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, equ_binding(equation, "s"), solutions, "1e-12"));
    equ_solutions_free(solutions);
    errno = 0;
    ASSERT_NULL(equ_search_zeta_zeros(equation, high, low, 64, NULL));
    ASSERT_EQ_INT(errno, EINVAL);
    ASSERT_NULL(equ_search_zeta_zeros(equation, low, high, 0, NULL));
    ASSERT_EQ_INT(errno, EINVAL);
    equ_free(equation);
    equation = equ_from_string("zeta(s)=1");
    ASSERT_NULL(equ_search_zeta_zeros(equation, low, high, 64, NULL));
    ASSERT_EQ_INT(errno, ENOTSUP);
    equ_free(equation);
    equation = equ_from_string("sum(n,1,inf,1/n^s)=0");
    ASSERT_NULL(equ_search_zeta_zeros(equation, low, high, 64, NULL));
    ASSERT_EQ_INT(errno, ENOTSUP);
    equ_free(equation);
    test_equation_zeta_search_t search = {
        .equation = equ_from_string("{zeta(s)=0 | s=0.5+14i}"), .cancel = true, .window = true
    };
    computation_options_t options = {.progress = test_equation_zeta_progress, .argument = &search};
    search.control = computation_new(&options);
    ASSERT_FALSE(computation_run(search.control, test_equation_zeta_solve, &search));
    ASSERT_EQ_INT(computation_status(search.control), COMPUTATION_CANCELLED);
    ASSERT_NULL(search.solutions);
    number_t restored = expr_eval(equ_binding(search.equation, "s"));
    number_t original = num_create_from_string("0.5+14i");
    ASSERT_TRUE(num_eq(original, restored));
    num_destroy(&restored);
    num_destroy(&original);
    computation_free(search.control);
    equ_free(search.equation);
    num_destroy(&low); num_destroy(&high);
    num_set_default_prec_bits(saved);
}

static void test_equation_infinite_series_domain(void)
{
    static const struct {
        const char *source;
        bool series_on_left;
    } cases[] = {
        {"0=1/1^s+1/2^s+1/3^s+1/4^s+1/5^s+1/6^s+1/7^s+1/8^s+...", false},
        {"0=sum(n,1,inf,1/n^s)", false},
        {"0=@Z_(n=1)^inf 1/n^s", false},
        {"0=Σ_(n=1)^∞ 1/n^s", false},
        {"0=sum(n,1,inf,1/n^z)", false},
        {"-1=sum(k,2,inf,1/k^[exponent])", false},
        {"{0=sum(n,1,inf,1/n^s) | s=-2}", false},
        {"{0=sum(n,1,inf,1/n^s) | s=0.5+14i}", false},
        {"1/1^s+1/2^s+1/3^s+...=0", true},
        {"sum(n,1,inf,1/n^s)=0", true},
        {"@Z_(n=1)^inf 1/n^s=0", true},
        {"Σ_(n=1)^∞ 1/n^s=0", true},
        {"sum(n,1,inf,1/n^z)=0", true},
        {"sum(k,2,inf,1/k^[exponent])=-1", true},
        {"{sum(n,1,inf,1/n^s)=0 | s=-2}", true},
        {"{sum(n,1,inf,1/n^s)=0 | s=0.5+14i}", true}
    };

    for (size_t i = 0u; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        equation_t *equation = equ_from_string(cases[i].source);
        equation_solutions_t *solutions;
        string_t *function;
        string_t *original_function;
        expr_t *unknown;
        number_t original_value;
        number_t after_value;

        ASSERT_NOT_NULL(equation);
        unknown = expr_bindings_expr_at(equ_bindings(equation), 0u);
        original_value = expr_eval(unknown);
        original_function = equ_to_text(equation, style_FUNCTION);
        ASSERT_NOT_NULL(original_function);
        solutions = equ_derive_solutions(equation);
        ASSERT_NOT_NULL(solutions);
        ASSERT_EQ_INT(equ_solutions_count(solutions), 0);
        ASSERT_TRUE(equ_solutions_proven_empty(solutions));
        ASSERT_NULL(equ_solutions_family_note(solutions));
        function = equ_to_text(equation, style_FUNCTION);
        ASSERT_NOT_NULL(function);
        ASSERT_NOT_NULL(strstr(string_c_str(function), "sum("));
        ASSERT_NULL(strstr(string_c_str(function), "zeta("));
        ASSERT_TRUE(strcmp(string_c_str(original_function), string_c_str(function)) == 0);
        after_value = expr_eval(unknown);
        ASSERT_TRUE(num_eq(original_value, after_value) || (num_is_nan(original_value) && num_is_nan(after_value)));
        num_destroy(&after_value);
        num_destroy(&original_value);
        string_free(original_function);
        string_free(function);
        equ_solutions_free(solutions);
        equ_free(equation);
    }
}

static void test_equation_zeta_level_search(void)
{
    size_t previous_digits = num_get_default_prec_digits();
    equation_t *equation;
    equation_solutions_t *solutions;
    expr_t *s;
    number_t value;

    num_set_default_prec_digits(78u);
    equation = equ_from_string(
        "0.624329988543550870992936383100837244179642620180529286973551902495638088855113254462460276"
        "1955398688691404103940627431 = 1/2^s+1/3^s+1/4^s+1/5^s+1/6^s+1/7^s+1/8^s+...");
    ASSERT_NOT_NULL(equation);
    s = equ_binding(equation, "s");
    solutions = equ_derive_solutions(equation);
    ASSERT_NOT_NULL(solutions);
    ASSERT_EQ_INT(equ_solutions_count(solutions), 9);
    ASSERT_NULL(equ_solutions_family_note(solutions));
    ASSERT_NOT_NULL(equ_solutions_search_note(solutions));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, s, solutions, "1e-70"));
    ASSERT_TRUE(test_equation_nonreal_solutions_have_conjugates(solutions));
    for (size_t i = 0u; i < equ_solutions_count(solutions); ++i) {
        number_t root = expr_eval(equ_rhs(equ_solutions_at(solutions, i)));
        number_t real = num_real_part(root);

        ASSERT_TRUE(num_gt(real, NUM_ONE));
        num_destroy(&real);
        num_destroy(&root);
    }
    value = expr_eval(s);
    ASSERT_TRUE(num_is_nan(value));
    num_destroy(&value);
    equ_solutions_free(solutions);
    equ_free(equation);

    /* Explicit seeds still request a single root and are not replaced by a grid search. */
    equation = equ_from_string("{zeta(w)=0 | w=0.5+14i}");
    ASSERT_NOT_NULL(equation);
    ASSERT_NULL(equ_interpretation_note(equation));
    solutions = equ_derive_solutions(equation);
    ASSERT_NOT_NULL(solutions);
    ASSERT_EQ_INT(equ_solutions_count(solutions), 1);
    ASSERT_NULL(equ_solutions_search_note(solutions));
    ASSERT_TRUE(test_equation_all_solutions_satisfy(equation, equ_binding(equation, "w"), solutions, "1e-70"));
    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_digits(previous_digits);
}

static void test_equation_compact_symmetric_surds(void)
{
    static const char *const inputs[] = {
        "x^4-x^3-26x^2+4x+8=0", "z^4-z^3-26z^2+4z+8=0", "6x^4+x^3+3x^2+4x+6=0",
        "16*w^4-8*w^3-104*w^2+8*w+8=0", "x^4-x^3-26x^2+4x+1/10000=0"
    };
    for (size_t i = 0u; i < sizeof(inputs) / sizeof(*inputs); ++i) {
        equation_t *equation = equ_from_string(inputs[i]);
        equation_solutions_t *solutions = equation ? equ_derive_solutions(equation) : NULL;
        string_t *TeX = solutions ? equ_solutions_compact_text(solutions, NULL, style_LATEX) : NULL;
        string_t *plain = solutions ? equ_solutions_compact_text(solutions, NULL, style_UNBOUND) : NULL;
        string_t *bound = solutions ? equ_solutions_compact_text(solutions, NULL, style_EXPRESSION) : NULL;
        printf("  %s\n%s\n%s\n", inputs[i], TeX ? string_c_str(TeX) : "NULL", plain ? string_c_str(plain) : "NULL");
        bool ok = solutions && equ_solutions_count(solutions) == 4u && TeX && plain &&
                  bound && string_find(TeX, "\\pm") >= 0 && string_find(plain, "±") >= 0 &&
                  string_find(TeX, "\\mathfrak{Re}") >= 0 && string_find(TeX, "conj") < 0 &&
                  string_find(bound, "Re(A)") >= 0;
        if (i < 2u) {
            ok = ok && string_find(TeX, "8\\,\\mathfrak{Re}\\mathopen{}\\left\\{A\\right\\}") >= 0 &&
                 string_find(TeX, "\\overline") < 0 && string_find(plain, "conj") < 0 &&
                 string_find(TeX, "\\frac{1 - 2\\mkern-2mu B \\pm \\sqrt{211 + C - \\frac{73}{B}}}{4}") >= 0 &&
                 string_find(TeX, "\\frac{1 + 2\\mkern-2mu B \\pm \\sqrt{211 + C + \\frac{73}{B}}}{4}") >= 0 &&
                 string_find(plain, "(1 - 2·B ± √(211 + C - 73/B))/4") >= 0 &&
                 string_find(plain, "(1 + 2·B ± √(211 + C + 73/B))/4") >= 0 &&
                 string_find(bound, "(1 - 2·B ± √(211 + C - 73/B))/4") >= 0 &&
                 string_find(bound, "(1 + 2·B ± √(211 + C + 73/B))/4") >= 0;
        }
        if (i == 3u)
            ok = ok && string_find(plain, "(1 - 4·B ± √(211 + D - 73/C))/8") >= 0 &&
                 string_find(plain, "(1 + 4·B ± √(211 + D + 73/C))/8") >= 0;
        if (i == 4u)
            ok = ok && string_find(TeX, "\\frac{\\sqrt{-1957044392389164807} - 8913952525}{500000}") >= 0 &&
                 string_find(plain, "A = ³√(") >= 0 && string_find(bound, "A = ³√(") >= 0 &&
                 string_find(plain, "8913952525") >= 0 && string_find(plain, "62500000000") < 0;
        string_free(bound);
        string_free(plain);
        string_free(TeX);
        equ_solutions_free(solutions);
        equ_free(equation);
        ASSERT_TRUE(ok);
    }
}

static void test_equation_complex_power_family_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved_precision = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    equation_t *problem = equ_from_string(string_c_str(row->input));
    equation_t *expected = equ_from_string(string_c_str(row->expected));
    const char *branch = equ_binding(problem, "n") ? "m" : "n";
    expr_t *coordinate = equ_binding(problem, "x");
    number_t initial = expr_get_val(coordinate);
    equation_solutions_t *solutions = equ_derive_solutions(problem);
    number_t retained = expr_get_val(coordinate);
    const equation_t *solution = equ_solutions_at(solutions, 0);
    equation_t *family = solution ? equ_new_with_inferred_bindings(equ_lhs(solution), equ_rhs(solution)) : NULL;
    expr_t *index = equ_binding(family, branch), *expected_index = equ_binding(expected, branch);
    string_t *plain = family ? equ_to_text(family, style_UNBOUND) : NULL;
    string_t *TeX = family ? equ_to_text(family, style_LATEX) : NULL;
    bool ok = problem && expected && solutions && equ_solutions_count(solutions) == 1 && index && expected_index &&
              ((num_is_nan(initial) && num_is_nan(retained)) || num_eq(initial, retained)) &&
              plain && TeX && string_find(plain, "ln") >= 0 && string_find(TeX, "\\ln") >= 0;
    number_t tolerance = num_create_from_string("1e-60");
    /* Distinct negative and positive indices must satisfy both the closed form and the original equation. */
    static const long indices[] = {-3, -1, 0, 1, 4};
    for (size_t i = 0; ok && i < sizeof indices / sizeof *indices; ++i) {
        expr_bindings_t *parameters = equ_bindings(expected);
        for (size_t j = 0; j < expr_bindings_count(parameters); ++j) {
            const char *name = expr_bindings_name_at(parameters, j);
            if (!strcmp(name, "x"))
                continue;
            expr_t *actual_parameter = equ_binding(family, name);
            number_t value = num_create_from_long(indices[i] + (long)j);
            ok = ok && actual_parameter;
            expr_set_val(actual_parameter, value);
            expr_set_val(expr_bindings_expr_at(parameters, j), value);
            num_destroy(&value);
        }
        number_t actual = expr_eval(equ_rhs(family)), wanted = expr_eval(equ_rhs(expected));
        number_t difference = num_sub(actual, wanted), error = num_abs(difference);
        expr_set_val(coordinate, actual);
        number_t left = expr_eval(equ_lhs(problem)), right = expr_eval(equ_rhs(problem));
        number_t residual = num_sub(left, right), magnitude = num_abs(residual);
        ok = ok && num_is_finite(actual) && num_is_finite(error) && num_lt(error, tolerance) &&
             num_is_finite(magnitude) && num_lt(magnitude, tolerance);
        if (!ok) {
            printf("%s: branch %ld failed; family %s\n", string_c_str(row->name), indices[i],
                   plain ? string_c_str(plain) : "unavailable");
            printf("  closed-form error %.9e; residual %.9e; bits actual=%zu wanted=%zu left=%zu right=%zu\n",
                   num_to_double(error), num_to_double(magnitude), num_get_effective_prec_bits(actual),
                   num_get_effective_prec_bits(wanted), num_get_effective_prec_bits(left),
                   num_get_effective_prec_bits(right));
        }
        num_destroy(&magnitude);
        num_destroy(&residual);
        num_destroy(&right);
        num_destroy(&left);
        num_destroy(&error);
        num_destroy(&difference);
        num_destroy(&wanted);
        num_destroy(&actual);
    }
    expr_set_val(coordinate, initial);
    num_destroy(&tolerance);
    string_free(TeX);
    string_free(plain);
    equ_free(family);
    equ_solutions_free(solutions);
    num_destroy(&retained);
    num_destroy(&initial);
    equ_free(expected);
    equ_free(problem);
    num_set_default_prec_bits(saved_precision);
    TEST_ASSERT_TRUE(ok, "the entire integer branch family satisfies its exact closed form and original equation");
}

static void test_equation_complex_power_families(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.complex_power_families", NULL,
                            test_equation_complex_power_family_row);
}

static void test_equation_inverts_roots_and_constant_powers(void)
{
    static const struct {
        const char *source;
        long root;
    } cases[] = {
        {"sqrt(7^x) = 49", 4},
        {"49 = sqrt(7^x)", 4},
        {"sqrt(7^x) + 1 = 50", 4},
        {"sqrt(2^(x+1)) = 8", 5},
        {"sqrt(x) = 3", 9},
        {"7^x = 2401", 4},
        {"7^(2*x+1) = 343", 1},
        {"(1/7)^x = 49", -2},
        {"7^x = 1", 0},
        {"sqrt(x) = i", -1}
    };
    size_t saved = num_get_default_prec_bits();
    static const size_t precisions[] = {17, 64, 97};
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        num_set_default_prec_digits(precisions[p]);
        for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
            equation_t *equation = equ_from_string(cases[i].source);
            equation_solutions_t *solutions = equation ? equ_derive_solutions(equation) : NULL;
            bool ok = solutions && equ_solutions_count(solutions) == 1 &&
                      test_equation_result_contains_long(solutions, cases[i].root);
            number_t solved = solutions && equ_solutions_count(solutions)
                                  ? expr_eval(equ_rhs(equ_solutions_at(solutions, 0))) : num_new();
            ok = ok && num_is_exact(solved);
            num_destroy(&solved);
            expr_t *variable = equ_binding(equation, "x");
            number_t value = variable ? expr_get_val(variable) : num_new();
            ok = ok && num_is_nan(value);
            num_destroy(&value);
            equ_solutions_free(solutions);
            equ_free(equation);
            ASSERT_TRUE(ok);
        }
    }
    num_set_default_prec_bits(saved);
    equation_t *equation = equ_from_string("sqrt(7^(x^2)) = 49");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    bool ok = solutions && equ_solutions_count(solutions) == 2 &&
              test_equation_result_contains_long(solutions, 2) && test_equation_result_contains_long(solutions, -2);
    equ_solutions_free(solutions);
    equ_free(equation);
    ASSERT_TRUE(ok);
    equation = equ_from_string("7^x = 2401.00000001");
    solutions = equ_derive_solutions(equation);
    ok = solutions && equ_solutions_count(solutions) == 1 && !test_equation_result_contains_long(solutions, 4) &&
         test_equation_all_solutions_satisfy(equation, equ_binding(equation, "x"), solutions, "1e-24");
    equ_solutions_free(solutions);
    equ_free(equation);
    ASSERT_TRUE(ok);
}

static void test_equation_preserves_principal_root_domain_sources_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    if (row->precision > num_get_default_prec_digits()) {
        /* A previous high-precision calculation may have warmed pi without warming its half-period constant. */
        num_set_default_prec_digits(row->precision);
        number_t warmed = num_clone(NUM_PI);
        num_destroy(&warmed);
        num_set_default_prec_bits(saved);
    }
    equation_t *equation = equ_from_string(string_c_str(row->input));
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    bool ok = solutions && !equ_solutions_count(solutions) && equ_solutions_proven_empty(solutions);
    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_bits(saved);
    ASSERT_TRUE(ok);
}

static void test_equation_preserves_principal_root_domain(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "equation.test_equation_preserves_principal_root_domain_sources", NULL,
        test_equation_preserves_principal_root_domain_sources_row);
    equation_t *equation = equ_from_string("{sqrt(x) = a | x=?; a=?}");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    bool ok = solutions && equ_solutions_count(solutions) == 1 && !equ_solutions_proven_empty(solutions);
    equ_solutions_free(solutions);
    equ_free(equation);
    ASSERT_TRUE(ok);
}

static const json_t *equation_case_member(const json_t *object, const char *name)
{
    string_t *key = string_new_with(name);
    const json_t *value = key ? json_object_get(object, key) : NULL;
    string_free(key);
    return value;
}

static const char *equation_case_text(const json_t *object, const char *name)
{
    const string_t *value = json_string_value(equation_case_member(object, name));
    return value ? string_c_str(value) : "";
}

static void even_quadratic_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved_precision = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    json_t *expected = json_from_text(row->expected);
    equation_t *problem = equ_from_text(row->input);
    equation_solutions_t *solutions = problem ? equ_derive_solutions(problem) : NULL;
    expr_t *coordinate = equ_binding(problem, equation_case_text(expected, "coordinate"));
    const json_t *samples = equation_case_member(expected, "samples");
    number_t tolerance = num_create_from_string("1e-24");
    bool ok = solutions && coordinate && json_array_size(samples) > 0;
    for (size_t i = 0; ok && i < json_array_size(samples); ++i) {
        const json_t *values = json_array_get(samples, i);
        for (size_t j = 0; ok && j < json_object_size(values); ++j) {
            const char *name = string_c_str(json_object_key_at(values, j));
            expr_t *literal = expr_from_string(equation_case_text(values, name), NULL);
            number_t value = literal ? expr_eval(literal) : NUM_NAN;
            expr_t *binding = equ_binding(problem, name);
            ok = binding && num_is_finite(value);
            if (ok) expr_set_val(binding, value);
            num_destroy(&value);
            expr_free(literal);
        }
        size_t checked = 0;
        for (size_t j = 0; ok && j < equ_solutions_count(solutions); ++j) {
            const equation_t *solution = equ_solutions_at(solutions, j);
            if (!equ_is_solved_for(solution, coordinate)) continue;
            expr_set_val(coordinate, NUM_NAN);
            number_t root = expr_eval(equ_rhs(solution));
            expr_set_val(coordinate, root);
            number_t left = expr_eval(equ_lhs(problem)), right = expr_eval(equ_rhs(problem));
            number_t difference = num_sub(left, right), magnitude = num_abs(difference);
            ok = num_is_finite(root) && num_is_finite(magnitude) && num_le(magnitude, tolerance);
            num_destroy(&magnitude); num_destroy(&difference);
            num_destroy(&right); num_destroy(&left); num_destroy(&root);
            ++checked;
        }
        ok = ok && checked == 2;
    }
    if (!ok) printf("Even quadratic: %s\n", string_c_str(row->name));
    num_destroy(&tolerance);
    equ_solutions_free(solutions);
    equ_free(problem);
    json_free(expected);
    num_set_default_prec_bits(saved_precision);
    TEST_ASSERT_TRUE(ok, "both square-root branches satisfy the equation for positive, negative and complex coefficients");
}

static void test_equation_even_quadratic(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.even_quadratic", NULL, even_quadratic_row);
}

static void test_equation_guarded_inverse_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(numbers);
    size_t saved_precision = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    json_t *expected = json_from_text(row->expected);
    const char *coordinate_name = equation_case_text(expected, "coordinate");
    equation_t *problem = equ_from_string(string_c_str(row->input));
    string_t *before = problem ? equ_to_text(problem, style_EXPRESSION) : NULL;
    equation_solutions_t *solutions = equ_derive_solutions(problem);
    string_t *after = problem ? equ_to_text(problem, style_EXPRESSION) : NULL;
    expr_t *coordinate = equ_binding(problem, coordinate_name);
    const equation_t *solution = NULL;
    for (size_t i = 0; i < equ_solutions_count(solutions); ++i)
        if (equ_is_solved_for(equ_solutions_at(solutions, i), coordinate))
            solution = equ_solutions_at(solutions, i);
    equation_t *family = solution ? equ_new_with_inferred_bindings(equ_lhs(solution), equ_rhs(solution)) : NULL;
    expr_bindings_t *reference_bindings = NULL;
    expr_t *reference = expr_from_string(equation_case_text(expected, "formula"), &reference_bindings);
    bool ok = family && reference && before && after && !string_compare(before, after);
    const json_t *display_fragments = equation_case_member(expected, "display_fragments");
    if (json_array_size(display_fragments)) {
        char *display = equ_to_TeX_body_wrapped(family, 4096u);
        for (size_t i = 0u; ok && i < json_array_size(display_fragments); ++i) {
            const string_t *fragment = json_string_value(json_array_get(display_fragments, i));
            ok = display && fragment && strstr(display, string_c_str(fragment));
        }
        free(display);
    }
    const json_t *constants = equation_case_member(expected, "constants");
    expr_bindings_t *bindings = equ_bindings(problem);
    for (size_t i = 0; i < json_array_size(constants); ++i) {
        const string_t *name = json_string_value(json_array_get(constants, i));
        bool found = false;
        for (size_t j = 0; name && j < expr_bindings_count(bindings); ++j)
            if (!strcmp(expr_bindings_name_at(bindings, j), string_c_str(name)))
                found = expr_bindings_is_constant_at(bindings, j);
        ok = ok && found;
    }
    number_t tolerance = num_create_from_string("1e-24");
    const json_t *samples = equation_case_member(expected, "samples");
    for (size_t i = 0; ok && i < json_array_size(samples); ++i) {
        const json_t *sample = json_array_get(samples, i), *values = equation_case_member(sample, "bindings");
        bool valid = false;
        ok = json_bool_value(equation_case_member(sample, "valid"), &valid);
        expr_set_val(coordinate, NUM_NAN);
        for (size_t j = 0; ok && j < json_object_size(values); ++j) {
            const string_t *key = json_object_key_at(values, j);
            const char *name = string_c_str(key);
            expr_t *literal = expr_from_string(equation_case_text(values, name), NULL);
            number_t value = literal ? expr_eval(literal) : num_clone(NUM_NAN);
            expr_t *nodes[] = {equ_binding(problem, name), equ_binding(family, name),
                               expr_bindings_get(reference_bindings, name)};
            for (size_t k = 0; k < sizeof nodes / sizeof *nodes; ++k)
                if (nodes[k])
                    expr_set_val(nodes[k], value);
            expr_free(literal);
            num_destroy(&value);
        }
        number_t actual = expr_eval(equ_rhs(family));
        if (valid) {
            number_t want = expr_eval(reference), difference = num_abs(num_sub(actual, want));
            ok = ok && num_is_finite(actual) && num_is_finite(want) && num_le(difference, tolerance);
            expr_set_val(coordinate, actual);
            number_t left = expr_eval(equ_lhs(problem)), right = expr_eval(equ_rhs(problem));
            number_t residual = num_abs(num_sub(left, right));
            ok = ok && num_is_finite(residual) && num_le(residual, tolerance);
        } else
            ok = ok && num_is_nan(actual);
        if (!ok) {
            string_t *formula = family ? equ_to_text(family, style_EXPRESSION) : NULL;
            string_t *value = num_to_string(actual);
            printf("%s sample %zu: %s; value %s\n", string_c_str(row->name), i,
                   formula ? string_c_str(formula) : "no solution", value ? string_c_str(value) : "NAN");
            string_free(value);
            string_free(formula);
        }
    }
    expr_free(reference);
    expr_bindings_free(reference_bindings);
    equ_free(family);
    equ_solutions_free(solutions);
    string_free(after);
    string_free(before);
    equ_free(problem);
    json_free(expected);
    num_set_default_prec_bits(saved_precision);
    ASSERT_TRUE(ok);
}

static void test_equation_guarded_inverse(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.guarded_inverse", NULL, test_equation_guarded_inverse_row);
}

/* README example: solve the nested principal-root equation without a numerical starting value. */
static void example_equation_root_inverse(void)
{
    equation_t *equation = equ_from_string("sqrt(7^x) = 49");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    const equation_t *solution = equ_solutions_at(solutions, 0);
    int status = solution && fmt_print("{solution:unbound}\n", FMT(solution)) >= 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    equ_solutions_free(solutions);
    equ_free(equation);
    ASSERT_EQ_INT(status, EXIT_SUCCESS);
}

/* README example: construct the complete exact integer family instead of one numerical seed's root. */
static void example_equation_complex_power_family(void)
{
    equation_t *equation = equ_from_string("i^x = 2");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    const equation_t *solution = equ_solutions_at(solutions, 0);
    string_t *text = solution ? equ_to_text(solution, style_UNBOUND) : NULL;
    int status = solution && fmt_print("{solution:unbound}\nn is any integer.\n", FMT(solution)) >= 0
                     ? EXIT_SUCCESS : EXIT_FAILURE;
    bool correct = text && !strcmp(string_c_str(text), "x = 4n - 2i·ln(2)/π");
    string_free(text);
    equ_solutions_free(solutions);
    equ_free(equation);
    ASSERT_EQ_INT(status, EXIT_SUCCESS);
    ASSERT_TRUE(correct);
}

static void test_equation_relation_separators_accepted_row(const void *data)
{
    const test_database_case_t *row = data;
    equation_t *equation = equ_from_string(string_c_str(row->input));
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    TEST_ASSERT_TRUE(equation && test_equation_result_contains_long(solutions, 2),
                     "double equals retains ordinary exact-equation solving");
    string_t *native = equation ? equ_to_text(equation, style_UNBOUND) : NULL;
    TEST_ASSERT_TRUE(native && strstr(string_c_str(native), " = "), "native output uses one equality sign");
    string_free(native);
    equ_solutions_free(solutions);
    equ_free(equation);
}

static void test_equation_relation_separators_rejected_row(const void *data)
{
    const test_database_case_t *row = data;
    equation_t *equation = equ_from_string(string_c_str(row->input));
    TEST_ASSERT_TRUE(!equation, "equation solvers must not reinterpret non-equality relations as exact equations");
    equ_free(equation);
}

static void test_equation_relation_separators(void)
{
    test_run_database_cases(__FILE__, __LINE__,
        "equation.test_equation_relation_separators_accepted", NULL,
        test_equation_relation_separators_accepted_row);
    test_run_database_cases(__FILE__, __LINE__,
        "equation.test_equation_relation_separators_rejected", NULL,
        test_equation_relation_separators_rejected_row);
}

static void test_equation_zeta_trivial_window_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    json_t *expected = json_from_text(row->expected);
    const string_t *lo = json_string_value(equation_case_member(expected, "lower"));
    const string_t *hi = json_string_value(equation_case_member(expected, "upper"));
    const string_t *error = json_string_value(equation_case_member(expected, "error"));
    number_t lower = num_create_from_text(lo), upper = num_create_from_text(hi), maximum = NUM_NAN;
    bool ok = expected && lo && hi &&
              json_number_value(equation_case_member(expected, "maximum"), &maximum);
    equation_t *equation = equ_from_text(row->input);
    string_t *before = equation ? equ_to_text(equation, style_EXPRESSION) : NULL;
    bool limited = true;
    errno = 0;
    equation_solutions_t *solutions = ok ? equ_search_zeta_trivial_zeros(equation, lower, upper,
                                                  (size_t)num_to_double(maximum), &limited) : NULL;
    int failure = errno;
    if (error) {
        int wanted = !strcmp(string_c_str(error), "EINVAL") ? EINVAL : ENOTSUP;
        ok = ok && !solutions && failure == wanted && !limited;
    } else {
        const json_t *roots = equation_case_member(expected, "roots");
        bool wanted_limited = false;
        ok = ok && solutions && json_bool_value(equation_case_member(expected, "limited"), &wanted_limited) &&
             equ_solutions_count(solutions) == json_array_size(roots) && limited == wanted_limited;
        for (size_t i = 0; ok && i < json_array_size(roots); ++i) {
            number_t wanted = NUM_NAN;
            number_t root = expr_eval(equ_rhs(equ_solutions_at(solutions, i)));
            ok = json_number_value(json_array_get(roots, i), &wanted) && num_eq(root, wanted) &&
                 num_is_integer(root) && num_ge(root, lower) && num_le(root, upper);
            num_destroy(&wanted);
            num_destroy(&root);
        }
    }
    string_t *after = equation ? equ_to_text(equation, style_EXPRESSION) : NULL;
    ok = ok && before && after && !strcmp(string_c_str(before), string_c_str(after)) &&
         num_get_default_prec_digits() == row->precision;
    if (!ok)
        fprintf(stderr, "%s: roots=%zu, errno=%d, limited=%d\n", string_c_str(row->name),
                equ_solutions_count(solutions), failure, limited);
    TEST_ASSERT_TRUE(ok, "exact trivial-zero windows preserve bounds, limits, domains and authored bindings");
    string_free(after);
    string_free(before);
    equ_solutions_free(solutions);
    equ_free(equation);
    num_destroy(&maximum);
    num_destroy(&upper);
    num_destroy(&lower);
    json_free(expected);
    num_set_default_prec_bits(saved);
}

static void test_equation_zeta_trivial_window(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.zeta_trivial_window", NULL,
                            test_equation_zeta_trivial_window_row);
}

static void test_equation_zeta_trivial_cancellation(void)
{
    test_equation_zeta_search_t search = {
        .equation = equ_from_string("{zeta(s)=0 | s=1/3+14i}"),
        .cancel = true, .window = true, .trivial = true
    };
    string_t *before = equ_to_text(search.equation, style_EXPRESSION);
    computation_options_t options = {.progress = test_equation_zeta_progress, .argument = &search};
    search.control = computation_new(&options);
    ASSERT_FALSE(computation_run(search.control, test_equation_zeta_solve, &search));
    ASSERT_EQ_INT(computation_status(search.control), COMPUTATION_CANCELLED);
    ASSERT_NULL(search.solutions);
    string_t *after = equ_to_text(search.equation, style_EXPRESSION);
    ASSERT_TRUE(before && after && !strcmp(string_c_str(before), string_c_str(after)));
    string_free(after);
    string_free(before);
    computation_free(search.control);
    equ_free(search.equation);
}

static void test_equation_basics(void)
{
    TEST_RUN_SUBTEST(test_equation_compact_symmetric_surds, NULL);
    TEST_RUN_SUBTEST(test_equation_infers_existing_binding_nodes, NULL);
    TEST_RUN_SUBTEST(test_equation_from_string_shares_symbols_across_sides, NULL);
    TEST_RUN_SUBTEST(test_equation_from_string_accepts_bare_equation, NULL);
    TEST_RUN_SUBTEST(test_equation_expands_algebraic_sequence_ellipsis, NULL);
    TEST_RUN_SUBTEST(test_equation_zeta_nontrivial_search, NULL);
    TEST_RUN_SUBTEST(test_equation_zeta_high_precision_starts, NULL);
    TEST_RUN_SUBTEST(test_equation_zeta_search_cancellation, NULL);
    TEST_RUN_SUBTEST(test_equation_zeta_window_search, NULL);
    TEST_RUN_SUBTEST(test_equation_zeta_window_limits, NULL);
    TEST_RUN_SUBTEST(test_equation_infinite_series_domain, NULL);
    TEST_RUN_SUBTEST(test_equation_zeta_level_search, NULL);
    TEST_RUN_SUBTEST(test_equation_numeric_solves_all_variable_bindings, NULL);
    TEST_RUN_SUBTEST(test_equation_numeric_rejects_unresolved_parameter_residual, NULL);
    TEST_RUN_SUBTEST(test_equation_to_text_round_trips_through_parser, NULL);
    TEST_RUN_SUBTEST(test_equation_function_style_preserves_both_sides, NULL);
    TEST_RUN_SUBTEST(test_equation_display_expansion_distributes_sum_products, NULL);
    TEST_RUN_SUBTEST(test_equation_display_preserves_symbolic_coefficients, NULL);
    TEST_RUN_SUBTEST(test_equation_expands_conjugate_factors_and_solves_all_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_detects_already_solved_form, NULL);
    TEST_RUN_SUBTEST(test_equation_rejects_rhs_containing_solve_variable, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_simple_affine_equation, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_symbolic_affine_equation, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_affine_variable_from_rhs, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_symbolic_quadratic_formula, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_quadratic_two_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_quadratic_complex_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_renders_exact_complex_quadratic_roots_as_surds, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_atan_sum_as_branch_valid_surd, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_self_power_with_lambert_w, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_repeated_exponential_power_polynomial, NULL);
    TEST_RUN_SUBTEST(test_equation_simplifies_real_repeated_power_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_repeated_exp_polynomial, NULL);
    TEST_RUN_SUBTEST(test_equation_simplifies_negative_real_quartic_power_root, NULL);
    TEST_RUN_SUBTEST(test_equation_normalises_shifted_repeated_power_exponents, NULL);
    TEST_RUN_SUBTEST(test_equation_avoids_existing_branch_parameter_name, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_quadratic_zero_product, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_symbolic_zero_product_factors, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_quadratic_double_root_once, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_cubic_three_real_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_cubic_complex_pair, NULL);
    TEST_RUN_SUBTEST(test_equation_cubic_preserves_certified_surds, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_cubic_repeated_root_once, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_cubic_with_numeric_parameter_bindings, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_symbolic_cubic_cardano, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_expanded_quartic_four_real_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_surd_conjugate_cancellation, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_expanded_quartic_complex_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_deduplicates_repeated_quartic_root, NULL);
    TEST_RUN_SUBTEST(test_equation_deduplicates_repeated_irrational_quartic_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_quartic_roots_satisfy_original_polynomial, NULL);
    TEST_RUN_SUBTEST(test_equation_quartic_preserves_certified_surds, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_expanded_quintic_five_real_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_quintic_complex_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_deduplicates_repeated_quintic_root, NULL);
    TEST_RUN_SUBTEST(test_equation_quintic_roots_satisfy_original_polynomial, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_sextic_six_real_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_degree_twelve_complex_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_solves_geometric_sum_with_exact_roots, NULL);
    TEST_RUN_SUBTEST(test_equation_geometric_sum_uses_degree_and_scale_rule, NULL);
    TEST_RUN_SUBTEST(test_equation_general_polynomial_roots_satisfy_original, NULL);
    TEST_RUN_SUBTEST(test_equation_real_polynomial_returns_exact_conjugate_pairs, NULL);
    TEST_RUN_SUBTEST(test_equation_deduplicates_repeated_high_degree_root, NULL);
    TEST_RUN_SUBTEST(test_equation_collects_high_degree_composite_power, NULL);
    TEST_RUN_SUBTEST(test_equation_derives_kepler_solution_from_bindings, NULL);
}

static void test_equation_future_solver_cases(void)
{
    TEST_RUN_SUBTEST(test_equation_future_inverts_log, "future,inverse");
    TEST_RUN_SUBTEST(test_equation_future_inverts_exp, "future,inverse");
    TEST_RUN_SUBTEST(test_equation_future_solves_sin_family, "future,periodic");
    TEST_RUN_SUBTEST(test_equation_future_reduces_exp_sin_to_periodic_family, "future,periodic");
    TEST_RUN_SUBTEST(test_equation_future_keeps_periodic_sin_family_symbolic, "future,periodic");
    TEST_RUN_SUBTEST(test_equation_future_simplifies_schoolbook_periodic_sin_families, "future,periodic");
    TEST_RUN_SUBTEST(test_equation_future_simplifies_schoolbook_periodic_cos_families, "future,periodic");
    TEST_RUN_SUBTEST(test_equation_future_simplifies_schoolbook_periodic_tan_families, "future,periodic");
    TEST_RUN_SUBTEST(test_equation_future_keeps_tan_sqrt_three_family_symbolic, "future,periodic");
}

static void test_equation_solution_pair_row(const void *data)
{
    const test_database_case_t *row = data;
    equation_t *equation = equ_from_text(row->input);
    equation_solutions_t *solutions = equation ? equ_derive_solutions(equation) : NULL;
    size_t count = equ_solutions_count(solutions), paired = 0;
    size_t expected = (size_t)strtoul(string_c_str(row->expected), NULL, 10);
    bool ok = solutions && count > 0;
    for (size_t i = 0; ok && i + 1 < count; i += 2) {
        const equation_t *first = equ_solutions_at(solutions, i), *second = equ_solutions_at(solutions, i + 1);
        string_t *TeX = equ_solution_pair_rhs_text(first, second, style_LATEX);
        string_t *plain = equ_solution_pair_rhs_text(first, second, style_UNBOUND);
        ok = (TeX != NULL) == (plain != NULL);
        if (TeX) {
            ++paired;
            ok = ok && string_find(TeX, "\\pm") >= 0 && string_find(plain, "±") >= 0 &&
                 string_find(TeX, "0 \\pm") < 0 && string_find(plain, "0 ±") < 0;
        }
        string_free(plain);
        string_free(TeX);
    }
    ok = ok && paired == expected && equ_solutions_count(solutions) == count;
    if (!ok) printf("%s: %zu pairs, expected %zu; %zu original rows\n", string_c_str(row->name), paired, expected, count);
    equ_solutions_free(solutions);
    equ_free(equation);
    TEST_ASSERT_TRUE(ok, "exact opposite roots share native and TeX signs without merging unrelated coordinates or values");
}

static void test_equation_solution_pairs(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.solution_pairs", NULL, test_equation_solution_pair_row);
}

static void test_equation_database_row(const void *data)
{
    const test_database_case_t *row = data;
    TEST_ASSERT_TRUE(!strcmp(string_c_str(row->operation), "solve_count"), "known equation case operation");
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    equation_t *equation = equ_from_text(row->input);
    equation_solutions_t *solutions = equation ? equ_derive_solutions(equation) : NULL;
    char *end = NULL;
    unsigned long count = strtoul(string_c_str(row->expected), &end, 10);
    bool ok = solutions && end && end != string_c_str(row->expected) && !*end &&
              equ_solutions_count(solutions) == (size_t)count;
    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "equation table input produces the expected number of solutions");
}

static void test_equation_database_cases(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation", "tests.test_equation_database_cases", test_equation_database_row);
}

static void test_equation_domain_solutions_row(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    json_t *expected = json_from_text(row->expected);
    const string_t *count_text = json_string_value(equation_case_member(expected, "count"));
    size_t wanted = count_text ? (size_t)strtoul(string_c_str(count_text), NULL, 10) : SIZE_MAX;
    equation_t *equation = equ_from_text(row->input);
    string_t *before = equation ? equ_to_text(equation, style_EXPRESSION) : NULL;
    equation_solutions_t *solutions = equation ? equ_derive_solutions(equation) : NULL;
    expr_t *x = equ_binding(equation, "x");
    string_t *tolerance = fmt_string("1e-{places}", FMT(places, row->precision - 10u));
    bool ok = expected && solutions && equ_solutions_count(solutions) == wanted &&
              equ_solutions_proven_empty(solutions) == (wanted == 0u);
    if (wanted)
        ok = ok && test_equation_all_solutions_satisfy(equation, x, solutions, string_c_str(tolerance));
    for (size_t i = 0; solutions && i < equ_solutions_count(solutions); ++i) {
        const equation_t *solution = equ_solutions_at(solutions, i);
        number_t value = expr_eval(equ_rhs(solution));
        ok = ok && num_is_finite(value) && num_is_real(value);
        const json_t *roots = equation_case_member(expected, "roots");
        if (i < json_array_size(roots)) {
            const string_t *text = json_string_value(json_array_get(roots, i));
            number_t reference = num_create_from_string(string_c_str(text));
            ok = ok && num_eq(value, reference);
            num_destroy(&reference);
        }
        num_destroy(&value);
    }
    number_t original = x ? expr_get_val(x) : num_clone(NUM_NAN);
    string_t *after = equation ? equ_to_text(equation, style_EXPRESSION) : NULL;
    ok = ok && num_is_nan(original) && before && after && !strcmp(string_c_str(before), string_c_str(after));
    if (!ok) {
        fmt_print("{input}\nexpected {wanted} roots; got {count}; empty={empty}\n", FMT(input, row->input),
                  FMT(wanted), FMT(count, equ_solutions_count(solutions)),
                  FMT(empty, equ_solutions_proven_empty(solutions)));
        for (size_t i = 0; i < equ_solutions_count(solutions); ++i) {
            string_t *text = equ_to_text(equ_solutions_at(solutions, i), style_UNBOUND);
            fmt_print("{text}\n", FMT(text));
            string_free(text);
        }
    }
    num_destroy(&original);
    string_free(after);
    string_free(before);
    string_free(tolerance);
    equ_solutions_free(solutions);
    equ_free(equation);
    json_free(expected);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "all native branches satisfy the original equation and its authored real domain");
}

static void test_equation_domain_solutions(void)
{
    test_run_database_cases(__FILE__, __LINE__, "equation.domain_solutions", NULL, test_equation_domain_solutions_row);
}

/* README example: both positive gamma roots are isolated symbolically before numerical presentation. */
static void example_equation_gamma_branches(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(64);
    equation_t *equation = equ_from_string("0.9 = gamma(x) where (x > 0)");
    equation_solutions_t *solutions = equ_derive_solutions(equation);
    bool ok = solutions && equ_solutions_count(solutions) == 2u;
    for (size_t i = 0; solutions && i < equ_solutions_count(solutions); ++i) {
        const equation_t *solution = equ_solutions_at(solutions, i);
        number_t value = expr_eval(equ_rhs(solution));
        ok = fmt_print("{solution:unbound}\nx = {value:0.0(15)}\n", FMT(solution), FMT(value)) >= 0 && ok;
        num_destroy(&value);
    }
    equ_solutions_free(solutions);
    equ_free(equation);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "README example prints both gamma branches and their numerical roots");
}

int tests_main(void)
{
    TEST_SECTION("Equation Basics");
    TEST_RUN_IN_GROUP(test_equation_database_cases, tests, "equation,database-cases");
    TEST_RUN_IN_GROUP(test_equation_algebraic_cubics, tests, "equation,exact-cubic");
    TEST_RUN_IN_GROUP(test_equation_rational_relations, tests, "equation,presentation");
    TEST_RUN_IN_GROUP(test_equation_zeta_trivial_window, tests, "equation,zeta");
    TEST_RUN_IN_GROUP(test_equation_zeta_trivial_cancellation, tests, "equation,zeta");
    TEST_RUN_IN_GROUP(test_equation_cubic_opaque_coefficients, tests, "equation,numeric-cubic");
    TEST_RUN_IN_GROUP(test_equation_solution_pairs, tests, NULL);
    TEST_RUN_IN_GROUP(test_equation_even_quadratic, tests, NULL);
    TEST_RUN_IN_GROUP(test_equation_complex_power_families, tests, NULL);
    TEST_RUN_IN_GROUP(test_equation_inverts_roots_and_constant_powers, tests, NULL);
    TEST_RUN_IN_GROUP(test_equation_preserves_principal_root_domain, tests, NULL);
    TEST_RUN_IN_GROUP(test_equation_guarded_inverse, tests, NULL);
    TEST_RUN_IN_GROUP(test_equation_domain_solutions, tests, "equation,domain,inverse");
    TEST_RUN_IN_GROUP(test_equation_relation_separators, tests, NULL);
    TEST_RUN_IN_GROUP(test_equation_basics, tests, NULL);

    TEST_SECTION("Future Solver Cases");
    TEST_RUN_IN_GROUP(test_equation_future_solver_cases, tests, "future");

    TEST_SECTION("README Output Examples");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_equation_quadratic_solve, readme_examples, "equation,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_equation_sextic_solve, readme_examples, "equation,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_equation_kepler, readme_examples, "equation,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_equation_output_form, readme_examples, "equation,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_equation_root_inverse, readme_examples, "equation,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_equation_complex_power_family, readme_examples, "equation,readme,output");
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(example_equation_gamma_branches, readme_examples, "equation,readme,output");

    return TEST_EXIT_CODE();
}
