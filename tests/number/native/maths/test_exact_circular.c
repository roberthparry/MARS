/**
 * @file test_exact_circular.c
 * @brief Persistent original-angle regressions with complete native dyadic expectations.
 *
 * Stored independently widened answers check six circular functions, real-axis
 * complex promotion, imaginary-axis hyperbolic identities and periodic complex exponentials.
 * Every result bit, physical precision, original exact source and host rounding
 * direction is checked through MARS's ordinary sequential harness. Reference
 * numerical libraries are not needed to build or run this suite.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_harness.h"
#include "root_capture_fixture.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words;
static uint64_t *source_words;
static numf_t *captured;
static char *original_text;
static size_t saved_precision;
static int saved_mode;

static bool setup_case(void)
{
    saved_precision = num2_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    free(expected_words);
    expected_words = NULL;
    free(source_words);
    source_words = NULL;
    numf_free(captured);
    captured = NULL;
    free(original_text);
    original_text = NULL;
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release persistent cursor and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static bool matches(number2_t value, size_t precision, test_root_dyadic_t expected)
{
    return test_numeric_dyadic_matches(value, precision, expected);
}

static void check_row(unsigned shape)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary original-source numerical scope");
    size_t precision = (size_t)sqlite3_column_int64(rows, 2);
    unsigned operation = (unsigned)sqlite3_column_int(rows, 3);
    const char *source_text = (const char *)sqlite3_column_text(rows, 1);
    const char *hex = (const char *)sqlite3_column_text(rows, 4);
    TEST_ASSERT_TRUE(precision && precision <= 6656 && source_text && hex &&
            (shape == 4 ? operation >= 14 && operation < 22 : operation < 14),
            "persisted original-angle dimensions");
    size_t digits = strlen(hex);
    TEST_ASSERT_TRUE(digits && digits <= (precision + 3) / 4, "complete bounded reference significand");
    test_root_dyadic_t expected;
    TEST_ASSERT_TRUE(test_root_dyadic_load_hex(rows, 4, &expected_words, &expected),
            "complete native hexadecimal digit capture");
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(precision), "selected output precision");
    number2_t source = num2_create_from_string(source_text);
    TEST_ASSERT_TRUE(num2_is_valid(source) && num2_is_exact(source), "complete exact integer or rational original");
    free(original_text);
    original_text = num2_to_c_string(source);
    TEST_ASSERT_TRUE(original_text && !strcmp(original_text, source_text), "source retains every original digit");
    number2_t argument = !shape ? num2_clone(source) : shape == 1 ?
        num2_create_from_parts(source, NUM2_ZERO) : num2_create_from_parts(NUM2_ZERO, source);
    TEST_ASSERT_TRUE(num2_is_valid(argument), "source components preserve their exact storage");
    static number2_t (*const circular[])(number2_t) = {
        num2_sin, num2_cos, num2_tan, num2_sec, num2_cosec, num2_cot
    };
    static number2_t (*const hyperbolic[])(number2_t) = {
        num2_sinh, num2_cosh, num2_tanh, num2_sech, num2_cosech, num2_coth
    };
    static number2_t (*const profiles[])(number2_t) = {
        num2_versin, num2_vercos, num2_coversin, num2_covercos,
        num2_haversin, num2_havercos, num2_hacoversin, num2_hacovercos
    };
    static number2_t (*const exponentials[])(number2_t) = {
        num2_exp, num2_expm1, num2_exp2, num2_exp10
    };
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    bool imaginary_result = shape == 4 ? (operation & 1) != 0 : shape == 2 && operation != 1 && operation != 3;
    if (shape == 2 && operation >= 4)
        expected.negative = !expected.negative;
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
        number2_t result = shape == 4 ? exponentials[(operation - 14) / 2](argument) :
            operation >= 6 ? profiles[operation - 6](argument) :
            (shape == 2 ? hyperbolic : circular)[operation](argument);
        number2_t value = imaginary_result ? num2_imag_part(result) : num2_real_part(result);
        number2_t zero = imaginary_result ? num2_real_part(result) : num2_imag_part(result);
        if (!matches(value, precision, expected)) {
            fprintf(stderr, "original angle id=%lld shape=%u operation=%u bits=%zu mode=%u\n",
                    (long long)sqlite3_column_int64(rows, 0), shape, operation, precision, mode);
            fprintf(stderr, "actual=%.17g at %zu bits; expected=%s%s * 2^%lld\n",
                    num2_to_double(value), num2_get_prec_bits(value), expected.negative ? "-0x" : "0x", hex,
                    (long long)expected.scale);
        }
        TEST_ASSERT_TRUE(matches(value, precision, expected), "complete independent rounded answer and physical precision");
        if (shape != 4)
            TEST_ASSERT_TRUE(num2_is_zero(zero), "axis identity retains its exact zero coordinate");
        if (operation < 2) {
            number2_t sine = {0}, cosine = {0};
            int status = shape == 2 ? num2_sinhcosh(argument, &sine, &cosine) :
                                     num2_sincos(argument, &sine, &cosine);
            TEST_ASSERT_TRUE(!status, "paired circular result owners publish together");
            number2_t selected = operation ? cosine : sine;
            number2_t component = imaginary_result ? num2_imag_part(selected) : num2_real_part(selected);
            TEST_ASSERT_TRUE(matches(component, precision, expected), "paired factor agrees with independent complete answer");
            num2_destroy(&component);
            num2_destroy(&sine);
            num2_destroy(&cosine);
        }
        number2_t retained = shape == 2 || shape == 4 ? num2_imag_part(argument) : num2_real_part(argument);
        TEST_ASSERT_TRUE(num2_is_exact(retained) && num2_eq(source, retained), "original source unchanged after evaluation");
        TEST_ASSERT_TRUE(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                "evaluation preserves host mode and selected precision");
        num2_destroy(&retained);
        num2_destroy(&result);
        num2_destroy(&value);
        num2_destroy(&zero);
    }
    free(original_text);
    original_text = NULL;
    free(expected_words);
    expected_words = NULL;
}

static void run_rows(unsigned shape)
{
    const char *path = getenv("NUMBER2_EXACT_CIRCULAR_FIXTURE");
    if (!path)
        path = "tests/tests.db";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path, &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "persistent original-angle catalogue opened read-only");
    const char *only = getenv("NUMBER2_EXACT_CIRCULAR_CASE");
    const char *query = only ?
        "SELECT id,source,bits,operation,significand,scale,negative FROM exact_circular_case WHERE id=?" : shape == 4 ?
        "SELECT id,source,bits,operation,significand,scale,negative FROM exact_circular_case "
        "WHERE operation>=14 ORDER BY id" : shape ?
        "SELECT id,source,bits,operation,significand,scale,negative FROM exact_circular_case WHERE operation<6 ORDER BY id" :
        "SELECT id,source,bits,operation,significand,scale,negative FROM exact_circular_case WHERE operation<14 ORDER BY id";
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, query,
        -1, &rows, NULL) == SQLITE_OK, "persistent original-angle selection");
    if (only) {
        char *end;
        unsigned long identity = strtoul(only, &end, 10);
        TEST_ASSERT_TRUE(*only && !*end && identity && identity <= 1000000 &&
                sqlite3_bind_int64(rows, 1, (sqlite3_int64)identity) == SQLITE_OK,
                "indexed isolated original-angle identity");
    }
    size_t inspected = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        check_row(shape);
        ++inspected;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && inspected == (only ? 1 : shape == 4 ? 2176 : shape ? 1632 : 3680),
            "complete preserved original-angle fixture inventory");
}

static void real_sources(void) { run_rows(0); }
static void complex_real_sources(void) { run_rows(1); }
static void imaginary_sources(void) { run_rows(2); }
static void exponential_sources(void) { run_rows(4); }

/* Algebraic root ties and named periodic ties keep their exact mathematical rounding policy. */
static void exact_elementary_ties(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "exact elementary identity scope");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "exact identity host mode");
        for (size_t precision = 1; precision <= 2; ++precision) {
            TEST_ASSERT_TRUE(!num2_set_default_prec_bits(precision), "exact root tie output precision");
            number2_t real = precision == 1 ? num2_create_from_frac(-5, 4) : num2_create_from_frac(-3, 2);
            number2_t imaginary = precision == 1 ? num2_create_from_long(3) : num2_create_from_frac(35, 8);
            number2_t argument = num2_create_from_parts(real, imaginary);
            number2_t result = num2_sqrt(argument);
            number2_t r = num2_real_part(result), i = num2_imag_part(result);
            TEST_ASSERT_TRUE(num2_eq(r, NUM2_ONE) && num2_eq(i, NUM2_TWO),
                    "exact Cartesian square-root halfways round to even");
        }
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(2), "named periodic tie output precision");
        number2_t argument = num2_create_from_parts(NUM2_PI_2, NUM2_LN2);
        number2_t result = num2_sin(argument);
        number2_t r = num2_real_part(result), i = num2_imag_part(result);
        TEST_ASSERT_TRUE(num2_eq(r, NUM2_ONE) && num2_is_zero(i),
                "named sine identity retains exact cosh(log(2)) halfway");
        argument = num2_create_from_parts(NUM2_PI, NUM2_LN2);
        result = num2_cos(argument);
        r = num2_real_part(result);
        i = num2_imag_part(result);
        TEST_ASSERT_TRUE(num2_eq(r, num2_neg(NUM2_ONE)) && num2_is_zero(i),
                "named cosine identity retains its negative halfway");
        TEST_ASSERT_TRUE(fegetround() == modes[mode], "exact identities preserve host mode");
    }
}

