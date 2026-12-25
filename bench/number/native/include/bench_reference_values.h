/**
 * @file bench_reference_values.h
 * @brief Reference-only construction of identical captured Number inputs for local numerical timings.
 *
 * Typed binary64 and double-double constructors cover their exact representable inputs. Wider exponent
 * ranges or other budgets use a forced variable-precision owner at the requested precision. Construction
 * and independent source verification precede timing;
 * these facilities are never linked into Number's implementation archive.
 */
#pragma once
#if !defined(MARS_NUMBER_BENCH_VALUES_ACCESS)
#error "Define MARS_NUMBER_BENCH_VALUES_ACCESS immediately before this header"
#endif

#include <stddef.h>
#include <mpfr.h>
#include <mpc.h>

#include "legacy_number-t.h"

/**
 * @brief Capture a finite reference value through the corresponding established public constructor.
 * @param input Borrowed finite MPFR value at exactly precision significant bits, unchanged and never retained.
 * @param precision Requested budget:53 selects binary64 and106 double-double only when they retain
 * every original bit and the exponent. Other values and budgets use MPFR storage at the same precision.
 * @return Independent Number owner released with legacy_num_destroy(); invalid requests or failed source
 * verification terminate this developer benchmark. Default Number precision is set to precision.
 * Captured values are verified through their native public conversions or wider decimal formatting. No storage
 * escapes except the returned owner; callers perform setup outside timing and serialise default changes.
 */
legacy_number_t bench_number_from_mpfr(mpfr_srcptr input, size_t precision);

/**
 * @brief Capture independently typed real components in an explicit established complex container.
 * @param real Borrowed finite real operand, unchanged; exact digits must already be captured completely.
 * @param imaginary Borrowed finite real imaginary component, unchanged; may be either signed zero.
 * @param precision Required complex query budget, selected outside all measurement intervals.
 * @return Independent Number owner released with legacy_num_destroy(), retaining an explicit complex container.
 * Invalid construction terminates this developer benchmark. Exact components retain exact storage;
 * floating components use the selected budget. No input is consumed or retained; callers serialise
 * precision defaults and independently verify their full source coordinates before timing.
 */
legacy_number_t bench_number_from_parts(legacy_number_t real, legacy_number_t imaginary, size_t precision);

/**
 * @brief Recover the bits of a finite established real benchmark value outside timed work.
 * @param input Borrowed finite Number, unchanged and never retained.
 * @param output Initialised MPFR destination, whose precision selects the final nearest-even rounding.
 * @return true on success; false for a non-finite value, failed temporary ownership or failed text conversion.
 * Exact integers and fractions import their complete numerator and denominator before one reference rounding.
 * Binary64 and double-double use their public native conversions without an intermediate decimal rendering,
 * including the sign of zero. Variable-precision storage uses an owned widened copy at every requested
 * budget, including53 and106 bits, and releases it before returning. Independent calls are reentrant.
 */
bool bench_number_to_mpfr(legacy_number_t input, mpfr_ptr output);

/**
 * @brief Capture both finite reference coordinates at the same requested significant precision.
 * @param input Borrowed finite MPC value with both coordinate precisions equal to precision, unchanged.
 * @param precision Valid common significant-bit budget; defaults are set during untimed fixture preparation.
 * @return Independent Number owner released with legacy_num_destroy(). Invalid precision, failed ownership or
 * a changed captured coordinate terminates this developer benchmark. Short inputs use native complex
 * constructors when their zero signs survive; otherwise explicit complex conversion retains the required
 * precision and zero direction. Other coordinates use public Cartesian arithmetic. Both zero signs and
 * coordinate bits are verified. Each temporary owner is released before return.
 * No reference storage is retained; serialise default changes and perform setup outside measured work.
 */
legacy_number_t bench_number_from_mpc(mpc_srcptr input, size_t precision);

/**
 * @brief Recover both finite established complex coordinates outside timed work.
 * @param input Borrowed finite Number, unchanged and never retained.
 * @param output Initialised MPC destination; each coordinate precision chooses its nearest-even rounding.
 * @return true after both coordinates are assigned; false for a non-finite value or failed real-component
 * ownership/conversion. Temporary public component owners are always released. Partial output is unspecified
 * after failure; no source or reference storage escapes and immutable independent calls are reentrant.
 */
bool bench_number_to_mpc(legacy_number_t input, mpc_ptr output);
