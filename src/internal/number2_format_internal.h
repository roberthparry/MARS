/**
 * @file number2_format_internal.h
 * @brief Controlled human numerical presentation shared by Number2's optional output adapters.
 *
 * The printf extension and typed formatter consume this declaration-only interface. It retains exact
 * scalar fraction spelling and rounds finite decimal output natively. Applications use number2-t.h;
 * neither private numerical storage nor formatter dispatch representations cross this boundary.
 */
#pragma once
#if !defined(MARS_NUMBER2_FORMAT_INTERNAL_ACCESS)
#error "Define MARS_NUMBER2_FORMAT_INTERNAL_ACCESS immediately before this header"
#endif

#include "number2-t.h"

/**
 * @brief Produce human numerical text without mutating a borrowed value.
 * @param value Live Number2 handle borrowed for this call, never retained or consumed.
 * @param precision Significant decimal digits for general output or decimal places for scientific output;
 * a negative value requests the stored source budget. Exact scalar values ignore this parameter.
 * @param scientific Whether floating and non-real complex coordinates use scientific notation.
 * @return Independent string_free() owner, or NULL with EINVAL/ENOMEM/EOVERFLOW on failure. Named identities
 * refine decimal endpoints; ordinary points and exact fractions retain their value. Sources and defaults
 * remain unchanged. Independent immutable inputs are reentrant; the optional MARS string module is required.
 */
string_t *num2_format_presentation(number2_t value, int precision, bool scientific);
