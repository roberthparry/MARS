/**
 * @file test_expr_inverse.c
 * @brief SQL-backed inverse parsing, implicit calculus, branch preservation and rendering regressions.
 *
 * Evaluates authored identities at their requested precision and checks symbolic and reverse derivatives.
 * Function and mathematical output retain parseable inverse nodes rather than cancelling restricted branches.
 */
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "expression-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_expr.h"

static void expression_inverse_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_text(row->input, &bindings);
    if (!strcmp(string_c_str(row->operation), "reject")) {
        bool rejected = !expression;
        expr_free(expression); expr_bindings_free(bindings);
        num_set_default_prec_bits(saved);
        TEST_ASSERT_TRUE(rejected, "ambiguous inverse coordinates and unsupported inverse notation are rejected");
        return;
    }
    expr_t *reference = expr_from_text(row->expected, NULL);
    number_t expected = reference ? expr_eval(reference) : NUM_NAN;
    expr_t *variable = bindings ? expr_bindings_get(bindings, "x") : NULL;
    expr_t *derived = NULL, *primitive = NULL;
    const char *operation = string_c_str(row->operation);
    bool derivative = !strcmp(operation, "derivative"), integral = !strcmp(operation, "primitive");
    bool render = !strcmp(operation, "render");
    if (derivative) derived = variable ? expr_create_deriv(expression, variable) : NULL;
    if (integral) {
        primitive = variable ? expr_integrate(expression, variable) : NULL;
        derived = primitive ? expr_create_deriv(primitive, variable) : NULL;
    }
    number_t actual = derivative || integral ? derived ? expr_eval(derived) : NUM_NAN :
                      expression ? expr_eval(expression) : NUM_NAN;
    number_t scale = num_abs(expected);
    if (num_is_zero(scale)) scale = NUM_ONE;
    number_t tolerance = num_mul(scale, num_ldexp(NUM_ONE, 16 - (int)num_get_default_prec_bits()));
    bool ok = expression && reference &&
              (num_is_nan(expected) ? num_is_nan(actual) :
               num_is_finite(actual) && num_le(num_abs(num_sub(actual, expected)), tolerance));
    if (derivative && variable) {
        const expr_t *variables[] = {variable};
        number_t value = NUM_NAN, gradient = NUM_NAN;
        ok = expr_eval_derivatives(expression, 1, variables, &value, &gradient) == 0 &&
             (num_is_nan(expected) ? num_is_nan(gradient) : num_is_finite(gradient) &&
              num_le(num_abs(num_sub(gradient, expected)), tolerance)) && ok;
    }
    if (render) {
        string_t *native = expr_to_text(expression, style_EXPRESSION);
        string_t *function = expr_to_text(expression, style_FUNCTION);
        string_t *notation = expr_to_text(expression, style_LATEX);
        expr_t *roundtrip = native ? expr_from_text(native, NULL) : NULL;
        number_t restored = roundtrip ? expr_eval(roundtrip) : NUM_NAN;
        ok = native && function && notation && string_byte_length(function) && string_byte_length(notation) &&
             roundtrip && num_le(num_abs(num_sub(restored, actual)), tolerance) && ok;
        test_detail_output("native = %s\n        Function = %s\n        TeX = %s",
                           native ? string_c_str(native) : "missing", function ? string_c_str(function) : "missing",
                           notation ? string_c_str(notation) : "missing");
        expr_free(roundtrip);
        string_free(native); string_free(function); string_free(notation);
    }
    string_t *text = num_to_string(actual);
    test_detail_output("actual = %s\n        expected = %s", text ? string_c_str(text) : "unavailable",
                       string_c_str(row->expected));
    string_free(text);
    expr_free(derived); expr_free(primitive); expr_free(reference); expr_free(expression);
    expr_bindings_free(bindings);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "selected inverse parsing, calculus, branches and renderings remain consistent");
}

/* Run selected ordinary inverse cases before expression README output. */
void test_expr_inverse(void)
{
    test_run_database_cases(__FILE__, __LINE__, "expression.inverse", "tests.test_expr_inverse", expression_inverse_row);
}
