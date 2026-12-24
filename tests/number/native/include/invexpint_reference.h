/**
 * @file invexpint_reference.h
 * @brief Controlled independent MPFR oracle for inverse-integral developer checks.
 *
 * Only tests and timing setup consume this reference. Native candidate code must not link or call it.
 * Targets are immutable MPFR values; each invocation owns and releases its separate working state.
 */
#pragma once
#if !defined(MARS_NUMBER2_INVEXPINT_REFERENCE_ACCESS)
#error "Define MARS_NUMBER2_INVEXPINT_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

/**
 * @brief Independently solve the positive real Ei or E1 inverse using widened MPFR arithmetic.
 * @param[out] output Initialised requested-precision output, assigned only on success.
 * @param source Borrowed finite original target captured at the requested working budget, unchanged.
 * @param complement False selects Ei; true selects E1 and requires source>0.
 * @param working Independent reference precision, with at least512 guard bits beyond the eventual
 * comparison precision. A guarded composition may request its intermediate root at this whole budget.
 * @return true on positive finite approximate convergence, false otherwise; output remains unchanged
 * on failure. The correction allowance is256 working ulps, so this is not a correct-rounding promise
 * at working precision. Reduce only after guarded composition and require two widened budgets to agree.
 * Internal state is released before return. Independent calls are reentrant and no native candidate
 * state, defaults or host rounding modes are changed. Two budgets must agree before accepting an oracle.
 */
bool invexpint_reference(mpfr_ptr output, mpfr_srcptr source, bool complement, size_t working);
