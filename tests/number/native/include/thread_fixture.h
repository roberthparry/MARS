/**
 * @file thread_fixture.h
 * @brief Ordinary test support for coordinated first-use workers and partial startup cancellation.
 *
 * A one-shot owning gate waits until every successfully created worker has arrived before releasing
 * a cohort. Partial thread creation can instead cancel immediately, including workers which have not
 * reached the gate. Callers own worker creation, result collection and joins; the helper neither runs
 * numerical work nor calls the test harness from worker threads. It uses no allocation interception.
 */
#ifndef MARS_TEST_THREAD_FIXTURE_H
#define MARS_TEST_THREAD_FIXTURE_H

#include <stdbool.h>
#include <stddef.h>

/** @brief Owning one-shot start gate; its synchronisation state is private to the test-support implementation. */
typedef struct _test_thread_gate_t test_thread_gate_t;

/**
 * @brief Create a closed start gate for one ordinary worker cohort.
 * @return Independent owner released with test_thread_gate_free(), or NULL with ENOMEM or a pthread
 * initialisation error in errno. No worker is created or numerical policy changed. Independent gates
 * may be created concurrently; publish the returned address before starting its workers.
 */
test_thread_gate_t *test_thread_gate_new(void);

/**
 * @brief Record one worker's arrival and wait for the controller's release or cancellation.
 * @param gate Borrowed live gate, unchanged in ownership, kept alive until this call and all peer waits return.
 * @return One for normal release, zero for cancellation, or minus one with EINVAL or a pthread error
 * in errno. Each worker calls once. Concurrent waits and one controlling release are supported;
 * no numerical work or test-harness assertions occur inside the helper.
 */
int test_thread_gate_wait(test_thread_gate_t *gate);

/**
 * @brief Release an arrived cohort, or cancel a partially created cohort without waiting for missing workers.
 * @param gate Borrowed live gate, unchanged in ownership; NULL fails with EINVAL.
 * @param participants Number of successfully created workers expected to arrive for a normal release.
 * @param cancel True opens a cancelled gate immediately, including for workers arriving later.
 * @return True after opening and broadcasting; false with EINVAL or a pthread error in errno. A failed
 * controller wait cancels and opens the gate before reporting the error. Join every created worker before freeing
 * the gate. One controller may call again to cancel during fixture cleanup; worker waits may run concurrently.
 */
bool test_thread_gate_release(test_thread_gate_t *gate, size_t participants, bool cancel);

/**
 * @brief Release a gate after every created worker has been joined and no gate call remains active.
 * @param[in,out] gate Required address of the owning pointer, set to NULL; NULL addresses and owners are harmless.
 * @return No value. The caller must establish that the gate is unused and unlocked before release.
 * All borrowed addresses expire. No numerical state is changed; independent gate releases are reentrant.
 */
void test_thread_gate_free(test_thread_gate_t **gate);

#endif
