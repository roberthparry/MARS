/**
 * @file test_calc_angles.c
 * @brief SQL-driven DMS boundary cases and stateful angular convention/presentation checks.
 *
 * Tests native formatting and conversions without GTK. Values, clipboard serialisation, caller precision,
 * clones and undo remain independent of display choices; every owned result and fixture is released.
 */
#include <string.h>

#include "format-t.h"
#include "calc_engine.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_core_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_calc_angles.h"

static void test_calculator_dms_case(const void *data)
{
    const test_database_case_t *row = data;
    calc_t *calculator = calc_new();
    char unit[16];
    unsigned places = 0;
    bool configured = fmt_scan(row->operation, "{unit}:{places}", SCAN(unit), SCAN(places));
    configured = configured && (!strcmp(unit, "degrees") || !strcmp(unit, "radians"));
    bool degrees = configured && !strcmp(unit, "degrees");
    bool ok = configured && calculator && calc_set_angle_mode(calculator, degrees ? CALC_DEGREES : CALC_RADIANS) &&
              calc_enter(calculator, string_c_str(row->input));
    string_t *text = ok ? calc_result_dms_text(calculator, places) : NULL;
    test_detail_output("actual = %s\n        expected = %s", text ? string_c_str(text) : "unavailable",
                        string_byte_length(row->expected) ? string_c_str(row->expected) : "unavailable");
    bool expected = string_byte_length(row->expected) ? text && !string_compare(text, row->expected) : text == NULL;
    TEST_ASSERT_TRUE(ok && expected, "DMS sign, components, precision and carry agree with the independent SQL transcript");
    string_free(text);
    calc_free(calculator);
}

static void test_calculator_dms_records(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.angles", "tests.run_calc_angles_tests", test_calculator_dms_case);
}

static void test_calculator_angle_state(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_angle_mode(calculator) == CALC_RADIANS &&
              calc_set_precision(calculator, 512) && calc_enter(calculator, "rand()");
    number_t before = calc_result(calculator);
    string_t *copy_before = calc_result_input_text(calculator);
    ok = calc_set_angle_mode(calculator, CALC_DEGREES) && ok;
    string_t *presentation = calc_result_dms_text(calculator, 30), *copy_after = calc_result_input_text(calculator);
    string_t *ordinary = calc_result_text(calculator);
    number_t after = calc_result(calculator);
    calc_t *clone = calc_clone(calculator);
    ok = clone && calc_angle_mode(clone) == CALC_DEGREES && num_eq(before, after) &&
         num_get_prec_bits(after) == 512 + CALC_GUARD_BITS && presentation && copy_before && copy_after &&
         !string_compare(copy_before, copy_after) && ordinary &&
         num_get_default_prec_bits() == saved &&
         !calc_set_angle_mode(calculator, (calc_angle_mode_t)2) && calc_angle_mode(calculator) == CALC_DEGREES && ok;
    ok = calc_enter(clone, "asin(0.5)") && calc_action(clone, "undo") &&
         calc_angle_mode(clone) == CALC_DEGREES && ok;
    number_t restored = calc_result(clone);
    ok = num_eq(restored, before) && calc_enter(calculator, "1+i") && !calc_result_dms_text(calculator, 6) && ok;
    string_t *complex = calc_result_text(calculator);
    ok = complex && !calc_result_dms_text(calculator, 78914) && num_get_default_prec_bits() == saved && ok;
    TEST_ASSERT_TRUE(ok, "angular modes and DMS preserve stored samples, clipboard values, caller precision, clones and undo");
    string_free(complex);
    num_destroy(&restored);
    calc_free(clone);
    num_destroy(&after);
    num_destroy(&before);
    string_free(copy_after);
    string_free(copy_before);
    string_free(presentation);
    string_free(ordinary);
    calc_free(calculator);
}

