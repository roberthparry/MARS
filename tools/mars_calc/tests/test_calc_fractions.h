/**
 * @file test_calc_fractions.h
 * @brief Register calculator fraction-reconstruction regressions and the matching guide example.
 *
 * Ordinary SQL-backed checks run before the README example. Fixtures verify precision boundaries,
 * repeating groups, denominator limits and preservation of the stored calculation in both entry modes.
 */
#ifndef MARS_TEST_CALC_FRACTIONS_H
#define MARS_TEST_CALC_FRACTIONS_H

/**
 * @brief Run data-driven fraction presentation and cancellation checks.
 * @return Nothing; assertions are reported through the shared harness. All temporary controllers and values
 * are released, and the calling thread's numerical precision is restored.
 */
void run_calc_fraction_tests(void);

/**
 * @brief Run the fraction-approximation example from the calculator guide after ordinary tests.
 * @return Nothing; prints and verifies the documented output and releases all temporary controllers and text.
 */
void readme_calculator_fraction_approximations(void);

#endif
