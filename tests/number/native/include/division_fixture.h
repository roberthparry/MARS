/**
 * @file division_fixture.h
 * @brief Independent exact numerator and analytic quotient fixtures for wide division tests.
 *
 * Ordinary finite-division tests and optional reference tools share a bounded fixture constructor.
 * It expands an exact quotient midpoint into shifted divisor words, applies a one-unit displacement
 * and derives the nearest-even answer directly from parity. Only ordinary unsigned C arithmetic is
 * used. No numerical implementation, precision policy, reference engine or mutable global state is
 * involved. Public numerical callers use number2-t.h rather than this test-support interface.
 */
#ifndef MARS_TEST_DIVISION_FIXTURE_H
#define MARS_TEST_DIVISION_FIXTURE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief Owning exact numerator and expected integer magnitude for one division-midpoint fixture. */
typedef struct _test_division_fixture_t {
    uint64_t *source_words; /**< Owned least-significant-first canonical numerator words. */
    size_t source_count; /**< Number of significant numerator words. */
    size_t source_bits; /**< Complete significant numerator bit count. */
    int64_t source_scale; /**< Removed trailing numerator bits, retained as an exact binary exponent. */
    uint64_t *expected_words; /**< Owned least-significant-first exact quotient magnitude. */
    size_t expected_count; /**< Significant expected quotient words; any leading carry is retained. */
} test_division_fixture_t;

/**
 * @brief Construct a midpoint neighbour for an odd divisor scaled by two.
 * @param divisor Borrowed positive odd least-significant-first magnitude, unchanged and never retained.
 * @param count Significant divisor word count, from one through 2,048; its final word must be nonzero.
 * @param precision Requested quotient budget, from two through 131,072 significant bits.
 * @param dense True selects a quotient just below two to precision; false selects one just above its half.
 * @param odd True selects an odd retained quotient; false selects its even neighbour.
 * @param offset Minus one, zero or plus one relative to the exact numerator midpoint.
 * @param[out] fixture Required cleared destination; owns both returned arrays on success.
 * @return True on success; false with EINVAL for invalid input or ENOMEM for allocation failure,
 * leaving the destination unchanged. Release success with test_division_fixture_clear(). No input
 * address is retained. Independent fixtures are reentrant; shared mutation requires serialisation.
 */
bool test_division_fixture_make(const uint64_t *divisor, size_t count, size_t precision,
        bool dense, bool odd, int offset, test_division_fixture_t *fixture);

/**
 * @brief Release owned division fixture arrays and clear their recorded views.
 * @param[in,out] fixture Owned or cleared fixture; NULL is harmless, and repeated release is harmless.
 * @return No value. Borrowed views expire on release. No allocation or numerical-policy changes occur.
 * Independent fixtures may be released concurrently; shared mutation requires serialisation.
 */
void test_division_fixture_clear(test_division_fixture_t *fixture);

#endif
