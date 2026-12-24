/**
 * @file test_special_limits.c
 * @brief Native MARS regressions for retained scalar and Cartesian special-function limits.
 *
 * Canonical SQL expectations supply exact limits without a runtime approximation oracle.
 * Original input forms, signed cut banks, mixed physical precisions and detached result owners
 * retain their checks in every host mode. Complete-bit persisted named controls distinguish
 * Catalan's identity from its endpoint-looking one-bit snapshot. Optional reference generation
 * independently verifies the mathematical expectations and never enters an ordinary test target.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words;
static char *pending_text[2];
static number2_t pending_answer;
static size_t saved_precision, selected_precision;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
static number2_t (*const functions[])(number2_t) = {
    [ 0] = num2_erf,
    [ 1] = num2_erfc,
    [ 2] = num2_erfinv,
    [ 3] = num2_erfcinv,
    [ 4] = num2_Ei,
    [ 5] = num2_E1,
    [ 6] = num2_Li,
    [ 7] = num2_normal_cdf,
    [ 8] = num2_normal_pdf,
    [ 9] = num2_normal_logpdf,
    [10] = num2_normal_pdfinv,
    [11] = num2_normal_logpdfinv,
};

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
    keep_text(NULL, 0);
    keep_text(NULL, 1);
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void check(number2_t source, test_limit_t expected, bool flip, unsigned shape,
                  unsigned family, unsigned identity, size_t precision)
{
    num2_destroy(&pending_answer);
    NUM2_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary limit-check lifetime scope");
    size_t calling = num2_get_default_prec_bits();
    char *before = keep_text(num2_to_c_string(source), 0);
    TEST_ASSERT_TRUE(before != NULL, "original source snapshot");
    int before_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
        num2_scope_t *scope = num2_scope_enter();
        TEST_ASSERT_TRUE(scope != NULL, "ordinary source scope");
        number2_t argument = num2_clone(source), answer = functions[family](argument);
        number2_t automatic = {0};
        int admitted = num2_special_limit(argument, (num2_limit_family_t)family, 0, &automatic);
        bool automatic_matches = admitted == 1 && num2_is_valid(answer) &&
            num2_get_prec_bits(automatic) == precision &&
            (num2_is_nan(answer) ? num2_is_nan(automatic) : num2_eq(answer, automatic));
        bool zero_sign_matches = !num2_is_zero(answer) ||
            !!signbit(num2_to_double(answer)) == !!signbit(num2_to_double(automatic));
        pending_answer = num2_scope_detach(answer);
        num2_scope_leave(&scope);
        TEST_ASSERT_TRUE(automatic_matches && zero_sign_matches,
                "automatic original-source limit preserves public value, zero sign and physical precision");
        number2_t real = num2_real_part(pending_answer), imaginary = num2_imag_part(pending_answer);
        bool matched = test_limit_matches(real, expected, precision);
        if (!matched)
            fprintf(stderr, "special limit case=%u family=%u bits=%zu shape=%u mode=%u\n",
                    identity, family, precision, shape, mode);
        TEST_ASSERT_TRUE(matched, "complete canonical real limit survives original-source scope expiry");
        if (shape) {
            TEST_ASSERT_TRUE(num2_get_prec_bits(imaginary) == precision,
                    "independent Cartesian zero physical budget");
            TEST_ASSERT_TRUE(expected.nan ? num2_is_nan(imaginary) :
                    num2_is_zero(imaginary) && !!signbit(num2_to_double(imaginary)) == ((shape == 2) != flip),
                    "indeterminate coordinates or derivative-signed Cartesian imaginary zero");
        }
        char *after = keep_text(num2_to_c_string(source), 1);
        TEST_ASSERT_TRUE(after && !strcmp(before, after) && num2_get_default_prec_bits() == calling &&
                fegetround() == modes[mode], "source, calling budget and host mode unchanged");
        num2_destroy(&real);
        num2_destroy(&imaginary);
        num2_destroy(&pending_answer);
    }
    TEST_ASSERT_TRUE(!fesetround(before_mode), "restore fixture host rounding direction");
}

static void fixture(size_t precision)
{
    NUM2_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary persisted endpoint lifetime scope");
    unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
    unsigned family = (unsigned)sqlite3_column_int(rows, 1);
    const char *text = (const char *)sqlite3_column_text(rows, 2);
    bool flip = sqlite3_column_int(rows, 4) != 0;
    test_limit_t expected;
    TEST_ASSERT_TRUE(identity && family < sizeof(functions) / sizeof(*functions) && text &&
            test_limit_parse((const char *)sqlite3_column_text(rows, 3), &expected),
            "original mathematical family, identity and exact canonical expectation");
    for (unsigned stored = 0; stored < 2; ++stored) {
        number2_t real = stored ? num2_create_from_double(strtod(text, NULL)) : num2_create_from_string(text);
        /* Exact integer zero has no sign, even when its source spelling contained a minus. */
        bool actual_flip = flip != (!stored && num2_is_exact(real) && !strcmp(text, "-0") &&
                                    (family == 4 || family == 5));
        for (unsigned shape = 0; shape < 3; ++shape) {
            number2_t imaginary = num2_create_from_double(shape == 2 ? -0.0 : 0.0);
            number2_t source = shape ? num2_create_from_parts(real, imaginary) : num2_clone(real);
            TEST_ASSERT_TRUE(num2_is_valid(source), "complete original scalar or Cartesian source");
            check(source, expected, actual_flip, shape, family, identity, precision);
            num2_destroy(&source);
            num2_destroy(&imaginary);
        }
        num2_destroy(&real);
    }
}

