/**
 * @file numeric_fixture.h
 * @brief Shared native classification and complete-bit expectations for persisted numerical values.
 *
 * Ordinary numerical suites share canonical limit literals and complete-bit dyadic
 * comparisons. The helper owns no numerical values and needs no reference engine.
 * It keeps independent expected-word arithmetic separate from controlled inspection
 * of a candidate result. Optional reference utilities verify the stored expectations
 * independently of these checks.
 */
#ifndef MARS_TEST_NUMERIC_FIXTURE_H
#define MARS_TEST_NUMERIC_FIXTURE_H

#include <stdbool.h>
#include <stddef.h>

#include "number2-t.h"
#include "root_capture_fixture.h"

/** @brief Non-owning canonical scalar limit, with an exact finite value when applicable. */
typedef struct _test_limit_t {
    bool nan; /**< The expected result is indeterminate; its sign is immaterial. */
    bool infinite; /**< The expected result is an infinity with the recorded sign. */
    bool zero; /**< The expected result is zero with the recorded sign. */
    bool negative; /**< Sign required for every determinate result, including zero. */
    bool one; /**< The expected result has exact unit magnitude and the recorded sign. */
    bool two; /**< The expected result is exactly positive two. */
} test_limit_t;

/**
 * @brief Read one canonical persisted limit token without a numerical implementation.
 * @param text Borrowed NUL-terminated nan, inf, -inf, 0, -0, 1, -1 or 2 token, unchanged and never retained.
 * @param[out] value Required destination, assigned a complete non-owning expectation only on success.
 * @return True on success, preserving errno; false with EINVAL for NULL or unsupported text,
 * leaving the destination unchanged. No allocation or mutable shared state is used. Calls are reentrant.
 */
bool test_limit_parse(const char *text, test_limit_t *value);

/**
 * @brief Compare a borrowed public result with a persisted limit and its physical precision.
 * @param answer Borrowed numerical handle, unchanged and never retained or consumed.
 * @param expected Canonical expectation returned by test_limit_parse(), passed by value.
 * @param precision Required physical and effective significant-bit budget, greater than zero.
 * @return True only for a live answer with matching precision, classification, exact finite value
 * and determinate sign; false otherwise. No owner is produced. Sources, defaults and host mode
 * are unchanged. Immutable independent values permit reentrant use.
 */
bool test_limit_matches(number2_t answer, test_limit_t expected, size_t precision);

/**
 * @brief Compare every bit of a finite real result with a borrowed independent dyadic expectation.
 * @param value Borrowed live real result; invalid, non-real and exact-storage values are rejected.
 * @param precision Required physical and stored finite precision, greater than zero.
 * @param expected Borrowed expected words, binary scale and sign, valid throughout this call.
 * @return True only when both precision checks and the complete signed dyadic comparison agree;
 * false otherwise. No owner is returned, retained or consumed. Independent immutable calls are
 * reentrant; sources, numerical defaults and host mode are unchanged.
 */
bool test_numeric_dyadic_matches(number2_t value, size_t precision, test_root_dyadic_t expected);

#endif
