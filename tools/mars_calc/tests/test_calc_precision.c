/**
 * @file test_calc_precision.c
 * @brief Independent accuracy checks for guarded real, complex and degree-mode calculator round trips.
 *
 * SQL specifies dyadic reference values and short operation sequences. Both entry modes must retain working
 * guard bits, restore the caller's context and round non-zero output components to independently formatted
 * MPFR references at the chosen display precision. Unguarded native execution measures the original rounding
 * loss without weakening the accuracy check. Complete complex displays also check scale-independent direction
 * rounding, exact components, retained clipboard values and precision-dependent visibility. These are ordinary
 * tests, independent of GTK and memory tools.
 */
#include <complex.h>
#ifdef MARS_BENCHMARK_REFERENCES
#include <mpfr.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "qcomplex-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#include "mars_precision.h"
#include "calc_engine.h"
#include "calc_functions.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_core_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_calc_precision.h"

static bool precision_steps(calc_t *calculator, number_t *native, const char *steps, calc_angle_mode_t angles)
{
    unsigned count = 0;
    while (*steps && count++ < 8) {
        const char *end = strchr(steps, ' ');
        size_t length = end ? (size_t)(end - steps) : strlen(steps);
        char name[32];
        if (!length || length >= sizeof name)
            return false;
        memcpy(name, steps, length);
        name[length] = 0;
        const calc_operation_t *operation = calc_operation_find(name);
        const calc_function_t *function = calc_function_find(name);
        if (!operation || !function || function->minimum_arity != 1 || function->maximum_arity != 1)
            return false;
        if (calculator) {
            bool ok = calc_mode(calculator) == CALC_RPN ? calc_apply(calculator, name, "") :
                                                        calc_apply_answer(calculator, name, 1);
            if (!ok)
                return false;
        } else {
            number_t result = calc_operation_run(operation, native, 1, angles);
            num_destroy(native);
            *native = result;
            if (!num_is_finite(result))
                return false;
        }
        steps = end ? end + 1 : steps + length;
    }
    return !*steps && count > 0;
}

static bool precision_component(number_t actual, number_t expected, unsigned bits)
{
    /* SQL references are exactly representable dyadics; reject fixtures that would lose information here. */
    double reference = num_to_double(expected);
    number_t exact = num_create_from_double(reference);
    bool ok = num_eq(expected, exact);
    num_destroy(&exact);
    if (num_is_zero(expected))
        return ok;
#ifdef MARS_BENCHMARK_REFERENCES
    mpfr_t target;
    mpfr_init2(target, bits + 128);
    mpfr_set_d(target, reference, MPFR_RNDN);
    char *digits = NULL;
    int length = mpfr_asprintf(&digits, "%.*Rg", (int)mars_precision_digits(bits), target);
#else
    string_t *formatted = string_sprintf("%.*g", (int)mars_precision_digits(bits), reference);
    const char *digits = formatted ? string_c_str(formatted) : NULL;
    int length = formatted ? (int)string_byte_length(formatted) : -1;
#endif
    string_t *shown = calc_value_text(actual, bits);
    bool point = length >= 0 && !strpbrk(digits, ".eE");
    ok = ok && length >= 0 && shown && string_byte_length(shown) == (size_t)length + (point ? 2 : 0) &&
         !strncmp(string_c_str(shown), digits, (size_t)length) &&
         !strcmp(string_c_str(shown) + length, point ? ".0" : "");
    string_free(shown);
#ifdef MARS_BENCHMARK_REFERENCES
    mpfr_free_str(digits);
    mpfr_clear(target);
#else
    string_free(formatted);
#endif
    return ok;
}

