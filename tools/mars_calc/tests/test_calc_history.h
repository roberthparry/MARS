/**
 * @file test_calc_history.h
 * @brief Register stateful calculator transaction-history regressions before README examples.
 *
 * These executable fixtures exercise mode transitions, independent workers, memory, replay precision,
 * cancellation, bounded history and session persistence without exposing controller layouts.
 */
#ifndef MARS_TEST_CALC_HISTORY_H
#define MARS_TEST_CALC_HISTORY_H

/**
 * @brief Run Undo/Redo ownership and mode-independent transaction checks sequentially.
 * @return Nothing; assertions are recorded by the shared harness. All temporary controllers and files are released.
 */
void run_calc_history_tests(void);

#endif
