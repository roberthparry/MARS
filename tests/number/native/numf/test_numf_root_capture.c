/**
 * @file test_numf_root_capture.c
 * @brief Analytic root-midpoint and one-bit arithmetic checks without external numerical libraries.
 *
 * Persistent exact-square and squared-midpoint parameters construct every source word independently
 * through native powers-of-two identities. Analytic neighbours check complete returned significands,
 * precision, source lifetime and all four host rounding modes. Native arithmetic fixtures all equal
 * signed three halves times a power of two, whose one-bit nearest-even answer is known exactly.
 * Analytic Pythagorean norms additionally check reused views, signs and exponent-safe scaling.
 * MARS's shared test harness reports the preserved fixture families and restores caller state.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static test_root_capture_fixture_t fixture;
static numf_t *source, *left, *right;
static number2_t answer;
static int saved_mode;
static size_t saved_precision, inspected, arithmetic;

static void release_values(void)
{
    num2_destroy(&answer);
    numf_free(source);
    numf_free(left);
    numf_free(right);
    source = left = right = NULL;
    test_root_capture_clear(&fixture);
}

static bool setup_capture_case(void)
{
    saved_mode = fegetround();
    saved_precision = num2_get_default_prec_bits();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "capture caller rounding direction");
}

static bool teardown_capture_case(void)
{
    release_values();
    int row_status = sqlite3_finalize(rows);
    rows = NULL;
    int database_status = sqlite3_close(database);
    database = NULL;
    bool mode_restored = !fesetround(saved_mode);
    bool precision_restored = !num2_set_default_prec_bits(saved_precision);
    return test_assert_true(mode_restored && precision_restored && row_status == SQLITE_OK &&
            database_status == SQLITE_OK, __FILE__, __LINE__, "release fixtures and restore caller policies");
}

TEST_FIXTURE_SETUP(setup_capture_case);
TEST_FIXTURE_TEARDOWN(teardown_capture_case);

static bool matches(number2_t value, size_t precision, test_root_dyadic_t expected)
{
    if (!num2_is_valid(value) || num2_get_prec_bits(value) != precision)
        return false;
    numr_t real = num2_real_borrow(value);
    numf_view_t view;
    if (!numr_borrow_float(&real, &view) || view.precision != precision)
        return false;
    test_root_dyadic_t actual = {view.words, view.count, view.scale, view.negative};
    return test_root_dyadic_equal(actual, expected);
}

static void check_root(sqlite3_stmt *row)
{
    TEST_ASSERT_TRUE(test_root_capture_load(row, &fixture), "independent persisted root dimensions and words");
    source = numf_from_words(fixture.source_words, fixture.source_count, fixture.source_scale,
                             false, fixture.source_bits);
    TEST_ASSERT_TRUE(source != NULL, "unrounded exact original source");
    test_root_dyadic_t expected = {fixture.expected_words, fixture.expected_count, fixture.expected_scale, false};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < 4; ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "hardware direction");
        answer = num2_float_publish(numf_sqrt(source, fixture.precision));
        TEST_ASSERT_TRUE(num2_is_valid(answer) && num2_get_prec_bits(answer) == fixture.precision,
                "owning selected precision");
        TEST_ASSERT_TRUE(matches(answer, fixture.precision, expected),
                "complete nearest-even result, including leading carry");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num2_get_default_prec_bits() == saved_precision,
                "hardware direction and calling precision preserved");
        num2_destroy(&answer);
    }
    TEST_ASSERT_TRUE(!fesetround(saved_mode), "restore hardware direction");
    answer = num2_float_publish(numf_clone(source));
    test_root_dyadic_t input = {fixture.source_words, fixture.source_count, fixture.source_scale, false};
    TEST_ASSERT_TRUE(matches(answer, fixture.source_bits, input), "original source retained exactly");
    release_values();
    ++inspected;
}

static void check_native_halfway(sqlite3_stmt *row)
{
    static const struct {
        uint64_t left, right;
        int left_scale, right_scale;
    } inputs[4] = {
        [NUMF_ADD]      = {1, 1,  0, -1},
        [NUMF_SUBTRACT] = {2, 1,  0, -1},
        [NUMF_MULTIPLY] = {3, 1, -1,  0},
        [NUMF_DIVIDE]   = {3, 1,  0,  1},
    };
    int scale = sqlite3_column_int(row, 1);
    bool negative = sqlite3_column_int(row, 2) != 0;
    unsigned operation = (unsigned)sqlite3_column_int(row, 3);
    TEST_ASSERT_TRUE(operation < NUMF_OPERATION_COUNT && scale >= -1000 && scale <= 1000,
            "native halfway dimensions");
    int left_scale = scale + inputs[operation].left_scale;
    int right_scale = inputs[operation].right_scale + (operation < NUMF_MULTIPLY ? scale : 0);
    bool right_negative = negative && operation < NUMF_MULTIPLY;
    left = numf_from_words(&inputs[operation].left, 1, left_scale, negative, 64);
    right = numf_from_words(&inputs[operation].right, 1, right_scale, right_negative, 64);
    TEST_ASSERT_TRUE(left && right, "exact native halfway operands");
    const uint64_t one = 1;
    test_root_dyadic_t expected = {&one, 1, (int64_t)scale + 1, negative};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < 4; ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "native halfway hardware mode");
        answer = num2_float_publish(numf_binary(left, right, (numf_operation_t)operation, 1));
        TEST_ASSERT_TRUE(matches(answer, 1, expected),
                "shared native arithmetic uses the implicit leading bit for exact one-bit ties");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num2_get_default_prec_bits() == saved_precision,
                "native arithmetic preserves the hardware direction and precision default");
        num2_destroy(&answer);
    }
    TEST_ASSERT_TRUE(!fesetround(saved_mode), "restore native arithmetic hardware direction");
    release_values();
    ++arithmetic;
}

static void root_capture_cases(void)
{
    const char *selection = getenv("NUMBER2_ROOT_CAPTURE_CASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,kind,position,extra,delta,scale "
                "FROM numf_root_capture_case WHERE ?1=0 OR id=?1 ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rows, 1, selection ? atoi(selection) : 0) == SQLITE_OK,
            "persistent root capture catalogue");
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        check_root(rows);
        if (TEST_EXIT_CODE()) {
            fprintf(stderr, "Root capture id=%u\n", (unsigned)sqlite3_column_int(rows, 0));
            return;
        }
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && inspected, "complete selected catalogue");
}

static void native_halfway_cases(void)
{
    TEST_ASSERT_TRUE(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,scale,negative,operation FROM native_round_halfway_case "
                "ORDER BY id", -1, &rows, NULL) == SQLITE_OK, "persistent arithmetic catalogue");
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        check_native_halfway(rows);
        if (TEST_EXIT_CODE()) {
            fprintf(stderr, "Native halfway id=%u\n", (unsigned)sqlite3_column_int(rows, 0));
            return;
        }
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && arithmetic, "complete native arithmetic catalogue");
}

static void dyadic_view_cases(void)
{
    const uint64_t sparse[] = {0, 3, 0}, three = 3, six = 6, four = 4, zero = 0;
    test_root_dyadic_t padded = {sparse, 3, -64, false}, simple = {&three, 1, 0, false};
    TEST_ASSERT_TRUE(test_root_dyadic_equal(padded, simple), "ignore word padding without losing an absolute bit");
    test_root_dyadic_t shifted = {&six, 1, -1, false};
    TEST_ASSERT_TRUE(test_root_dyadic_equal(simple, shifted), "equivalent binary normalisation");
    test_root_dyadic_t changed = {&four, 1, 0, false};
    TEST_ASSERT_TRUE(!test_root_dyadic_equal(simple, changed), "reject a changed significand");
    shifted.negative = true;
    TEST_ASSERT_TRUE(!test_root_dyadic_equal(simple, shifted), "retain non-zero signs");
    test_root_dyadic_t empty = {0}, signed_zero = {&zero, 1, 100, false};
    TEST_ASSERT_TRUE(test_root_dyadic_equal(empty, signed_zero), "zero scale and padding do not create magnitude");
    signed_zero.negative = true;
    TEST_ASSERT_TRUE(!test_root_dyadic_equal(empty, signed_zero), "retain zero signs");
    shifted = (test_root_dyadic_t){&six, 1, INT64_MAX, false};
    changed = (test_root_dyadic_t){&three, 1, INT64_MIN, false};
    TEST_ASSERT_TRUE(!test_root_dyadic_equal(shifted, changed), "binary-scale adjustment cannot wrap");
    changed = (test_root_dyadic_t){NULL, 1, 0, false};
    TEST_ASSERT_TRUE(!test_root_dyadic_equal(changed, empty), "reject a missing non-empty word array");
}

/* Pythagorean identities test view reuse independently, including exponent ranges where squaring
 * the original scale overflows. Signs, empty coordinates and output precision must remain independent. */
