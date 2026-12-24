/**
 * @file test_sum_work.c
 * @brief Native MARS complete-bit finite sums and fused products with original signed cancellation inputs.
 *
 * Independently captured source words and singly rounded answers are read from persistent fixtures.
 * Original nullable slots, tiny residues, exponent-span declines, empty inputs and product signs remain
 * checked under every host mode. Complete source snapshots additionally detect operand mutation. The
 * optional reference generator alone uses MPFR; these ordinary tests neither generate data nor use
 * allocation hooks, memory tools or external numerical reference libraries.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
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
static sqlite3_stmt *rows, *values;
static numf_t *sources[16], *pending_float;
static uint64_t *source_words[16], *answer_words;
static test_root_dyadic_t source_expected[16];
static size_t saved_precision;
static int saved_mode;
static unsigned selected_identity;
static bool have_selection;
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    numf_clear(sources, sizeof(sources) / sizeof(*sources));
    numf_free(pending_float);
    pending_float = NULL;
    for (unsigned i = 0; i < sizeof(source_words) / sizeof(*source_words); ++i) {
        free(source_words[i]);
        source_words[i] = NULL;
        source_expected[i] = (test_root_dyadic_t){0};
    }
    free(answer_words);
    answer_words = NULL;
    int first = sqlite3_finalize(rows), second = sqlite3_finalize(values);
    rows = values = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(first == SQLITE_OK && second == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release finite-work fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool open_rows(const char *query)
{
    const char *path = getenv("NUMBER2_SUM_WORK_DATABASE");
    return sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
           sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK;
}

static bool sources_match(unsigned count, size_t bits)
{
    for (unsigned i = 0; i < count; ++i) {
        if (!sources[i]) {
            if (source_expected[i].words)
                return false;
            continue;
        }
        number2_t snapshot = num2_float_publish(numf_with_precision(sources[i], bits));
        bool matched = test_numeric_dyadic_matches(snapshot, bits, source_expected[i]);
        num2_destroy(&snapshot);
        if (!matched)
            return false;
    }
    return true;
}

static bool load_sources(unsigned family, unsigned identity, size_t bits, unsigned count)
{
    numf_clear(sources, sizeof(sources) / sizeof(*sources));
    for (unsigned i = 0; i < sizeof(source_expected) / sizeof(*source_expected); ++i)
        source_expected[i] = (test_root_dyadic_t){0};
    if (!values && sqlite3_prepare_v2(database, "SELECT position,significand,scale,negative,bits "
            "FROM finite_work_source_expected WHERE family=?1 AND id=?2 ORDER BY position",
            -1, &values, NULL) != SQLITE_OK)
        return false;
    if (count > sizeof(sources) / sizeof(*sources) || sqlite3_bind_int(values, 1, family) != SQLITE_OK ||
        sqlite3_bind_int(values, 2, identity) != SQLITE_OK)
        return false;
    unsigned loaded = 0;
    int status;
    while ((status = sqlite3_step(values)) == SQLITE_ROW) {
        if (loaded >= count || (unsigned)sqlite3_column_int(values, 0) != loaded ||
            (size_t)sqlite3_column_int64(values, 4) != bits)
            return false;
        if (sqlite3_column_type(values, 1) != SQLITE_NULL) {
            if (!test_root_dyadic_load_hex(values, 1, source_words + loaded, source_expected + loaded))
                return false;
            test_root_dyadic_t source = source_expected[loaded];
            sources[loaded] = numf_from_words(source.words, source.count, source.scale, source.negative, bits);
            if (!sources[loaded])
                return false;
        }
        ++loaded;
    }
    return status == SQLITE_DONE && loaded == count && sqlite3_reset(values) == SQLITE_OK && sources_match(count, bits);
}

static void sums(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && open_rows("SELECT c.id,c.bits,c.decline,e.significand,e.scale,e.negative,"
            "(SELECT COUNT(*) FROM finite_sum_value v WHERE v.case_id=c.id) FROM finite_sum_case c "
            "JOIN finite_work_expected e ON e.family=0 AND e.id=c.id AND e.bits=c.bits "
            "WHERE ?1=0 OR c.id=?1 ORDER BY c.id") &&
            sqlite3_bind_int(rows, 1, have_selection ? selected_identity : 0) == SQLITE_OK,
            "read-only retained exact-accumulation cases and independently rounded answers");
    unsigned checked = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t bits = (size_t)sqlite3_column_int64(rows, 1);
        bool decline = sqlite3_column_int(rows, 2) != 0;
        unsigned count = (unsigned)sqlite3_column_int(rows, 6);
        test_root_dyadic_t expected;
        TEST_ASSERT_TRUE(bits && !num2_set_default_prec_bits(bits) &&
                test_root_dyadic_load_hex(rows, 3, &answer_words, &expected) && load_sources(0, identity, bits, count),
                "complete original finite sources, nullable slots and independent final sum");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "sum host rounding direction");
            int admitted = numf_sum_work((const numf_t *const *)sources, count, bits, &pending_float);
            if (decline)
                TEST_ASSERT_TRUE(admitted == 0 && !pending_float, "wide exponent span declines without partial output");
            else {
                TEST_ASSERT_TRUE(admitted == 1 && pending_float, "complete exact accumulation result");
                number2_t result = num2_float_publish(pending_float);
                pending_float = NULL;
                TEST_ASSERT_TRUE(test_numeric_dyadic_matches(result, bits, expected),
                        "one final rounding preserves every signed cancellation bit");
                num2_destroy(&result);
            }
            TEST_ASSERT_TRUE(sources_match(count, bits) && fegetround() == modes[mode] &&
                    num2_get_default_prec_bits() == bits, "complete source words and caller policies unchanged");
        }
        ++checked;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && checked == (have_selection ? 1 : 8), "complete retained sum inventory");
}

static void product_sums(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && open_rows("SELECT c.id,c.bits,c.subtract_second,e.significand,e.scale,e.negative "
            "FROM finite_product_sum_case c JOIN finite_work_expected e ON e.family=1 AND e.id=c.id AND e.bits=c.bits "
            "WHERE ?1=0 OR c.id=?1 ORDER BY c.id") &&
            sqlite3_bind_int(rows, 1, have_selection ? selected_identity - 100 : 0) == SQLITE_OK,
            "read-only retained fused-product cases and independent final answers");
    unsigned checked = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t bits = (size_t)sqlite3_column_int64(rows, 1);
        bool subtract = sqlite3_column_int(rows, 2) != 0;
        test_root_dyadic_t expected;
        TEST_ASSERT_TRUE(bits && !num2_set_default_prec_bits(bits) &&
                test_root_dyadic_load_hex(rows, 3, &answer_words, &expected) && load_sources(1, identity, bits, 4),
                "all four original captured product operands and independent expected answer");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "product host rounding direction");
            pending_float = numf_product_sum(sources[0], sources[1], sources[2], sources[3], subtract, bits);
            TEST_ASSERT_TRUE(pending_float != NULL, "complete fused result");
            number2_t result = num2_float_publish(pending_float);
            pending_float = NULL;
            TEST_ASSERT_TRUE(test_numeric_dyadic_matches(result, bits, expected),
                    "complete exact products with one final rounding and unchanged signed zero");
            TEST_ASSERT_TRUE(sources_match(4, bits) && fegetround() == modes[mode] &&
                    num2_get_default_prec_bits() == bits, "original product sources and caller policies unchanged");
            num2_destroy(&result);
        }
        ++checked;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && checked == (have_selection ? 1 : 9), "complete fused-product inventory");
}

static void empty_sum(void)
{
    TEST_ASSERT_TRUE(numf_sum_work(NULL, 0, 128, &pending_float) == 1 && numf_top(pending_float) == INT64_MIN,
            "empty exact sum is zero");
    numf_free(pending_float);
    pending_float = NULL;
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained finite-work identity"); }

/* Preserve original sum/product selectors and the unconditional empty-input regression. */
int tests_main(void)
{
    const char *choice = getenv("NUMBER2_SUM_WORK_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    have_selection = choice != NULL;
    selected_identity = (unsigned)requested;
    TEST_SECTION("Native exact finite accumulation and fused products");
    if (choice && (!*choice || *end || requested > UINT_MAX)) {
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,sum,isolated");
        return TEST_EXIT_CODE();
    }
    if (!have_selection || (selected_identity >= 1 && selected_identity <= 8))
        TEST_RUN_IN_GROUP(sums, tests, "number2,sum,exact");
    TEST_RUN_IN_GROUP(empty_sum, tests, "number2,sum,empty");
    if (!have_selection || (selected_identity >= 101 && selected_identity <= 109))
        TEST_RUN_IN_GROUP(product_sums, tests, "number2,sum,fused");
    return TEST_EXIT_CODE();
}
