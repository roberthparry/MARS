/**
 * @file error_inverse_reference.h
 * @brief Controlled independent bracketed-Newton reference shared by developer probes and timings.
 *
 * This test-only interface uses MPFR directly and is never linked into the numerical implementation.
 * It restarts independently of every native seed and proposed error budget. Ordinary numerical
 * callers use number2-t.h; only the local inverse-family developer executables consume this header.
 */
#pragma once
#if !defined(MARS_ERROR_INVERSE_REFERENCE_ACCESS)
#error "Define MARS_ERROR_INVERSE_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <mpfr.h>

/**
 * @brief Independently invert a real error function using MPFR Newton steps inside a monotone bracket.
 * @param[out] output Initialised caller-owned MPFR destination, assigned only after convergence.
 * @param target Borrowed finite real MPFR target in [-1,1] for erf or [0,2] for erfc, unchanged.
 * @param complement True for inverse erfc, false for inverse erf.
 * @param extra Positive additional reference bits beyond output precision; developer callers use
 * at least512 and independently repeat at a larger budget before trusting the final rounding.
 * @return True after convergence and output assignment, false after256 unsuccessful iterations,
 * leaving output unchanged. Exact zero signs and signed-infinite endpoints have explicit branches.
 * Resource sizes and valid domains are established by the fixture. No native candidate supplies
 * digits or seeds; no storage is retained, and independent inputs/destinations permit concurrent calls.
 */
bool error_inverse_reference(mpfr_ptr output, mpfr_srcptr target, bool complement, unsigned extra);
