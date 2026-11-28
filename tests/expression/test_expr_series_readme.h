/**
 * @file test_expr_series_readme.h
 * @brief Private entry points for the documented exact complex Taylor and Laurent programmes.
 *
 * The expression suite calls these programmes after ordinary regressions. They use public expression and number
 * APIs to calculate exact coefficients, release all owned values and check the documented approximation errors.
 * Applications use expression-t.h and number-t.h; this interface belongs only to the sequential test suite.
 */
#ifndef MARS_TEST_EXPR_SERIES_README_H
#define MARS_TEST_EXPR_SERIES_README_H

#if !defined(MARS_TEST_EXPR_SERIES_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_TEST_EXPR_SERIES_INTERNAL_ACCESS."
#endif

/**
 * @brief Run the complex Taylor coefficient and exact Horner evaluation README programme.
 * @return Nothing; reports calculation or output failure through the test harness and prints documented output.
 * @note Takes no parameters. All local numbers, expressions and bindings are released before returning.
 * Run after ordinary checks. The standalone README runner verifies the displayed coefficients and error.
 */
void example_expression_taylor_coefficients(void);

/**
 * @brief Run the exact Laurent coefficient and sampled annulus accuracy README programme.
 * @return Nothing; reports calculation or output failures through the test harness and prints documented output.
 * @note Takes no parameters or ownership. Releases all local numbers before returning; run after ordinary checks.
 * The standalone README runner verifies the displayed coefficients, sample value and maximum error.
 */
void example_expression_laurent_approximation(void);

#endif
