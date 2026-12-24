/**
 * @file gamma_inc_reference.h
 * @brief Independent original-source incomplete-Gamma references for local tests and owning timings.
 *
 * MPFR/MPC defining series, exact finite integer polynomials and independently widened complete
 * Gamma values supply expected output components. The reference never calls a native Number2
 * mathematical function. It captures source component metadata before selecting its wider budget.
 */
#ifndef MARS_NUMBER2_GAMMA_INC_REFERENCE_H
#define MARS_NUMBER2_GAMMA_INC_REFERENCE_H

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

#include "number2-t.h"

/**
 * @brief Evaluate an independently widened principal incomplete-Gamma reference.
 * @param shape Borrowed original finite exact or stored shape, unchanged and never retained.
 * @param coordinate Borrowed original finite coordinate, with the same ownership and lifetime rules.
 * @param kind Direct lower, upper, P or Q column from zero through three, validated by the caller.
 * @param guard Positive reference widening beyond the initialised output component precision.
 * @param[out] output Initialised caller-owned MPC destination, assigned only on success.
 * @return True for a finite reference, false for a pole, unsupported source or exhausted reference
 * resources. Original dyadic spans and tiny integer tails enlarge the work budget before evaluation;
 * negative half-integral cut phases and finite-polynomial zeros are resolved independently. All
 * temporaries are released and independent destinations permit reentrant calls. This helper is
 * linked only into reference executables, never into the native numerical archive.
 */
bool test_gamma_inc_reference(number2_t shape, number2_t coordinate, unsigned kind, size_t guard, mpc_ptr output);

#endif
