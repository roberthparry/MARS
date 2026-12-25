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
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_tutorial_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_core_internal.h"
#include "test_harness.h"
#include "test_calc_guide.h"

static bool guide_result(const char *label, string_t *text, const char *expected)
{
    bool ok = text && !strcmp(string_c_str(text), expected);
    fmt_print("{label:<22}: {text}\n", FMT(label), FMT(text));
    if (!ok)
        test_detail_output("%s: expected=%s; actual=%s", label, expected, text ? string_c_str(text) : "invalid");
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
    ok = guide_result("DEG six-function return", calc_result_text(calculator), "45.0") && ok;
    calc_free(calculator);
    return ok;
}

static void readme_calculator_user_guide(void)
{
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_enter(calculator, "2+3*4");
    ok = guide_result("Infix", calc_result_text(calculator), "14") && ok;
    ok = calc_enter(calculator, ".5") && calc_enter(calculator, "sqrt(ans)") && ok;
    number_t root = calc_result(calculator);
    ok = guide_result("Infix .5 = √x ans ) =", fmt_string("≈{root:0.0(12)}", FMT(root)), "≈0.707106781187") && ok;
    num_destroy(&root);
    ok = calc_enter(calculator, "2+3^2") && ok;
    ok = guide_result("Infix 2 + 3 x² =", calc_result_text(calculator), "11") && ok;
    ok = calc_enter(calculator, "(2+3)^2") && ok;
    ok = guide_result("Infix ( 2 + 3 ) x² =", calc_result_text(calculator), "25") && ok;
    ok = calc_enter(calculator, "5!") && ok;
    ok = guide_result("Factorial", calc_result_text(calculator), "120") && ok;
    ok = calc_enter(calculator, "0.5!") && ok;
    number_t factorial = calc_result(calculator);
    ok = guide_result("Fractional factorial", fmt_string("≈{factorial:0.000000000000}", FMT(factorial)),
                      "≈0.886226925453") && ok;
    num_destroy(&factorial);
    ok = calc_enter(calculator, "binomial(5,2)") && ok;
    ok = guide_result("Binomial", calc_result_text(calculator), "10") && ok;
    ok = calc_enter(calculator, "binomial(1/2,2)") && ok;
    ok = guide_result("Fractional binomial", calc_result_text(calculator), "-0.125") && ok;
    ok = guide_result("Fractional binomial Frac", calc_result_present(calculator, CALC_FRACTION), "-⅛") && ok;
    ok = calc_enter(calculator, "binomial(pi,3)") && ok;
    number_t pi_binomial = calc_result(calculator);
    ok = guide_result("Pi binomial", fmt_string("≈{pi_binomial:0.0(12)}", FMT(pi_binomial)),
                      "≈1.280108130702") && ok;
    num_destroy(&pi_binomial);
    calc_t *rpn_binomial = calc_new();
    ok = rpn_binomial && calc_set_mode(rpn_binomial, CALC_RPN) && calc_enter(rpn_binomial, "1/2") &&
         calc_enter(rpn_binomial, "2") && calc_apply(rpn_binomial, "binomial", "") && ok;
    ok = guide_result("RPN fractional binomial", calc_result_text(rpn_binomial), "-0.125") && ok;
    ok = guide_result("RPN fractional binomial Frac", calc_result_present(rpn_binomial, CALC_FRACTION), "-⅛") && ok;
    ok = calc_enter(rpn_binomial, "pi") && calc_enter(rpn_binomial, "3") &&
         calc_apply(rpn_binomial, "binomial", "") && ok;
    pi_binomial = calc_result(rpn_binomial);
    ok = guide_result("RPN pi binomial", fmt_string("≈{pi_binomial:0.0(12)}", FMT(pi_binomial)),
                      "≈1.280108130702") && ok;
    num_destroy(&pi_binomial);
    calc_free(rpn_binomial);
    ok = calc_enter(calculator, "abs(3+4i)") && ok;
    ok = guide_result("Complex magnitude", calc_result_text(calculator), "5.0") && ok;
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
    ok = guide_result("Gamma", calc_result_text(calculator), "24.0") && ok;
    ok = calc_enter(calculator, "gammainv(24)") && ok;
    ok = guide_result("Inverse gamma", calc_result_text(calculator), "5.0") && ok;
    ok = calc_enter(calculator, "1.0e-122") && ok;
    ok = guide_result("Scientific notation", calc_result_text(calculator), "1e-122") && ok;
    ok = calc_enter(calculator, "1e-122") && ok;
    ok = guide_result("EE notation", calc_result_text(calculator), "1e-122") && ok;
    ok = calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "1") && calc_apply(calculator, "/", "2") && ok;
    ok = guide_result("RPN division", calc_result_text(calculator), "0.5") && ok;
    ok = guide_result("RPN percentage", calc_result_present(calculator, CALC_PERCENT), "50%") && ok;
    ok = guide_result("Restored decimal", calc_result_text(calculator), "0.5") && ok;
    ok = calc_enter(calculator, "27") && calc_apply(calculator, "root", "3") && ok;
    ok = guide_result("RPN nth root", calc_result_text(calculator), "3.0") && ok;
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
    ok = calc_enter(calculator, "1⁄2+1⁄3") && ok;
    ok = guide_result("Infix fractional operands", calc_result_present(calculator, CALC_FRACTION), "⅚") && ok;
    ok = calc_enter(calculator, "ans*6") && ok;
    ok = guide_result("Infix fraction continuation", calc_result_text(calculator), "5") && ok;
    ok = calc_action(calculator, "clear") && calc_set_mode(calculator, CALC_RPN) &&
         calc_enter(calculator, "1⁄2") && calc_apply(calculator, "+", "1⁄3") && ok;
    ok = guide_result("RPN fractional operands", calc_result_present(calculator, CALC_FRACTION), "⅚") && ok;
    ok = calc_apply(calculator, "*", "6") && ok;
    ok = guide_result("RPN fraction continuation", calc_result_text(calculator), "5") && ok;
    ok = calc_set_mode(calculator, CALC_INFIX) && calc_enter(calculator, "1⅔") && ok;
    ok = guide_result("Mixed number", calc_result_present(calculator, CALC_FRACTION), "1⅔") && ok;
    ok = calc_enter(calculator, "1¹²⁄₃₅") && ok;
    ok = guide_result("Mixed number 1¹²⁄₃₅", calc_result_present(calculator, CALC_FRACTION), "1¹²⁄₃₅") && ok;
    ok = calc_enter(calculator, "17/6") && ok;
    ok = guide_result("Improper fraction", calc_result_present(calculator, CALC_FRACTION), "2⅚") && ok;
    ok = calc_enter(calculator, "-17/6") && ok;
    ok = guide_result("Negative mixed number", calc_result_present(calculator, CALC_FRACTION), "-2⅚") && ok;
    ok = calc_enter(calculator, "5/3+17i/6") && ok;
    ok = guide_result("Complex mixed numbers", calc_result_present(calculator, CALC_FRACTION), "1⅔ + 2⅚i") && ok;
    ok = calc_action(calculator, "clear") && calc_set_mode(calculator, CALC_RPN) && calc_enter(calculator, "1⅔") && ok;
    ok = guide_result("RPN mixed-number entry", calc_result_present(calculator, CALC_FRACTION), "1⅔") && ok;
    ok = calc_apply(calculator, "*", "3") && ok;
    ok = guide_result("RPN mixed-number product", calc_result_text(calculator), "5") && ok;
    ok = calc_action(calculator, "clear") && calc_enter(calculator, "1⅔") && calc_apply(calculator, "+", "2⅓") && ok;
    ok = guide_result("RPN mixed addition", calc_result_text(calculator), "4") && ok;
    ok = calc_set_mode(calculator, CALC_INFIX) && ok;
    ok = calc_enter(calculator, "1⅔+2⅓") && ok;
    ok = guide_result("Infix mixed addition", calc_result_text(calculator), "4") && ok;
    ok = calc_set_angle_mode(calculator, CALC_DEGREES) && calc_enter(calculator, "0.5") &&
         calc_enter(calculator, "asin(ans)") && ok;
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
    ok = calc_enter(calculator, "⅔") && ok;
    ok = guide_result("DMS ⅔ DEG", calc_result_dms_text(calculator, 6), "0°40′00″") && ok;
    ok = calc_set_angle_mode(calculator, CALC_RADIANS) && ok;
    ok = guide_result("DMS ⅔ RAD", calc_result_dms_text(calculator, 6), "38°11′49.870831″") && ok;
    ok = calc_set_angle_mode(calculator, CALC_RADIANS) && calc_enter(calculator, "pi/2") && ok;
    ok = guide_result("DMS in RAD", calc_result_dms_text(calculator, 6), "90°00′00″") && ok;
    ok = calc_enter(calculator, "sin(ans)") && ok;
    ok = guide_result("Sine after DMS", calc_result_text(calculator), "1.0") && ok;
    ok = calc_action(calculator, "clear") && calc_set_mode(calculator, CALC_RPN) &&
         calc_push(calculator, "pi", "") && calc_apply(calculator, "/", "6") && ok;
    number_t radians_before = calc_result(calculator);
    ok = guide_result("RPN π/6 in DMS", calc_result_dms_text(calculator, 6), "30°00′00″") && ok;
    number_t radians_after = calc_result(calculator);
    ok = num_eq(radians_before, radians_after) && ok;
    num_destroy(&radians_after);
    num_destroy(&radians_before);
    ok = calc_action(calculator, "clear") && calc_set_mode(calculator, CALC_INFIX) &&
         calc_set_angle_mode(calculator, CALC_DEGREES) && calc_enter(calculator, "36.45345524") && ok;
    ok = guide_result("Infix decimal in DMS", calc_result_dms_text(calculator, 6), "36°27′12.438864″") && ok;
    ok = guide_result("DMS restored decimal", calc_result_text(calculator), "36.45345524") && ok;
    ok = calc_set_angle_mode(calculator, CALC_RADIANS) && ok;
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
    ok = guide_result("normal_inv(0.5)", calc_result_text(calculator), "0.0") && ok;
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

