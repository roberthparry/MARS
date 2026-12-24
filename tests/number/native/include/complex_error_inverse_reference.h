/**
 * @file complex_error_inverse_reference.h
 * @brief Controlled developer-only complex inverse-error reference.
 *
 * The independent probe and owning benchmark share this reference. It uses external numerical
 * libraries only in developer executables and is never called by the native implementation.
 */
#pragma once
#if !defined(MARS_COMPLEX_ERROR_INVERSE_REFERENCE_ACCESS)
#error "Define MARS_COMPLEX_ERROR_INVERSE_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <mpc.h>

/**
 * @brief Follow the principal inverse with independent MPC Newton continuation and component convergence.
 * @param[out] output Initialised destination, assigned only after every geometric path segment converges.
 * @param input Borrowed finite Cartesian source, unchanged and never retained; signed zero selects cut sides.
 * @param complement False for erf inverse, true for erfc inverse.
 * @param extra Additional reference precision; callers repeat independently at512 and1024 bits.
 * @return True on convergence, false after the bounded iteration/series limit with output unchanged.
 * The alternating entire series and staged Newton work never call the native implementation. Each
 * output component must meet its own relative correction threshold, even across large exponent gaps.
 * All temporaries are released on either path. Separate immutable inputs and destinations are reentrant.
 */
bool complex_inverse_reference(mpc_ptr output, mpc_srcptr input, bool complement, unsigned extra);
