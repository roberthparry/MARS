/**
 * @file bench_numz_support.h
 * @brief Scratch-policy selection outside the integer benchmark timing intervals.
 *
 * The same public benchmark executable can measure independently owned result
 * workspace or an explicit shared arena. Input generation, operations, aliases,
 * calibration and paired-sample collection stay in the original drivers.
 */
#pragma once

#include "number2-t.h"

/**
 * @brief Initialise the benchmark's scratch policy from NUMBER2_BENCH_ARENA, accepting only unset, 0 or 1.
 * @return true on success, false for an invalid setting or arena allocation failure.
 * @note Call once before creating fixtures. The arena, when selected, is owned until bench_numz_finish().
 */
bool bench_numz_setup(void);

/**
 * @brief Allocate an independently owned zero under the selected benchmark scratch policy.
 * @return Owned value, or NULL on allocation failure; release with num2_destroy().
 * @note Construction and destruction remain outside timed arithmetic. Values share only temporary scratch.
 */
number2_t bench_numz_new(void);

/**
 * @brief Verify that fixtures released their arena references, report retained capacity, and release the arena.
 * @return Zero on success, one if a live fixture or scope remains.
 * @note Call only after every fixture value has been released; there are no retained resources on normal return.
 */
int bench_numz_finish(void);
