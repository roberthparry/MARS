/**
 * @file test_calculator.c
 * @brief Headless SQL-driven numeric calculator regressions and stateful ownership checks.
 *
 * Covers precedence, function dispatch, RPN operand order and error recovery independently of GTK. SQL owns
 * mathematical input/expected data; C retains stateful memory, undo, precision and cancellation fixtures.
 * The shared harness records inputs, expectations and timing, with the documented README example last.
 */
#include <math.h>
#ifdef MARS_BENCHMARK_REFERENCES
#include <mpfr.h>
#endif

#include <stdlib.h>
#include <string.h>

#include "computation-t.h"
#include "format-t.h"
#include "mars_precision.h"
#include "calc_engine.h"
#include "calc_functions.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_core_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_keypad_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_layout_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_key_families_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_constants_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_replay_internal.h"
#include "test_harness.h"
#include "test_database.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_test_internal.h"
#include "test_calc_preferences.h"
#include "test_calc_fractions.h"
#include "test_calc_precision.h"
#include "test_calc_replay.h"
#include "test_calc_replay_model.h"
#include "test_calc_storage.h"
#include "test_calc_angles.h"
#include "test_calc_guide.h"
#include "test_calc_session.h"
#include "test_calc_history.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static bool test_calculator_script(calc_t *calculator, const char *input)
{
    calc_set_mode(calculator, CALC_RPN);
    const char *cursor = input;
    while (*cursor) {
        const char *end = strchr(cursor, ' ');
        size_t length = end ? (size_t)(end - cursor) : strlen(cursor);
        string_t *token = string_new();
        string_append_bytes(token, cursor, length);
        const char *text = string_c_str(token);
        char function[64];
        unsigned count;
        bool counted = *text != '=' && *text != '@' && strchr(text, ':') &&
                       fmt_scan(token, "{function}:{count}", SCAN(function), SCAN(count));
        bool ok = *text == '=' ? calc_enter(calculator, text + 1) :
                  *text == '@' ? calc_action(calculator, text + 1) :
                  counted ? calc_apply_n(calculator, function, count, "") : calc_apply(calculator, text, "");
        string_free(token);
        if (!ok)
            return false;
        cursor += length;
        if (*cursor)
            ++cursor;
    }
    return true;
}

static bool test_calculator_close(number_t actual, number_t expected)
{
    number_t difference = num_sub(actual, expected), error = num_abs(difference);
    number_t tolerance = num_create_from_string("1e-65");
    bool ok = num_is_finite(actual) && num_is_finite(expected) && num_le(error, tolerance);
    num_destroy(&tolerance);
    num_destroy(&error);
    num_destroy(&difference);
    return ok;
}

static bool test_calculator_exact(number_t value)
{
    if (num_is_exact(value))
        return true;
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool exact = num_is_exact(real) && num_is_exact(imaginary);
    num_destroy(&imaginary);
    num_destroy(&real);
    return exact;
}

static void test_calculator_case(const void *data)
{
    const test_database_case_t *row = data;
    calc_t *calculator = calc_new();
    const char *operation = string_c_str(row->operation), *input = string_c_str(row->input);
    bool script = !strcmp(operation, "rpn") || !strcmp(operation, "rpn_degrees") || !strcmp(operation, "rpn_exact");
    bool reject = !strcmp(operation, "reject") || !strcmp(operation, "reject_degrees");
    bool configured = calculator && calc_set_precision(calculator, mars_precision_bits(row->precision, 1));
    if (!strcmp(operation, "degrees") || !strcmp(operation, "rpn_degrees") ||
        !strcmp(operation, "exact_degrees") || !strcmp(operation, "reject_degrees"))
        configured = calc_set_angle_mode(calculator, CALC_DEGREES) && configured;
    bool ok = configured && (script ? test_calculator_script(calculator, input) : calc_enter(calculator, input));
    if (ok && !strncmp(operation, "answer:", 7)) {
        number_t answer = calc_result(calculator);
        bool real = num_is_real(answer);
        string_t *dms = real ? calc_result_dms_text(calculator, 6) : NULL;
        const calc_function_t *function = calc_function_find(operation + 7);
        ok = (!real || dms) && function && calc_apply_answer(calculator, function->name, function->minimum_arity);
        num_destroy(&answer);
        string_free(dms);
    }
    if (ok && !strcmp(operation, "roundtrip")) {
        number_t original = calc_result(calculator);
        string_t *copy = calc_result_input_text(calculator);
        ok = copy && calc_enter(calculator, string_c_str(copy));
        number_t pasted = calc_result(calculator);
        ok = num_eq(original, pasted) && ok;
        num_destroy(&pasted);
        string_free(copy);
        num_destroy(&original);
    }
    if (reject) {
        TEST_ASSERT_TRUE(!ok && *calc_error(calculator), "unsupported or invalid numeric input is rejected");
    } else {
        number_t actual = calc_result(calculator), expected = num_create_from_text(row->expected);
        if (!strcmp(operation, "exact_degrees"))
            ok = num_is_exact(actual) && ok;
        if (!strcmp(operation, "exact") || !strcmp(operation, "rpn_exact")) {
            string_t *shown = calc_result_present(calculator, CALC_FRACTION);
            calc_t *pasted = calc_new();
            bool parsed = shown && calc_set_precision(pasted, calc_precision(calculator)) &&
                          calc_enter(pasted, string_c_str(shown));
            number_t copy = calc_result(pasted);
            ok = test_calculator_exact(actual) && parsed && test_calculator_exact(copy) && num_eq(actual, copy) && ok;
            num_destroy(&copy);
            calc_free(pasted);
            string_free(shown);
        }
        string_t *actual_text = num_to_string(actual), *expected_text = num_to_string(expected);
        test_detail_output("  actual = %s\n        expected = %s",
                           actual_text ? string_c_str(actual_text) : "invalid",
                           expected_text ? string_c_str(expected_text) : "invalid");
        TEST_ASSERT_TRUE(ok && test_calculator_close(actual, expected), "calculator result matches independent SQL expectation");
        string_free(expected_text);
        string_free(actual_text);
        num_destroy(&expected);
        num_destroy(&actual);
    }
    calc_free(calculator);
}

static void test_calculator_cases(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator", "tests.test_calculator_cases", test_calculator_case);
}

typedef struct {
    calc_t *calculator;
    const char *input;
    bool script;
} indexed_zeta_request_t;

static bool test_calculator_indexed_work(void *context)
{
    indexed_zeta_request_t *request = context;
    return request->script ? test_calculator_script(request->calculator, request->input) :
                             calc_enter(request->calculator, request->input);
}

static void test_calculator_indexed_row(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    unsigned bits = row->precision, working = bits + CALC_GUARD_BITS;
    calc_t *calculator = calc_new();
    bool setup = calculator && calc_set_precision(calculator, bits);
    indexed_zeta_request_t request = {calculator, string_c_str(row->input),
                                     !strcmp(string_c_str(row->operation), "rpn")};
    computation_options_t options = {.work_limit = CALC_OPERATION_WORK_LIMIT, .timeout_ms = 10000};
    computation_t *control = computation_new(&options);
    bool ok = setup && control && computation_run(control, test_calculator_indexed_work, &request) &&
              computation_complete(control);
    number_t actual = calculator ? calc_result(calculator) : NUM_NAN;
    num_set_default_prec_bits(working + 128);
    number_t expected = num_create_from_text(row->expected);
    number_t wider = num_is_finite(actual) ? num_const_prec(actual, working + 128) : NUM_NAN;
    number_t residual = num_is_finite(wider) ? num_zeta(wider) : NUM_NAN;
    number_t tolerance = num_ldexp(NUM_ONE, 16 - (long)working);
    if (num_is_finite(residual) && num_gt(num_abs(residual), tolerance)) {
        /* Propagate a large root's relative rounding step through its local slope. */
        number_t slope = num_zetap(wider);
        number_t rounding = num_mul(num_ldexp(NUM_ONE, 2 - (long)working),
            num_mul(num_add(NUM_ONE, num_abs(actual)), num_add(NUM_ONE, num_abs(slope))));
        if (num_is_finite(rounding) && num_gt(rounding, tolerance)) tolerance = rounding;
    }
    ok = num_is_finite(actual) && num_get_prec_bits(actual) == working &&
         num_le(num_abs(num_sub(actual, expected)), num_create_from_string("1e-28")) &&
         num_le(num_abs(residual), tolerance) && ok;
    if (request.script) ok = calc_depth(calculator) == 1 && ok;
    test_detail_output("display = %u bits; result = %zu bits; work = %llu; finite = %d",
                       bits, num_get_prec_bits(actual), (unsigned long long)computation_work_used(control),
                       num_is_finite(actual));
    computation_free(control);
    calc_free(calculator);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "indexed zeta retains its ordinal and guarded precision within the desktop work and time limits");
}

static void test_calculator_indexed_zeta(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.indexed_zeta",
                            "tests.test_calculator_indexed_zeta", test_calculator_indexed_row);
}

