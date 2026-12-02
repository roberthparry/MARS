/**
 * @file test_calc_replay_model.h
 * @brief Register independent state-machine checks for calculator replay and register operations.
 *
 * A small integer-only reference model owns its own stack and bounded Undo history. It checks long mixed
 * action sequences without depending on the controller's replay representation or numerical parser.
 */
#ifndef MARS_TEST_CALC_REPLAY_MODEL_H
#define MARS_TEST_CALC_REPLAY_MODEL_H

/**
 * @brief Run deterministic mixed-operation sequences against an independent stack/register model.
 * @return Nothing; failures are recorded by the harness and every controller is released before returning.
 */
void run_calc_replay_model_tests(void);

#endif
