/**
 * @file hypergeometric_reference.h
 * @brief Persistent hypergeometric fixtures and independent reference calculations for local checks.
 *
 * Ordinary tests and developer benchmarks share read-only SQLite fixtures, public owning operands and
 * widened MPC reference calculations. This test-support interface exposes no numerical implementation
 * layout. Databases are synchronised explicitly from their maintained SQL and survive make clean.
 */
#ifndef MARS_NUMBER2_TEST_HYPERGEOMETRIC_REFERENCE_H
#define MARS_NUMBER2_TEST_HYPERGEOMETRIC_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/** @brief Owning test operands; initialise with zero and release with test_pfq_fixture_clear(). */
typedef struct {
    number2_t upper[8]; /**< Owned bounded fixture upper parameters, valid through upper_count. */
    number2_t lower[8]; /**< Owned bounded fixture lower parameters, valid through lower_count. */
    number2_t argument; /**< Owned original argument, including its stored precision/container. */
    number2_t expected; /**< Optional independently specified exact value, otherwise invalid. */
    size_t upper_count; /**< Number of populated upper entries, no more than eight. */
    size_t lower_count; /**< Number of populated lower entries, no more than eight. */
    unsigned identity; /**< Direct reference-policy index, not an implementation dispatch tag. */
    char name[96]; /**< Bounded descriptive fixture label, terminated within the array. */
} test_pfq_fixture_t;

/**
 * @brief Load one persistent SQL fixture through public numerical construction.
 * @param id Required existing fixture identity, never created or renumbered by this call.
 * @param stored Capture every scalar at precision bits as an ordinary finite dyadic when true.
 * @param precision Positive stored-source precision; exact mode retains rational source digits.
 * @param[out] fixture Required zero-initialised owning destination, assigned only after successful loading.
 * @return True on success, false after a missing database/identity, malformed row or allocation failure,
 * preserving fixture. No database or defaults are changed. Release with test_pfq_fixture_clear(); distinct
 * destinations and immutable fixture databases permit independent calls.
 */
bool test_pfq_fixture_load(unsigned id, bool stored, size_t precision, test_pfq_fixture_t *fixture);

/**
 * @brief Read the next persistent fixture identity through its indexed primary key.
 * @param after Last visited identity, or zero to begin; gaps and retained historical identities are allowed.
 * @param[out] id Required destination, assigned the next identity or zero at the end of the catalogue.
 * @return True after a successful read, false for an unavailable database, invalid row or allocation failure,
 * leaving id unchanged. No catalogue is created or changed; all database resources expire before return.
 * Independent calls over the immutable fixture database are reentrant.
 */
bool test_pfq_fixture_next(unsigned after, unsigned *id);

/**
 * @brief Release all public operands held by a fixture and reset its storage.
 * @param fixture Owning fixture, cleared fixture or NULL; shallow aliases must not be released separately.
 * @return Nothing. All borrowed operand views expire; no database handle is retained by a loaded fixture.
 */
void test_pfq_fixture_clear(test_pfq_fixture_t *fixture);

/**
 * @brief Export original public Cartesian coordinates without evaluating a mathematical function.
 * @param value Borrowed live finite real or Cartesian handle, unchanged and never retained.
 * @param[out] result Required initialised MPC destination, independently owned by the caller.
 * @return True after import, false for unsupported input or construction failure. Exact fractions round
 * independently at the destination precision; stored dyadics retain all source bits before rounding.
 * Inputs and defaults remain unchanged; callers retain and clear result with mpc_clear().
 */
bool test_pfq_export(number2_t value, mpc_ptr result);

/**
 * @brief Independently evaluate the fixture using closed identities or a widened MPC defining series.
 * @param fixture Borrowed loaded fixture, unchanged and never retained.
 * @param extra Additional reference bits beyond result precision, at least128.
 * @param[out] result Required initialised MPC destination at the final requested precision.
 * @return True after convergence, false for invalid fixture, allocation failure or exhausted reference
 * work, preserving result. No Number2 mathematical function supplies expected digits. Reference owners
 * are released before return; independent inputs/destinations permit concurrent use outside timed work.
 */
bool test_pfq_reference(const test_pfq_fixture_t *fixture, size_t extra, mpc_ptr result);

#endif
