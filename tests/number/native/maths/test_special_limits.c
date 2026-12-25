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

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_harness.h"
#include "numeric_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words;
static char *pending_text[2];
static number_t pending_answer;
static size_t saved_precision, selected_precision;
static int saved_mode;
static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
static number_t (*const functions[])(number_t) = {
    [ 0] = num_erf,
    [ 1] = num_erfc,
    [ 2] = num_erfinv,
    [ 3] = num_erfcinv,
    [ 4] = num_Ei,
    [ 5] = num_E1,
    [ 6] = num_Li,
    [ 7] = num_normal_cdf,
    [ 8] = num_normal_pdf,
    [ 9] = num_normal_logpdf,
    [10] = num_normal_pdfinv,
    [11] = num_normal_logpdfinv,
};

static char *keep_text(char *text, unsigned slot)
{
    free(pending_text[slot]);
    pending_text[slot] = text;
    return text;
}

static bool setup_case(void)
{
    saved_precision = num_get_default_prec_bits();
    saved_mode = fegetround();
    return test_assert_true(saved_mode != -1, __FILE__, __LINE__, "original host rounding mode");
}

static bool teardown_case(void)
{
    num_destroy(&pending_answer);
    free(expected_words);
    expected_words = NULL;
    keep_text(NULL, 0);
    keep_text(NULL, 1);
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void check(number_t source, test_limit_t expected, bool flip, unsigned shape,
                  unsigned family, unsigned identity, size_t precision)
{
    num_destroy(&pending_answer);
    NUM_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary limit-check lifetime scope");
    size_t calling = num_get_default_prec_bits();
    char *before = keep_text(num_to_c_string(source), 0);
    TEST_ASSERT_TRUE(before != NULL, "original source snapshot");
    int before_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        TEST_ASSERT_TRUE(!fesetround(modes[mode]), "host rounding direction");
        num_scope_t *scope = num_scope_enter();
        TEST_ASSERT_TRUE(scope != NULL, "ordinary source scope");
        number_t argument = num_clone(source), answer = functions[family](argument);
        number_t automatic = {0};
        int admitted = num_special_limit(argument, (num_limit_family_t)family, 0, &automatic);
        bool automatic_matches = admitted == 1 && num_is_valid(answer) &&
            num_get_prec_bits(automatic) == precision &&
            (num_is_nan(answer) ? num_is_nan(automatic) : num_eq(answer, automatic));
        bool zero_sign_matches = !num_is_zero(answer) ||
            !!signbit(num_to_double(answer)) == !!signbit(num_to_double(automatic));
        pending_answer = num_scope_detach(answer);
        num_scope_leave(&scope);
        TEST_ASSERT_TRUE(automatic_matches && zero_sign_matches,
                "automatic original-source limit preserves public value, zero sign and physical precision");
        number_t real = num_real_part(pending_answer), imaginary = num_imag_part(pending_answer);
        bool matched = test_limit_matches(real, expected, precision);
        if (!matched)
            fprintf(stderr, "special limit case=%u family=%u bits=%zu shape=%u mode=%u\n",
                    identity, family, precision, shape, mode);
        TEST_ASSERT_TRUE(matched, "complete canonical real limit survives original-source scope expiry");
        if (shape) {
            TEST_ASSERT_TRUE(num_get_prec_bits(imaginary) == precision,
                    "independent Cartesian zero physical budget");
            TEST_ASSERT_TRUE(expected.nan ? num_is_nan(imaginary) :
                    num_is_zero(imaginary) && !!signbit(num_to_double(imaginary)) == ((shape == 2) != flip),
                    "indeterminate coordinates or derivative-signed Cartesian imaginary zero");
        }
        char *after = keep_text(num_to_c_string(source), 1);
        TEST_ASSERT_TRUE(after && !strcmp(before, after) && num_get_default_prec_bits() == calling &&
                fegetround() == modes[mode], "source, calling budget and host mode unchanged");
        num_destroy(&real);
        num_destroy(&imaginary);
        num_destroy(&pending_answer);
    }
    TEST_ASSERT_TRUE(!fesetround(before_mode), "restore fixture host rounding direction");
}

