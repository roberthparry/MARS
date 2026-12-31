/**
 * @file test_number_arithmetic_oracles.c
 * @brief Public Number arithmetic checked against persistent independently generated numerical answers.
 *
 * Exact products, factorials, powers, Cartesian arithmetic and elementary functions consume the
 * stored SQL oracle cases without linking a reference arithmetic library. Shared fixture parsing
 * preserves signed zeros and complete rational answers. Precision, source ownership and every host
 * rounding direction are checked independently. Registration remains in the public-contract
 * coordinator to preserve existing case identities; these callbacks do not create a separate suite.
 */
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "string-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_number.h"
#define MARS_TEST_NUMBER_ARITHMETIC_ORACLES_INTERNAL_ACCESS
#include "test_number_arithmetic_oracles.h"

/* Parse two independent coordinates without discarding either zero's sign. */
static number_t power_fixture_pair(const char *text)
{
    string_t *source = string_new_with(text);
    size_t count = 0;
    string_t **parts = source ? string_split(source, ";", &count) : NULL;
    number_t real = count == 2 ? num_create_from_string(string_c_str(parts[0])) : NUM_NAN;
    number_t imaginary = count == 2 ? num_create_from_string(string_c_str(parts[1])) : NUM_NAN;
    number_t result = num_create_from_parts(real, imaginary);
    num_destroy(&real); num_destroy(&imaginary);
    string_split_free(parts, count);
    string_free(source);
    return result;
}

/* MPC and the established MARS power path choose different zero sides after exact Cartesian cancellation.
 * Compare their numerical coordinates here; the separate zero-side regression preserves MARS's convention. */
static bool power_fixture_equal(number_t actual, number_t expected, bool complex)
{
    if (!num_eq(actual, expected))
        return false;
    if (!complex)
        return !num_is_zero(expected) ||
               (bool)signbit(num_to_double(actual)) == (bool)signbit(num_to_double(expected));
    number_t a[2] = {num_real_part(actual), num_imag_part(actual)};
    number_t e[2] = {num_real_part(expected), num_imag_part(expected)};
    bool equal = num_eq(a[0], e[0]) && num_eq(a[1], e[1]);
    for (unsigned i = 0; i < 2; ++i) {
        num_destroy(a + i); num_destroy(e + i);
    }
    return equal;
}

