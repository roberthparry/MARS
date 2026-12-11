/**
 * @file test_lab_expression_values.c
 * @brief Expression-worksheet inverse-image samples and native calculus-capability checks.
 *
 * Database cases exercise native endpoint evaluation, aliases, supplied bindings, precision and unsupported
 * scalar compositions. Returned numerical samples are checked independently against zeta and conjugation.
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

static bool zero_sample_valid(const json_t *response, unsigned precision)
{
    const string_t *value = json_string_value(test_lab_member(response, "value"));
    size_t length = value ? string_byte_length(value) : 0, count = 0;
    string_t *contents = length > 2 && string_c_str(value)[0] == '[' && string_c_str(value)[length - 1] == ']' ?
                         string_substr(value, 1, length - 2) : NULL;
    string_t **parts = contents ? string_split(contents, ",", &count) : NULL;
    bool ok = parts && count == 6;
    number_t roots[6] = {0};
    number_t tolerance = num_pow10(3 - (int)precision);
    for (size_t i = 0; ok && i < count; ++i) {
        roots[i] = num_create_from_text(parts[i]);
        number_t real = num_real_part(roots[i]), imaginary = num_imag_part(roots[i]);
        number_t residual = num_zeta(roots[i]), error = num_abs(residual);
        ok = num_is_finite(roots[i]) && num_gt(real, NUM_ZERO) && num_lt(real, NUM_ONE) &&
             num_le(error, tolerance);
        if (i % 2) {
            number_t expected = num_conj(roots[i - 1]);
            ok = num_eq(roots[i], expected) && ok;
            num_destroy(&expected);
        } else {
            /* Published height intervals distinguish the first three positive-height roots without fixing Re(s). */
            static const long lower[] = {14, 21, 25};
            number_t lo = num_create_from_long(lower[i / 2]), hi = num_create_from_long(lower[i / 2] + 1);
            ok = num_gt(imaginary, lo) && num_lt(imaginary, hi) && ok;
            num_destroy(&hi);
            num_destroy(&lo);
        }
        num_destroy(&error);
        num_destroy(&residual);
        num_destroy(&imaginary);
        num_destroy(&real);
    }
    for (size_t i = 0; i < 6; ++i)
        num_destroy(&roots[i]);
    num_destroy(&tolerance);
    string_split_free(parts, count);
    string_free(contents);
    return ok;
}

static void zero_values_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t previous = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision + 20);
    unsigned status = 0;
    json_t *response = zero_values_request(row->input, row->precision, &status);
    bool sample = !strcmp(string_c_str(row->expected), "sample");
    const char *title = test_lab_text(response, "value_title");
    bool ok = response && status == 200 && test_lab_ok(response, true);
    expr_t *source = expr_from_text(row->input, NULL);
    number_t scalar = source ? expr_eval(source) : NUM_NAN;
    if (sample) {
        number_t inverse = num_zetainv(NUM_ZERO);
        ok = ok && !strcmp(title, "Nontrivial zeroes (sample)") &&
             strstr(test_lab_text(response, "value_note"), "{−2n : n = 1, 2, 3, …}") &&
             strstr(test_lab_text(response, "value_note"), "not the complete set") &&
             !strcmp(test_lab_text(response, "differentiable"), "no") &&
             !strcmp(test_lab_text(response, "plot_available"), "no") &&
             !*test_lab_text(response, "solutions") && !*test_lab_text(response, "root_expression") &&
             strstr(test_lab_text(response, "function"), "zetainv(") &&
             num_is_nan(scalar) && num_is_nan(inverse) && zero_sample_valid(response, row->precision);
        num_destroy(&inverse);
    } else {
        const char *value = test_lab_text(response, "value");
        ok = ok && !*title && !*test_lab_text(response, "value_note");
        if (!strcmp(string_c_str(row->expected), "empty"))
            ok = ok && !*value && num_is_nan(scalar);
        else {
            number_t shown = num_create_from_string(value), difference = num_sub(shown, scalar);
            number_t error = num_abs(difference), tolerance = num_pow10(3 - (int)row->precision);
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
    num_destroy(&scalar);
    expr_free(source);
    json_free(response);
    num_set_default_prec_bits(previous);
    TEST_ASSERT_TRUE(ok, "Expression-mode inverse images provide verified samples without changing scalar evaluation");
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
    const char *expected = "[0.5 + 14.134725141734694i, 0.5 - 14.134725141734694i, "
                           "0.5 + 21.022039638771555i, 0.5 - 21.022039638771555i, "
                           "0.5 + 25.010857580145689i, 0.5 - 25.010857580145689i]";
    bool ok = status == 200 && !strcmp(value, expected) &&
              strstr(test_lab_text(response, "value_note"), "{−2n : n = 1, 2, 3, …}");
    fmt_print("Input: {source} (17 digits)\n{note}\n{title}:\n{value}\n", FMT(source),
              FMT(note, test_lab_text(response, "value_note")),
              FMT(title, test_lab_text(response, "value_title")), FMT(value));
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
