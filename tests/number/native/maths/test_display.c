/**
 * @file test_display.c
 * @brief Persistent presentation-policy checks independent of numerical storage and ownership.
 *
 * SQL records state scalar, component and whole-complex categories. Stateful checks exercise clone,
 * projection, precision changes, sign, arithmetic, reusable destinations and immutable constants. These
 * ordinary MARS cases inspect policy through a narrow declaration-only facade. Persistent rows,
 * arithmetic promotion, invalid inputs and concurrent first-use publication retain their original
 * checks without a numerical reference library or allocation interception.
 */
#include <errno.h>
#include <fenv.h>
#include <pthread.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#include "test_harness.h"
#include "thread_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static unsigned selected;
static size_t saved_precision;
static int saved_mode;
static sqlite3 *database;
static sqlite3_stmt *rows;
static char *pending_text[2];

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
    for (unsigned slot = 0; slot < sizeof(pending_text) / sizeof(*pending_text); ++slot) {
        free(pending_text[slot]);
        pending_text[slot] = NULL;
    }
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release fixture state and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void *parallel_policy(void *context)
{
    int started = test_thread_gate_wait(context);
    if (started != 1)
        return started ? (void *)"publication gate failure" : NULL;
    for (unsigned n = 0; n < 128; ++n) {
        number2_t source = num2_create_from_long((long)n), copy = {0};
        source = num2_with_display(source, NUM2_DISPLAY_FLOATING);
        copy = num2_clone(source);
        bool ok = num2_is_valid(copy) && num2_display_kind(copy) == NUM2_DISPLAY_FLOATING &&
                  num2_component_display(copy, true) == NUM2_DISPLAY_EXACT && num2_eq(source, copy);
        num2_destroy(&source); num2_destroy(&copy);
        if (!ok) return (void *)"concurrent first-use policy publication";
    }
    return NULL;
}

static number2_t literal(const char *text, int display)
{
    number2_t result = !strcmp(text, "@pi") ? num2_clone(NUM2_PI) : num2_create_from_string(text);
    return num2_with_display(result, (num2_display_t)display);
}

static bool check(number2_t value, int real, int imaginary, int whole)
{
    int saved = errno;
    errno = EILSEQ;
    bool valid = test_assert_true(num2_is_valid(value), __FILE__, __LINE__, "live result owner");
    valid = test_assert_true(num2_component_display(value, false) == (num2_display_t)real,
                __FILE__, __LINE__, "real presentation") && valid;
    valid = test_assert_true(num2_component_display(value, true) == (num2_display_t)imaginary,
                __FILE__, __LINE__, "imaginary presentation") && valid;
    valid = test_assert_true(num2_display_kind(value) == (num2_display_t)whole,
                __FILE__, __LINE__, "whole presentation") && valid;
    valid = test_assert_true(errno == EILSEQ, __FILE__, __LINE__, "observation preserves errno") && valid;
    if (!valid)
        fprintf(stderr, "presentation policy case=%u\n", selected);
    errno = saved;
    return valid;
}

