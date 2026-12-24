/**
 * @file bessel_fixture.h
 * @brief Original cylinder operands shared by native tests and optional reference benchmarks.
 *
 * Read-only indexed catalogue access constructs owning public numerical values without reference
 * libraries. Exact inputs, finite captured coordinates and explicit Cartesian containers retain
 * their original policies. Loading changes the calling thread's selected numerical precision;
 * consumers restore their previous default when their test or benchmark fixture ends.
 */
#ifndef MARS_TEST_BESSEL_FIXTURE_H
#define MARS_TEST_BESSEL_FIXTURE_H

#include <stdbool.h>
#include <stddef.h>

#include "number2-t.h"

/** @brief Owning original operands and numerical policy for one persistent cylinder case. */
typedef struct {
    unsigned id; /**< Stable persistent case identity. */
    unsigned family; /**< Direct family index: J,I,H,L,Y,K from zero through five. */
    size_t precision; /**< Original requested significant bits. */
    number2_t order; /**< Independent original order, released with num2_destroy(). */
    number2_t argument; /**< Independent original argument, released with num2_destroy(). */
    bool modified; /**< True selects the modified member I, L or K. */
    bool struve; /**< True selects Struve H/L. */
    bool cartesian; /**< True requires a Cartesian result container. */
    bool order_cartesian; /**< True when the order has an explicit imaginary component. */
    bool argument_cartesian; /**< True when the argument has an explicit imaginary component. */
    bool domain_error; /**< True expects an invalid result with EDOM. */
} bessel_fixture_t;

/**
 * @brief Load an indexed original case from the persistent read-only test catalogue.
 * @param id Positive persistent identity.
 * @param[out] fixture Required fresh zero-initialised destination; owns two operands on success.
 * @return True on success; false after releasing partial owners on input, catalogue or construction failure.
 * The selected Number2 precision changes to the recorded budget; callers restore their previous default.
 * No catalogue is created or changed, and no row address escapes. Release both operands with
 * num2_destroy(). Independent calls may use separate fixtures; shared default changes are serialised.
 * NUMBER2_BESSEL_NATIVE_FIXTURE may select an existing catalogue; otherwise tests/tests.db is read.
 */
bool test_bessel_fixture_load(unsigned id, bessel_fixture_t *fixture);

#endif
