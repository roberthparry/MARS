/**
 * @file generate_TeX_functions.c
 * @brief Reindex the complete native mathematical function spelling registry as a dense perfect hash.
 *
 * Reads the maintained C spelling rows and their renderer-use flags, then rebuilds displacement and lookup
 * tables with one occupied slot per spelling. All existing spellings and flags are preserved. Multi-entry
 * buckets are placed first and singleton buckets select remaining slots directly. Only developer generation
 * performs bounded searches; runtime rendering examines one verified candidate without allocation.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file-t.h"
#include "string-t.h"

enum { ENTRY_LIMIT = 512, BUCKET_LIMIT = 32 };
typedef struct {
    char *name;
    string_t *body;
    uint32_t primary, secondary;
    size_t slot;
    unsigned use;
} entry_t;
typedef struct {
    size_t id, count;
    size_t entries[BUCKET_LIMIT];
} bucket_t;

static uint32_t spelling_hash(const char *name, uint32_t seed)
{
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        seed = (seed ^ *p) * UINT32_C(16777619);
    return seed;
}

static int bucket_order(const void *left, const void *right)
{
    const bucket_t *a = left, *b = right;
    return a->count != b->count ? (a->count < b->count ? 1 : -1) : (a->id > b->id) - (a->id < b->id);
}

static bool place(entry_t *entries, size_t count, uint32_t primary, uint32_t secondary, int16_t *displacements)
{
    bucket_t *buckets = calloc(count, sizeof *buckets);
    bool used[ENTRY_LIMIT] = {false}, ok = buckets != NULL;
    memset(displacements, 0, count * sizeof *displacements);
    for (size_t i = 0; ok && i < count; ++i) {
        buckets[i].id = i;
        entries[i].primary = spelling_hash(entries[i].name, primary);
        entries[i].secondary = spelling_hash(entries[i].name, secondary);
        bucket_t *bucket = &buckets[entries[i].primary % count];
        if (bucket->count == BUCKET_LIMIT) ok = false;
        else bucket->entries[bucket->count++] = i;
    }
    if (ok) qsort(buckets, count, sizeof *buckets, bucket_order);
    for (size_t i = 0; ok && i < count && buckets[i].count > 1; ++i) {
        const bucket_t *bucket = buckets + i;
        bool found = false;
        for (unsigned displacement = 1; !found && displacement <= count; ++displacement) {
            size_t slots[BUCKET_LIMIT];
            bool available = true;
            for (size_t j = 0; available && j < bucket->count; ++j) {
                slots[j] = ((uint64_t)entries[bucket->entries[j]].secondary + displacement) % count;
                available = !used[slots[j]];
                /* Offline generation only; each bucket contains at most BUCKET_LIMIT entries. */
                for (size_t k = 0; available && k < j; ++k) available = slots[k] != slots[j];
            }
            if (!available) continue;
            displacements[bucket->id] = (int16_t)displacement;
            for (size_t j = 0; j < bucket->count; ++j) {
                entries[bucket->entries[j]].slot = slots[j]; used[slots[j]] = true;
            }
            found = true;
        }
        ok = found;
    }
    size_t free_slot = 0;
    for (size_t i = 0; ok && i < count; ++i) {
        if (buckets[i].count != 1) continue;
        while (free_slot < count && used[free_slot]) ++free_slot;
        if (free_slot == count) { ok = false; break; }
        displacements[buckets[i].id] = -(int16_t)(free_slot + 1);
        entries[buckets[i].entries[0]].slot = free_slot;
        used[free_slot] = true;
    }
    free(buckets);
    return ok;
}

static bool replace_block(string_t **source, const char *begin, const char *end, const string_t *replacement)
{
    const char *text = string_c_str(*source), *first = strstr(text, begin), *last = first ? strstr(first, end) : NULL;
    if (!first || !last) return false;
    string_t *out = string_new();
    bool ok = out && !string_append_bytes(out, text, (size_t)(first - text)) &&
              !string_append_string(out, replacement) && !string_append_cstr(out, last + strlen(end));
    if (!ok) { string_free(out); return false; }
    string_free(*source); *source = out;
    return true;
}