static void run_rows(size_t precision)
{
    TEST_ASSERT_TRUE(precision && !num2_set_default_prec_bits(precision), "selected supported precision");
    const char *path = getenv("NUMBER2_SPECIAL_LIMIT_DATABASE");
    const char *choice = getenv("NUMBER2_SPECIAL_LIMIT_CASE");
    unsigned long identity = 0;
    if (choice) {
        char *end;
        identity = strtoul(choice, &end, 10);
        TEST_ASSERT_TRUE(*choice && !*end && identity <= 43, "original endpoint identity or all-case selector zero");
    }
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,family,source,expected,imaginary_flip FROM special_limit_case "
                              "WHERE ?1=0 OR id=?1 ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, (sqlite3_int64)identity) == SQLITE_OK, "read-only original endpoint inventory");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture(precision);
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (identity ? 1 : 43), "complete selected endpoint inventory");
}

static void named_controls(void)
{
    NUM2_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL && !num2_set_default_prec_bits(1), "short named identity budget");
    number2_t source = num2_const_prec(NUM2_CATALAN, 1);
    uint64_t one = 1;
    TEST_ASSERT_TRUE(test_numeric_dyadic_matches(source, 1, (test_root_dyadic_t){&one, 1, 0, false}),
            "complete named snapshot resembles an endpoint");
    const char *path = getenv("NUMBER2_SPECIAL_LIMIT_DATABASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,family,bits,significand,scale,negative "
                              "FROM special_limit_named_expected ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
            "read-only independently widened named expectations");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned identity = (unsigned)sqlite3_column_int(rows, 0);
        unsigned family = (unsigned)sqlite3_column_int(rows, 1);
        size_t precision = (size_t)sqlite3_column_int64(rows, 2);
        test_root_dyadic_t expected;
        TEST_ASSERT_TRUE(identity == count + 1 && family == count + 2 && precision == 1 &&
                test_root_dyadic_load_hex(rows, 3, &expected_words, &expected), "retained named inverse control");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            TEST_ASSERT_TRUE(!fesetround(modes[mode]), "named-control host rounding direction");
            number2_t answer = functions[family](source);
            TEST_ASSERT_TRUE(test_numeric_dyadic_matches(answer, precision, expected),
                    "complete named inverse uses the identity instead of its endpoint-looking snapshot");
            TEST_ASSERT_TRUE(test_numeric_dyadic_matches(source, 1, (test_root_dyadic_t){&one, 1, 0, false}) &&
                    num2_get_default_prec_bits() == 1 && fegetround() == modes[mode],
                    "named source, selected budget and host direction unchanged");
            num2_destroy(&answer);
        }
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 2, "both original named inverse controls");
}

