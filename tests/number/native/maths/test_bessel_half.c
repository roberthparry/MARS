/**
 * @file test_bessel_half.c
 * @brief Native complete-bit checks for closed half-order cylinder functions and original phases.
 *
 * The ordinary MARS harness reads independently widened answers from the persistent catalogue.
 * Exact real and Cartesian sources, both cut banks and seven output budgets are checked without
 * numerical reference libraries. Each family also preserves the host mode and source operands.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"
#include "root_capture_fixture.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words[2];
static size_t saved_precision;
static int saved_mode;

static bool setup_case(void)
{
    saved_precision = num_get_default_prec_bits();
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
    bool restored = !num_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release persistent cursor and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool matches(number_t value, size_t precision, test_root_dyadic_t expected)
{
    if (!num_is_valid(value))
        return false;
    if (expected.count == 1 && !expected.words[0])
        return num_is_zero(value);
    return test_numeric_dyadic_matches(value, precision, expected);
}

static void check_row(void)
{
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary half-order numerical scope");
    unsigned family = (unsigned)sqlite3_column_int(rows, 1);
    long twice = (long)sqlite3_column_int64(rows, 2);
    const char *real_text = (const char *)sqlite3_column_text(rows, 3);
    const char *imaginary_text = (const char *)sqlite3_column_text(rows, 4);
    bool negative_zero = sqlite3_column_int(rows, 5) != 0;
    bool cartesian = sqlite3_column_int(rows, 6) != 0;
    size_t precision = (size_t)sqlite3_column_int64(rows, 7);
    TEST_ASSERT_TRUE(family < 6 && twice >= -11 && twice <= 11 && precision && precision <= 6656 &&
            real_text && imaginary_text, "persisted closed-cylinder dimensions");
    test_root_dyadic_t expected[2];
    for (unsigned part = 0; part < 2; ++part) {
        unsigned column = 8 + 3 * part;
        const char *hex = (const char *)sqlite3_column_text(rows, column);
        TEST_ASSERT_TRUE(hex != NULL, "persisted complete coordinate significand");
        size_t digits = strlen(hex);
        TEST_ASSERT_TRUE(digits && digits <= (precision + 3) / 4, "complete bounded reference significand");
        TEST_ASSERT_TRUE(test_root_dyadic_load_hex(rows, (int)column, expected_words + part, expected + part),
                "complete native hexadecimal coordinate capture");
    }
    TEST_ASSERT_TRUE(!num_set_default_prec_bits(precision), "selected output precision");
    number_t real = num_create_from_string(real_text);
    number_t imaginary = negative_zero ? num_create_from_double(-0.0) : num_create_from_string(imaginary_text);
    TEST_ASSERT_TRUE(!negative_zero || !num_set_prec_bits(&imaginary, precision),
            "signed binary64 zero explicitly adopts the fixture precision");
    number_t order = num_create_from_frac(twice, 2);
    number_t argument = cartesian ? num_create_from_parts(real, imaginary) : num_clone(real);
    TEST_ASSERT_TRUE(num_is_valid(argument) && num_is_valid(order), "complete original source construction");
    static number_t (*const functions[])(number_t, number_t) = {
        num_bessel_J, num_bessel_I, num_struve_H, num_struve_L, num_bessel_Y, num_bessel_K
    };
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
        errno = 0;
        number_t result = functions[family](order, argument);
        int error = errno;
        number_t r = num_real_part(result), i = num_imag_part(result);
        if (!matches(r, precision, expected[0]) || !matches(i, precision, expected[1])) {
            fprintf(stderr, "closed half-order id=%lld family=%u twice=%ld bits=%zu mode=%u errno=%d\n",
                    (long long)sqlite3_column_int64(rows, 0), family, twice, precision, mode, error);
            fprintf(stderr, "actual=(%.17g,%.17g) at (%zu,%zu) bits\n", num_to_double(r), num_to_double(i),
                    num_get_prec_bits(r), num_get_prec_bits(i));
        }
        TEST_ASSERT_TRUE(matches(r, precision, expected[0]) && matches(i, precision, expected[1]),
                "complete independently rounded coordinates and physical precision");
        number_t retained_real = num_real_part(argument), retained_imaginary = num_imag_part(argument);
        TEST_ASSERT_TRUE(num_eq(real, retained_real) && num_eq(imaginary, retained_imaginary),
                "original exact operands remain unchanged");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num_get_default_prec_bits() == precision,
                "evaluation preserves host mode and selected precision");
        num_destroy(&retained_real);
        num_destroy(&retained_imaginary);
        num_destroy(&result);
        num_destroy(&r);
        num_destroy(&i);
    }
}

static void run_rows(unsigned family)
{
    const char *path = getenv("NUMBER_BESSEL_HALF_FIXTURE");
    if (!path)
        path = "tests/tests.db";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path, &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "persistent half-order catalogue opened read-only");
    const char *only = getenv("NUMBER_BESSEL_HALF_CASE");
    const char *query = only ? "SELECT * FROM bessel_half_case WHERE id=? AND family=?" :
            "SELECT * FROM bessel_half_case WHERE family=? ORDER BY id";
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK,
            "indexed persistent half-order selection");
    if (only) {
        char *end;
        unsigned long identity = strtoul(only, &end, 10);
        TEST_ASSERT_TRUE(*only && !*end && identity && identity <= 2000000 &&
                sqlite3_bind_int64(rows, 1, (sqlite3_int64)identity) == SQLITE_OK,
                "isolated half-order row identity");
    }
    TEST_ASSERT_TRUE(sqlite3_bind_int(rows, only ? 2 : 1, (int)family) == SQLITE_OK, "direct family selection");
    static const size_t counts[] = {224, 224, 168, 168, 224, 448};
    size_t inspected = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        check_row();
        ++inspected;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && inspected == (only ? 1 : counts[family]),
            "complete preserved closed-cylinder fixture inventory");
}

static void first_kind(void) { run_rows(0); }
static void modified_first_kind(void) { run_rows(1); }
static void struve(void) { run_rows(2); }
static void modified_struve(void) { run_rows(3); }
static void second_kind(void) { run_rows(4); }
static void modified_second_kind(void) { run_rows(5); }

static void named_zeros(void)
{
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "named half-order zero scope");
    static const size_t budgets[] = {1, 2, 53, 106, 256, 1024, 6656};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "named identity host mode");
        for (size_t j = 0; j < sizeof(budgets) / sizeof(*budgets); ++j) {
            TEST_ASSERT_TRUE(!num_set_default_prec_bits(budgets[j]), "named zero result precision");
            number_t half = num_create_from_frac(1, 2), minus_half = num_neg(half);
            number_t twice_pi = num_ldexp(NUM_PI, 1);
            number_t cartesian = num_create_from_parts(NUM_2PI, NUM_ZERO);
            TEST_ASSERT_TRUE(num_is_zero(num_bessel_J(half, NUM_PI)), "named first-kind half-order circular zero");
            TEST_ASSERT_TRUE(num_is_zero(num_bessel_Y(minus_half, NUM_PI)), "named reflected half-order circular zero");
            TEST_ASSERT_TRUE(num_is_zero(num_struve_H(minus_half, NUM_PI)), "named negative Struve half-order zero");
            TEST_ASSERT_TRUE(num_is_zero(num_struve_H(half, NUM_2PI)), "named positive Struve full-period zero");
            TEST_ASSERT_TRUE(num_is_zero(num_struve_H(half, cartesian)), "Cartesian named full-period zero");
            TEST_ASSERT_TRUE(num_is_zero(num_struve_H(half, twice_pi)),
                    "exact scaling retains the named full-period identity");
            /* A literal round trip captures only the rounded digits, rather than the named identity. */
            char *period_text = num_to_c_string(twice_pi);
            number_t rounded_period = period_text ? num_create_from_string(period_text) : (number_t){0};
            free(period_text);
            TEST_ASSERT_TRUE(num_is_valid(rounded_period), "capture the rounded full-period dyadic");
            number_t snapshot = num_struve_H(half, rounded_period);
            TEST_ASSERT_TRUE(num_is_finite(snapshot) && num_sign(snapshot) > 0,
                    "rounded full-period snapshot preserves its genuine non-zero value");
            TEST_ASSERT_TRUE(fegetround() == modes[mode], "named identities preserve the host mode");
        }
    }
}