static void test_calculator_radian_presentation(void)
{
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 512) &&
              calc_enter(calculator, "pi/2");
    number_t before = calc_result(calculator);
    string_t *clipboard = calc_result_input_text(calculator);
    for (unsigned i = 0; i < 8; ++i) {
        string_t *dms = calc_result_dms_text(calculator, 30), *decimal = calc_result_input_text(calculator);
        number_t after = calc_result(calculator);
        ok = dms && !strcmp(string_c_str(dms), "90°00′00″") && decimal && clipboard &&
             !string_compare(decimal, clipboard) && num_eq(before, after) &&
             num_get_prec_bits(after) == 512 + CALC_GUARD_BITS &&
             calc_depth(calculator) == 1 && calc_angle_mode(calculator) == CALC_RADIANS &&
             num_get_default_prec_bits() == saved && ok;
        num_destroy(&after);
        string_free(decimal);
        string_free(dms);
    }
    ok = calc_action(calculator, "undo") && calc_depth(calculator) == 0 && ok;
    for (unsigned mode = CALC_INFIX; mode <= CALC_RPN; ++mode) {
        bool entered = calc_action(calculator, "clear") && calc_set_mode(calculator, mode);
        entered = mode == CALC_INFIX ? calc_enter(calculator, "atan(1)") && entered :
                  calc_enter(calculator, "1") && calc_apply(calculator, "atan", "") && entered;
        number_t inverse = calc_result(calculator), phase = num_mul_long(inverse, 4), zero = num_sin(phase);
        test_detail_output("atan(1); mode=%u; stored precision=%zu bits", mode, num_get_prec_bits(inverse));
        ok = entered && num_get_prec_bits(inverse) == 512 + CALC_GUARD_BITS && num_is_zero(zero) && ok;
        num_destroy(&zero);
        num_destroy(&phase);
        num_destroy(&inverse);
    }
    TEST_ASSERT_TRUE(ok, "RAD/DMS and inverse special values retain native identity, precision, clipboard and undo");
    string_free(clipboard);
    num_destroy(&before);
    calc_free(calculator);
}

static void test_calculator_fraction_dms_state(void)
{
    /* Presentation must preserve exact operands in both modes, at low and high selected precisions. */
    static const unsigned precisions[] = {53, 106, 320, 1024};
    static const struct { calc_angle_mode_t unit; const char *expected; } cases[] = {
        {CALC_DEGREES, "0°40′00″"},
        {CALC_RADIANS, "38°11′49.870831″"},
    };
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calculator != NULL;
    for (unsigned mode = CALC_INFIX; mode <= CALC_RPN; ++mode) {
        for (unsigned p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
            ok = calc_action(calculator, "clear") && calc_set_mode(calculator, mode) &&
                 calc_set_precision(calculator, precisions[p]) && calc_enter(calculator, "⅔") && ok;
            number_t before = calc_result(calculator);
            string_t *copy_before = calc_result_input_text(calculator);
            size_t depth = calc_depth(calculator);
            for (unsigned i = 0; i < sizeof cases / sizeof *cases; ++i) {
                ok = calc_set_angle_mode(calculator, cases[i].unit) && ok;
                string_t *dms = calc_result_dms_text(calculator, 6);
                string_t *button = calc_result_present(calculator, CALC_DMS);
                string_t *fraction = calc_result_present(calculator, CALC_FRACTION);
                string_t *decimal = calc_result_text(calculator), *copy_after = calc_result_input_text(calculator);
                number_t after = calc_result(calculator);
                bool button_ok = button && (cases[i].unit == CALC_DEGREES ?
                    !strcmp(string_c_str(button), "0°40′00″") :
                    string_starts_with(button, "38°11′49.870831"));
                test_detail_output("mode=%u; precision=%u bits; unit=%s; DMS=%s", mode, precisions[p],
                                   cases[i].unit == CALC_DEGREES ? "DEG" : "RAD", dms ? string_c_str(dms) : "unavailable");
                ok = dms && !strcmp(string_c_str(dms), cases[i].expected) && button_ok && fraction &&
                     !strcmp(string_c_str(fraction), "⅔") && decimal && copy_before && copy_after &&
                     !string_compare(copy_before, copy_after) && num_is_exact(after) && num_eq(before, after) &&
                     calc_depth(calculator) == depth && num_get_default_prec_bits() == saved && ok;
                num_destroy(&after);
                string_free(copy_after);
                string_free(decimal);
                string_free(fraction);
                string_free(button);
                string_free(dms);
            }
            ok = calc_action(calculator, "undo") && calc_depth(calculator) == 0 && ok;
            string_free(copy_before);
            num_destroy(&before);
        }
    }
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "DEG and RAD DMS preserve exact two thirds, stack, copy, precision and the single entry transaction");
}

