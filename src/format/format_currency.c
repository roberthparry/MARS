/**
 * @file format_currency.c
 * @brief Supply jurisdiction currency presentations to the shared numerical formatter.
 *
 * Monetary policy belongs to jurisdiction; this compiler copies its literal affixes and retains static punctuation.
 * Renderers consume ordinary immutable numeric tokens, preserving arbitrary precision and requiring no SQL,
 * locale parsing, floating-point conversion or jurisdiction lookup on repeated renders.
 * Full MARS attaches this compiler when loaded; numerical-only clients retain a database-free runtime.
 * Static full-MARS clients extract this unit through the formatter's strong initial provider reference.
 * Finish active provider calls and release its masks before unloading the full library.
 */
#include <string.h>

#include "jurisdiction-t.h"
#define MARS_FORMAT_INTERNAL_ACCESS
#include "format_internal.h"
#define MARS_FORMAT_INTERNAL_ACCESS
#include "format_mask_internal.h"

static bool style_literal(string_t *out, const char *text, size_t length, const char *symbol)
{
    /* Quote every literal byte for the MARS lexer, while removing CLDR apostrophe quoting. */
    bool ok = true;
    for (size_t i = 0; ok && i < length; ++i) {
        if (text[i] == '\'') {
            if (i + 1u < length && text[i + 1u] == '\'')
                ++i;
            else
                continue;
        }
        if (symbol && (unsigned char)text[i] == 0xc2u && i + 1u < length &&
            (unsigned char)text[i + 1u] == 0xa4u) {
            ok = style_literal(out, symbol, strlen(symbol), NULL);
            ++i;
        } else {
            size_t end = i + 1u;
            while (end < length && ((unsigned char)text[end] & 0xc0u) == 0x80u)
                ++end;
            ok = string_append_char(out, '\\') == 0 && string_append_bytes(out, text + i, end - i) == 0;
            i = end - 1u;
        }
    }
    return ok;
}

static bool style_section(string_t *out, const char *pattern, size_t length, const jurisdict_currency_t *currency,
                          unsigned places, char sign, unsigned *primary, unsigned *secondary)
{
    size_t first = 0, last;
    while (first < length && pattern[first] != '#' && pattern[first] != '0')
        ++first;
    last = first;
    while (last < length && strchr("#0.,", pattern[last]))
        ++last;
    if (first == last)
        return false;
    size_t decimal = first;
    while (decimal < last && pattern[decimal] != '.')
        ++decimal;
    unsigned digits = 0, groups[2] = {0, 0}, count = 0;
    for (size_t at = decimal; at > first;) {
        char byte = pattern[--at];
        if (byte == ',') {
            if (count < 2u)
                groups[count++] = digits;
            digits = 0;
        } else
            ++digits;
    }
    *primary = count ? groups[0] : 0u;
    *secondary = count > 1u ? groups[1] : groups[0];
    bool ok = (sign == '-' || string_append_char(out, sign) == 0) &&
              style_literal(out, pattern, first, currency->symbol) &&
              string_append_cstr(out, count ? "#,##0" : "0") == 0 && fmt_numeric_style_places(out, places) &&
              style_literal(out, pattern + last, length - last, currency->symbol);
    return ok;
}

static fmt_mask_t *style_currency(const jurisdict_currency_t *currency, const fmt_options_t *options, fmt_error_t *error)
{
    const char *pattern = currency->pattern, *negative = strchr(pattern, ';');
    size_t positive_length = negative ? (size_t)(negative - pattern) : strlen(pattern);
    unsigned places = options->precision < 0 ? currency->digits : (unsigned)options->precision;
    unsigned primary = 0, secondary = 0;
    string_t *code = string_new();
    bool ok = code && style_section(code, pattern, positive_length, currency, places, options->sign,
                                    &primary, &secondary) && string_append_char(code, ';') == 0;
    if (ok && !negative)
        ok = style_literal(code, currency->minus, strlen(currency->minus), NULL);
    if (ok)
        ok = style_section(code, negative ? negative + 1u : pattern,
                           negative ? strlen(negative + 1u) : positive_length, currency, places, '-',
                           &primary, &secondary);
    fmt_mask_t *plan = ok ? fmt_mask_compile(string_c_str(code), error) : NULL;
    string_free(code);
    if (plan) {
        plan->local_decimal = currency->decimal;
        plan->local_group = currency->group;
        plan->primary_group = primary;
        plan->secondary_group = secondary;
    }
    return plan;
}

fmt_mask_t *fmt_currency_compile(const char *presentation, const fmt_options_t *options,
                                size_t offset, size_t argument, fmt_error_t *error)
{
    char jurisdiction[32] = {0};
    const char *requested = NULL;
    if (presentation[8] == '_') {
        if (!presentation[9] || strlen(presentation + 9u) >= sizeof(jurisdiction)) {
            fmt_error_set(error, FMT_ERROR_TYPE, offset, argument, "invalid currency jurisdiction");
            return NULL;
        }
        strcpy(jurisdiction, presentation + 9u);
        for (char *at = jurisdiction; *at; ++at)
            if (*at == '_')
                *at = '-';
        requested = jurisdiction;
    }
    jurisdiction_t *engine = requested ? NULL : jurisdict_open(NULL);
    jurisdict_currency_t info;
    bool found = jurisdict_currency_info(engine, requested, &info);
    jurisdict_close(engine);
    if (!found) {
        fmt_error_set(error, FMT_ERROR_TYPE, offset, argument,
                      "currency presentation requires an available jurisdiction monetary profile");
        return NULL;
    }
    return style_currency(&info, options, error);
}

static void __attribute__((constructor)) currency_install(void)
{
    fmt_currency_compiler_install(fmt_currency_compile);
}

static void __attribute__((destructor)) currency_remove(void)
{
    fmt_currency_compiler_remove(fmt_currency_compile);
}
