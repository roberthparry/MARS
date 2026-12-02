/**
 * @file test_expr_random.c
 * @brief Scripted full-precision sampling, binding stability and calculus regressions.
 *
 * SQL rows supply native sources and exact sequences of binary random fractions. The random-source fixture
 * checks one draw per parsed occurrence and catches redraws during evaluation, cloning or style rendering.
 * Constant calculus and invalid arguments use the ordinary native expression machinery.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>

#include "format-t.h"
#include "json-t.h"
#include "string-t.h"
#include "expression-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_random.h"
#include "test_expr.h"

static bool random_values_identical(number_t left, number_t right)
{
    number_t difference = num_sub(left, right);
    bool identical = num_is_zero(difference);
    num_destroy(&difference);
    return identical;
}

static void random_expression_row(const void *data)
{
    const test_database_case_t *row = data;
    json_t *fixture = json_from_text(row->input);
    const json_t *draws = json_array_get(fixture, 1);
    const string_t *source = json_string_value(json_array_get(fixture, 0));
    size_t count = json_array_size(draws), bits = row->precision, saved = num_get_default_prec_bits();
    size_t limbs_per_draw = (bits - 1) / GMP_NUMB_BITS + 1;
    mp_limb_t *stream = calloc((count ? count : 1) * limbs_per_draw, sizeof *stream);
    bool valid = fixture && source && stream && bits >= 2 && bits <= 4096 && count <= 8;
    TEST_ASSERT_TRUE(valid, "scripted random expression fixture is valid");
    if (!valid) {
        free(stream);
        json_free(fixture);
        return;
    }
    for (size_t i = 0; i < count; ++i) {
        long quarter = strtol(string_c_str(json_number_text(json_array_get(draws, i))), NULL, 10);
        if (quarter == 5) {
            memset(stream + i * limbs_per_draw, 0xa5, limbs_per_draw * sizeof *stream);
        } else if (quarter == 6) {
            for (size_t place = bits - 5; place < bits; ++place)
                stream[i * limbs_per_draw + place / GMP_NUMB_BITS] |= (mp_limb_t)1 << (place % GMP_NUMB_BITS);
        } else if (quarter == 4) {
            stream[i * limbs_per_draw] = 1;
        } else {
            for (unsigned bit = 0; bit < 2; ++bit) {
                size_t place = bits - 2 + bit;
                if (quarter & (1L << bit))
                    stream[i * limbs_per_draw + place / GMP_NUMB_BITS] |= (mp_limb_t)1 << (place % GMP_NUMB_BITS);
            }
        }
    }
    num_set_default_prec_bits(bits);
    test_random_begin(stream, count * limbs_per_draw * sizeof *stream);
    expr_bindings_t *bindings = NULL;
    expr_t *expression = expr_from_text(source, &bindings);
    bool reject = string_view_equals_literal(string_view_all(row->expected), "invalid");
    bool unbound = string_view_equals_literal(string_view_all(row->expected), "unbound");
    bool ok = reject ? expression == NULL : expression != NULL;
    if (!reject && expression) {
        expr_t *reference = unbound ? NULL : expr_from_text(row->expected, NULL);
        number_t want = reference ? expr_eval(reference) : NUM_NAN;
        number_t first = expr_eval(expression), second = expr_eval(expression);
        expr_t *copy = expr_clone(expression);
        number_t cloned = copy ? expr_eval(copy) : NUM_NAN;
        ok = ok && (unbound ? expr_bindings_get(bindings, "x") && num_is_nan(first) &&
                              num_is_nan(second) && num_is_nan(cloned)
                            : reference && random_values_identical(first, want) &&
                              random_values_identical(second, want) && random_values_identical(cloned, want));
        if (!unbound) {
            num_set_default_prec_bits(bits + 37);
            number_t raised = expr_eval(expression);
            ok = ok && random_values_identical(raised, want);
            num_destroy(&raised);
            num_set_default_prec_bits(bits);
        }
        const style_t styles[] = {style_EXPRESSION, style_FUNCTION, style_LATEX};
        for (size_t i = 0; i < sizeof styles / sizeof *styles; ++i) {
            string_t *text = expr_to_text(expression, styles[i]);
            ok = ok && text && string_byte_length(text);
            if (styles[i] != style_FUNCTION)
                ok = ok && string_find(text, "rand(") < 0 && string_find(text, "random(") < 0;
            const string_t *function_fragment = json_string_value(json_array_get(fixture, 3));
            if (styles[i] == style_FUNCTION && function_fragment)
                ok = ok && string_find_string(text, function_fragment) >= 0;
            if (styles[i] == style_FUNCTION && function_fragment &&
                (!text || string_find_string(text, function_fragment) < 0))
                fmt_print("Function source: {text}; required fragment: {function_fragment}\n",
                          FMT(text), FMT(function_fragment));
            string_free(text);
        }
        const string_t *replay_expected = json_string_value(json_array_get(fixture, 4));
        if (replay_expected) {
            string_t *body = expr_to_function_body_text(expression);
            expr_bindings_t *replay_bindings = NULL;
            expr_t *replayed = body ? expr_from_function_body_text(body, &replay_bindings) : NULL;
            for (size_t i = 0; i < expr_bindings_count(bindings); ++i) {
                const char *name = expr_bindings_name_at(bindings, i);
                expr_t *target = expr_bindings_get(replay_bindings, name);
                number_t value = expr_eval(expr_bindings_get(bindings, name));
                if (target)
                    expr_set_val(target, value);
                num_destroy(&value);
            }
            number_t replayed_value = replayed ? expr_eval(replayed) : NUM_NAN;
            number_t replay_want = num_create_from_text(replay_expected);
            ok = ok && replayed && random_values_identical(replayed_value, replay_want);
            num_destroy(&replay_want);
            num_destroy(&replayed_value);
            expr_free(replayed);
            expr_bindings_free(replay_bindings);
            string_free(body);
        }
        const string_t *function_fragment = json_string_value(json_array_get(fixture, 3));
        if (function_fragment) {
            expr_t *simplified = expr_simplify(expression);
            string_t *simplified_function = simplified ? expr_to_text(simplified, style_FUNCTION) : NULL;
            ok = ok && simplified_function && string_find_string(simplified_function, function_fragment) >= 0;
            if (!simplified_function || string_find_string(simplified_function, function_fragment) < 0)
                fmt_print("Simplified Function source: {simplified_function}; required fragment: {function_fragment}\n",
                          FMT(simplified_function), FMT(function_fragment));
            expr_t *beautified = expr_beautify(simplified);
            string_t *beautified_function = beautified ? expr_to_text(beautified, style_FUNCTION) : NULL;
            ok = ok && beautified_function && string_find_string(beautified_function, function_fragment) >= 0;
            if (!beautified_function || string_find_string(beautified_function, function_fragment) < 0)
                fmt_print("Beautified Function source: {beautified_function}; required fragment: {function_fragment}\n",
                          FMT(beautified_function), FMT(function_fragment));
            string_free(beautified_function);
            expr_free(beautified);
            string_free(simplified_function);
            expr_free(simplified);
        }
        bool require_precision = false;
        json_bool_value(json_array_get(fixture, 2), &require_precision);
        if (require_precision)
            ok = ok && num_get_prec_bits(first) == bits;
        if (!ok)
            fmt_print("Random case {name}: actual {first}; expected {want}; precision {precision}; requested {bits}\n",
                      FMT(name, row->name), FMT(first), FMT(want), FMT(precision, num_get_prec_bits(first)), FMT(bits));
        num_destroy(&cloned);
        num_destroy(&second);
        num_destroy(&first);
        num_destroy(&want);
        expr_free(copy);
        expr_free(reference);
    }
    size_t consumed = test_random_end();
    if (consumed != count * limbs_per_draw * sizeof *stream)
        fmt_print("Random case {name}: consumed {consumed} bytes; expected {expected}\n", FMT(name, row->name),
                  FMT(consumed), FMT(expected, count * limbs_per_draw * sizeof *stream));
    ok = ok && consumed == count * limbs_per_draw * sizeof *stream;
    TEST_ASSERT_TRUE(ok, "native random calls sample once at full precision and remain stable in bindings and cards");
    expr_free(expression);
    expr_bindings_free(bindings);
    num_set_default_prec_bits(saved);
    free(stream);
    json_free(fixture);
}

/* Run SQL-authored sampling cases before the README programmes. */
void test_expr_random(void)
{
    unsigned char unused = 0;
    test_random_begin(&unused, 0);
    test_random_fail_init(true);
    expr_t *failed = expr_from_string("rand()", NULL);
    size_t consumed = test_random_end();
    TEST_ASSERT_TRUE(!failed && consumed == 0, "random source failure rejects construction without retaining sampling state");
    expr_free(failed);
    test_run_database_cases(__FILE__, __LINE__, "expression.random", "tests.test_expr_random", random_expression_row);
}
