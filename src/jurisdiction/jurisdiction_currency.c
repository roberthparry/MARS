/**
 * @file jurisdiction_currency.c
 * @brief Resolve configured monetary policy through compact native country lookup.
 *
 * Country membership occupies 26 bit rows and profiles have no empty slots. Population rank gives O(1) lookup;
 * explicit subdivision overrides use a bounded binary search. The configured calendar origin is read only when
 * taking a default presentation snapshot; explicit countries need neither an open database nor a host locale.
 */
#include <string.h>

#define MARS_JURISDICTION_INTERNAL_ACCESS
#include "jurisdiction_internal.h"
#define MARS_JURISDICTION_INTERNAL_ACCESS
#include "jurisdiction_currency_internal.h"

static const jurisdiction_currency_profile_t *currency_profile(const char *code)
{
    size_t length = strlen(code);
    if (length < 2u || code[0] < 'A' || code[0] > 'Z' || code[1] < 'A' || code[1] > 'Z' ||
        (length > 2u && (code[2] != '-' || length < 4u)))
        return NULL;
    if (length > 2u) {
        for (size_t i = 3u; i < length; ++i)
            if (!((code[i] >= 'A' && code[i] <= 'Z') || (code[i] >= '0' && code[i] <= '9') || code[i] == '-'))
                return NULL;
        size_t first = jurisdiction_currency_country_count, end = jurisdiction_currency_profile_count;
        while (first < end) {
            size_t middle = first + (end - first) / 2u;
            int order = strcmp(code, jurisdiction_currency_profiles[middle].jurisdiction);
            if (!order)
                return &jurisdiction_currency_profiles[middle];
            if (order < 0)
                end = middle;
            else
                first = middle + 1u;
        }
    }
    const jurisdiction_currency_index_t *row = &jurisdiction_currency_index[(unsigned)(code[0] - 'A')];
    uint32_t member = UINT32_C(1) << (unsigned)(code[1] - 'A');
    if (!(row->members & member))
        return NULL;
    unsigned rank = (unsigned)__builtin_popcount(row->members & (member - 1u));
    return &jurisdiction_currency_profiles[row->offset + rank];
}

/* Copy borrowed metadata for an explicit jurisdiction or the configured calendar origin. */
bool jurisdict_currency_info(jurisdiction_t *engine, const char *code, jurisdict_currency_t *result)
{
    if (!result)
        return false;
    *result = (jurisdict_currency_t){0};
    char configured[32];
    if (!code || !*code) {
        if (!engine)
            return false;
        code = engine->jurisdiction;
        sqlite_stmt_t *query = sqlite_stmt_prepare(engine->db,
            "SELECT jurisdiction FROM calendar_local_settings WHERE singleton=1");
        if (query && sqlite_stmt_step(query) == SQLITE_STEP_ROW) {
            const char *value = sqlite_stmt_column_text(query, 0);
            if (value && *value && strlen(value) < sizeof(configured)) {
                strcpy(configured, value);
                code = configured;
            }
        }
        sqlite_stmt_finalize(query);
    }
    const jurisdiction_currency_profile_t *profile = currency_profile(code);
    if (!profile)
        return false;
    *result = (jurisdict_currency_t){.code = profile->currency, .symbol = profile->symbol,
        .pattern = profile->pattern, .decimal = profile->decimal, .group = profile->group,
        .minus = profile->minus, .digits = profile->digits};
    return true;
}