static void test_precision_roundtrip_case(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    unsigned bits = row->precision;
    const char *steps = string_c_str(row->operation);
    bool degrees = !strncmp(steps, "degrees:", 8);
    if (degrees)
        steps += 8;
    calc_angle_mode_t angles = degrees ? CALC_DEGREES : CALC_RADIANS;
    num_set_default_prec_bits(bits + 128);
    number_t expected = num_create_from_text(row->expected);
    const char *error = NULL;
    num_set_default_prec_bits(bits);
    number_t baseline = calc_parse(string_c_str(row->input), NUM_NAN, &error, angles);
    bool ok = !error && num_is_finite(baseline) && precision_steps(NULL, &baseline, steps, angles);
    num_set_default_prec_bits(bits + 128);
    number_t baseline_error = num_abs(num_sub(baseline, expected));
    for (unsigned mode = CALC_INFIX; mode <= CALC_RPN; ++mode) {
        calc_t *calculator = calc_new();
        bool valid = calculator && calc_set_precision(calculator, bits) && calc_set_mode(calculator, mode) &&
                     calc_set_angle_mode(calculator, angles) && calc_enter(calculator, string_c_str(row->input));
        valid = valid && precision_steps(calculator, NULL, steps, angles);
        number_t actual = calc_result(calculator), residual = num_abs(num_sub(actual, expected));
        number_t original = num_clone(actual);
        string_t *clipboard_before = calc_result_input_text(calculator);
        string_t *shown = calc_result_text(calculator);
        string_t *reference = calc_value_text(number_with_display(expected, NUM_DISPLAY_FLOATING), bits);
        string_t *clipboard_after = calc_result_input_text(calculator);
        number_t scale = num_abs(expected);
        if (num_lt(scale, NUM_ONE))
            scale = num_clone(NUM_ONE);
        number_t tolerance = num_mul(scale, num_pow10(-(int)mars_precision_digits(bits)));
        number_t real = num_real_part(actual), imaginary = num_imag_part(actual);
        number_t expected_real = num_real_part(expected), expected_imaginary = num_imag_part(expected);
        valid = shown && reference && !string_compare(shown, reference) && clipboard_before && clipboard_after &&
                !string_compare(clipboard_before, clipboard_after) && num_eq(actual, original) &&
                num_is_finite(actual) && num_le(residual, tolerance) &&
                precision_component(real, expected_real, bits) && precision_component(imaginary, expected_imaginary, bits) &&
                calc_precision(calculator) == bits && num_get_default_prec_bits() == bits + 128 && valid;
        if (num_eq(expected, NUM_I) && !num_is_zero(baseline_error))
            valid = num_le(num_mul(residual, num_create_from_long(256)), baseline_error) && valid;
        string_t *detail = fmt_string("mode={mode}; chosen={digits} digits; stored={stored} bits; "
                                     "error={residual:.6n}; unguarded error={baseline_error:.6n}",
                                     FMT(mode, mode == CALC_RPN ? "RPN" : "Infix"),
                                     FMT(digits, mars_precision_digits(bits)), FMT(stored, num_get_prec_bits(actual)),
                                     FMT(residual), FMT(baseline_error));
        test_detail_output("%s", detail ? string_c_str(detail) : "Cannot format round-trip residuals");
        string_free(detail);
        string_free(clipboard_after);
        string_free(reference);
        string_free(shown);
        string_free(clipboard_before);
        ok = valid && ok;
        num_destroy(&actual);
        calc_free(calculator);
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "guarded round trips retain chosen output digits, improve complex residuals and preserve context");
}

static void test_exact_presentation_case(const test_database_case_t *row)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits(), high = row->precision + 1024;
    num_set_default_prec_bits(high);
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_precision(calculator, high) && calc_enter(calculator, string_c_str(row->input));
    number_t original = calc_result(calculator);
    string_t *reference = num_to_string(original);
    num_set_default_prec_bits(53);
    string_t *clipboard = calc_result_input_text(calculator);
    string_t *fraction = calc_result_present(calculator, CALC_FRACTION);
    ok = clipboard && !string_compare(clipboard, row->expected) && reference && fraction &&
         !string_compare(fraction, reference) && num_get_default_prec_bits() == 53 && ok;
    num_set_default_prec_bits(high);
    number_t after = calc_result(calculator);
    ok = num_is_exact(original) && num_is_exact(after) && num_eq(original, after) && ok;
    string_free(fraction);
    string_free(clipboard);
    string_free(reference);
    calc_free(calculator);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "clipboard and fraction presentation retain exact stored components under a smaller caller budget");
}

