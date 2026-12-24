/**
 * @file special_limits_reference.h
 * @brief Independent MPFR operation selection for persistent real mathematical-limit fixtures.
 *
 * Ordinary developer tests and benchmarks share real closed forms, never native result digits.
 * These references are linked only into developer executables. They cover real-axis limits rather
 * than supplying a general complex continuation; Number2's implementation does not include this header.
 */
#ifndef MARS_NUMBER2_TEST_SPECIAL_LIMITS_REFERENCE_H
#define MARS_NUMBER2_TEST_SPECIAL_LIMITS_REFERENCE_H

#include <mpfr.h>

/**
 * @brief Evaluate one independently specified real operation at the output's precision.
 * @param[out] output Required initialised caller-owned MPFR destination, retained by the caller.
 * @param source Borrowed initialised real source, unchanged unless it aliases output; never retained.
 * @param rounding MPFR_RNDN for every composite reference; direct MPFR entries also admit other modes.
 * @return MPFR's ternary status for direct entries, zero for completed compositions, or INT_MIN when
 * an independent inverse reference fails. Composite statuses do not certify general correct rounding;
 * callers compare separately widened results or exact endpoint expectations. Ordinary MPFR allocation
 * conventions apply; all temporaries are released and host mode remains unchanged. Independent calls
 * with disjoint outputs and immutable sources are reentrant.
 */
typedef int (*test_special_limit_fn)(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding);

/**
 * @brief Look up a real reference by persistent mathematical-family identity without a scan.
 * @param family Zero-based fixture identity: erf, erfc, inverse erf, inverse erfc, Ei, E1, Li,
 * normal CDF, normal PDF, normal log-PDF, normal PDF inverse, normal log-PDF inverse.
 * @return Borrowed permanent function pointer, or NULL for an unknown identity. No allocation,
 * ownership transfer, errno, precision-default or host-mode change occurs. The returned operation
 * follows test_special_limit_fn's contract. Immutable lookups and independent calls are reentrant.
 */
test_special_limit_fn test_special_limit_operation(unsigned family);

#endif
