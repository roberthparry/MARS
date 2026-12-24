/**
 * @file test_gamma_classified.c
 * @brief Native MARS tests for every retained scalar Gamma-family classified limit.
 *
 * Persistent canonical limits supply expectations without a numerical reference engine.
 * Parsed aliases, stored sources, physical precision, detached result owners and all
 * host modes retain their original checks. The optional classified-limit utility
 * independently verifies the SQL expectations, including signed polygamma asymptotics.
 */
#include <fenv.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

typedef struct {
    const char *name;
    number2_t (*function)(number2_t);
    unsigned order;
} operation_t;

static const operation_t operations[] = {
    [ 0] = {"gamma",         num2_gamma,         0},
    [ 1] = {"lgamma",        num2_lgamma,        0},
    [ 2] = {"digamma",       num2_digamma,       0},
    [ 3] = {"trigamma",      num2_trigamma,      1},
    [ 4] = {"tetragamma",    num2_tetragamma,    2},
    [ 5] = {"gammainv",      num2_gammainv,      0},
    [ 6] = {"gammainv_m1",   num2_gammainv_m1,   0},
    [ 7] = {"lgammainv",     num2_lgammainv,     0},
    [ 8] = {"lgammainv_m1",  num2_lgammainv_m1,  0},
    [ 9] = {"digammainv",    num2_digammainv,    0},
    [10] = {"trigammainv",   num2_trigammainv,   0},
    [11] = {"tetragammainv",  num2_tetragammainv, 0},
    [12] = {"factorialinv",  num2_factorialinv,  0},
    [13] = {"polygamma_0",   NULL,              0},
    [14] = {"polygamma_1",   NULL,              1},
    [15] = {"polygamma_2",   NULL,              2},
    [16] = {"polygamma_3",   NULL,              3},
    [17] = {"polygamma_4",   NULL,              4},
    [18] = {"polygamma_17",  NULL,              17},
    [19] = {"polygamma_64",  NULL,              64},
    [20] = {"polygamma_max", NULL,              UINT_MAX},
};

static sqlite3 *database;
static sqlite3_stmt *rows;
static char *pending_text[2];
static number2_t pending_answer;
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
    num2_destroy(&pending_answer);
    for (unsigned slot = 0; slot < sizeof(pending_text) / sizeof(*pending_text); ++slot)
        keep_text(NULL, slot);
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release limit fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void fixture(size_t precision)
{
    num2_destroy(&pending_answer);
    NUM2_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary classified fixture lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    unsigned operation = (unsigned)sqlite3_column_int(rows, 1);
    const char *text = (const char *)sqlite3_column_text(rows, 2);
    const char *wanted = (const char *)sqlite3_column_text(rows, 3);
    test_limit_t expected;
    TEST_ASSERT_TRUE(identity && operation < sizeof(operations) / sizeof(*operations) && text &&
            test_limit_parse(wanted, &expected), "retained classified fixture and canonical expected limit");
    const operation_t *entry = operations + operation;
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
            TEST_ASSERT_TRUE(num2_get_prec_bits(original) == precision + 17, "parsed immortal follows calling default");
            number2_t answer = entry->function ? entry->function(original) : num2_polygamma(entry->order, original);
            TEST_ASSERT_TRUE(test_limit_matches(answer, expected, precision + 17), "immortal limit and calling budget");
            num2_destroy(&answer);
        }
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
            num2_scope_t *scope = num2_scope_enter();
            TEST_ASSERT_TRUE(scope != NULL, "ordinary source scope");
            number2_t argument = num2_clone(input);
            number2_t answer = entry->function ? entry->function(argument) : num2_polygamma(entry->order, argument);
            pending_answer = num2_scope_detach(answer);
            num2_scope_leave(&scope);
            if (!test_limit_matches(pending_answer, expected, precision))
                fprintf(stderr, "Gamma limit case=%u function=%s bits=%zu stored=%u mode=%u\n",
                        identity, entry->name, precision, stored, mode);
            TEST_ASSERT_TRUE(test_limit_matches(pending_answer, expected, precision),
                    "independent limit, sign and physical budget survive source-scope expiry");
            char *after = keep_text(num2_to_c_string(input), 1);
            TEST_ASSERT_TRUE(after && !strcmp(before, after) && num2_get_prec_bits(input) == precision &&
                    num2_get_default_prec_bits() == precision + 17 && fegetround() == modes[mode],
                    "source, calling default and host direction unchanged");
            num2_destroy(&pending_answer);
        }
        num2_destroy(&input);
        num2_destroy(&original);
    }
    TEST_ASSERT_TRUE(!fesetround(before_mode), "restore original fixture host direction");
}

static void run_rows(size_t precision)
{
    const char *path = getenv("NUMBER2_GAMMA_LIMIT_DATABASE");
    const char *choice = getenv("NUMBER2_GAMMA_LIMIT_CASE");
    unsigned long identity = 0;
    if (choice) {
        char *end;
        identity = strtoul(choice, &end, 10);
        TEST_ASSERT_TRUE(*choice && !*end && identity >= 1 && identity <= 63, "original isolated Gamma identity");
    }
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,operation,source_text,expected_text FROM gamma_classified_case "
                              "WHERE ?1=0 OR id=?1 ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, (sqlite3_int64)identity) == SQLITE_OK, "read-only original Gamma selection");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(precision);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (choice ? 1 : 63), "complete retained Gamma limit inventory");
}

static void one_bit(void) { run_rows(1); }
static void binary64_budget(void) { run_rows(53); }
static void qfloat_budget(void) { run_rows(106); }
static void medium_budget(void) { run_rows(256); }
static void wider_budget(void) { run_rows(1024); }
static void slider_budget(void) { run_rows(6656); }
static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select an original Gamma precision budget"); }

/* Register every original precision group with the sequential ordinary MARS harness. */
int tests_main(void)
{
    static const struct {
        size_t precision;
        const char *name;
        void (*check)(void);
    } cases[] = {
        {1, "one_bit", one_bit},
        {53, "binary64_budget", binary64_budget},
        {106, "qfloat_budget", qfloat_budget},
        {256, "medium_budget", medium_budget},
        {1024, "wider_budget", wider_budget},
        {6656, "slider_budget", slider_budget},
    };
    const char *bits = getenv("NUMBER2_GAMMA_LIMIT_PRECISION");
    char *end = NULL;
    unsigned long requested = bits ? strtoul(bits, &end, 10) : 0;
    bool selected = false;
    TEST_SECTION("Native persisted Gamma-family classified limits");
    if (!bits || (*bits && !*end)) {
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            if (bits && cases[i].precision != requested)
                continue;
            selected = true;
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number2,gamma,limits", cases[i].check);
        }
    }
    if (!selected)
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,gamma,limits,isolated");
    return TEST_EXIT_CODE();
}
