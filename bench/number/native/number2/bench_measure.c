/**
 * @file bench_measure.c
 * @brief Shared calibration and raw CPU/wall sampling for mathematical developer benchmarks.
 *
 * All enabled engines receive nine sequential samples in rotating order. Calibrated batches include
 * the callback's complete result lifetime. Source observations remain immutable during median calculation;
 * outlier assessment and reference-speed acceptance remain explicit responsibilities of each report.
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

static double seconds(clockid_t clock)
{
    struct timespec now;
    if (clock_gettime(clock, &now))
        return NAN;
    return now.tv_sec + now.tv_nsec * 1e-9;
}

/* Calibrate each enabled engine and rotate only those engines, without retaining their callback. */
bool bench_measure(bench_measure_run_t run, void *context, unsigned enabled, double minimum,
                    bench_measurements_t *observations)
{
    if (!run || !observations || !enabled || (enabled >> BENCH_MEASURE_ENGINES) ||
        !isfinite(minimum) || minimum <= 0 || minimum > 1) {
        errno = EINVAL;
        return false;
    }
    memset(observations, 0, sizeof(*observations));
    unsigned order[BENCH_MEASURE_ENGINES], active = 0;
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine) {
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            observations->cpu[engine][sample] = observations->wall[engine][sample] = NAN;
        if (!(enabled & (1u << engine)))
            continue;
        order[active++] = engine;
        size_t repetitions = 1;
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(context, engine, repetitions);
            double elapsed = seconds(CLOCK_PROCESS_CPUTIME_ID) - start;
            if (!isfinite(elapsed))
                return false;
            if (elapsed >= minimum)
                break;
            if (repetitions > SIZE_MAX / 2) {
                errno = EOVERFLOW;
                return false;
            }
            repetitions *= 2;
        }
        observations->repetitions[engine] = repetitions;
    }
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample) {
        for (unsigned offset = 0; offset < active; ++offset) {
            unsigned engine = order[(sample + offset) % active];
            size_t repetitions = observations->repetitions[engine];
            double cpu = seconds(CLOCK_PROCESS_CPUTIME_ID), wall = seconds(CLOCK_MONOTONIC);
            run(context, engine, repetitions);
            cpu = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu) / repetitions;
            wall = (seconds(CLOCK_MONOTONIC) - wall) / repetitions;
            if (!isfinite(cpu) || !isfinite(wall))
                return false;
            observations->cpu[engine][sample] = cpu;
            observations->wall[engine][sample] = wall;
        }
    }
    return true;
}

static int compare(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

/* Keep raw observations available for the independent sample and outlier audit. */
double bench_measure_median(const double observations[BENCH_MEASURE_SAMPLES])
{
    double ordered[BENCH_MEASURE_SAMPLES];
    memcpy(ordered, observations, sizeof(ordered));
    qsort(ordered, BENCH_MEASURE_SAMPLES, sizeof(*ordered), compare);
    return ordered[BENCH_MEASURE_SAMPLES / 2];
}

/* Preserve raw observations and publish their audit only after all inputs have been validated. */
bool bench_measure_audit(const double observations[BENCH_MEASURE_SAMPLES], double *median, unsigned *flags)
{
    if (!observations || !median || !flags) { errno = EINVAL; return false; }
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        if (!isfinite(observations[sample]) || observations[sample] < 0) { errno = EINVAL; return false; }
    double threshold = 1.5 * bench_measure_median(observations), retained[BENCH_MEASURE_SAMPLES];
    unsigned count = 0, excluded = 0;
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample) {
        if (observations[sample] > threshold)
            excluded |= 1u << sample;
        else
            retained[count++] = observations[sample];
    }
    qsort(retained, count, sizeof(*retained), compare);
    *median = count % 2 ? retained[count / 2] :
        retained[count / 2 - 1] + (retained[count / 2] - retained[count / 2 - 1]) / 2;
    *flags = excluded;
    return true;
}
