/**
 * @file test_numeric_reference.h
 * @brief Ordinary reusable numerical reference support for local Number2 tests and benchmarks.
 *
 * These fixture bridges and exact reference calculations are linked only into developer executables,
 * never the numerical archive. GMP/MPFR references remain independent of Number2's implementation.
 * No private implementation layout is exposed and callers own every fixture and reference destination.
 */
#ifndef MARS_NUMBER2_TEST_NUMERIC_REFERENCE_H
#define MARS_NUMBER2_TEST_NUMERIC_REFERENCE_H

#include <gmp.h>
#include <mpfr.h>
#include <stdint.h>

#include "number2-t.h"

/**
 * @brief Determine the exact decimal order of a non-zero canonical rational fixture.
 * @param source Borrowed non-zero initialised rational, unchanged and never retained.
 * @return floor(log10(abs(source))), computed by integer digit lengths and corrected exact power
 * comparisons. The fixture's numerator/denominator decimal lengths must fit long, and constructing
 * their corresponding powers must fit the developer process's resources. GMP's ordinary allocation
 * failure policy applies. No Number2 mathematics, default or host-mode changes occur; independent
 * immutable calls are reentrant and all reference temporaries are released before return.
 */
long test_decimal_rounding_order(mpq_srcptr source);

/**
 * @brief Compute decimal quantisation by exact rational quotient/remainder arithmetic.
 * @param[out] output Initialised caller-owned rational destination; may alias source.
 * @param source Borrowed canonical rational, unchanged unless output aliases it; never retained.
 * @param significant True to count significant digits, false for fixed decimal places.
 * @param parameter Positive digit count through UINT_MAX, or signed places within the C-int range.
 * @return No value. The exact answer uses halves away from zero and no intermediate floating values.
 * Zero remains rational zero; binary zero signs and final floating capture belong to the caller.
 * Dyadic unchanged/zero bounds settle extreme counts without huge powers. Other requested output
 * sizes must fit the developer process; GMP's allocation-failure policy applies. Sources, Number2
 * defaults and host mode are untouched; independent destinations and immutable sources are reentrant.
 */
void test_decimal_rounding_reference(mpq_ptr output, mpq_srcptr source, bool significant, int64_t parameter);

/**
 * @brief Capture an exact rational reference as an independently owned Number2 fixture.
 * @param value Borrowed initialised canonical reference, unchanged and never retained.
 * @return Number2 owner released with num2_destroy(), or invalid with EINVAL/ENOMEM/EOVERFLOW.
 * Construction uses public exact integer parsing and division, not floating conversion. Calls are reentrant.
 */
number2_t test_num2_from_q(mpq_srcptr value);

/**
 * @brief Capture every bit of a finite MPFR reference as an independently owned Number2 fixture.
 * @param value Borrowed initialised finite reference, unchanged and never retained.
 * @return Number2 owner at the same precision and dyadic value, released with num2_destroy(), or invalid
 * with EDOM/EINVAL/ENOMEM/EOVERFLOW. Signed zero survives; no reference storage escapes. Calls are reentrant.
 */
number2_t test_num2_from_mpfr(mpfr_srcptr value);

/**
 * @brief Export a real Number2 fixture's exact stored value through public integer/fraction APIs.
 * @param value Borrowed live scalar real fixture, unchanged and never retained. Project complex storage
 * to a real component first, even when its imaginary value is zero.
 * @param[out] output Initialised GMP destination, changed only on success and owned by the caller.
 * @return True on success; false with an input, allocation or conversion error. Temporary owners are
 * released on either outcome. No reference operation computes the candidate's result. Calls are reentrant.
 */
bool test_num2_to_q(number2_t value, mpq_ptr output);

