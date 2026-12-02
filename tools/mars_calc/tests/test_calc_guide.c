/**
 * @file test_calc_guide.c
 * @brief Runnable README examples corresponding to the Marscalc user guide's input and result tables.
 *
 * Exercises the documented Infix and RPN operations, scientific notation, presentation toggles, exact
 * fractions, angular units and scientific functions through the same native controller as the desktop.
 * Stateful presentation steps remain C fixtures; the harness runs them after ordinary calculator tests.
 */
#include <string.h>
#include <stdlib.h>

#include "file-t.h"
#include "format-t.h"
#include "calc_engine.h"
#include "calc_session.h"
#include "test_harness.h"
#include "test_calc_guide.h"

static bool guide_result(const char *label, string_t *text, const char *expected)
{
    bool ok = text && !strcmp(string_c_str(text), expected);
    fmt_print("{label:<22}: {text}\n", FMT(label), FMT(text));
    string_free(text);
    return ok;
}

static bool guide_resume_session(void)
{
    const char *temporary = getenv("TMPDIR");
    string_t *parent = string_new_with(temporary && *temporary ? temporary : "/tmp");
    file_t *root = parent ? file_create_temp_directory(parent) : NULL;
    string_t *path = root ? fmt_string("{root}/session", FMT(root, file_path(root))) : NULL;
    calc_t *first = calc_new(), *reopened = calc_new();
    calc_session_view_t view = {.presentation = CALC_PERCENT}, restored = {0};
    bool found = false;
    bool ok = root && path && first && reopened && calc_set_mode(first, CALC_RPN) &&
              calc_enter(first, "1") && calc_apply(first, "/", "2") && calc_session_save(path, first, &view) &&
              calc_session_load(path, &reopened, &restored, &found) && found;
    ok = guide_result("Reopened percentage", calc_result_present(reopened, restored.presentation), "50%") && ok;
    ok = guide_result("Reopened decimal", calc_result_text(reopened), "0.5") && ok;
    ok = calc_apply(reopened, "*", "2") && ok;
    ok = guide_result("Continue after reopen", calc_result_text(reopened), "1") && ok;
    file_t *file = path ? file_new(path) : NULL;
    ok = file && file_delete(file) && ok;
    file_free(file);
    ok = root && file_remove_directory(root) && ok;
    file_free(root);
    string_free(path);
    string_free(parent);
    calc_session_view_clear(&restored);
    calc_session_view_clear(&view);
    calc_free(reopened);
    calc_free(first);
    return ok;
}

static bool guide_guarded_roundtrips(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 320);
    static const char *const pairs[][2] = {{"log", "pow10"}, {"pow10", "log"}};
    for (unsigned i = 0; i < 2; ++i) {
        ok = calc_enter(calculator, "i") && calc_apply(calculator, pairs[i][0], "") &&
             calc_apply(calculator, pairs[i][1], "") && ok;
        number_t value = calc_result(calculator), delta = num_sub(value, NUM_I), residual = num_abs(delta);
        number_t tolerance = num_create_from_string("1e-97");
        ok = num_lt(residual, tolerance) && ok;
        ok = guide_result(i ? "i 10^x log" : "i log 10^x", calc_result_text(calculator), "i") && ok;
        num_destroy(&tolerance);
        num_destroy(&residual);
        num_destroy(&delta);
        num_destroy(&value);
    }
    ok = calc_set_angle_mode(calculator, CALC_DEGREES) && calc_enter(calculator, "45") && ok;
    static const char *const functions[] = {"sin", "cos", "tan", "atan", "acos", "asin"};
    for (unsigned i = 0; i < sizeof functions / sizeof *functions; ++i)
        ok = calc_apply(calculator, functions[i], "") && ok;
    ok = guide_result("DEG six-function return", calc_result_text(calculator), "45") && ok;
    calc_free(calculator);
    return ok;
}

