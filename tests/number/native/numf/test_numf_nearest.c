/**
 * @file test_numf_nearest.c
 * @brief Native complete-bit checks for nearest-even integer extraction from exact dyadics.
 *
 * All original seeded magnitudes, midpoint neighbours, tiny scales, signed zeros and carry
 * boundaries are persisted with independent complete integer answers. Each source is evaluated
 * in four host rounding modes. The shared MARS harness reports every original precision group;
 * ordinary tests read fixtures without creating storage or loading reference libraries.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *source_words, *answer_words;
static numf_t *source;
static number2_t pending_answer;
static char *answer_text;
static int saved_mode;
static size_t selected_budget;
static unsigned selected_identity;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};

static bool setup_case(void)
{
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    numf_free(source);
    source = NULL;
    num2_destroy(&pending_answer);
    free(source_words);
    free(answer_words);
    free(answer_text);
    source_words = answer_words = NULL;
    answer_text = NULL;
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && !fesetround(saved_mode),
            __FILE__, __LINE__, "release nearest-even fixtures and restore the caller host mode");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void fixture(void)
{
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    size_t precision = (size_t)sqlite3_column_int64(rows, 7);
    test_root_dyadic_t original, expected;
    TEST_ASSERT_TRUE(identity && precision && test_root_dyadic_load_hex(rows, 4, &source_words, &original) &&
            test_root_dyadic_load_hex(rows, 8, &answer_words, &expected), "complete original source and integer answer");
    source = numf_from_words(original.words, original.count, original.scale, original.negative, precision);
    TEST_ASSERT_TRUE(source != NULL, "exact finite dyadic source at its original physical precision");
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host mode selection");
        pending_answer = numf_nearest_integer(source);
        number2_integer_view_t view;
        TEST_ASSERT_TRUE(num2_is_valid(pending_answer) && num2_integer_borrow(&pending_answer, &view),
                "owning exact integer result");
        bool matched = test_root_dyadic_equal(
                (test_root_dyadic_t){view.words, view.count, 0, view.negative}, expected);
        if (!matched)
            fprintf(stderr, "Nearest-even case=%u source_bits=%zu mode=%u errno=%d\n",
                    identity, precision, mode, errno);
        TEST_ASSERT_TRUE(matched, "complete independently computed nearest-even integer and canonical sign");
        answer_text = num2_to_c_string(pending_answer);
        const char *decimal = (const char *)sqlite3_column_text(rows, 11);
        TEST_ASSERT_TRUE(answer_text && decimal && !strcmp(answer_text, decimal), "canonical independent decimal answer");
        TEST_ASSERT_TRUE(fegetround() == modes[mode], "unchanged caller host rounding mode");
        free(answer_text);
        answer_text = NULL;
        num2_destroy(&pending_answer);
    }
    numf_free(source);
    source = NULL;
}

static void run_rows(void)
{
    const char *path = getenv("NUMBER2_NEAREST_DATABASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,budget,sample,top,significand,scale,negative,bits,"
                    "answer_significand,answer_scale,answer_negative,answer_decimal FROM nearest_integer_case "
                    "WHERE (?1=0 OR id=?1) AND (?2=0 OR budget=?2) ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, selected_identity) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, (sqlite3_int64)selected_budget) == SQLITE_OK,
            "read-only original seeded source and independent nearest-even answer selection");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture();
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (selected_identity ? 1u : 720u),
            "complete original selected source inventory");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained nearest-even fixture identity"); }

/* Register the original precision groups with optional individual fixture selection. */
int tests_main(void)
{
    static const struct {
        size_t budget;
        const char *name;
    } cases[] = {
        {1, "budget_1"},
        {2, "budget_2"},
        {16, "budget_16"},
        {32, "budget_32"},
        {64, "budget_64"},
        {65, "budget_65"},
        {128, "budget_128"},
        {137, "budget_137"},
        {1024, "budget_1024"},
        {6656, "budget_6656"},
    };
    const char *choice = getenv("NUMBER2_NEAREST_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    TEST_SECTION("Native complete-bit nearest-even integer extraction");
    if (choice && (!*choice || *end || requested > UINT_MAX))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,nearest,isolated");
    else if (requested) {
        selected_identity = (unsigned)requested;
        selected_budget = 0;
        TEST_RUN_IN_GROUP(run_rows, tests, "number2,nearest,isolated");
    } else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            selected_identity = 0;
            selected_budget = cases[i].budget;
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number2,nearest", run_rows);
        }
    return TEST_EXIT_CODE();
}
