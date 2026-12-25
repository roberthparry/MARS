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

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core_internal.h"
#define MARS_NUMBER_DISPLAY_INTERNAL_ACCESS
#include "number_display_internal.h"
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
    saved_precision = num_get_default_prec_bits();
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
    bool restored = !num_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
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
        number_t source = num_create_from_long((long)n), copy = {0};
        source = number_with_display(source, NUM_DISPLAY_FLOATING);
        copy = num_clone(source);
        bool ok = num_is_valid(copy) && num_display_kind(copy) == NUM_DISPLAY_FLOATING &&
                  num_component_display(copy, true) == NUM_DISPLAY_EXACT && num_eq(source, copy);
        num_destroy(&source); num_destroy(&copy);
        if (!ok) return (void *)"concurrent first-use policy publication";
    }
    return NULL;
}

static number_t literal(const char *text, int display)
{
    number_t result = !strcmp(text, "@pi") ? num_clone(NUM_PI) : num_create_from_string(text);
    return number_with_display(result, (num_display_t)display);
}

static bool check(number_t value, int real, int imaginary, int whole)
{
    int saved = errno;
    errno = EILSEQ;
    bool valid = test_assert_true(num_is_valid(value), __FILE__, __LINE__, "live result owner");
    valid = test_assert_true(num_component_display(value, false) == (num_display_t)real,
                __FILE__, __LINE__, "real presentation") && valid;
    valid = test_assert_true(num_component_display(value, true) == (num_display_t)imaginary,
                __FILE__, __LINE__, "imaginary presentation") && valid;
    valid = test_assert_true(num_display_kind(value) == (num_display_t)whole,
                __FILE__, __LINE__, "whole presentation") && valid;
    valid = test_assert_true(errno == EILSEQ, __FILE__, __LINE__, "observation preserves errno") && valid;
    if (!valid)
        fprintf(stderr, "presentation policy case=%u\n", selected);
    errno = saved;
    return valid;
}

static void fixture(sqlite3_stmt *row, size_t bits)
{
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL, "ordinary presentation fixture lifetime scope");
    selected = (unsigned)sqlite3_column_int(row, 0);
    const char *re = (const char *)sqlite3_column_text(row, 2);
    const char *im = (const char *)sqlite3_column_text(row, 3);
    TEST_ASSERT_TRUE(re != NULL, "persisted original real literal");
    TEST_ASSERT_TRUE(!num_set_default_prec_bits(bits), "selected construction precision");
    number_t real = literal(re, sqlite3_column_int(row, 4));
    number_t imaginary = im ? literal(im, sqlite3_column_int(row, 5)) : (number_t){0};
    TEST_ASSERT_TRUE(num_is_valid(real) && (!im || num_is_valid(imaginary)), "construct original numerical values");
    number_t value = im ? num_create_from_parts(real, imaginary) : num_clone(real);
    value = number_with_display(value, (num_display_t)sqlite3_column_int(row, 6));
    int r = sqlite3_column_int(row, 7), i = sqlite3_column_int(row, 8), whole = sqlite3_column_int(row, 9);
    TEST_ASSERT_TRUE(check(value, r, i, whole), "source policy");
    char *before = keep_text(num_to_c_string(value), 0);
    TEST_ASSERT_TRUE(before != NULL, "original numerical text");
    number_t copy = num_clone(value);
    TEST_ASSERT_TRUE(check(copy, r, i, whole), "cloned policy");
    number_t snapshot = num_const_prec(value, bits);
    TEST_ASSERT_TRUE(check(snapshot, r, i, whole), "precision snapshot policy");
    number_t negative = num_neg(copy);
    TEST_ASSERT_TRUE(check(negative, r, i, whole), "negative policy");
    number_t conjugate = num_conj(copy);
    TEST_ASSERT_TRUE(check(conjugate, r, i, whole), "conjugate policy");
    number_t components[2] = {num_real_part(copy), num_imag_part(copy)};
    TEST_ASSERT_TRUE(check(components[0], r, NUM_DISPLAY_EXACT, r), "projected real policy");
    TEST_ASSERT_TRUE(check(components[1], i, NUM_DISPLAY_EXACT, i), "projected imaginary policy");
    if (num_get_prec_bits(copy) && !num_is_immortal(copy)) {
        TEST_ASSERT_TRUE(!num_set_prec_bits(&copy, bits + 64), "transactional component precision");
        TEST_ASSERT_TRUE(check(copy, r, i, whole), "changed precision policy");
    }
    number_t destination = num_new_with_arena(NULL);
    TEST_ASSERT_TRUE(num_copy(&destination, &value), "copy into independent destination");
    TEST_ASSERT_TRUE(check(destination, r, i, whole), "reused destination policy");
    TEST_ASSERT_TRUE(num_copy(&destination, &destination), "self copy retains policy and ownership");
    TEST_ASSERT_TRUE(check(destination, r, i, whole), "self-copy policy");
    char *after = keep_text(num_to_c_string(value), 1);
    TEST_ASSERT_TRUE(after && !strcmp(before, after), "policies and ownership do not change source bits");
    keep_text(NULL, 0);
    keep_text(NULL, 1);
    num_destroy(&destination); num_destroy(&conjugate); num_destroy(&negative); num_destroy(&copy);
    num_destroy(&snapshot);
    num_destroy(components); num_destroy(components + 1);
    num_destroy(&value); num_destroy(&real); num_destroy(&imaginary);
    TEST_ASSERT_TRUE(num_display_kind(NUM_PI) == NUM_DISPLAY_FLOATING, "immutable constant default untouched");
}

