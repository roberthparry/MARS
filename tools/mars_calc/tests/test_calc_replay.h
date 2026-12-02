/**
 * @file test_calc_replay.h
 * @brief Register numeric replay, persisted provenance and calculation-boundary regressions.
 *
 * The ordinary headless calculator suite calls these checks before README examples. SQL owns numerical
 * references; stateful C fixtures exercise transactions, frozen draws, mode changes and native session files.
 */
#ifndef MARS_TEST_CALC_REPLAY_H
#define MARS_TEST_CALC_REPLAY_H

/**
 * @brief Run precision replay and session ownership regressions in the shared test harness.
 * @return Nothing; failures are recorded by the harness. Temporary controllers and session files are released.
 */
void run_calc_replay_tests(void);

/**
 * @brief Run the calculator guide's precision-replay example after all ordinary tests.
 * @return Nothing; prints and checks the documented before/after numerical output, releasing all owned values.
 */
void run_calc_replay_readme_examples(void);

#endif