static void test_calculator_clipboard_case(const void *data)
{
    const test_database_case_t *row = data;
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, mars_precision_bits(row->precision, 1)) &&
              calc_enter(calculator, string_c_str(row->input));
    number_t original = calc_result(calculator);
    string_t *copy = ok ? calc_result_input_text(calculator) : NULL;
    bool roundtrip = !strcmp(string_c_str(row->operation), "roundtrip");
    bool style = copy && !strpbrk(string_c_str(copy), "()*") &&
                 (roundtrip || !string_compare(copy, row->expected));
    ok = style && calc_enter(calculator, string_c_str(copy)) && ok;
    number_t pasted = calc_result(calculator);
    test_detail_output("clipboard = %s", copy ? string_c_str(copy) : "unavailable");
    TEST_ASSERT_TRUE(ok && num_eq(original, pasted), "readable clipboard text pastes back with the complete value");
    num_destroy(&pasted);
    string_free(copy);
    num_destroy(&original);
    calc_free(calculator);
}

static void test_calculator_clipboard(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.clipboard", "tests.test_calculator_clipboard",
                            test_calculator_clipboard_case);
}

static bool test_calculator_replay_execute(calc_t *calculator, const test_database_case_t *row)
{
    const char *operation = string_c_str(row->operation);
    bool script = !strcmp(operation, "rpn") || !strcmp(operation, "rpn_degrees") || !strcmp(operation, "rpn_exact");
    bool degrees = !strcmp(operation, "degrees") || !strcmp(operation, "rpn_degrees") ||
                   !strcmp(operation, "exact_degrees") || !strcmp(operation, "reject_degrees");
    if (degrees && !calc_set_angle_mode(calculator, CALC_DEGREES))
        return false;
    bool ok = script ? test_calculator_script(calculator, string_c_str(row->input)) :
                       calc_enter(calculator, string_c_str(row->input));
    if (ok && !strncmp(operation, "answer:", 7)) {
        const calc_function_t *function = calc_function_find(operation + 7);
        ok = function && calc_apply_answer(calculator, function->name, function->minimum_arity);
    }
    return ok;
}

static void test_calculator_replay_catalogue_case(const void *data)
{
    const test_database_case_t *row = data;
    const char *operation = string_c_str(row->operation);
    bool reject = !strncmp(operation, "reject", 6);
    calc_t *calculator = calc_new(), *reference = calc_new();
    unsigned bits = mars_precision_bits(row->precision, 1), high = bits + 128;
    bool ok = calculator && reference && calc_set_precision(calculator, bits);
    bool entered = ok && test_calculator_replay_execute(calculator, row);
    size_t instructions = calculator ? calc_replay_count(calc_test_replay(calculator)) : 0;
    string_t *code = calculator ? calc_replay_encode(calc_test_replay(calculator)) : NULL;
    calc_replay_t *reloaded = code ? calc_replay_decode(code) : NULL;
    ok = reloaded && calc_replay_count(reloaded) == instructions && ok;
    if (reloaded && !calc_test_replace_replay(calculator, reloaded, false)) {
        calc_replay_free(reloaded);
        ok = false;
    }
    test_detail_output("RPN instructions = %zu; saved code = %zu bytes", instructions, string_byte_length(code));
    string_free(code);
    if (reject) {
        ok = ok && !entered && !calc_depth(calculator) && !calc_replay_count(calc_test_replay(calculator)) &&
             !calc_test_state(calculator).has_result && !calc_test_state(calculator).undo_count;
    } else if (strstr(string_c_str(row->input), "rand")) {
        ok = entered && calc_set_precision(calculator, high);
        number_t before = calc_result(calculator);
        ok = calc_set_precision(calculator, high + 1) && calc_set_precision(calculator, high) && ok;
        number_t after = calc_result(calculator);
        ok = num_eq(before, after) && ok;
        num_destroy(&after);
        num_destroy(&before);
    } else {
        ok = entered && calc_set_precision(calculator, high) && calc_set_precision(reference, high) &&
             test_calculator_replay_execute(reference, row);
        number_t actual = calc_result(calculator), expected = calc_result(reference);
        ok = num_is_finite(actual) && num_eq(actual, expected) && calc_depth(calculator) == calc_depth(reference) && ok;
        num_destroy(&expected);
        num_destroy(&actual);
        for (size_t i = 0; ok && i < calc_depth(calculator); ++i) {
            actual = calc_stack_value(calculator, i);
            expected = calc_stack_value(reference, i);
            ok = num_eq(actual, expected);
            num_destroy(&expected);
            num_destroy(&actual);
        }
    }
    calc_free(reference);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "saved RPN code reloads and replays identically to fresh higher-precision execution; "
                         "rejected input records nothing");
}

static void test_calculator_replay_catalogue(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.replay_catalogue", "tests.test_calculator_replay_catalogue",
                            test_calculator_replay_catalogue_case);
}

static void test_calculator_postfix_case(const void *data)
{
    const test_database_case_t *row = data;
    const char *script = string_c_str(row->operation);
    bool degrees = !strncmp(script, "degrees:", 8);
    if (degrees)
        script += 8;
    calc_t *infix = calc_new(), *rpn = calc_new();
    bool ok = infix && rpn && calc_set_angle_mode(infix, degrees ? CALC_DEGREES : CALC_RADIANS) &&
              calc_set_angle_mode(rpn, degrees ? CALC_DEGREES : CALC_RADIANS) &&
              calc_enter(infix, string_c_str(row->input)) && test_calculator_script(rpn, script);
    string_t *left = calc_replay_encode(calc_test_replay(infix)), *right = calc_replay_encode(calc_test_replay(rpn));
    number_t first = calc_result(infix), second = calc_result(rpn), expected = num_create_from_text(row->expected);
    ok = left && right && !string_compare(left, right) && num_eq(first, second) &&
         test_calculator_close(first, expected) && calc_set_precision(infix, 1024) && calc_set_precision(rpn, 1024) && ok;
    number_t raised_first = calc_result(infix), raised_second = calc_result(rpn);
    ok = num_eq(raised_first, raised_second) && ok;
    num_destroy(&raised_second);
    num_destroy(&raised_first);
    num_destroy(&expected);
    num_destroy(&second);
    num_destroy(&first);
    string_free(right);
    string_free(left);
    calc_free(rpn);
    calc_free(infix);
    TEST_ASSERT_TRUE(ok, "equivalent Infix and RPN entries emit byte-identical postfix instructions and share one replay engine");
}

static void test_calculator_postfix(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.postfix", "tests.test_calculator_postfix",
                            test_calculator_postfix_case);
}

static void test_calculator_presentation_case(const void *data)
{
    const test_database_case_t *row = data;
    const char *operation = string_c_str(row->operation);
    bool grid = !strncmp(operation, "grid_", 5);
    if (grid) operation += 5;
    calc_presentation_t view = operation[0] == 'f' ? CALC_FRACTION : operation[0] == 'p' ? CALC_PERCENT :
                               strlen(operation) == 3 ? CALC_DMS : CALC_DECIMAL;
    static const char *const names[CALC_PRESENTATION_COUNT] = {
        [CALC_DECIMAL ] = "decimal",
        [CALC_FRACTION] = "fraction",
        [CALC_PERCENT ] = "percent",
        [CALC_DMS     ] = "dms"
    };
    calc_t *calculator = calc_new();
    bool ok = !strcmp(operation, names[view]) && calc_set_precision(calculator, mars_precision_bits(row->precision, 1)) &&
              calc_enter(calculator, string_c_str(row->input));
    number_t value = calc_result(calculator);
    string_t *text = ok ? (grid ? calc_value_grid_text(value, calc_precision(calculator), view == CALC_FRACTION, NULL) :
                                calc_result_present(calculator, view)) : NULL;
    num_destroy(&value);
    bool has_expected = grid || string_byte_length(row->expected);
    bool expected = has_expected ? text && !string_compare(text, row->expected) : text == NULL;
    test_detail_output("actual = %s\n        expected = %s", text ? string_c_str(text) : "unavailable",
                        has_expected ? string_c_str(row->expected) : "unavailable");
    TEST_ASSERT_TRUE(ok && expected, "answer presentation matches the independent decimal, fraction and percent transcript");
    string_free(text);
    calc_free(calculator);
}

static void test_calculator_presentations(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.presentations", "tests.test_calculator_presentations",
                            test_calculator_presentation_case);
}

