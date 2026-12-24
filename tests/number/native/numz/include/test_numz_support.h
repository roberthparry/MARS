/**
 * @file test_numz_support.h
 * @brief Shared value construction for ordinary and arena-backed arithmetic regressions.
 *
 * The existing stateful fixtures run unchanged in separate processes. The
 * NUMBER2_TEST_ARENA environment setting selects a shared scratch arena;
 * numerical values and their expected GMP results remain identical.
 */
#pragma once

#include "number2-t.h"

/**
 * @brief Initialise this test process's optional shared arena.
 * @return true on success; false for an invalid environment setting or allocation failure.
 * @note Call once before constructing fixtures; release with test_numz_finish(). No global library state is used.
 */
bool test_numz_setup(void);

/**
 * @brief Allocate an independently owned zero using the selected scratch policy.
 * @return Owned numerical value, or NULL on allocation failure; release with num2_destroy().
 * @note Its arena reference, if present, is independent of this test process's setup reference.
 */
number2_t test_numz_new(void);

/**
 * @brief Verify that all fixture values and scopes were released, then release the setup arena reference.
 * @return true when no fixture references or live scopes remain, false otherwise.
 * @note All test values must have been released first. This performs no memory-tool invocation.
 */
bool test_numz_finish(void);
