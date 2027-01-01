/**
 * @file numc_zeta.h
 * @brief Private finite-pair arithmetic shared by Numc zeta recurrences and polynomial tails.
 *
 * Only the owning Numc family sees this work representation. A missing imaginary owner denotes an
 * exact zero. Public and cross-module consumers use number-t.h or number_zeta.h instead.
 * Work owners must be escaped before a temporary region expires; no public numerical storage is exposed.
 */
#pragma once
#if !defined(MARS_NUMC_ZETA_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_NUMC_ZETA_INTERNAL_ACCESS immediately before including numc_zeta.h"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MARS_NUMBER_FLOAT_INTERNAL_ACCESS
#include "number_float.h"

/** @brief Borrowed real component; its original owning handle must outlive a work capture. */
typedef struct _numr_t numr_t;

/** @brief Owning or explicitly borrowed finite work coordinates local to the Numc zeta family. */
typedef struct {
    numf_t *part[2]; /**< Real owner and optional imaginary owner; borrowed views must never be cleared. */
} numc_zeta_pair_t;

/**
 * @brief Hash the numerical coordinates of a finite pair for bounded coefficient-cache indexing.
 * @param value Borrowed finite pair, unchanged; an absent imaginary component denotes exact zero.
 * @param seed Initial hash state, allowing independent pairs to contribute to one index.
 * @return Numerical fingerprint independent of stored precision and redundant binary factors. Callers
 * must compare complete keys before reuse; collisions never establish equality. No allocation, retention,
 * source/default mutation or host-mode change occurs, and immutable calls are reentrant.
 */
uint64_t numc_zeta_pair_hash(const numc_zeta_pair_t *value, uint64_t seed);

/**
 * @brief Release both independently owned coordinates and clear their slots.
 * @param[in,out] value Required owning pair, possibly empty; both slots become NULL.
 * @return No value. Never pass a borrowed work pair. Each owner follows numf_free() lifetime rules;
 * independent pairs are reentrant and no precision/default change occurs.
 */
void numc_zeta_pair_clear(numc_zeta_pair_t *value);

/**
 * @brief Construct a real small integer at a guarded finite precision.
 * @param value Signed small integer, unchanged.
 * @param working Valid guarded significant precision, unchanged.
 * @return Independent pair released by numc_zeta_pair_clear(), or an empty pair with allocation/range errno.
 * Its imaginary coordinate is absent. No source state is retained; independent calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_small(long value, size_t working);

/**
 * @brief Capture complete original Cartesian components for finite recurrence work.
 * @param sources Required pair of borrowed non-NULL real/imaginary component pointers, unchanged and not retained.
 * @param working Valid significant work precision with32 additional capture bits addressable.
 * @return Independent numc_zeta_pair_clear() pair, or empty with construction/allocation errno.
 * Ordinary stored coordinates keep all original digits before the work rounding; exact and named
 * coordinates regenerate at working+32. Work snapshots are anonymous, and a zero imaginary coordinate
 * is omitted. The caller supplies its capture-error allowance and needs capture before workspace expiry.
 * No source/default/host-mode mutation occurs; immutable independent calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_capture(const numr_t *const sources[2], size_t working);

/**
 * @brief Add an exact small real integer while preserving the imaginary coordinate.
 * @param value Borrowed complete finite pair, unchanged and never retained.
 * @param amount Exact signed real increment, unchanged.
 * @param working Valid guarded significant result precision for both coordinates.
 * @return Independent numc_zeta_pair_clear() pair, or empty with construction/allocation errno.
 * The imaginary coordinate is copied rather than incremented. Ordinary temporary lifetimes apply;
 * no source/default/host-mode change occurs and immutable independent calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_shift(const numc_zeta_pair_t *value, long amount, size_t working);

/**
 * @brief Add or subtract two finite work pairs without constructing a public numerical owner.
 * @param a Borrowed complete left pair, unchanged and never retained.
 * @param b Borrowed complete right pair, possibly equal to a, unchanged and never retained.
 * @param operation NUMF_ADD or NUMF_SUBTRACT; other identities are unsupported.
 * @param working Valid guarded significant precision for both output coordinates.
 * @return Independent numc_zeta_pair_clear() pair, or empty with allocation/range errno. Missing imaginary
 * coordinates denote exact zeros. Work lifetime follows numf arithmetic; disjoint immutable calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_binary(const numc_zeta_pair_t *a, const numc_zeta_pair_t *b,
                                       numf_operation_t operation, size_t working);

/**
 * @brief Multiply a finite pair by a real finite factor.
 * @param value Borrowed complete pair, unchanged and never retained.
 * @param factor Borrowed finite real factor, possibly equal to a coordinate, unchanged.
 * @param working Valid guarded significant result precision.
 * @return Independent numc_zeta_pair_clear() pair, or empty with allocation/range errno. Inputs are
 * never consumed; ordinary temporary-region lifetime applies and immutable calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_scale(const numc_zeta_pair_t *value, const numf_t *factor, size_t working);

/**
 * @brief Choose contribution precision for a Bernoulli-weighted tail term.
 * @param scaled Borrowed unweighted recurrence state, unchanged.
 * @param slope Optional borrowed derivative state, unchanged.
 * @param logarithmic Whether slope is a logarithmic derivative multiplying scaled.
 * @param order Positive Bernoulli coefficient index.
 * @param working Full accumulator precision, unchanged.
 * @return Precision from64 through working, with absolute product-rounding margin beyond the full
 * accumulation budget. Does not allocate, retain inputs or change host modes; calls are reentrant.
 */
size_t numc_zeta_tail_precision(const numc_zeta_pair_t *scaled, const numc_zeta_pair_t *slope,
                                 bool logarithmic, unsigned order, size_t working);