/**
 * @brief Read a stored ordinary finite result into a compact independent MPFR destination.
 * @param value Borrowed live scalar floating result, unchanged and never retained. Exact values,
 * complex storage and named immortal constants are rejected; materialise them explicitly first.
 * @param[out] output Initialised caller-owned MPFR destination at the desired reference precision.
 * @return True after nearest-even assignment; false with EINVAL/EDOM/ENOMEM/EOVERFLOW leaves output
 * unchanged. Only the stored significand words are imported; its binary scale stays separate, so huge
 * exponents never expand into a large exact integer or rational. This copies representation only and
 * does not compute or refine the candidate's mathematical result. Independent calls are reentrant.
 */
bool test_num2_to_mpfr(number2_t value, mpfr_ptr output);

/**
 * @brief Copy an exact scalar or ordinary finite floating result to an independent MPFR destination.
 * @param value Borrowed live scalar fixture, unchanged and never retained. Complex storage and
 * named non-exact constants are rejected; extract or materialise their components explicitly first.
 * @param[out] output Initialised caller-owned MPFR destination at the desired reference precision.
 * @return True after nearest-even assignment; false with EINVAL/EDOM/ENOMEM/EOVERFLOW leaves output
 * unchanged. Exact integers and fractions use an independently imported rational; ordinary floats
 * keep the compact significand/exponent path of test_num2_to_mpfr(). Temporary reference storage is
 * released on every outcome. No reference operation recomputes the candidate's mathematical result.
 * Separate output destinations and immutable sources permit independent concurrent calls.
 */
bool test_num2_real_to_mpfr(number2_t value, mpfr_ptr output);

/**
 * @brief Observe a finite real result's actual stored or named materialisation in an MPFR destination.
 * @param value Borrowed live exact or floating real result, unchanged and never retained.
 * @param[out] output Initialised caller-owned MPFR destination, assigned only on success using nearest-even rounding.
 * @return True on successful observation, false with EINVAL/EDOM/ENOMEM/EOVERFLOW, preserving output.
 * Ordinary named snapshots expose their stored digits; permanent named descriptors materialise at
 * their effective precision. Exact values use independent rational interchange. This observes the
 * candidate result rather than supplying an independent mathematical reference. No mathematical
 * function is recomputed, no source is consumed, and defaults/host mode remain unchanged. Reference
 * allocations follow the ordinary GMP/MPFR failure conventions; independent calls are reentrant.
 */
bool test_num2_snapshot_to_mpfr(number2_t value, mpfr_ptr output);

/**
 * @brief Enclose an exact scalar or ordinary finite stored value in directed MPFR destinations.
 * @param value Borrowed live real fixture, unchanged and never retained. Complex and named non-exact
 * storage are rejected; use independent constant definitions for named-value reference calculations.
 * @param[out] lower Initialised caller-owned lower-bound destination, distinct from upper.
 * @param[out] upper Initialised caller-owned upper-bound destination; its precision may differ.
 * @return True after RNDD/RNDU capture, false with an input, allocation or exponent error, preserving
 * both destinations. Every stored source bit is imported before rounding, including source precision
 * above either destination precision. Floating exponents stay compact; exact values use an independent
 * rational import. No mathematical candidate result is recomputed. Immutable calls are reentrant.
 */
bool test_num2_real_enclose_mpfr(number2_t value, mpfr_ptr lower, mpfr_ptr upper);

/**
 * @brief Evaluate one polynomial using an independent exact complex rational reference.
 * @param[out] real_output Initialised caller-owned real destination, distinct from imaginary_output.
 * @param[out] imaginary_output Initialised caller-owned imaginary destination.
 * @param real_input Borrowed initialised rational real coordinate, unchanged until results are assigned.
 * @param imaginary_input Borrowed initialised rational imaginary coordinate, with the same lifetime.
 * @param degree Non-negative degree, bounded by the caller's fixture resources.
 * @param family Zero for first-kind Chebyshev, one for second-kind Chebyshev, two for physicists' Hermite,
 * or three for the finite harmonic power sum. Orthogonal families use three-term recurrences; harmonic
 * work advances powers and sums terms, independently of the implementation's backward Horner evaluation.
 * @return Nothing. Output may alias input after evaluation; no reference storage is retained. GMP allocation
 * follows its ordinary failure policy. Inputs and destinations must be valid; independent calls are reentrant.
 */