static void test_calculator_presentation_state(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 512) && calc_enter(calculator, "0.355");
    number_t original = calc_result(calculator);
    string_t *before = calc_result_input_text(calculator);
    for (unsigned repeat = 0; repeat < 4; ++repeat) {
        for (unsigned view = 0; view < CALC_PRESENTATION_COUNT; ++view) {
            string_t *text = calc_result_present(calculator, (calc_presentation_t)view);
            ok = text && calc_depth(calculator) == 1 && num_get_default_prec_bits() == saved && ok;
            string_free(text);
        }
    }
    string_t *percent = calc_result_present(calculator, CALC_PERCENT), *after = calc_result_input_text(calculator);
    number_t retained = calc_result(calculator);
    ok = percent && !strcmp(string_c_str(percent), "35.5%") && before && after && !string_compare(before, after) &&
         num_eq(original, retained) && num_get_prec_bits(retained) == 512 + CALC_GUARD_BITS &&
         !calc_result_present(calculator, CALC_PRESENTATION_COUNT) && !calc_value_text(NUM_ONE, 52) &&
         calc_action(calculator, "undo") && calc_depth(calculator) == 0 && ok;
    string_free(after);
    string_free(percent);
    string_free(before);
    num_destroy(&retained);
    num_destroy(&original);
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_set_precision(calculator, 2048) && calc_enter(calculator, "1/3") && ok;
    string_t *decimal = calc_result_text(calculator), *fraction = calc_result_present(calculator, CALC_FRACTION);
    number_t exact = calc_result(calculator), third = num_create_from_frac(1, 3);
    ok = decimal && string_byte_length(decimal) > 600 && !strncmp(string_c_str(decimal), "0.", 2) &&
         strspn(string_c_str(decimal) + 2, "3") >= 600 && fraction && !strcmp(string_c_str(fraction), "⅓") &&
         num_is_exact(exact) && num_eq(exact, third) && num_get_default_prec_bits() == saved && ok;
    TEST_ASSERT_TRUE(ok, "presentation changes preserve exact values, stored precision, clipboard, stack and undo history");
    num_destroy(&third);
    num_destroy(&exact);
    string_free(fraction);
    string_free(decimal);
    calc_free(calculator);
}

static void test_calculator_catalogue(void)
{
    bool ok = calc_function_count() >= 185 && !calc_function_find(NULL) && !calc_function_find("unknown_function") &&
              !calc_function_find("gamma_") && !calc_function_at(calc_function_count()) &&
              !calc_function_canonical(NULL) && !calc_function_canonical("unknown_function") &&
              calc_function_index(NULL) == SIZE_MAX && calc_function_index("unknown_function") == SIZE_MAX &&
              !calc_keypad_has_function(NULL);
    for (size_t i = 0; i < calc_function_count(); ++i) {
        const calc_function_t *function = calc_function_at(i);
        ok = function && calc_function_find(function->name) == function && calc_function_index(function->name) == i &&
             *function->category && function->description && *function->description &&
             *function->signature && function->minimum_arity <= function->maximum_arity &&
             function->maximum_arity <= CALC_STACK_LIMIT && calc_function_canonical(function->name) &&
             calc_function_canonical(calc_function_canonical(function->name)->name) ==
                 calc_function_canonical(function->name) && ok;
        if (i)
            ok = strcmp(calc_function_at(i - 1)->name, function->name) < 0 && ok;
        /* Independently derive membership from the real descriptors to catch stale generated bits or aliases. */
        bool reachable = false;
        const calc_function_t *canonical = calc_function_canonical(function->name);
        size_t key_count = 0;
        const calc_key_t *keys = calc_keypad_keys(&key_count);
        for (size_t key = 0; key < key_count; ++key)
            if (keys[key].kind == CALC_KEY_OPERATION || keys[key].kind == CALC_KEY_PERCENT)
                reachable = reachable || canonical == calc_function_canonical(keys[key].operation);
        for (unsigned mode = 0; mode < 4; ++mode)
            for (unsigned key = 0; key < CALC_TRIG_KEYS; ++key)
                reachable = reachable || canonical == calc_function_canonical(calc_keypad_trig(mode, key)->operation);
        ok = calc_keypad_has_function(function->name) == reachable && ok;
    }
    ok = !calc_keypad_trig(4, 0) && !calc_keypad_trig(0, CALC_TRIG_KEYS) && ok;
    TEST_ASSERT_TRUE(ok, "every immutable catalogue name is discoverable and reachable through the compact perfect hash");
}

static void test_calculator_alias_case(const void *data)
{
    const test_database_case_t *row = data;
    if (!strcmp(string_c_str(row->operation), "keypad")) {
        bool expected = !strcmp(string_c_str(row->expected), "yes");
        TEST_ASSERT_TRUE(calc_keypad_has_function(string_c_str(row->input)) == expected,
                         "static keypad membership includes aliases and excludes unrelated functions and entry keys");
        return;
    }
    const calc_function_t *first = calc_function_canonical(string_c_str(row->input));
    const calc_function_t *second = calc_function_canonical(string_c_str(row->expected));
    bool same = !strcmp(string_c_str(row->operation), "same");
    TEST_ASSERT_TRUE(first && second && (first == second) == same,
                     "canonical aliases share one operation while distinct mathematical functions remain separate");
}

static void test_calculator_function_aliases(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.functions", "tests.test_calculator_function_aliases",
                            test_calculator_alias_case);
}

static void test_calculator_keypad_modes(void)
{
    size_t count = 0;
    const calc_key_t *keys = calc_keypad_keys(&count);
    bool ok = count == 36 && !calc_keypad_key(count, false) && !calc_keypad_key(count, true);
    for (size_t i = 0; i < count; ++i) {
        const calc_key_t *rpn = calc_keypad_key(i, true);
        ok = calc_keypad_key(i, false) == &keys[i] && rpn && ok;
        if (i == 3 || i == 4)
            ok = rpn->kind == CALC_KEY_CONTROL && !strcmp(rpn->operation, i == 3 ? "roll_down" : "roll_up") &&
                 !strcmp(rpn->label, i == 3 ? "Roll ↓" : "Roll ↑") &&
                 keys[i].kind == CALC_KEY_INPUT && !strcmp(keys[i].operation, i == 3 ? "(" : ")") && ok;
        else if (i == 5)
            ok = rpn->kind == CALC_KEY_OPERATION && !strcmp(rpn->operation, "^") &&
                 !strcmp(rpn->label, "yˣ") && !strcmp(keys[i].label, "xʸ") && ok;
        else
            ok = rpn == &keys[i] && ok;
    }
    const calc_key_t *infix = calc_keypad_answer(false), *rpn = calc_keypad_answer(true);
    ok = infix->kind == CALC_KEY_CONSTANT && !strcmp(infix->operation, "ans") &&
         rpn->kind == CALC_KEY_CONTROL && !strcmp(rpn->operation, "dup") && !strcmp(rpn->label, "Dup") && ok;
    TEST_ASSERT_TRUE(ok, "entry modes select stack controls, power labels and Infix syntax with matching operand order");
}

static void test_calculator_layout_case(const void *data)
{
    const test_database_case_t *row = data;
    unsigned width, height;
    calc_keypad_plan_t previous, expected;
    bool parsed = fmt_scan(row->input, "{width} {height} {left} {top}", SCAN(width), SCAN(height),
                             SCAN(left, previous.left_columns), SCAN(top, previous.top_rows)) &&
                  fmt_scan(row->expected, "{left} {top}",
                             SCAN(left, expected.left_columns), SCAN(top, expected.top_rows));
    calc_keypad_plan_t plan = parsed ? calc_keypad_plan(width, height, previous) : (calc_keypad_plan_t){0};
    test_detail_output("left columns=%u; upper rows=%u", plan.left_columns, plan.top_rows);
    TEST_ASSERT_TRUE(parsed && plan.left_columns == expected.left_columns && plan.top_rows == expected.top_rows,
                     "layout fits both dimensions, prioritises functions and retains stable arrangements near boundaries");
}

static void test_calculator_layout(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.layout", "tests.test_calculator_layout",
                            test_calculator_layout_case);
}

static void test_calculator_phone_case(const void *data)
{
    const test_database_case_t *row = data;
    unsigned width, minimum, expected;
    bool parsed = fmt_scan(row->input, "{width} {minimum}", SCAN(width), SCAN(minimum)) &&
                  fmt_scan(row->expected, "{columns}", SCAN(columns, expected));
    unsigned columns = parsed ? calc_keypad_phone_columns(width, minimum) : 0;
    test_detail_output("phone columns=%u", columns);
    TEST_ASSERT_TRUE(parsed && columns == expected, "phone reflow keeps every key at its measured minimum width");
}

static void test_calculator_phone_layout(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.phone_layout", "tests.test_calculator_phone_layout",
                            test_calculator_phone_case);
    bool occupied[CALC_PHONE_KEYPAD_ROWS][CALC_PHONE_KEYPAD_COLUMNS] = {{false}}, ok = true;
    for (unsigned row = 0; row < CALC_KEYPAD_ROWS; ++row) {
        for (unsigned column = 0; column < CALC_KEYPAD_COLUMNS; ++column) {
            calc_keypad_cell_t cell = {0};
            bool valid = calc_keypad_phone_landscape_cell(column, row, &cell) &&
                         cell.column < CALC_PHONE_KEYPAD_COLUMNS && cell.row < CALC_PHONE_KEYPAD_ROWS;
            if (valid) {
                ok = !occupied[cell.row][cell.column] && ok;
                occupied[cell.row][cell.column] = true;
                if (row >= 3 && row <= 6 && column >= 1 && column <= 3)
                    ok = cell.column == column + 5 && cell.row == row - 3 && ok;
                if (row >= 3 && row <= 6 && column == 4)
                    ok = cell.column == 9 && cell.row == row - 3 && ok;
            } else ok = false;
        }
    }
    for (unsigned row = 0; row < CALC_PHONE_KEYPAD_ROWS; ++row)
        for (unsigned column = 0; column < CALC_PHONE_KEYPAD_COLUMNS; ++column)
            ok = occupied[row][column] && ok;
    calc_keypad_cell_t enter = {0}, invalid = {99, 99};
    ok = calc_keypad_phone_landscape_cell(5, 7, &enter) && enter.column == 11 && enter.row == 3 &&
         !calc_keypad_phone_landscape_cell(6, 0, &invalid) && invalid.column == 99 && invalid.row == 99 &&
         !calc_keypad_phone_landscape_cell(0, 8, &invalid) && invalid.column == 99 && invalid.row == 99 &&
         !calc_keypad_phone_landscape_cell(0, 0, NULL) && ok;
    TEST_ASSERT_TRUE(ok, "landscape preserves all 48 cells once, with grouped digits and Enter at the bottom right");
}

