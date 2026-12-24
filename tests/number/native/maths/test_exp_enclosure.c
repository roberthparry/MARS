/**
 * @file test_exp_enclosure.c
 * @brief Native real exponential boundary checks with independently preserved source semantics.
 *
 * Complete persisted answers retain every original precision, named identity, exact rational and
 * rounded decimal capture. Ordinary source ratios, signed zero and physical input budgets are
 * independently recorded, including the original binary boundary offsets. All four host modes,
 * escaped result owners and source/default preservation remain checked without a runtime oracle.
 * The explicit optional generator alone uses MPFR and never modifies catalogue storage.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words;
static char *pending_text[4];
static number2_t pending_answer;
static size_t saved_precision, selected_precision;
static unsigned selected_identity, selected_count;
static int saved_mode;
static number2_t (*const operations[])(number2_t) = {num2_exp, num2_expm1};
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};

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
    free(expected_words);
    expected_words = NULL;
    for (unsigned i = 0; i < sizeof(pending_text) / sizeof(*pending_text); ++i)
        keep_text(NULL, i);
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release exponential fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool matches(number2_t answer, size_t precision, test_root_dyadic_t expected)
{
    if (!num2_is_valid(answer) || !num2_is_real(answer))
        return false;
    if (!num2_is_exact(answer))
        return test_numeric_dyadic_matches(answer, precision, expected);
    number2_integer_view_t integer;
    return num2_integer_borrow(&answer, &integer) && test_root_dyadic_equal(expected,
        (test_root_dyadic_t){integer.words, integer.count, 0, integer.negative});
}

static void check_source(number2_t source, unsigned kind)
{
    size_t physical = (size_t)sqlite3_column_int64(rows, 7);
    TEST_ASSERT_TRUE(num2_get_prec_bits(source) == physical, "original exact or physical finite source budget");
    if (kind)
        return;
    number2_t numerator = {0}, denominator = {0};
    TEST_ASSERT_TRUE(num2_get_fraction_parts(source, &numerator, &denominator), "complete original source ratio");
    char *top = keep_text(num2_to_c_string(numerator), 2), *bottom = keep_text(num2_to_c_string(denominator), 3);
    const char *wanted_top = (const char *)sqlite3_column_text(rows, 8);
    const char *wanted_bottom = (const char *)sqlite3_column_text(rows, 9);
    TEST_ASSERT_TRUE(top && bottom && wanted_top && wanted_bottom &&
            !strcmp(top, wanted_top) && !strcmp(bottom, wanted_bottom),
            "every exact rational or captured decimal bit agrees with the independent original-source ratio");
    if (num2_is_zero(source))
        TEST_ASSERT_TRUE(!!signbit(num2_to_double(source)) == (sqlite3_column_int(rows, 10) != 0),
                "original signed-zero capture");
    num2_destroy(&numerator);
    num2_destroy(&denominator);
}

static void fixture(void)
{
    num2_destroy(&pending_answer);
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary exponential fixture lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    size_t precision = (size_t)sqlite3_column_int64(rows, 1);
    unsigned operation = (unsigned)sqlite3_column_int(rows, 2);
    unsigned kind = (unsigned)sqlite3_column_int(rows, 4);
    TEST_ASSERT_TRUE(identity && operation < sizeof(operations) / sizeof(*operations) && kind <= 3 &&
            !fesetround(FE_TONEAREST) && !num2_set_default_prec_bits(precision), "original fixture dispatch and environment");
    const number2_t named[] = {NUM2_PI, NUM2_E, NUM2_LN2};
    number2_t source = kind ? num2_clone(named[kind - 1]) :
        num2_create_from_string((const char *)sqlite3_column_text(rows, 3));
    TEST_ASSERT_TRUE(num2_is_valid(source), "retained original scalar or named source");
    if (sqlite3_column_type(rows, 5) != SQLITE_NULL) {
        number2_t offset = num2_pow_int(NUM2_TWO, sqlite3_column_int(rows, 5));
        TEST_ASSERT_TRUE(num2_is_valid(offset), "original exact binary offset");
        number2_t adjusted = sqlite3_column_int(rows, 6) ? num2_sub(source, offset) : num2_add(source, offset);
        TEST_ASSERT_TRUE(num2_is_valid(adjusted), "original independently captured boundary source");
        num2_destroy(&source);
        num2_destroy(&offset);
        source = adjusted;
    }
    check_source(source, kind);
    number2_t unchanged = num2_clone(source);
    char *before = keep_text(num2_to_c_string(source), 0);
    test_root_dyadic_t expected;
    TEST_ASSERT_TRUE(before && test_root_dyadic_load_hex(rows, 11, &expected_words, &expected),
            "complete original snapshot and independently rounded exponential expectation");
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "incoming host rounding direction");
        num2_scope_t *inner = num2_scope_enter();
        TEST_ASSERT_TRUE(inner != NULL, "nested result lifetime scope");
        pending_answer = num2_scope_detach(operations[operation](source));
        num2_scope_leave(&inner);
        bool matched = matches(pending_answer, precision, expected);
        if (!matched)
            fprintf(stderr, "real exponential case=%u bits=%zu operation=%u kind=%u mode=%u errno=%d\n",
                    identity, precision, operation, kind, mode, errno);
        TEST_ASSERT_TRUE(matched, "complete correctly rounded original-source result, precision and zero sign");
        char *after = keep_text(num2_to_c_string(source), 1);
        TEST_ASSERT_TRUE(after && !strcmp(before, after) && num2_eq(source, unchanged), "borrowed source remains unchanged");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                "caller rounding and default precision unchanged");
        num2_destroy(&pending_answer);
    }
}

static void run_rows(void)
{
    const char *path = getenv("NUMBER2_EXP_DATABASE");
    const char *query = "SELECT c.id,c.bits,c.operation,c.source,c.source_kind,c.binary_offset,c.offset_negative,"
        "e.source_bits,e.source_numerator,e.source_denominator,e.source_negative_zero,e.significand,e.scale,e.negative "
        "FROM exp_enclosure_case c JOIN exp_enclosure_expected e ON e.id=c.id AND e.bits=c.bits "
        "WHERE (?1=0 OR c.id=?1) AND (?2=0 OR c.bits=?2) ORDER BY c.id";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, selected_identity) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 2, (sqlite3_int64)selected_precision) == SQLITE_OK,
            "read-only original exponential identities, complete captures and independent answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture();
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == selected_count, "complete original selected exponential inventory");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained real exponential identity"); }

/* Preserve all original boundary and source cohorts in separately reported native precision groups. */
int tests_main(void)
{
    static const struct {
        size_t precision;
        unsigned count;
        const char *name;
    } cases[] = {
        {31, 48, "budget_31"},
        {32, 48, "budget_32"},
        {52, 48, "budget_52"},
        {53, 76, "budget_53"},
        {54, 48, "budget_54"},
        {63, 48, "budget_63"},
        {64, 48, "budget_64"},
        {65, 48, "budget_65"},
        {105, 48, "budget_105"},
        {106, 76, "budget_106"},
        {107, 48, "budget_107"},
        {127, 48, "budget_127"},
        {128, 48, "budget_128"},
        {129, 48, "budget_129"},
        {191, 48, "budget_191"},
        {192, 48, "budget_192"},
        {193, 48, "budget_193"},
        {255, 48, "budget_255"},
        {256, 60, "budget_256"},
        {257, 48, "budget_257"},
        {499, 48, "budget_499"},
        {500, 48, "budget_500"},
        {511, 48, "budget_511"},
        {512, 48, "budget_512"},
        {513, 48, "budget_513"},
        {1024, 48, "budget_1024"},
        {1092, 48, "budget_1092"},
        {1093, 48, "budget_1093"},
        {1100, 48, "budget_1100"},
        {1101, 48, "budget_1101"},
        {1108, 48, "budget_1108"},
        {1109, 48, "budget_1109"},
        {1193, 48, "budget_1193"},
        {1194, 48, "budget_1194"},
        {1236, 48, "budget_1236"},
        {1237, 48, "budget_1237"},
        {1280, 48, "budget_1280"},
        {1536, 48, "budget_1536"},
        {2048, 48, "budget_2048"},
        {4096, 48, "budget_4096"},
        {6656, 48, "budget_6656"},
    };
    const char *choice = getenv("NUMBER2_EXP_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    TEST_SECTION("Native complete-bit original-source exponential boundaries");
    if (choice && (!*choice || *end || requested > UINT_MAX))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,exp,isolated");
    else if (requested) {
        selected_identity = (unsigned)requested;
        selected_precision = 0;
        selected_count = 1;
        TEST_RUN_IN_GROUP(run_rows, tests, "number2,exp,isolated");
    } else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            selected_identity = 0;
            selected_precision = cases[i].precision;
            selected_count = cases[i].count;
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number2,exp,enclosure", run_rows);
        }
    return TEST_EXIT_CODE();
}