static void norm_view_cases(void)
{
    const size_t budgets[] = {1, 2, 3, 24, 53, 64, 106, 256, 1024, 65536};
    const int64_t scales[] = {-1074, -37, 0, 43, 1000, INT64_MIN / 2 - 32, INT64_MAX / 2 + 32};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    const uint64_t one = 1, three = 3;
    for (size_t budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
        size_t precision = budgets[budget];
        for (size_t scale = 0; scale < sizeof(scales) / sizeof(*scales); ++scale) {
            for (size_t count = 1; count <= 4; ++count) {
                numf_view_t values[4] = {0};
                for (size_t i = 0; i < count; ++i)
                    values[i] = (numf_view_t){.words = &one, .count = 1, .scale = scales[scale], .precision = 64};
                uint64_t exact;
                if (count <= 2) {
                    values[0].words = &three;
                    if (count == 2)
                        values[1].scale += 2;
                    exact = count == 1 ? 3 : 5;
                } else {
                    values[1].scale += 1;
                    values[2].scale += 1;
                    if (count == 4)
                        values[3].scale += 2;
                    exact = count == 3 ? 3 : 5;
                }
                uint64_t rounded = exact == 3 ? (precision == 1 ? 4 : 3) : (precision <= 2 ? 4 : 5);
                test_root_dyadic_t expected = {&rounded, 1, scales[scale], false};
                for (unsigned signs = 0; signs < (1u << count); ++signs) {
                    for (size_t i = 0; i < count; ++i)
                        values[i].negative = (signs & (1u << i)) != 0;
                    for (unsigned mode = 0; mode < 4; ++mode) {
                        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "view norm host direction");
                        answer = num2_float_publish(numf_norm_views(values, count, precision));
                        TEST_ASSERT_TRUE(matches(answer, precision, expected),
                                "analytic Pythagorean norm, complete bits and exponent-safe scaling");
                        TEST_ASSERT_TRUE(fegetround() == modes[mode] &&
                                num2_get_default_prec_bits() == saved_precision, "view norm preserves caller policy");
                        num2_destroy(&answer);
                    }
                }
            }
        }
    }
    numf_view_t zeros[4] = {{0}};
    zeros[1].negative = zeros[3].negative = true;
    answer = num2_float_publish(numf_norm_views(zeros, 4, 106));
    TEST_ASSERT_TRUE(matches(answer, 106, (test_root_dyadic_t){0}), "zero norm has a positive zero sign");
    num2_destroy(&answer);
    left = numf_from_words(&one, 1, 0, false, 64);
    TEST_ASSERT_TRUE(left != NULL, "live destination for bounded norm decline");
    numf_view_t small = {.words = &one, .count = 1, .precision = 64};
    numf_view_t distant = small;
    distant.scale = 1000;
    numf_t *unchanged = left;
    TEST_ASSERT_TRUE(numf_hypot_bounded_views(&small, &distant, 64, &unchanged) == 0 && unchanged == left,
            "unsupported exponent separation leaves the destination unchanged");
    errno = 0;
    TEST_ASSERT_TRUE(numf_hypot_bounded_views(NULL, &small, 64, &unchanged) == -1 &&
            errno == EINVAL && unchanged == left, "invalid view leaves the existing destination intact");
    release_values();
}

/* Read stable database cases through MARS's ordinary sequential harness. */
int tests_main(void)
{
    TEST_SECTION("Analytic root capture and native arithmetic");
    TEST_RUN_IN_GROUP(dyadic_view_cases, tests, "number2,roots,fixtures");
    TEST_RUN_IN_GROUP(norm_view_cases, tests, "number2,roots,norms,views");
    TEST_RUN_IN_GROUP(root_capture_cases, tests, "number2,roots,rounding,database");
    if (!getenv("NUMBER2_ROOT_CAPTURE_CASE") && !TEST_EXIT_CODE())
        TEST_RUN_IN_GROUP(native_halfway_cases, tests, "number2,arithmetic,rounding,database");
    printf("Root capture fixtures: %zu roots, %zu arithmetic cases\n", inspected, arithmetic);
    return TEST_EXIT_CODE();
}