static bool tutorial_digit(calc_t *calculator, const calc_tutorial_step_t *step, string_t *entry)
{
    (void)calculator;
    return string_append_cstr(entry, step->operation) >= 0;
}

static bool tutorial_enter(calc_t *calculator, const calc_tutorial_step_t *step, string_t *entry)
{
    (void)step;
    bool ok = calc_enter(calculator, string_c_str(entry));
    if (ok) string_clear(entry);
    return ok;
}

static bool tutorial_constant(calc_t *calculator, const calc_tutorial_step_t *step, string_t *entry)
{
    bool ok = calc_push(calculator, step->operation, string_c_str(entry));
    if (ok) string_clear(entry);
    return ok;
}

static bool tutorial_operation(calc_t *calculator, const calc_tutorial_step_t *step, string_t *entry)
{
    bool ok = calc_apply(calculator, step->operation, string_c_str(entry));
    if (ok) string_clear(entry);
    return ok;
}

static bool tutorial_clear(calc_t *calculator, const calc_tutorial_step_t *step, string_t *entry)
{
    (void)step;
    bool ok = calc_action(calculator, "clear");
    if (ok) string_clear(entry);
    return ok;
}

static bool tutorial_control(calc_t *calculator, const calc_tutorial_step_t *step, string_t *entry)
{
    (void)entry;
    return calc_action(calculator, step->operation);
}