static void fixture(size_t precision)
{
    NUM_SCOPE(outer);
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
        number_t real = stored ? num_create_from_double(strtod(text, NULL)) : num_create_from_string(text);
        TEST_ASSERT_TRUE(!stored || !num_set_prec_bits(&real, precision),
                "native source explicitly retains the selected endpoint precision");
        /* Exact integer zero has no sign, even when its source spelling contained a minus. */
        bool actual_flip = flip != (!stored && num_is_exact(real) && !strcmp(text, "-0") &&
                                    (family == 4 || family == 5));
        for (unsigned shape = 0; shape < 3; ++shape) {
            number_t imaginary = num_create_from_double(shape == 2 ? -0.0 : 0.0);
            TEST_ASSERT_TRUE(!num_set_prec_bits(&imaginary, precision),
                    "signed imaginary zero explicitly retains the selected endpoint precision");
            number_t source = shape ? num_create_from_parts(real, imaginary) : num_clone(real);
            TEST_ASSERT_TRUE(num_is_valid(source), "complete original scalar or Cartesian source");
            /* The scalar density inverse retains Number's open positive-target domain;
             * an explicitly Cartesian zero still has its classified principal infinite limit. */
            test_limit_t chosen = !shape && family == 10 && num_is_zero(source) ?
                (test_limit_t){.nan = true} : expected;
            check(source, chosen, actual_flip, shape, family, identity, precision);
            num_destroy(&source);
            num_destroy(&imaginary);
        }
        num_destroy(&real);
    }
}

static void run_rows(size_t precision)
{
    TEST_ASSERT_TRUE(precision && !num_set_default_prec_bits(precision), "selected supported precision");
    const char *path = getenv("NUMBER_SPECIAL_LIMIT_DATABASE");
    const char *choice = getenv("NUMBER_SPECIAL_LIMIT_CASE");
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
    NUM_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL && !num_set_default_prec_bits(1), "short named identity budget");
    number_t source = num_const_prec(NUM_CATALAN, 1);
    uint64_t one = 1;
    TEST_ASSERT_TRUE(test_numeric_dyadic_matches(source, 1, (test_root_dyadic_t){&one, 1, 0, false}),
            "complete named snapshot resembles an endpoint");
    const char *path = getenv("NUMBER_SPECIAL_LIMIT_DATABASE");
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
            number_t answer = functions[family](source);
            TEST_ASSERT_TRUE(test_numeric_dyadic_matches(answer, precision, expected),
                    "complete named inverse uses the identity instead of its endpoint-looking snapshot");
            TEST_ASSERT_TRUE(test_numeric_dyadic_matches(source, 1, (test_root_dyadic_t){&one, 1, 0, false}) &&
                    num_get_default_prec_bits() == 1 && fegetround() == modes[mode],
                    "named source, selected budget and host direction unchanged");
            num_destroy(&answer);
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
    NUM_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary mixed-precision lifetime scope");
    for (unsigned index = 0; index < sizeof(controls) / sizeof(*controls); ++index) {
        test_limit_t expected;
        TEST_ASSERT_TRUE(test_limit_parse(controls[index].expected, &expected), "exact mixed-budget expected limit");
        TEST_ASSERT_TRUE(!num_set_default_prec_bits(53), "short independent real source budget");
        number_t real = num_create_from_double(controls[index].source);
        TEST_ASSERT_TRUE(!num_set_default_prec_bits(128), "wider independent imaginary source budget");
        number_t imaginary = num_create_from_double(-0.0);
        TEST_ASSERT_TRUE(!num_set_prec_bits(&imaginary, 128), "explicit wider imaginary source budget");
        number_t source = num_create_from_parts(real, imaginary);
        TEST_ASSERT_TRUE(!num_set_default_prec_bits(256), "independent calling budget");
        check(source, expected, controls[index].flip, 2, controls[index].family, index + 1, 128);
        test_limit_t scalar_expected = controls[index].family == 10 ? (test_limit_t){.nan = true} : expected;
        check(real, scalar_expected, controls[index].flip, 0, controls[index].family, index + 1, 53);
        TEST_ASSERT_TRUE(num_get_prec_bits(real) == 53 && num_get_prec_bits(imaginary) == 128 &&
                num_get_prec_bits(source) == 128 && num_get_default_prec_bits() == 256,
                "original independent budgets survive limit evaluation");
        num_destroy(&real);
        num_destroy(&imaginary);
        num_destroy(&source);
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
    const char *bits = getenv("NUMBER_SPECIAL_LIMIT_PRECISION");
    char *end = NULL;
    selected_precision = bits ? strtoul(bits, &end, 10) : 128;
    TEST_SECTION("Native persisted Gaussian and integral limits");
    if ((bits && (!*bits || *end)) || !selected_precision) {
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number,limits,isolated");
        return TEST_EXIT_CODE();
    }
    if (getenv("NUMBER_SPECIAL_LIMIT_NAMED_ONLY")) {
        TEST_RUN_IN_GROUP(named_controls, tests, "number,limits,named");
        return TEST_EXIT_CODE();
    }
    if (bits)
        TEST_RUN_IN_GROUP(custom_budget, tests, "number,limits,isolated");
    else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i)
            test_run_in_group(__FILE__, __LINE__, cases[i].name, "tests", "number,limits", cases[i].check);
    if (!getenv("NUMBER_SPECIAL_LIMIT_CASE")) {
        TEST_RUN_IN_GROUP(precision_controls, tests, "number,limits,precision");
        TEST_RUN_IN_GROUP(named_controls, tests, "number,limits,named");
    }
    return TEST_EXIT_CODE();
}
