/**
 * @file generate_jurisdiction_currency.c
 * @brief Resolve pinned Unicode monetary data into a small, offline jurisdiction catalogue.
 *
 * The resolve command reads an unpacked cldr-numbers-full 49.0.0 package, supplemental currencyData.json,
 * a JSON export of calendar_territory_locale and an ISO snapshot date. The compile command emits native C
 * initialisers from the resulting maintained JSON. Neither the library nor its builds require these downloads.
 * Usage: resolve NUMBERS_DIRECTORY CURRENCY_JSON TERRITORY_JSON YYYY-MM-DD; compile RESOLVED_JSON.
 * Copyright and Unicode Licence v3 provenance remain in the resolved data and generated output.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file-t.h"
#include "json-t.h"

static const json_t *member(const json_t *object, const char *name)
{
    string_t *key = string_new_with(name);
    const json_t *value = key ? json_object_get(object, key) : NULL;
    string_free(key);
    return value;
}

static const char *text(const json_t *object, const char *name)
{
    const string_t *value = json_string_value(member(object, name));
    return value ? string_c_str(value) : NULL;
}

static json_t *load(const char *path)
{
    file_t *file = file_new_cstr(path);
    string_t *source = file ? file_read_all_text(file) : NULL;
    json_t *value = source ? json_from_text(source) : NULL;
    string_free(source);
    file_free(file);
    return value;
}

static bool put(json_t *object, const char *name, const char *value)
{
    string_t *key = string_new_with(name), *source = string_new_with(value);
    json_t *copy = source ? json_new_string(source) : NULL;
    bool ok = key && copy && json_object_set(object, key, copy);
    json_free(copy);
    string_free(source);
    string_free(key);
    return ok;
}

static json_t *locale_file(const char *directory, const char *locale, const char *name)
{
    char path[1024];
    int length = snprintf(path, sizeof(path), "%s/%s/%s.json", directory, locale, name);
    return length > 0 && (size_t)length < sizeof(path) ? load(path) : NULL;
}

static const json_t *numbers(const json_t *root)
{
    const json_t *main = member(root, "main");
    return member(json_object_value_at(main, 0), "numbers");
}

static const char *current_currency(const json_t *region, const char *date)
{
    /* Choose the first listed current tender deterministically when several coexist. */
    for (size_t i = 0; i < json_array_size(region); ++i) {
        const json_t *entry = json_array_get(region, i);
        const json_t *period = json_object_value_at(entry, 0);
        const char *from = text(period, "_from"), *to = text(period, "_to"), *tender = text(period, "_tender");
        if ((!from || strcmp(from, date) <= 0) && (!to || strcmp(to, date) > 0) &&
            (!tender || strcmp(tender, "false")))
            return string_c_str(json_object_key_at(entry, 0));
    }
    return NULL;
}