/* Known halfway neighbours of a power of two and of an all-ones significand
 * independently exercise integer capture, including the one-bit tie and leading carry. */
static void integer_capture_midpoints(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "native midpoint numerical lifetime scope");
    const size_t budgets[] = {1, 2, 53, 64, 106, 127, 128, 129, 256, 1024, 6656, 65536};
    const size_t drops[] = {2, 5, 64, 129};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
        size_t precision = budgets[budget];
        size_t expected_count = (precision + 64) / 64;
        free(expected_words);
        expected_words = calloc(expected_count, sizeof(*expected_words));
        TEST_ASSERT_TRUE(expected_words != NULL, "analytic midpoint expected storage");
        for (unsigned drop = 0; drop < sizeof(drops) / sizeof(*drops); ++drop) {
            size_t shift = drops[drop], source_count = (precision + shift + 63) / 64;
            free(source_words);
            source_words = calloc(source_count, sizeof(*source_words));
            TEST_ASSERT_TRUE(source_words != NULL, "analytic midpoint original storage");
            for (unsigned all_ones = 0; all_ones < 2; ++all_ones) {
                for (int delta = -1; delta <= 1; ++delta) {
                    memset(source_words, 0, source_count * sizeof(*source_words));
                    memset(expected_words, 0, expected_count * sizeof(*expected_words));
                    if (all_ones) {
                        for (size_t bit = 0; bit < precision; ++bit) {
                            size_t original = bit + shift;
                            source_words[original / 64] |= UINT64_C(1) << (original % 64);
                        }
                    } else {
                        size_t original = precision - 1 + shift;
                        source_words[original / 64] = UINT64_C(1) << (original % 64);
                    }
                    if (delta < 0) {
                        for (size_t bit = 0; bit + 1 < shift; ++bit)
                            source_words[bit / 64] |= UINT64_C(1) << (bit % 64);
                    } else {
                        source_words[(shift - 1) / 64] |= UINT64_C(1) << ((shift - 1) % 64);
                        if (delta > 0)
                            source_words[0] |= 1;
                    }
                    bool increment = delta > 0 || (!delta && (all_ones || precision == 1));
                    if (increment && (all_ones || precision == 1)) {
                        expected_words[precision / 64] = UINT64_C(1) << (precision % 64);
                    } else if (all_ones) {
                        for (size_t bit = 0; bit < precision; ++bit)
                            expected_words[bit / 64] |= UINT64_C(1) << (bit % 64);
                    } else {
                        expected_words[(precision - 1) / 64] = UINT64_C(1) << ((precision - 1) % 64);
                        if (increment)
                            expected_words[0] |= 1;
                    }
                    for (unsigned negative = 0; negative < 2; ++negative) {
                        number2_t source = num2_integer_from_words(source_words, source_count, negative != 0);
                        TEST_ASSERT_TRUE(num2_is_valid(source), "unrounded exact midpoint original");
                        numr_t real = num2_real_borrow(source);
                        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "midpoint hardware rounding direction");
                            captured = numr_float_copy(&real, precision);
                            numf_view_t view;
                            TEST_ASSERT_TRUE(captured && numf_borrow(captured, &view) && view.precision == precision,
                                    "captured integer physical precision");
                            test_root_dyadic_t actual = {view.words, view.count, view.scale, view.negative};
                            test_root_dyadic_t expected = {expected_words, expected_count, (int64_t)shift, negative != 0};
                            TEST_ASSERT_TRUE(test_root_dyadic_equal(actual, expected), "analytic nearest-even integer midpoint");
                            number2_integer_view_t retained;
                            TEST_ASSERT_TRUE(num2_integer_borrow(&source, &retained) && retained.count == source_count,
                                    "complete original integer span after capture");
                            for (size_t word = 0; word < source_count; ++word)
                                TEST_ASSERT_TRUE(retained.words[word] == source_words[word],
                                        "capturing preserves every original integer word");
                            numf_free(captured);
                            captured = NULL;
                        }
                        num2_destroy(&source);
                    }
                }
            }
        }
    }
}

/* Register original-coordinate families and exact rounding controls with MARS's sequential harness. */
int tests_main(void)
{
    TEST_SECTION("Exact original circular coordinates");
    const char *only = getenv("NUMBER2_EXACT_CIRCULAR_SHAPE");
    if (!only || !strcmp(only, "0"))
        TEST_RUN_IN_GROUP(real_sources, tests, "number2,circular,exact,real");
    if (!only || !strcmp(only, "1"))
        TEST_RUN_IN_GROUP(complex_real_sources, tests, "number2,circular,exact,complex");
    if (!only || !strcmp(only, "2"))
        TEST_RUN_IN_GROUP(imaginary_sources, tests, "number2,circular,exact,imaginary");
    if (!only || !strcmp(only, "3"))
        TEST_RUN_IN_GROUP(integer_capture_midpoints, tests, "number2,capture,integer,midpoints");
    if (!only || !strcmp(only, "4"))
        TEST_RUN_IN_GROUP(exponential_sources, tests, "number2,exponential,exact,imaginary");
    if (!only || !strcmp(only, "5"))
        TEST_RUN_IN_GROUP(exact_elementary_ties, tests, "number2,rounding,exact,identities");
    return TEST_EXIT_CODE();
}
