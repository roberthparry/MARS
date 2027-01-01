/**
 * @file test_lab_expression_values.c
 * @brief Expression-worksheet inverse values and native calculus-capability checks.
 *
 * Database cases exercise native endpoint evaluation, aliases, supplied bindings, precision and unsupported
 * scalar compositions. Returned numerical values are checked against the public scalar evaluation.
 * Calculus regressions distinguish fixed discrete coefficients from variable-dependent discrete operations.
 * A runnable README transcript is registered separately and runs after ordinary native Lab tests.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "expression-t.h"
#include "lab_presentation.h"
#define MARS_SHARED_LAB_EVALUATE_INTERNAL_ACCESS
#include "internal/lab_evaluate_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_lab_support.h"

static json_t *zero_values_request(const string_t *expression, unsigned precision, unsigned *status)
{
    json_t *payload = json_new_object();
    string_t *route = string_new_with("/eval");
    bool ok = payload && route && lab_eval_put(payload, "expression", json_new_string(expression)) &&
              lab_eval_put(payload, "precision", json_new_number_value(num_create_from_long(precision)));
    json_t *response = ok ? lab_eval_request(route, payload, status) : NULL;
    string_free(route);
    json_free(payload);
    return response;
}

static void zero_values_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t previous = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision + 20);
    unsigned status = 0;
    json_t *response = zero_values_request(row->input, row->precision, &status);
    const char *title = test_lab_text(response, "value_title");
    bool ok = response && status == 200 && test_lab_ok(response, true);
    expr_t *source = expr_from_text(row->input, NULL);
    number_t scalar = source ? expr_eval(source) : NUM_NAN;
    {
        const char *value = test_lab_text(response, "value");
        ok = ok && !*title && !*test_lab_text(response, "value_note");
        if (!strcmp(string_c_str(row->expected), "empty"))
            ok = ok && !*value && num_is_nan(scalar);
        else {
            number_t shown = num_create_from_string(value), difference = num_sub(shown, scalar);
            number_t error = num_abs(difference), quantum = num_pow10(3 - (int)row->precision);
            number_t tolerance = num_mul(num_add(NUM_ONE, num_abs(scalar)), quantum);
            ok = ok && num_is_finite(shown) && num_le(error, tolerance);
            num_destroy(&tolerance);
            num_destroy(&error);
            num_destroy(&difference);
            num_destroy(&shown);
        }
    }
    if (!ok) {
        string_t *text = response ? json_to_string(response) : NULL;
        fmt_print("{text}\n", FMT(text));
        string_free(text);
    }
    test_detail_output("precision = %u digits; value = %s", (unsigned)row->precision, test_lab_text(response, "value"));
    num_destroy(&scalar);
    expr_free(source);
    json_free(response);
    num_set_default_prec_bits(previous);
    TEST_ASSERT_TRUE(ok, "Expression-mode inverse values agree with the scalar API at the selected precision");
}

static void test_lab_expression_zero_values(void)
{
    test_run_database_cases(__FILE__, __LINE__, "mars_lab.expression_zero_values", NULL, zero_values_row);
}

static void calculus_controls_row(const void *data)
{
    const test_database_case_t *row = data;
    unsigned status = 0;
    bool action = string_starts_with(row->expected, "{");
    json_t *expected = action ? json_from_text(row->expected) : NULL;
    json_t *payload = action ? json_from_text(row->input) : NULL;
    string_t *route = action ? string_new_with("/eval") : NULL;
    json_t *response = action ? lab_eval_request(route, payload, &status) :
                               zero_values_request(row->input, row->precision, &status);
    const char *flag = expected ? test_lab_text(expected, "differentiable") : string_c_str(row->expected);
    bool ok = response && status == 200 && test_lab_ok(response, true) &&
              !strcmp(test_lab_text(response, "differentiable"), flag);
    if (action) {
        const char *kind = test_lab_text(expected, "card");
        ok = ok && lab_presentation_adapt(response);
        const json_t *cards = test_lab_member(test_lab_member(response, "presentation"), "calculus");
        const char *expression = test_lab_text(test_lab_member(cards, kind), "expression");
        ok = ok && expected && *expression && strcmp(expression, "NAN") && strcmp(expression, "(null)");
        if (*test_lab_text(expected, "value"))
            ok = ok && !strcmp(test_lab_text(response, "derivative_value"), test_lab_text(expected, "value"));
    }
    if (!ok) {
        string_t *text = response ? json_to_string(response) : NULL;
        fmt_print("{name}: {text}\n", FMT(name, row->name), FMT(text));
        string_free(text);
    }
    json_free(response);
    string_free(route);
    json_free(payload);
    json_free(expected);
    TEST_ASSERT_TRUE(ok, "native calculus controls retain fixed discrete coefficients without accepting discrete variables");
}

static void test_lab_expression_calculus_controls(void)
{
    test_run_database_cases(__FILE__, __LINE__, "mars_lab.expression_calculus_controls", NULL, calculus_controls_row);
}

static void readme_expression_zeta_zero(void)
{
    NUM_SCOPE(scope);
    unsigned status = 0;
    string_t *source = string_new_with("zetainv(0)");
    json_t *response = zero_values_request(source, 17, &status);
    const char *value = test_lab_text(response, "value");
    const char *expected = "0.5 + 14.134725141734694i";
    bool ok = status == 200 && !strcmp(value, expected) && !*test_lab_text(response, "value_note");
    fmt_print("Input: {source} (17 digits)\nValue: {value}\n", FMT(source), FMT(value));
    json_free(response);
    string_free(source);
    TEST_ASSERT_TRUE(ok, "README inverse-zeta zero transcript matches the Expression worksheet's native result");
}

/* Register database-driven value checks with the ordinary native Lab cases. */
void test_lab_expression_value_cases(void)
{
    TEST_RUN_IN_GROUP(test_lab_expression_zero_values, tests, "expression,inverse,values");
    TEST_RUN_IN_GROUP(test_lab_expression_calculus_controls, tests, "expression,calculus,controls");
}

/* Run the documented worksheet transcript after ordinary tests. */
void test_lab_expression_value_readme_cases(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_expression_zeta_zero, readme_examples, "expression,zeta,readme,output");
}
