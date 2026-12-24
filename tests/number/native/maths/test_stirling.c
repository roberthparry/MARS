/**
 * @file test_stirling.c
 * @brief Native exact and finite Stirling coefficient checks with preserved borrowed cache generations.
 *
 * Persisted canonical ratios retain the original independent triangular recurrence for the first
 * 128 orders. Complete finite answers retain all original budgets and the separately widened
 * higher-order zeta/factorial references. First borrowed one-bit generations are observed again after
 * finite growth and exact construction. Only controlled numerical declarations are used; ordinary
 * tests neither include finite implementation headers nor link reference numerical libraries.
 */
#include <fenv.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows, *values;
static uint64_t *expected_words[2];
static char *pending_text[2];
static size_t saved_precision;
static int saved_mode;

static char *keep_text(char *text, unsigned slot)
{
    free(pending_text[slot]);
    pending_text[slot] = text;
    return text;
}

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    for (unsigned i = 0; i < 2; ++i) {
        free(expected_words[i]);
        expected_words[i] = NULL;
        keep_text(NULL, i);
    }
    int first = sqlite3_finalize(rows), second = sqlite3_finalize(values);
    rows = values = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(first == SQLITE_OK && second == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release coefficient fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool open_rows(const char *query)
{
    const char *path = getenv("NUMBER2_STIRLING_DATABASE");
    return sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
           sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK;
}

static bool compare_finite(size_t order, size_t precision, test_root_dyadic_t expected)
{
    const numf_t *coefficient = numf_stirling_borrow(order, precision);
    number2_t owner = coefficient ? num2_float_publish(numf_with_precision(coefficient, precision)) : (number2_t){0};
    bool valid = test_numeric_dyadic_matches(owner, precision, expected);
    num2_destroy(&owner);
    return valid;
}

static void triangular_reference(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && open_rows("SELECT coefficient_order,numerator,denominator "
            "FROM stirling_exact_expected ORDER BY coefficient_order") &&
            sqlite3_prepare_v2(database, "SELECT bits,significand,scale,negative FROM stirling_expected "
                              "WHERE coefficient_order=?1 ORDER BY bits", -1, &values, NULL) == SQLITE_OK,
            "read-only independent exact recurrence and complete finite coefficient expectations");
    static const size_t budgets[] = {1, 7, 53, 106, 256, 1024};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        size_t order = (size_t)sqlite3_column_int64(rows, 0);
        TEST_ASSERT_TRUE(order == count + 1 && sqlite3_bind_int64(values, 1, (sqlite3_int64)order) == SQLITE_OK,
                "original sequential exact coefficient identity");
        const numf_t *first = numf_stirling_borrow(order, 1);
        TEST_ASSERT_TRUE(first != NULL, "finite-first one-bit borrowed generation");
        unsigned finite_count = 0;
        int next;
        test_root_dyadic_t first_expected = {0};
        while ((next = sqlite3_step(values)) == SQLITE_ROW) {
            size_t precision = (size_t)sqlite3_column_int64(values, 0);
            test_root_dyadic_t expected;
            TEST_ASSERT_TRUE(finite_count < sizeof(budgets) / sizeof(*budgets) && precision == budgets[finite_count] &&
                    test_root_dyadic_load_hex(values, 1, expected_words + 1, &expected),
                    "every original finite coefficient budget and complete rounded value");
            if (!finite_count)
                TEST_ASSERT_TRUE(test_root_dyadic_load_hex(values, 1, expected_words, &first_expected),
                        "independent preserved one-bit expectation");
            TEST_ASSERT_TRUE(compare_finite(order, precision, expected), "complete rounded coefficient after cache growth");
            ++finite_count;
        }
        TEST_ASSERT_TRUE(next == SQLITE_DONE && finite_count == 6 && sqlite3_reset(values) == SQLITE_OK,
                "complete original finite precision inventory");
        number2_t exact = numf_stirling_coefficient(order), numerator = {0}, denominator = {0};
        TEST_ASSERT_TRUE(num2_is_valid(exact) && num2_is_exact(exact) &&
                num2_get_fraction_parts(exact, &numerator, &denominator), "exact canonical coefficient after finite-first work");
        char *top = keep_text(num2_to_c_string(numerator), 0), *bottom = keep_text(num2_to_c_string(denominator), 1);
        const char *wanted_top = (const char *)sqlite3_column_text(rows, 1);
        const char *wanted_bottom = (const char *)sqlite3_column_text(rows, 2);
        TEST_ASSERT_TRUE(top && bottom && wanted_top && wanted_bottom &&
                !strcmp(top, wanted_top) && !strcmp(bottom, wanted_bottom), "complete independent exact recurrence ratio");
        number2_t previous = num2_float_publish(numf_with_precision(first, 1));
        TEST_ASSERT_TRUE(test_numeric_dyadic_matches(previous, 1, first_expected),
                "original borrowed one-bit generation survives later finite and exact construction");
        num2_destroy(&previous);
        num2_destroy(&numerator);
        num2_destroy(&denominator);
        num2_destroy(&exact);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 128, "all original triangular recurrence orders");
}

static void wider_reference(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && open_rows("SELECT coefficient_order,bits,significand,scale,negative "
            "FROM stirling_expected WHERE coefficient_order>128 ORDER BY coefficient_order,bits"),
            "read-only independently widened higher-order coefficient controls");
    static const size_t orders[] = {193, 256, 511, 512, 1024};
    static const size_t budgets[] = {7, 53, 106, 256, 1024, 2048};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        size_t order = (size_t)sqlite3_column_int64(rows, 0);
        size_t precision = (size_t)sqlite3_column_int64(rows, 1);
        test_root_dyadic_t expected;
        TEST_ASSERT_TRUE(count < 30 && order == orders[count / 6] && precision == budgets[count % 6] &&
                test_root_dyadic_load_hex(rows, 2, expected_words, &expected), "original higher-order precision identity");
        TEST_ASSERT_TRUE(compare_finite(order, precision, expected), "complete independently rounded higher-order coefficient");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 30, "all original wider formula controls");
}

/* Preserve finite-first growth and borrowed-generation checks before the original wider-order controls. */
int tests_main(void)
{
    TEST_SECTION("Native independent exact and finite Stirling coefficients");
    TEST_RUN_IN_GROUP(triangular_reference, tests, "number2,coefficients,exact,finite");
    TEST_RUN_IN_GROUP(wider_reference, tests, "number2,coefficients,wide");
    return TEST_EXIT_CODE();
}
