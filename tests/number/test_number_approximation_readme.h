/**
 * @file test_number_approximation_readme.h
 * @brief Private entry point for the documented complex Legendre and Jacobi projection programme.
 *
 * The number suite runs this programme after ordinary checks. It calculates projection coefficients at guarded
 * precision, restores the previous precision and checks sampled errors using public numeric APIs. Applications
 * use number-t.h and qcomplex-t.h; this interface belongs only to the sequential regression suite.
 */
#ifndef MARS_TEST_NUMBER_APPROXIMATION_README_H
#define MARS_TEST_NUMBER_APPROXIMATION_README_H

#if !defined(MARS_TEST_NUMBER_APPROXIMATION_README_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_TEST_NUMBER_APPROXIMATION_README_INTERNAL_ACCESS."
#endif

/**
 * @brief Run the Legendre and Jacobi complex projection and sampled accuracy README programme.
 * @return Nothing; reports calculation or output failures through the harness and prints documented output.
 * @note Takes no parameters or ownership. Releases local numbers and restores the previous default precision
 * before returning. Run sequentially after ordinary checks; the standalone README runner verifies its output.
 */
void example_number_orthogonal_approximations(void);

#endif
