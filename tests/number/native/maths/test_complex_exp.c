/**
 * @file test_complex_exp.c
 * @brief Native MARS Cartesian exponential checks with independent original-coordinate captures.
 *
 * Complete persisted answers replace runtime MPC evaluations. Exact fractions and decimal coordinates
 * captured at their original budgets retain independently recorded canonical ratios. Every original
 * precision group, host mode, near-axis input and detached owner remains checked. Ordinary tests read
 * fixtures without generating them, retain no source-row addresses and need no reference libraries.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words[2];
static char *pending_text[4];
static number_t pending_answer;
static size_t saved_precision, selected_precision;
static unsigned selected_identity;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};

static char *keep_text(char *text, unsigned slot)
{
    free(pending_text[slot]);
    pending_text[slot] = text;
    return text;
}

static bool setup_case(void)
{
    saved_precision = num_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    num_destroy(&pending_answer);
    for (unsigned i = 0; i < sizeof(expected_words) / sizeof(*expected_words); ++i) {
        free(expected_words[i]);
        expected_words[i] = NULL;
    }
    for (unsigned i = 0; i < sizeof(pending_text) / sizeof(*pending_text); ++i)
        keep_text(NULL, i);
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release Cartesian fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void check_source(number_t component, unsigned first)
{
    number_t numerator = {0}, denominator = {0};
    TEST_ASSERT_TRUE(number_real_fraction_parts(component, &numerator, &denominator), "complete original coordinate ratio");
    char *top = keep_text(num_to_c_string(numerator), 2);
    char *bottom = keep_text(num_to_c_string(denominator), 3);
    const char *expected_top = (const char *)sqlite3_column_text(rows, first);
    const char *expected_bottom = (const char *)sqlite3_column_text(rows, first + 1);
    TEST_ASSERT_TRUE(top && bottom && expected_top && expected_bottom &&
            !strcmp(top, expected_top) && !strcmp(bottom, expected_bottom),
            "original exact fraction or captured decimal agrees with independent complete source ratio");
    num_destroy(&numerator);
    num_destroy(&denominator);
}

static void fixture(void)
{
    num_destroy(&pending_answer);
    NUM_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary Cartesian fixture lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    size_t precision = (size_t)sqlite3_column_int64(rows, 1);
    TEST_ASSERT_TRUE(identity && precision && !fesetround(FE_TONEAREST) && !num_set_default_prec_bits(precision),
            "retained fixture precision and original capture environment");
    number_t real = num_create_from_string((const char *)sqlite3_column_text(rows, 2));
    number_t imaginary = num_create_from_string((const char *)sqlite3_column_text(rows, 3));
    number_t source = num_create_from_parts(real, imaginary), original = num_clone(source);
    TEST_ASSERT_TRUE(num_is_valid(source) && num_is_valid(original), "live source and independent comparison copy");
    check_source(real, 4);
    check_source(imaginary, 6);
    char *before = keep_text(num_to_c_string(source), 0);
    TEST_ASSERT_TRUE(before != NULL, "complete original Cartesian snapshot");
    test_root_dyadic_t expected[2];
    TEST_ASSERT_TRUE(test_root_dyadic_load_hex(rows, 8, expected_words, expected) &&
            test_root_dyadic_load_hex(rows, 11, expected_words + 1, expected + 1),
            "both independently widened complete expected coordinates");
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding selection");
        num_scope_t *scope = num_scope_enter();
        TEST_ASSERT_TRUE(scope != NULL, "ordinary source scope");
        pending_answer = num_scope_detach(num_exp(source));
        num_scope_leave(&scope);
        TEST_ASSERT_TRUE(num_is_valid(pending_answer) && num_get_prec_bits(pending_answer) == precision,
                "escaped physical result precision");
        number_t part[] = {num_real_part(pending_answer), num_imag_part(pending_answer)};
        for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
            bool matched = test_numeric_dyadic_matches(part[coordinate], precision, expected[coordinate]);
            if (!matched)
                fprintf(stderr, "Cartesian exponential case=%u bits=%zu mode=%u coordinate=%u errno=%d\n",
                        identity, precision, mode, coordinate, errno);
            TEST_ASSERT_TRUE(matched, "complete correctly rounded result coordinate and signed zero");
            num_destroy(part + coordinate);
        }
        char *after = keep_text(num_to_c_string(source), 1);
        TEST_ASSERT_TRUE(after && !strcmp(before, after) && num_eq(source, original), "original source preservation");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == precision,
                "caller policy preservation");
        num_destroy(&pending_answer);
    }
}

static void run_rows(void)
{
    const char *path = getenv("NUMBER_COMPLEX_EXP_DATABASE");
    const char *query = "SELECT c.id,c.bits,c.real_text,c.imaginary_text,"
        "r.source_numerator,r.source_denominator,i.source_numerator,i.source_denominator,"
        "r.significand,r.scale,r.negative,i.significand,i.scale,i.negative "
        "FROM complex_exp_enclosure_case c "
        "JOIN complex_exp_expected r ON r.id=c.id AND r.component=0 AND r.bits=c.bits "
        "JOIN complex_exp_expected i ON i.id=c.id AND i.component=1 AND i.bits=c.bits "
        "WHERE (?1=0 OR c.id=?1) AND (?2=0 OR c.bits=?2) ORDER BY c.id";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, selected_identity) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, (sqlite3_int64)selected_precision) == SQLITE_OK,
            "read-only original Cartesian selection and independent expected coordinates");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture();
        ++count;
    }
    unsigned wanted = selected_identity ? 1 : selected_precision >= 6656 ? 4 : 12;
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == wanted, "complete original selected Cartesian inventory");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained Cartesian exponential identity"); }

/* Register every original precision group while retaining indexed fixture and database selectors. */
int tests_main(void)
{
    static const struct {
        size_t precision;
        const char *name;
    } cases[] = {
        {31, "budget_31"},
        {32, "budget_32"},
        {33, "budget_33"},
        {52, "budget_52"},
        {53, "budget_53"},
        {54, "budget_54"},
        {64, "budget_64"},
        {105, "budget_105"},
        {106, "budget_106"},
        {107, "budget_107"},
        {128, "budget_128"},
        {256, "budget_256"},
        {512, "budget_512"},
        {1024, "budget_1024"},
        {2048, "budget_2048"},
        {6656, "budget_6656"},
        {8192, "budget_8192"},
    };
    const char *choice = getenv("NUMBER_COMPLEX_EXP_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    TEST_SECTION("Native complete-bit Cartesian exponential fixtures");
    if (choice && (!*choice || *end || requested > UINT_MAX))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number,complex,exp,isolated");
    else if (requested) {
        selected_identity = (unsigned)requested;
        selected_precision = 0;
        TEST_RUN_IN_GROUP(run_rows, tests, "number,complex,exp,isolated");
    } else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            selected_identity = 0;
            selected_precision = cases[i].precision;
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number,complex,exp", run_rows);
        }
    return TEST_EXIT_CODE();
}