static void fixture(sqlite3_stmt *row, size_t bits)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary presentation fixture lifetime scope");
    selected = (unsigned)sqlite3_column_int(row, 0);
    const char *re = (const char *)sqlite3_column_text(row, 2);
    const char *im = (const char *)sqlite3_column_text(row, 3);
    TEST_ASSERT_TRUE(re != NULL, "persisted original real literal");
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(bits), "selected construction precision");
    number2_t real = literal(re, sqlite3_column_int(row, 4));
    number2_t imaginary = im ? literal(im, sqlite3_column_int(row, 5)) : (number2_t){0};
    TEST_ASSERT_TRUE(num2_is_valid(real) && (!im || num2_is_valid(imaginary)), "construct original numerical values");
    number2_t value = im ? num2_create_from_parts(real, imaginary) : num2_clone(real);
    value = num2_with_display(value, (num2_display_t)sqlite3_column_int(row, 6));
    int r = sqlite3_column_int(row, 7), i = sqlite3_column_int(row, 8), whole = sqlite3_column_int(row, 9);
    TEST_ASSERT_TRUE(check(value, r, i, whole), "source policy");
    char *before = keep_text(num2_to_c_string(value), 0);
    TEST_ASSERT_TRUE(before != NULL, "original numerical text");
    number2_t copy = num2_clone(value);
    TEST_ASSERT_TRUE(check(copy, r, i, whole), "cloned policy");
    number2_t snapshot = num2_const_prec(value, bits);
    TEST_ASSERT_TRUE(check(snapshot, r, i, whole), "precision snapshot policy");
    number2_t negative = num2_neg(copy);
    TEST_ASSERT_TRUE(check(negative, r, i, whole), "negative policy");
    number2_t conjugate = num2_conj(copy);
    TEST_ASSERT_TRUE(check(conjugate, r, i, whole), "conjugate policy");
    number2_t components[2] = {num2_real_part(copy), num2_imag_part(copy)};
    TEST_ASSERT_TRUE(check(components[0], r, NUM2_DISPLAY_EXACT, r), "projected real policy");
    TEST_ASSERT_TRUE(check(components[1], i, NUM2_DISPLAY_EXACT, i), "projected imaginary policy");
    if (num2_get_prec_bits(copy) && !num2_is_immortal(copy)) {
        TEST_ASSERT_TRUE(!num2_set_prec_bits(&copy, bits + 64), "transactional component precision");
        TEST_ASSERT_TRUE(check(copy, r, i, whole), "changed precision policy");
    }
    number2_t destination = num2_new_with_arena(NULL);
    TEST_ASSERT_TRUE(num2_copy(&destination, &value), "copy into independent destination");
    TEST_ASSERT_TRUE(check(destination, r, i, whole), "reused destination policy");
    TEST_ASSERT_TRUE(num2_copy(&destination, &destination), "self copy retains policy and ownership");
    TEST_ASSERT_TRUE(check(destination, r, i, whole), "self-copy policy");
    char *after = keep_text(num2_to_c_string(value), 1);
    TEST_ASSERT_TRUE(after && !strcmp(before, after), "policies and ownership do not change source bits");
    keep_text(NULL, 0);
    keep_text(NULL, 1);
    num2_destroy(&destination); num2_destroy(&conjugate); num2_destroy(&negative); num2_destroy(&copy);
    num2_destroy(&snapshot);
    num2_destroy(components); num2_destroy(components + 1);
    num2_destroy(&value); num2_destroy(&real); num2_destroy(&imaginary);
    TEST_ASSERT_TRUE(num2_display_kind(NUM2_PI) == NUM2_DISPLAY_FLOATING, "immutable constant default untouched");
}

static void arithmetic_at(size_t bits)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && !num2_set_default_prec_bits(bits), "ordinary arithmetic policy scope and precision");
    selected = 1000;
    const char *operands[] = {"7", "-32768", "4294967296", "18446744073709551615",
        "340282366920938463463374607431768211455", "340282366920938463463374607431768211456", "2/3"};
    typedef number2_t (*operation_t)(number2_t, number2_t);
    static const operation_t operations[] = {num2_add, num2_sub, num2_mul, num2_div};
    for (unsigned a = 0; a < sizeof(operands) / sizeof(*operands); ++a) {
        for (unsigned b = 0; b < sizeof(operands) / sizeof(*operands); ++b) {
            number2_t left = literal(operands[a], NUM2_DISPLAY_FLOATING), right = literal(operands[b], 0);
            TEST_ASSERT_TRUE(num2_is_valid(left) && num2_is_valid(right), "construct original arithmetic operands");
            for (unsigned k = 0; k < 4; ++k) {
                number2_t result = operations[k](left, right), reversed = operations[k](right, left);
                TEST_ASSERT_TRUE(check(result, 2, 1, 2) && check(reversed, 2, 1, 2), "binary arithmetic policies");
                TEST_ASSERT_TRUE(num2_is_exact(result) && num2_is_exact(reversed), "presentation retains exact arithmetic");
                num2_destroy(&result); num2_destroy(&reversed);
            }
            num2_destroy(&left); num2_destroy(&right);
        }
    }
    number2_t source = literal("7/3", NUM2_DISPLAY_FLOATING);
    number2_t floored = num2_floor(source), rounded = num2_round(source), reciprocal = num2_inv(source);
    TEST_ASSERT_TRUE(check(floored, 1, 1, 1) && check(rounded, 1, 1, 1) && check(reciprocal, 2, 1, 2),
            "integer rounding and exact reciprocal policies");
    TEST_ASSERT_TRUE(!num2_set_long(&source, 9), "native mutation of presentation-bearing fraction");
    TEST_ASSERT_TRUE(check(source, 2, 1, 2), "mutated exact fraction policy");
    num2_destroy(&source); num2_destroy(&floored); num2_destroy(&rounded); num2_destroy(&reciprocal);
    number2_t constant = num2_with_display(num2_clone(NUM2_PI), NUM2_DISPLAY_EXACT);
    TEST_ASSERT_TRUE(!num2_set_long(&constant, 9), "native mutation of overridden immortal alias");
    TEST_ASSERT_TRUE(check(constant, 1, 1, 1), "mutated immortal alias policy");
    TEST_ASSERT_TRUE(num2_display_kind(NUM2_PI) == NUM2_DISPLAY_FLOATING, "mutating alias preserves shared constant");
    num2_destroy(&constant);
}

