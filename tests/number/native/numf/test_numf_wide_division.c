/**
 * @file test_numf_wide_division.c
 * @brief Native exact midpoint and source-preservation checks for wide finite division.
 *
 * Persisted dimensions drive the original deterministic divisor stream. Independent test-owned
 * unsigned arithmetic expands every exact numerator and analytic nearest-even quotient without
 * a runtime oracle. Sparse/dense quotients, parity, midpoint neighbours, signs and all host modes
 * retain their original coverage. The optional reference utility verifies the same construction
 * separately against GMP; ordinary tests use only the shared MARS harness.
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
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"
#include "division_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static test_division_fixture_t fixture;
static numf_t *pending_result;
static uint64_t denominator[2048], denominator_before[2048], *source_before;
static uint64_t state;
static unsigned selected_identity, current_identity;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};

static uint64_t next_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static bool setup_case(void)
{
    saved_mode = fegetround();
    state = UINT64_C(0xa1bf03de8732594c);
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    numf_free(pending_result);
    pending_result = NULL;
    test_division_fixture_clear(&fixture);
    free(source_before);
    source_before = NULL;
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && !fesetround(saved_mode),
            __FILE__, __LINE__, "release division observations and restore the caller host mode");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void check(size_t precision, size_t words)
{
    TEST_ASSERT_TRUE(words && words <= sizeof(denominator) / sizeof(*denominator), "original divisor dimensions");
    for (size_t i = 0; i < words; ++i)
        denominator[i] = next_word();
    denominator[0] |= 1;
    denominator[words - 1] |= UINT64_C(1) << 63;
    memcpy(denominator_before, denominator, words * sizeof(*denominator));
    numf_view_t b = {.words = denominator, .count = words, .scale = 1, .precision = words * 64};
    for (unsigned dense = 0; dense < 2; ++dense)
        for (unsigned odd = 0; odd < 2; ++odd)
            for (int offset = -1; offset <= 1; ++offset) {
                TEST_ASSERT_TRUE(test_division_fixture_make(denominator, words, precision, dense, odd, offset, &fixture),
                        "independently expanded exact numerator and analytic nearest-even answer");
                source_before = malloc(fixture.source_count * sizeof(*source_before));
                TEST_ASSERT_TRUE(source_before != NULL, "complete original numerator snapshot");
                memcpy(source_before, fixture.source_words, fixture.source_count * sizeof(*source_before));
                for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode)
                    for (unsigned negative = 0; negative < 2; ++negative) {
                        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
                        numf_view_t a = {.words = fixture.source_words, .count = fixture.source_count,
                            .scale = fixture.source_scale, .precision = fixture.source_bits, .negative = negative != 0};
                        numf_view_t view;
                        pending_result = numf_binary_views(&a, &b, NUMF_DIVIDE, precision);
                        TEST_ASSERT_TRUE(pending_result && numf_borrow(pending_result, &view), "owning finite quotient");
                        TEST_ASSERT_TRUE(view.precision == precision && view.negative == (negative != 0) &&
                                view.scale >= 0 && (uint64_t)view.scale <= precision,
                                "physical precision, sign and integer scale");
                        bool matched = test_root_dyadic_equal(
                                (test_root_dyadic_t){view.words, view.count, view.scale, view.negative},
                                (test_root_dyadic_t){fixture.expected_words, fixture.expected_count, 0, negative != 0});
                        if (!matched)
                            fprintf(stderr, "Wide division case=%u bits=%zu words=%zu "
                                    "dense=%u odd=%u offset=%d mode=%u sign=%u\n",
                                    current_identity, precision, words, dense, odd, offset, mode, negative);
                        TEST_ASSERT_TRUE(matched && fegetround() == modes[mode],
                                "complete analytic nearest-even midpoint neighbour and unchanged host mode");
                        numf_free(pending_result);
                        pending_result = NULL;
                        TEST_ASSERT_TRUE(!memcmp(source_before, fixture.source_words,
                                fixture.source_count * sizeof(*source_before)), "every original numerator bit preserved");
                        TEST_ASSERT_TRUE(!memcmp(denominator_before, denominator, words * sizeof(*denominator)),
                                "every original divisor bit preserved");
                    }
                free(source_before);
                source_before = NULL;
                test_division_fixture_clear(&fixture);
            }
}

static void wide_division(void)
{
    const char *path = getenv("NUMBER2_WIDE_DIV_DATABASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT w.id*100+p.id,p.bits,w.words FROM wide_division_words w "
                    "CROSS JOIN wide_division_precision p WHERE ?1=0 OR w.id*100+p.id=?1 ORDER BY 1",
                    -1, &rows, NULL) == SQLITE_OK && sqlite3_bind_int64(rows, 1, selected_identity) == SQLITE_OK,
                    "read-only original width and precision selection");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        current_identity = (unsigned)sqlite3_column_int(rows, 0);
        check((size_t)sqlite3_column_int64(rows, 1), (size_t)sqlite3_column_int64(rows, 2));
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count && (!selected_identity || count == 1),
            "complete selected division dimensions");
}

static void fixture_validation(void)
{
    uint64_t odd = 3, even = 2;
    fixture.source_bits = 73;
    errno = 0;
    TEST_ASSERT_TRUE(!test_division_fixture_make(NULL, 1, 64, false, false, 0, &fixture) && errno == EINVAL &&
            fixture.source_bits == 73, "invalid divisor preserves the destination");
    TEST_ASSERT_TRUE(!test_division_fixture_make(&even, 1, 64, false, false, 0, &fixture) && errno == EINVAL &&
            fixture.source_bits == 73, "even divisor is rejected without modifying the destination");
    TEST_ASSERT_TRUE(!test_division_fixture_make(&odd, 0, 64, false, false, 0, &fixture) &&
            !test_division_fixture_make(&odd, 1, 1, false, false, 0, &fixture) &&
            !test_division_fixture_make(&odd, 1, 64, false, false, 2, &fixture) &&
            !test_division_fixture_make(&odd, 1, 64, false, false, 0, NULL) && fixture.source_bits == 73,
            "invalid dimensions, displacement and destination retain transactional failure");
    test_division_fixture_clear(&fixture);
    TEST_ASSERT_TRUE(test_division_fixture_make(&odd, 1, 64, false, false, 0, &fixture), "live ordinary fixture");
    uint64_t *source = fixture.source_words, *expected = fixture.expected_words;
    errno = 0;
    TEST_ASSERT_TRUE(!test_division_fixture_make(&odd, 1, 64, false, false, 0, &fixture) && errno == EINVAL &&
            fixture.source_words == source && fixture.expected_words == expected,
            "a live fixture cannot be silently overwritten");
    test_division_fixture_clear(&fixture);
    test_division_fixture_clear(&fixture);
    TEST_ASSERT_TRUE(!fixture.source_words && !fixture.expected_words && !fixture.source_bits,
            "repeated fixture release clears owned views");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained wide-division dimension identity"); }

/* Keep the original stateful divisor stream together and retain its isolated-case stream selection. */
int tests_main(void)
{
    const char *choice = getenv("NUMBER2_WIDE_DIV_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    TEST_SECTION("Native exact wide-division midpoint neighbours");
    if (choice && (!*choice || *end || requested > UINT_MAX))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,divide,isolated");
    else {
        selected_identity = (unsigned)requested;
        TEST_RUN_IN_GROUP(wide_division, tests, "number2,divide,midpoint");
        if (!selected_identity)
            TEST_RUN_IN_GROUP(fixture_validation, tests, "number2,divide,fixture");
    }
    return TEST_EXIT_CODE();
}
