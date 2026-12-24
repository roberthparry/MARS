/**
 * @file invexpint_complex_reference.h
 * @brief Independent widened MPC inverse-integral reference for ordinary developer checks.
 *
 * Tests and timing setup reconstruct original rational, named or stored Cartesian sources, then
 * solve with the separate MPC entire-series forward oracle. No reference code enters the library.
 */
#ifndef MARS_NUMBER2_TEST_INVEXPINT_COMPLEX_REFERENCE_H
#define MARS_NUMBER2_TEST_INVEXPINT_COMPLEX_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/**
 * @brief Independently reconstruct and solve a non-real positive-germ inverse-integral fixture.
 * @param source Borrowed finite Cartesian original, unchanged and never retained; E1 needs positive real part.
 * Exact fractions and ordinary stored values retain their complete meaning; named pi and Euler's constant
 * regenerate through independent MPFR constants. Other inexact named coordinates are unsupported.
 * @param family Zero selects inverse Ei, one inverse E1 and two inverse Li; other values fail.
 * @param guard Independent reference guard budget, at least256, added beyond twice output precision.
 * @param[out] output Initialised caller-owned MPC destination, changed only after reference convergence.
 * @return True on bounded convergence, false for invalid input, unsupported original identity or exhausted
 * resources, preserving output. Work also covers the target's tiny imaginary-coordinate exponent and is
 * capped at131072 bits. Forward values use the separate entire-series MPC oracle; slopes use MPC exp.
 * Compare two guard budgets before admitting a rounding. This developer reference is not a universal
 * rounding proof. All temporaries are released; defaults/host mode stay unchanged and calls are reentrant.
 */
bool test_invexpint_complex_reference(number2_t source, unsigned family, size_t guard, mpc_ptr output);

#endif
