/**
 * @file test_number2_format.c
 * @brief Native regressions for string ownership, typed scanning and numerical presentation masks.
 *
 * Persisted examples retain the original integer, fraction, decimal and invalid-mask cases. Stateful
 * checks preserve string independence, Cartesian presentation, typed input and temporary-scope
 * lifetimes. Each family runs in MARS's sequential harness; fixture teardown releases resources even
 * when an assertion returns early. The existing formatter supplies presentation without a runtime
 * numerical oracle.
 */
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static number2_t values[4];
static string_t *texts[4];
static char *canonical;
static size_t saved_precision;

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    return true;
}

static bool teardown_case(void)
{
    for (unsigned i = 0; i < 4; ++i) {
        num2_destroy(values + i);
        string_free(texts[i]);
        texts[i] = NULL;
    }
    free(canonical);
    canonical = NULL;
    int finalised = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    return test_assert_true(finalised == SQLITE_OK && closed == SQLITE_OK &&
            !num2_set_default_prec_bits(saved_precision), __FILE__, __LINE__,
            "release format fixtures and restore the caller precision");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void owning_strings(void)
{
    const char *literal = "-340282366920938463463374607431768211455";
    values[0] = num2_create_from_string(literal);
    texts[0] = num2_to_string(values[0]);
    TEST_ASSERT_TRUE(texts[0] && !strcmp(string_c_str(texts[0]), literal), "complete owning integer string");
    num2_destroy(values);
    TEST_ASSERT_TRUE(!strcmp(string_c_str(texts[0]), literal), "string survives destruction of its source");
    texts[1] = num2_to_string((number2_t){0});
    TEST_ASSERT_TRUE(texts[1] == NULL, "invalid value has no owning string");
}

static void decimal_fraction_masks(void)
{
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open existing format examples without creating a database");
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database,
            "SELECT id,source,pattern,expected FROM format_bridge_case WHERE expected IS NOT NULL ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK, "select original successful format examples");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        const char *input = (const char *)sqlite3_column_text(rows, 1);
        const char *pattern = (const char *)sqlite3_column_text(rows, 2);
        const char *expected = (const char *)sqlite3_column_text(rows, 3);
        TEST_ASSERT_TRUE(input && pattern && expected, "complete persisted format example");
        values[0] = num2_create_from_string(input);
        TEST_ASSERT_TRUE(num2_is_valid(values[0]), "exact original input");
        texts[0] = fmt_string(pattern, FMT(value, values[0]));
        if (!texts[0] || strcmp(string_c_str(texts[0]), expected))
            fprintf(stderr, "Format case %d: %s using %s: %s, expected %s\n", sqlite3_column_int(rows, 0),
                    input, pattern, texts[0] ? string_c_str(texts[0]) : "<invalid>", expected);
        TEST_ASSERT_TRUE(texts[0] && !strcmp(string_c_str(texts[0]), expected), "original exact format transcript");
        canonical = num2_to_c_string(values[0]);
        TEST_ASSERT_TRUE(canonical && !strcmp(canonical, input), "presentation leaves the source unchanged");
        free(canonical);
        canonical = NULL;
        string_free(texts[0]);
        texts[0] = NULL;
        num2_destroy(values);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 16, "all original successful mask cases retained");
}

static void scalar_cartesian_formats(void)
{
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(128), "original scalar and Cartesian precision");
    values[0] = num2_create_from_string("1234.125");
    values[1] = num2_create_from_frac(1, 2);
    values[2] = num2_create_from_parts(values[0], values[1]);
    texts[0] = fmt_string("{floating:#,##0.000}", FMT(floating, values[0]));
    texts[1] = fmt_string("{cartesian:0.00}", FMT(cartesian, values[2]));
    TEST_ASSERT_TRUE(texts[0] && !strcmp(string_c_str(texts[0]), "1,234.125"), "grouped exact decimal");
    TEST_ASSERT_TRUE(texts[1] && !strcmp(string_c_str(texts[1]), "1234.13 + 0.50i"), "Cartesian decimal rounding");
    texts[2] = fmt_string("{floating:.5n}", FMT(floating, values[0]));
    texts[3] = fmt_string("{cartesian:.2N}", FMT(cartesian, values[2]));
    TEST_ASSERT_TRUE(texts[2] && !strcmp(string_c_str(texts[2]), "1234.1"), "general scalar precision");
    TEST_ASSERT_TRUE(texts[3] && !strcmp(string_c_str(texts[3]), "1.23E+03 + 5.00E-01i"),
            "scientific Cartesian precision");
}

static void typed_scanner(void)
{
    TEST_ASSERT_TRUE(fmt_scan("1.25", "{scanned}", SCAN(scanned, values[0])) && num2_to_double(values[0]) == 1.25,
            "typed scanning through the sole owning numerical header");
}

static void invalid_masks(void)
{
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open existing invalid format examples");
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database,
            "SELECT source,pattern FROM format_bridge_case WHERE expected IS NULL ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK, "select original invalid masks");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        const char *input = (const char *)sqlite3_column_text(rows, 0);
        const char *pattern = (const char *)sqlite3_column_text(rows, 1);
        TEST_ASSERT_TRUE(input && pattern, "complete invalid-mask source");
        values[0] = num2_create_from_string(input);
        texts[0] = fmt_string(pattern, FMT(value, values[0]));
        TEST_ASSERT_TRUE(texts[0] == NULL, "unsupported integer mask is rejected");
        num2_destroy(values);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 3, "all original invalid masks retained");
    texts[0] = fmt_string("{value}", FMT(value, values[0]));
    TEST_ASSERT_TRUE(texts[0] == NULL && fmt_last_error()->code == FMT_ERROR_ARGUMENT,
            "invalid numerical argument reports its original format error");
}

static void temporary_string_lifetime(void)
{
    {
        NUM2_SCOPE(scope);
        TEST_ASSERT_TRUE(scope != NULL, "ordinary temporary scope");
        number2_t temporary = num2_create_from_string("100000000000000000000000000000000000000000000");
        texts[0] = fmt_string("{temporary:#,##0}", FMT(temporary));
        TEST_ASSERT_TRUE(texts[0] != NULL, "owning string from a scoped temporary");
    }
    TEST_ASSERT_TRUE(texts[0] && !strcmp(string_c_str(texts[0]),
            "100,000,000,000,000,000,000,000,000,000,000,000,000,000,000"),
            "formatted string survives the complete temporary scope");
}

/* Retain the original presentation and lifetime checks as separately reported native families. */
int tests_main(void)
{
    TEST_SECTION("Number2 typed formatting and scanning");
    TEST_RUN_IN_GROUP(owning_strings, tests, "number2,format,ownership");
    TEST_RUN_IN_GROUP(decimal_fraction_masks, tests, "number2,format,masks");
    TEST_RUN_IN_GROUP(scalar_cartesian_formats, tests, "number2,format,cartesian");
    TEST_RUN_IN_GROUP(typed_scanner, tests, "number2,format,input");
    TEST_RUN_IN_GROUP(invalid_masks, tests, "number2,format,invalid");
    TEST_RUN_IN_GROUP(temporary_string_lifetime, tests, "number2,format,scope");
    return TEST_EXIT_CODE();
}
