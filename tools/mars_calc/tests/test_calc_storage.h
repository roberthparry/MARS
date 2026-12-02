/**
 * @file test_calc_storage.h
 * @brief Register staged-write fault injection and process-interruption tests for calculator sessions.
 *
 * These ordinary native tests use linker wrappers only in the headless test executable. Each crash fixture
 * owns its child process and temporary directory; production code has no fault-injection switches.
 */
#ifndef MARS_TEST_CALC_STORAGE_H
#define MARS_TEST_CALC_STORAGE_H

/**
 * @brief Run filesystem failure and interrupted-save checks before README examples.
 * @return Nothing; assertions are recorded by the shared harness. All child processes are reaped and files removed.
 */
void run_calc_storage_tests(void);

#endif
