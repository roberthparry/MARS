/**
 * @file invsinc_reference.h
 * @brief Independent root reference for inverse-sinc developer tests and benchmarks.
 *
 * Reference-only consumers pass reconstructed original MPFR targets. The candidate implementation
 * never includes this header or obtains root digits, iteration data or acceptance decisions from it.
 */
#pragma once
#if !defined(MARS_NUMBER2_INVSINC_REFERENCE_ACCESS)
#error "Define MARS_NUMBER2_INVSINC_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

/**
 * @brief Independently solve the decreasing normalised-sinc branch on [0,1].
 * @param[out] output Initialised destination, rounded to its existing precision only after convergence.
 * @param source Borrowed MPFR target in [0,1], unchanged and never retained.
 * @param working Reference precision with at least512 guards beyond the eventual result budget.
 * @param cancellation Extra bits reserved for cancellation in a target's distance from one.
 * @return True for a converged reference root; false for invalid targets or exhausted256 iterations.
 * Native MPFR sinpi/cospi supply value and slope at the widened precision. Caller-supplied cancellation
 * guards compensate the small-root subtraction. Only this developer code links reference libraries;
 * all temporaries are released, source/default precision is unchanged and disjoint calls are reentrant.
 */
bool invsinc_reference(mpfr_ptr output, mpfr_srcptr source, size_t working, size_t cancellation);
