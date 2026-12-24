/**
 * @file beta_complex_reference.h
 * @brief Independent widened complex Beta references shared by ordinary tests and owning benchmarks.
 *
 * Original coordinate ratios form independent exact sums before existing MPC Gamma compositions.
 * Real-axis Gamma values and analytic logarithmic phase turns use MPFR directly. These developer
 * references are never linked into the numerical archive and expose no implementation layouts.
 */
#ifndef MARS_NUMBER2_BETA_COMPLEX_REFERENCE_H
#define MARS_NUMBER2_BETA_COMPLEX_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/**
 * @brief Calculate independently widened Beta or continuous log-Beta for original finite coordinates.
 * @param a Borrowed finite original argument, unchanged and never retained.
 * @param b Borrowed second original argument under the same lifetime rules.
 * @param logarithmic Select analytic log-Gamma composition instead of the Gamma quotient.
 * @param guard Additional reference bits, positive and no greater than65536.
 * @param[out] output Initialised caller-owned MPC destination, assigned only on success.
 * @return True for a finite supported reference, false for unhandled named sources, poles, resource
 * limits or interchange failure, preserving output. Original coordinate ratios and argument sums
 * are formed exactly before capture. Internal working precision is limited below65536 bits; Gamma
 * recurrence retains its separate100000-factor limit. Every temporary is released, sources/defaults
 * remain unchanged, and immutable calls with disjoint destinations are reentrant. This is developer
 * reference work, not a production numerical backend.
 */
bool test_beta_complex_reference(number2_t a, number2_t b, bool logarithmic, size_t guard, mpc_ptr output);

#endif
