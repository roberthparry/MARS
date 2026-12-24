/**
 * @file lerch_reference.h
 * @brief Independent ordinary Lerch references for local tests and owning timing qualification.
 *
 * Only test programmes consume this interface; no implementation layout or numerical reference
 * enters the Number2 archive. Every source is imported independently before established evaluation.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Evaluate an independently widened established Lerch function from original stored sources.
 * @param inputs Borrowed three-element array of z,s,a, unchanged and never retained.
 * @param working Significant reference budget, wider than both output destinations.
 * @param[out] real Initialised caller-owned final real destination.
 * @param[out] imaginary Initialised distinct caller-owned final imaginary destination.
 * @return True assigning both final nearest-even coordinates, false on failed original conversion or
 * non-finite reference. All temporary owners are released. Named pi regenerates independently using
 * MPFR, and other sources import their complete actual stored values. Native defaults remain unchanged;
 * established defaults can change and callers restore them outside timing. Independent calls are serialised.
 */
bool test_lerch_reference(const number2_t inputs[3], size_t working, mpfr_ptr real, mpfr_ptr imaginary);