/* Register closed families and exact named identities with the sequential native test harness. */
int tests_main(void)
{
    TEST_SECTION("Exact half-order cylinder coordinates");
    const char *only = getenv("NUMBER_BESSEL_HALF_FAMILY");
    if (!only || !strcmp(only, "0"))
        TEST_RUN_IN_GROUP(first_kind, tests, "number,bessel,exact,first");
    if (!only || !strcmp(only, "1"))
        TEST_RUN_IN_GROUP(modified_first_kind, tests, "number,bessel,exact,modified");
    if (!only || !strcmp(only, "2"))
        TEST_RUN_IN_GROUP(struve, tests, "number,struve,exact");
    if (!only || !strcmp(only, "3"))
        TEST_RUN_IN_GROUP(modified_struve, tests, "number,struve,exact,modified");
    if (!only || !strcmp(only, "4"))
        TEST_RUN_IN_GROUP(second_kind, tests, "number,bessel,exact,second");
    if (!only || !strcmp(only, "5"))
        TEST_RUN_IN_GROUP(modified_second_kind, tests, "number,bessel,exact,second,modified");
    if (!only || !strcmp(only, "6"))
        TEST_RUN_IN_GROUP(named_zeros, tests, "number,bessel,exact,named");
    return TEST_EXIT_CODE();
}
