/**
 * @file polynomial_internal.h
 * @brief Controlled coefficient kernels for numerical root solvers.
 *
 * Polynomial and equation implementations share these declaration-only operations on caller-owned coefficient spans.
 * No polynomial representation is exposed. Ordinary callers should use polynomial-t.h for ownership and validation.
 */
#if !defined(MARS_SHARED_POLYNOMIAL_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_SHARED_POLYNOMIAL_INTERNAL_ACCESS immediately before including polynomial_internal.h"
#endif
#ifndef MARS_SHARED_POLYNOMIAL_INTERNAL_H
#define MARS_SHARED_POLYNOMIAL_INTERNAL_H

#include <stdbool.h>
#include <stddef.h>

#include "number-t.h"

/**
 * @brief Evaluate a trusted finite ascending coefficient span, optionally with its derivative.
 * @param coefficients Borrowed finite coefficients; NULL allowed for count zero. No validation scan is performed.
 * @param count Coefficient count, including any leading zeros.
 * @param argument Borrowed finite argument.
 * @param value Optional initialised owned output, replaced even on failure; receives NaN when unsuccessful.
 * @param derivative Optional distinct initialised owned output, with the same ownership and failure policy.
 * @return True for finite outputs; false on arithmetic or active-computation failure. Invalid arguments set EINVAL
 * and preserve outputs. At least one output is required.
 * Output slots must not alias the span. Inputs may share underlying number values with output handles.
 */
bool polynomial_evaluate_coefficients(const number_t *coefficients, size_t count, number_t argument,
                                      number_t *value, number_t *derivative);

/**
 * @brief Divide a trusted finite coefficient span by x minus root.
 * @param coefficients Borrowed ascending coefficients, with count at least two.
 * @param count Coefficient count, including the leading term.
 * @param root Borrowed finite candidate root; an exact root is not required.
 * @param quotient Initialised owned output span of count minus one values; must not overlap coefficients.
 * @return True for a finite quotient; false on arithmetic or computation failure. Partial quotient entries are owned
 * by the caller on either outcome. The remainder is not computed. Concurrent mutation of spans is unsupported.
 */
bool polynomial_deflate_coefficients(const number_t *coefficients, size_t count, number_t root, number_t *quotient);

#endif
