/**
 * @file bessel_reference.h
 * @brief Independent MPFR/MPC references for the local Bessel family checks and timings.
 *
 * MPFR supplies its integer-order J implementation directly. Other cases use an independently
 * accumulated MPC recurrence, MPFR Gamma for real orders and the shared independent complex
 * Gamma oracle. No native Bessel result contributes to the reference calculation.
 */
#ifndef MARS_NUMBER2_BESSEL_REFERENCE_H
#define MARS_NUMBER2_BESSEL_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"
#include "bessel_fixture.h"


/**
 * @brief Evaluate an independently widened Bessel J or I reference from original captured operands.
 * @param order Borrowed exact or ordinary finite order, unchanged and never retained; named identities are excluded.
 * @param argument Borrowed exact or ordinary finite argument, unchanged and never retained.
 * @param modified True selects I, false selects J.
 * @param guard Positive extra significant bits beyond output's precision, at most32768.
 * @param[out] output Required initialised MPC destination, assigned only for a finite reference.
 * @return True on success, false on an undefined limit, failed capture, exhausted200000-term recurrence
 * or unsupported reference work above131072 bits. Every temporary is released; source and global
 * precision defaults remain unchanged. Independent destinations permit reentrant ordinary test calls.
 */
bool test_bessel_reference(number2_t order, number2_t argument, bool modified, size_t guard, mpc_ptr output);

/**
 * @brief Evaluate a separately widened principal Struve H or L reference from original operands.
 * @param order Borrowed original finite order, unchanged and never retained; named inputs are excluded.
 * @param argument Borrowed original finite coordinate, unchanged and never retained.
 * @param modified True selects L; false selects H.
 * @param guard Extra significant bits beyond output precision, from one through32768.
 * @param[out] output Required initialised MPC destination, changed only after a finite reference succeeds.
 * @return True on success, false on an undefined limit, failed capture, exhausted200000-term recurrence
 * or work above131072 bits. Independent MPFR Gamma and a separately widened complex Gamma oracle
 * normalise the two-denominator series. Negative half orders use an independently applied Bessel
 * identity. All temporaries are released; inputs/defaults remain unchanged and calls are reentrant.
 */
bool test_struve_reference(number2_t order, number2_t argument, bool modified, size_t guard, mpc_ptr output);

/**
 * @brief Evaluate an independent principal Bessel Y or K reference from original finite operands.
 * @param order Borrowed exact or ordinary finite order, unchanged and never retained; named inputs are excluded.
 * @param argument Borrowed finite coordinate, unchanged and never retained; signed zeros retain cut banks.
 * @param modified True selects K; false selects Y.
 * @param guard Additional significant bits beyond output precision, from one through32768.
 * @param[out] output Required initialised MPC destination, assigned only after a finite result succeeds.
 * @return True on success, false on failed capture, undefined limits, exhausted50000-term work or
 * budgets above131072 bits. MPFR directly supplies real-positive integer Y. Other integer cases
 * use exact rational harmonic coefficients and separately widened MPC arithmetic; half orders use
 * finite identities, and non-integer connections use the independent J/I oracle. No native Y/K value
 * enters reference work. All temporaries are released; sources/defaults stay unchanged and calls are reentrant.
 */
bool test_bessel_second_reference(number2_t order, number2_t argument, bool modified, size_t guard, mpc_ptr output);

#endif
