/**
 * @file appell_reference.h
 * @brief Ordinary independent reference evaluation for Appell and Lauricella accuracy checks.
 *
 * Only developer tests and benchmarks use this reference engine. Complete original values are
 * imported independently before established Appell work or binomial-coefficient convolutions.
 * Reference libraries never enter the native numerical archive.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Evaluate independently widened F_D from complete original public numerical inputs.
 * @param inputs Borrowed array a,c,b[0],x[0],...,b[m-1],x[m-1], live and unchanged during the call.
 * @param variables Number m of readable parameter/argument pairs, from zero through16.
 * @param working Independent significant-bit budget, at least512 and no more than16384.
 * @param[out] real Required initialised MPFR destination, rounded only to its retained precision.
 * @param[out] imaginary Required distinct initialised MPFR destination for the imaginary coordinate.
 * @return True on a finite independent reference result; false on unsupported fixture bounds,
 * source import failure, denominator poles or numerical failure. Outputs are unspecified on failure.
 * Named pi regenerates independently through MPFR; ordinary values retain their complete stored
 * coordinates. No candidate mathematical answer supplies digits. Number's default is restored;
 * callers serialise changes to that process-wide policy. Every temporary reference owner is released.
 */
bool test_appell_reference(const number2_t *inputs, size_t variables, size_t working,
                           mpfr_ptr real, mpfr_ptr imaginary);