static void test_complex_display_case(const void *data)
{
    const test_database_case_t *row = data;
    if (!strcmp(string_c_str(row->operation), "clipboard")) {
        test_exact_presentation_case(row);
        return;
    }
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(row->precision + 1024);
    const char *error = NULL;
    number_t value = !strcmp(string_c_str(row->operation), "native") ? num_create_from_text(row->input) :
                     calc_parse(string_c_str(row->input), NUM_NAN, &error, CALC_RADIANS);
    if (!strcmp(string_c_str(row->operation), "double")) {
        number_t real = num_real_part(value), imaginary = num_imag_part(value);
        number_t machine = num_create_from_cdouble(CMPLX(num_to_double(real), num_to_double(imaginary)));
        num_destroy(&value);
        value = machine;
    } else if (!strcmp(string_c_str(row->operation), "qcomplex")) {
        num_destroy(&value);
        value = num_create_from_qcomplex(qc_from_text(row->input));
    }
    number_t original = num_clone(value);
    size_t bits = num_get_prec_bits(value), context = num_get_default_prec_bits();
    string_t *before = num_to_string(value);
    string_t *shown = calc_value_text(value, row->precision);
    string_t *after = num_to_string(value);
    bool ok = !error && shown && !string_compare(shown, row->expected) && before && after &&
              !string_compare(before, after) && num_eq(value, original) && num_get_prec_bits(value) == bits &&
              num_get_default_prec_bits() == context;
    test_detail_output("actual = %s\n        expected = %s", shown ? string_c_str(shown) : "invalid",
                       string_c_str(row->expected));
    string_free(after);
    string_free(shown);
    string_free(before);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "relative complex display preserves exact components, numeric values and the caller's context");
}

static void test_complex_display_precision(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(512);
    const char *error = NULL;
    number_t value = calc_parse("1e-70+i", NUM_NAN, &error, CALC_RADIANS);
    number_t original = num_clone(value);
    string_t *coarse = calc_value_text(value, 190), *fine = calc_value_text(value, 320);
    bool ok = !error && coarse && fine && !strcmp(string_c_str(coarse), "i") &&
              !strcmp(string_c_str(fine), "1e-70 + i") && num_eq(value, original) &&
              num_get_default_prec_bits() == 512;
    string_free(fine);
    string_free(coarse);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "increasing display precision reveals a retained approximate complex component");
}

