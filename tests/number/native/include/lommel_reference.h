/**
 * @file lommel_reference.h
 * @brief Independent original-input Lommel fixtures and widened MPC references for numerical checks.
 *
 * Tests and developer benchmarks share only owning public inputs and independent reference work.
 * The persistent catalogue is read-only during execution; fixture synchronisation remains explicit.
 */
#ifndef MARS_NUMBER2_LOMMEL_REFERENCE_H
#define MARS_NUMBER2_LOMMEL_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/** @brief Owning public operands and expected domain policy for one persistent Lommel case. */
typedef struct {
    unsigned id; /**< Stable catalogue identity. */
    size_t precision; /**< Requested significant bits and construction default. */
    number2_t source[3]; /**< Independent mu, nu and argument owners; release each with num2_destroy(). */
    bool cartesian[3]; /**< Original explicit Cartesian container policy for each operand. */
    bool domain_error; /**< True expects an invalid answer with EDOM. */
} lommel_fixture_t;

/**
 * @brief Load one original Lommel input triple from the existing read-only catalogue.
 * @param id Stable positive database identity.
 * @param[out] fixture Fresh zero-initialised required destination; owns all three operands on success.
 * @return True on success; false after releasing partial owners on invalid input, catalogue or construction failure.
 * The Number2 default changes to the fixture precision; callers restore it after use. No catalogue is created,
 * synchronised or changed. Release every operand with num2_destroy(); no row address escapes.
 */
bool test_lommel_fixture_load(unsigned id, lommel_fixture_t *fixture);

/**
 * @brief Capture an original public operand independently in an initialised MPC destination.
 * @param source Borrowed exact, ordinary dyadic or supported named operand, unchanged and never retained.
 * @param[out] output Required initialised destination; coordinates use its existing precision.
 * @return True for a finite capture; false on unsupported named identities or failed conversion.
 * Named pi and e regenerate through MPFR; exact rationals and ordinary dyadics preserve their original values.
 * Temporaries are released; defaults and source remain unchanged and independent destinations are reentrant.
 */
bool test_lommel_capture(number2_t source, mpc_ptr output);

/**
 * @brief Evaluate a separately widened principal lower-case Lommel s reference.
 * @param source Borrowed readable triple of original mu, nu and argument handles, unchanged and never retained.
 * @param guard Extra significant bits beyond output precision, from one through32768.
 * @param[out] output Required initialised MPC destination, changed only after a finite reference succeeds.
 * @return True on success; false on a denominator pole, undefined zero limit, failed capture or exhausted
 * work above131072 bits or50000 terms. MPC directly accumulates the inhomogeneous cylinder recurrence;
 * no native Lommel, hypergeometric, power or Gamma result enters its numerical work. Two different guards
 * independently establish final reference rounding before candidate evaluation. All temporaries are released;
 * source/default precision remains unchanged and independent destinations are reentrant.
 */
bool test_lommel_reference(const number2_t *source, size_t guard, mpc_ptr output);

#endif