static void test_calculator_family_case(const void *data)
{
    const test_database_case_t *row = data;
    calc_keypad_plan_t plan = {0};
    unsigned long long low = 0, high = 0;
    bool parsed = fmt_scan(row->input, "{left} {top} {low:x} {high:x}",
                             SCAN(left, plan.left_columns), SCAN(top, plan.top_rows), SCAN(low), SCAN(high));
    parsed = parsed && plan.left_columns <= CALC_KEYPAD_LEFT_LIMIT && plan.top_rows <= CALC_KEYPAD_TOP_LIMIT;
    TEST_ASSERT_TRUE(parsed, "family fixture supplies bounded geometry and two cell-mask words");
    if (!parsed)
        return;
    unsigned columns = CALC_KEYPAD_COLUMNS + plan.left_columns, rows = CALC_KEYPAD_ROWS + plan.top_rows;
    bool movable[CALC_KEYPAD_MAX_ROWS][CALC_KEYPAD_MAX_COLUMNS] = {{false}};
    bool occupied[CALC_KEYPAD_MAX_ROWS][CALC_KEYPAD_MAX_COLUMNS] = {{false}};
    for (unsigned y = 0; y < rows; ++y)
        for (unsigned x = 0; x < columns; ++x) {
            unsigned cell = y * columns + x;
            movable[y][x] = (cell < 64 ? low >> cell : high >> (cell - 64)) & 1;
        }
    calc_key_cell_t placement[CALC_SHORTCUT_KEYS], cached[CALC_SHORTCUT_KEYS];
    memset(placement, 0xa5, sizeof placement);
    memcpy(cached, placement, sizeof cached);
    bool expected = !strcmp(string_c_str(row->expected), "1");
    bool packed = parsed && calc_key_families_plan(plan, movable, placement), ok = parsed && packed == expected;
    if (packed) {
        unsigned extra = calc_keypad_extra_keys(plan);
        for (unsigned i = 0; i < CALC_SHORTCUT_KEYS; ++i) {
            bool visible = i >= 3 && calc_keypad_shortcut_rank(calc_keypad_shortcut(i)->operation) <= extra;
            unsigned x = placement[i].column, y = placement[i].row;
            if (!visible) {
                ok = x == UINT8_MAX && y == UINT8_MAX && ok;
                continue;
            }
            bool valid = x < columns && y < rows && movable[y][x] && !occupied[y][x];
            ok = valid && ok;
            if (valid)
                occupied[y][x] = true;
        }
        ok = !memcmp(movable, occupied, sizeof movable) &&
             calc_key_families_plan(plan, movable, cached) && !memcmp(cached, placement, sizeof cached) && ok;
    } else {
        ok = !memcmp(cached, placement, sizeof cached) && ok;
    }
    test_detail_output("left=%u; above=%u; packed=%s", plan.left_columns, plan.top_rows, packed ? "yes" : "no");
    TEST_ASSERT_TRUE(ok, "every visible family key occupies one scientific cell and cached plans retain the same geometry");
}

static void test_calculator_families(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.families", "tests.test_calculator_families",
                            test_calculator_family_case);
}

static void test_calculator_shortcut_catalogue(void)
{
    static const char *const functions[] = {
        "pow10", "cbrt", "root", "abs", "binomial", "mod",
        "gamma", "atan2", "re", "im", "conj", "arg",
        "gammainv", "beta", "hypot", "sgn", "gcd", "lcm", "sinc", "erf",
        "normal_cdf", "normal_inv", "xexp", "lambert_w0", "lambert_wm1", "erfc", "erfinv", "erfcinv"
    };
    bool ok = !calc_keypad_shortcut(CALC_SHORTCUT_KEYS) && !calc_keypad_shortcut_rank(NULL) &&
              !calc_keypad_shortcut_rank("not_a_function");
    for (unsigned i = 0; i < CALC_SHORTCUT_KEYS; ++i) {
        const calc_key_t *key = calc_keypad_shortcut(i);
        const calc_function_t *function = key ? calc_function_find(key->operation) : NULL;
        ok = key && function && !strcmp(key->operation, functions[i]) && key->kind == CALC_KEY_OPERATION &&
             calc_keypad_shortcut_rank(key->operation) == (i < 12 ? i + 1 : i + 5) &&
             !calc_keypad_has_function(key->operation) && ok;
    }
    ok = calc_keypad_shortcut_rank("cubrt") == 2 && calc_keypad_shortcut_rank("remainder") == 6 &&
         calc_keypad_shortcut_rank("real") == 9 && calc_keypad_shortcut_rank("imag") == 10 && ok;
    TEST_ASSERT_TRUE(ok, "fixed shortcut priorities and aliases share the static catalogue hash without hiding unused functions");
}

static void test_calculator_named_constants(void)
{
    static const unsigned precisions[] = {53, 256, 1024};
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calculator && !calc_constant_at(CALC_NAMED_CONSTANTS) && !calc_constant_symbol(NULL) &&
              !calc_constant_symbol("ans") && !calc_constant_symbol("pi_extra") &&
              !strcmp(calc_constant_symbol("pi"), "π") && !strcmp(calc_constant_symbol("e"), "e") &&
              !strcmp(calc_constant_symbol("i"), "i");
    for (unsigned mode = CALC_INFIX; mode <= CALC_RPN; ++mode) {
        ok = calc_set_mode(calculator, mode) && ok;
        for (unsigned p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
            unsigned bits = precisions[p];
            unsigned working = bits + CALC_GUARD_BITS;
            ok = calc_set_precision(calculator, bits) && ok;
#ifdef MARS_BENCHMARK_REFERENCES
            mpfr_t reference[CALC_NAMED_CONSTANTS], parsed, guard;
            mpfr_init2(parsed, working);
            mpfr_init2(guard, working + 64);
            for (unsigned i = 0; i < CALC_NAMED_CONSTANTS; ++i)
                mpfr_init2(reference[i], working);
            mpfr_sqrt_ui(guard, 5, MPFR_RNDN);
            mpfr_add_ui(guard, guard, 1, MPFR_RNDN);
            mpfr_div_2ui(guard, guard, 1, MPFR_RNDN);
            mpfr_set(reference[0], guard, MPFR_RNDN);
            mpfr_const_euler(reference[1], MPFR_RNDN);
            mpfr_const_catalan(reference[2], MPFR_RNDN);
            mpfr_zeta_ui(reference[3], 3, MPFR_RNDN);
#else
            const number_t references[] = {NUM_PHI, NUM_EULER_MASCHERONI, NUM_CATALAN, NUM_APERY};
#endif
            for (unsigned i = 0; i < CALC_NAMED_CONSTANTS; ++i) {
                const calc_named_constant_t *constant = calc_constant_at(i);
                bool valid = !strcmp(calc_constant_symbol(constant->name), constant->symbol) &&
                             calc_enter(calculator, constant->name);
                number_t value = calc_result(calculator);
                unsigned digits = (unsigned)num_get_prec_digits(value) + 3;
                string_t *mask = fmt_string("{{value:.{digits}n}}", FMT(digits));
                string_t *text = mask ? fmt_string(string_c_str(mask), FMT(value)) : NULL;
#ifdef MARS_BENCHMARK_REFERENCES
                valid = text && mpfr_set_str(parsed, string_c_str(text), 10, MPFR_RNDN) == 0 &&
                        mpfr_equal_p(parsed, reference[i]) && num_get_prec_bits(value) == working && valid;
#else
                number_t expected = num_const_prec(references[i], working);
                valid = text && num_eq(value, expected) && num_get_prec_bits(value) == working && valid;
                num_destroy(&expected);
#endif
                test_detail_output("constant=%s; mode=%u; precision=%u bits; matches reference=%s",
                                    constant->symbol, mode, bits, valid ? "yes" : "no");
                ok = valid && num_get_default_prec_bits() == saved && ok;
                string_free(mask);
                string_free(text);
                num_destroy(&value);
            }
#ifdef MARS_BENCHMARK_REFERENCES
            for (unsigned i = 0; i < CALC_NAMED_CONSTANTS; ++i)
                mpfr_clear(reference[i]);
            mpfr_clear(guard);
            mpfr_clear(parsed);
#endif
        }
    }
    number_t invalid = NUM_NAN;
    ok = !calc_constant_value("unknown", 256, &invalid) && !num_is_finite(invalid) &&
         !calc_constant_value("catalan", 52, &invalid) && calc_set_mode(calculator, CALC_INFIX) &&
         calc_enter(calculator, "gamma(5)") && ok;
    number_t gamma = calc_result(calculator), twenty_four = num_create_from_long(24);
    TEST_ASSERT_TRUE(ok && num_eq(gamma, twenty_four) && num_get_default_prec_bits() == saved,
                     "symbolic constants match precision-selected references in both modes without shadowing Gamma");
    num_destroy(&twenty_four);
    num_destroy(&gamma);
    calc_free(calculator);
}

