/**
 * @file test_polylog_integer_coefficients.c
 * @brief Native complete reciprocal-power and immutable coefficient growth checks.
 *
 * The nine original requests run in order within one stateful case so degree-only growth and
 * explicit precision growth retain their original meaning. Every borrowed coefficient is compared
 * with a stored, independently widened complete answer, and an earlier borrowed generation remains
 * unchanged throughout. Ordinary tests use the shared MARS harness without reference libraries.
 */
#include <errno.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_CLAUSEN_INTERNAL_ACCESS
#include "number2_clausen_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows, *answers;
static uint64_t *expected_words;
static number2_t pending_answer;

static bool teardown_case(void)
{
    num2_destroy(&pending_answer);
    free(expected_words);
    expected_words = NULL;
    int finalized_answers = sqlite3_finalize(answers), finalized_rows = sqlite3_finalize(rows);
    answers = rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    return test_assert_true(finalized_answers == SQLITE_OK && finalized_rows == SQLITE_OK && closed == SQLITE_OK,
            __FILE__, __LINE__, "release coefficient fixture cursors and owned observations");
}

TEST_FIXTURE_TEARDOWN(teardown_case);

static void check_coefficients(const numf_t *const *values, unsigned identity, size_t count)
{
    TEST_ASSERT_TRUE(sqlite3_reset(answers) == SQLITE_OK && sqlite3_bind_int64(answers, 1, identity) == SQLITE_OK,
            "select the original coefficient request");
    size_t k = 0;
    int status;
    while ((status = sqlite3_step(answers)) == SQLITE_ROW) {
        test_root_dyadic_t expected;
        size_t precision = (size_t)sqlite3_column_int64(answers, 1);
        TEST_ASSERT_TRUE(k < count && sqlite3_column_int64(answers, 0) == (sqlite3_int64)(k + 1) &&
                precision && test_root_dyadic_load_hex(answers, 2, &expected_words, &expected),
                "complete original coefficient identity and independent answer");
        TEST_ASSERT_TRUE(numf_precision(values[k]) == precision, "original coefficient physical precision");
        pending_answer = num2_float_publish(numf_with_precision(values[k], precision));
        bool matched = test_numeric_dyadic_matches(pending_answer, precision, expected);
        if (!matched)
            fprintf(stderr, "Reciprocal coefficient case=%u k=%zu bits=%zu errno=%d\n",
                    identity, k + 1, precision, errno);
        TEST_ASSERT_TRUE(matched, "complete independently rounded reciprocal-power coefficient");
        num2_destroy(&pending_answer);
        ++k;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && k == count, "every original coefficient is checked");
}

static void coefficient_growth(void)
{
    const char *path = getenv("NUMBER2_POLYLOG_COEFFICIENT_DATABASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,orders,working,count,minimum,maximum "
                    "FROM polylog_integer_coefficient_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT k,bits,significand,scale,negative "
                    "FROM polylog_coefficient_expected WHERE id=?1 ORDER BY k", -1, &answers, NULL) == SQLITE_OK,
            "read-only original ordered growth requests and independent coefficient answers");
    const numf_t *first = NULL;
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        unsigned order = (unsigned)sqlite3_column_int(rows, 1);
        size_t working = (size_t)sqlite3_column_int64(rows, 2);
        size_t degree = (size_t)sqlite3_column_int64(rows, 3);
        size_t minimum = (size_t)sqlite3_column_int64(rows, 4), maximum = (size_t)sqlite3_column_int64(rows, 5);
        const numf_t *const *values = numf_polylog_integer_coefficients(order, working, degree);
        TEST_ASSERT_TRUE(identity == count + 1 && values && numf_precision(values[0]) >= minimum &&
                numf_precision(values[0]) <= maximum,
                "degree growth retains precision and explicit precision grows only when required");
        if (!first)
            first = values[0];
        TEST_ASSERT_TRUE(numf_precision(first) == 192, "old immutable borrowed view survives both growth kinds");
        pending_answer = num2_float_publish(numf_with_precision(first, 192));
        TEST_ASSERT_TRUE(test_limit_matches(pending_answer, (test_limit_t){.one = true}, 192),
                "old borrowed generation retains every original unit-value bit after growth");
        num2_destroy(&pending_answer);
        check_coefficients(values, identity, degree);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 9, "complete original ordered coefficient growth inventory");
}

/* Keep all growth requests in one stateful case so earlier borrowed generations remain observable. */
int tests_main(void)
{
    TEST_SECTION("Native reciprocal-power coefficients and immutable growth");
    TEST_RUN_IN_GROUP(coefficient_growth, tests, "number2,polylog,coefficients");
    return TEST_EXIT_CODE();
}
