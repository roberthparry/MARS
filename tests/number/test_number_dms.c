/**
 * @file test_number_dms.c
 * @brief SQL-backed real-angle presentations, DMS carries, signed zeros and caller-context preservation.
 *
 * Mathematical inputs and expected transcripts are stored in the shared database. The radians fixture constructs
 * pi/2 natively rather than treating mathematical expressions as numeric literals. README output runs last.
 */
#include <limits.h>
#include <math.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_number_dms.h"

static void number_dms_case(const void *data)
{
    const test_database_case_t *row = data;
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_digits(row->precision);
    number_t angle = !strcmp(string_c_str(row->input), "pi/2") ? num_div(num_const(NUM_PI), num_create_from_long(2)) :
                     !strcmp(string_c_str(row->input), "-0") ? num_create_from_double(-0.0) :
                     num_create_from_text(row->input);
    number_t original = num_clone(angle);
    size_t bits = num_get_default_prec_bits();
    const char *operation = string_c_str(row->operation);
    string_t *text = NULL;
    fmt_error_t error = {0};
    if (!strncmp(operation, "degrees:", 8)) {
        unsigned places;
        if (fmt_scan(row->operation, "degrees:{places}", SCAN(places)) && places <= INT_MAX)
            text = num_to_dms(angle, false, (int)places);
    } else {
        fmt_arg_t argument = FMT(angle);
        text = fmt_string_args(operation, &argument, 1, &error);
    }
    bool reject = !strcmp(string_c_str(row->expected), "<error>");
    bool ok = reject ? !text : text && !string_compare(text, row->expected);
    ok = (num_is_nan(original) ? num_is_nan(angle) : num_eq(angle, original)) &&
         num_get_default_prec_bits() == bits && ok;
    test_detail_output("actual = %s\n        expected = %s", text ? string_c_str(text) : "<error>",
                        string_c_str(row->expected));
    string_free(text);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "DMS preserves signed angles and input ownership, rounds carries and restores precision");
}

/* Run native numeric presentation cases in the ordinary test group. */
void run_number_dms_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "number.dms", "tests.run_number_dms_tests", number_dms_case);
}

/* README example: dms means radians for a plain numeric angle. */
void example_number_dms(void)
{
    NUM_SCOPE(scope);
    number_t angle = num_div(num_const(NUM_PI), num_create_from_long(2));
    string_t *output = fmt_string("Angle: {angle:.3dms}\n", FMT(angle));
    fmt_print("{output}", FMT(output));
    TEST_ASSERT_TRUE(output && !strcmp(string_c_str(output), "Angle: 90°00′00″\n"),
                     "number DMS README automatically converts radians into degrees, minutes and seconds");
    string_free(output);
}
