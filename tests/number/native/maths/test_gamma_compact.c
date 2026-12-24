/**
 * @file test_gamma_compact.c
 * @brief Native complete-bit Gamma regressions for the retained compact and wider precision fixtures.
 *
 * Independently widened reference answers are persisted before ordinary testing.
 * Exact fractions and stored dyadics retain distinct source and calling budgets.
 * Every result bit, physical precision, original source and host mode is checked
 * through MARS's sequential harness without a numerical reference library.
 */
#include <fenv.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *source_words, *expected_words;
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
    free(source_words);
    source_words = NULL;
    free(expected_words);
    expected_words = NULL;
    for (unsigned slot = 0; slot < sizeof(pending_text) / sizeof(*pending_text); ++slot)
        keep_text(NULL, slot);
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release dyadic fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool matches(number2_t value, size_t precision, test_root_dyadic_t expected)
{
    return test_numeric_dyadic_matches(value, precision, expected);
}

static void fixture(size_t precision)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary finite Gamma lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    const char *text = (const char *)sqlite3_column_text(rows, 1);
    unsigned stored = (unsigned)sqlite3_column_int(rows, 2);
    unsigned operation = (unsigned)sqlite3_column_int(rows, 3);
    size_t requested = (size_t)sqlite3_column_int64(rows, 4);
    TEST_ASSERT_TRUE(identity && text && stored <= 1 && operation <= 1 &&
            requested == precision + (stored ? 0 : 17), "original source and requested precision dimensions");
    test_root_dyadic_t expected;
    TEST_ASSERT_TRUE(test_root_dyadic_load_hex(rows, 8, &expected_words, &expected), "complete independent expected answer");
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(precision), "original input budget");
    number2_t source;
    if (stored) {
        test_root_dyadic_t captured;
        TEST_ASSERT_TRUE(test_root_dyadic_load_hex(rows, 5, &source_words, &captured), "complete independent source capture");
        source = num2_float_publish(numf_from_words(captured.words, captured.count, captured.scale,
                                                    captured.negative, precision));
        TEST_ASSERT_TRUE(matches(source, precision, captured), "stored input retains every captured bit and its precision");
    } else {
        source = num2_create_from_string(text);
        TEST_ASSERT_TRUE(num2_is_valid(source) && num2_is_exact(source), "original exact rational source");
    }
    char *before = keep_text(num2_to_c_string(source), 0);
    TEST_ASSERT_TRUE(before && !num2_set_default_prec_bits(precision + 17), "original value and separate calling default");
    static number2_t (*const functions[])(number2_t) = {num2_gamma, num2_lgamma};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
        number2_t result = functions[operation](source);
        if (!matches(result, requested, expected))
            fprintf(stderr, "finite Gamma case=%u bits=%zu requested=%zu stored=%u operation=%u mode=%u\n",
                    identity, precision, requested, stored, operation, mode);
        TEST_ASSERT_TRUE(matches(result, requested, expected), "complete final rounding and physical result precision");
        char *after = keep_text(num2_to_c_string(source), 1);
        TEST_ASSERT_TRUE(after && !strcmp(before, after) && fegetround() == modes[mode] &&
                num2_get_default_prec_bits() == precision + 17, "source, calling default and host direction unchanged");
        num2_destroy(&result);
    }
    TEST_ASSERT_TRUE(!fesetround(original_mode), "restore original fixture host direction");
    num2_destroy(&source);
}

static void run_rows(size_t precision)
{
    const char *path = getenv("NUMBER2_GAMMA_COMPACT_DATABASE");
    const char *choice = getenv("NUMBER2_GAMMA_COMPACT_CASE");
    unsigned long identity = 0;
    if (choice) {
        char *end;
        identity = strtoul(choice, &end, 10);
        TEST_ASSERT_TRUE(*choice && !*end && identity <= 29, "original finite Gamma fixture or all-case selector zero");
    }
    const char *query = "SELECT c.id,c.source_text,e.stored,e.operation,e.requested,"
        "e.source_significand,e.source_scale,e.source_negative,e.significand,e.scale,e.negative "
        "FROM gamma_compact_case c JOIN gamma_compact_expected e ON e.id=c.id "
        "WHERE e.bits=?1 AND (?2=0 OR c.id=?2) ORDER BY c.id,e.stored,e.operation";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, (sqlite3_int64)precision) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, (sqlite3_int64)identity) == SQLITE_OK, "read-only original Gamma fixtures and answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(precision);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (identity ? 4 : 116),
            "every retained source form and operation checked at the selected budget");
}

static void budget_1(void) { run_rows(1); }
static void budget_2(void) { run_rows(2); }
static void budget_7(void) { run_rows(7); }
static void budget_31(void) { run_rows(31); }
static void budget_53(void) { run_rows(53); }
static void budget_64(void) { run_rows(64); }
static void budget_79(void) { run_rows(79); }
static void budget_89(void) { run_rows(89); }
static void budget_90(void) { run_rows(90); }
static void budget_106(void) { run_rows(106); }
static void budget_107(void) { run_rows(107); }
static void budget_128(void) { run_rows(128); }
static void budget_160(void) { run_rows(160); }
static void budget_192(void) { run_rows(192); }
static void budget_256(void) { run_rows(256); }
static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select an original finite Gamma precision budget"); }

/* Register all original finite-source precision groups in the sequential MARS harness. */
int tests_main(void)
{
    static const struct {
        size_t precision;
        const char *name;
        void (*check)(void);
    } cases[] = {
        {1, "budget_1", budget_1},
        {2, "budget_2", budget_2},
        {7, "budget_7", budget_7},
        {31, "budget_31", budget_31},
        {53, "budget_53", budget_53},
        {64, "budget_64", budget_64},
        {79, "budget_79", budget_79},
        {89, "budget_89", budget_89},
        {90, "budget_90", budget_90},
        {106, "budget_106", budget_106},
        {107, "budget_107", budget_107},
        {128, "budget_128", budget_128},
        {160, "budget_160", budget_160},
        {192, "budget_192", budget_192},
        {256, "budget_256", budget_256},
    };
    const char *bits = getenv("NUMBER2_GAMMA_COMPACT_PRECISION");
    char *end = NULL;
    unsigned long requested = bits ? strtoul(bits, &end, 10) : 0;
    bool selected = false;
    TEST_SECTION("Native complete-bit finite Gamma and log-Gamma fixtures");
    if (!bits || (*bits && !*end)) {
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            if (bits && cases[i].precision != requested)
                continue;
            selected = true;
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number2,gamma,finite", cases[i].check);
        }
    }
    if (!selected)
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,gamma,finite,isolated");
    return TEST_EXIT_CODE();
}
