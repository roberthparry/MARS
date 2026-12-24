/**
 * @file decimal_reference.h
 * @brief Ordinary test support for original-input decimal-scaling fixtures and independent references.
 *
 * Mathematical tests and complete-lifetime benchmarks share read-only catalogue loading and widened
 * MPFR/MPC calculations. No native implementation or private owner representation is exposed here.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/** @brief One owning original-input fixture, released by destroying source. */
typedef struct {
    unsigned id; /**< Persistent identity. */
    size_t precision; /**< Final significant-bit budget. */
    int exponent; /**< Signed decimal exponent, including INT_MIN. */
    bool cartesian; /**< Whether the source explicitly contains two coordinates. */
    number2_t source; /**< Independent num2_destroy() owner of the original operand. */
} test_decimal_fixture_t;

/**
 * @brief Load one persistent source without changing the catalogue.
 * @param id Existing non-zero case identity.
 * @param[out] fixture Required fresh destination, assigned only on successful construction.
 * @return True for an owning fixture, false on catalogue or construction failure. The helper sets
 * Number2's calling-thread default to the fixture precision before constructing the source; callers
 * restore their previous default. Release source with num2_destroy(). No source is retained globally.
 * Catalogue reads are independent, but callers serialise shared default-precision test setup.
 */
bool test_decimal_fixture_load(unsigned id, test_decimal_fixture_t *fixture);

/**
 * @brief Independently capture an original real/Cartesian source, retaining classes and named pi/e identities.
 * @param source Borrowed live real or Cartesian value, unchanged and never retained.
 * @param[out] output Required initialised MPC destination whose precision selects capture accuracy.
 * @return True for a finite or classified capture, false on conversion failure. The reference exponent window is
 * widened temporarily and restored; output may have an exponent beyond the caller's previous window.
 * No Number2 default or host rounding mode changes. Reference-library state requires serialised calls.
 */
bool test_decimal_capture(number2_t source, mpc_ptr output);

/**
 * @brief Compute an independently widened decimal product from the original source and integer exponent.
 * @param source Borrowed live real or Cartesian source, unchanged and never retained.
 * @param exponent Signed decimal exponent, including INT_MIN.
 * @param guard Non-zero extra working bits for independently repeated reference calculations.
 * @param[out] output Required initialised MPC destination, receiving its own nearest-even final rounding.
 * @return True for finite or classified reference coordinates, false on conversion, range or resource failure.
 * Reference powers of five and binary shifts use MPFR rather than native arithmetic. Its exponent
 * window is widened temporarily and restored; output can remain outside the earlier window. No
 * Number2 default, source or host-mode mutation occurs. Serialise reference-library state changes.
 */
bool test_decimal_reference(number2_t source, int exponent, size_t guard, mpc_ptr output);

/**
 * @brief Compare independent Cartesian captures, including NaNs, infinity signs and signed finite zeros.
 * @param actual Borrowed initialised MPC value, unchanged and never retained.
 * @param expected Borrowed initialised MPC reference, unchanged and never retained.
 * @return True when corresponding coordinates have identical numerical values or matching NaN classes;
 * finite zeros and infinities must also have matching signs. False for NULL arguments or any mismatch.
 * NaN payloads and signs are not compared. No allocation, precision, default or host-mode change occurs;
 * independent immutable calls are reentrant and caller-owned MPC lifetimes are unchanged.
 */
bool test_decimal_match(mpc_srcptr actual, mpc_srcptr expected);