/* Native Cartesian operations retain independent answers without changing source owners or host mode. */
static void test_complex_sum_fixture(const test_database_case_t *row, const char *input)
{
    string_t *text = string_new_with(input);
    size_t count = 0;
    string_t **parts = text ? string_split(text, "|", &count) : NULL;
    number_t left = count == 2 ? power_fixture_pair(string_c_str(parts[0])) : NUM_NAN;
    number_t right = count == 2 ? power_fixture_pair(string_c_str(parts[1])) : NUM_NAN;
    number_t expected = power_fixture_pair(string_c_str(row->expected));
    number_t a = num_clone(left), b = num_clone(right);
    number_t left_parts[] = {num_real_part(left), num_imag_part(left)};
    number_t right_parts[] = {num_real_part(right), num_imag_part(right)};
    string_split_free(parts, count); string_free(text);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    size_t precision = num_get_default_prec_bits();
    bool equal = count == 2, unchanged = true;
    for (unsigned m = 0; m < sizeof modes / sizeof *modes; ++m) {
        equal = fesetround(modes[m]) == 0 && equal;
        const char *operation = string_c_str(row->operation);
        bool multiply = !strcmp(operation, "complex_multiply"), square = !strcmp(operation, "complex_square");
        bool divide = !strcmp(operation, "complex_divide"), reciprocal = !strcmp(operation, "complex_reciprocal");
        bool power = !strcmp(operation, "complex_general_power");
        bool acosh = !strcmp(operation, "complex_acosh"), root = !strcmp(operation, "complex_square_root");
        number_t result = root ? num_sqrt(left) : acosh ? num_acosh(left) :
            power ? num_pow(left, right) : reciprocal ? num_inv(right) :
            divide ? num_div(left, right) :
            multiply ? num_mul(left, right) : square ? num_sqr(left) :
            !strcmp(operation, "complex_add") ? num_add(left, right) : num_sub(left, right);
        if (reciprocal) {
            number_t generic = num_div(NUM_ONE, right);
            equal = power_fixture_equal(generic, result, true) && equal;
            num_destroy(&generic);
        }
        number_t actual_parts[] = {num_real_part(result), num_imag_part(result)};
        number_t expected_parts[] = {num_real_part(expected), num_imag_part(expected)};
        equal = power_fixture_equal(actual_parts[0], expected_parts[0], false) &&
                power_fixture_equal(actual_parts[1], expected_parts[1], false) && equal;
        unchanged = num_eq(left, a) && num_eq(right, b) && fegetround() == modes[m] &&
                    num_get_default_prec_bits() == precision && unchanged;
        num_destroy(&result);
        for (unsigned part = 0; part < 2; ++part) {
            if (!multiply && !square && !divide && !reciprocal && !power && !acosh && !root) {
                number_t scalar = !strcmp(operation, "complex_add") ?
                    num_add(left_parts[part], right_parts[part]) : num_sub(left_parts[part], right_parts[part]);
                equal = power_fixture_equal(scalar, expected_parts[part], false) && equal;
                num_destroy(&scalar);
            }
            num_destroy(actual_parts + part); num_destroy(expected_parts + part);
        }
    }
    for (unsigned part = 0; part < 2; ++part) {
        num_destroy(left_parts + part); num_destroy(right_parts + part);
    }
    fesetround(saved);
    TEST_ASSERT_TRUE(equal, "Cartesian arithmetic retains every independent result bit and signed zero");
    TEST_ASSERT_TRUE(unchanged, "Cartesian arithmetic preserves sources, precision and the hardware rounding direction");
}

/* Independently rounded real or Cartesian products remain distinct from single-rounding accumulation. */
static void test_real_accumulation_fixture(const test_database_case_t *row)
{
    bool complex = !strcmp(string_c_str(row->operation), "complex_addmul") ||
                   !strcmp(string_c_str(row->operation), "complex_submul");
    size_t count = 0, saved = num_get_default_prec_bits();
    string_t **parts = string_split(row->input, complex ? "|" : ";", &count);
    if (count != 4) {
        TEST_ASSERT_TRUE(false, "real accumulation fixture contains precision and three operands");
        string_split_free(parts, count);
        return;
    }
    size_t precision = (size_t)strtoull(string_c_str(parts[0]), NULL, 10);
    bool equal = !num_set_default_prec_bits(precision), unchanged = true;
    number_t values[3], before[3];
    for (unsigned part = 0; part < 3; ++part) {
        values[part] = complex ? power_fixture_pair(string_c_str(parts[part + 1])) :
                                num_create_from_string(string_c_str(parts[part + 1]));
        before[part] = num_clone(values[part]);
    }
    number_t expected = complex ? power_fixture_pair(string_c_str(row->expected)) :
                                 num_create_from_string(string_c_str(row->expected));
    bool subtract = !strcmp(string_c_str(row->operation), "real_submul") ||
                    !strcmp(string_c_str(row->operation), "complex_submul");
    int saved_mode = fegetround();
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned i = 0; i < sizeof modes / sizeof *modes; ++i) {
        equal = !fesetround(modes[i]) && equal;
        number_t answer = subtract ? num_submul(values[0], values[1], values[2]) :
                                    num_addmul(values[0], values[1], values[2]);
        equal = power_fixture_equal(answer, expected, complex) && equal;
        if (num_eq(values[1], values[2])) {
            number_t aliased = subtract ? num_submul(values[0], values[1], values[1]) :
                                         num_addmul(values[0], values[1], values[1]);
            equal = power_fixture_equal(aliased, expected, complex) && equal;
        }
        unchanged = num_get_default_prec_bits() == precision && fegetround() == modes[i] && unchanged;
        for (unsigned part = 0; part < 3; ++part) unchanged = num_eq(values[part], before[part]) && unchanged;
    }
    fesetround(saved_mode);
    num_set_default_prec_bits(saved);
    string_split_free(parts, count);
    TEST_ASSERT_TRUE(equal, "separately rounded floating accumulation matches every independent answer bit");
    TEST_ASSERT_TRUE(unchanged, "floating accumulation preserves sources, precision and host rounding mode");
}