static void precision_controls(void)
{
    static const struct {
        unsigned family;
        double source;
        const char *expected;
        bool flip;
    } controls[] = {
        {0, INFINITY, "1", false},
        {1, -INFINITY, "2", true},
        {2, 1, "inf", false},
        {3, 0, "inf", true},
        {4, 0, "-inf", false},
        {5, 0, "inf", true},
        {6, 1, "-inf", false},
        {7, INFINITY, "1", false},
        {8, INFINITY, "0", true},
        {9, -INFINITY, "-inf", false},
        {10, 0, "inf", true},
        {11, -INFINITY, "inf", true},
    };
    NUM2_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary mixed-precision lifetime scope");
    for (unsigned index = 0; index < sizeof(controls) / sizeof(*controls); ++index) {
        test_limit_t expected;
        TEST_ASSERT_TRUE(test_limit_parse(controls[index].expected, &expected), "exact mixed-budget expected limit");
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(53), "short independent real source budget");
        number2_t real = num2_create_from_double(controls[index].source);
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(128), "wider independent imaginary source budget");
        number2_t imaginary = num2_create_from_double(-0.0);
        number2_t source = num2_create_from_parts(real, imaginary);
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(256), "independent calling budget");
        check(source, expected, controls[index].flip, 2, controls[index].family, index + 1, 128);
        check(real, expected, controls[index].flip, 0, controls[index].family, index + 1, 53);
        TEST_ASSERT_TRUE(num2_get_prec_bits(real) == 53 && num2_get_prec_bits(imaginary) == 128 &&
                num2_get_prec_bits(source) == 128 && num2_get_default_prec_bits() == 256,
                "original independent budgets survive limit evaluation");
        num2_destroy(&real);
        num2_destroy(&imaginary);
        num2_destroy(&source);
    }
}

static void budget_1(void) { run_rows(1); }
static void budget_2(void) { run_rows(2); }
static void budget_7(void) { run_rows(7); }
static void budget_53(void) { run_rows(53); }
static void budget_106(void) { run_rows(106); }
static void budget_128(void) { run_rows(128); }
static void budget_256(void) { run_rows(256); }
static void budget_6656(void) { run_rows(6656); }
static void custom_budget(void) { run_rows(selected_precision); }
static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a supported positive special-limit precision"); }

/* Preserve original selectors and register scalar, mixed and named checks in the ordinary MARS harness. */
int tests_main(void)
{
    static const struct {
        const char *name;
        void (*check)(void);
    } cases[] = {
        {"budget_1", budget_1},
        {"budget_2", budget_2},
        {"budget_7", budget_7},
        {"budget_53", budget_53},
        {"budget_106", budget_106},
        {"budget_128", budget_128},
        {"budget_256", budget_256},
        {"budget_6656", budget_6656},
    };
    const char *bits = getenv("NUMBER2_SPECIAL_LIMIT_PRECISION");
    char *end = NULL;
    selected_precision = bits ? strtoul(bits, &end, 10) : 128;
    TEST_SECTION("Native persisted Gaussian and integral limits");
    if ((bits && (!*bits || *end)) || !selected_precision) {
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,limits,isolated");
        return TEST_EXIT_CODE();
    }
    if (getenv("NUMBER2_SPECIAL_LIMIT_NAMED_ONLY")) {
        TEST_RUN_IN_GROUP(named_controls, tests, "number2,limits,named");
        return TEST_EXIT_CODE();
    }
    if (bits)
        TEST_RUN_IN_GROUP(custom_budget, tests, "number2,limits,isolated");
    else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number2,limits", cases[i].check);
    if (!getenv("NUMBER2_SPECIAL_LIMIT_CASE")) {
        TEST_RUN_IN_GROUP(precision_controls, tests, "number2,limits,precision");
        TEST_RUN_IN_GROUP(named_controls, tests, "number2,limits,named");
    }
    return TEST_EXIT_CODE();
}
