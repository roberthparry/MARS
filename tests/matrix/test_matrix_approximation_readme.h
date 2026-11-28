/**
 * @file test_matrix_approximation_readme.h
 * @brief Private entry points for the documented Padé and Remez approximation programmes.
 *
 * The matrix suite runs these programmes after ordinary checks. They use public numeric and matrix APIs to
 * calculate coefficients, verify Taylor matching or alternating extrema, and check sampled errors. All owned
 * matrices and numbers are released locally. Applications use matrix-t.h rather than this test-only interface.
 */
#ifndef MARS_TEST_MATRIX_APPROXIMATION_README_H
#define MARS_TEST_MATRIX_APPROXIMATION_README_H

#if !defined(MARS_TEST_MATRIX_APPROXIMATION_README_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_TEST_MATRIX_APPROXIMATION_README_INTERNAL_ACCESS."
#endif

/**
 * @brief Run the exact complex Padé coefficient, Taylor matching and sampled accuracy README programme.
 * @return Nothing; reports calculation or output failures through the harness and prints documented output.
 * @note Takes no parameters or ownership. Releases local numbers and matrices before returning; run after
 * ordinary checks. The standalone README runner verifies the displayed fractions, sample value and error.
 */
void example_matrix_pade_approximation(void);

/**
 * @brief Run the Remez coefficient, alternating extrema and sampled minimax accuracy README programme.
 * @return Nothing; reports calculation or output failures through the harness and prints documented output.
 * @note Takes no parameters or ownership. Releases local numbers and matrices before returning; run after
 * ordinary checks. The standalone README runner verifies the coefficients, sample values and maximum error.
 */
void example_matrix_minimax_approximation(void);

#endif
