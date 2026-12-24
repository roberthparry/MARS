/**
 * @file polygamma_complex_reference.h
 * @brief Independent widened Cartesian Gamma-derivative reference for local developer qualification.
 *
 * Ordinary reusable test support imports exact stored source values and uses MPFR/MPC arithmetic.
 * No candidate coefficients or mathematical results enter the oracle. Native implementation sources
 * must not include or link this interface; public numerical callers use number2-t.h.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/**
 * @brief Evaluate an independently widened Euler--Maclaurin Gamma derivative.
 * @param source Borrowed exact or ordinary stored finite real/Cartesian fixture, unchanged and never retained.
 * Named non-exact constants are currently outside this oracle's input contract.
 * @param order Derivative order from zero through 4096; zero selects digamma. This limit bounds oracle resources.
 * @param guard At least 128 extra significant bits for this independent reference invocation.
 * @param[out] output Initialised MPC output at the desired comparison precision, assigned only on success.
 * @return True for finite converged work, false for poles, unsupported source/precision/resource bounds
 * or failed input export. This is a widened oracle, not a universal correct-rounding promise; callers
 * require two guard budgets to round identically. Exact original rationals supply all captured digits;
 * MPFR zeta values and factorials construct coefficients independently of the native Bernoulli cache.
 * Ordinary dyadics and other exact source ratios retain their full original numerator/denominator
 * span, including its conservative arithmetic margin through cancellation. Remote negative low orders
 * use independent exact floor reduction and MPC reflection to retain structural integer and
 * half-integer zeros; they do not use the native quarter-distance reduction or its coefficients.
 * High-order off-axis left-half-plane inputs receive additional cancellation guard bits and a positive
 * endpoint beyond the original argument magnitude. These bounded reference choices preserve the separate
 * direct-power algorithm; they never supply candidate digits or relax the final rounding comparison.
 * Every temporary is released, defaults and host mode are unchanged, and independent calls are reentrant.
 */
bool test_polygamma_complex_reference(number2_t source, unsigned order, size_t guard, mpc_ptr output);