static bool tutorial_press(calc_t *calculator, const calc_tutorial_step_t *step, string_t *entry)
{
    static bool (*const actions[])(calc_t *, const calc_tutorial_step_t *, string_t *) = {
        [CALC_TUTORIAL_DIGIT]     = tutorial_digit,
        [CALC_TUTORIAL_ENTER]     = tutorial_enter,
        [CALC_TUTORIAL_CONSTANT]  = tutorial_constant,
        [CALC_TUTORIAL_OPERATION] = tutorial_operation,
        [CALC_TUTORIAL_CLEAR]     = tutorial_clear,
        [CALC_TUTORIAL_CONTROL]   = tutorial_control,
    };
    return step && step->action < sizeof actions / sizeof *actions && actions[step->action](calculator, step, entry);
}

/* Consume an owning stack copy and compare it with independently parsed mathematical working. */
static bool tutorial_value(calc_t *reference, number_t actual, const char *expected)
{
    bool ok = calc_enter(reference, expected);
    number_t wanted = calc_result(reference), delta = num_sub(actual, wanted), error = num_abs(delta);
    number_t magnitude = num_abs(wanted), scale = num_add(magnitude, NUM_ONE);
    number_t tolerance = num_create_from_string("1e-60"), limit = num_mul(scale, tolerance);
    ok = ok && num_is_finite(actual) && num_is_finite(wanted) && num_lt(error, limit);
    num_destroy(&limit); num_destroy(&tolerance); num_destroy(&scale); num_destroy(&magnitude);
    num_destroy(&error); num_destroy(&delta); num_destroy(&wanted); num_destroy(&actual);
    return ok;
}

