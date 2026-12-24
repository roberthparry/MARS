/**
 * @file lambert_branch_reference.h
 * @brief Controlled independent scalar phase-interval reference for selected non-real Lambert roots.
 *
 * Local numerical tests and benchmarks share this declaration. MPFR directed intervals bracket a
 * monotone scalar phase equation rather than repeating native complex cubic refinement. Reference
 * code is linked only into developer executables and never supplies implementation seeds or digits.
 */
#pragma once
#if !defined(MARS_NUMBER2_LAMBERT_BRANCH_REFERENCE_ACCESS)
#error "Define MARS_NUMBER2_LAMBERT_BRANCH_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>

/**
 * @brief Enclose one non-real Lambert root through an independent monotone phase equation.
 * @param[out] output Initialised caller-owned MPC destination at the required component precision.
 * @param source Borrowed finite non-zero MPC target, unchanged and never retained. Axial targets retain signed zeros.
 * @param branch Signed integer phase label, unchanged.
 * @param working Reference precision of at least output precision plus 256, at most 65536 bits.
 * @return True after directed root and component intervals agree at nearest-even rounding, false
 * for an invalid domain, resource limit, unresolved phase or insufficient interval separation.
 * Failure leaves output unchanged. Scalar safeguarded Newton trials are never accepted through
 * iterate agreement; directed endpoint signs and component rounding certify the result. Call at
 * two independently restarted wider budgets. All temporary reference owners are released; immutable
 * sources and separate output destinations permit concurrent calls. No native numerical API is called.
 */
bool lambert_branch_reference(mpc_ptr output, mpc_srcptr source, int branch, size_t working);
