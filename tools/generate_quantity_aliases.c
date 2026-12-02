/**
 * @file generate_quantity_aliases.c
 * @brief Regenerate the quantity registry's static two-level perfect hash with the smallest achievable slot count.
 *
 * Reads maintained alias entries from quantity_registry.c using native file/string APIs. Largest buckets are
 * placed first, with checked deterministic seed searches. Every spelling and unit identifier is retained;
 * generated arrays stay in the owning C file. Builds and application launches never run this developer tool.
 */
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file-t.h"
#include "string-t.h"

enum { ALIAS_LIMIT = 1024, BUCKETS = 61, SEED_LIMIT = 2000000 };
typedef struct { char name[160], unit[48]; } alias_t;
typedef struct { unsigned index, count, keys[ALIAS_LIMIT]; } bucket_t;

static uint32_t alias_hash(const char *name, uint32_t seed)
{
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        seed = (seed ^ *p) * UINT32_C(16777619);
    return seed;
}

static int bucket_order(const void *a, const void *b)
{
    const bucket_t *left = a, *right = b;
    if (left->count != right->count)
        return left->count > right->count ? -1 : 1;
    return left->index < right->index ? -1 : left->index != right->index;
}

static bool place(const alias_t *aliases, unsigned count, unsigned slots, uint32_t *seeds, unsigned *table)
{
    bucket_t buckets[BUCKETS] = {0};
    for (unsigned i = 0; i < BUCKETS; ++i)
        buckets[i].index = i;
    for (unsigned i = 0; i < count; ++i) {
        unsigned bucket = alias_hash(aliases[i].name, UINT32_C(2166136261)) % BUCKETS;
        buckets[bucket].keys[buckets[bucket].count++] = i;
    }
    qsort(buckets, BUCKETS, sizeof *buckets, bucket_order);
    for (unsigned i = 0; i < slots; ++i)
        table[i] = UINT32_MAX;
    for (unsigned i = 0; i < BUCKETS; ++i) {
        const bucket_t *bucket = buckets + i;
        bool found = false;
        for (uint32_t seed = 1; seed < SEED_LIMIT && !found; ++seed) {
            unsigned selected[ALIAS_LIMIT], used = 0;
            bool ok = true;
            for (unsigned j = 0; ok && j < bucket->count; ++j) {
                unsigned slot = alias_hash(aliases[bucket->keys[j]].name, seed) % slots;
                ok = table[slot] == UINT32_MAX;
                for (unsigned k = 0; ok && k < used; ++k)
                    ok = selected[k] != slot;
                selected[used++] = slot;
            }
            if (ok) {
                seeds[bucket->index] = seed;
                for (unsigned j = 0; j < bucket->count; ++j)
                    table[selected[j]] = bucket->keys[j];
                found = true;
            }
        }
        if (!found)
            return false;
    }
    return true;
}

/* Retain the source's definitions and implementation, replacing only the two generated arrays. */
int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "src/quantity/quantity_registry.c";
    file_t *file = file_new_cstr(path);
    string_t *source = file ? file_read_all_text(file) : NULL;
    const char *text = source ? string_c_str(source) : NULL;
    const char *begin = text ? strstr(text, "static const uint32_t bucket_seeds[") : NULL;
    const char *array = begin ? strstr(begin, "static const quantity_alias_t aliases[") : NULL;
    const char *end = array ? strstr(array, "\n};") : NULL;
    alias_t aliases[ALIAS_LIMIT];
    unsigned count = 0;
    bool ok = begin && array && end;
    for (const char *line = array; ok && line && line < end; line = strchr(line, '\n')) {
        if (*line == '\n')
            ++line;
        unsigned index;
        alias_t entry;
        if (sscanf(line, " [%u] = {\"%159[^\"]\", %47[^}]}", &index, entry.name, entry.unit) == 3) {
            size_t length = strlen(entry.unit);
            while (length && isspace((unsigned char)entry.unit[length - 1]))
                entry.unit[--length] = 0;
            ok = count < ALIAS_LIMIT && !strncmp(entry.unit, "UNIT_", 5);
            for (unsigned i = 0; ok && i < count; ++i)
                ok = strcmp(aliases[i].name, entry.name) != 0;
            if (ok)
                aliases[count++] = entry;
        }
    }
    uint32_t seeds[BUCKETS] = {0};
    unsigned table[ALIAS_LIMIT + 64], slots = count;
    bool found = false;
    while (ok && count && slots <= count + 64 && !(found = place(aliases, count, slots, seeds, table)))
        ++slots;
    ok = ok && found;
    string_t *out = ok ? string_new() : NULL;
    ok = out && !string_append_bytes(out, text, (size_t)(begin - text)) &&
         string_append_format(out, "static const uint32_t bucket_seeds[%u] = {\n", BUCKETS) >= 0;
    for (unsigned i = 0; ok && i < BUCKETS; ++i)
        ok = string_append_format(out, "    %u,%s", seeds[i], (i + 1) % 10 && i + 1 < BUCKETS ? " " : "\n") >= 0;
    ok = ok && string_append_format(out, "};\n\nstatic const quantity_alias_t aliases[%u] = {\n", slots) >= 0;
    for (unsigned i = 0; ok && i < slots; ++i)
        if (table[i] != UINT32_MAX)
            ok = string_append_format(out, "    [%3u] = {\"%s\",%*s%s},\n", i, aliases[table[i]].name,
                                       (int)(30 - strlen(aliases[table[i]].name)), "", aliases[table[i]].unit) >= 0;
    ok = ok && string_append_cstr(out, "};") >= 0 && string_append_cstr(out, end + 3) >= 0 &&
         file_write_all_text(file, out);
    printf("Quantity aliases: %u names, %u slots, %u empty; %s\n", count, slots, slots - count, ok ? "written" : "failed");
    string_free(out);
    string_free(source);
    file_free(file);
    return !ok;
}
