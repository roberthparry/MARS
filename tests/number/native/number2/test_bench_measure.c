/**
 * @file test_bench_measure.c
 * @brief Stateful timing-audit and enabled-engine rotation regressions for developer benchmarks.
 *
 * Explicit observations check outlier retention, unflagged medians and failure preservation. Recorded
 * callback batches check complete permutations and balanced first positions when engine slots are disabled.
 * Calibration may add arbitrary prefix batches; only the final nine measured batches are inspected.
 * The native MARS harness retains the original stateful audit sequence and reports audit and rotation
 * separately. These tests require neither a numerical oracle nor a Number2 numerical archive.
 */
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdio.h>

#include "test_harness.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static unsigned observed[64], observations;

static void record(void *context, unsigned engine, size_t repetitions)
{
    (void)context;
    (void)repetitions;
    observed[observations++ % 64] = engine;
}

static bool balanced(unsigned enabled, unsigned active)
{
    bench_measurements_t timings;
    observations = 0;
    if (!bench_measure(record, NULL, enabled, 1e-9, &timings) || observations < 9 * active)
        return false;
    unsigned start = observations - 9 * active, first[4] = {0};
    for (unsigned sample = 0; sample < 9; ++sample) {
        unsigned seen = 0;
        for (unsigned offset = 0; offset < active; ++offset) {
            unsigned engine = observed[(start + sample * active + offset) % 64];
            if (engine >= 4 || (seen & (1u << engine))) return false;
            seen |= 1u << engine;
            if (!offset) ++first[engine];
        }
        if (seen != enabled) return false;
    }
    for (unsigned engine = 0; engine < 4; ++engine)
        if ((enabled & (1u << engine)) && (first[engine] < 9 / active || first[engine] > (9 + active - 1) / active))
            return false;
    return true;
}

static void audit_observations(void)
{
    const double ordinary[] = {1, 1, 1, 1, 1, 1, 1, 1, 1};
    const double exceptional[] = {1, 1, 1, 2, 2, 2, 2, 2, 100};
    const double invalid[] = {1, 1, 1, 1, NAN, 1, 1, 1, 1};
    const double huge[] = {DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX, DBL_MAX};
    double median = -1;
    unsigned flags = 777;
    TEST_ASSERT_TRUE(bench_measure_audit(ordinary, &median, &flags) && median == 1 && !flags,
            "ordinary observations retain their unflagged median");
    TEST_ASSERT_TRUE(bench_measure_audit(exceptional, &median, &flags) && median == 2 && flags == 256,
            "the outlier remains flagged while the median excludes it");
    errno = 0;
    TEST_ASSERT_TRUE(!bench_measure_audit(invalid, &median, &flags) && errno == EINVAL && median == 2 && flags == 256,
            "invalid observations preserve both previous destinations");
    TEST_ASSERT_TRUE(bench_measure_audit(huge, &median, &flags) && median == DBL_MAX && !flags,
            "maximum finite observations avoid median overflow");
}

static void enabled_engine_rotation(void)
{
    TEST_ASSERT_TRUE(balanced(1, 1), "one enabled engine retains a complete rotation");
    TEST_ASSERT_TRUE(balanced(3, 2), "adjacent enabled engines retain balanced first positions");
    TEST_ASSERT_TRUE(balanced(9, 2), "separated enabled engines retain balanced first positions");
    TEST_ASSERT_TRUE(balanced(13, 3), "three enabled engines retain complete balanced permutations");
    TEST_ASSERT_TRUE(balanced(15, 4), "all four enabled engines retain complete balanced permutations");
}

/* Report stateful observation audits before checking sequential enabled-engine rotation. */
int tests_main(void)
{
    TEST_SECTION("Native benchmark observation audit and engine rotation");
    TEST_RUN_IN_GROUP(audit_observations, tests, "number2,benchmark,audit");
    TEST_RUN_IN_GROUP(enabled_engine_rotation, tests, "number2,benchmark,rotation");
    return TEST_EXIT_CODE();
}