/* Preserve the complete spelling registry while regenerating only its dense lookup representation. */
int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "src/TeX/TeX_semantic_functions.c";
    file_t *file = file_new_cstr(path);
    string_t *source = file ? file_read_all_text(file) : NULL;
    file_free(file);
    const char *text = source ? string_c_str(source) : NULL;
    const char *table = text ? strstr(text, "static const TeX_function_spelling_t function_spellings[") : NULL;
    const char *end = table ? strstr(table, "\n};") : NULL;
    const char *cursor = table ? strchr(table, '\n') : NULL;
    entry_t entries[ENTRY_LIMIT] = {0};
    size_t count = 0;
    bool ok = table && end;
    while (ok && cursor < end && (cursor = strchr(cursor, '[')) && cursor < end) {
        char *tail;
        unsigned long index = strtoul(cursor + 1, &tail, 10);
        const char *brace = strchr(tail, '{'), *quote = brace ? strchr(brace, '"') : NULL;
        if (tail == cursor + 1 || !quote || quote >= end) { ++cursor; continue; }
        const char *close = strchr(quote + 1, '"'), *line = close ? strchr(close, '\n') : NULL;
        if (!close || !line || index != count || count == ENTRY_LIMIT) { ok = false; break; }
        entries[count].name = strndup(quote + 1, (size_t)(close - quote - 1));
        entries[count].body = string_new();
        ok = entries[count].name && entries[count].body &&
             !string_append_bytes(entries[count].body, brace, (size_t)(line - brace));
        ++count; cursor = line + 1;
    }
    const char *uses = text ? strstr(text, "static const unsigned char function_uses[") : NULL;
    const char *uses_end = uses ? strstr(uses, "\n};") : NULL;
    ok = ok && uses && uses_end;
    cursor = uses ? strchr(uses, '\n') : NULL;
    size_t flags = 0;
    while (ok && cursor && cursor < uses_end && (cursor = strchr(cursor, '[')) && cursor < uses_end) {
        char *tail;
        unsigned long index = strtoul(cursor + 1, &tail, 10);
        const char *equal = strchr(tail, '=');
        if (!equal || equal >= uses_end || index >= count) { ok = false; break; }
        unsigned long use = strtoul(equal + 1, &tail, 10);
        if (!use || use > 3 || entries[index].use) { ok = false; break; }
        entries[index].use = (unsigned)use; ++flags; cursor = tail;
    }
    ok = ok && count && flags == count;
    int16_t displacements[ENTRY_LIMIT];
    uint32_t primary = 1, secondary = 104;
    bool placed = false;
    for (unsigned attempt = 0; ok && !placed && attempt < 65536; ++attempt) {
        primary = 1u + attempt * UINT32_C(2654435769);
        secondary = 104u + attempt * UINT32_C(2246822519);
        placed = place(entries, count, primary, secondary, displacements);
    }
    ok = ok && placed;
    if (ok) {
        const char *old_count_start = strstr(text, "function_displacements[") + strlen("function_displacements[");
        unsigned long old_count = strtoul(old_count_start, NULL, 10);
        size_t indices[ENTRY_LIMIT];
        for (size_t i = 0; i < count; ++i) indices[entries[i].slot] = i;
        string_t *out = string_sprintf("static const int16_t function_displacements[%zu] = {\n", count);
        for (size_t i = 0; i < count; ++i)
            if (displacements[i]) string_append_format(out, "    [%3zu] = %d,\n", i, displacements[i]);
        string_append_cstr(out, "};");
        ok = replace_block(&source, "static const int16_t function_displacements[", "\n};", out);
        string_free(out);
        out = string_sprintf("static const TeX_function_spelling_t function_spellings[%zu] = {\n", count);
        for (size_t i = 0; i < count; ++i) string_append_format(out, "    [%3zu] = %S\n", i, entries[indices[i]].body);
        string_append_cstr(out, "};");
        ok = replace_block(&source, "static const TeX_function_spelling_t function_spellings[", "\n};", out) && ok;
        string_free(out);
        out = string_sprintf("static const unsigned char function_uses[%zu] = {\n", count);
        for (size_t i = 0; i < count; ++i) string_append_format(out, "    [%3zu] = %u,\n", i, entries[indices[i]].use);
        string_append_cstr(out, "};");
        ok = replace_block(&source, "static const unsigned char function_uses[", "\n};", out) && ok;
        string_free(out);
        out = string_sprintf("uint32_t first = %uu, second = %uu;", primary, secondary);
        ok = replace_block(&source, "uint32_t first = ", ";", out) && ok;
        string_free(out);
        string_t *before = string_sprintf("%% %luu", old_count), *after = string_sprintf("%% %zuu", count);
        ok = !string_replace_string(source, before, after) && ok;
        string_free(before); string_free(after);
        file = file_new_cstr(path);
        ok = ok && file && file_write_all_text(file, source);
        file_free(file);
        if (ok) printf("TeX function spellings: %zu occupied slots; no empty slots\n", count);
    }
    for (size_t i = 0; i < count; ++i) { free(entries[i].name); string_free(entries[i].body); }
    string_free(source);
    return ok ? 0 : 1;
}
