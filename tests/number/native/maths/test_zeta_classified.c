/**
 * @file test_zeta_classified.c
 * @brief Native MARS tests for retained scalar and paired zeta limits.
 *
 * Canonical persisted limits replace runtime numerical references. Every original
 * source form, precision, host mode and paired-output shape remains covered. Detached
 * owners are inspected after their source scope expires; parsed immortal aliases
 * continue to follow the independently chosen calling budget. The optional classified
 * reference utility checks the mathematical SQL expectations without invoking this code.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static char *pending_text[2];
static number2_t pending_answers[2];
static size_t saved_precision;
static size_t selected_precision;
static int saved_mode;
static number2_t (*const operations[])(number2_t) = {num2_zeta, num2_zetap};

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
    for (unsigned slot = 0; slot < 2; ++slot) {
        num2_destroy(pending_answers + slot);
        keep_text(NULL, slot);
    }
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release detached limits and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void fixture(size_t precision)
{
    for (unsigned slot = 0; slot < 2; ++slot)
        num2_destroy(pending_answers + slot);
    NUM2_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary zeta fixture lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    unsigned operation = (unsigned)sqlite3_column_int(rows, 1);
    const char *text = (const char *)sqlite3_column_text(rows, 2);
    const char *wanted = (const char *)sqlite3_column_text(rows, 3);
    test_limit_t source_limit, expected;
    TEST_ASSERT_TRUE(identity && operation < sizeof(operations) / sizeof(*operations) &&
            test_limit_parse(text, &source_limit) && test_limit_parse(wanted, &expected),
            "retained zeta identity and canonical classified literals");
    test_limit_t slope = source_limit.infinite && !source_limit.negative ?
        (test_limit_t){.zero = true} : (test_limit_t){.nan = true};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int before_mode = fegetround();
    for (unsigned stored = 0; stored < 2; ++stored) {
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(precision), "original source budget");
        number2_t original = stored ? num2_create_from_double(strtod(text, NULL)) : num2_create_from_string(text);
        number2_t input = num2_const_prec(original, precision);
        TEST_ASSERT_TRUE(num2_is_valid(input) && num2_get_prec_bits(input) == precision, "classified source owner");
        char *before = keep_text(num2_to_c_string(input), 0);
        TEST_ASSERT_TRUE(before && !num2_set_default_prec_bits(precision + 17), "independent calling default");
        if (!stored) {
            number2_t answer = operations[operation](original);
            TEST_ASSERT_TRUE(test_limit_matches(answer, expected, precision + 17), "immortal limit follows calling budget");
            num2_destroy(&answer);
        }
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
            num2_scope_t *scope = num2_scope_enter();
            TEST_ASSERT_TRUE(scope != NULL, "ordinary source scope");
            number2_t argument = num2_clone(input), answer = operations[operation](argument);
            pending_answers[0] = num2_scope_detach(answer);
            num2_scope_leave(&scope);
            if (!test_limit_matches(pending_answers[0], expected, precision))
                fprintf(stderr, "zeta limit case=%u operation=%u bits=%zu stored=%u mode=%u\n",
                        identity, operation, precision, stored, mode);
            TEST_ASSERT_TRUE(test_limit_matches(pending_answers[0], expected, precision),
                    "complete limit and physical precision survive source-scope expiry");
            num2_destroy(pending_answers);
            if (!operation) {
                scope = num2_scope_enter();
                TEST_ASSERT_TRUE(scope != NULL, "paired source scope");
                argument = num2_clone(input);
                number2_t derivative = {0};
                answer = num2_zeta_pair(argument, &derivative);
                pending_answers[0] = num2_scope_detach(answer);
                pending_answers[1] = num2_scope_detach(derivative);
                num2_scope_leave(&scope);
                TEST_ASSERT_TRUE(test_limit_matches(pending_answers[0], expected, precision) &&
                        test_limit_matches(pending_answers[1], slope, precision), "both detached paired limit owners");
                num2_destroy(pending_answers);
                num2_destroy(pending_answers + 1);
                answer = num2_zeta_pair(input, NULL);
                TEST_ASSERT_TRUE(test_limit_matches(answer, expected, precision), "optional auxiliary output omitted");
                num2_destroy(&answer);
            }
            char *after = keep_text(num2_to_c_string(input), 1);
            TEST_ASSERT_TRUE(after && !strcmp(before, after) && num2_get_prec_bits(input) == precision &&
                    num2_get_default_prec_bits() == precision + 17 && fegetround() == modes[mode],
                    "source, default and host direction unchanged");
        }
        num2_destroy(&input);
        num2_destroy(&original);
    }
    TEST_ASSERT_TRUE(!fesetround(before_mode), "restore original fixture host direction");
}

static void run_rows(size_t precision)
{
    TEST_ASSERT_TRUE(precision && !num2_set_default_prec_bits(precision), "selected supported zeta precision");
    const char *path = getenv("NUMBER2_ZETA_CLASSIFIED_DATABASE");
    const char *choice = getenv("NUMBER2_ZETA_CLASSIFIED_CASE");
    unsigned long identity = 0;
    if (choice) {
        char *end;
        identity = strtoul(choice, &end, 10);
        TEST_ASSERT_TRUE(*choice && !*end && identity <= 6, "original zeta identity or all-case selector zero");
    }
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,operation,source_text,expected_text FROM zeta_classified_case "
                              "WHERE ?1=0 OR id=?1 ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, (sqlite3_int64)identity) == SQLITE_OK, "read-only original zeta selection");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(precision);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (identity ? 1 : 6), "complete retained zeta limit inventory");
}

static void invalid_handles(void)
{
    errno = 0;
    TEST_ASSERT_TRUE(!num2_is_valid(num2_zeta((number2_t){0})) && errno == EINVAL, "invalid forward handle rejected");
    errno = 0;
    TEST_ASSERT_TRUE(!num2_is_valid(num2_zetap((number2_t){0})) && errno == EINVAL, "invalid auxiliary handle rejected");
}

static void one_bit(void) { run_rows(1); }
static void two_bits(void) { run_rows(2); }
static void short_budget(void) { run_rows(7); }
static void binary64_budget(void) { run_rows(53); }
static void qfloat_budget(void) { run_rows(106); }
static void medium_budget(void) { run_rows(256); }
static void slider_budget(void) { run_rows(6656); }
static void wide_budget(void) { run_rows(16384); }
static void maximum_fixture_budget(void) { run_rows(65536); }
static void selected_budget(void) { run_rows(selected_precision); }
static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a supported positive zeta precision"); }

/* Register each original precision group and the preserved invalid-handle checks. */
int tests_main(void)
{
    static const struct {
        const char *name;
        void (*check)(void);
    } cases[] = {
        {"one_bit", one_bit},
        {"two_bits", two_bits},
        {"short_budget", short_budget},
        {"binary64_budget", binary64_budget},
        {"qfloat_budget", qfloat_budget},
        {"medium_budget", medium_budget},
        {"slider_budget", slider_budget},
        {"wide_budget", wide_budget},
        {"maximum_fixture_budget", maximum_fixture_budget},
    };
    TEST_SECTION("Native persisted scalar and paired zeta classified limits");
    const char *bits = getenv("NUMBER2_ZETA_CLASSIFIED_PRECISION");
    if (bits) {
        char *end;
        selected_precision = strtoul(bits, &end, 10);
        if (!*bits || *end || !selected_precision)
            TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,zeta,limits,isolated");
        else
            TEST_RUN_IN_GROUP(selected_budget, tests, "number2,zeta,limits,isolated");
    } else {
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number2,zeta,limits", cases[i].check);
    }
    TEST_RUN_IN_GROUP(invalid_handles, tests, "number2,zeta,limits,invalid");
    return TEST_EXIT_CODE();
}
