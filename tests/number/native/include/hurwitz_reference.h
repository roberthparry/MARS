/**
 * @file hurwitz_reference.h
 * @brief Ordinary independent Hurwitz accuracy references shared by local tests and benchmarks.
 *
 * This test-support interface imports original values before established MPFR/MPC-based evaluations.
 * It exposes no implementation storage and never participates in the native numerical archive.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Evaluate one independently widened Hurwitz value or exponent derivative.
 * @param exponent Borrowed original exact, ordinary finite or named-pi exponent, unchanged and never retained.
 * @param shift Borrowed original exact, ordinary finite or named-pi shift, unchanged and never retained.
 * @param derivative Whether to compute the analytic derivative with respect to the exponent.
 * @param working Significant reference precision, wider than the caller's final destinations.
 * @param[out] real Initialised caller-owned reference destination for the final real coordinate.
 * @param[out] imaginary Initialised distinct reference destination for the final imaginary coordinate.
 * @return True after both nearest-even assignments, or false on input conversion or non-finite reference
 * failure. Temporary owners are released; no ownership transfers to either numerical implementation.
 * The established Number default changes during construction; callers restore it outside timed work
 * and serialise calls. Native defaults and original operands remain unchanged. Named pi regenerates
 * independently with MPFR; other named irrational constants are not admitted by this fixture helper.
 */
bool test_hurwitz_reference(number2_t exponent, number2_t shift, bool derivative,
                             size_t working, mpfr_ptr real, mpfr_ptr imaginary);

/**
 * @brief Evaluate an independently widened established positive-real inverse Hurwitz branch.
 * @param target Borrowed original real or real-valued Cartesian target of the selected branch's sign,
 * unchanged and never retained.
 * @param parameter Borrowed original fixed exponent or shift with the selected branch's real domain.
 * @param branch Zero recovers the Hurwitz exponent, one recovers its shift and two inverts the
 * Riemann-zeta derivative at a negative target. No native private selector is exposed or consumed.
 * @param working Significant reference budget, wider than both final destinations.
 * @param[out] real Initialised caller-owned destination for the final nearest-even real root.
 * @param[out] imaginary Initialised distinct caller-owned destination assigned positive zero on success.
 * @return True after both assignments, or false on invalid source conversion or a non-finite established
 * result. All temporary reference owners are released. Named pi regenerates independently with MPFR;
 * native defaults and sources stay unchanged. The established Number default may change, so callers
 * restore it outside timed work and serialise reference calls. No native numerical engine supplies digits.
 */
bool test_hurwitz_inverse_reference(number2_t target, number2_t parameter, unsigned branch,
                                     size_t working, mpfr_ptr real, mpfr_ptr imaginary);
