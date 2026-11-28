/**
 * @file test_qcomplex_readme.h
 * @brief Private entry points for documented complex approximation programmes.
 *
 * The qcomplex suite calls these examples after its ordinary regressions. The programmes calculate Chebyshev,
 * Fourier, Hermite and Laguerre coefficients, reuse them for evaluation and check stated accuracy thresholds.
 * Their arrays are local and their owned coefficients are released before returning. Applications use the
 * public numeric APIs rather than this test-only interface; no approximation or shared cache persists.
 */
#ifndef MARS_TEST_QCOMPLEX_README_H
#define MARS_TEST_QCOMPLEX_README_H

#if !defined(MARS_TEST_QCOMPLEX_README_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_TEST_QCOMPLEX_README_INTERNAL_ACCESS."
#endif

/**
 * @brief Run the sampled complex Chebyshev coefficient and Clenshaw evaluation README programme.
 * @return Nothing; reports calculation or output failure through the harness and prints documented results.
 * @note Takes no parameters or ownership. Uses local fixed-size arrays; run after ordinary checks.
 * The standalone README runner verifies coefficients, sample values and the observed grid error.
 */
void example_qcomplex_chebyshev_approximation(void);

/**
 * @brief Run the exact Fourier coefficient and periodic complex approximation README programme.
 * @return Nothing; reports calculation or output failures through the harness and prints documented output.
 * @note Takes no parameters or ownership. Releases local numbers before returning; run after ordinary checks.
 * The standalone README runner verifies the displayed coefficients and sampled maximum error.
 */
void example_qcomplex_fourier_approximation(void);

/**
 * @brief Run the exact Hermite weight and oscillatory complex approximation README programme.
 * @return Nothing; reports calculation or output failures through the harness and prints documented output.
 * @note Takes no parameters or ownership. Releases local numbers before returning; run after ordinary checks.
 * The standalone README runner verifies the coefficients, sample values and maximum error on the stated interval.
 */
void example_qcomplex_hermite_approximation(void);

/**
 * @brief Run the exact Laguerre coefficient and decaying complex approximation README programme.
 * @return Nothing; reports calculation or output failures through the harness and prints documented output.
 * @note Takes no parameters or ownership. Releases local numbers before returning; run after ordinary checks.
 * The standalone README runner verifies the coefficients, sample values and maximum error on the stated interval.
 */
void example_qcomplex_laguerre_approximation(void);

#endif