static bool tutorial_run(size_t index, bool degrees)
{
    const calc_tutorial_t *lesson = calc_tutorial_at(index, degrees);
    calc_t *calculator = calc_new(), *reference = calc_new();
    string_t *entry = string_new();
    calc_angle_mode_t angles = degrees ? CALC_DEGREES : CALC_RADIANS;
    bool ok = lesson && calculator && reference && entry && calc_set_mode(calculator, CALC_RPN) &&
              calc_set_precision(calculator, 256) && calc_set_precision(reference, 256) &&
              calc_set_angle_mode(calculator, angles) && calc_set_angle_mode(reference, angles);
    for (size_t i = 0; ok && i < lesson->count; ++i) {
        const calc_tutorial_step_t *step = calc_tutorial_step_at(lesson, i);
        ok = tutorial_press(calculator, step, entry);
        ok = ok && !strcmp(string_c_str(entry), step->entry) && calc_depth(calculator) == step->depth;
        for (size_t j = 0; ok && j < step->depth; ++j)
            ok = tutorial_value(reference, calc_stack_value(calculator, j), step->values[j]);
        if (!ok)
            fmt_print("Walkthrough mismatch: {mode}, {title}, step {step_number}, key {key}\n",
                      FMT(mode, degrees ? "DEG" : "RAD"), FMT(title, lesson->title), FMT(step_number, i + 1),
                      FMT(key, step ? step->key : "missing"));
    }
    if (ok) {
        string_t *label = fmt_string("RPN {mode} {kind}", FMT(mode, degrees ? "DEG" : "RAD"),
                                     FMT(kind, index ? "complex" : "arithmetic"));
        ok = tutorial_value(reference, calc_result(calculator), lesson->answer) &&
             guide_result(string_c_str(label), calc_result_text(calculator), index ? "1.25 + 3.75i" : "14");
        string_free(label);
        bool infix_ok = calc_enter(reference, lesson->infix);
        string_t *infix_text = calc_result_text(reference);
        ok = infix_ok && infix_text && !strcmp(string_c_str(infix_text), index ? "1.25 + 3.75i" : "14") &&
             tutorial_value(reference, calc_result(reference), lesson->answer) && ok;
        string_free(infix_text);
    }
    string_free(entry);
    calc_free(reference); calc_free(calculator);
    return ok;
}

static void readme_calculator_rpn_walkthroughs(void)
{
    bool ok = calc_tutorial_count() == 2 && !calc_tutorial_at(2, false) && !calc_tutorial_step_at(NULL, 0);
    for (unsigned mode = 0; mode < 2; ++mode)
        for (size_t i = 0; i < calc_tutorial_count(); ++i)
            ok = tutorial_run(i, mode == 0) && ok;
    TEST_ASSERT_TRUE(ok, "Every illustrated key, pending entry, stack value and Infix equivalent agrees in DEG and RAD");
}

