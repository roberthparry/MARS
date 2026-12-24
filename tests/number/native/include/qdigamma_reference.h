/**
 * @file qdigamma_reference.h
 * @brief Read-only q-digamma fixtures and independently widened real and Cartesian references.
 *
 * Tests and owning benchmarks share original-input loading without exposing native representations.
 * Reference work uses a different positive-argument Lambert series and independent MPFR operations.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>
#include <mpc.h>

#include "number2-t.h"

/** @brief Owning persistent real q-digamma pair; destroy each source with num2_destroy(). */
typedef struct {
    unsigned id; /**< Persistent identity. */
    size_t precision; /**< Final significant-bit budget. */
    number2_t source[2]; /**< Independent original base and argument owners. */
    bool cartesian[2]; /**< Explicit real-valued Cartesian source containers. */
    bool domain_error; /**< Whether a real-domain failure is expected. */
} test_qdigamma_fixture_t;

/**
 * @brief Read one original pair from the persistent local catalogue.
 * @param id Existing positive case identity.
 * @param[out] fixture Required fresh destination assigned only on success.
 * @return True on success, false on catalogue or input-construction failure. Sets the calling-thread
 * default to the fixture precision before constructing the pair; callers restore their prior default.
 * Destroy both sources with num2_destroy(). No database mutation occurs; setup is serialised.
 */
bool test_qdigamma_fixture_load(unsigned id, test_qdigamma_fixture_t *fixture);

/**
 * @brief Capture an original real source independently, preserving named pi/e identities.
 * @param source Borrowed real or real-valued Cartesian input, unchanged and never retained.
 * @param[out] output Initialised MPFR destination whose precision selects the capture budget.
 * @return True for successful capture, false for conversion failure; the output can change on failure.
 * Neither Number2 defaults nor sources change. Independent ordinary captures are reentrant.
 */
bool test_qdigamma_capture(number2_t source, mpfr_ptr output);

/**
 * @brief Compute an independently widened real q-digamma reference from original inputs.
 * @param sources Borrowed original base and argument, unchanged and never retained.
 * @param guard Additional significant bits for an independently repeated reference calculation.
 * @param[out] output Initialised MPFR destination receiving final nearest-even rounding.
 * @return True for finite converged reference work, false for domain, conversion or resource failure.
 * Positive arguments use a Lambert series distinct from the native geometric-power recurrence;
 * negative arguments use exact-source recurrence offsets. No Number2 defaults or inputs change.
 * Reference work is developer-only and independent calls are reentrant.
 */
bool test_qdigamma_reference(const number2_t sources[2], size_t guard, mpfr_ptr output);

/**
 * @brief Capture original Cartesian coordinates independently, preserving named component identities.
 * @param source Borrowed live real or Cartesian source, unchanged and never retained.
 * @param[out] output Initialised MPC destination selecting the capture precision.
 * @return True for finite captures, false for conversion failure; the output can change on failure.
 * No defaults, sources or host modes change; independent ordinary calls are reentrant.
 */
bool test_qdigamma_complex_capture(number2_t source, mpc_ptr output);

/**
 * @brief Compute independently widened real or complex q-digamma from original inputs.
 * @param sources Borrowed original base and argument, unchanged and never retained.
 * @param guard Non-zero extra significant bits for independent reference repetition.
 * @param[out] output Initialised MPC destination receiving final nearest-even coordinate roundings.
 * @return True for a converged finite result, false for domain, conversion or resource failure.
 * Complex work shifts the argument until a distinct Lambert series converges, then applies backward
 * recurrence. Real work uses the shared real reference. No Number2 defaults or sources change.
 * Reference-only independent calculations are reentrant and release all temporary reference owners.
 */
bool test_qdigamma_pair_reference(const number2_t sources[2], size_t guard, mpc_ptr output);
