/**
 * @file test_lab_binding_colours.c
 * @brief Database-backed native result binding-role presentation regressions.
 *
 * Runs real sequential worker requests and checks escaped, lossless Expression
 * binding colours and ordinary Function syntax. Inputs and expected binding fragments live in the shared
 * test catalogue; mathematical role boundaries must come from native rendering.
 */
#include <stdio.h>
#include <string.h>

#include "lab_evaluate.h"
#include "lab_presentation.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_lab_support.h"

static bool binding_colour_entry(const json_t *entries, const char *source, const json_t *expected, bool coloured)
{
    /* At most 64 native card variants; this fixture checks the public wire representation. */
    for (size_t i = 0u; i < json_array_size(entries); ++i) {
        const json_t *entry = json_array_get(entries, i);
        if (strcmp(test_lab_text(entry, "source"), source))
            continue;
        const json_t *spans = test_lab_member(entry, "spans");
        string_t *joined = string_new(), *constant = string_new(), *variable = string_new();
        bool ok = joined && constant && variable;
        for (size_t j = 0u; ok && j < json_array_size(spans); ++j) {
            const json_t *span = json_array_get(spans, j);
            const char *text = test_lab_text(span, "text"), *role = test_lab_text(span, "binding");
            ok = !string_append_cstr(joined, text);
            if (!strcmp(role, "constant")) ok = ok && !string_append_cstr(constant, text);
            if (!strcmp(role, "variable")) ok = ok && !string_append_cstr(variable, text);
        }
        const char *want_const = test_lab_text(expected, "constant"), *want_var = test_lab_text(expected, "variable");
        ok = ok && !strcmp(string_c_str(joined), source) && !strchr(source, 27) &&
             (!coloured || !*want_const || (string_find(constant, want_const) >= 0 &&
                              strstr(test_lab_text(entry, "html"), "binding-token-constant"))) &&
             (!coloured || !*want_var || (string_find(variable, want_var) >= 0 &&
                            strstr(test_lab_text(entry, "html"), "binding-token-variable"))) &&
             !strstr(test_lab_text(entry, "html"), "<img");
        if (!coloured)
            ok = ok && !string_byte_length(constant) && !string_byte_length(variable) &&
                 !strstr(test_lab_text(entry, "html"), "binding-token-") &&
                 strstr(test_lab_text(entry, "html"), "function-token-keyword") &&
                 (!*want_const || strstr(source, want_const)) && (!*want_var || strstr(source, want_var));
        if (!ok)
            printf("source: %s\nconstant: %s\nvariable: %s\nhtml: %s\n", source, string_c_str(constant),
                   string_c_str(variable), test_lab_text(entry, "html"));
        string_free(joined);
        string_free(constant);
        string_free(variable);
        return ok;
    }
    return false;
}

static void binding_colour_request_row(const void *data)
{
    const test_database_case_t *row = data;
    json_t *input = json_from_text(row->input), *expected = json_from_text(row->expected);
    string_t *path = string_new_with(test_lab_text(input, "route"));
    unsigned status = 0u;
    json_t *result = path ? lab_eval_request(path, test_lab_member(input, "payload"), &status) : NULL;
    bool ok = input && expected && status == 200u && test_lab_ok(result, true) && lab_presentation_adapt(result);
    const json_t *presentation = test_lab_member(result, "presentation");
    const char *expression = test_lab_text(result, "display_expression");
    const char *function = test_lab_text(result, "display_function");
    if (!*expression) expression = test_lab_text(result, "equation");
    if (!*expression) expression = test_lab_text(result, "expression");
    if (!*function) function = test_lab_text(result, "function");
    const json_t *expected_function = test_lab_member(expected, "function");
    ok = ok && binding_colour_entry(test_lab_member(presentation, "matrix_headings"), expression, expected, true) &&
         binding_colour_entry(test_lab_member(presentation, "function_syntax"), function,
                              expected_function ? expected_function : expected, false);
    const char *layout = test_lab_text(result, "display_expression_pretty");
    if (ok && *layout)
        ok = binding_colour_entry(test_lab_member(presentation, "matrix_headings"), layout, expected, true);
    if (!ok) {
        string_t *dump = result ? json_to_string(result) : NULL;
        printf("%s: HTTP %u; %s\n", string_c_str(row->name), status, dump ? string_c_str(dump) : "no result");
        string_free(dump);
    }
    json_free(result);
    string_free(path);
    json_free(expected);
    json_free(input);
    TEST_ASSERT_TRUE(ok, "Expression bindings use role colours while Function cards retain ordinary syntax and exact source");
}

static void test_lab_binding_colours(void)
{
    test_run_database_cases(__FILE__, __LINE__, "mars_lab.binding_colours", NULL, binding_colour_request_row);
}

/* Register native binding-role cases before README programmes. */
void test_lab_binding_colour_cases(void)
{
    TEST_RUN_IN_GROUP(test_lab_binding_colours, tests, "expression,presentation,colours");
}
