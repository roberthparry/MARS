/**
 * @file test_normal_cdf_threads.c
 * @brief Native simultaneous first-use Gaussian publication with independent complete-bit expectations.
 *
 * Eight evaluators share the original immutable one-eighth input and retain distinct host modes.
 * Persisted answers agree at two independent wider reference budgets. Every worker checks all bits,
 * physical precision and its host direction without invoking the harness concurrently. A cancellable
 * gate joins every created worker even after partial startup. This ordinary fixture needs no MPFR,
 * allocation interception or memory-analysis runtime and never generates its catalogue.
 */
#include <fenv.h>
#include <pthread.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdlib.h>

#include "number2-t.h"
#include "test_harness.h"
#include "numeric_fixture.h"
#include "thread_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

typedef struct {
    test_thread_gate_t *gate;
    number2_t source;
    test_root_dyadic_t expected[2];
    int mode;
    size_t checks;
    bool ok;
} request_t;

static sqlite3 *database;
static sqlite3_stmt *rows;
static uint64_t *expected_words[2];
static test_root_dyadic_t expected[2];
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
    for (unsigned i = 0; i < 2; ++i) {
        free(expected_words[i]);
        expected_words[i] = NULL;
        expected[i] = (test_root_dyadic_t){0};
    }
    int finalized = sqlite3_finalize(rows);
    rows = NULL;
    int closed = sqlite3_close(database);
    database = NULL;
    bool restored = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode);
    return test_assert_true(finalized == SQLITE_OK && closed == SQLITE_OK && restored,
            __FILE__, __LINE__, "release Gaussian expectations and restore numerical policies");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void *evaluate(void *context)
{
    request_t *request = context;
    NUM2_SCOPE(scope);
    int saved = fegetround();
    request->ok = scope && saved != -1 && !fesetround(request->mode);
    int started = test_thread_gate_wait(request->gate);
    request->ok = started == 1 && request->ok;
    for (unsigned repeat = 0; repeat < 200 && request->ok; ++repeat) {
        for (unsigned operation = 0; operation < 2; ++operation) {
            number2_t result = operation ? num2_normal_cdf(request->source) : num2_erf(request->source);
            request->ok = test_numeric_dyadic_matches(result, 106, request->expected[operation]) &&
                fegetround() == request->mode;
            ++request->checks;
            num2_destroy(&result);
            if (!request->ok)
                break;
        }
    }
    request->ok = !fesetround(saved) && request->ok;
    return NULL;
}

static void simultaneous_first_use(void)
{
    NUM2_SCOPE(scope);
    TEST_ASSERT_TRUE(scope != NULL && !num2_set_default_prec_bits(106), "original Gaussian source precision");
    number2_t source = num2_create_from_double(.125), snapshot = num2_clone(source);
    TEST_ASSERT_TRUE(num2_is_valid(source) && num2_is_valid(snapshot), "immutable shared original input");
    const char *path = getenv("NUMBER2_THREADED_GAUSSIAN_DATABASE");
    TEST_ASSERT_TRUE(sqlite3_open_v2(path ? path : "tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,significand,scale,negative "
                              "FROM threaded_gaussian_expected ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
            "read-only independent first-use expectations");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        TEST_ASSERT_TRUE(count < 2 && (unsigned)sqlite3_column_int(rows, 0) == count + 1 &&
                sqlite3_column_int(rows, 1) == 106 &&
                test_root_dyadic_load_hex(rows, 2, expected_words + count, expected + count),
                "both independently agreed complete Gaussian controls");
        ++count;
    }
    TEST_ASSERT_TRUE(status == SQLITE_DONE && count == 2, "complete original two-operation expectation inventory");
    test_thread_gate_t *gate = test_thread_gate_new();
    TEST_ASSERT_TRUE(gate != NULL, "coordinated first-use gate");
    pthread_t threads[8];
    request_t requests[8];
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    unsigned created = 0;
    while (created < sizeof(threads) / sizeof(*threads)) {
        requests[created] = (request_t){.gate = gate, .source = source,
            .expected = {expected[0], expected[1]}, .mode = modes[created % 4]};
        if (pthread_create(threads + created, NULL, evaluate, requests + created))
            break;
        ++created;
    }
    bool released = test_thread_gate_release(gate, created, created != 8);
    bool valid = released && created == 8;
    size_t checks = 0;
    for (unsigned index = 0; index < created; ++index) {
        bool joined = pthread_join(threads[index], NULL) == 0;
        valid = joined && requests[index].ok && requests[index].checks == 400 && valid;
        checks += requests[index].checks;
    }
    test_thread_gate_free(&gate);
    TEST_ASSERT_TRUE(valid && checks == 3200, "all original concurrent values, precision, modes and complete joins");
    TEST_ASSERT_TRUE(num2_eq(source, snapshot) && num2_get_default_prec_bits() == 106 && fegetround() == saved_mode,
            "shared original source, calling budget and controlling host mode unchanged");
}

/* Keep simultaneous first publication in a fresh ordinary process, before README examples. */
int tests_main(void)
{
    TEST_SECTION("Native simultaneous Gaussian prefix publication");
    TEST_RUN_IN_GROUP(simultaneous_first_use, tests, "number2,gaussian,threads");
    return TEST_EXIT_CODE();
}
