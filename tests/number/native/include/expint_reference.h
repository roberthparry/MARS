/**
 * @file expint_reference.h
 * @brief Independent widened MPC reference for isolated complex exponential-integral checks.
 *
 * This developer-only reference uses a forward entire series and the principal MPC logarithm.
 * It is never linked into a numerical implementation or used to supply native coefficients.
 */
#ifndef MARS_NUMBER2_TEST_EXPINT_REFERENCE_H
#define MARS_NUMBER2_TEST_EXPINT_REFERENCE_H

#include <stdbool.h>
#include <mpc.h>

/**
 * @brief Independently evaluate complex Ei at a wider precision before one final assignment.
 * @param[out] output Initialised caller-owned MPC result, allowed to alias input.
 * @param input Borrowed finite Cartesian input, unchanged until assignment and never retained.
 * @param extra Additional working bits beyond output precision, at least128.
 * @return True on convergence, false for invalid widening or the bounded iteration/resource domain.
 * Exact real axes use MPFR's principal real value and derivative-signed imaginary zero. Non-real
 * inputs use gamma+Log(z)+sum(z^k/(k*k!)). Compare two wider budgets before accepting a rounding.
 * Temporary reference owners are released; independent immutable calls are reentrant.
 */
bool expint_Ei_reference(mpc_ptr output, mpc_srcptr input, unsigned extra);

/**
 * @brief Evaluate independent widened E1 work for an existing complex reference destination.
 * @param[out] output Initialised MPC destination, rounded to its existing component precision.
 * @param input Borrowed immutable Cartesian source; every stored source bit is retained.
 * @param extra Additional reference bits, at least128, used only in this independent oracle.
 * @return True after convergence, false for a pole, an unsupported budget or iteration exhaustion.
 * Non-real arguments use the principal logarithm; exact real axes use real principal values and
 * derivative-signed imaginary zero. All temporaries are released and host/default state is unchanged;
 * callers retain ownership of both MPC objects and clear them independently.
 */
bool expint_E1_reference(mpc_ptr output, mpc_srcptr input, unsigned extra);

#endif
