/**
 * @file test_calc_guide.c
 * @brief Runnable README examples corresponding to the Marscalc user guide's input and result tables.
 *
 * Exercises the documented Infix and RPN operations, scientific notation, presentation toggles, exact
 * fractions, angular units and scientific functions through the same native controller as the desktop.
 * Stateful presentation steps remain C fixtures; the harness runs them after ordinary calculator tests.
 */
#include <string.h>

#include "format-t.h"
#include "calc_engine.h"
#include "test_harness.h"
#include "test_calc_guide.h"

static bool guide_result(const char *label, string_t *text, const char *expected)
{
    bool ok = text && !strcmp(string_c_str(text), expected);
    fmt_print("{label:<22}: {text}\n", FMT(label), FMT(text));
    string_free(text);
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
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "Marscalc user guide inputs and display conversions produce the documented results");
}

/* Keep the guide's worked examples in the README group, after every ordinary test. */
void run_calc_guide_readme_examples(void)
{
    TEST_RUN_IN_GROUP(readme_calculator_user_guide, readme_examples, "calculator,readme,user-guide,output");
}
