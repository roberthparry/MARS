/**
 * @file appell_family_reference.h
 * @brief Independent defining-series references for the native Appell F2, F3 and F4 tests.
 *
 * This ordinary test-support interface imports complete original operands and evaluates separately
 * convolved univariate coefficient sequences. No candidate recurrence or cached answer supplies digits.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Evaluate an independent Appell family reference at an explicitly wider work budget.
 * @param family Required family index2,3 or4, unchanged.
 * @param inputs Borrowed complete original operands in public API order; seven for F2/F3, six for F4.
 * Inputs and precision defaults remain unchanged and no source owner is retained.
 * @param working Significant reference bits from512 through16384, selected independently of native work.
 * @param[out] real Required initialised MPFR destination, assigned the nearest-rounded reference coordinate.
 * @param[out] imaginary Required distinct initialised MPFR destination for the imaginary coordinate.
 * @return True on completion; false for unsupported reference bounds, invalid sources, allocation failure,
 * poles or non-finite work. Work owners are released before return. Named pi regenerates independently;
 * original ordinary values retain all stored bits. Calls use ordinary MPFR/MPC test support only.
 */
bool test_appell_family_reference(unsigned family, const number2_t *inputs, size_t working,
                                   mpfr_ptr real, mpfr_ptr imaginary);