static void test_calculator_roll_state(void)
{
    size_t saved_precision = num_get_default_prec_bits(), stored = 0;
    calc_t *calculator = calc_new();
    number_t values[CALC_STACK_LIMIT];
    bool ok = calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 512);
    while (ok && stored < CALC_STACK_LIMIT) {
        string_t *input = fmt_string("sqrt(2)+{stored}", FMT(stored));
        ok = input && calc_enter(calculator, string_c_str(input));
        string_free(input);
        if (ok)
            values[stored++] = calc_result(calculator);
    }
    ok = ok && calc_set_precision(calculator, 1024) && calc_action(calculator, "roll_down");
    num_set_default_prec_bits(1024 + CALC_GUARD_BITS);
    for (size_t i = 0; i < stored; ++i) {
        number_t two = num_create_from_long(2), offset = num_create_from_long((long)i), root = num_sqrt(two);
        num_destroy(&values[i]);
        values[i] = num_add(root, offset);
        num_destroy(&root);
        num_destroy(&offset);
        num_destroy(&two);
    }
    num_set_default_prec_bits(saved_precision);
    for (size_t i = 0; ok && i < stored; ++i) {
        number_t value = calc_stack_value(calculator, i);
        ok = num_eq(value, values[(i + stored - 1) % stored]) && num_get_prec_bits(value) == 1024 + CALC_GUARD_BITS;
        num_destroy(&value);
    }
    ok = ok && calc_action(calculator, "roll_up") && calc_action(calculator, "undo") &&
         calc_action(calculator, "undo");
    for (size_t i = 0; ok && i < stored; ++i) {
        number_t value = calc_stack_value(calculator, i);
        ok = num_eq(value, values[i]);
        num_destroy(&value);
    }
    ok = ok && calc_set_mode(calculator, CALC_INFIX) && !calc_action(calculator, "roll_down") &&
         calc_depth(calculator) == stored && num_get_default_prec_bits() == saved_precision;
    for (size_t i = 0; i < stored; ++i)
        num_destroy(&values[i]);
    calc_free(calculator);
    calculator = calc_new();
    ok = calc_set_mode(calculator, CALC_RPN) && !calc_action(calculator, "roll_up") &&
         calc_enter(calculator, "3") && !calc_action(calculator, "unknown") &&
         calc_action(calculator, "roll_up") && !*calc_error(calculator) &&
         calc_action(calculator, "undo") && calc_depth(calculator) == 0 && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "rolls preserve all 64 operands, precision and undo; singleton rolls do not add history");
}

static void test_calculator_counted_transactions(void)
{
    calc_t *calculator = calc_new();
    calc_set_mode(calculator, CALC_RPN);
    bool ok = calc_enter(calculator, "2") && calc_enter(calculator, "10");
    ok = !calc_apply_n(calculator, "powmod", 2, "17") && calc_depth(calculator) == 2 && ok;
    ok = calc_apply_n(calculator, "powmod", 3, "17") && calc_depth(calculator) == 1 && ok;
    number_t actual = calc_result(calculator), four = num_create_from_long(4);
    ok = num_eq(actual, four) && calc_action(calculator, "undo") && calc_depth(calculator) == 2 && ok;
    ok = !calc_apply_n(calculator, "factorial", 1, "-1") && calc_depth(calculator) == 2 &&
         !calc_apply(calculator, "hypergeometric_pfq", "") && calc_depth(calculator) == 2 && ok;
    TEST_ASSERT_TRUE(ok, "counted functions preserve operand order, pending input, atomic failure and undo");
    num_destroy(&four);
    num_destroy(&actual);
    calc_free(calculator);
}

static void test_calculator_transactions(void)
{
    calc_t *calculator = calc_new();
    calc_set_mode(calculator, CALC_RPN);
    bool ok = calc_enter(calculator, "9") && !calc_apply(calculator, "/", "0") && calc_depth(calculator) == 1;
    number_t nine = num_create_from_long(9), actual = calc_result(calculator);
    ok = num_eq(actual, nine) && !calc_apply(calculator, "+", "bad") && calc_depth(calculator) == 1 && ok;
    num_destroy(&actual);
    ok = calc_apply(calculator, "/", "4") && calc_depth(calculator) == 1 && ok;
    actual = calc_result(calculator);
    number_t fraction = num_create_from_frac(9, 4);
    ok = num_eq(actual, fraction) && calc_action(calculator, "undo") && calc_depth(calculator) == 1 && ok;
    num_destroy(&actual);
    actual = calc_result(calculator);
    ok = num_eq(actual, nine) && ok;
    calc_t *copy = calc_clone(calculator);
    ok = copy && calc_enter(copy, "2") && calc_depth(copy) == 2 && calc_depth(calculator) == 1 && ok;
    TEST_ASSERT_TRUE(ok, "pending RPN input, failure, undo and worker clones preserve independent owning values");
    calc_free(copy);
    num_destroy(&fraction);
    num_destroy(&actual);
    num_destroy(&nine);
    calc_free(calculator);
}

static void test_calculator_answer_transactions(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = !calc_apply_answer(calculator, "sqrt", 1) && calc_enter(calculator, "9") &&
              calc_apply_answer(calculator, "sqrt", 1);
    number_t actual = calc_result(calculator), three = num_create_from_long(3), nine = num_create_from_long(9);
    ok = num_eq(actual, three) && calc_action(calculator, "undo") &&
         !calc_apply_answer(calculator, "sqrt", 0) && !calc_apply_answer(calculator, "pow", 2) &&
         !calc_apply_answer(calculator, "unknown", 1) && calc_apply_answer(calculator, "rand", 0) && ok;
    num_destroy(&actual);
    actual = calc_result(calculator);
    ok = num_ge(actual, NUM_ZERO) && num_lt(actual, NUM_ONE) && calc_action(calculator, "undo") && ok;
    num_destroy(&actual);
    actual = calc_result(calculator);
    ok = num_eq(actual, nine) && calc_enter(calculator, "-1") &&
         !calc_apply_answer(calculator, "factorial", 1) && calc_action(calculator, "undo") && ok;
    num_destroy(&actual);
    actual = calc_result(calculator);
    ok = num_eq(actual, nine) && calc_set_mode(calculator, CALC_RPN) &&
         !calc_apply_answer(calculator, "sqrt", 1) && calc_depth(calculator) == 1 &&
         num_get_default_prec_bits() == saved && ok;
    TEST_ASSERT_TRUE(ok, "answer functions use native operands, preserve failed transactions and restore one action with Undo");
    num_destroy(&actual);
    num_destroy(&nine);
    num_destroy(&three);
    calc_free(calculator);
}

static void test_calculator_factorial_precision(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calc_set_precision(calculator, 512) && calc_enter(calculator, "0.5!*2/sqrt(pi)-1");
    number_t difference = calc_result(calculator), error = num_abs(difference);
    number_t tolerance = num_create_from_string("1e-145");
    ok = num_le(error, tolerance) && num_get_default_prec_bits() == saved && ok;
    ok = calc_enter(calculator, "0.5") && calc_apply_answer(calculator, "factorial", 1) && ok;
    number_t factorial = calc_result(calculator);
    ok = num_get_prec_bits(factorial) == 512 + CALC_GUARD_BITS && calc_action(calculator, "undo") && ok;
    number_t restored = calc_result(calculator), half = num_create_from_string("0.5");
    TEST_ASSERT_TRUE(ok && num_eq(restored, half) && num_get_default_prec_bits() == saved,
                     "fractional factorial honours 512-bit working precision, restores caller precision and supports undo");
    num_destroy(&half);
    num_destroy(&restored);
    num_destroy(&factorial);
    num_destroy(&tolerance);
    num_destroy(&error);
    num_destroy(&difference);
    calc_free(calculator);
}