/**
 * @brief Multiply an attenuated tail contribution with shortened operand captures.
 * @param value Borrowed finite recurrence state, unchanged and never retained.
 * @param factor Borrowed finite coefficient, unchanged and never retained.
 * @param precision Contribution budget selected by numc_zeta_tail_precision().
 * @param working Full accumulator budget, at least precision.
 * @return Independent numc_zeta_pair_clear() work owner, or empty with allocation/range errno.
 * Captures retain64 additional bits before multiplication; no shortened value feeds recurrence state.
 * Owners remain subject to their workspace lifetime. Defaults and host modes remain unchanged;
 * separate immutable calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_tail_scale(const numc_zeta_pair_t *value, const numf_t *factor,
                                      size_t precision, size_t working);

/**
 * @brief Multiply two finite Cartesian work pairs with the shared native product kernel.
 * @param a Borrowed complete left pair, unchanged and never retained.
 * @param b Borrowed complete right pair, possibly equal to a, unchanged and never retained.
 * @param working Valid guarded significant result precision.
 * @return Independent numc_zeta_pair_clear() pair, or empty with allocation/range errno. Known zero
 * imaginary coordinates retain the real-only fast path. Work lifetime applies; immutable calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_product(const numc_zeta_pair_t *a, const numc_zeta_pair_t *b, size_t working);

/**
 * @brief Divide finite Cartesian work pairs using the shared complex quotient kernel.
 * @param a Borrowed complete finite numerator, unchanged and never retained.
 * @param b Borrowed complete non-zero denominator, possibly equal to a, unchanged and never retained.
 * @param working Valid guarded significant precision for both output coordinates.
 * @return Independent numc_zeta_pair_clear() owner pair, or empty on arithmetic, allocation or range
 * failure with errno set. Missing imaginary coordinates denote exact zeros; real denominators retain
 * scalar division. Result storage follows the active temporary region and needs capture before expiry.
 * No source/default/host-mode change occurs; immutable independent calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_quotient(const numc_zeta_pair_t *a, const numc_zeta_pair_t *b, size_t working);

/**
 * @brief Scale both coordinates by multiplying or dividing by a signed small integer.
 * @param value Borrowed complete pair, unchanged and never retained.
 * @param factor Signed integer factor; division requires non-zero.
 * @param operation NUMF_MULTIPLY or NUMF_DIVIDE, unchanged.
 * @param working Valid guarded significant result precision.
 * @return Independent numc_zeta_pair_clear() pair, or empty with allocation/range/domain errno. No source
 * ownership transfers and ordinary temporary lifetime applies. Immutable independent calls are reentrant.
 */
numc_zeta_pair_t numc_zeta_pair_with_long(const numc_zeta_pair_t *value, long factor,
                                          numf_operation_t operation, size_t working);

/**
 * @brief Evaluate a reusable exponent-polynomial Hurwitz Bernoulli tail and optional analytic slope.
 * @param source Borrowed complete finite exponent pair, unchanged and never retained.
 * @param endpoint Borrowed strictly positive real tail endpoint, unchanged.
 * @param endpoint_power Borrowed endpoint^(-source) work pair, unchanged.
 * @param logarithm Borrowed real log(endpoint), unchanged.
 * @param working Guarded significant work budget selected by the enclosing family.
 * @param differentiated Whether the optional exponent derivative is required.
 * @param[out] value Required fresh destination for an independent correction pair.
 * @param[out] slope Required distinct fresh destination; empty on value-only success.
 * @return One after the same analytic remainder majorants accept the selected degree, zero for a bounded
 * unsupported case, or minus one with allocation/range errno. Outputs remain unchanged on decline/failure.
 * Coefficients retain no caller pointers and have bounded reference-counted cache lifetime. Corrections
 * follow ordinary temporary work lifetime; no source/default/host-mode mutation occurs and calls are reentrant.
 */
int numc_zeta_polynomial_tail(const numc_zeta_pair_t *source, const numf_t *endpoint,
                               const numc_zeta_pair_t *endpoint_power, const numf_t *logarithm,
                               size_t working, bool differentiated,
                               numc_zeta_pair_t *value, numc_zeta_pair_t *slope);

/**
 * @brief Evaluate the shared tail polynomial at a Cartesian endpoint in the positive 1/16 sector.
 * @param source Borrowed complete finite exponent pair, unchanged and never retained.
 * @param endpoint Borrowed endpoint with positive real part and |imaginary| <= real/16, unchanged.
 * @param endpoint_power Borrowed principal endpoint^(-source), unchanged.
 * @param logarithm Borrowed principal logarithm of endpoint, unchanged.
 * @param working Guarded work budget; final rounding belongs to the owning coordinator.
 * @param differentiated Whether to evaluate the analytic exponent derivative too.
 * @param[out] value Required fresh destination receiving an independent correction owner.
 * @param[out] slope Required distinct fresh destination, empty on value-only success.
 * @return One after angular remainder admission, zero for a declined endpoint/work budget, or minus one
 * with allocation/range errno. Destinations remain unchanged on decline/failure. Release successful pairs
 * with numc_zeta_pair_clear() within their workspace lifetime. No caller address, result or default is retained
 * or changed; immutable calls are reentrant and coefficients use the same bounded reference-counted banks.
 */
int numc_zeta_cartesian_tail(const numc_zeta_pair_t *source, const numc_zeta_pair_t *endpoint,
                               const numc_zeta_pair_t *endpoint_power, const numc_zeta_pair_t *logarithm,
                               size_t working, bool differentiated,
                               numc_zeta_pair_t *value, numc_zeta_pair_t *slope);