static void concurrent_first_use(void)
{
    pthread_t workers[8];
    unsigned created = 0;
    test_thread_gate_t *gate = test_thread_gate_new();
    TEST_ASSERT_TRUE(gate != NULL, "ordinary coordinated publication gate");
    while (created < sizeof(workers) / sizeof(*workers)) {
        if (pthread_create(workers + created, NULL, parallel_policy, gate))
            break;
        ++created;
    }
    bool complete = created == sizeof(workers) / sizeof(*workers);
    bool released = test_thread_gate_release(gate, created, !complete);
    bool valid = complete && released;
    for (unsigned n = 0; n < created; ++n) {
        void *error = NULL;
        bool joined = pthread_join(workers[n], &error) == 0;
        valid = joined && !error && valid;
    }
    test_thread_gate_free(&gate);
    TEST_ASSERT_TRUE(valid, "concurrent first-use policy publication and complete worker release");
}

static unsigned selected_identity;

static void run_rows(size_t precision)
{
    const char *path = getenv("NUMBER2_DISPLAY_FIXTURE");
    if (!path)
        path = "tests/tests.db";
    TEST_ASSERT_TRUE(sqlite3_open_v2(path, &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open existing persistent fixture database read-only");
    const char *sql = "SELECT * FROM display_policy_case WHERE (?1=0 OR id=?1) ORDER BY id";
    TEST_ASSERT_TRUE(sqlite3_prepare_v2(database, sql, -1, &rows, NULL) == SQLITE_OK, "prepare persistent fixtures");
    TEST_ASSERT_TRUE(sqlite3_bind_int(rows, 1, (int)selected_identity) == SQLITE_OK, "indexed original fixture selection");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        ++count;
        for (unsigned m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
            TEST_ASSERT_TRUE(!fesetround(modes[m]), "select host mode");
            fixture(rows, precision);
            TEST_ASSERT_TRUE(fegetround() == modes[m], "queries preserve host mode");
        }
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == (selected_identity ? 1 : 38),
            "complete preserved presentation policy inventory");
}

static void arithmetic(void)
{
    static const size_t precisions[] = {53, 128, 512, 6656};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p)
        arithmetic_at(precisions[p]);
}

static void invalid_observations(void)
{
    number2_t invalid = {0};
    TEST_ASSERT_TRUE(num2_display_kind(invalid) == NUM2_DISPLAY_INHERIT &&
            num2_component_display(invalid, false) == NUM2_DISPLAY_INHERIT &&
            num2_component_display(invalid, true) == NUM2_DISPLAY_INHERIT, "invalid policy observations");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select original fixture 0..38 or arithmetic 1000"); }
static void binary64_budget(void) { run_rows(53); }
static void medium_budget(void) { run_rows(128); }
static void wider_budget(void) { run_rows(512); }
static void slider_budget(void) { run_rows(6656); }

/* Register preserved policy families; first-use concurrency precedes every numerical-policy call. */
int tests_main(void)
{
    const char *filter = getenv("NUMBER2_DISPLAY_CASE");
    if (filter) {
        char *end;
        unsigned long identity = strtoul(filter, &end, 10);
        if (!*filter || *end || (identity > 38 && identity != 1000)) {
            TEST_RUN_IN_GROUP(invalid_selection, tests, "number2,presentation,isolated");
            return TEST_EXIT_CODE();
        }
        selected_identity = (unsigned)identity;
    }
    TEST_SECTION("Native presentation policies, exact arithmetic and first-use publication");
    if (!filter)
        TEST_RUN_IN_GROUP(concurrent_first_use, tests, "number2,presentation,concurrent");
    if (selected_identity != 1000) {
        TEST_RUN_IN_GROUP(binary64_budget, tests, "number2,presentation");
        TEST_RUN_IN_GROUP(medium_budget, tests, "number2,presentation");
        TEST_RUN_IN_GROUP(wider_budget, tests, "number2,presentation");
        TEST_RUN_IN_GROUP(slider_budget, tests, "number2,presentation");
    }
    if (!filter || selected_identity == 1000)
        TEST_RUN_IN_GROUP(arithmetic, tests, "number2,presentation,arithmetic");
    TEST_RUN_IN_GROUP(invalid_observations, tests, "number2,presentation,invalid");
    return TEST_EXIT_CODE();
}