static void test_large_integer_presentation(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    calc_t *calculator = calc_new();
    bool ok = calculator && calc_set_mode(calculator, CALC_RPN) && calc_set_precision(calculator, 256) &&
              calc_enter(calculator, "1000000") && calc_apply(calculator, "fibonacci", "");
    number_t original = calc_result(calculator);
#ifdef MARS_BENCHMARK_REFERENCES
    mpz_t expected;
    mpz_init(expected);
    mpz_fib_ui(expected, 1000000);
    mpfr_t reference;
    mpfr_init2(reference, 6656);
#else
    num_set_default_prec_bits(6656);
    number_t exact_reference = num_fibonacci(1000000);
    number_t reference = num_as_inexact_real_prec(exact_reference, 6656);
    num_destroy(&exact_reference);
    num_set_default_prec_bits(saved);
#endif
    const unsigned precisions[] = {256, 512, 79, 256};
    for (size_t i = 0; i < sizeof precisions / sizeof *precisions; ++i) {
        unsigned bits = precisions[i], line = 9;
        unsigned working = 6656;
#ifdef MARS_BENCHMARK_REFERENCES
        mpfr_set_prec(reference, working);
        mpfr_set_z(reference, expected, MPFR_RNDN);
#endif
        ok = calc_set_precision(calculator, bits) && ok;
        num_set_default_prec_bits(53);
#ifdef MARS_BENCHMARK_REFERENCES
        char *rounded = NULL;
        int bytes = mpfr_asprintf(&rounded, "%.*Rg", (int)mars_precision_digits(bits), reference);
#else
        string_t *rounded_text = calc_value_text(reference, bits);
        const char *rounded = rounded_text ? string_c_str(rounded_text) : NULL;
        int bytes = rounded_text ? (int)string_byte_length(rounded_text) : -1;
#endif
        string_t *answer = calc_result_text(calculator), *clipboard = calc_result_input_text(calculator);
        string_t *fraction = calc_result_present(calculator, CALC_FRACTION);
        number_t retained = calc_result(calculator), x = calc_stack_value(calculator, 0);
        string_t *grid = calc_value_grid_text(x, bits, false, &line);
#ifdef MARS_BENCHMARK_REFERENCES
        mpfr_exp_t exponent;
        char *digits = mpfr_get_str(NULL, &exponent, 10, 0, reference, MPFR_RNDN);
        long shift = digits ? (long)exponent - (long)strlen(digits) : 0;
        string_t *literal = digits ? fmt_string("{digits}e{shift}", FMT(digits), FMT(shift)) : NULL;
#else
        unsigned digits = (unsigned)num_get_prec_digits(reference) + 3;
        string_t *reference_mask = fmt_string("{{reference:.{digits}n}}", FMT(digits));
        string_t *literal = reference_mask ? fmt_string(string_c_str(reference_mask), FMT(reference)) : NULL;
        string_free(reference_mask);
#endif
        num_set_default_prec_bits(working);
        number_t rounded_reference = literal ? num_create_from_text(literal) : NUM_NAN;
        number_t copied = clipboard ? num_create_from_text(clipboard) : NUM_NAN;
        num_set_default_prec_bits(53);
        test_detail_output("large integer: selected=%u; stored=%zu; clipboard=%zu; display=%d; grid=%d; "
                           "fraction=%d; reference=%d; copied=%d", bits, num_get_prec_bits(retained),
                           clipboard ? string_byte_length(clipboard) : 0,
                           answer && rounded && !strcmp(string_c_str(answer), rounded),
                           answer && grid && !string_compare(answer, grid),
                           answer && fraction && !string_compare(answer, fraction),
                           num_eq(retained, rounded_reference), num_eq(copied, retained));
        ok = bytes > 0 && answer && grid && fraction && clipboard && string_byte_length(clipboard) < 2200 &&
             !strcmp(string_c_str(answer), rounded) && !string_compare(answer, grid) &&
             !string_compare(answer, fraction) &&
             !num_is_exact(retained) && num_get_prec_bits(retained) == working &&
             num_eq(retained, rounded_reference) && num_eq(x, rounded_reference) && num_eq(copied, retained) && !line &&
             num_get_default_prec_bits() == 53 && ok;
        if (bits == 256)
            ok = num_eq(retained, original) && ok;
        num_destroy(&copied);
        num_destroy(&rounded_reference);
        string_free(literal);
#ifdef MARS_BENCHMARK_REFERENCES
        mpfr_free_str(digits);
#endif
        string_free(grid);
        string_free(fraction);
        string_free(clipboard);
        string_free(answer);
#ifdef MARS_BENCHMARK_REFERENCES
        mpfr_free_str(rounded);
#else
        string_free(rounded_text);
#endif
    }
    /* Once excess integer digits are discarded, adding one below the retained precision has no effect. */
    ok = calc_action(calculator, "dup") && calc_enter(calculator, "1") && calc_apply(calculator, "+", "") &&
         calc_action(calculator, "swap") && calc_apply(calculator, "-", "") && ok;
    number_t difference = calc_result(calculator);
    ok = num_is_zero(difference) && num_display_kind(difference) == NUM_DISPLAY_FLOATING && ok;
#ifdef MARS_BENCHMARK_REFERENCES
    mpfr_clear(reference);
    mpz_clear(expected);
#else
    num_destroy(&reference);
#endif
    calc_free(calculator);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "large integer results retain 6656 stored bits in X and Copy while display uses selected precision");
}

/* Register ordinary accuracy checks before the suite's README examples. */
void run_calc_precision_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "calculator.guard_roundtrips", "tests.run_calc_precision_tests",
                            test_precision_roundtrip_case);
    test_run_database_cases(__FILE__, __LINE__, "calculator.complex_display", "tests.run_calc_precision_tests.display",
                            test_complex_display_case);
    RUN_TEST_CASE_TAGS(test_complex_display_precision, "calculator,precision,complex,display");
    RUN_TEST_CASE_TAGS(test_large_integer_presentation, "calculator,precision,integer,display");
}
