/**
 * @file test_integral_rounding_threads.c
 * @brief Native first-use rounding publication and safe partial-cohort cancellation regressions.
 *
 * Eight workers capture exact binary64 coordinates before a coordinated release, preserving the
 * original simultaneous first rounding requests. Values, physical precision, signed zeros, display
 * categories and thread-local scopes remain checked through one thousand operations per worker.
 * A separate three-worker cancelled cohort checks late arrivals without allocation-failure injection.
 * Both cases use the ordinary sequential MARS harness, without numerical reference libraries.
 */
#define _POSIX_C_SOURCE 200809L
#include <math.h>
#include <pthread.h>
#include <stdint.h>

#include "number-t.h"
#include "test_harness.h"
#include "thread_fixture.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

typedef struct {
    test_thread_gate_t *gate;
    unsigned identity;
    size_t assertions;
} worker_t;

static size_t saved_precision;

static bool setup_case(void)
{
    saved_precision = num_get_default_prec_bits();
    return true;
}

static bool teardown_case(void)
{
    return test_assert_true(!num_set_default_prec_bits(saved_precision), __FILE__, __LINE__,
            "restore original numerical precision");
}

TEST_FIXTURE_SETUP(setup_case);
TEST_FIXTURE_TEARDOWN(teardown_case);

static void *run(void *context)
{
    worker_t *worker = context;
    NUM_SCOPE(scope);
    number_t real = num_create_from_double(1.75), imaginary = num_create_from_double(-0.25);
    bool constructed = !num_set_prec_bits(&real, 128) && !num_set_prec_bits(&imaginary, 128);
    number_t source = num_create_from_parts(real, imaginary);
    bool ok = scope && constructed && num_is_valid(source);
    int started = test_thread_gate_wait(worker->gate);
    ok = ok && started == 1;
    static number_t (*const functions[])(number_t) = {num_floor, num_ceil, num_round};
    for (unsigned iteration = 0; ok && iteration < 1000; ++iteration) {
        unsigned operation = (worker->identity + iteration) % 3;
        number_t result = functions[operation](source);
        number_t r = num_real_part(result), i = num_imag_part(result);
        ok = num_is_valid(result) && num_is_valid(r) && num_is_valid(i);
        if (ok) {
            double a = num_to_double(r), b = num_to_double(i);
            ok = a == (operation ? 2 : 1) && b == (operation ? 0 : -1) &&
                 (!operation || signbit(b)) && num_get_prec_bits(r) == 128 && num_get_prec_bits(i) == 128 &&
                 num_component_display(result, false) == NUM_DISPLAY_EXACT &&
                 num_component_display(result, true) == NUM_DISPLAY_EXACT;
        }
        ++worker->assertions;
        num_destroy(&result);
        num_destroy(&r);
        num_destroy(&i);
    }
    return (void *)(uintptr_t)!ok;
}

static void first_use_publication(void)
{
    enum {workers = 8};
    TEST_ASSERT_TRUE(!num_set_default_prec_bits(128), "original concurrent source precision");
    test_thread_gate_t *gate = test_thread_gate_new();
    TEST_ASSERT_TRUE(gate != NULL, "coordinated first-use start gate");
    pthread_t threads[workers];
    worker_t states[workers];
    unsigned created = 0;
    while (created < workers) {
        states[created] = (worker_t){.gate = gate, .identity = created};
        if (pthread_create(threads + created, NULL, run, states + created))
            break;
        ++created;
    }
    bool released = test_thread_gate_release(gate, created, created != workers);
    bool ok = released && created == workers;
    size_t assertions = 0;
    for (unsigned i = 0; i < created; ++i) {
        void *result = NULL;
        bool joined = pthread_join(threads[i], &result) == 0;
        ok = joined && !result && states[i].assertions == 1000 && ok;
        assertions += states[i].assertions;
    }
    test_thread_gate_free(&gate);
    TEST_ASSERT_TRUE(ok && assertions == 8000, "all original concurrent rounding values and complete worker release");
}

static void *cancelled_worker(void *context)
{
    return (void *)(uintptr_t)(test_thread_gate_wait(context) != 0);
}

static void cancelled_partial_cohort(void)
{
    test_thread_gate_t *gate = test_thread_gate_new();
    TEST_ASSERT_TRUE(gate != NULL, "independent cancelled start gate");
    pthread_t threads[3];
    unsigned created = 0;
    while (created < sizeof(threads) / sizeof(*threads)) {
        if (pthread_create(threads + created, NULL, cancelled_worker, gate))
            break;
        ++created;
    }
    bool cancelled = test_thread_gate_release(gate, 8, true);
    bool ok = cancelled && created == 3;
    for (unsigned i = 0; i < created; ++i) {
        void *result = NULL;
        bool joined = pthread_join(threads[i], &result) == 0;
        ok = joined && !result && ok;
    }
    ok = test_thread_gate_wait(gate) == 0 && ok;
    test_thread_gate_free(&gate);
    TEST_ASSERT_TRUE(ok, "partial cohort joins safely even when workers arrive after cancellation");
}

/* First numerical publication precedes the independent partial-start cancellation regression. */
int tests_main(void)
{
    TEST_SECTION("Native simultaneous integral-rounding publication");
    TEST_RUN_IN_GROUP(first_use_publication, tests, "number,rounding,threads");
    TEST_RUN_IN_GROUP(cancelled_partial_cohort, tests, "number,threads,cancellation");
    return TEST_EXIT_CODE();
}
