/**
 * @file dms_reference.h
 * @brief Independent exact and widened sexagesimal reference output for local numerical checks.
 *
 * Developer tests and benchmarks consume this ordinary test-support interface. Reference arithmetic
 * never enters the numerical archive; no private source layout or borrowed reference owner is exposed.
 */
#ifndef MARS_NUMBER2_DMS_REFERENCE_H
#define MARS_NUMBER2_DMS_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>

#include "number2-t.h"

/**
 * @brief Render an independent exact or widened-reference degree-minute-second result.
 * @param source Borrowed real angle or real-axis complex source, unchanged and never retained.
 * @param named_real Canonical independently known real identity, currently pi or e, or NULL for an
 * ordinary source whose complete stored rational is captured through the public API.
 * @param radians Whether the input is in radians rather than degrees.
 * @param places Maximum fractional-second places, or -1 for the documented source/default-derived budget.
 * @param extra Additional MPFR guard bits, at least 256; compare two budgets for radian or named sources.
 * @return Independent string_free() owner, or NULL on invalid input, range or allocation failure. Exact degree
 * fixtures use GMP rational rounding, while named/radian fixtures use independently widened MPFR arithmetic.
 * Sources, precision defaults and host mode remain unchanged. No reference storage escapes; calls on
 * independent immutable sources are reentrant. This is test-only support, never a candidate implementation.
 */
string_t *test_dms_reference(number2_t source, const char *named_real, bool radians, int places, size_t extra);

#endif