/* Register ordinary cases before README examples. */
void run_calc_angles_tests(void)
{
    TEST_RUN_IN_GROUP(test_calculator_dms_records, tests, "calculator,angles,dms");
    TEST_RUN_IN_GROUP(test_calculator_angle_state, tests, "calculator,angles,state");
    TEST_RUN_IN_GROUP(test_calculator_radian_presentation, tests, "calculator,angles,dms,state");
    TEST_RUN_IN_GROUP(test_calculator_fraction_dms_state, tests, "calculator,angles,dms,fraction,state");
}

static void readme_calculator_angles(void)
{
    calc_t *calculator = calc_new();
    bool ok = calc_set_angle_mode(calculator, CALC_DEGREES) && calc_enter(calculator, "asin(0.5)");
    number_t value = calc_result(calculator);
    string_t *text = fmt_string("{value:0.000000}", FMT(value));
    fmt_print("DEG asin(0.5): {value:0.000000}\n", FMT(value));
    ok = text && !strcmp(string_c_str(text), "30.000000") && ok;
    string_free(text);
    num_destroy(&value);
    ok = calc_enter(calculator, "dms(12,34,56.789)") && ok;
    string_t *angle = calc_result_dms_text(calculator, 6);
    fmt_print("DMS: {angle}\n", FMT(angle));
    ok = angle && !strcmp(string_c_str(angle), "12°34′56.789″") && ok;
    string_free(angle);
    ok = calc_set_angle_mode(calculator, CALC_RADIANS) && calc_enter(calculator, "dms(30,0,0)") && ok;
    angle = calc_result_dms_text(calculator, 6);
    fmt_print("RAD as DMS: {angle}\n", FMT(angle));
    ok = angle && !strcmp(string_c_str(angle), "30°00′00″") && ok;
    string_free(angle);
    value = calc_result(calculator);
    text = fmt_string("{value:0.000000000000}", FMT(value));
    fmt_print("RAD dms(30,0,0): {value:0.000000000000}\n", FMT(value));
    ok = text && !strcmp(string_c_str(text), "0.523598775598") && ok;
    string_free(text);
    num_destroy(&value);
    ok = calc_enter(calculator, "pi/2") && ok;
    angle = calc_result_dms_text(calculator, 6);
    fmt_print("RAD before sin: {angle}\n", FMT(angle));
    ok = angle && !strcmp(string_c_str(angle), "90°00′00″") && ok;
    string_free(angle);
    ok = calc_apply_answer(calculator, "sin", 1) && ok;
    value = calc_result(calculator);
    text = fmt_string("{value:0.000000}", FMT(value));
    fmt_print("RAD after sin: {value:0.000000}\n", FMT(value));
    ok = text && !strcmp(string_c_str(text), "1.000000") && ok;
    string_free(text);
    num_destroy(&value);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "the documented DEG, DMS and RAD example produces its complete transcript");
}

/* The executable registers this lane after ordinary cases and the earlier README examples. */
void run_calc_angles_readme_examples(void)
{
    TEST_RUN_IN_GROUP(readme_calculator_angles, readme_examples, "calculator,readme,angles,output");
}
