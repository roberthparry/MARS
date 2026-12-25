/**
 * @file bench_original_values.h
 * @brief Controlled complete-source capture for benchmarks comparing native public numerical APIs.
 *
 * Benchmark programmes share one untimed original-input bridge. No representation or numerical
 * reference dependency enters the Number implementation; numerical callers use number-t.h.
 */
#pragma once
#if !defined(MARS_NUMBER_BENCH_ORIGINAL_ACCESS)
#error "Define MARS_NUMBER_BENCH_ORIGINAL_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>

#include "legacy_number-t.h"
#include "number-t.h"

/**
 * @brief Capture a complete native numerical input through the established public construction policy.
 * @param source Borrowed live exact, ordinary finite or Cartesian value, unchanged and never retained.
 * Shared named constants must be materialised explicitly before entry.
 * @param precision Requested original significant-bit budget, also selected for the established default.
 * Exact values retain every digit; public complex precision assignment may store an exact dyadic as
 * an ordinary point only after independent rational equality proves that no bit was lost. Non-dyadic
 * narrowing is rejected. Short ordinary inputs retain the native binary64/double-double policies.
 * @param cartesian True requires an explicit established complex container, including real-axis values.
 * @return Independent Number owner released with legacy_num_destroy(). Invalid construction or unequal source
 * coordinates abort this developer benchmark. No source address escapes, the Number default stays
 * unchanged and all setup must happen outside timing. Callers serialise precision defaults.
 */
legacy_number_t bench_number_from_number(number_t source, size_t precision, bool cartesian);

/**
 * @brief Attempt a complete-source reference capture without timing an incompatible public representation.
 * @param source Borrowed live exact, ordinary finite or Cartesian input, unchanged and never retained.
 * @param precision Requested original significant-bit budget, restored as the established default before return.
 * @param cartesian True requests an explicit complex container and independent coordinate verification.
 * @param[out] result Required fresh invalid destination; assigned an independent legacy_num_destroy() owner on success.
 * @return True after every original value is preserved exactly, including independently proved lossless
 * dyadic materialisation; false when established complex precision assignment cannot retain a source,
 * or an inexact named source or coordinate requires an explicit regenerating-constant policy.
 * Exact named constants retain their full integer or rational values and are accepted normally.
 * That unsupported comparison must be recorded as a diagnostic, never a timing win. Allocation,
 * extraction and invalid-fixture errors still abort this developer benchmark. All setup is untimed;
 * the Number default remains unchanged and callers serialise established defaults.
 */
bool bench_number_try_from_number(number_t source, size_t precision, bool cartesian, legacy_number_t *result);

/**
 * @brief Check whether two live benchmark results provide the same requested precision policy.
 * @param native Borrowed Number result, unchanged and never retained.
 * @param reference Borrowed Number result, unchanged and never retained.
 * @param precision Required stored significant-bit budget for inexact results.
 * @return True for two exact results, or two finite inexact results both stored at precision;
 * false for invalid, non-finite, mixed exact/inexact or differently budgeted results. Numerical
 * equality and original-input equivalence require separate checks. This untimed check allocates
 * nothing and does not change defaults; callers serialise mutations of either borrowed result.
 */
bool bench_result_precision_equal(number_t native, legacy_number_t reference, size_t precision);