static bool practice_groups_valid(size_t index, bool rpn, bool degrees)
{
    const calc_practice_t *practice = calc_practice_at(index, degrees);
    size_t count = calc_practice_group_count(index, rpn), visited = 0;
    size_t presses = rpn ? practice->count : calc_practice_infix_key_count(index, degrees);
    bool ok = count > 0 && (index < 4 ? count == 1 : count > 1);
    calc_practice_group_t group;
    for (size_t i = 0; ok && i < count; ++i) {
        ok = calc_practice_group_at(index, rpn, degrees, i, &group) && group.first == visited &&
             group.count && group.count <= presses - visited && (count == 1 || (group.title && *group.title));
        if (ok && visited) {
            const calc_practice_key_t *before = rpn ? calc_practice_key_at(practice, visited - 1) :
                                                     calc_practice_infix_key_at(index, degrees, visited - 1);
            const calc_practice_key_t *after = rpn ? calc_practice_key_at(practice, visited) :
                                                    calc_practice_infix_key_at(index, degrees, visited);
            bool before_digit = before && before->caption[0] >= '0' && before->caption[0] <= '9';
            bool after_digit = after && after->caption[0] >= '0' && after->caption[0] <= '9';
            ok = !(before_digit && after_digit);
        }
        if (ok) visited += group.count;
    }
    return ok && visited == presses && !calc_practice_group_at(index, rpn, degrees, count, &group) &&
           !group.title && !group.first && !group.count;
}

static bool practice_run(size_t index, bool degrees)
{
    const calc_practice_t *practice = calc_practice_at(index, degrees);
    calc_t *calculator = calc_new(), *reference = calc_new();
    string_t *entry = string_new();
    calc_angle_mode_t angles = degrees ? CALC_DEGREES : CALC_RADIANS;
    bool ok = practice && calculator && reference && entry && calc_set_mode(calculator, CALC_RPN) &&
              calc_set_mode(reference, CALC_INFIX) && calc_set_precision(calculator, 256) &&
              calc_set_precision(reference, 256) && calc_set_angle_mode(calculator, angles) &&
              calc_set_angle_mode(reference, angles) && practice_groups_valid(index, true, degrees) &&
              practice_groups_valid(index, false, degrees);
    for (size_t i = 0; ok && i < practice->count; ++i) {
        const calc_practice_key_t *key = calc_practice_key_at(practice, i);
        if (!key) { ok = false; break; }
        calc_tutorial_step_t step = {.action = key->action, .operation = key->operation};
        ok = tutorial_press(calculator, &step, entry);
        if (!ok)
            fmt_print("Practice mismatch: {title}, key {position}: {key}\n", FMT(title, practice->title),
                      FMT(position, i + 1), FMT(key, key->caption));
    }
    if (ok)
        ok = !string_length(entry) && calc_depth(calculator) == 1 &&
             tutorial_value(reference, calc_result(calculator), practice->answer) &&
             calc_enter(reference, practice->infix) && tutorial_value(reference, calc_result(reference), practice->answer);
    size_t presses = calc_practice_infix_key_count(index, degrees);
    const calc_practice_key_t *first = calc_practice_infix_key_at(index, degrees, 0);
    const calc_practice_key_t *last = presses ? calc_practice_infix_key_at(index, degrees, presses - 1) : NULL;
    ok = first && last && presses > 2 && !strcmp(first->caption, "AC") && !strcmp(last->caption, "=") &&
         !calc_practice_infix_key_at(index, degrees, presses) && ok;
    if (entry)
        string_clear(entry);
    for (size_t i = 1; ok && i + 1 < presses; ++i) {
        const calc_practice_key_t *key = calc_practice_infix_key_at(index, degrees, i);
        ok = key && key->infix_input && *key->infix_input &&
             string_append_cstr(entry, key->infix_input) >= 0;
    }
    if (ok)
        ok = calc_action(calculator, "clear") && calc_set_mode(calculator, CALC_INFIX) &&
             calc_enter(calculator, string_c_str(entry)) &&
             tutorial_value(reference, calc_result(calculator), practice->answer);
    if (ok)
        fmt_print("Practice {mode} {exercise}: {answer}\n", FMT(mode, degrees ? "DEG" : "RAD"),
                  FMT(exercise, index + 1), FMT(answer, practice->answer));
    string_free(entry);
    calc_free(reference); calc_free(calculator);
    return ok;
}