void test_polynomial_reference(mpq_ptr real_output, mpq_ptr imaginary_output,
                               mpq_srcptr real_input, mpq_srcptr imaginary_input, unsigned degree, unsigned family);

/**
 * @brief Evaluate an integral-order binomial with independent sequential exact Cartesian recurrence.
 * @param[out] real_output Initialised caller-owned real destination, distinct from imaginary_output.
 * @param[out] imaginary_output Initialised caller-owned imaginary destination.
 * @param real_input Borrowed canonical rational real coordinate, unchanged until final assignment.
 * @param imaginary_input Borrowed canonical rational imaginary coordinate with the same lifetime.
 * @param order Non-negative lower index, bounded by the caller's fixture resources.
 * @return Nothing. Inputs may alias outputs; all intermediate reference owners are released. The
 * recurrence multiplies and divides once per index, independently of the candidate's balanced product
 * and final division. No numerical reference enters the implementation archive. Calls are reentrant.
 */
void test_binomial_reference(mpq_ptr real_output, mpq_ptr imaginary_output,
                              mpq_srcptr real_input, mpq_srcptr imaginary_input, unsigned order);

/**
 * @brief Solve a positive-argument digamma-family inverse independently for tests and benchmarks.
 * @param[out] output Initialised caller-owned MPFR destination at the requested reference precision.
 * @param target Borrowed finite target; order one requires a positive target and order two a negative
 * target. May alias output, which is assigned only after the independent solve completes.
 * @param order Zero, one or two selects inverse digamma, trigamma or tetragamma respectively.
 * @param extra Additional MPFR bits beyond twice output precision; at least 512 is required.
 * @return True after convergence and assignment, false for invalid parameters, unsupported resource
 * sizes or failed convergence, leaving output unchanged. Symmetric differences of MPFR digamma
 * supply independent derivatives through order three. Call at two wider budgets and compare final
 * roundings; this reference is neither a candidate implementation nor a universal certificate.
 * No reference/source storage is retained; immutable inputs and distinct outputs permit concurrent calls.
 */
bool test_gamma_inverse_reference(mpfr_ptr output, mpfr_srcptr target, unsigned order, size_t extra);

/**
 * @brief Solve either positive inverse branch of Gamma or log Gamma independently for local checks.
 * @param[out] output Initialised caller-owned MPFR destination at the required result precision.
 * @param target Borrowed finite target, strictly positive for ordinary Gamma; may alias output.
 * @param lower True selects the decreasing branch below the positive digamma zero.
 * @param logarithmic True interprets target as log Gamma rather than Gamma.
 * @param extra Additional reference bits beyond twice output precision, at least 512.
 * @return True after convergence, false for an invalid domain, resource size or unresolved reference,
 * leaving output unchanged. MPFR log Gamma and digamma supply independent values and slopes; the
 * turning point is separately solved. Compare two wider budgets before accepting a fixture's rounding.
 * No reference owner or source is retained, and this developer-only routine never enters the library.
 */
bool test_gamma_branch_reference(mpfr_ptr output, mpfr_srcptr target, bool lower, bool logarithmic, size_t extra);

/**
 * @brief Solve increasing inverse factorial with an independent wider Gamma root and final shift.
 * @param[out] output Initialised caller-owned MPFR destination at the required final precision.
 * @param target Borrowed positive finite target, possibly aliasing output; never retained.
 * @param extra Additional Gamma-reference bits beyond twice its widened root precision, at least 512.
 * @return True after convergence and assignment, false for invalid parameters, resource limits or an
 * unresolved Gamma reference, leaving output unchanged. The reference subtracts one before final
 * rounding; exact factorial halfway fixtures should instead use their independently known integer.
 * Compare two wider budgets. No reference object enters the numerical implementation or escapes.
 */
bool test_factorial_inverse_reference(mpfr_ptr output, mpfr_srcptr target, size_t extra);

#endif
