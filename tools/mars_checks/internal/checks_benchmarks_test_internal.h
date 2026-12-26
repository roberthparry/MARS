/**
 * @file checks_benchmarks_test_internal.h
 * @brief Declaration-only benchmark result fixtures for the owning application's tests.
 *
 * These test-only entries exercise the worker's numerical result checks and unary adapters
 * without exposing controller storage or dispatch unions. Normal application clients use
 * checks_benchmarks.h; these implementations are linked only into verification executables.
 */
#ifndef MARS_CHECKS_BENCHMARKS_TEST_INTERNAL_H
#define MARS_CHECKS_BENCHMARKS_TEST_INTERNAL_H
#if !defined(MARS_CHECKS_BENCHMARKS_TEST_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CHECKS_BENCHMARKS_TEST_INTERNAL_ACCESS immediately before this header."
#endif

#include <stdbool.h>

#include "number-t.h"

/**
 * @brief Check one borrowed result using the worker's ordinary precision and exactness rules.
 * @param value Borrowed numerical result; unchanged and never retained.
 * @param bits Requested floating precision, or zero for an exact profile.
 * @param exact Whether the profile requires exact storage.
 * @param integer Whether an exact profile requires an integer rather than a fraction.
 * @return Zero when admitted, three for insufficient floating precision, or one for an invalid,
 * non-finite or incompatible exact result. No ownership is transferred and no timings are recorded.
 * This test-only operation is synchronous and does not change the caller's precision default.
 */
int checks_benchmarks_test_number_result(number_t value, unsigned bits, bool exact, bool integer);

/**
 * @brief Evaluate a registered unary Number adapter for an independent result assertion.
 * @param name Borrowed NUL-terminated operation name, valid throughout this call.
 * @param argument Borrowed operand, unchanged and never retained.
 * @return Owned result released with num_destroy(), or invalid for an unknown/non-unary operation,
 * invalid input or numerical/allocation failure. errno follows the operation, or EINVAL for a bad name.
 * Calling-thread numerical scopes apply; this test-only entry does not alter their lifetime rules.
 */
number_t checks_benchmarks_test_unary(const char *name, number_t argument);

#endif