static void readme_calculator_practice(void)
{
    bool ok = calc_practice_count() == 12 && !calc_practice_at(12, false) && !calc_practice_key_at(NULL, 0) &&
              !calc_practice_infix_key_count(12, true) && !calc_practice_infix_key_at(12, false, 0) &&
              !calc_practice_group_count(12, true) && !calc_practice_group_count(12, false) &&
              !calc_practice_group_at(0, false, false, 0, NULL);
    for (unsigned mode = 0; mode < 2; ++mode)
        for (size_t i = 0; i < calc_practice_count(); ++i) {
            const calc_practice_t *practice = calc_practice_at(i, mode == 0);
            ok = !calc_practice_key_at(practice, practice->count) && practice_run(i, mode == 0) && ok;
        }
    TEST_ASSERT_TRUE(ok, "Practice groups preserve every key, whole numeric entries and RPN/Infix answers in DEG/RAD");
}

static bool infix_tutorial_source_run(size_t index, bool degrees, bool keypad)
{
    const calc_tutorial_t *lesson = calc_tutorial_at(index, degrees);
    calc_infix_trace_t *trace = keypad ? calc_infix_keypad_trace_new(index, degrees) :
                                       calc_infix_trace_new(lesson->infix, lesson->answer);
    calc_t *calculator = calc_new();
    string_t *entry = string_new();
    size_t count = calc_infix_trace_count(trace), first = keypad ? 1 : 2;
    bool ok = trace && calculator && entry && calc_set_mode(calculator, CALC_INFIX) &&
              calc_set_precision(calculator, 256) &&
              calc_set_angle_mode(calculator, degrees ? CALC_DEGREES : CALC_RADIANS) &&
              count > first + 1 && !calc_infix_trace_step(trace, count);
    const calc_infix_step_t *clear = calc_infix_trace_step(trace, first - 1);
    if (ok)
        ok = clear && clear->action == CALC_INFIX_CLEAR && !strcmp(clear->key, keypad ? "AC" : "Backspace") &&
             !*clear->display && calc_action(calculator, "clear");
    for (size_t i = first; ok && i + 1 < count; ++i) {
        const calc_infix_step_t *step = calc_infix_trace_step(trace, i);
        ok = step && step->action == (keypad ? CALC_INFIX_KEYPAD : CALC_INFIX_TYPE) && step->input &&
                 string_append_cstr(entry, step->input) >= 0 && !strcmp(string_c_str(entry), step->display);
        number_t premature = calc_result(calculator);
        ok = !num_is_finite(premature) && ok;
        num_destroy(&premature);
    }
    const calc_infix_step_t *evaluate = calc_infix_trace_step(trace, count - 1);
    if (ok) {
        string_t *label = fmt_string("Infix {mode} {kind} {source}", FMT(mode, degrees ? "DEG" : "RAD"),
                                     FMT(kind, index ? "complex" : "arithmetic"), FMT(source, keypad ? "keypad" : "keyboard"));
        ok = evaluate && evaluate->action == CALC_INFIX_EVALUATE && !strcmp(evaluate->key, keypad ? "=" : "Enter") &&
             (keypad || !strcmp(string_c_str(entry), lesson->infix)) && calc_enter(calculator, string_c_str(entry)) &&
             guide_result(string_c_str(label), calc_result_text(calculator), evaluate->display);
        string_free(label);
    }
    string_free(entry);
    calc_free(calculator);
    calc_infix_trace_free(trace);
    return ok;
}