static void readme_calculator_user_guide(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_enter(calculator, "2+3*4");
    ok = guide_result("Infix", calc_result_text(calculator), "14") && ok;
    ok = calc_enter(calculator, "5!") && ok;
    ok = guide_result("Factorial", calc_result_text(calculator), "120") && ok;
    ok = calc_enter(calculator, "0.5!") && ok;
    number_t factorial = calc_result(calculator);
    ok = guide_result("Fractional factorial", fmt_string("≈{factorial:0.000000000000}", FMT(factorial)),
                      "≈0.886226925453") && ok;
    num_destroy(&factorial);
    ok = calc_enter(calculator, "binomial(5,2)") && ok;
    ok = guide_result("Binomial", calc_result_text(calculator), "10") && ok;
    ok = calc_enter(calculator, "abs(3+4i)") && ok;
    ok = guide_result("Complex magnitude", calc_result_text(calculator), "5") && ok;
    ok = calc_enter(calculator, "sgn(3+4i)") && ok;
    ok = guide_result("Complex direction", calc_result_text(calculator), "0.6 + 0.8i") && ok;
    ok = calc_enter(calculator, "pow10(0.5)") && ok;
    number_t decimal_power = calc_result(calculator);
    ok = guide_result("Fractional 10^x", fmt_string("≈{decimal_power:0.000000000000}", FMT(decimal_power)),
                      "≈3.162277660168") && ok;
    num_destroy(&decimal_power);
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "i*pi/ln(10)") &&
         calc_apply(calculator, "pow10", "") && ok;
    number_t complex_power = calc_result(calculator), residual = num_add(complex_power, NUM_ONE);
    number_t power_error = num_abs(residual), power_tolerance = num_create_from_string("1e-70");
    ok = num_lt(power_error, power_tolerance) && ok;
    number_t real_power = num_real_part(complex_power);
    ok = guide_result("Complex power of 10", fmt_string("≈{real_power:0}", FMT(real_power)), "≈-1") && ok;
    num_destroy(&real_power);
    num_destroy(&power_tolerance);
    num_destroy(&power_error);
    num_destroy(&residual);
    num_destroy(&complex_power);
    ok = calc_set_mode(calculator, CALC_INFIX) && ok;
    ok = calc_enter(calculator, "gamma(5)") && ok;
    ok = guide_result("Gamma", calc_result_text(calculator), "24") && ok;
    ok = calc_enter(calculator, "gammainv(24)") && ok;
    ok = guide_result("Inverse gamma", calc_result_text(calculator), "5") && ok;
    ok = calc_enter(calculator, "1.0e-122") && ok;
    ok = guide_result("Scientific notation", calc_result_text(calculator), "1e-122") && ok;
    ok = calc_enter(calculator, "1e-122") && ok;
    ok = guide_result("EE notation", calc_result_text(calculator), "1e-122") && ok;
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "1") && calc_apply(calculator, "/", "2") && ok;
    ok = guide_result("RPN division", calc_result_text(calculator), "0.5") && ok;
    ok = guide_result("RPN percentage", calc_result_present(calculator, CALC_PERCENT), "50%") && ok;
    ok = guide_result("Restored decimal", calc_result_text(calculator), "0.5") && ok;
    ok = calc_enter(calculator, "27") && calc_apply(calculator, "root", "3") && ok;
    ok = guide_result("RPN nth root", calc_result_text(calculator), "3") && ok;
    ok = calc_enter(calculator, "4") && calc_apply(calculator, "beta", "2") && ok;
    ok = guide_result("RPN beta", calc_result_text(calculator), "0.05") && ok;
    ok = guide_result("Beta as fraction", calc_result_present(calculator, CALC_FRACTION), "¹⁄₂₀") && ok;
    ok = guide_result("Beta as decimal", calc_result_text(calculator), "0.05") && ok;
    ok = calc_enter(calculator, "7") && calc_apply(calculator, "beta", "8") && ok;
    ok = guide_result("Beta(7,8) fraction", calc_result_present(calculator, CALC_FRACTION), "¹⁄₂₄₀₂₄") && ok;
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "50%") && ok;
    ok = guide_result("Pasted percentage", calc_result_text(calculator), "0.5") && ok;
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "0.355") && ok;
    ok = guide_result("Decimal percentage", calc_result_present(calculator, CALC_PERCENT), "35.5%") && ok;
    ok = calc_enter(calculator, "1/2+1/3") && ok;
    ok = guide_result("Fraction", calc_result_present(calculator, CALC_FRACTION), "⅚") && ok;
    ok = calc_set_angle_mode(calculator, CALC_DEGREES) && calc_enter(calculator, "0.5") &&
         calc_apply_answer(calculator, "asin", 1) && ok;
    number_t angle = calc_result(calculator), thirty = num_create_from_long(30);
    number_t difference = num_sub(angle, thirty), error = num_abs(difference), tolerance = num_create_from_double(1e-70);
    ok = num_lt(error, tolerance) && ok;
    ok = guide_result("Inverse sine in DEG", fmt_string("≈{angle:0}", FMT(angle)), "≈30") && ok;
    num_destroy(&tolerance);
    num_destroy(&error);
    num_destroy(&difference);
    num_destroy(&thirty);
    num_destroy(&angle);
    ok = calc_enter(calculator, "12.5") && ok;
    ok = guide_result("DMS in DEG", calc_result_dms_text(calculator, 6), "12°30′00″") && ok;
    ok = calc_set_angle_mode(calculator, CALC_RADIANS) && calc_enter(calculator, "pi/2") && ok;
    ok = guide_result("DMS in RAD", calc_result_dms_text(calculator, 6), "90°00′00″") && ok;
    ok = calc_apply_answer(calculator, "sin", 1) && ok;
    ok = guide_result("Sine after DMS", calc_result_text(calculator), "1") && ok;
    static const struct { const char *input, *expected; } probability[] = {
        {"normal_pdf(0)", "≈0.398942280401"},
        {"normal_cdf(1)", "≈0.841344746069"},
        {"normal_inv(0.975)", "≈1.959963984540"},
        {"erfinv(erf(0.375))", "≈0.375000000000"},
        {"xexp(1)", "≈2.718281828459"},
        {"lambert_w0(xexp(2))", "≈2.000000000000"},
        {"lambert_wm1(xexp(-2))", "≈-2.000000000000"}
    };
    ok = calc_set_mode(calculator, CALC_INFIX) && ok;
    ok = calc_enter(calculator, "normal_cdf(0)") && ok;
    ok = guide_result("normal_cdf(0)", calc_result_text(calculator), "0.5") && ok;
    ok = calc_enter(calculator, "normal_inv(0.5)") && ok;
    ok = guide_result("normal_inv(0.5)", calc_result_text(calculator), "0") && ok;
    for (unsigned i = 0; i < sizeof probability / sizeof *probability; ++i) {
        ok = calc_enter(calculator, probability[i].input) && ok;
        number_t result = calc_result(calculator);
        ok = guide_result(probability[i].input, fmt_string("≈{result:0.000000000000}", FMT(result)),
                           probability[i].expected) && ok;
        num_destroy(&result);
    }
    ok = guide_resume_session() && ok;
    ok = guide_guarded_roundtrips() && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "Marscalc user guide inputs and display conversions produce the documented results");
}

/* Keep the guide's worked examples in the README group, after every ordinary test. */
void run_calc_guide_readme_examples(void)
{
    TEST_RUN_IN_GROUP(readme_calculator_user_guide, readme_examples, "calculator,readme,user-guide,output");
}
