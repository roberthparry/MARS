/**
 * @file lambert_w_reference.h
 * @brief Controlled independent high-precision roots shared by Lambert tests and benchmarks.
 *
 * Reference executables link this MPFR implementation; production numerical code never includes
 * it. Callers supply immutable targets, separate output storage and independent guard budgets.
 */
#pragma once
#if !defined(MARS_NUMBER2_LAMBERT_REFERENCE_ACCESS)
#error "Define MARS_NUMBER2_LAMBERT_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

/**
 * @brief Refine one real Lambert root using independent widened-MPFR Halley corrections.
 * @param[out] output Initialised destination, rounded to its existing precision only after convergence.
 * @param source Borrowed immutable target in the selected finite real domain, never retained.
 * @param lower False for W0, true for W-1; exact branch points and non-finite endpoints are excluded.
 * @param working Explicit guarded significant work precision, greater than cancellation+64.
 * @param cancellation Extra guard loss allowed near the branch point, established by the fixture.
 * @return True on convergence, false for an invalid real domain or failed finite iteration. The
 * destination changes only on success. Scratch is locally initialised and cleared; no storage
 * escapes, defaults remain unchanged and independent source/destination pairs are reentrant.
 */
bool lambert_w_reference(mpfr_ptr output, mpfr_srcptr source, bool lower, size_t working, size_t cancellation);