static bool infix_tutorial_run(size_t index, bool degrees)
{
    bool keyboard = infix_tutorial_source_run(index, degrees, false);
    return infix_tutorial_source_run(index, degrees, true) && keyboard;
}

static void readme_calculator_infix_sequences(void)
{
    bool ok = !calc_infix_trace_step(NULL, 0) && !calc_infix_trace_count(NULL);
    for (unsigned mode = 0; mode < 2; ++mode)
        for (size_t i = 0; i < calc_tutorial_count(); ++i)
            ok = infix_tutorial_run(i, mode == 0) && ok;
    TEST_ASSERT_TRUE(ok, "Infix keyboard characters and actual keypad fragments produce the documented answer on Enter or =");
}

static void readme_calculator_direct_rpn_functions(void)
{
    calc_t *calculator = calc_new(), *reference = calc_new();
    bool ok = calculator && reference && calc_set_mode(calculator, CALC_RPN) &&
              calc_set_angle_mode(calculator, CALC_DEGREES) && calc_set_precision(calculator, 256) &&
              calc_set_precision(reference, 256);
    if (ok) {
        ok = calc_apply(calculator, "square", "2") && calc_depth(calculator) == 1 &&
             tutorial_value(reference, calc_result(calculator), "4") &&
             guide_result("RPN 2 x²", calc_result_text(calculator), "4");
        ok = calc_action(calculator, "clear") && calc_apply(calculator, "sin", "30") &&
             calc_depth(calculator) == 1 && tutorial_value(reference, calc_result(calculator), "0.5") &&
             guide_result("RPN DEG 30 sin", calc_result_text(calculator), "0.5") && ok;
    }
    calc_free(reference); calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "RPN functions commit a pending operand directly without an intervening Enter");
}

static void readme_calculator_radian_cardinals(void)
{
    NUM_SCOPE(scope);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, 512) && calc_set_angle_mode(calculator, CALC_RADIANS) &&
              calc_enter(calculator, "sin(pi)");
    ok = guide_result("RAD sin(π)", calc_result_text(calculator), "0.0") && ok;
    ok = calc_enter(calculator, "cos(pi/2)") && ok;
    ok = guide_result("RAD cos(π/2)", calc_result_text(calculator), "0.0") && ok;
    ok = calc_enter(calculator, "sin(pi+1e-100)") && ok;
    number_t small = calc_result(calculator), expected = num_create_from_string("-1e-100");
    ok = !num_is_zero(small) && num_lt(num_abs(num_div(num_sub(small, expected), expected)),
                                    num_create_from_string("1e-50")) && ok;
    ok = guide_result("RAD near π", fmt_string("≈{small:0.0(11)E+00}", FMT(small)),
                      "≈-1.00000000000E-100") && ok;
    calc_free(calculator);
    TEST_ASSERT_TRUE(ok, "known radian zeros are exact while a resolved native offset remains visible and nonzero");
}

/* Keep the guide's worked examples in the README group, after every ordinary test. */
void run_calc_guide_readme_examples(void)
{
    TEST_RUN_IN_GROUP(readme_calculator_user_guide, readme_examples, "calculator,readme,user-guide,output");
    TEST_RUN_IN_GROUP(readme_calculator_rpn_walkthroughs, readme_examples, "calculator,readme,rpn,walkthrough,output");
    TEST_RUN_IN_GROUP(readme_calculator_practice, readme_examples, "calculator,readme,rpn,practice,output");
    TEST_RUN_IN_GROUP(readme_calculator_direct_rpn_functions, readme_examples, "calculator,readme,rpn,pending,output");
    TEST_RUN_IN_GROUP(readme_calculator_infix_sequences, readme_examples, "calculator,readme,infix,walkthrough,output");
    TEST_RUN_IN_GROUP(readme_calculator_radian_cardinals, readme_examples, "calculator,readme,replay,radians,output");
}
