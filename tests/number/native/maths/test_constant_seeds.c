/**
 * @file test_constant_seeds.c
 * @brief Native cold-process constant and exponential checks across every retained precision boundary.
 *
 * Every original fixture runs in a separately forked and sequentially joined child. The parent does
 * no mathematical work, so prior fixtures cannot warm the child's constant caches. Persisted answers
 * agree at two independent wider reference budgets. Complete result bits, physical precision, all
 * four host modes, exact sources and source preservation remain checked without a numerical oracle.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words;
static size_t selected_precision;
static unsigned selected_identity;
static unsigned selected_count;

static bool teardown_case(void)
{
    free(expected_words);
    expected_words = NULL;
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK,
            __FILE__, __LINE__, "release cold-fixture catalogue without mathematical cache initialisation");
}

TEST_FIXTURE_TEARDOWN(teardown_case);

static bool check(sqlite3_stmt *row, test_root_dyadic_t expected)
{
    size_t precision = (size_t)sqlite3_column_int64(row, 1);
    unsigned operation = (unsigned)sqlite3_column_int(row, 2);
    unsigned numerator = (unsigned)sqlite3_column_int(row, 3);
    long exponent = (long)sqlite3_column_int64(row, 4);
    NUM_SCOPE(scope);
    if (!test_assert_true(scope && operation <= 1 && exponent <= 0 &&
            !fesetround(FE_TONEAREST) && !num_set_default_prec_bits(precision),
            __FILE__, __LINE__, "cold fixture environment and original exact dimensions"))
        return false;
    number_t integer = num_create_from_long(numerator), one = num_create_from_long(1);
    number_t divisor = number_shl_floor(one, -exponent), source = num_div(integer, divisor);
    number_t unchanged = num_clone(source);
    if (!test_assert_true(num_is_valid(source) && num_is_valid(unchanged) && num_is_exact(source),
            __FILE__, __LINE__, "original exact source construction"))
        return false;
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        if (!test_assert_true(!fesetround(modes[mode]), __FILE__, __LINE__, "host rounding selection"))
            return false;
        number_t value = operation ? num_exp(source) : num_const_prec(NUM_LN2, precision);
        bool valid = test_numeric_dyadic_matches(value, precision, expected);
        if (!valid)
            fprintf(stderr, "cold constant case=%u bits=%zu operation=%u mode=%u errno=%d\n",
                    (unsigned)sqlite3_column_int(row, 0), precision, operation, mode, errno);
        bool matched = test_assert_true(valid, __FILE__, __LINE__, "every independently rounded result bit and physical budget");
        bool preserved = test_assert_true(num_eq(source, unchanged) && fegetround() == modes[mode] &&
                num_get_default_prec_bits() == precision, __FILE__, __LINE__, "original source and caller policies unchanged");
        num_destroy(&value);
        if (!matched || !preserved)
            return false;
    }
    return true;
}

static void run_rows(void)
{
    const char *path = getenv("NUMBER_CONSTANT_SEED_DATABASE");
    const char *query = "SELECT c.id,c.bits,c.operation,c.numerator,c.exponent,e.significand,e.scale,e.negative "
        "FROM constant_seed_case c JOIN constant_seed_expected e ON e.id=c.id AND e.bits=c.bits "
        "WHERE (?1=0 OR c.id=?1) AND (?2=0 OR c.bits=?2) ORDER BY c.id";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, selected_identity) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, (sqlite3_int64)selected_precision) == SQLITE_OK,
            "read-only original cold fixtures and independently rounded complete answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        test_root_dyadic_t expected;
        TEST_ASSERT_TRUE(test_root_dyadic_load_hex(rows, 5, &expected_words, &expected), "complete independent cold expectation");
        fflush(NULL);
        pid_t child = fork();
        TEST_ASSERT_TRUE(child >= 0, "one sequentially isolated fixture child");
        if (!child)
            _exit(check(rows, expected) ? 0 : 1);
        int result = 0;
        pid_t waited;
        do {
            waited = waitpid(child, &result, 0);
        } while (waited < 0 && errno == EINTR);
        TEST_ASSERT_TRUE(waited == child && WIFEXITED(result) && !WEXITSTATUS(result), "complete isolated fixture result");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == selected_count, "complete original cold fixture selection");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained cold constant fixture"); }

/* Keep every original cold identity, precision group and isolated selector in the ordinary MARS harness. */
int tests_main(void)
{
    static const struct {
        size_t precision;
        const char *name;
        unsigned count;
    } cases[] = {
        {31, "budget_31", 1},
        {53, "budget_53", 4},
        {106, "budget_106", 4},
        {512, "budget_512", 4},
        {1024, "budget_1024", 1},
        {6656, "budget_6656", 153},
        {8192, "budget_8192", 4},
        {16232, "budget_16232", 4},
        {16233, "budget_16233", 4},
        {16256, "budget_16256", 4},
        {16257, "budget_16257", 4},
        {16296, "budget_16296", 3},
        {16320, "budget_16320", 4},
        {16321, "budget_16321", 4},
        {16384, "budget_16384", 156},
        {16448, "budget_16448", 4},
        {32768, "budget_32768", 4},
    };
    const char *choice = getenv("NUMBER_CONSTANT_SEED_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    TEST_SECTION("Native isolated cold constant and exponential fixtures");
    if (choice && (!*choice || *end || requested > UINT_MAX))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number,constants,cold,isolated");
    else if (requested) {
        selected_identity = (unsigned)requested;
        selected_precision = 0;
        selected_count = 1;
        TEST_RUN_IN_GROUP(run_rows, tests, "number,constants,cold,isolated");
    } else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            selected_identity = 0;
            selected_precision = cases[i].precision;
            selected_count = cases[i].count;
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number,constants,cold", run_rows);
        }
    return TEST_EXIT_CODE();
}
