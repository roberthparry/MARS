/**
 * @file lambert_sum_reference.h
 * @brief Independent original-source Lambert references shared by ordinary tests and owning timings.
 *
 * Developer executables alone consume this interface. The reference imports complete stored
 * coordinates and evaluates separate MPFR/MPC series or exact rational identities; candidate
 * coefficients and results never supply reference digits. Public implementation layouts stay hidden.
 */
#ifndef MARS_NUMBER2_TEST_LAMBERT_SUM_REFERENCE_H
#define MARS_NUMBER2_TEST_LAMBERT_SUM_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Evaluate a separate widened Lambert reference on the persistent fixture domain.
 * @param inputs Borrowed valid a,q,z handles, unchanged and never retained; their complete actual
 * stored coordinates are imported before reference arithmetic. Named non-exact identities are excluded.
 * @param weight Polynomial degree through64, unchanged.
 * @param order Integer polylogarithm order in[-32,32], unchanged.
 * @param count Finite count through100000, or SIZE_MAX for fixture bases of modulus at most1/2.
 * @param cartesian Whether a source has an explicit Cartesian container, preserving its cut bank.
 * @param extra At least256 reference bits beyond the final destinations; compare two independent budgets.
 * @param[out] real Required initialised caller-owned MPFR real destination, distinct from imaginary.
 * @param[out] imaginary Required initialised destination at the same final precision as real.
 * @return True assigning both finite final nearest-even components, false on failed source import,
 * unsupported series arguments or exhausted reference convergence. Temporary owners are released;
 * final destinations are assigned only on success. No native default or host-mode change occurs.
 * Exact zero/first negative orders and order one use separate algebraic/logarithmic identities;
 * other reference orders require their fixture disk. Independent immutable calls are reentrant.
 */
bool test_lambert_sum_reference(const number2_t inputs[3], unsigned weight, int order, size_t count,
                                bool cartesian, size_t extra, mpfr_ptr real, mpfr_ptr imaginary);

#endif
