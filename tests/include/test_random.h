/**
 * @file test_random.h
 * @brief Sequential scripted random-source fixtures for numeric regression tests.
 *
 * Numeric and expression tests wrap libsodium and native numerical sources using linker options. These helpers
 * borrow exact byte streams for endpoint and full-precision checks, then restore ordinary source calls. They
 * do not change libsodium's process-wide implementation. Never run competing fixtures or draws concurrently.
 */
#ifndef MARS_TEST_RANDOM_H
#define MARS_TEST_RANDOM_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Begin a scripted byte stream, replacing any previous numeric random fixture.
 * @param[in] bytes Borrowed stream; must remain valid until test_random_end(). NULL disables scripting.
 * @param size Number of available bytes, possibly zero for a fixture expecting no draws.
 * @return Nothing; resets consumption and initialisation-failure state. Calls must be sequential.
 */
void test_random_begin(const void *bytes, size_t size);

/**
 * @brief Select whether wrapped random-source initialisation fails in the active fixture.
 * @param fail True rejects libsodium and native numerical stream initialisation; false restores ordinary initialisation.
 * @return Nothing. Reset by test_random_begin() and test_random_end(); no ownership transfers.
 */
void test_random_fail_init(bool fail);

/**
 * @brief Stop scripting and restore ordinary libsodium calls.
 * @return Number of bytes consumed, or SIZE_MAX if a draw exceeded the supplied stream. A forced
 * initialisation failure consumes no bytes. The fixture releases its borrowed pointer without freeing it.
 */
size_t test_random_end(void);

#endif