/* Ten fixed test-only mappings select independent MPFR answers outside timed arithmetic. */
static void test_real_trigonometric_fixture(const test_database_case_t *row)
{
    static const struct {
        const char *name;
        number_t (*evaluate)(number_t);
    } operations[] = {
        {"real_trig_sin", num_sin}, {"real_trig_cos", num_cos},
        {"real_trig_sinh", num_sinh}, {"real_trig_cosh", num_cosh},
        {"real_trig_sec", num_sec}, {"real_trig_sech", num_sech},
        {"real_trig_tan", num_tan}, {"real_trig_tanh", num_tanh},
        {"real_trig_cot", num_cot}, {"real_trig_coth", num_coth}
    };
    number_t (*evaluate)(number_t) = NULL;
    for (size_t i = 0; i < sizeof operations / sizeof *operations; ++i)
        if (!strcmp(string_c_str(row->operation), operations[i].name)) evaluate = operations[i].evaluate;
    size_t count = 0, saved = num_get_default_prec_bits();
    string_t **parts = string_split(row->input, ";", &count);
    if (count != 2 || !evaluate) {
        TEST_ASSERT_TRUE(false, "trigonometric fixture identifies a function, precision and source");
        string_split_free(parts, count);
        return;
    }
    size_t precision = (size_t)strtoull(string_c_str(parts[0]), NULL, 10);
    bool equal = !num_set_default_prec_bits(precision), unchanged = true;
    number_t source = num_create_from_string(string_c_str(parts[1])), before = num_clone(source);
    number_t expected = num_create_from_string(string_c_str(row->expected));
    int saved_mode = fegetround();
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
        equal = !fesetround(modes[mode]) && equal;
        number_t answer = evaluate(source);
        equal = power_fixture_equal(answer, expected, false) && equal;
        unchanged = num_eq(source, before) && num_get_default_prec_bits() == precision &&
                    fegetround() == modes[mode] && unchanged;
    }
    fesetround(saved_mode);
    num_set_default_prec_bits(saved);
    string_split_free(parts, count);
    TEST_ASSERT_TRUE(equal, "circular and hyperbolic functions match every independent result bit");
    TEST_ASSERT_TRUE(unchanged, "circular and hyperbolic functions preserve source, precision and host mode");
}

