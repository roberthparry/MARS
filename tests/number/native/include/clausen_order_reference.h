/**
 * @file clausen_order_reference.h
 * @brief Ordinary independent real Clausen references for local Number2 development checks.
 *
 * Test and benchmark drivers share closed endpoint identities and separately widened established
 * evaluations. No reference numerical code enters the candidate archive and no private layout is exposed.
 */
#ifndef MARS_NUMBER2_CLAUSEN_ORDER_REFERENCE_H
#define MARS_NUMBER2_CLAUSEN_ORDER_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Evaluate an independently widened real integer-order Clausen reference.
 * @param[out] output Initialised caller-owned MPFR destination; its precision selects the final rounding.
 * @param source Borrowed original real Number2 value, unchanged and never retained.
 * @param literal Borrowed original fixture spelling; leading @ identifies a named mathematical source.
 * The current endpoint catalogue recognises pi, twice pi and pi over two in their canonical Unicode names.
 * @param order Positive integer order. A bounded independent Fourier sum covers large orders.
 * @param extra Additional reference bits, at least256; compare two budgets before accepting a rounding.
 * @return True assigning a finite reference, false for invalid input, an unsupported source, allocation
 * failure or an unresolved established evaluation, preserving output. Exact endpoint zero sides survive;
 * ordinary values retain every source bit. Reference precision defaults are restored, no owner escapes
 * and callers serialise reference-default mutations. This is test support, never candidate arithmetic.
 */
bool test_clausen_order_reference(mpfr_ptr output, number2_t source, const char *literal,
                                  unsigned long order, size_t extra);

/**
 * @brief Evaluate a separately widened principal Cartesian Clausen reference.
 * @param[out] real Initialised caller-owned real MPFR destination, selecting the final precision.
 * @param[out] imaginary Distinct initialised caller-owned destination at the same precision.
 * @param source Borrowed original Cartesian Number2 source, unchanged and never retained.
 * @param literal Borrowed real-coordinate fixture spelling; @pi identifies exact pi symmetry.
 * @param order Positive integer order, unchanged.
 * @param extra At least256 independently added reference bits; compare two budgets before acceptance.
 * @return True after both finite rounded components are assigned, false on invalid input, failed
 * source capture or established evaluation, preserving both outputs. Exact pi symmetry is imposed
 * structurally rather than inferred from a rounded coordinate. Reference defaults are restored,
 * all temporary owners are released and callers serialise reference-default mutations.
 */
bool test_clausen_order_complex_reference(mpfr_ptr real, mpfr_ptr imaginary, number2_t source,
                                           const char *literal, unsigned long order, size_t extra);

#endif
