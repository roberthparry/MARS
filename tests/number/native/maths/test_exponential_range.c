/**
 * @file test_exponential_range.c
 * @brief Native compact exponential reduction boundaries with preserved positional precision selection.
 *
 * Every original rounded neighbour and logarithm-of-two half-integer source is persisted with its
 * complete independently agreed exponential answer. Source/result exponents remain compact, even
 * near two to the power sixty. All four host modes now cover every retained budget. The shared
 * runner consumes the original positional precision before common options, without mathematical
 * startup work, catalogue generation, MPFR exponent changes or numerical reference dependencies.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *source_words, *expected_words;
static numf_t *source_float, *pending_float;
static size_t saved_precision, requested_precision, current_precision;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    numf_free(source_float);
    numf_free(pending_float);
    source_float = pending_float = NULL;
    free(source_words);
    free(expected_words);
    source_words = expected_words = NULL;
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release compact fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool source_matches(test_root_dyadic_t expected)
{
    number2_t snapshot = num2_float_publish(numf_with_precision(source_float, current_precision));
    bool valid = test_numeric_dyadic_matches(snapshot, current_precision, expected);
    num2_destroy(&snapshot);
    return valid;
}

static void fixture(void)
{
    numf_free(source_float);
    source_float = NULL;
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary compact exponential fixture scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    unsigned sample = (unsigned)sqlite3_column_int(rows, 1);
    test_root_dyadic_t source, expected;
    TEST_ASSERT_TRUE(identity && sample && test_root_dyadic_load_hex(rows, 2, &source_words, &source) &&
            test_root_dyadic_load_hex(rows, 5, &expected_words, &expected), "complete independent compact source and result");
    source_float = numf_from_words(source.words, source.count, source.scale, source.negative, current_precision);
    TEST_ASSERT_TRUE(source_float && source_matches(source), "every original captured input bit and physical precision");
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "incoming host rounding direction");
        pending_float = numf_elementary(NUMF_EXP, source_float, current_precision);
        TEST_ASSERT_TRUE(pending_float != NULL && numf_precision(pending_float) == current_precision,
                "complete original-budget exponential result");
        number2_t result = num2_float_publish(pending_float);
        pending_float = NULL;
        bool matched = test_numeric_dyadic_matches(result, current_precision, expected);
        if (!matched)
            fprintf(stderr, "compact exponential id=%u p=%zu sample=%u mode=%u errno=%d\n",
                    identity, current_precision, sample, mode, errno);
        TEST_ASSERT_TRUE(matched, "every independently rounded result bit with its separate large binary scale");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num2_get_default_prec_bits() == saved_precision,
                "caller host mode and default precision unchanged");
        num2_destroy(&result);
    }
    TEST_ASSERT_TRUE(source_matches(source), "complete original source survives every result evaluation");
}

static void run_rows(void)
{
    const char *path = getenv("NUMBER2_EXPONENTIAL_RANGE_DATABASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,sample,source_significand,source_scale,source_negative,"
                              "significand,scale,negative FROM exponential_range_expected WHERE bits=?1 ORDER BY sample",
                              -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, (sqlite3_int64)current_precision) == SQLITE_OK,
            "read-only original compact exponential neighbour stream");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        TEST_ASSERT_TRUE((unsigned)sqlite3_column_int(rows, 1) == count + 1, "original sequential neighbour identity");
        fixture();
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (current_precision < 64 ? 60 : 66),
            "complete original reduction and half-integer source inventory");
}

/* Retain the original optional positional precision, leaving common runner options in their original order. */
int test_program_arguments(int *argc, char **argv)
{
    if (*argc <= 1 || argv[1][0] == '-')
        return 0;
    char *end;
    errno = 0;
    unsigned long selected = strtoul(argv[1], &end, 10);
    if (!*argv[1] || *end || errno == ERANGE) {
        fputs("Expected a non-negative positional exponential precision\n", stderr);
        return -1;
    }
    requested_precision = selected;
    for (int i = 1; i < *argc; ++i)
        argv[i] = argv[i + 1];
    --*argc;
    return 0;
}

/* Register all original budgets; positional zero retains the original all-budget selection. */
int tests_main(void)
{
    static const struct {
        size_t precision;
        const char *name;
    } cases[] = {
        {1, "budget_1"},
        {2, "budget_2"},
        {7, "budget_7"},
        {31, "budget_31"},
        {53, "budget_53"},
        {64, "budget_64"},
        {106, "budget_106"},
        {128, "budget_128"},
        {256, "budget_256"},
        {1024, "budget_1024"},
        {4096, "budget_4096"},
        {8192, "budget_8192"},
    };
    TEST_SECTION("Native compact exponential reduction boundaries");
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        if (requested_precision && requested_precision != cases[i].precision)
            continue;
        current_precision = cases[i].precision;
        test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number2,exp,range", run_rows);
    }
    return TEST_EXIT_CODE();
}
