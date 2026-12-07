/**
 * @file test_calc_fractions.c
 * @brief Precision-boundary and state-preservation checks for explicit calculator fraction approximation.
 *
 * SQL supplies real, complex, repeating, truncated and denominator-boundary cases. Every case runs in both
 * entry modes, compares with an independently specified ratio or the unchanged decimal rendering, and
 * verifies that presentation preserves the original value, clipboard text, stack and numerical context.
 * A native cancellation fixture checks bounded work; the synchronised guide example runs last.
 */
#include <string.h>

#include "computation-t.h"
#include "format-t.h"
#include "calc_engine.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_calc_fractions.h"

static void test_fraction_case(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(row->precision * 3 + 512);
    bool rational = !strcmp(string_c_str(row->operation), "ratio");
    bool mixed = !strcmp(string_c_str(row->operation), "mixed");
    number_t ratio = rational ? num_create_from_text(row->expected) : NUM_NAN;
    string_t *reference = rational ? num_to_string(ratio) : mixed ? string_clone(row->expected) : NULL;
    num_destroy(&ratio);
    num_set_default_prec_bits(53);
    bool ok = true;
    for (unsigned mode = CALC_INFIX; mode <= CALC_RPN; ++mode) {
        calc_t *calculator = calc_new();
        bool ready = calculator && calc_set_precision(calculator, row->precision) && calc_set_mode(calculator, mode) &&
                     calc_enter(calculator, string_c_str(row->input));
        number_t before = calc_result(calculator);
        size_t bits = num_get_prec_bits(before), depth = calc_depth(calculator);
        string_t *decimal = calc_result_text(calculator), *clipboard = calc_result_input_text(calculator);
        string_t *fraction = calc_result_present(calculator, CALC_FRACTION);
        string_t *again = calc_result_text(calculator), *copy = calc_result_input_text(calculator);
        number_t after = calc_result(calculator);
        const string_t *expected = reference ? reference : decimal;
        bool valid = ready && expected && fraction && !string_compare(fraction, expected) &&
                     again && decimal && !string_compare(again, decimal) && copy && clipboard &&
                     !string_compare(copy, clipboard) && num_eq(before, after) && num_get_prec_bits(after) == bits &&
                     calc_depth(calculator) == depth && num_get_default_prec_bits() == 53;
        test_detail_output("%s actual = %s\n        expected = %s", mode == CALC_RPN ? "RPN" : "Infix",
                            fraction ? string_c_str(fraction) : "unavailable",
                            expected ? string_c_str(expected) : "unavailable");
        ok = valid && ok;
        string_free(copy);
        string_free(again);
        string_free(fraction);
        string_free(clipboard);
        string_free(decimal);
        num_destroy(&after);
        num_destroy(&before);
        calc_free(calculator);
    }
    string_free(reference);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "full selected precision and denominator limits govern fraction inference without changing state");
}

static bool test_fraction_limited_work(void *data)
{
    string_t *text = calc_result_present(data, CALC_FRACTION);
    bool rendered = text != NULL;
    string_free(text);
    return rendered;
}

static void test_fraction_cancellation(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_enter(calculator, "pi");
    string_t *before = calc_result_input_text(calculator);
    computation_options_t options = {.work_limit = 1};
    computation_t *control = computation_new(&options);
    ok = control && !computation_run(control, test_fraction_limited_work, calculator) && ok;
    string_t *after = calc_result_input_text(calculator);
    ok = before && after && !string_compare(before, after) && ok;
    computation_free(control);
    string_free(after);
    string_free(before);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "fraction reconstruction honours cancellation without replacing the stored value");
}

/* Ordinary reconstruction checks precede the calculator guide examples. */
void run_calc_fraction_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.fraction_approximations", "tests.run_calc_fraction_tests",
                            test_fraction_case);
    RUN_TEST_CASE_TAGS(test_fraction_cancellation, "calculator,fraction,cancellation");
}

/* Keep this runnable example synchronised with docs/marscalc.md. */
void readme_calculator_fraction_approximations(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 79) &&
              calc_enter(calculator, "0.121232445665646546121232");
    string_t *fraction = calc_result_present(calculator, CALC_FRACTION);
    fmt_print("Fraction: {fraction}\n", FMT(fraction));
    ok = fraction && !strcmp(string_c_str(fraction), "¹⁷⁴⁹³⁸⁵⁹⁴⁰³⁴¹²²⁄₁₄₄₃₀₀₁₄₄₃₀₀₁₄₄₃") && ok;
    string_free(fraction);
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "the 24-digit guide example recognises its repeated prefix within the denominator ceiling");
}
