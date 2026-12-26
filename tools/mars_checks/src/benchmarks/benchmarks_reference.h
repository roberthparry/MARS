/**
 * @file benchmarks_reference.h
 * @brief Optional direct-library measurements owned by the benchmark worker.
 *
 * Only the explicit comparison executable links GMP, MPFR and MPC. This private
 * declaration interface transfers borrowed public Number inputs without exposing
 * either library's storage. Ordinary Checks and MARS builds need no reference libraries.
 */
#ifndef MARS_BENCHMARK_REFERENCE_H
#define MARS_BENCHMARK_REFERENCE_H
#if !defined(MARS_BENCHMARK_REFERENCE_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_BENCHMARK_REFERENCE_INTERNAL_ACCESS immediately before this header."
#endif

#include <stdbool.h>
#include <stdint.h>

#include "number-t.h"

/** @brief Owning, worker-local direct-library inputs and operation selection. */
typedef struct _benchmark_reference_t benchmark_reference_t;

/**
 * @brief Name the independent library corresponding to a native measurement profile.
 * @param backend Borrowed non-null saved profile name.
 * @return Static GMP, MPFR or MPC spelling, or NULL for an unknown profile. Never free it.
 */
const char *benchmark_reference_library(const char *backend);

/**
 * @brief Obtain the linked reference library's runtime version.
 * @param backend Borrowed supported profile name.
 * @return Process-lifetime version text, or NULL for an unknown profile. No ownership transfer occurs.
 */
const char *benchmark_reference_version(const char *backend);

/**
 * @brief Capture identical native operands for a direct reference operation.
 * @param operation Borrowed canonical operation name.
 * @param backend Borrowed native profile identifier.
 * @param bits Requested output precision; zero for exact arithmetic.
 * @param inputs Borrowed array of arity live Number values; unchanged and never retained.
 * @param arity Operand count, from one through seven.
 * @return Worker-local owner released with benchmark_reference_free(), or NULL with ENOTSUP
 * for an unavailable comparator, EINVAL for incompatible operands, or allocation/conversion errors.
 * Source conversion is outside numerical timing. Independent owners permit independent calls.
 */
benchmark_reference_t *benchmark_reference_create(const char *operation, const char *backend, unsigned bits,
                                                  const number_t *inputs, unsigned arity);

/**
 * @brief Replace captured inputs after an explicitly changing-input sample.
 * @param reference Borrowed live worker owner.
 * @param inputs Borrowed array with the original operand count; never retained or changed.
 * @return True on success, false on conversion/domain failure. No timed work is performed.
 */
bool benchmark_reference_inputs(benchmark_reference_t *reference, const number_t *inputs);

/**
 * @brief Measure fresh reference outputs with disposal and validation outside the clock interval.
 * @param reference Borrowed live worker owner, unchanged apart from temporary library caches.
 * @param iterations Number of outputs, from one through 512.
 * @param duration Required destination receiving elapsed monotonic nanoseconds on success.
 * @return True for finite results and valid clock readings, false otherwise. All temporary outputs
 * are released before return. A shared owner must not be used concurrently.
 */
bool benchmark_reference_batch(benchmark_reference_t *reference, unsigned iterations, uint64_t *duration);

/**
 * @brief Independently check the reference result against the native value before timing.
 * @param reference Borrowed worker owner with the currently captured operands.
 * @param native_value Borrowed native result, never consumed or retained after return.
 * @return Zero for equal exact results or equal results rounded to the requested floating precision,
 * four for a numerical/sign/precision mismatch, or one for an evaluation/conversion failure.
 * This performs an untimed mathematical call. Cold workers invoke it in a disposable child so
 * validation cannot warm the measured parent's caches. Shared owners require serialisation.
 */
int benchmark_reference_verify(benchmark_reference_t *reference, number_t native_value);

/**
 * @brief Identify direct APIs or an explicitly labelled composition of library calls.
 * @param reference Borrowed live worker owner.
 * @return Static method description with process lifetime; never free it.
 */
const char *benchmark_reference_method(const benchmark_reference_t *reference);

/**
 * @brief Release all captured direct-library inputs and worker storage.
 * @param reference Owned worker, or NULL. Consumed and invalid after return.
 * @return Nothing. Does not consume the original Number operands or change precision defaults.
 */
void benchmark_reference_free(benchmark_reference_t *reference);

#endif
