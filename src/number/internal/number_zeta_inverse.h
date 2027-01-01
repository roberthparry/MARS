/**
 * @file number_zeta_inverse.h
 * @brief Controlled native contour counting for height-ordered zeta preimages.
 *
 * The Number implementation and the independent local Number implementation share these portable
 * probes without importing a numerical backend. Copied Cartesian observations and rectangles expose
 * no controller or concrete numerical layouts. Final significant digits belong to the caller's
 * precision-aware real/complex backend; ordinary callers use number-t.h.
 *
 * This interface is private to Number and its own verification clients. Other modules use
 * number-t.h or the controlled Number facades in src/internal/.
 *
 */
#pragma once
#if !defined(MARS_SHARED_NUMBER_ZETA_INVERSE_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_SHARED_NUMBER_ZETA_INVERSE_INTERNAL_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Poll a caller-owned cooperative computation controller during root counting.
 * @param context Borrowed caller state, valid for the enclosing call and never retained.
 * @return True to continue, false to cancel with ECANCELED. No ownership is transferred; callback
 * synchronisation and any state mutation belong to the caller.
 */
typedef bool (*number_zeta_checkpoint_t)(void *context);

/**
 * @brief Bound the entire function (s-1)(zeta(s)-target) over one complex input disk.
 * @param point Borrowed two-element real/imaginary disk centre, retained only during this call.
 * @param radius Non-negative input disk radius; large disks may return an infinite enclosure.
 * @param target Borrowed Cartesian target centre, with the same lifetime.
 * @param target_radius Non-negative target capture radius.
 * @param[out] result Required two-element destination assigned the computed function centre on success.
 * @param[out] error Required destination assigned a non-negative absolute complex-radius estimate.
 * @param[out] slope Optional two-element destination for a derivative trial; this is not a derivative certificate.
 * @return True for an enclosure, including infinity when subdivision is required; false with EINVAL,
 * ENOMEM or EOVERFLOW. Native elementary-function allowances are experimental and independently
 * checked; this interface does not claim universal libm certification. Finite Euler--Maclaurin centre
 * uncertainty, derivative-integral and quadratic Taylor enclosures retain the original uniform analytic tail.
 * Defaults and host modes are unchanged.
 */
bool number_zeta_probe(const long double point[2], long double radius, const long double target[2],
                      long double target_radius, long double result[2], long double *error,
                      long double slope[2]);

/**
 * @brief Bound a high-height zeta disk by a short Riemann--Siegel expansion.
 * @param point Borrowed Cartesian centre, unchanged and retained only during this call.
 * @param radius Finite non-negative input radius.
 * @param[out] value Required two-element centre destination, assigned only for a supported disk.
 * @param[out] error Required absolute-radius destination, assigned only for a supported disk.
 * @return One for finite supported work, zero to request Euler--Maclaurin fallback, or minus one
 * with EINVAL for invalid inputs or destinations. No allocation or ownership transfer occurs.
 * Four correction orders, a uniform asymptotic remainder and Cauchy derivative bounds cover
 * supported disks. Native elementary allowances remain experimental. Defaults and host modes
 * are preserved; calls are reentrant. This coarse probe never supplies public result digits.
 */
int number_zeta_rs_probe(const long double point[2], long double radius, long double value[2], long double *error);

/** @brief Independently copied rectangle isolating one non-real zeta preimage. */
typedef struct _number_zeta_box_t {
    long double left; /**< Non-negative boundary of the positive-real-part search, never a root coordinate claim. */
    long double right; /**< Right boundary certified by the enumeration caller's tail exclusion. */
    long double bottom; /**< Lower imaginary boundary. */
    long double top; /**< Upper imaginary boundary. */
} number_zeta_box_t;

/**
 * @brief Enclose the continuous Riemann--Siegel theta phase using bounded log-gamma work.
 * @param height Finite positive height from 16 through the native finite-height limit.
 * @param[out] value Required destination assigned the continuous phase estimate on success.
 * @param[out] error Required destination assigned an absolute phase radius on success.
 * @return True for finite phase work; false with EINVAL/ERANGE for invalid destinations or unsupported heights.
 * Outputs are unspecified on failure. The first omitted Stirling term and native elementary allowances
 * bound the work; these allowances remain experimental rather than universal libm certificates.
 * No ownership transfers, defaults or host modes change; immutable calls are reentrant.
 */
bool number_zeta_theta_probe(long double height, long double *value, long double *error);

/**
 * @brief Count all non-trivial zeta zeroes below a positive height using continuous argument variation.
 * @param height Non-boundary height from 16 through the native finite-height limit.
 * @param checkpoint Optional caller-owned cooperative stop callback, never retained.
 * @param checkpoint_context Borrowed callback argument, valid during the call.
 * @param[out] result Required destination assigned the copied non-negative integer count on success.
 * @return True for an isolated integer count; false with EINVAL/ENOMEM/ERANGE or the callback's stop error.
 * Unresolved endpoint, phase or Stirling bounds decline without guessing an ordinal. No hypothesis
 * about the location of zeroes is assumed. Outputs are unchanged on failure; no result digits are cached.
 * Native elementary allowances remain experimental. Defaults and host modes remain unchanged;
 * immutable calls are reentrant and all scratch storage is released before return.
 */
bool number_zeta_zero_count(long double height, number_zeta_checkpoint_t checkpoint,
                             void *checkpoint_context, unsigned *result);

/**
 * @brief Locate the indexed upper-half-plane root by contour counting and subdivision.
 * @param target Borrowed real/imaginary target centre, unchanged and never retained.
 * @param target_radius Non-negative capture uncertainty shared by both target components.
 * @param right Initial right-half-plane exclusion boundary greater than one; the native tail check
 * increases it when necessary to exclude roots beyond the captured target's boundary.
 * @param real_target True only when the original target is mathematically real.
 * @param index Positive ordinal, counted by increasing imaginary part rather than zero continuation.
 * @param checkpoint Optional cooperative cancellation callback, called during contour work.
 * @param checkpoint_context Borrowed callback context, never retained after return.
 * @param[out] result Required destination assigned an independently copied one-root box on success.
 * @return True on success, false with EINVAL/ENOMEM/EOVERFLOW/ERANGE or the checkpoint's stop error. Finite probe depth, height,
 * contour work and unresolved boundary/ordering limits report ERANGE without guessing an ordinal.
 * The pole is removed analytically; real-axis roots are excluded. Defaults and host modes are unchanged.
 */
bool number_zeta_indexed_box(const long double target[2], long double target_radius, long double right,
                            bool real_target, unsigned index, number_zeta_checkpoint_t checkpoint,
                            void *checkpoint_context, number_zeta_box_t *result);
