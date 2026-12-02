/**
 * @file test_calc_precision.h
 * @brief Register guarded calculator round trips and independent display-rounding checks.
 *
 * The ordinary calculator suite calls this before its README examples. SQL owns inputs, function sequences,
 * angle conventions and display precisions; executable checks retain native results and MPFR references.
 */
#ifndef MARS_TEST_CALC_PRECISION_H
#define MARS_TEST_CALC_PRECISION_H

/**
 * @brief Run SQL-backed real and complex round trips in both calculator entry modes.
 * @return Nothing; failures are recorded by the shared harness. Owns and releases all temporary values and controllers.
 */
void run_calc_precision_tests(void);

#endif
