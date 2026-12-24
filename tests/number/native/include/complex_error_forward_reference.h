/**
 * @file complex_error_forward_reference.h
 * @brief Controlled test-only independent entire error-function reference for tail enclosures.
 *
 * The explicit fixture generator and isolated direct-tail tests share the alternating-series
 * oracle already used by inverse Newton continuation. No numerical implementation imports it.
 */
#pragma once
#if !defined(MARS_COMPLEX_ERROR_FORWARD_REFERENCE_ACCESS)
#error "Define MARS_COMPLEX_ERROR_FORWARD_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <mpc.h>

/**
 * @brief Evaluate an independent wider alternating error series with explicit cancellation headroom.
 * @param output Initialised MPC destination, changed only on success and owned by the caller.
 * @param input Borrowed finite MPC source, unchanged and never retained; coordinate magnitudes must not exceed256.
 * @param complement True for erfc, false for erf.
 * @param extra Additional independent work bits beyond the destination precision and argument guard.
 * @return True after converged evaluation and requested rounding, false for unsupported sources or
 * failed convergence. All temporary owners are cleared; independent calls are reentrant. Two restarted
 * evaluations at different extra precisions must agree before accepting a fixture's expected digits.
 */
bool complex_error_forward_reference(mpc_ptr output, mpc_srcptr input, bool complement, unsigned extra);