static void arithmetic_at(size_t bits)
{
    NUM_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && !num_set_default_prec_bits(bits), "ordinary arithmetic policy scope and precision");
    selected = 1000;
    const char *operands[] = {"7", "-32768", "4294967296", "18446744073709551615",
        "340282366920938463463374607431768211455", "340282366920938463463374607431768211456", "2/3"};
    typedef number_t (*operation_t)(number_t, number_t);
    static const operation_t operations[] = {num_add, num_sub, num_mul, num_div};
    for (unsigned a = 0; a < sizeof(operands) / sizeof(*operands); ++a) {
        for (unsigned b = 0; b < sizeof(operands) / sizeof(*operands); ++b) {
            number_t left = literal(operands[a], NUM_DISPLAY_FLOATING), right = literal(operands[b], 0);
            TEST_ASSERT_TRUE(num_is_valid(left) && num_is_valid(right), "construct original arithmetic operands");
            for (unsigned k = 0; k < 4; ++k) {
                number_t result = operations[k](left, right), reversed = operations[k](right, left);
                TEST_ASSERT_TRUE(check(result, 2, 1, 2) && check(reversed, 2, 1, 2), "binary arithmetic policies");
                TEST_ASSERT_TRUE(num_is_exact(result) && num_is_exact(reversed), "presentation retains exact arithmetic");
                num_destroy(&result); num_destroy(&reversed);
            }
            num_destroy(&left); num_destroy(&right);
        }
    }
    number_t source = literal("7/3", NUM_DISPLAY_FLOATING);
    number_t floored = num_floor(source), rounded = num_round(source), reciprocal = num_inv(source);
    TEST_ASSERT_TRUE(check(floored, 1, 1, 1) && check(rounded, 1, 1, 1) && check(reciprocal, 2, 1, 2),
            "integer rounding and exact reciprocal policies");
    TEST_ASSERT_TRUE(!num_set_long(&source, 9), "native mutation of presentation-bearing fraction");
    TEST_ASSERT_TRUE(check(source, 2, 1, 2), "mutated exact fraction policy");
    num_destroy(&source); num_destroy(&floored); num_destroy(&rounded); num_destroy(&reciprocal);
    number_t constant = number_with_display(num_clone(NUM_PI), NUM_DISPLAY_EXACT);
    TEST_ASSERT_TRUE(!num_set_long(&constant, 9), "native mutation of overridden immortal alias");
    TEST_ASSERT_TRUE(check(constant, 1, 1, 1), "mutated immortal alias policy");
    TEST_ASSERT_TRUE(num_display_kind(NUM_PI) == NUM_DISPLAY_FLOATING, "mutating alias preserves shared constant");
    num_destroy(&constant);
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
    const char *path = getenv("NUMBER_DISPLAY_FIXTURE");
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
    number_t invalid = {0};
    TEST_ASSERT_TRUE(num_display_kind(invalid) == NUM_DISPLAY_INHERIT &&
            num_component_display(invalid, false) == NUM_DISPLAY_INHERIT &&
            num_component_display(invalid, true) == NUM_DISPLAY_INHERIT, "invalid policy observations");
}

static void invalid_selection(void) { TEST_ASSERT_TRUE(false, "select original fixture 0..38 or arithmetic 1000"); }
static void binary64_budget(void) { run_rows(53); }
static void medium_budget(void) { run_rows(128); }
static void wider_budget(void) { run_rows(512); }
static void slider_budget(void) { run_rows(6656); }

/* Register preserved policy families; first-use concurrency precedes every numerical-policy call. */
int tests_main(void)
{
    const char *filter = getenv("NUMBER_DISPLAY_CASE");
    if (filter) {
        char *end;
        unsigned long identity = strtoul(filter, &end, 10);
        if (!*filter || *end || (identity > 38 && identity != 1000)) {
            TEST_RUN_IN_GROUP(invalid_selection, tests, "number,presentation,isolated");
            return TEST_EXIT_CODE();
        }
        selected_identity = (unsigned)identity;
    }
    TEST_SECTION("Native presentation policies, exact arithmetic and first-use publication");
    if (!filter)
        TEST_RUN_IN_GROUP(concurrent_first_use, tests, "number,presentation,concurrent");
    if (selected_identity != 1000) {
        TEST_RUN_IN_GROUP(binary64_budget, tests, "number,presentation");
        TEST_RUN_IN_GROUP(medium_budget, tests, "number,presentation");
        TEST_RUN_IN_GROUP(wider_budget, tests, "number,presentation");
        TEST_RUN_IN_GROUP(slider_budget, tests, "number,presentation");
    }
    if (!filter || selected_identity == 1000)
        TEST_RUN_IN_GROUP(arithmetic, tests, "number,presentation,arithmetic");
    TEST_RUN_IN_GROUP(invalid_observations, tests, "number,presentation,invalid");
    return TEST_EXIT_CODE();
}