/* Independent SQL answers cover canonical fraction squares and every exact bit of rounded finite powers. */
void test_number_arithmetic_oracle_case(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    NUM_SCOPE(scope);
    if (string_starts_with(row->operation, "real_trig_")) {
        test_real_trigonometric_fixture(row);
        return;
    }
    if (!strcmp(string_c_str(row->operation), "integer_bezout")) {
        size_t count = 0;
        string_t **parts = string_split(row->input, ";", &count);
        if (count != 2) {
            TEST_ASSERT_TRUE(false, "extended-GCD fixture contains two integer operands");
            string_split_free(parts, count);
            return;
        }
        number_t a = num_create_from_string(string_c_str(parts[0]));
        number_t b = num_create_from_string(string_c_str(parts[1])), before[] = {num_clone(a), num_clone(b)};
        number_t expected = num_create_from_string(string_c_str(row->expected));
        number_t gcd = {0}, x = {0}, y = {0};
        bool prepared = num_gcdext(a, b, &gcd, &x, &y) == 0;
        number_t left = prepared ? num_mul(a, x) : (number_t){0};
        number_t right = prepared ? num_mul(b, y) : (number_t){0};
        number_t identity = prepared ? num_add(left, right) : (number_t){0};
        TEST_ASSERT_TRUE(prepared && num_is_exact(gcd) && num_eq(gcd, expected) && num_eq(identity, expected),
                         "signed extended GCD matches the independent divisor and exact Bezout identity");
        TEST_ASSERT_TRUE(num_eq(a, before[0]) && num_eq(b, before[1]) && num_get_default_prec_bits() == saved,
                         "extended GCD preserves both borrowed operands and the precision default");
        string_split_free(parts, count);
        return;
    }
    if (!strcmp(string_c_str(row->operation), "integer_factorial")) {
        unsigned long index;
        number_t input = num_create_from_string(string_c_str(row->input));
        bool prepared = num_to_ulong(input, &index);
        number_t answer = prepared ? num_factorial(index) : (number_t){0};
        number_t expected = num_create_from_string(string_c_str(row->expected));
        TEST_ASSERT_TRUE(prepared && num_is_exact(answer) && num_eq(answer, expected),
                         "factorial retains every independent exact integer digit across algorithm boundaries");
        TEST_ASSERT_TRUE(num_get_default_prec_bits() == saved, "exact factorial preserves the precision default");
        return;
    }
    if (!strcmp(string_c_str(row->operation), "real_addmul") || !strcmp(string_c_str(row->operation), "real_submul") ||
        !strcmp(string_c_str(row->operation), "complex_addmul") || !strcmp(string_c_str(row->operation), "complex_submul")) {
        test_real_accumulation_fixture(row);
        return;
    }
    bool general_power = !strcmp(string_c_str(row->operation), "real_general_power");
    bool bessel = !strcmp(string_c_str(row->operation), "real_bessel_j");
    bool bessel_second = !strcmp(string_c_str(row->operation), "real_bessel_y");
    if (general_power || bessel || bessel_second || !strcmp(string_c_str(row->operation), "real_argument")) {
        number_t (*evaluate)(number_t, number_t) = general_power ? num_pow : bessel ? num_bessel_J :
                                                 bessel_second ? num_bessel_Y : num_atan2;
        size_t count = 0;
        string_t **parts = string_split(row->input, ";", &count);
        if (count != 3) {
            TEST_ASSERT_TRUE(false, "real paired-function fixture contains precision and two operands");
            string_split_free(parts, count);
            return;
        }
        size_t precision = (size_t)strtoull(string_c_str(parts[0]), NULL, 10);
        bool prepared = num_set_default_prec_bits(precision) == 0;
        number_t base = num_create_from_string(string_c_str(parts[1]));
        number_t exponent = num_create_from_string(string_c_str(parts[2]));
        number_t before[] = {num_clone(base), num_clone(exponent)};
        number_t expected = num_create_from_string(string_c_str(row->expected));
        int saved_mode = fegetround();
        const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        bool equal = prepared, unchanged = true;
        for (unsigned i = 0; i < sizeof modes / sizeof *modes; ++i) {
            equal = !fesetround(modes[i]) && equal;
            number_t answer = evaluate(base, exponent);
            equal = num_eq(answer, expected) && equal;
            unchanged = num_eq(base, before[0]) && num_eq(exponent, before[1]) &&
                        num_get_default_prec_bits() == precision && fegetround() == modes[i] && unchanged;
        }
        fesetround(saved_mode);
        num_set_default_prec_bits(saved);
        string_split_free(parts, count);
        TEST_ASSERT_TRUE(equal, "paired real functions match independent rounded MPFR results under every host mode");
        TEST_ASSERT_TRUE(unchanged, "paired real functions preserve original operands, precision defaults and host mode");
        return;
    }
    if (!strcmp(string_c_str(row->operation), "integer_addmul") ||
        !strcmp(string_c_str(row->operation), "integer_submul")) {
        size_t count = 0;
        string_t **parts = string_split(row->input, ";", &count);
        if (count != 3) {
            TEST_ASSERT_TRUE(false, "integer accumulation fixture contains three operands");
            string_split_free(parts, count);
            return;
        }
        number_t values[3], before[3];
        for (unsigned i = 0; i < 3; ++i) {
            values[i] = num_create_from_string(string_c_str(parts[i]));
            before[i] = num_clone(values[i]);
        }
        number_t expected = num_create_from_string(string_c_str(row->expected));
        bool subtract = !strcmp(string_c_str(row->operation), "integer_submul");
        number_t answer = subtract ? num_submul(values[0], values[1], values[2]) :
                                    num_addmul(values[0], values[1], values[2]);
        TEST_ASSERT_TRUE(num_is_exact(answer) && num_eq(answer, expected),
                         "signed integer accumulation matches the independent exact oracle");
        TEST_ASSERT_TRUE(num_eq(values[0], before[0]) && num_eq(values[1], before[1]) &&
                         num_eq(values[2], before[2]), "integer product accumulation leaves all inputs unchanged");
        if (num_eq(values[1], values[2])) {
            number_t aliased = subtract ? num_submul(values[0], values[1], values[1]) :
                                         num_addmul(values[0], values[1], values[1]);
            TEST_ASSERT_TRUE(num_eq(aliased, expected), "repeated integer factors retain exact square accumulation");
        }
        string_split_free(parts, count);
        return;
    }
    if (!strcmp(string_c_str(row->operation), "integer_next_prime") ||
        !strcmp(string_c_str(row->operation), "integer_previous_prime")) {
        number_t source = num_create_from_string(string_c_str(row->input)), before = num_clone(source);
        number_t expected = num_create_from_string(string_c_str(row->expected));
        number_t answer = !strcmp(string_c_str(row->operation), "integer_next_prime") ?
            num_next_prime(source) : num_prev_prime(source);
        TEST_ASSERT_TRUE(num_eq(answer, expected), "neighbour search agrees with independent wide-integer evidence");
        TEST_ASSERT_TRUE(num_eq(source, before), "neighbour searches preserve the original candidate");
        return;
    }
    if (!strcmp(string_c_str(row->operation), "integer_primality")) {
        number_t source = num_create_from_string(string_c_str(row->input)), before = num_clone(source);
        bool expected = strcmp(string_c_str(row->expected), "0") != 0;
        TEST_ASSERT_TRUE(num_is_prime(source) == expected, "independent primality evidence agrees with the fixture");
        TEST_ASSERT_TRUE(num_eq(source, before), "primality testing preserves its borrowed candidate");
        return;
    }
    if (!strcmp(string_c_str(row->operation), "rational_divide") ||
        !strcmp(string_c_str(row->operation), "rational_multiply")) {
        bool divide = !strcmp(string_c_str(row->operation), "rational_divide");
        size_t count = 0;
        string_t **parts = string_split(row->input, ";", &count);
        number_t numerator = count == 2 ? num_create_from_string(string_c_str(parts[0])) : NUM_NAN;
        number_t denominator = count == 2 ? num_create_from_string(string_c_str(parts[1])) : NUM_NAN;
        number_t before[] = {num_clone(numerator), num_clone(denominator)};
        number_t expected = num_create_from_string(string_c_str(row->expected));
        int saved_mode = fegetround();
        const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        bool equal = count == 2, unchanged = true;
        for (unsigned mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
            equal = !fesetround(modes[mode]) && equal;
            number_t answer = divide ? num_div(numerator, denominator) : num_mul(numerator, denominator);
            equal = num_is_exact(answer) && num_eq(answer, expected) && equal;
            unchanged = num_eq(numerator, before[0]) && num_eq(denominator, before[1]) &&
                        fegetround() == modes[mode] && num_get_default_prec_bits() == saved && unchanged;
        }
        fesetround(saved_mode);
        TEST_ASSERT_TRUE(equal, "rational products and quotients agree with independently reduced exact results");
        TEST_ASSERT_TRUE(unchanged, "cross cancellation preserves both source operands, precision and host mode");
        string_split_free(parts, count);
        return;
    }
    if (!strcmp(string_c_str(row->operation), "rational_square")) {
        number_t source = num_create_from_string(string_c_str(row->input)), before = num_clone(source);
        number_t expected = num_create_from_string(string_c_str(row->expected));
        number_t squared = num_sqr(source), repeated = num_mul(source, source), copied = num_mul(source, before);
        number_t opposite = num_neg(before), signed_product = num_mul(source, opposite);
        TEST_ASSERT_TRUE(num_is_exact(squared) && num_eq(squared, expected) && num_eq(repeated, expected) &&
                         num_eq(copied, expected) && num_eq(signed_product, num_neg(expected)),
                         "canonical short and wide fraction products agree with independently reduced squares");
        TEST_ASSERT_TRUE(num_eq(source, before), "fraction squaring leaves borrowed operands unchanged");
        return;
    }
    char *end = NULL;
    unsigned long bits = strtoul(string_c_str(row->input), &end, 10);
    long exponent = *end == ' ' ? strtol(end + 1, &end, 10) : LONG_MAX;
    bool parsed = *end == ' ' && exponent >= INT_MIN && exponent <= INT_MAX &&
                  num_set_default_prec_bits(bits) == 0;
    TEST_ASSERT_TRUE(parsed, "select the independent finite-power precision and exponent");
    if (!parsed)
        return;
    if (!strcmp(string_c_str(row->operation), "complex_add") ||
        !strcmp(string_c_str(row->operation), "complex_subtract") ||
        !strcmp(string_c_str(row->operation), "complex_multiply") ||
        !strcmp(string_c_str(row->operation), "complex_square") ||
        !strcmp(string_c_str(row->operation), "complex_divide") ||
        !strcmp(string_c_str(row->operation), "complex_reciprocal") ||
        !strcmp(string_c_str(row->operation), "complex_general_power") ||
        !strcmp(string_c_str(row->operation), "complex_acosh") ||
        !strcmp(string_c_str(row->operation), "complex_square_root")) {
        test_complex_sum_fixture(row, end + 1);
        num_set_default_prec_bits(saved);
        return;
    }
    bool complex = !strcmp(string_c_str(row->operation), "complex_integer_power");
    bool reciprocal = !strcmp(string_c_str(row->operation), "real_reciprocal");
    bool exponential = !strcmp(string_c_str(row->operation), "real_exp2");
    bool elementary = !strcmp(string_c_str(row->operation), "real_logarithm") ||
                      !strcmp(string_c_str(row->operation), "real_elementary");
    static number_t (*const functions[])(number_t) = {
        num_log, num_log1p, num_log2, num_log10, num_asinh, num_acosh, num_atanh,
        num_erf, num_erfc, num_exp, num_expm1, num_gamma, num_lgamma, num_cubrt, num_acos, num_asin, num_sqrt,
        num_exp2, num_exp10
    };
    if (elementary && (unsigned long)exponent >= sizeof functions / sizeof *functions) {
        TEST_ASSERT_TRUE(false, "select a recorded elementary family");
        num_set_default_prec_bits(saved);
        return;
    }
    number_t source = complex ? power_fixture_pair(end + 1) : num_create_from_string(end + 1);
    number_t before = num_clone(source);
    bool paired_result = complex || (elementary && strchr(string_c_str(row->expected), ';'));
    number_t expected = paired_result ? power_fixture_pair(string_c_str(row->expected)) :
                                       num_create_from_string(string_c_str(row->expected));
    number_t integer = num_create_from_long(exponent);
    char exponent_text[48];
    snprintf(exponent_text, sizeof exponent_text, "%ld.0", exponent);
    number_t floating_integer = num_create_from_string(exponent_text);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_rounding = fegetround();
    bool results_agree = true, unchanged = true, modes_selected = true;
    for (size_t i = 0; i < sizeof modes / sizeof *modes; ++i) {
        modes_selected = fesetround(modes[i]) == 0 && modes_selected;
        number_t result = elementary ? functions[exponent](source) :
            exponential ? num_exp2(source) : reciprocal ? num_inv(source) : num_pow_int(source, (int)exponent);
        number_t generic = elementary ? functions[exponent](before) :
            exponential ? num_exp2(before) : reciprocal ? num_div(NUM_ONE, source) : num_pow(source, integer);
        number_t captured = exponential || elementary ? num_clone(generic) :
            num_to_double(floating_integer) == (double)exponent ?
                reciprocal ? num_clone(result) : num_pow(source, floating_integer) : num_clone(generic);
        results_agree = power_fixture_equal(result, expected, paired_result) &&
                        power_fixture_equal(generic, expected, paired_result) &&
                        power_fixture_equal(captured, expected, paired_result) && results_agree;
        unchanged = num_eq(source, before) && num_get_default_prec_bits() == bits &&
                    fegetround() == modes[i] && unchanged;
        num_destroy(&result); num_destroy(&generic); num_destroy(&captured);
    }
    fesetround(saved_rounding);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(modes_selected, "select the arithmetic hardware rounding directions");
    TEST_ASSERT_TRUE(results_agree, "finite arithmetic agrees with every independently recorded result bit");
    TEST_ASSERT_TRUE(unchanged, "finite powers preserve borrowed inputs, the selected precision and hardware mode");
}

