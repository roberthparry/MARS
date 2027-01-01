/**
 * @file number_zeta_limits.h
 * @brief Shared finite-height work limits for native zeta evaluation and preimage counting.
 *
 * Number's portable contour probes and arbitrary-precision worker use the same height budget.
 * These are computational resource limits, not mathematical domain restrictions. Ordinary callers
 * use number-t.h; this header exposes no numerical storage or reference-library facilities.
 */
#if !defined(MARS_NUMBER_ZETA_LIMITS_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_NUMBER_ZETA_LIMITS_INTERNAL_ACCESS immediately before this header"
#endif
#ifndef MARS_NUMBER_ZETA_LIMITS_H
#define MARS_NUMBER_ZETA_LIMITS_H

/** @brief Maximum absolute imaginary coordinate admitted by native finite zeta work. */
enum { NUMBER_ZETA_HEIGHT_LIMIT = 1048576 };

/** @brief Height above which contour probes use Riemann--Siegel and finite multiprecision sums shorten. */
enum { NUMBER_ZETA_HIGH_THRESHOLD = 65536 };

/** @brief Finite-sum endpoint budget covering height, 32768 working bits and supported real coordinates. */
enum { NUMBER_ZETA_ENDPOINT_LIMIT = NUMBER_ZETA_HEIGHT_LIMIT / 4 + 32768 / 4 + 1100 };

/** @brief Keep the high-height endpoint bound large enough for the low-height half-sum strategy. */
_Static_assert(NUMBER_ZETA_HEIGHT_LIMIT >= 2 * NUMBER_ZETA_HIGH_THRESHOLD, "Zeta endpoint budgets must cover both strategies");

#endif
