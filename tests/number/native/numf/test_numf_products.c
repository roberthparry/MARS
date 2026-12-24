/**
 * @file test_numf_products.c
 * @brief Native single-rounding, source-preservation and escaped-lifetime checks for fused products.
 *
 * Original rational and decimal operands are independently captured before binary scaling. Complete
 * stored results cover product sums, differences, cancellation and tiny Cartesian coordinates.
 * Each fixture runs in all four host rounding modes through ordinary and escaped workspace paths.
 * Native MARS tests read their persisted expectations without numerical reference dependencies.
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
#include "root_capture_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

typedef struct {
    const numf_t *sources[4];
    size_t precision;
    bool subtract;
} product_request_t;

static sqlite3 *database;
static sqlite3_stmt *rows, *source_rows, *answer_rows;
static numf_t *sources[4], *owned_source, *answer, *escaped, *cartesian[2];
static uint64_t *source_words[4], *answer_words[3];
static test_root_dyadic_t expected_sources[4], expected_answers[3];
static size_t saved_precision;
static unsigned selected_identity, selected_mode;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};

static void release_work(void)
{
    numf_clear(sources, 4);
    numf_free(owned_source);
    owned_source = NULL;
    numf_free(answer);
    answer = NULL;
    numf_free(escaped);
    escaped = NULL;
    numf_clear(cartesian, 2);
}

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1 && !fesetround(modes[selected_mode]),
            __FILE__, __LINE__, "original caller policy and selected host rounding mode");
}

static bool teardown_case(void)
{
    release_work();
    for (unsigned i = 0; i < 4; ++i) {
        free(source_words[i]);
        source_words[i] = NULL;
    }
    for (unsigned i = 0; i < 3; ++i) {
        free(answer_words[i]);
        answer_words[i] = NULL;
    }
    int finalized_sources = sqlite3_finalize(source_rows), finalized_answers = sqlite3_finalize(answer_rows);
    int finalized_rows = sqlite3_finalize(rows);
    source_rows = answer_rows = rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized_sources == SQLITE_OK && finalized_answers == SQLITE_OK &&
            finalized_rows == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release fused-product observations and restore caller policy");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool matches(const numf_t *value, size_t precision, test_root_dyadic_t expected)
{
    numf_view_t view;
    return value && numf_precision(value) == precision && numf_borrow(value, &view) &&
        view.precision == precision && test_root_dyadic_equal(
            (test_root_dyadic_t){view.words, view.count, view.scale, view.negative}, expected);
}

static void load_expected(unsigned identity, size_t input_bits, size_t bits)
{
    TEST_ASSERT_TRUE(sqlite3_reset(source_rows) == SQLITE_OK &&
            sqlite3_bind_int64(source_rows, 1, identity) == SQLITE_OK &&
            sqlite3_reset(answer_rows) == SQLITE_OK && sqlite3_bind_int64(answer_rows, 1, identity) == SQLITE_OK,
            "select independently captured original operands and final answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(source_rows)) == SQLITE_ROW) {
        TEST_ASSERT_TRUE(count < 4 && sqlite3_column_int(source_rows, 0) == (int)count &&
                sqlite3_column_int64(source_rows, 1) == (sqlite3_int64)input_bits &&
                test_root_dyadic_load_hex(source_rows, 2, source_words + count, expected_sources + count),
                "complete original operand identity, precision and signed source bits");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 4, "all original finite operands retained");
    count = 0;
    while ((status = sqlite3_step(answer_rows)) == SQLITE_ROW) {
        TEST_ASSERT_TRUE(count < 3 && sqlite3_column_int(answer_rows, 0) == (int)(count + 2) &&
                sqlite3_column_int64(answer_rows, 1) == (sqlite3_int64)bits &&
                test_root_dyadic_load_hex(answer_rows, 2, answer_words + count, expected_answers + count),
                "complete singly rounded product or Cartesian answer");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (identity == 15 || identity == 16 ? 3u : 1u),
            "complete original product and optional Cartesian answer inventory");
}

static void *temporary(void *context)
{
    const product_request_t *request = context;
    numf_t *result = numf_product_sum(request->sources[0], request->sources[1], request->sources[2], request->sources[3],
            request->subtract, request->precision);
    if (result && !numf_escape(&result)) {
        numf_free(result);
        result = NULL;
    }
    return result;
}

static void fixture(void)
{
    release_work();
    NUM2_SCOPE(scope);
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    size_t input_bits = (size_t)sqlite3_column_int64(rows, 1), bits = (size_t)sqlite3_column_int64(rows, 2);
    TEST_ASSERT_TRUE(scope && identity && input_bits && bits && !num2_set_default_prec_bits(input_bits),
            "original source budget and ordinary lifetime scope");
    load_expected(identity, input_bits, bits);
    for (unsigned i = 0; i < 4; ++i) {
        number2_t original = num2_create_from_string((const char *)sqlite3_column_text(rows, 3 + i));
        numr_t real = num2_real_borrow(original);
        const numf_t *part = numr_float_operand(&real, input_bits, &owned_source);
        sources[i] = part ? numf_scaled(part, sqlite3_column_int64(rows, 7 + i), false, input_bits) : NULL;
        numf_free(owned_source);
        owned_source = NULL;
        TEST_ASSERT_TRUE(matches(sources[i], input_bits, expected_sources[i]),
                "every independently captured original operand bit, scale and sign");
    }
    bool subtract = sqlite3_column_int(rows, 11) != 0;
    answer = numf_product_sum(sources[0], sources[1], sources[2], sources[3], subtract, bits);
    TEST_ASSERT_TRUE(matches(answer, bits, expected_answers[0]), "one independent final rounding and zero sign");
    product_request_t request = {.sources = {sources[0], sources[1], sources[2], sources[3]},
                                 .precision = bits, .subtract = subtract};
    escaped = numf_workspace_run(temporary, &request);
    TEST_ASSERT_TRUE(matches(escaped, bits, expected_answers[0]), "same complete answer after ordinary region escape");
    TEST_ASSERT_TRUE(numf_precision(answer) == bits && numf_precision(escaped) == bits, "requested result budgets");
    if (identity == 15 || identity == 16) {
        const numf_t *left[] = {sources[0], sources[1]}, *right[] = {sources[2], sources[3]};
        TEST_ASSERT_TRUE(numc_product_work_parts(left, right, bits, cartesian), "widely separated Cartesian product");
        TEST_ASSERT_TRUE(matches(cartesian[0], bits, expected_answers[1]), "independently rounded real coordinate");
        TEST_ASSERT_TRUE(matches(cartesian[1], bits, expected_answers[2]), "tiny imaginary coordinate survives");
    }
    for (unsigned i = 0; i < 4; ++i)
        TEST_ASSERT_TRUE(matches(sources[i], input_bits, expected_sources[i]), "every original operand remains unchanged");
    errno = 0;
    TEST_ASSERT_TRUE(!numf_product_sum(NULL, answer, answer, answer, false, bits) && errno == EINVAL,
            "invalid source failure");
    TEST_ASSERT_TRUE(!numf_product_sum(answer, answer, answer, answer, false, 0) && errno == EINVAL,
            "invalid budget failure");
    TEST_ASSERT_TRUE(fegetround() == modes[selected_mode] && num2_get_default_prec_bits() == input_bits,
            "complete selected host mode and precision default survive");
    release_work();
}

static void run_rows(void)
{
    const char *path = getenv("NUMBER2_NUMF_PRODUCT_DATABASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM numf_product_case WHERE ?1=0 OR id=?1 ORDER BY id",
                    -1, &rows, NULL) == SQLITE_OK && sqlite3_bind_int64(rows, 1, selected_identity) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT position,bits,significand,scale,negative "
                    "FROM finite_work_source_expected WHERE family=2 AND id=?1 ORDER BY position",
                    -1, &source_rows, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT family,bits,significand,scale,negative "
                    "FROM finite_work_expected WHERE family BETWEEN 2 AND 4 AND id=?1 ORDER BY family",
                    -1, &answer_rows, NULL) == SQLITE_OK, "read-only complete fused-product fixture selection");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture();
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (selected_identity ? 1u : 16u),
            "complete original fused-product fixture inventory");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained fused-product identity"); }

/* Report all original operands sequentially in each of the four host rounding modes. */
int tests_main(void)
{
    const char *choice = getenv("NUMBER2_NUMF_PRODUCT_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    static const char *names[] = {"nearest", "upward", "downward", "towards_zero"};
    TEST_SECTION("Native singly rounded finite products and workspace escape");
    if (choice && (!*choice || *end || requested > UINT_MAX))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,fused,isolated");
    else {
        selected_identity = (unsigned)requested;
        for (selected_mode = 0; selected_mode < sizeof(modes) / sizeof(*modes); ++selected_mode)
            test_run_in_group(__FILE__, __LINE__, names[selected_mode], "tests", "number2,fused,products", run_rows);
    }
    return TEST_EXIT_CODE();
}
