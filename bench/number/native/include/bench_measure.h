/**
 * @file bench_measure.h
 * @brief Shared sequential CPU/wall sampling for the local numerical developer benchmarks.
 *
 * Benchmark executables provide an engine callback whose complete result lifetime remains inside its
 * timed batch. Calibration and nine rotating samples follow the same policy for every enabled engine.
 * Raw observations remain available; median calculation never rewrites samples or removes outliers.
 */
#pragma once
#if !defined(MARS_NUMBER2_BENCH_MEASURE_ACCESS)
#error "Define MARS_NUMBER2_BENCH_MEASURE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>

/** @brief Fixed measurement dimensions shared by the mathematical developer benchmarks. */
enum {
    BENCH_MEASURE_ENGINES = 4, /**< Candidate, established Number, owning reference and reused reference. */
    BENCH_MEASURE_SAMPLES = 9 /**< Rotating raw observations per enabled engine. */
};

/**
 * @brief Execute one complete owning or reused-output engine batch, without retaining temporary results.
 * @param context Borrowed benchmark fixture, valid for the complete measurement call.
 * @param engine Enabled engine index from zero through BENCH_MEASURE_ENGINES-1.
 * @param repetitions Positive operation count; creation/release inside each operation belong to its timing.
 * @return No value. The fixture owns its inputs and reused outputs; invalid numerical results must fail
 * the owning benchmark rather than yield timing samples. The callback is called sequentially and retained only
 * until bench_measure() returns; it must not start background work or mutate another engine's inputs.
 */
typedef void (*bench_measure_run_t)(void *context, unsigned engine, size_t repetitions);

/** @brief Raw calibrated observations; all arrays are caller-owned and independent of fixture lifetime. */
typedef struct {
    size_t repetitions[BENCH_MEASURE_ENGINES]; /**< Calibrated batch lengths; zero for disabled engines. */
    double cpu[BENCH_MEASURE_ENGINES][BENCH_MEASURE_SAMPLES]; /**< Raw CPU seconds per operation, or NaN. */
    double wall[BENCH_MEASURE_ENGINES][BENCH_MEASURE_SAMPLES]; /**< Raw elapsed seconds per operation, or NaN. */
} bench_measurements_t;

/**
 * @brief Calibrate and sample enabled engines sequentially using rotating engine order.
 * @param run Required batch callback, borrowed until return and never retained afterwards.
 * @param context Borrowed callback fixture, unchanged except for documented sink/reused-output state.
 * @param enabled Non-zero bit mask selecting the four engine indices; higher bits are invalid.
 * @param minimum Positive calibration CPU duration in seconds, at most one second.
 * @param[out] observations Required writable storage; populated on success, partial samples on failure are invalid.
 * @return True after all samples; false with EINVAL/EOVERFLOW or a clock error. Allocates nothing, starts
 * no threads and retains no addresses. Callers preserve raw samples and audit timing outliers separately.
 */
bool bench_measure(bench_measure_run_t run, void *context, unsigned enabled, double minimum,
                    bench_measurements_t *observations);

/**
 * @brief Calculate a median without modifying its nine raw source observations.
 * @param observations Borrowed array of BENCH_MEASURE_SAMPLES CPU or wall durations, unchanged.
 * @return Middle ordered value; no allocation, ownership transfer or state change occurs. Non-finite
 * disabled-engine observations propagate as NaN; independent disjoint calls are reentrant.
 */
double bench_measure_median(const double observations[BENCH_MEASURE_SAMPLES]);

/**
 * @brief Flag timings above 1.5 times their raw median and calculate the unflagged median.
 * @param observations Borrowed nine finite non-negative observations, never modified.
 * @param[out] median Required destination disjoint from observations, assigned their unflagged median.
 * @param[out] flags Required destination disjoint from observations, assigned their original-position bit mask.
 * @return True on success, or false with EINVAL for missing destinations or invalid observations, leaving
 * both destinations unchanged. The bounded nine-element audit allocates nothing, retains all raw timings,
 * changes no baselines and is reentrant. Audit CPU and wall clocks separately.
 */
bool bench_measure_audit(const double observations[BENCH_MEASURE_SAMPLES], double *median, unsigned *flags);
