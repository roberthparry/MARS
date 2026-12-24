/**
 * @file test_bessel.c
 * @brief Native MARS regressions for every retained cylinder fixture and mixed-precision policy.
 *
 * Persistent independently widened answers replace runtime numerical oracles. Original identities,
 * undefined limits, Cartesian containers, source immutability and both stored/default precision
 * directions remain checked. Complete dyadic answers and all four host modes use only native word
 * inspection, while read-only indexed fixture selection supports isolated investigations.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#include "test_harness.h"
#include "bessel_fixture.h"
#include "root_capture_fixture.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words[2];
static size_t saved_precision;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
static number2_t (*const functions[])(number2_t, number2_t) = {
    [0] = num2_bessel_J,
    [1] = num2_bessel_I,
    [2] = num2_struve_H,
    [3] = num2_struve_L,
    [4] = num2_bessel_Y,
    [5] = num2_bessel_K,
};

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    for (size_t i = 0; i < 2; ++i) {
        free(expected_words[i]);
        expected_words[i] = NULL;
    }
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release catalogue cursor and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool matches(number2_t value, size_t precision, test_root_dyadic_t expected)
{
    if (!num2_is_valid(value))
        return false;
    if (expected.count == 1 && !expected.words[0])
        return num2_is_zero(value);
    if (num2_is_exact(value)) {
        number2_integer_view_t integer;
        if (!num2_integer_borrow(&value, &integer))
            return false;
        test_root_dyadic_t actual = {integer.words, integer.count, 0, integer.negative};
        return test_root_dyadic_equal(actual, expected);
    }
    return test_numeric_dyadic_matches(value, precision, expected);
}

static void check_case(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary cylinder fixture lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int64(rows, 0);
    size_t precision = (size_t)sqlite3_column_int64(rows, 1);
    test_root_dyadic_t expected[2];
    TEST_ASSERT_TRUE(test_root_dyadic_load_hex(rows, 2, expected_words, expected) &&
            test_root_dyadic_load_hex(rows, 5, expected_words + 1, expected + 1),
            "complete independent cylinder answer coordinates");
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "original cylinder host mode");
        bessel_fixture_t fixture = {0};
        TEST_ASSERT_TRUE(test_bessel_fixture_load(identity, &fixture) && fixture.precision == precision,
                "unchanged indexed original cylinder fixture");
        number2_t before_order = num2_clone(fixture.order), before_argument = num2_clone(fixture.argument);
        errno = 0;
        number2_t result = functions[fixture.family](fixture.order, fixture.argument);
        int error = errno;
        if (fixture.domain_error) {
            TEST_ASSERT_TRUE(!num2_is_valid(result) && error == EDOM, "undefined original zero-argument limit");
        } else {
            number2_t r = num2_real_part(result), i = num2_imag_part(result);
            if (!matches(r, precision, expected[0]) || !matches(i, precision, expected[1]))
                fprintf(stderr, "native cylinder case=%u mode=%zu errno=%d actual=(%.17g,%.17g) bits=%zu\n",
                        identity, mode, error, num2_to_double(r), num2_to_double(i), num2_get_prec_bits(result));
            TEST_ASSERT_TRUE(matches(r, precision, expected[0]) && matches(i, precision, expected[1]),
                    "independent complete rounded answer and coordinate precision");
            TEST_ASSERT_TRUE(!num2_get_prec_bits(result) || num2_get_prec_bits(result) == precision,
                    "original requested result precision policy");
            if (fixture.cartesian)
                TEST_ASSERT_TRUE(num2_backend_of(&result)->kind == NUMBER2_COMPLEX,
                        "explicit Cartesian container survives real results");
            num2_destroy(&r);
            num2_destroy(&i);
        }
        TEST_ASSERT_TRUE(num2_eq(fixture.order, before_order) && num2_eq(fixture.argument, before_argument) &&
                num2_get_default_prec_bits() == precision && fegetround() == modes[mode],
                "original source values, selected precision and host mode are preserved");
        num2_destroy(&before_order);
        num2_destroy(&before_argument);
        num2_destroy(&result);
        num2_destroy(&fixture.order);
        num2_destroy(&fixture.argument);
    }
}

static void open_catalogue(void)
{
    const char *path = getenv("NUMBER2_BESSEL_NATIVE_FIXTURE");
    if (!path)
        path = "tests/tests.db";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path, &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "persistent cylinder expectations opened read-only");
}

static void run_rows(unsigned family)
{
    open_catalogue();
    const char *only = getenv("NUMBER2_BESSEL_CASE");
    const char *query = only ?
        "SELECT b.id,b.precision,e.real_significand,e.real_scale,e.real_negative,"
        "e.imaginary_significand,e.imaginary_scale,e.imaginary_negative "
        "FROM bessel_case b JOIN bessel_expected_case e USING(id) WHERE b.id=?" :
        "SELECT b.id,b.precision,e.real_significand,e.real_scale,e.real_negative,"
        "e.imaginary_significand,e.imaginary_scale,e.imaginary_negative "
        "FROM bessel_case b JOIN bessel_expected_case e USING(id) WHERE b.family=? ORDER BY b.id";
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK,
            "indexed retained cylinder selection");
    if (only) {
        char *end;
        unsigned long identity = strtoul(only, &end, 10);
        TEST_ASSERT_TRUE(*only && !*end && identity && identity <= 1000000 &&
                sqlite3_bind_int64(rows, 1, (sqlite3_int64)identity) == SQLITE_OK,
                "isolated original cylinder identity");
    } else
        TEST_ASSERT_TRUE(sqlite3_bind_int(rows, 1, (int)family) == SQLITE_OK, "direct cylinder family selection");
    static const size_t counts[] = {63, 54, 35, 35, 75, 67};
    size_t inspected = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        check_case();
        ++inspected;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && inspected == (only ? 1 : counts[family]),
            "every retained original cylinder identity inspected");
}

static void precision_policy(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "mixed cylinder precision lifetime scope");
    open_catalogue();
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, "SELECT * FROM bessel_precision_case ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK, "retained mixed-precision reference selection");
    size_t inspected = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned family = (unsigned)sqlite3_column_int(rows, 1);
        size_t stored = (size_t)sqlite3_column_int64(rows, 2), standard = (size_t)sqlite3_column_int64(rows, 3);
        size_t precision = stored > standard ? stored : standard;
        test_root_dyadic_t expected[2];
        TEST_ASSERT_TRUE(family >= 4 && family <= 5 &&
                test_root_dyadic_load_hex(rows, 4, expected_words, expected) &&
                test_root_dyadic_load_hex(rows, 7, expected_words + 1, expected + 1),
                "independently widened mixed-precision answers");
        for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]) && !num2_set_default_prec_bits(stored),
                    "stored source precision and host mode");
            number2_t argument = num2_create_from_string("0.1"), before = num2_clone(argument);
            TEST_ASSERT_TRUE(!num2_set_default_prec_bits(standard), "change only the query default");
            number2_t order = num2_create_from_long(1), result = functions[family](order, argument);
            number2_t r = num2_real_part(result), i = num2_imag_part(result);
            TEST_ASSERT_TRUE(num2_get_prec_bits(result) == precision && matches(r, precision, expected[0]) &&
                    matches(i, precision, expected[1]), "complete primitive-order mixed-precision result");
            TEST_ASSERT_TRUE(num2_eq(argument, before) && num2_get_prec_bits(argument) == stored &&
                    num2_get_default_prec_bits() == standard && fegetround() == modes[mode],
                    "mixed-precision work preserves the source, default and host mode");
            num2_destroy(&argument);
            num2_destroy(&before);
            num2_destroy(&order);
            num2_destroy(&result);
            num2_destroy(&r);
            num2_destroy(&i);
        }
        ++inspected;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && inspected == 4, "both original mixed-precision directions retained");
}

static void first_kind(void) { run_rows(0); }
static void modified_first_kind(void) { run_rows(1); }
static void struve(void) { run_rows(2); }
static void modified_struve(void) { run_rows(3); }
static void second_kind(void) { run_rows(4); }
static void modified_second_kind(void) { run_rows(5); }
static void isolated_case(void) { run_rows(0); }

/* Register every original cylinder family and precision policy with MARS's sequential harness. */
int tests_main(void)
{
    TEST_SECTION("Retained cylinder regressions without external numerical libraries");
    if (getenv("NUMBER2_BESSEL_CASE")) {
        TEST_RUN_IN_GROUP(isolated_case, tests, "number2,bessel,isolated");
        return TEST_EXIT_CODE();
    }
    TEST_RUN_IN_GROUP(first_kind, tests, "number2,bessel,first");
    TEST_RUN_IN_GROUP(modified_first_kind, tests, "number2,bessel,modified");
    TEST_RUN_IN_GROUP(struve, tests, "number2,struve");
    TEST_RUN_IN_GROUP(modified_struve, tests, "number2,struve,modified");
    TEST_RUN_IN_GROUP(second_kind, tests, "number2,bessel,second");
    TEST_RUN_IN_GROUP(modified_second_kind, tests, "number2,bessel,second,modified");
    TEST_RUN_IN_GROUP(precision_policy, tests, "number2,bessel,precision");
    return TEST_EXIT_CODE();
}
