/**
 * @file test_display_math.c
 * @brief Native MARS checks for every retained mathematical presentation fixture.
 *
 * Persistent whole and component categories retain the established Number policy at
 * all three original precision budgets. Ordinary sequential cases call only the public
 * candidate API and check every host mode, original sources and precision defaults.
 * The optional reference generator is the sole owner of the legacy comparison path.
 */
#include <fenv.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static size_t saved_precision;
static int saved_mode;

static number_t (*const operations[])(number_t) = {
    [0]  = num_exp,
    [1]  = num_log,
    [2]  = num_log10,
    [3]  = num_sin,
    [4]  = num_cos,
    [5]  = num_tan,
    [6]  = num_asin,
    [7]  = num_acos,
    [8]  = num_atan,
    [9]  = num_sinh,
    [10] = num_cosh,
    [11] = num_tanh,
    [12] = num_asinh,
    [13] = num_acosh,
    [14] = num_atanh,
    [15] = num_sqrt,
    [16] = num_cubrt,
    [17] = num_gamma,
    [18] = num_lgamma,
    [19] = num_erf,
    [20] = num_erfc,
    [21] = num_floor,
    [22] = num_ceil,
    [23] = num_round,
    [24] = num_sinc,
    [25] = num_normal_cdf,
    [26] = num_step,
    [27] = num_rect,
    [28] = num_tri,
};

static bool setup_case(void)
{
    saved_precision = num_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release fixture cursor and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void check_row(size_t precision)
{
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary numerical lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    unsigned operation = (unsigned)sqlite3_column_int(rows, 1);
    const char *literal = (const char *)sqlite3_column_text(rows, 2);
    TEST_ASSERT_TRUE(identity && literal && operation < sizeof(operations) / sizeof(*operations),
            "retained mathematical presentation identity");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "selected host rounding mode");
        number_t input = !strcmp(literal, "pi") ? num_clone(NUM_PI) : !strcmp(literal, "pi/2") ?
            num_clone(NUM_PI_2) : num_create_from_string(literal);
        number_t before = num_clone(input), result = operations[operation](input);
        TEST_ASSERT_TRUE(num_is_valid(result), "live mathematical result");
        unsigned actual[] = {num_display_kind(result), num_component_display(result, false),
                              num_component_display(result, true)};
        for (unsigned component = 0; component < sizeof(actual) / sizeof(*actual); ++component) {
            unsigned expected = (unsigned)sqlite3_column_int(rows, 3 + (int)component);
            if (actual[component] != expected)
                fprintf(stderr, "presentation case=%u bits=%zu mode=%zu component=%u actual=%u expected=%u\n",
                        identity, precision, mode, component, actual[component], expected);
            TEST_ASSERT_TRUE(actual[component] == expected, "preserved whole and component presentation categories");
        }
        TEST_ASSERT_TRUE(num_eq(input, before) && num_get_default_prec_bits() == precision &&
                fegetround() == modes[mode], "original source, precision default and host mode unchanged");
        num_destroy(&result);
        num_destroy(&before);
        num_destroy(&input);
    }
}

static void run_rows(size_t precision)
{
    const char *path = getenv("NUMBER_DISPLAY_MATH_FIXTURE");
    if (!path)
        path = "tests/tests.db";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path, &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "persistent presentation catalogue opened read-only");
    const char *query = "SELECT c.id,c.operation,c.input,e.whole,e.real,e.imaginary "
        "FROM display_math_case c JOIN display_math_expected e ON e.id=c.id "
        "WHERE e.bits=?1 AND (?2=0 OR c.id=?2) ORDER BY c.id";
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK,
            "retained indexed presentation fixture query");
    const char *filter = getenv("NUMBER_DISPLAY_MATH_CASE");
    unsigned long identity = 0;
    if (filter) {
        char *end;
        identity = strtoul(filter, &end, 10);
        TEST_ASSERT_TRUE(*filter && !*end && identity <= 40, "original fixture identity or all-case selector zero");
    }
    TEST_ASSERT_TRUE(sqlite3_bind_int64(rows, 1, (sqlite3_int64)precision) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, (sqlite3_int64)identity) == SQLITE_OK &&
            !num_set_default_prec_bits(precision), "selected output budget and fixture identity");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        check_row(precision);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (identity ? 1 : 40),
            "every retained mathematical presentation expectation checked");
}

static void binary64_budget(void) { run_rows(53); }
static void medium_budget(void) { run_rows(128); }
static void wider_budget(void) { run_rows(512); }

/* Register each original precision group with MARS's sequential ordinary-test harness. */
int tests_main(void)
{
    TEST_SECTION("Retained mathematical presentation without a reference numerical library");
    TEST_RUN_IN_GROUP(binary64_budget, tests, "number,presentation");
    TEST_RUN_IN_GROUP(medium_budget, tests, "number,presentation");
    TEST_RUN_IN_GROUP(wider_budget, tests, "number,presentation");
    return TEST_EXIT_CODE();
}