/* Mixed budgets must retain multiply-then-add semantics and independent owner lifetimes. */
void test_floating_accumulation_boundaries(void)
{
    const size_t budgets[][3] = {{53, 53, 53}, {512, 53, 106}, {53, 256, 512}, {106, 512, 53},
                                 {1024, 513, 768}, {513, 768, 1024}, {2048, 1024, 513}};
    const char *const inputs[][3] = {{"0.7", "1.23456789", "-0.875"}, {"1e300", "-1e300", "1.0"},
                                    {"1e-300", "1e-200", "-1e-100"}, {"-0.0", "0.0", "-0.0"},
                                    {"0.7+0.125i", "1.23456789-0.875i", "-0.875+0.5i"},
                                    {"1e300-1e-300i", "-1e300+1e-300i", "1.0+0.0i"},
                                    {"-0.474375-0.175i", "0.7+0.125i", "0.7+0.125i"},
                                    {"7/13+0.125i", "pi-0.875i", "-0.875+0.5i"}};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    size_t saved = num_get_default_prec_bits();
    int saved_mode = fegetround();
    bool equal = true, independent = true;
    for (size_t budget = 0; budget < sizeof budgets / sizeof *budgets; ++budget) {
        for (size_t input = 0; input < sizeof inputs / sizeof *inputs; ++input) {
            NUM_SCOPE(scope);
            number_t values[3], originals[3];
            for (unsigned part = 0; part < 3; ++part) {
                num_set_default_prec_bits(budgets[budget][part]);
                values[part] = num_create_from_string(inputs[input][part]);
                originals[part] = num_clone(values[part]);
            }
            size_t precision = num_get_default_prec_bits();
            for (size_t mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
                equal = fesetround(modes[mode]) == 0 && equal;
                number_t product = num_mul(values[1], values[2]);
                number_t sum = num_add(values[0], product), difference = num_sub(values[0], product);
                number_t accumulated = num_addmul(values[0], values[1], values[2]);
                number_t subtracted = num_submul(values[0], values[1], values[2]);
                equal = power_fixture_equal(accumulated, sum, false) &&
                        power_fixture_equal(subtracted, difference, false) && equal;
                independent = num_get_default_prec_bits() == precision && fegetround() == modes[mode] && independent;
                for (unsigned part = 0; part < 3; ++part)
                    independent = num_eq(values[part], originals[part]) && independent;
                num_destroy(&product); num_destroy(&sum); num_destroy(&difference);
                num_destroy(&accumulated); num_destroy(&subtracted);
            }
        }
    }
    fesetround(saved_mode); num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(equal, "accumulation preserves separately rounded products across mixed component precisions");
    TEST_ASSERT_TRUE(independent, "accumulation preserves original owners, hardware mode and numerical defaults");
}
