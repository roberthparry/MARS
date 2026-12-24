/**
 * @file dilog_reference.h
 * @brief Controlled independent Cartesian dilogarithm and selected real inverse references.
 *
 * Complex tests and owning benchmarks share widened MPC analytic-path, reciprocal-power and mapped-power references.
 * It supplies independent rounded coordinates and defining-power error enclosures, never native implementation digits.
 * Real inverse fixtures instead certify trial roots with directed forward rounding-cell endpoints.
 * Number2's public interface remains number2-t.h; this declaration exposes no concrete storage.
 */
#pragma once
#if !defined(MARS_NUMBER2_DILOG_REFERENCE_ACCESS)
#error "Define MARS_NUMBER2_DILOG_REFERENCE_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"

/**
 * @brief Independently round a non-real dilogarithm through analytic continuation or reciprocal powers.
 * @param real Borrowed exact/ordinary finite real coordinate, or the immortal pi/ln2 identity, unchanged.
 * @param imaginary Borrowed non-zero coordinate, or signed zero for a real coordinate strictly above one.
 * Its sign chooses the continuation half-plane. The same source policy applies; nothing is retained.
 * @param working Reference budget of at least192 significant bits, wider than both output budgets.
 * @param[out] output_real Required initialised MPFR destination, assigned only on success.
 * @param[out] output_imaginary Required distinct initialised destination at the same precision.
 * @return True if explicit arithmetic/tail endpoints have identical nearest-even component roundings;
 * false with EINVAL/ERANGE for invalid destinations, failed source capture, unresolved rounding or
 * a path exceeding8192 steps. Sources with a coordinate magnitude at least128 use direct reciprocal
 * powers and widened MPC reconstruction. Near the bounded negative axis, mapped direct powers retain
 * independent component tails. Small real centres with a much smaller ordinate use direct powers;
 * other smaller sources follow analytic disks.
 * Purely imaginary inputs of magnitude below1/16 instead use direct powers at working+64-2*top(y)
 * bits, capped at4194304 bits, so cubic/quartic corrections resolve exact target halfway cases.
 * Other tiny output coordinates can require a larger working budget before an absolute enclosure resolves rounding;
 * pi and ln2 use their independent MPFR definitions; other named identities are declined. No ownership
 * transfers or retained addresses occur; callers clear both MPFR destinations. Separate immutable
 * fixtures and disjoint destinations permit independent calls. Never call inside timed benchmark work.
 */
bool test_dilog_complex_reference(number2_t real, number2_t imaginary, size_t working,
                                  mpfr_ptr output_real, mpfr_ptr output_imaginary);

/**
 * @brief Cross-check a Cartesian dilogarithm by following analytic disks to the original point.
 * @param real Borrowed original coordinate under test_dilog_complex_reference() source rules, unchanged.
 * @param imaginary Borrowed ordinate under the same source and branch-bank rules, unchanged and not retained.
 * @param working Significant reference budget of at least192 bits, wider than the final destination precision.
 * @param[out] output_real Required initialised MPFR destination, assigned only on success.
 * @param[out] output_imaginary Required distinct destination at the same final precision, assigned on success.
 * @return True when explicit endpoints resolve both final roundings; false with EINVAL/ERANGE for invalid
 * arguments, unresolved rounding or more than8192 path steps. This deliberately avoids reciprocal
 * reconstruction and permits independent method comparisons on moderately wide sources. Callers clear
 * both destinations; no source/default/host-mode mutation or retained address occurs. Independent immutable
 * fixtures and disjoint destinations are reentrant. Do not call during timed implementation work.
 */
bool test_dilog_complex_reference_path(number2_t real, number2_t imaginary, size_t working,
                                        mpfr_ptr output_real, mpfr_ptr output_imaginary);

/**
 * @brief Supply an independent defining-power dilogarithm approximation and absolute error radius.
 * @param real Borrowed original exact or ordinary finite real coordinate, unchanged and not retained.
 * @param imaginary Borrowed finite ordinate under the same ownership rules. Captured L1 norm must not exceed1/2.
 * @param working Independent work budget from192 through4194304 bits, used for source captures and powers.
 * @param[out] output Required initialised MPC destination at exactly working precision; changed on success.
 * @param[out] radius Required initialised MPFR destination for a strict common absolute component-error bound.
 * @return True for enclosed work, false with EINVAL/ERANGE for unsupported arguments or unresolved source
 * capture. Outputs may change on failure. The power/tail kernel is shared with the independent inverse
 * reference; no native coefficient or work result supplies its digits. Source-capture uncertainty is
 * included in the generous arithmetic radius. Unlike a rounded reference, near-zero output components
 * do not require a relative precision decision. Source/default/host-mode state remains unchanged; callers
 * clear both destinations. Independent fixtures permit reentrant use outside timed native operations.
 */
bool test_dilog_complex_work_reference(number2_t real, number2_t imaginary, size_t working,
                                       mpc_ptr output, mpfr_ptr radius);

/**
 * @brief Independently certify nearest-even rounding of a selected real inverse dilogarithm.
 * @param source Borrowed original finite scalar target strictly below pi*pi/6, unchanged and not retained.
 * Exact fractions, ordinary finite floats and the immortal ln2/pi-over-three identities are supported;
 * other named transcendental identities are declined.
 * @param extra Additional reference significant bits, at least64, beyond the destination budget.
 * Tiny targets reserve further bits to retain the quadratic inverse correction.
 * @param[out] result Required initialised MPFR destination; its precision selects the final rounding budget.
 * @return True after directed forward values at exact rounding-cell midpoints enclose the original
 * target, false with EINVAL/ERANGE or a source-capture error otherwise. Failed work can alter result.
 * MPFR Newton/bisection proposes ordinary roots; tiny roots use an independent quadratic trial and
 * directed Taylor tails. Trial convergence alone never establishes acceptance. Reference work is capped
 * at4194304 bits. No source/default/host-mode change or ownership transfer occurs; the caller clears
 * result. Independent immutable inputs and disjoint destinations permit reentrant calls. Never time
 * this reference as part of either numerical implementation's operation.
 */
bool test_dilog_inverse_reference(number2_t source, size_t extra, mpfr_ptr result);

/**
 * @brief Independently enclose both rounded coordinates of the local complex inverse Li2 germ.
 * @param real Borrowed original exact or ordinary finite target coordinate, unchanged and not retained.
 * @param imaginary Borrowed non-zero exact or ordinary finite ordinate, unchanged and not retained.
 * Their combined L1 norm must lie in the small neighbourhood bounded by33/128.
 * @param working Independent significant work budget from192 through4194304 bits, wider than the outputs.
 * Tiny targets add enough work to preserve small-component corrections, within the same ceiling.
 * @param[out] output_real Required initialised final MPFR destination.
 * @param[out] output_imaginary Required distinct destination at the same precision.
 * @return True after a separately computed direct-power forward residual, explicit arithmetic/tail
 * margins and a global inverse derivative bound prove both nearest-even coordinates. False with
 * EINVAL/ERANGE for unsupported targets, failed capture or unresolved rounding; outputs can change
 * on failure. MPC power series provide both Li2 and its derivative without native coefficients or
 * work kernels. No numerical source/default/host-mode mutation, ownership transfer or retained
 * address occurs. Callers clear both outputs. Independent immutable fixtures are reentrant; keep
 * reference work outside every timed implementation operation.
 */
bool test_dilog_complex_inverse_reference(number2_t real, number2_t imaginary, size_t working,
                                          mpfr_ptr output_real, mpfr_ptr output_imaginary);
