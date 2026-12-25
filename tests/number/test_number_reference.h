/**
 * @file test_number_reference.h
 * @brief Lossless candidate/reference interchange for the retained numerical regression cases.
 *
 * The optional benchmark verification executable uses these declarations to compare the active numerical
 * implementation with independent MPFR/MPC values. Inputs and original case identities remain unchanged;
 * neither native storage layouts nor the archived numerical representation cross this interface.
 */
#ifndef MARS_TEST_NUMBER_REFERENCE_H
#define MARS_TEST_NUMBER_REFERENCE_H

#include <mpc.h>
#include <stdbool.h>
#include <stddef.h>

#include "number-t.h"

/**
 * @brief Copy the complete candidate coordinates into an independently owned MPC destination.
 * @param[out] output Initialised MPC destination; its precision controls final reference rounding.
 * @param input Borrowed native value, unchanged and never retained; exact coordinates retain all source digits.
 * @return True on success, false for invalid, non-finite or unrepresentable input. The caller clears output
 * with mpc_clear(); no numerical default changes and independently owned calls are reentrant.
 */
bool test_number_to_mpc(mpc_ptr output, number_t input);

/**
 * @brief Capture an independently computed finite MPC result in the active numerical representation.
 * @param input Borrowed initialised reference result, unchanged and never retained.
 * @param precision Required positive output precision; each coordinate rounds once to this budget.
 * @return Independent native value released with num_destroy(), or invalid on input or allocation failure.
 * Numerical defaults and reference storage are unchanged; ordinary native lifetime scopes apply.
 */
number_t test_number_from_mpc(mpc_srcptr input, size_t precision);

/**
 * @brief Compare complete stored finite real values through independently captured binary coordinates.
 * @param left Borrowed finite native value, unchanged and never retained.
 * @param right Borrowed finite native value with the same effective precision.
 * @return True for identical values and zero signs, false on disagreement or failed capture. Uses call-local
 * MPFR destinations, releases them before returning and leaves defaults unchanged; calls are reentrant.
 */
bool test_number_same_bits(number_t left, number_t right);

/**
 * @brief Check an elementary result against independently rounded MPC coordinates.
 * @param actual Borrowed native finite result, unchanged and never retained.
 * @param input Borrowed original argument, captured completely before reference evaluation.
 * @param evaluate MPC unary function with its ordinary output, input and rounding-mode arguments;
 * called synchronously with independent storage and nearest rounding.
 * @return True only when each reference coordinate can be rounded unambiguously to the native result's
 * precision and agrees exactly with it; false on disagreement, failed import or ambiguous rounding.
 * All reference and native temporary owners are released; numerical defaults remain unchanged.
 */
bool test_number_unary_reference(number_t actual, number_t input,
                                 int (*evaluate)(mpc_ptr, mpc_srcptr, mpc_rnd_t));

/**
 * @brief Compare a principal Lambert W result with two independently widened archived MPC evaluations.
 * @param actual Borrowed finite native result, unchanged and never retained.
 * @param input Borrowed finite original argument, imported completely into the reference engine.
 * @return True when both wider reference answers round exactly to actual's component precision; false
 * on disagreement or failed capture. This is a differential regression check, not a universal error proof.
 * Native temporaries and reference owners are released, defaults are restored and calls run sequentially.
 */
bool test_number_lambert_reference(number_t actual, number_t input);

/**
 * @brief Compare a polygamma result with two independently widened archived reference evaluations.
 * @param actual Borrowed finite native result, unchanged and never retained.
 * @param input Borrowed finite original argument, captured completely into the independent reference engine.
 * @param order Non-negative derivative order, passed unchanged to the archived mathematical implementation.
 * @return True when both wider answers round exactly to actual's component precision; false on failed
 * capture, a non-finite answer or disagreement. This differential check is not a universal error proof.
 * Releases temporary owners, restores archived defaults and runs sequentially with other reference checks.
 */
bool test_number_polygamma_reference(number_t actual, number_t input, unsigned order);

/**
 * @brief Re-run the archived integer-order Lerch reference attempt with complete native source values.
 * @param[out] output Initialised MPC destination, unchanged when the archived attempt declines.
 * @param argument Borrowed finite native argument, unchanged and never retained.
 * @param offset Borrowed finite native shift, unchanged and never retained.
 * @param degree Non-positive-order degree used by the original regression case.
 * @param target Requested reference result precision.
 * @return True on a resolved archived attempt, false otherwise. Restores archived defaults and releases all
 * imported owners; the caller clears output with mpc_clear(). This reference-only helper runs sequentially.
 */
bool test_number_lerch_integer_reference(mpc_ptr output, number_t argument, number_t offset,
                                          unsigned degree, mpfr_prec_t target);

#endif
