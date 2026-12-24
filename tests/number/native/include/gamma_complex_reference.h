/**
 * @file gamma_complex_reference.h
 * @brief Independent complex Gamma references shared by local tests and owning benchmarks.
 *
 * MPC compositions use individually logged recurrence factors and MPFR zeta-derived Stirling terms.
 * No native Number2 coefficient or mathematical result contributes to the reference. Numerical source
 * interchange is borrowed from ordinary test support; this header exposes no implementation layouts.
 */
#ifndef MARS_NUMBER2_GAMMA_COMPLEX_REFERENCE_H
#define MARS_NUMBER2_GAMMA_COMPLEX_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/**
 * @brief Evaluate independently widened Gamma or analytic log-Gamma of an original Cartesian value.
 * @param source Borrowed genuinely non-real exact or ordinary finite value, unchanged and not retained.
 * @param logarithmic Select the continuous log-Gamma branch when true, otherwise its exponential.
 * @param guard Positive additional bits beyond the output's component precision, at most65536.
 * @param[out] output Initialised caller-owned MPC destination, assigned only after successful reference work.
 * @return True for a finite reference; false for unsupported named/non-real storage or range failure,
 * preserving output. Exact source bits are imported before work rounding. Negative-real recurrence
 * factors are logged individually, preserving branch turns independently of native reflection. The
 * recurrence is limited to100000 factors; all reference temporaries are released and immutable calls
 * with independent destinations are reentrant. This helper is never linked into the numerical archive.
 */
bool test_gamma_complex_reference(number2_t source, bool logarithmic, size_t guard, mpc_ptr output);

#endif
