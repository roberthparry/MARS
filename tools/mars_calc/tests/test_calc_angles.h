/**
 * @file test_calc_angles.h
 * @brief Registration boundary for calculator angular-mode and sexagesimal presentation regressions.
 *
 * SQL owns DMS inputs and expected transcripts. Stateful fixtures check unchanged operands, copied values,
 * worker clones and isolated conventions. Register ordinary cases before every README example.
 */
#ifndef MARS_TEST_CALC_ANGLES_H
#define MARS_TEST_CALC_ANGLES_H

/** @brief Register ordinary angle and DMS checks. @return No value; the shared harness owns execution and reporting. */
void run_calc_angles_tests(void);

/** @brief Register the documented angular-mode example after all ordinary tests. @return No value. */
void run_calc_angles_readme_examples(void);

#endif