static bool resolve(int argc, char **argv)
{
    if (argc != 6)
        return false;
    json_t *currencies = load(argv[3]), *territories = load(argv[4]);
    const json_t *data = member(member(currencies, "supplemental"), "currencyData");
    const json_t *regions = member(data, "region"), *fractions = member(data, "fractions");
    json_t *output = json_new_object(), *rows = json_new_array();
    bool ok = data && territories && output && rows;
    size_t count = 0;
    for (size_t i = 0; ok && i < json_array_size(territories); ++i) {
        const json_t *territory = json_array_get(territories, i);
        const char *code = text(territory, "territory"), *source_locale = text(territory, "locale");
        if (!code || !source_locale || strlen(code) < 2u)
            continue;
        char country[3] = {code[0], code[1], 0};
        const char *currency = current_currency(member(regions, country), argv[5]);
        if (!currency)
            continue;
        char locale[64];
        if (strlen(source_locale) >= sizeof(locale)) {
            ok = false;
            break;
        }
        strcpy(locale, source_locale);
        for (char *at = locale; *at; ++at)
            if (*at == '_')
                *at = '-';
        json_t *numeric = locale_file(argv[2], locale, "numbers");
        json_t *names = locale_file(argv[2], locale, "currencies");
        /* Some catalogue regional variants resolve to their language's CLDR parent. */
        while ((!numeric || !names) && strchr(locale, '-')) {
            *strrchr(locale, '-') = 0;
            json_free(numeric);
            json_free(names);
            numeric = locale_file(argv[2], locale, "numbers");
            names = locale_file(argv[2], locale, "currencies");
        }
        if (!numeric || !names) {
            fprintf(stderr, "English monetary fallback: %s (%s)\n", source_locale, code);
            json_free(numeric);
            json_free(names);
            strcpy(locale, "en");
            numeric = locale_file(argv[2], locale, "numbers");
            names = locale_file(argv[2], locale, "currencies");
        }
        const json_t *number = numbers(numeric), *symbols = member(number, "symbols-numberSystem-latn");
        const json_t *formats = member(number, "currencyFormats-numberSystem-latn");
        const char *symbol = text(member(member(numbers(names), "currencies"), currency), "symbol");
        const char *digits = text(member(fractions, currency), "_digits");
        const char *decimal = text(symbols, "currencyDecimal");
        const char *group = text(symbols, "currencyGroup");
        const char *pattern = text(formats, "standard");
        if (!digits)
            digits = text(member(fractions, "DEFAULT"), "_digits");
        if (!decimal)
            decimal = text(symbols, "decimal");
        if (!group)
            group = text(symbols, "group");
        if (!symbol)
            symbol = currency;
        bool alpha = strspn(symbol, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz.") == strlen(symbol);
        if (alpha && text(formats, "standard-alphaNextToNumber"))
            pattern = text(formats, "standard-alphaNextToNumber");
        json_t *row = json_new_object();
        ok = ok && decimal && group && pattern && digits && row &&
             put(row, "jurisdiction", code) && put(row, "locale", locale) && put(row, "currency", currency) &&
             put(row, "symbol", symbol) && put(row, "digits", digits) && put(row, "decimal", decimal) &&
             put(row, "group", group) && put(row, "minus", text(symbols, "minusSign")) &&
             put(row, "pattern", pattern) && json_array_append(rows, row);
        json_free(row);
        json_free(numeric);
        json_free(names);
        ++count;
    }
    string_t *key = string_new_with("profiles");
    ok = ok && count > 200u && put(output, "source", "Unicode CLDR 49.0.0, cldr-json/cldr-numbers-full") &&
         put(output, "date", argv[5]) && put(output, "licence", "Copyright © 1991-2026 Unicode, Inc.; Unicode Licence v3") &&
         key && json_object_set(output, key, rows);
    string_t *rendered = ok ? json_to_string_pretty(output, 2) : NULL;
    ok = rendered && puts(string_c_str(rendered)) >= 0;
    fprintf(stderr, "Resolved %zu monetary profiles\n", count);
    string_free(rendered);
    string_free(key);
    json_free(rows);
    json_free(output);
    json_free(territories);
    json_free(currencies);
    return ok;
}

static void c_quote(const char *source)
{
    putchar('"');
    for (const unsigned char *at = (const unsigned char *)source; *at; ++at) {
        if ((at[0] == 0xe2u && at[1] == 0x80u && (at[2] == 0x8eu || at[2] == 0x8fu)) ||
            (at[0] == 0xd8u && at[1] == 0x9cu)) {
            unsigned count = at[0] == 0xe2u ? 3u : 2u;
            for (unsigned i = 0; i < count; ++i)
                printf("\\%03o", at[i]);
            at += count - 1u;
            continue;
        }
        if (*at == '"' || *at == '\\')
            putchar('\\');
        if (*at < 32u)
            printf("\\%03o", *at);
        else
            putchar(*at);
    }
    putchar('"');
}

static bool compile(const char *path)
{
    json_t *root = load(path);
    const json_t *rows = member(root, "profiles");
    if (!rows || json_array_size(rows) < 200u) {
        json_free(root);
        return false;
    }
    puts("/**\n * @file jurisdiction_currency_data.c\n * @brief Generated offline monetary presentation profiles.\n *\n"
         " * Generated by tools/generate_jurisdiction_currency.c from jurisdiction_currency.json.\n"
         " * Unicode CLDR 49.0.0; Copyright © 1991-2026 Unicode, Inc.; Unicode Licence v3.\n"
         " * See THIRD_PARTY_NOTICES.md. Contains no runtime locale or ICU dependency.\n */\n"
         "#define MARS_JURISDICTION_INTERNAL_ACCESS\n#include \"jurisdiction_currency_internal.h\"\n\n"
         "const jurisdiction_currency_profile_t jurisdiction_currency_profiles[] = {");
    static const char *const fields[] = {"jurisdiction", "currency", "symbol", "digits", "decimal", "group", "minus", "pattern"};
    for (size_t pass = 0; pass < 2u; ++pass) {
        for (size_t i = 0; i < json_array_size(rows); ++i) {
            const json_t *row = json_array_get(rows, i);
            if ((strlen(text(row, "jurisdiction")) > 2u) != (pass != 0u))
                continue;
            printf("    {");
            for (size_t j = 0; j < sizeof(fields) / sizeof(*fields); ++j) {
                if (j)
                    printf(", ");
                const char *value = text(row, fields[j]);
                if (!value) {
                    json_free(root);
                    return false;
                }
                if (j == 3u)
                    printf("%u", (unsigned)strtoul(value, NULL, 10));
                else
                    c_quote(value);
            }
            puts("},");
        }
    }
    puts("};\n\nconst size_t jurisdiction_currency_profile_count =\n"
         "    sizeof(jurisdiction_currency_profiles) / sizeof(*jurisdiction_currency_profiles);\n");
    unsigned offset = 0;
    puts("const jurisdiction_currency_index_t jurisdiction_currency_index[26] = {");
    for (unsigned first = 0; first < 26u; ++first) {
        unsigned mask = 0, count = 0;
        for (size_t i = 0; i < json_array_size(rows); ++i) {
            const char *code = text(json_array_get(rows, i), "jurisdiction");
            if (strlen(code) == 2u && code[0] == (char)('A' + first)) {
                mask |= 1u << (unsigned)(code[1] - 'A');
                ++count;
            }
        }
        printf("    [%2u] = {UINT32_C(0x%08x), %3u},\n", first, mask, offset);
        offset += count;
    }
    puts("};");
    printf("\nconst size_t jurisdiction_currency_country_count = %u;\n", offset);
    json_free(root);
    return !ferror(stdout);
}

int main(int argc, char **argv)
{
    bool ok = argc > 1 && ((!strcmp(argv[1], "resolve") && resolve(argc, argv)) ||
                          (!strcmp(argv[1], "compile") && argc == 3 && compile(argv[2])));
    return ok ? 0 : 1;
}
