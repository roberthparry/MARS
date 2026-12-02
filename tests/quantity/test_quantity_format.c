/**
 * @file test_quantity_format.c
 * @brief SQL-backed unit masks, automatic DMS conversion and immutable prepared-format lifetimes.
 *
 * Covers all canonical unit spellings, aliases, compound expressions and affine temperature semantics. A
 * compiled template survives caller scopes and precision changes; failures retain the original quantity.
 * README programmes run after ordinary checks and print the output shown in docs/quantity.md.
 */
#include <errno.h>
#include <string.h>

#include "format-t.h"
#include "quantity-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_quantity_format.h"

static quantity_t *format_quantity(const string_t *input)
{
    return quantity_from_string(input);
}

static void quantity_format_case(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    quantity_t *quantity = format_quantity(row->input);
    string_t *before = quantity ? quantity_to_string(quantity, style_FUNCTION) : NULL;
    fmt_arg_t argument = FMT(q, quantity);
    fmt_error_t error = {0};
    string_t *text = fmt_string_args(string_c_str(row->operation), &argument, 1, &error);
    bool reject = !strcmp(string_c_str(row->expected), "<error>");
    bool ok = quantity && (reject ? !text && error.code != FMT_OK : text && !string_compare(text, row->expected));
    string_t *after = quantity ? quantity_to_string(quantity, style_FUNCTION) : NULL;
    ok = before && after && !string_compare(before, after) && ok;
    test_detail_output("actual = %s\n        expected = %s; error=%d", text ? string_c_str(text) : "<error>",
                        string_c_str(row->expected), error.code);
    string_free(after);
    string_free(before);
    string_free(text);
    quantity_free(quantity);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "unit-aware formatting matches the independent transcript and preserves the source quantity");
}

static void test_quantity_format_records(void)
{
    test_run_database_cases(__FILE__, __LINE__, "quantity.format", "tests.run_quantity_format_tests.records",
                            quantity_format_case);
}

static void test_quantity_prepared_lifetime(void)
{
    size_t saved = num_get_default_prec_bits();
    fmt_t *plan = NULL;
    {
        NUM_SCOPE(scope);
        string_t *input = string_new_with("1 [ft]");
        quantity_t *quantity = quantity_from_string(input);
        fmt_arg_t argument = FMT(q, quantity);
        plan = fmt_compile("{q:0.000000m}", &argument, 1, NULL);
        quantity_free(quantity);
        string_free(input);
    }
    bool ok = plan != NULL;
    for (unsigned precision = 80; precision <= 300; precision += 220) {
        num_set_default_prec_digits(precision);
        string_t *input = string_new_with("10 [ft]");
        quantity_t *owned = quantity_from_string(input);
        const quantity_t *quantity = owned;
        fmt_arg_t argument = FMT(q, quantity);
        string_t *text = fmt_render(plan, &argument, 1, NULL);
        ok = text && !strcmp(string_c_str(text), "3.048000m") && ok;
        string_free(text);
        quantity_free(owned);
        string_free(input);
    }
    fmt_free(plan);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "prepared unit metadata survives value destruction, caller scopes and precision changes");
}

static void test_quantity_prepared_precision(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(53);
    string_t *input = string_new_with("1 [m^(1/2)]");
    quantity_t *quantity = quantity_from_string(input);
    fmt_arg_t argument = FMT(q, quantity);
    fmt_t *plan = fmt_compile("{q:0.#(*)ft^(1/2)}", &argument, 1, NULL);
    bool ok = quantity && plan;
    for (unsigned digits = 80; digits <= 300; digits += 220) {
        NUM_SCOPE(scope);
        num_set_default_prec_digits(digits);
        number_t reference = num_sqrt(num_create_from_frac(1250, 381));
        string_t *expected = fmt_string("{reference:0.#(*)}ft^(1/2)", FMT(reference));
        string_t *text = fmt_render(plan, &argument, 1, NULL);
        ok = expected && text && !string_compare(expected, text) && ok;
        string_free(text);
        string_free(expected);
    }
    fmt_free(plan);
    quantity_free(quantity);
    string_free(input);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "prepared fractional unit factors and global mask precision follow the rendering context");
}

/* Register SQL cases and stateful lifetime checks before the README group. */
void run_quantity_format_tests(void)
{
    TEST_RUN_SUBTEST(test_quantity_format_records, "quantity,format,units");
    TEST_RUN_SUBTEST(test_quantity_prepared_lifetime, "quantity,format,lifetime,precision");
    TEST_RUN_SUBTEST(test_quantity_prepared_precision, "quantity,format,precision,compound");
}

static void example_quantity_format_masks(void)
{
    NUM_SCOPE(scope);
    string_t *input = string_new_with("1234 [m/s]");
    quantity_t *speed = quantity_from_string(input);
    string_free(input);
    input = string_new_with("0 [degC]");
    quantity_t *temperature = quantity_from_string(input);
    string_free(input);
    input = string_new_with("100 [grad]");
    quantity_t *angle = quantity_from_string(input);
    string_free(input);
    string_t *output = fmt_string("Speed: {speed:#,##0.00km/h}\nTemperature: {temperature:0.0°F}\n"
                                  "Angle: {angle:dms}; {angle:0.00mil}\n", FMT(speed), FMT(temperature), FMT(angle));
    fmt_print("{output}", FMT(output));
    TEST_ASSERT_TRUE(output && !strcmp(string_c_str(output),
                     "Speed: 4,442.40km/h\nTemperature: 32.0°F\nAngle: 90°00′00″; 1600.00mil\n"),
                     "README numeric masks convert speed, temperature and gradian angles");
    string_free(output);
    quantity_free(angle);
    quantity_free(temperature);
    quantity_free(speed);
}

static void example_quantity_format_radians(void)
{
    NUM_SCOPE(scope);
    string_t *unit = string_new_with("rad");
    number_t radians = num_div(num_const(NUM_PI), num_create_from_long(2));
    quantity_t *angle = quantity_new(radians, unit);
    string_t *output = fmt_string("Radians as DMS: {angle:.3dms}\n", FMT(angle));
    fmt_print("{output}", FMT(output));
    TEST_ASSERT_TRUE(output && !strcmp(string_c_str(output), "Radians as DMS: 90°00′00″\n"),
                     "README radian quantities convert automatically without a unit suffix on dms");
    string_free(output);
    quantity_free(angle);
    string_free(unit);
}

/* Keep documented examples after all ordinary quantity checks. */
void run_quantity_format_readme(void)
{
    TEST_RUN_OUTPUT(example_quantity_format_masks);
    TEST_RUN_OUTPUT(example_quantity_format_radians);
}
