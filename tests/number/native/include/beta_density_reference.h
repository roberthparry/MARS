/**
 * @file beta_density_reference.h
 * @brief Independent real and principal complex beta-density references for local Number2 checks.
 *
 * Developer executables share this reference composition, which captures exact source fractions and
 * ordinary stored dyadics independently, and generates selected named constants with MPFR. It is
 * never linked into Number2's numerical archive. Callers own every source and reference destination.
 */
#ifndef MARS_NUMBER2_BETA_DENSITY_REFERENCE_H
#define MARS_NUMBER2_BETA_DENSITY_REFERENCE_H

#include <mpfr.h>
#include <mpc.h>

#include "number2-t.h"

/**
 * @brief Evaluate an independently widened real beta density or log density.
 * @param sources Three borrowed original real-only values in x, a, b order, unchanged and never retained.
 * Exact fractions, ordinary dyadics and the selected pi, e and ln(2) identities are supported.
 * @param logarithmic True for the natural logarithm of the density, false for its positive exponential.
 * @param guard Additional MPFR working bits beyond output precision; exact shape widths also contribute.
 * @param[out] output Initialised caller-owned MPFR destination, assigned with nearest-even rounding on success.
 * @return True for a finite reference with0<x<1 and positive shapes; false on invalid/domain/range failure,
 * preserving output. No native mathematical result or coefficient contributes to the expected answer.
 * Immutable calls and distinct destinations are reentrant; MPFR's calling-thread cache policy is unchanged.
 */
bool test_beta_density_reference(const number2_t sources[3], bool logarithmic, size_t guard, mpfr_ptr output);

/**
 * @brief Compose a complex density independently from principal MPC logarithms and exact-original Beta.
 * @param sources Borrowed finite original x,a,b sequence, unchanged and never retained; at least one
 * shape is genuinely non-real. Exact fractions and ordinary dyadics are supported, but named inputs decline.
 * @param logarithmic Select the analytic unreduced logarithmic sum, otherwise its exponential.
 * @param guard Positive additional precision; original component widths also enlarge the calculation.
 * @param[out] output Initialised caller-owned MPC destination, assigned with nearest-even rounding on success.
 * @return True for a finite reference, false for unsupported names, non-removable endpoints, poles or
 * finite-resource/interchange failure, preserving output. Unit-shape endpoint identities and conjugate
 * midpoint identities are established from independent original rational components. No native result
 * or coefficient supplies the expected mathematics. Temporaries are released, defaults and sources are
 * unchanged, and immutable inputs with independent destinations permit concurrent calls.
 */
bool test_beta_density_complex_reference(const number2_t sources[3], bool logarithmic,
                                          size_t guard, mpc_ptr output);

#endif
