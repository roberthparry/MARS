/**
 * @file test_calc_guide.h
 * @brief Register the Marscalc user guide's executable worked examples.
 *
 * The calculator test executable calls this after ordinary checks and the other README examples. Each
 * fixture releases its calculator and owned strings; no GUI, preferences or user desktop files are used.
 */
#ifndef MARS_TEST_CALC_GUIDE_H
#define MARS_TEST_CALC_GUIDE_H

/**
 * @brief Register the user guide's native calculator examples after ordinary tests.
 * @return No value; the shared harness owns execution, selection and reporting, and fixtures release their values.
 */
void run_calc_guide_readme_examples(void);

#endif