static void test_calculator_large_integer_precision(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 320) && calc_enter(calculator, "2^65535");
    number_t value = calc_result(calculator);
    ok = num_is_exact(value) && ok;
    num_destroy(&value);
    ok = ok && calc_enter(calculator, "(2^40000)^2");
    value = calc_result(calculator);
    ok = !num_is_exact(value) && num_get_prec_bits(value) == 6656 && ok;
    num_destroy(&value);
    ok = ok && calc_enter(calculator, "2^65536") && calc_set_precision(calculator, 70000);
    value = calc_result(calculator);
    ok = num_is_exact(value) && ok;
    num_destroy(&value);
    string_t *literal = string_new_with("1");
    for (unsigned i = 0; literal && i < 20000; ++i)
        if (string_append_char(literal, '0') < 0) {
            string_free(literal);
            literal = NULL;
        }
    ok = ok && literal && string_append_char(literal, '7') >= 0 &&
         calc_set_precision(calculator, 320) && calc_enter(calculator, string_c_str(literal));
    value = calc_result(calculator);
    ok = !num_is_exact(value) && num_get_prec_bits(value) == 6656 && ok;
    num_destroy(&value);
    ok = ok && calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 70000);
    number_t expected = literal ? num_create_from_text(literal) : NUM_NAN;
    value = calc_result(calculator);
    ok = num_is_exact(value) && num_eq(value, expected) && num_get_default_prec_bits() == saved && ok;
    num_destroy(&value);
    num_destroy(&expected);
    string_free(literal);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "oversized integer arithmetic and literals round consistently, retaining sources for higher precision");
}

static void test_calculator_precision(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calc_set_precision(calculator, 512) && calc_enter(calculator, "rand()");
    number_t original = calc_result(calculator);
    number_t expected = num_clone(original);
    ok = num_set_prec_bits(&expected, 53 + CALC_GUARD_BITS) == 0 && ok;
    string_t *before = calc_result_text(calculator);
    ok = num_is_finite(original) && num_get_prec_bits(original) == 512 + CALC_GUARD_BITS &&
         calc_set_precision(calculator, 53) && ok;
    number_t after = calc_result(calculator);
    string_t *text = calc_result_text(calculator);
    ok = num_eq(expected, after) && num_get_prec_bits(after) == 53 + CALC_GUARD_BITS && before && text &&
         string_byte_length(text) < string_byte_length(before) &&
         num_get_default_prec_bits() == saved && !calc_set_precision(calculator, 52) &&
         !calc_set_precision(calculator, 262145) && ok;
    ok = calc_action(calculator, "undo") && ok;
    number_t restored = calc_result(calculator);
    ok = num_eq(expected, restored) && num_get_prec_bits(restored) == 53 + CALC_GUARD_BITS &&
         calc_precision(calculator) == 53 && ok;
    ok = calc_set_precision(calculator, 2048) && ok;
    number_t raised = calc_result(calculator);
    ok = num_eq(original, raised) && num_get_prec_bits(raised) == 512 + CALC_GUARD_BITS && calc_enter(calculator, "pi") && ok;
    number_t constant = calc_result(calculator), expected_constant = num_const_prec(NUM_PI, 2048 + CALC_GUARD_BITS);
    ok = num_get_prec_bits(constant) == 2048 + CALC_GUARD_BITS && num_eq(constant, expected_constant) && ok;
    number_t old_pi = num_const_prec(NUM_PI, 53);
    string_t *limited = calc_value_text(old_pi, 2304);
    ok = limited && string_byte_length(limited) < 20 && num_get_prec_bits(old_pi) == 53 && ok;
    string_free(limited);
    num_destroy(&old_pi);
    TEST_ASSERT_TRUE(ok, "lower precision and Undo retain the selected budget; raising recovers the original frozen draw");
    string_free(text);
    string_free(before);
    num_destroy(&expected_constant);
    num_destroy(&constant);
    num_destroy(&restored);
    num_destroy(&raised);
    num_destroy(&expected);
    num_destroy(&after);
    num_destroy(&original);
    calc_free(calculator);
}

static void test_calculator_precision_rpn(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 512) &&
              calc_enter(calculator, "sqrt(2)") && calc_action(calculator, "ms");
    number_t lower = calc_result(calculator);
    ok = calc_enter(calculator, "sqrt(3)+sqrt(5)*i") && ok;
    number_t original = calc_result(calculator);
    num_set_default_prec_bits(53 + CALC_GUARD_BITS);
    const char *error = NULL;
    number_t expected = calc_parse("sqrt(3)+sqrt(5)*i", NUM_NAN, &error, CALC_RADIANS);
    number_t lower_expected = num_sqrt(num_create_from_long(2));
    num_set_default_prec_bits(saved);
    ok = !error && calc_set_precision(calculator, 53) && ok;
    number_t rounded = calc_result(calculator), x = calc_stack_value(calculator, 1);
    number_t real = num_real_part(rounded), imaginary = num_imag_part(rounded);
    number_t retained = calc_stack_value(calculator, 0);
    string_t *text = calc_result_present(calculator, CALC_DECIMAL);
    ok = num_eq(expected, rounded) && num_eq(rounded, x) && num_get_prec_bits(real) == 53 + CALC_GUARD_BITS &&
         num_get_prec_bits(imaginary) == 53 + CALC_GUARD_BITS && num_eq(lower_expected, retained) &&
         num_get_prec_bits(retained) == 53 + CALC_GUARD_BITS &&
         text && calc_depth(calculator) == 2 && calc_action(calculator, "undo") && ok;
    number_t restored = calc_result(calculator), restored_x = calc_stack_value(calculator, 1);
    ok = num_eq(expected, restored) && num_eq(expected, restored_x) && num_get_prec_bits(restored) == 53 + CALC_GUARD_BITS &&
         calc_action(calculator, "mr") && ok;
    number_t memory = calc_result(calculator);
    ok = num_eq(lower_expected, memory) && num_get_prec_bits(memory) == 53 + CALC_GUARD_BITS &&
         calc_set_precision(calculator, 512) && calc_enter(calculator, "1/3") &&
         calc_set_precision(calculator, 53) && ok;
    number_t exact = calc_result(calculator), third = num_create_from_frac(1, 3);
    ok = num_is_exact(exact) && num_eq(exact, third) && num_get_default_prec_bits() == saved && ok;
    TEST_ASSERT_TRUE(ok, "precision replay synchronises complex X, answer, lower operands and memory, "
                         "and supports Undo and exact fractions");
    string_free(text);
    num_destroy(&third);
    num_destroy(&exact);
    num_destroy(&memory);
    num_destroy(&restored_x);
    num_destroy(&restored);
    num_destroy(&retained);
    num_destroy(&imaginary);
    num_destroy(&real);
    num_destroy(&x);
    num_destroy(&rounded);
    num_destroy(&expected);
    num_destroy(&original);
    num_destroy(&lower);
    num_destroy(&lower_expected);
    calc_free(calculator);
}

static void test_calculator_operation_precision(void)
{
    static const char *const operations[] = {"sin", "sqrt", "square", "neg", "factorial", "xexp", "pow10"};
    size_t saved = num_get_default_prec_bits();
    bool ok = true;
    for (unsigned mode = CALC_INFIX; mode <= CALC_RPN; ++mode) {
        for (size_t i = 0; i < sizeof operations / sizeof *operations; ++i) {
            calc_t *calculator = calc_new();
            bool valid = calc_set_mode(calculator, mode) && calc_set_precision(calculator, 106) &&
                         calc_enter(calculator, "1.25");
            number_t operand = calc_result(calculator);
            valid = calc_set_precision(calculator, 2304) &&
                    (mode == CALC_RPN ? calc_apply(calculator, operations[i], "") :
                                       calc_apply_answer(calculator, operations[i], 1)) && valid;
            number_t result = calc_result(calculator);
            valid = num_is_finite(result) && num_get_prec_bits(result) == 2304 + CALC_GUARD_BITS &&
                    calc_action(calculator, "undo") && valid;
            number_t restored = calc_result(calculator);
            valid = num_eq(operand, restored) && num_get_prec_bits(restored) == 2304 + CALC_GUARD_BITS &&
                    num_get_default_prec_bits() == saved && valid;
            test_detail_output("mode=%u; operation=%s; operand=%zu bits; result=%zu bits", mode, operations[i],
                                num_get_prec_bits(operand), num_get_prec_bits(result));
            ok = valid && ok;
            num_destroy(&restored);
            num_destroy(&result);
            num_destroy(&operand);
            calc_free(calculator);
        }
    }
    calc_t *calculator = calc_new();
    ok = calc_set_precision(calculator, 106) && calc_enter(calculator, "1.25") &&
         calc_set_precision(calculator, 2304) && calc_enter(calculator, "sin(ans)") && ok;
    number_t parsed = calc_result(calculator);
    ok = num_get_prec_bits(parsed) == 2304 + CALC_GUARD_BITS && calc_set_mode(calculator, CALC_RPN) &&
         calc_set_precision(calculator, 512) && calc_enter(calculator, "1.25") &&
         calc_enter(calculator, "2.5") && calc_set_precision(calculator, 53) && calc_apply(calculator, "+", "") && ok;
    number_t reduced = calc_result(calculator);
    TEST_ASSERT_TRUE(ok && num_get_prec_bits(reduced) == 53 + CALC_GUARD_BITS && num_get_default_prec_bits() == saved,
                     "operations use the selected precision with older operands in both modes and preserve Undo");
    num_destroy(&reduced);
    num_destroy(&parsed);
    calc_free(calculator);
}

