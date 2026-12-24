/**
 * @file observation_fixtures.h
 * @brief Persistent public-API operands and independent expected numerical observations.
 *
 * Ordinary tests and developer benchmarks share immutable SQLite cases. Every loaded numerical
 * operand is independently owned; neither a database connection nor implementation storage escapes.
 * Fixture construction temporarily selects its recorded precision and restores the caller's default.
 * These serial test facilities never enter the numerical implementation archive.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "number2-t.h"

/** @brief Owning fixture with independently recorded scalar observations; initialise with zero. */
typedef struct {
    number2_t value; /**< Owned original value, released with test_observation_fixture_clear(). */
    unsigned id; /**< Persistent primary-key identity, unchanged by fixture loading. */
    size_t precision; /**< Recorded construction precision; exact inputs retain every digit. */
    long exponent; /**< Expected floor binary exponent, or zero for zero and non-real values. */
    short sign; /**< Expected numerical sign, or zero for zero and non-real values. */
    size_t bits; /**< Expected canonical floating significand length; zero for exact storage. */
    uint64_t mantissa; /**< Expected unsigned significand when has_mantissa is true. */
    bool has_mantissa; /**< Whether the unsigned significand query must succeed. */
    bool cartesian; /**< Whether the source retains an explicit complex container, including its real axis. */
    char name[96]; /**< Bounded descriptive fixture label, terminated within the array. */
} test_observation_fixture_t;

/**
 * @brief Read the next retained observation identity through its indexed primary key.
 * @param after Previous identity, or zero to begin; catalogue gaps are supported.
 * @param[out] id Required destination, assigned the next identity or zero at the end.
 * @return True after a successful read; false with EINVAL for an unavailable/malformed catalogue,
 * preserving id. All database resources expire before return; no catalogue is created or changed.
 * Independent read-only calls are reentrant.
 */
bool test_observation_fixture_next(unsigned after, unsigned *id);

/**
 * @brief Load one immutable observation case through ordinary public numerical constructors.
 * @param id Required existing case identity, looked up directly without enumerating other cases.
 * @param[out] fixture Required zero-initialised destination, assigned only after successful construction.
 * @return True on success; false with EINVAL for missing/malformed data or the numerical constructor's
 * allocation/range errno, preserving fixture. Release success with test_observation_fixture_clear().
 * No database connection or borrowed text escapes. Host mode and the original precision default are
 * retained; callers must serialise construction because it temporarily selects the fixture's precision.
 */
bool test_observation_fixture_load(unsigned id, test_observation_fixture_t *fixture);

/**
 * @brief Release a loaded operand and clear its fixture storage.
 * @param fixture Owned fixture, cleared fixture or NULL; shallow aliases must not be released twice.
 * @return Nothing. The operand and its borrowed views expire; other fixtures remain valid.
 */
void test_observation_fixture_clear(test_observation_fixture_t *fixture);
