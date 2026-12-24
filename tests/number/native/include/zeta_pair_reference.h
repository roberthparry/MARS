/**
 * @file zeta_pair_reference.h
 * @brief Persistent original-source fixtures and independent paired-zeta reference work.
 *
 * Developer tests and owning benchmarks share read-only catalogue loading and final result capture.
 * Real values use MPFR zeta and independent symmetric differences; complex controls use the
 * established implementation at two wider budgets. No reference engine enters Number2's archive.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/** @brief One owning catalogue fixture; release source with num2_destroy(). */
typedef struct {
    unsigned id; /**< Persistent identity. */
    size_t precision; /**< Requested final significant bits. */
    number2_t source; /**< Complete original real or Cartesian argument. */
    bool cartesian; /**< Whether explicit Cartesian storage is required. */
    bool domain_error; /**< Whether the real pole is expected to fail. */
} test_zeta_pair_fixture_t;

/**
 * @brief Load one persistent paired-zeta fixture without changing the catalogue.
 * @param id Existing positive fixture identity.
 * @param[out] fixture Required fresh destination, assigned only after successful construction.
 * @return True on success, false for catalogue or construction failure. Source is independently owned
 * and released with num2_destroy(); defaults change to the fixture budget and must be restored by the
 * caller. No source address escapes. Catalogue/default setup is serialised.
 */
bool test_zeta_pair_fixture_load(unsigned id, test_zeta_pair_fixture_t *fixture);

/**
 * @brief Capture stored candidate coordinates into an independent MPC destination.
 * @param source Borrowed live real or complex result, unchanged and never retained.
 * @param[out] output Initialised MPC destination whose precision selects final rounding.
 * @return True for successful finite captures, false otherwise; output may change on failure.
 * Exact and ordinary stored coordinates are copied independently. Defaults and sources are unchanged;
 * disjoint immutable captures are reentrant.
 */
bool test_zeta_pair_capture(number2_t source, mpc_ptr output);

/**
 * @brief Compute independently widened zeta and its analytic first derivative from original digits.
 * @param source Borrowed original exponent, unchanged and never retained; exact/named inputs regenerate.
 * @param guard Extra working bits for independently repeated reference evaluation.
 * @param[out] value Initialised MPC destination selecting final rounding, distinct from derivative.
 * @param[out] derivative Initialised MPC destination with the same final precision as value.
 * @return True for finite reference results, false for domain, conversion or resource failure. Real
 * derivatives use symmetric MPFR-zeta differences with a pole-scaled step; complex controls use the
 * established paired recurrence at an independent wider budget. Callers require two wider answers
 * to agree; this is an accuracy control rather than a universal error certificate. Outputs may change
 * on failure. Number defaults are restored; Number2 sources/defaults are unchanged. Serialise defaults.
 */
bool test_zeta_pair_reference(number2_t source, size_t guard, mpc_ptr value, mpc_ptr derivative);
