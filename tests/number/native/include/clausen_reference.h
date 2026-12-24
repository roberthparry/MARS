/**
 * @file clausen_reference.h
 * @brief Controlled independent real Clausen reference for local accuracy and owning benchmarks.
 *
 * Only developer tests and benchmarks consume this reference. Directed source capture and an
 * independently summed even-zeta expansion provide final rounding windows; native coefficients,
 * work budgets and acceptance decisions are not reused. Public callers use number2-t.h.
 */
#pragma once
#if !defined(MARS_NUMBER2_CLAUSEN_REFERENCE_ACCESS)
#error "Define MARS_NUMBER2_CLAUSEN_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Independently round a finite real order-two Clausen fixture.
 * @param source Borrowed scalar original, unchanged and never retained. Named pi, twice pi,
 * pi/2 and pi/3 use independent MPFR definitions rather than captured native digits.
 * @param extra Independent guard budget of at least128 bits, added to twice the result precision
 * and the positive source exponent for numerical reduction. Unsupported excessive work declines.
 * @param[out] output Initialised caller-owned MPFR destination, assigned only on certified success.
 * @return True when independent widened error endpoints agree at output precision; false on an
 * unsupported source, ambiguous endpoint or numerical/allocation error. No native Clausen call or
 * cache participates. Temporary reference storage is released; immutable fixtures are reentrant.
 */
bool test_clausen2_reference(number2_t source, size_t extra, mpfr_ptr output);

/**
 * @brief Independently round a non-real principal order-two Clausen fixture.
 * @param real Borrowed original real coordinate, unchanged and never retained; the real reference's
 * named pi-family definitions are supported. Non-real points on exact vertical cuts are excluded.
 * @param imaginary Borrowed non-zero ordinary/exact real ordinate, unchanged and never retained.
 * @param extra Independent guard budget of at least128 bits, added beyond twice the output precision
 * and positive source-exponent allowances. Severe component cancellation can require a wider request.
 * @param[out] output_real Initialised caller-owned MPFR real destination, changed on certified success.
 * @param[out] output_imaginary Distinct initialised imaginary destination at the same precision.
 * @return True when independently bounded MPC power/zeta sums round to common component endpoints;
 * false on unsupported sources, cuts or unresolved rounding. No native mathematical work, coefficient
 * or acceptance decision supplies reference digits. All reference scratch is released; immutable
 * fixtures and independent destinations permit reentrant calls outside timed numerical operations.
 */
bool test_clausen2_complex_reference(number2_t real, number2_t imaginary, size_t extra,
                                     mpfr_ptr output_real, mpfr_ptr output_imaginary);

/**
 * @brief Independently round the increasing real inverse Clausen branch using forward rounding-cell signs.
 * @param source Borrowed ordinary/exact real target, or named ln(2)/Catalan/Euler constant, unchanged.
 * @param extra Independent reference guard budget from128 through65536, beyond twice the output precision.
 * @param[out] output Initialised MPFR destination of at most16000 significant bits, assigned only on success.
 * @return True when separately bounded even-zeta sums prove both exact output-cell boundaries lie
 * around the selected root in[0,pi/3]; false on invalid domains, allocation failure or unresolved
 * capture/domain/rounding. Zero selects positive zero. No native Clausen/inverse value, coefficient,
 * root proposal or acceptance budget supplies reference digits. All scratch is released; independent
 * immutable fixture calls are reentrant and belong outside competitive timing intervals.
 */
bool test_clausen2_inverse_reference(number2_t source, size_t extra, mpfr_ptr output);

/**
 * @brief Independently enclose a selected inverse Clausen fixture inside the injective complex strip.
 * @param real Borrowed positive ordinary/exact real target, or one of the real inverse reference's
 * supported named constants, unchanged and never retained.
 * @param imaginary Borrowed non-zero real target coordinate with the same capture support.
 * @param extra Independent initial guard bits from128 through65536. General MPC work uses twice the
 * output precision plus this budget; near-axis directed root/slope work refines independently up to16000 bits.
 * @param[out] output_real Initialised required MPFR destination of at most16000 significant bits.
 * @param[out] output_imaginary Distinct required destination at the same significant precision.
 * @return True after independently enclosed direct-zeta MPC sums prove an inverse disk and both
 * component roundings; false on unsupported domains, allocation failure or unresolved convergence/
 * enclosures. Both destinations remain unchanged on failure. No native mathematical function,
 * cache, trial or output supplies reference digits. All reference scratch is released; immutable
 * fixture calls with independent destinations are reentrant and remain outside competitive timing.
 */
bool test_clausen2_complex_inverse_reference(number2_t real, number2_t imaginary, size_t extra,
                                             mpfr_ptr output_real, mpfr_ptr output_imaginary);
