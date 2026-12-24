/**
 * @file bessel_half_reference.h
 * @brief Independent closed half-order cylinder identities for optional numerical references.
 *
 * Reference generators and benchmarks use MPFR/MPC directly. Ordinary native tests consume
 * their persisted answers instead. No Number2 value or implementation enters these formulas.
 */
#ifndef MARS_BESSEL_HALF_REFERENCE_H
#define MARS_BESSEL_HALF_REFERENCE_H

#include <stdbool.h>
#include <mpc.h>

/**
 * @brief Evaluate a principal closed half-order cylinder identity at the destination's working precision.
 * @param family Direct family index J,I,H,L,Y,K from zero through five.
 * @param twice_order Exact doubled order: plus/minus one or three for J/I/Y, minus three/minus one/one
 * for H/L, or an odd integer from minus33 through33 for K.
 * @param argument Required initialised finite MPC input, borrowed and unchanged; signed cut-bank zeros matter.
 * @param[out] output Required initialised MPC destination with equal component precisions, distinct from argument.
 * @return True for a finite reference result, false for unsupported dimensions, zero arguments or non-finite work.
 * Output is unspecified on failure. The caller widens and confirms final rounding independently; this is raw
 * reference work rather than a certified public cylinder implementation. All scratch is released before return;
 * globals and source values are unchanged, and independent destinations permit reentrant calls.
 */
bool bessel_half_reference(unsigned family, long twice_order, mpc_srcptr argument, mpc_ptr output);

#endif
