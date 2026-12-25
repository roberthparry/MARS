/**
 * @file test_lambert_sum.c
 * @brief Native exact Lambert-kernel checks against complete persisted rational coordinates.
 *
 * All 49 original SQL cases retain their identities, literal sources, expected rational values and
 * isolated-case selector. An optional GMP utility independently canonicalises the original expected
 * literals into stored hexadecimal numerator/denominator magnitudes. Ordinary checks compare every
 * native word without a numerical oracle. Every original host mode, unrelated precision budget,
 * source-preservation, result-clone and pole assertion remains in MARS's sequential test harness.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#define MARS_NUMBER_LAMBERT_SUM_INTERNAL_ACCESS
#include "number_lambert_sum_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows, *answers;
static uint64_t *expected_words[2];
static size_t saved_precision;
static int saved_mode;
static unsigned selected;

static bool setup_case(void)
{
    saved_precision = num_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original exact Lambert host context");
}

static bool teardown_case(void)
{
    for (unsigned i = 0; i < 2; ++i) {
        free(expected_words[i]);
        expected_words[i] = NULL;
    }
    int finished_rows = sqlite3_finalize(rows), finished_answers = sqlite3_finalize(answers);
    rows = answers = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    int precision_restored = num_set_default_prec_bits(saved_precision), mode_restored = fesetround(saved_mode);
    return test_assert_true(finished_rows == SQLITE_OK && finished_answers == SQLITE_OK && closed == SQLITE_OK &&
            !precision_restored && !mode_restored, __FILE__, __LINE__, "release Lambert fixtures and restore context");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool coordinate(number_t value, unsigned component)
{
    if (!num_is_valid(value) || !num_is_exact(value) || num_get_prec_bits(value) ||
            sqlite3_reset(answers) != SQLITE_OK || sqlite3_bind_int(answers, 1, (int)selected) != SQLITE_OK ||
            sqlite3_bind_int(answers, 2, (int)component) != SQLITE_OK || sqlite3_step(answers) != SQLITE_ROW)
        return false;
    test_root_dyadic_t expected_n, expected_d;
    number_t numerator = {0}, denominator = {0};
    number_integer_view_t n, d;
    bool ok = test_root_dyadic_load_hex(answers, 0, &expected_words[0], &expected_n) &&
            test_root_dyadic_load_hex(answers, 3, &expected_words[1], &expected_d) &&
            number_real_fraction_parts(value, &numerator, &denominator) &&
            num_integer_borrow(&numerator, &n) && num_integer_borrow(&denominator, &d);
    if (ok) {
        test_root_dyadic_t actual_n = {n.words, n.count, 0, n.negative};
        test_root_dyadic_t actual_d = {d.words, d.count, 0, d.negative};
        ok = test_root_dyadic_equal(actual_n, expected_n) && test_root_dyadic_equal(actual_d, expected_d) &&
                !d.negative && d.count && sqlite3_step(answers) == SQLITE_DONE;
    }
    num_destroy(&numerator);
    num_destroy(&denominator);
    if (!ok)
        fprintf(stderr, "Exact Lambert coordinate mismatch: case=%u component=%u\n", selected, component);
    return ok;
}

static void exact_kernel_cases(void)
{
    const char *filter = getenv("NUMBER_LAMBERT_EXACT_CASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "original read-only Lambert catalogue");
    const char *query = filter ? "SELECT * FROM lambert_exact_case WHERE id=?1" :
                                 "SELECT * FROM lambert_exact_case ORDER BY id";
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT numerator,0,negative,denominator,0,0 FROM lambert_exact_expected "
                    "WHERE id=?1 AND component=?2", -1, &answers, NULL) == SQLITE_OK,
            "original cases and independently canonicalised complete answers");
    if (filter)
        TEST_ASSERT_TRUE(sqlite3_bind_int64(rows, 1, (sqlite3_int64)strtoull(filter, NULL, 10)) == SQLITE_OK,
                "original isolated fixture identity");
    unsigned inspected = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        NUM_SCOPE(scope);
        TEST_ASSERT_TRUE(scope != NULL, "ordinary original fixture ownership scope");
        selected = (unsigned)sqlite3_column_int(rows, 0);
        unsigned operation = (unsigned)sqlite3_column_int(rows, 1);
        const char *real = (const char *)sqlite3_column_text(rows, 2);
        const char *imaginary = (const char *)sqlite3_column_text(rows, 3);
        unsigned degree = (unsigned)sqlite3_column_int(rows, 4);
        size_t count = (size_t)sqlite3_column_int64(rows, 5);
        bool valid = sqlite3_column_int(rows, 8);
        number_t r = num_create_from_string(real), i = imaginary ? num_create_from_string(imaginary) : NUM_ZERO;
        number_t source = imaginary ? num_create_from_parts(r, i) : num_clone(r), held = num_clone(source);
        TEST_ASSERT_TRUE(num_is_valid(source) && num_is_exact(source) && num_is_valid(held),
                "independent exact source owners");
        static const size_t budgets[] = {53, 128, 512};
        static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        int original_mode = fegetround();
        for (unsigned budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
            TEST_ASSERT_TRUE(!num_set_default_prec_bits(budgets[budget]), "unrelated floating budget");
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                TEST_ASSERT_TRUE(!fesetround(modes[mode]), "original host rounding direction");
                errno = 0;
                number_t answer = operation ? num_lambert_polylog_exact(source, degree) :
                                               num_lambert_moment_exact(source, degree, count);
                TEST_ASSERT_TRUE(num_is_valid(answer) == valid, "exact result or rejected pole");
                if (valid) {
                    number_t copy = num_clone(answer);
                    TEST_ASSERT_TRUE(num_is_valid(copy), "independent result clone");
                    num_destroy(&answer);
                    number_t re = num_real_part(copy), im = num_imag_part(copy);
                    num_destroy(&copy);
                    TEST_ASSERT_TRUE(coordinate(re, 0) && coordinate(im, 1),
                            "complete exact coordinates retain their original independently reduced values");
                    num_destroy(&re);
                    num_destroy(&im);
                } else {
                    TEST_ASSERT_TRUE(errno == EDOM, "exact generating-function pole reports a domain error");
                }
                num_destroy(&answer);
                TEST_ASSERT_TRUE(num_eq(source, held) && num_is_exact(source), "original exact source is unchanged");
                TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == budgets[budget],
                        "evaluation preserves host mode and precision default");
            }
        }
        TEST_ASSERT_TRUE(!fesetround(original_mode), "restore original host rounding direction");
        ++inspected;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && inspected == (filter ? 1u : 49u),
            "all original selected fixture identities survive");
}

/* Report the original complete exact Lambert fixture sequence through MARS's own harness. */
int tests_main(void)
{
    TEST_SECTION("Exact Lambert kernels");
    TEST_RUN_IN_GROUP(exact_kernel_cases, tests, "number,lambert,exact");
    return TEST_EXIT_CODE();
}