static void test_calculator_constant_push(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 2048) &&
              calc_push(calculator, "pi", "3") && calc_depth(calculator) == 2;
    number_t actual = calc_result(calculator), pi = num_const_prec(NUM_PI, 2048 + CALC_GUARD_BITS);
    number_t bottom = calc_stack_value(calculator, 0), three = num_create_from_long(3);
    ok = num_eq(actual, pi) && num_get_prec_bits(actual) == 2048 + CALC_GUARD_BITS && num_eq(bottom, three) &&
         calc_action(calculator, "undo") && calc_depth(calculator) == 0 && ok;
    num_destroy(&actual);
    num_destroy(&bottom);
    ok = calc_set_precision(calculator, 512) && calc_enter(calculator, "7") &&
         calc_push(calculator, "ans", "2") && calc_depth(calculator) == 3 && ok;
    actual = calc_result(calculator);
    number_t seven = num_create_from_long(7), two = num_create_from_long(2);
    number_t pending = calc_stack_value(calculator, 1);
    ok = num_eq(actual, seven) && num_eq(pending, two) && calc_action(calculator, "undo") &&
         calc_depth(calculator) == 1 && calc_push(calculator, "i", "") && ok;
    num_destroy(&actual);
    actual = calc_result(calculator);
    number_t imaginary = num_create_from_string("i");
    ok = num_eq(actual, imaginary) && !calc_push(calculator, "e", "bad") &&
         !calc_push(calculator, "unknown_constant", "2") && calc_depth(calculator) == 2 &&
         calc_action(calculator, "undo") && calc_depth(calculator) == 1 &&
         calc_push(calculator, "e", "") && ok;
    num_destroy(&actual);
    actual = calc_result(calculator);
    number_t e = num_const_prec(NUM_E, 512 + CALC_GUARD_BITS);
    ok = num_eq(actual, e) && num_get_prec_bits(actual) == 512 + CALC_GUARD_BITS && calc_action(calculator, "undo") && ok;
    for (size_t i = calc_depth(calculator); i < CALC_STACK_LIMIT - 1; ++i)
        ok = calc_enter(calculator, "1") && ok;
    ok = !calc_push(calculator, "pi", "2") && calc_depth(calculator) == CALC_STACK_LIMIT - 1 &&
         calc_push(calculator, "pi", "") && calc_depth(calculator) == CALC_STACK_LIMIT &&
         !calc_push(calculator, "e", "") && calc_depth(calculator) == CALC_STACK_LIMIT &&
         calc_action(calculator, "undo") && calc_depth(calculator) == CALC_STACK_LIMIT - 1 &&
         num_get_default_prec_bits() == saved && ok;
    TEST_ASSERT_TRUE(ok, "constant keys push native values at working precision with atomic pending input and undo");
    num_destroy(&e);
    num_destroy(&imaginary);
    num_destroy(&pending);
    num_destroy(&two);
    num_destroy(&seven);
    num_destroy(&three);
    num_destroy(&pi);
    num_destroy(&actual);
    calc_free(calculator);
}

static void test_calculator_bounds(void)
{
    calc_t *calculator = calc_new();
    calc_set_mode(calculator, CALC_RPN);
    bool ok = true;
    for (unsigned i = 0; i < CALC_STACK_LIMIT; ++i)
        ok = calc_enter(calculator, "1") && ok;
    ok = calc_depth(calculator) == CALC_STACK_LIMIT && !calc_enter(calculator, "2") &&
         !calc_action(calculator, "dup") && calc_depth(calculator) == CALC_STACK_LIMIT && ok;
    unsigned undo = 0;
    while (calc_action(calculator, "undo"))
        ++undo;
    ok = undo == 16 && calc_depth(calculator) == CALC_STACK_LIMIT - 16 && ok;
    char nested[260];
    memset(nested, '(', 129);
    nested[129] = '1';
    memset(nested + 130, ')', 129);
    nested[259] = 0;
    calc_set_mode(calculator, CALC_INFIX);
    ok = !calc_enter(calculator, nested) && ok;
    char *oversized = malloc(CALC_INPUT_LIMIT + 2);
    if (oversized) {
        memset(oversized, '1', CALC_INPUT_LIMIT + 1);
        oversized[CALC_INPUT_LIMIT + 1] = 0;
        ok = !calc_enter(calculator, oversized) && ok;
        free(oversized);
    } else
        ok = false;
    TEST_ASSERT_TRUE(ok, "stack, undo and parser nesting have fixed bounds without silently discarding live operands");
    calc_free(calculator);
}

static bool test_calculator_cancelled_entry(void *data)
{
    return calc_enter(data, "2+2");
}

typedef struct {
    calc_t *calculator;
    unsigned polls;
} calculator_partition_cancel_t;

static bool test_calculator_partition_stop(void *data)
{
    calculator_partition_cancel_t *test = data;
    return ++test->polls >= 32;
}

static bool test_calculator_partition_work(void *data)
{
    calculator_partition_cancel_t *test = data;
    return calc_mode(test->calculator) == CALC_INFIX ? calc_enter(test->calculator, "partition(1000000)") :
           calc_apply(test->calculator, "partition", "1000000");
}

static void test_calculator_cancellation(void)
{
    calc_t *calculator = calc_new();
    calc_enter(calculator, "9");
    computation_t *control = computation_new(NULL);
    computation_cancel(control);
    bool ok = !computation_run(control, test_calculator_cancelled_entry, calculator);
    number_t value = calc_result(calculator), nine = num_create_from_long(9);
    TEST_ASSERT_TRUE(ok && num_eq(value, nine), "cancelled work cannot replace the previous result");
    num_destroy(&nine);
    num_destroy(&value);
    computation_free(control);
    for (unsigned i = 0; i < 2; ++i) {
        bool setup = calc_action(calculator, "clear") && calc_set_mode(calculator, CALC_RPN) &&
                     calc_enter(calculator, "11") && calc_enter(calculator, "9") &&
                     calc_set_mode(calculator, i ? CALC_INFIX : CALC_RPN);
        number_t x = calc_stack_value(calculator, 0), y = calc_stack_value(calculator, 1);
        calculator_partition_cancel_t test = {.calculator = calculator};
        computation_options_t options = {.cancelled = test_calculator_partition_stop, .argument = &test};
        control = computation_new(&options);
        ok = setup && control && !computation_run(control, test_calculator_partition_work, &test) &&
             computation_status(control) == COMPUTATION_CANCELLED && computation_work_used(control) > 0;
        number_t after_x = calc_stack_value(calculator, 0), after_y = calc_stack_value(calculator, 1);
        TEST_ASSERT_TRUE(ok && num_eq(x, after_x) && num_eq(y, after_y),
                         "cancelling a running partition leaves both stack operands intact in either entry mode");
        num_destroy(&after_y);
        num_destroy(&after_x);
        num_destroy(&y);
        num_destroy(&x);
        computation_free(control);
    }
    ok = calc_action(calculator, "clear") && calc_set_mode(calculator, CALC_RPN);
    calculator_partition_cancel_t test = {.calculator = calculator};
    computation_options_t options = {.work_limit = 10000000, .timeout_ms = 10000};
    control = computation_new(&options);
    ok = ok && control && computation_run(control, test_calculator_partition_work, &test);
    number_t input = num_create_from_long(1000000), expected = num_partition(input);
    value = calc_result(calculator);
    TEST_ASSERT_TRUE(ok && num_is_exact(value) && num_eq(value, expected) &&
                     computation_work_used(control) <= options.work_limit,
                     "partition at one million completes exactly within the desktop calculation budget");
    num_destroy(&value);
    num_destroy(&expected);
    num_destroy(&input);
    computation_free(control);
    calc_free(calculator);
}

static void test_calculator_precision_policy(void)
{
    bool ok = mars_precision_slider_bits(0) == 53 && mars_precision_slider_bits(NAN) == 53 &&
              mars_precision_slider_bits(INFINITY) == 6656 && mars_precision_slider_bits(1000.4) == 1000 &&
              mars_precision_slider_bits(1000.6) == 1001 && mars_precision_slider_position(262144) == 6656;
    for (unsigned i = 53; i <= 6656; ++i)
        ok = mars_precision_slider_position(mars_precision_slider_bits(i)) == i && ok;
    ok = mars_precision_bits(17, 1) == 56 && mars_precision_bits(262144, 0) == 262144 &&
         !mars_precision_bits(NAN, 0) && !mars_precision_bits(INFINITY, 1) &&
         !mars_precision_bits(53.5, 0) && !mars_precision_bits(100, 2) &&
         mars_precision_step(53, 1) == 106 && mars_precision_step(192, -1) == 106 &&
         mars_precision_step(6657, -1) == 6656 && mars_precision_step(8192, 1) == 6656 &&
         mars_precision_step(262144, -1) == 6656 && mars_precision_step(6656, -1) == 6592 &&
         mars_precision_digits(256) == 78 && ok;
    TEST_ASSERT_TRUE(ok, "shared Lab and calculator precision policy preserves steps, conversions and custom limits");
}

