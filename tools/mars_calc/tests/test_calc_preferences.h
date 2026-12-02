/**
 * @file test_calc_preferences.h
 * @brief Registration boundary for calculator preference regressions.
 *
 * The calculator's sequential test executable registers these ordinary tests before README examples.
 * All filesystem fixtures are owned temporary trees; no host preference path or desktop settings are read.
 */
#ifndef MARS_TEST_CALC_PREFERENCES_H
#define MARS_TEST_CALC_PREFERENCES_H

/**
 * @brief Register SQL-driven preference parsing and isolated persistence/path-resolution checks.
 * @return No value; the shared harness owns selection, timing and reporting, and fixtures release their files.
 */
void run_calc_preferences_tests(void);

#endif
