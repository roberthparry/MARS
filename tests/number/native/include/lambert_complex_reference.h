/**
 * @file lambert_complex_reference.h
 * @brief Controlled independent Picard reference for the bounded complex principal Lambert germ.
 *
 * Differential tests and benchmarks share this reference-only MPC implementation. Its contraction
 * bound and independent component endpoints establish reference rounding; no function in this header
 * is linked into the numerical library or supplies a native seed, coefficient or acceptance decision.
 */
#pragma once
#if !defined(MARS_NUMBER2_LAMBERT_COMPLEX_REFERENCE_ACCESS)
#error "Define MARS_NUMBER2_LAMBERT_COMPLEX_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

/**
 * @brief Enclose the unique bounded principal root through residual-certified Picard/Aitken work.
 * @param output Caller-initialised MPC destination whose component precision specifies final rounding.
 * @param source Borrowed finite source with coordinate magnitudes at most one eighth; unchanged.
 * @param working Significant work bits, at least the output precision plus64; no default is changed.
 * @return True after both exact dyadic interval endpoints round to the same output components, false
 * for invalid bounds, unresolved rounding or an exhausted work limit. Output is unchanged on failure.
 * Caller retains MPC storage; scratch is cleared before return. Explicit nearest-even MPC/MPFR modes
 * are used, and independent caller-owned destinations permit reentrant calls. This is reference work.
 */
bool lambert_complex_reference(mpc_ptr output, mpc_srcptr source, size_t working);
