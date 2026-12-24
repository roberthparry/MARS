/**
 * @file test_inline_floating.c
 * @brief Native MARS checks for retained floating arithmetic, precision, interchange and lifetimes.
 *
 * Complete independently generated dyadic answers replace the runtime numerical oracle. Every
 * original coordinate and physical budget remains in the persistent catalogue, including signed
 * zeros, subnormals and exponents outside binary64. All four host modes exercise arithmetic,
 * mutation, nested scopes and Cartesian component escape through ordinary APIs. The optional
 * generator alone uses MPFR; these tests neither generate fixtures nor instrument allocations.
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

typedef struct {
    bool present;
    size_t precision;
    test_root_dyadic_t value;
    int64_t exponent;
    uint64_t rounded_bits;
} expectation_t;

static sqlite3 *database;
static sqlite3_stmt *rows;
static expectation_t expected[11];
static uint64_t *expected_words[11];
static char *pending_text[3];
static number2_t pending_answer;
static size_t saved_precision;
static int saved_mode;
static unsigned selected_identity;
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};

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
    for (unsigned i = 0; i < sizeof(expected) / sizeof(*expected); ++i) {
        free(expected_words[i]);
        expected_words[i] = NULL;
        expected[i] = (expectation_t){0};
    }
    for (unsigned i = 0; i < sizeof(pending_text) / sizeof(*pending_text); ++i)
        keep_text(NULL, i);
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release floating fixtures and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void check(number2_t value, const expectation_t *wanted)
{
    TEST_ASSERT_TRUE(wanted->present && test_numeric_dyadic_matches(value, wanted->precision, wanted->value),
            "independent complete finite result and physical precision");
    if (test_root_dyadic_equal(wanted->value, (test_root_dyadic_t){.negative = wanted->value.negative}))
        TEST_ASSERT_TRUE(num2_is_zero(value) && !!signbit(num2_to_double(value)) == wanted->value.negative,
                "signed zero survives");
    else
        TEST_ASSERT_TRUE(num2_get_exponent2(value) == wanted->exponent, "separate binary exponent");
    double rounded;
    memcpy(&rounded, &wanted->rounded_bits, sizeof(rounded));
    double observed = num2_to_double(value);
    uint64_t observed_bits;
    memcpy(&observed_bits, &observed, sizeof(observed_bits));
    qfloat_t pair = num2_to_qfloat(value);
    TEST_ASSERT_TRUE(pair.hi == rounded && observed_bits == wanted->rounded_bits,
            "nearest native interchange, including signed zero and exponent overflow or underflow");
    char *text = keep_text(num2_to_c_string(value), 2);
    TEST_ASSERT_TRUE(text && *text, "ordinary C-text formatting");
}

static void arithmetic(number2_t source)
{
    number2_t copy = num2_clone(source);
    check(copy, expected);
    TEST_ASSERT_TRUE(!num2_is_immortal(copy), "ordinary floating copies remain mutable");
    static number2_t (*const unary[])(number2_t) = {
        [1] = num2_neg,
        [2] = num2_abs,
        [7] = num2_floor,
        [8] = num2_ceil,
        [9] = num2_round,
    };
    static number2_t (*const binary[])(number2_t, number2_t) = {
        [3] = num2_add,
        [4] = num2_sub,
        [5] = num2_mul,
        [6] = num2_div,
    };
    for (unsigned operation = 1; operation <= 9; ++operation) {
        if (!expected[operation].present)
            continue;
        number2_t result = unary[operation] ? unary[operation](source) : binary[operation](source, source);
        check(result, expected + operation);
        num2_destroy(&result);
    }
    TEST_ASSERT_TRUE(!num2_set_prec_bits(&copy, expected[10].precision), "widen an ordinary floating owner");
    check(copy, expected + 10);
    TEST_ASSERT_TRUE(!num2_set_prec_bits(&copy, expected[0].precision), "restore original finite budget");
    check(copy, expected);
    TEST_ASSERT_TRUE(!num2_set_long(&copy, 7) && num2_eq(copy, num2_create_from_long(7)),
            "replace finite storage by an integer");
    num2_destroy(&copy);
    copy = num2_clone(source);
    TEST_ASSERT_TRUE(num2_is_valid(copy), "clone after replacing a different concrete destination");
    check(copy, expected);
    num2_destroy(&copy);
}

static void lifetimes(number2_t source)
{
    num2_destroy(&pending_answer);
    num2_scope_t *outer = num2_scope_enter();
    TEST_ASSERT_TRUE(outer != NULL, "outer temporary scope");
    number2_t scoped = num2_add(source, source);
    num2_scope_t *inner = num2_scope_enter();
    if (!inner) {
        num2_scope_leave(&outer);
        TEST_ASSERT_TRUE(false, "inner temporary scope");
    }
    pending_answer = num2_scope_detach(num2_clone(scoped));
    num2_scope_leave(&inner);
    num2_scope_leave(&outer);
    check(pending_answer, expected + 3);
    num2_destroy(&pending_answer);
    number2_t zero = num2_create_from_double(-0.0);
    number2_t parent = num2_create_from_parts(source, zero);
    TEST_ASSERT_TRUE(num2_is_valid(parent), "independently owned Cartesian parent");
    number2_t real = num2_real_part(parent), imaginary = num2_imag_part(parent);
    num2_destroy(&parent);
    num2_destroy(&zero);
    check(real, expected);
    expectation_t negative_zero = {
        .present = true, .precision = expected[0].precision,
        .value = {.negative = true}, .rounded_bits = UINT64_C(0x8000000000000000)
    };
    check(imaginary, &negative_zero);
    num2_destroy(&real);
    num2_destroy(&imaginary);
}

static void fixture(unsigned identity)
{
    NUM2_SCOPE(outer);
    TEST_ASSERT_TRUE(outer != NULL, "ordinary floating fixture lifetime scope");
    const char *path = getenv("NUMBER2_INLINE_FLOAT_DATABASE");
    const char *query = "SELECT e.operation,e.precision,e.significand,e.scale,e.negative,e.exponent,"
        "e.rounded_binary64,c.precision FROM inline_float_case c JOIN inline_float_expected e ON e.id=c.id "
        "WHERE c.id=?1 ORDER BY e.operation";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, identity) == SQLITE_OK, "read-only original floating coordinate and answers");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned operation = (unsigned)sqlite3_column_int(rows, 0);
        TEST_ASSERT_TRUE(operation < sizeof(expected) / sizeof(*expected) && !expected[operation].present,
                "unique independent floating expectation");
        expectation_t *entry = expected + operation;
        entry->precision = (size_t)sqlite3_column_int64(rows, 1);
        size_t source_precision = (size_t)sqlite3_column_int64(rows, 7);
        const char *rounded = (const char *)sqlite3_column_text(rows, 6);
        char *end;
        errno = 0;
        entry->rounded_bits = rounded ? strtoull(rounded, &end, 16) : 0;
        TEST_ASSERT_TRUE(rounded && strlen(rounded) == 16 && !*end && errno != ERANGE &&
                entry->precision == source_precision + (operation == 10 ? 17 : 0) &&
                test_root_dyadic_load_hex(rows, 2, expected_words + operation, &entry->value),
                "complete signed answer, physical precision and binary64 interchange bits");
        entry->exponent = sqlite3_column_int64(rows, 5);
        entry->present = true;
        ++count;
    }
    bool zero = test_root_dyadic_equal(expected[0].value,
                                      (test_root_dyadic_t){.negative = expected[0].value.negative});
    TEST_ASSERT_TRUE(status == SQLITE_DONE && expected[0].present && expected[10].present &&
            count == (zero ? 10 : 11) && expected[6].present != zero, "complete retained arithmetic inventory");
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        size_t precision = expected[0].precision;
        TEST_ASSERT_TRUE(!fesetround(modes[mode]) && !num2_set_default_prec_bits(precision), "original caller policy");
        test_root_dyadic_t input = expected[0].value;
        number2_t source = num2_float_publish(numf_from_words(input.words, input.count, input.scale,
                                                             input.negative, precision));
        char *before = keep_text(num2_to_c_string(source), 0);
        TEST_ASSERT_TRUE(before != NULL, "original stored-coordinate snapshot");
        check(source, expected);
        arithmetic(source);
        lifetimes(source);
        check(source, expected);
        char *after = keep_text(num2_to_c_string(source), 1);
        TEST_ASSERT_TRUE(after && !strcmp(before, after) && fegetround() == modes[mode] &&
                num2_get_default_prec_bits() == precision, "source operations preserve source and caller policy");
        num2_destroy(&source);
    }
}

static void isolated_case(void) { fixture(selected_identity); }
static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select a retained floating fixture or all-case zero"); }

/* Preserve every original fixture identity and selector in the sequential ordinary MARS harness. */
int tests_main(void)
{
    static const char *const cases[] = {
        "case_1", "case_2", "case_3", "case_4", "case_5", "case_6", "case_7", "case_8", "case_9",
        "case_10", "case_11", "case_12", "case_13", "case_14", "case_15", "case_16", "case_17", "case_18",
    };
    const char *choice = getenv("NUMBER2_INLINE_FLOAT_CASE");
    char *end = NULL;
    unsigned long requested = choice ? strtoul(choice, &end, 10) : 0;
    TEST_SECTION("Native floating arithmetic, interchange and lifetime fixtures");
    if (choice && (!*choice || *end || requested > sizeof(cases) / sizeof(*cases)))
        TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,floating,isolated");
    else if (requested) {
        selected_identity = (unsigned)requested;
        TEST_RUN_IN_GROUP(isolated_case, tests, "number2,floating,isolated");
    } else
        for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
            selected_identity = (unsigned)i + 1;
            test_run_in_group(__FILE__, __LINE__, cases[i], "tests", "number2,floating", isolated_case);
        }
    return TEST_EXIT_CODE();
}
