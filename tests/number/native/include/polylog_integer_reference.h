/**
 * @file polylog_integer_reference.h
 * @brief Independent original-source integer polylogarithm references for ordinary developer checks.
 *
 * Tests and benchmarks share forward power sums, closed endpoint identities and widened established
 * continuation. These reference facilities are never linked into the numerical implementation archive.
 */
#ifndef MARS_NUMBER2_POLYLOG_INTEGER_REFERENCE_H
#define MARS_NUMBER2_POLYLOG_INTEGER_REFERENCE_H
#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Evaluate an independently widened integer polylogarithm or Legendre chi reference.
 * @param[out] real Initialised caller-owned MPFR destination, selecting final significant bits.
 * @param[out] imaginary Distinct destination with the same precision as real.
 * @param source Borrowed original Number2 source; every ordinary bit is imported before evaluation.
 * @param order Non-negative integer order within the supported fixture catalogue.
 * @param chi True for Legendre chi, false for the ordinary polylogarithm.
 * @param cartesian True retains an explicit imaginary zero cut bank, false selects scalar conventions.
 * @param extra At least256 additional reference bits; compare two budgets before accepting a point.
 * @return True assigning two finite rounded components, false preserving outputs after invalid input
 * or reference failure. Small disks use independent ascending MPC sums, exact endpoints MPFR zeta,
 * and other arguments independently widened established continuation. Reference defaults are restored,
 * all temporary owners released; callers serialise default changes. Never use this in candidate work.
 */
bool test_polylog_integer_reference(mpfr_ptr real, mpfr_ptr imaginary, number2_t source, unsigned order,
                                    bool chi, bool cartesian, size_t extra);
#endif
