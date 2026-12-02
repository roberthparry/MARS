/**
 * @file test_number_dms.h
 * @brief Number-owned sexagesimal formatting checks and runnable documentation example entry points.
 */
#ifndef MARS_TEST_NUMBER_DMS_H
#define MARS_TEST_NUMBER_DMS_H

/** @brief Run SQL-backed DMS inputs and native lifetime checks. @return Nothing; restores precision and records assertions. */
void run_number_dms_tests(void);

/** @brief Run the number-guide DMS example after ordinary tests. @return Nothing; releases all temporary values. */
void example_number_dms(void);

#endif
