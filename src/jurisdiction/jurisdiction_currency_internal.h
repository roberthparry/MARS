/**
 * @file jurisdiction_currency_internal.h
 * @brief Private contracts for immutable monetary profiles and their compact country index.
 *
 * Shared only by the jurisdiction loader and generated data translation unit. Public callers obtain borrowed
 * presentation metadata through jurisdict_currency_info() in jurisdiction-t.h.
 */
#ifndef MARS_JURISDICTION_CURRENCY_INTERNAL_H
#define MARS_JURISDICTION_CURRENCY_INTERNAL_H
#if !defined(MARS_JURISDICTION_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_JURISDICTION_INTERNAL_ACCESS."
#endif

#include "jurisdiction-t.h"

/** @brief One generated monetary profile; all strings have static lifetime. */
typedef struct {
    const char *jurisdiction; /**< Uppercase country or subdivision key. */
    const char *currency; /**< ISO currency code. */
    const char *symbol; /**< Native currency symbol, or the code when no symbol is available. */
    unsigned digits; /**< CLDR standard fractional places; excludes cash-rounding increments. */
    const char *decimal; /**< UTF-8 monetary decimal separator. */
    const char *group; /**< UTF-8 monetary grouping separator. */
    const char *minus; /**< Native minus sign including any direction marks. */
    const char *pattern; /**< Unicode monetary pattern with a currency sign placeholder. */
} jurisdiction_currency_profile_t;

/** @brief Dense country indexing by row membership and population rank; no empty profile slots. */
typedef struct {
    uint32_t members; /**< Bits for second letters A through Z. */
    unsigned offset; /**< Packed profile position of the row's first member. */
} jurisdiction_currency_index_t;

/** @brief Borrowed immutable country profiles followed by alphabetically ordered subdivision overrides. */
extern const jurisdiction_currency_profile_t jurisdiction_currency_profiles[];

/** @brief Total number of country and subdivision profiles in the generated array. */
extern const size_t jurisdiction_currency_profile_count;

/** @brief Number of packed country profiles before subdivision overrides. */
extern const size_t jurisdiction_currency_country_count;

/** @brief Directly indexed country membership rows; generated data resides in a C source file. */
extern const jurisdiction_currency_index_t jurisdiction_currency_index[26];

#endif
