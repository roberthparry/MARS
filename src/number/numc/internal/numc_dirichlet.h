/**
 * @file numc_dirichlet.h
 * @brief Private shared shifted-power work and bounded immutable coefficient banks for Numc.
 *
 * Zeta and Lerch recurrences alone consume this module-private interface. Captured finite pairs,
 * logarithms and coefficient-bank lifetimes remain inside Numc. Public or cross-module callers use
 * number-t.h and the owning mathematical family's declaration-only controlled facade instead.
 */
#pragma once
#if !defined(MARS_NUMC_DIRICHLET_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_NUMC_DIRICHLET_INTERNAL_ACCESS immediately before including numc_dirichlet.h"
#endif

#include <stdbool.h>
#include <stddef.h>

#define MARS_NUMC_ZETA_INTERNAL_ACCESS
#include "numc_zeta.h"

/** @brief Opaque immutable coefficient bank; release each acquired reference with numc_dirichlet_release(). */
typedef struct _numc_dirichlet_t numc_dirichlet_t;

/**
 * @brief Evaluate one captured principal inverse power using native real or Cartesian arithmetic.
 * @param exponent Borrowed captured finite exponent pair s, unchanged and never retained.
 * @param base Borrowed non-zero finite pair b, unchanged and never retained; real bases must be positive.
 * @param logarithm Optional borrowed principal log(b), or NULL to calculate it only when required.
 * @param working Guarded significant work budget, unchanged.
 * @return Independent numc_zeta_pair_clear() work owner representing b^(-s), or empty with a domain,
 * allocation or range errno. Integral orders avoid logarithms. Work needs escape or capture before
 * workspace expiry; no source/default/host-mode change occurs and immutable calls are reentrant.
 */
numc_zeta_pair_t numc_dirichlet_power(const numc_zeta_pair_t *exponent, const numc_zeta_pair_t *base,
                                      const numc_zeta_pair_t *logarithm, size_t working);

/**
 * @brief Acquire a bounded immutable generation of (shift+k)^(-s) coefficients and log-weighted slopes.
 * @param exponent Borrowed captured finite exponent, unchanged and never retained by address.
 * @param shift Borrowed finite shift pair away from non-positive real poles, unchanged.
 * @param count Positive coefficient count, at most4096 for retention.
 * @param working Guarded significant budget, at most16384 for retention.
 * @param differentiated Whether log-weighted coefficients are required; value-only generations omit them.
 * @return Acquired immutable bank, released with numc_dirichlet_release(), or NULL on a retention
 * decline or allocation/domain/range failure. Callers retain the identical uncached mathematical route.
 * Indexed four-way sets retain at most sixty-four MiB of term significands. Key copies and active references
 * outlive slot replacement; no caller address or complete summed answer is retained. Publication is
 * synchronised, and no default or host mode changes. Borrowed term views expire on release.
 */
numc_dirichlet_t *numc_dirichlet_acquire(const numc_zeta_pair_t *exponent, const numc_zeta_pair_t *shift,
                                         unsigned count, size_t working, bool differentiated);

/**
 * @brief Borrow one immutable inverse-power coefficient while holding its acquired generation.
 * @param bank Borrowed acquired bank, unchanged and never retained.
 * @param index Direct coefficient index below its requested count.
 * @return Read-only finite pair, or NULL for an invalid bank/index. Never modify, clear or release
 * this pair; its view expires when the acquired bank reference is released. Concurrent reads are safe.
 */
const numc_zeta_pair_t *numc_dirichlet_term(const numc_dirichlet_t *bank, unsigned index);

/**
 * @brief Sum a retained coefficient prefix and its optional analytic exponent derivative.
 * @param bank Borrowed acquired generation, unchanged; its reference must remain live for the call.
 * @param count Prefix length at most the generation's coefficient count.
 * @param working Significant sum precision, no greater than the generation's work precision.
 * @param[out] value Required empty destination receiving an independent finite pair on success.
 * @param[out] slope Optional distinct empty destination receiving the derivative, including its minus sign;
 * the bank must have been acquired with differentiated work when this destination is supplied.
 * @return Positive on success, zero when the exact accumulator declines this range, or negative with errno
 * on invalid input or allocation/range failure. Failed destinations remain unchanged. Release successful
 * pairs with numc_zeta_pair_clear() within their workspace lifetime. Independent acquired reads are reentrant.
 */
int numc_dirichlet_sum(const numc_dirichlet_t *bank, unsigned count, size_t working,
                        numc_zeta_pair_t *value, numc_zeta_pair_t *slope);

/**
 * @brief Release one acquired coefficient-bank reference without invalidating other active references.
 * @param bank Acquired reference to consume, or NULL. All views borrowed through this reference expire.
 * @return Nothing. Never release the same reference twice. Immutable mathematical generations are
 * reclaimed after their final active or retained reference; independent releases are thread-safe.
 */
void numc_dirichlet_release(numc_dirichlet_t *bank);