static void test_calculator_precision_digit_roundtrips(void)
{
    bool ok = mars_precision_bits(24, 1) == 79 && mars_precision_digits(79) == 24;
    for (unsigned digits = 17; digits <= 78913; ++digits) {
        unsigned bits = mars_precision_bits(digits, 1);
        ok = bits >= 53 && bits <= 262144 && mars_precision_digits(bits) == digits && ok;
    }
    TEST_ASSERT_TRUE(ok, "every supported decimal precision retains its requested digit count after binary conversion");
}

static void readme_calculator_first_steps(void)
{
    calc_t *calculator = calc_new();
    bool ok = calc_enter(calculator, "1/3+2/3");
    string_t *text = calc_result_text(calculator);
    fmt_print("Infix: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "1") && ok;
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "9") &&
         calc_apply(calculator, "/", "4") && ok;
    string_free(text);
    number_t value = calc_result(calculator);
    text = fmt_string("{value:0.00}", FMT(value));
    fmt_print("RPN: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "2.25") && ok;
    string_free(text);
    num_destroy(&value);
    ok = calc_apply(calculator, "asin", "0.5") && ok;
    value = calc_result(calculator);
    text = fmt_string("{value:0.000000000000}", FMT(value));
    fmt_print("Inverse sine: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "0.523598775598") && ok;
    TEST_ASSERT_TRUE(ok, "documented native calculator entry modes use the same numerical controller");
    string_free(text);
    num_destroy(&value);
    calc_free(calculator);
}

/* Exercise the documented scientific catalogue and multi-operand RPN example verbatim. */
static void readme_calculator_functions(void)
{
    const char *inputs[] = {
        "gamma(6)+binomial(10,3)",
        "appell_f2(-1,2,3,4,5,0.1,0.2)",
        "hypergeometric_pfq(1,0,0.5,2)"
    };
    const char *expected[] = {"240.00", "0.83", "4.00"};
    calc_t *calculator = calc_new();
    bool ok = calculator != NULL;
    for (size_t i = 0; ok && i < sizeof inputs / sizeof *inputs; ++i) {
        ok = calc_enter(calculator, inputs[i]);
        if (ok) {
            number_t value = calc_result(calculator);
            string_t *text = fmt_string("{value:0.00}", FMT(value));
            ok = fmt_print("{input} = {value:0.00}\n", FMT(input, inputs[i]), FMT(value)) >= 0 &&
                 text && !strcmp(string_c_str(text), expected[i]);
            string_free(text);
            num_destroy(&value);
        }
    }
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "2") &&
         calc_enter(calculator, "10") && calc_apply(calculator, "powmod", "17") && ok;
    number_t result = calc_result(calculator);
    string_t *text = fmt_string("{result}", FMT(result));
    fmt_print("RPN powmod: {result}\n", FMT(result));
    ok = text && !strcmp(string_c_str(text), "4") && ok;
    string_free(text);
    num_destroy(&result);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "documented special functions and three-operand RPN operation produce the shown output");
}

static void readme_calculator_fractions(void)
{
    calc_t *calculator = calc_new();
    bool ok = calc_enter(calculator, "1/2+1/3");
    string_t *text = calc_result_present(calculator, CALC_FRACTION);
    fmt_print("Infix: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "⅚") && ok;
    string_free(text);
    ok = calc_enter(calculator, "2½+1⁄3") && ok;
    text = calc_result_present(calculator, CALC_FRACTION);
    fmt_print("Mixed: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "2⅚") && ok;
    string_free(text);
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "1⁄3") &&
         calc_apply(calculator, "+", "1⁄6") && ok;
    text = calc_result_present(calculator, CALC_FRACTION);
    fmt_print("RPN: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "½") && ok;
    string_free(text);
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "1/2") && ok;
    text = calc_result_text(calculator);
    fmt_print("Decimal: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "0.5") && ok;
    string_free(text);
    text = calc_result_present(calculator, CALC_PERCENT);
    fmt_print("Percent: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "50%") && ok;
    string_free(text);
    text = calc_result_present(calculator, CALC_FRACTION);
    fmt_print("Fraction: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "½") && ok;
    string_free(text);
    text = calc_result_text(calculator);
    fmt_print("Restored decimal: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "0.5") && ok;
    string_free(text);
    ok = calc_enter(calculator, "0.355") && ok;
    text = calc_result_present(calculator, CALC_PERCENT);
    fmt_print("Decimal input as percent: {text}\n", FMT(text));
    ok = text && !strcmp(string_c_str(text), "35.5%") && ok;
    string_free(text);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "documented fraction entry, mixed numbers and RPN arithmetic retain exact fractional answers");
}

/* Run ordinary headless checks before the synchronised README examples. */
int tests_main(void)
{
    TEST_RUN_IN_GROUP(run_calc_session_tests, tests, "calculator,session");
    TEST_RUN_IN_GROUP(test_calculator_cases, tests, "calculator,numeric");
    TEST_RUN_IN_GROUP(test_calculator_indexed_zeta, tests, "calculator,zeta,precision");
    TEST_RUN_IN_GROUP(test_calculator_clipboard, tests, "calculator,clipboard,precision");
    TEST_RUN_IN_GROUP(test_calculator_presentations, tests, "calculator,presentation,percent,fraction");
    TEST_RUN_IN_GROUP(run_calc_fraction_tests, tests, "calculator,fraction,approximation,precision");
    TEST_RUN_IN_GROUP(test_calculator_presentation_state, tests, "calculator,presentation,state,precision");
    TEST_RUN_IN_GROUP(test_calculator_catalogue, tests, "calculator,catalogue");
    TEST_RUN_IN_GROUP(test_calculator_function_aliases, tests, "calculator,catalogue,aliases");
    TEST_RUN_IN_GROUP(test_calculator_keypad_modes, tests, "calculator,keypad,modes");
    TEST_RUN_IN_GROUP(test_calculator_shortcut_catalogue, tests, "calculator,keypad,shortcuts");
    TEST_RUN_IN_GROUP(test_calculator_layout, tests, "calculator,keypad,layout");
    TEST_RUN_IN_GROUP(test_calculator_phone_layout, tests, "calculator,keypad,phone,layout");
    TEST_RUN_IN_GROUP(test_calculator_families, tests, "calculator,keypad,families");
    TEST_RUN_IN_GROUP(test_calculator_named_constants, tests, "calculator,constants,precision");
    TEST_RUN_IN_GROUP(test_calculator_roll_state, tests, "calculator,stack,precision,undo");
    TEST_RUN_IN_GROUP(test_calculator_counted_transactions, tests, "calculator,state");
    TEST_RUN_IN_GROUP(test_calculator_transactions, tests, "calculator,state");
    TEST_RUN_IN_GROUP(test_calculator_answer_transactions, tests, "calculator,answer,state");
    TEST_RUN_IN_GROUP(test_calculator_precision, tests, "calculator,precision");
    TEST_RUN_IN_GROUP(test_calculator_precision_rpn, tests, "calculator,precision,stack,undo");
    TEST_RUN_IN_GROUP(test_calculator_operation_precision, tests, "calculator,precision,operations,undo");
    TEST_RUN_IN_GROUP(test_calculator_factorial_precision, tests, "calculator,factorial,precision,state");
    TEST_RUN_IN_GROUP(test_calculator_large_integer_precision, tests, "calculator,integer,precision,storage");
    TEST_RUN_IN_GROUP(test_calculator_constant_push, tests, "calculator,constants,state,precision");
    TEST_RUN_IN_GROUP(test_calculator_bounds, tests, "calculator,bounds");
    TEST_RUN_IN_GROUP(test_calculator_cancellation, tests, "calculator,cancel");
    TEST_RUN_IN_GROUP(test_calculator_precision_policy, tests, "calculator,precision");
    TEST_RUN_IN_GROUP(test_calculator_precision_digit_roundtrips, tests, "calculator,precision,digits");
    run_calc_preferences_tests();
    run_calc_angles_tests();
    TEST_RUN_IN_GROUP(run_calc_precision_tests, tests, "calculator,precision,roundtrip");
    TEST_RUN_IN_GROUP(run_calc_replay_tests, tests, "calculator,replay,precision");
    TEST_RUN_IN_GROUP(test_calculator_replay_catalogue, tests, "calculator,replay,catalogue");
    TEST_RUN_IN_GROUP(test_calculator_postfix, tests, "calculator,replay,postfix,modes");
    TEST_RUN_IN_GROUP(run_calc_storage_tests, tests, "calculator,session,storage");
    TEST_RUN_IN_GROUP(run_calc_replay_model_tests, tests, "calculator,replay,model");
    run_calc_history_tests();
    TEST_RUN_IN_GROUP(readme_calculator_first_steps, readme_examples, "calculator,readme,output");
    TEST_RUN_IN_GROUP(readme_calculator_functions, readme_examples, "calculator,readme,functions,output");
    run_calc_angles_readme_examples();
    TEST_RUN_IN_GROUP(readme_calculator_fractions, readme_examples, "calculator,readme,fractions,percent,output");
    run_calc_guide_readme_examples();
    run_calc_replay_readme_examples();
    TEST_RUN_IN_GROUP(readme_calculator_fraction_approximations, readme_examples, "calculator,readme,fraction,output");
    return TEST_EXIT_CODE();
}
