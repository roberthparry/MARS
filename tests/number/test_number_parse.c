/**
 * @file test_number_parse.c
 * @brief Numeric text parsing regressions.
 *
 * Checks supported integer, fraction, real, complex and constant input forms. Parsed representation and value are
 * verified independently of downstream algebraic parsing.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string-t.h"
#include "test_database.h"
#include "test_number.h"

static void constant_parse_case(const void *data)
{
    const test_database_case_t *row = data;
    number_t value = NUM_ZERO, expected = NUM_ZERO;
    int status = num_set_from_text(&value, row->input);
    bool invalid = !strcmp(string_c_str(row->expected), "invalid");
    bool ok = invalid ? status == -1 :
                       status == 0 && num_constant_value_text(row->expected, &expected) &&
                           (num_is_nan(expected) ? num_is_nan(value) : num_eq(value, expected));
    num_destroy(&expected);
    num_destroy(&value);
    TEST_ASSERT_TRUE(ok, "named constants accept one positive sign and reject combined signs");
}

static void rational_parse_case(const void *data)
{
    const test_database_case_t *row = data;
    number_t value = num_create_from_text(row->input);
    bool invalid = !strcmp(string_c_str(row->expected), "NAN");
    string_t *text = invalid ? NULL : num_to_string(value);
    bool ok = invalid ? num_is_nan(value) : text && !string_compare(text, row->expected);
    if (!invalid) {
        number_t real = num_real_part(value), imaginary = num_imag_part(value);
        ok = ok && num_is_exact(real) && num_is_exact(imaginary);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    string_free(text);
    num_destroy(&value);
    TEST_ASSERT_TRUE(ok, "rational parsing preserves exact components and rejects malformed signs");
}

/* Check numeric input forms and the SQL-authored exact rational sign regressions. */
void run_number_parse_tests(void)
{
    printf(C_CYAN "Testing number construction and parsing...\n" C_RESET);

    {
        number_t integer = num_create_from_string("42");
        number_t fraction = num_create_from_string("5/6");
        number_t unicode_fraction = num_create_from_string("⅚");
        number_t stacked_fraction = num_create_from_string("³⁵⁵⁄₁₁₃");
        number_t decimal = num_create_from_string("32.123");
        number_t complex_value = num_create_from_string("1 + 2i");
        number_t unit_imag = num_create_from_string("1 + i");
        number_t rational_complex = num_create_from_string("1/2 - 3/2i");
        number_t paren_imag = num_create_from_string("1e-23 + (2.3e12)i");
        number_t plain_imag = num_create_from_string("1e-23 + 2.3e12i");
        number_t direct = num_create_from_double(1.25);
        string_t *text_number = string_new_with("  355/113  ");
        number_t from_text = num_create_from_text(text_number);
        number_t set_value = num_new();
        string_t *text;

        assert_number_string("num_create_from_string(\"42\")", integer, "42");
        assert_number_string("num_create_from_string(\"5/6\")", fraction, "⅚");
        assert_number_string("num_create_from_string(\"⅚\")", unicode_fraction, "⅚");
        assert_number_string("num_create_from_string(\"³⁵⁵⁄₁₁₃\")", stacked_fraction, "³⁵⁵⁄₁₁₃");

        text = num_to_string(decimal);
        ASSERT_NOT_NULL(text);
        printf(C_WHITE C_BOLD "num_create_from_string(\"32.123\")" C_RESET "\n");
        printf("    selected = multiprecision real\n");
        printf("    got      = %s\n\n", text ? string_c_str(text) : "(null)");
        ASSERT_TRUE(num_is_real(decimal));
        ASSERT_TRUE(!num_is_exact(decimal));
        string_free(text);

        ASSERT_TRUE(!num_is_real(complex_value));
        assert_number_string("num_create_from_string(\"1 + i\")", unit_imag, "1 + i");
        assert_number_string("num_create_from_string(\"1/2 - 3/2i\")", rational_complex, "½ - ³⁄₂i");
        ASSERT_NUMBER_EQ(paren_imag, plain_imag);
        ASSERT_EQ_INT(num_set_from_string(&set_value, "1 - i"), 0);
        assert_number_string("num_set_from_string(\"1 - i\")", set_value, "1 - i");

        text = num_to_string(direct);
        ASSERT_NOT_NULL(text);
        printf(C_WHITE C_BOLD "num_create_from_double(1.25)" C_RESET "\n");
        printf("    want = 1.25\n");
        printf("    got      = %s\n\n", text ? string_c_str(text) : "(null)");
        ASSERT_TRUE(strcmp(string_c_str(text), "1.25") == 0);
        string_free(text);

        assert_number_string("num_create_from_text(\"  355/113  \")", from_text, "³⁵⁵⁄₁₁₃");

        num_destroy(&integer);
        num_destroy(&fraction);
        num_destroy(&unicode_fraction);
        num_destroy(&stacked_fraction);
        num_destroy(&decimal);
        num_destroy(&complex_value);
        num_destroy(&unit_imag);
        num_destroy(&rational_complex);
        num_destroy(&paren_imag);
        num_destroy(&plain_imag);
        num_destroy(&direct);
        num_destroy(&from_text);
        num_destroy(&set_value);
        string_free(text_number);
    }
    test_run_database_cases(__FILE__, __LINE__, "number.parse_rationals",
                            "tests.run_number_parse_tests", rational_parse_case);
    test_run_database_cases(__FILE__, __LINE__, "number.parse_constants",
                            "tests.run_number_parse_tests", constant_parse_case);
}
