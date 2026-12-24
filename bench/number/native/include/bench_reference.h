/**
 * @file bench_reference.h
 * @brief Shared reference-speed acceptance rule for numerical developer benchmarks.
 *
 * The candidate may take at most 1.01 times the reference duration. This interface shares
 * that rule without exposing numerical layouts or making it part of the public numerical API. Timings
 * from different ownership contracts remain separate; benchmark callers retain every observation.
 */
#pragma once

#include <math.h>
#include <stdbool.h>

/**
 * @brief Check whether a positive candidate duration stays within the reference-time tolerance.
 * @param candidate Measured candidate time per operation, in the same units and contract as reference.
 * @param reference Measured positive reference time per operation.
 * @return True when candidate time is at most 1.01 times reference time; false for a miss or invalid times.
 * No allocation or state change occurs; the rule never adjusts or discards recorded measurements.
 */
static inline bool bench_reference_pass(double candidate, double reference) {
    return isfinite(candidate) && isfinite(reference) && candidate > 0.0 && reference > 0.0 && candidate / reference <= 1.01;
}
