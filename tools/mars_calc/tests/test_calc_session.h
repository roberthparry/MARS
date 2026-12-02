/**
 * @file test_calc_session.h
 * @brief Register lossless calculator session, corruption and continuation regressions.
 *
 * Stateful fixtures use private temporary directories and restore numeric precision. They do not read or
 * overwrite the user's calculation, desktop configuration or session files.
 */
#ifndef MARS_TEST_CALC_SESSION_H
#define MARS_TEST_CALC_SESSION_H

/**
 * @brief Register SQL-authored numeric records and stateful close/reopen storage checks.
 * @return No value; assertions and timing are recorded by the shared harness. Fixtures release controllers,
 * strings and temporary files, preserve the caller's default precision, and run before README examples.
 */
void run_calc_session_tests(void);

#endif
