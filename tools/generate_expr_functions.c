/**
 * @file generate_expr_functions.c
 * @brief Regenerate the expression parser's fully occupied sampled perfect-hash table.
 *
 * Reindexes the parser's complete existing function registry without a separate feature catalogue. A largest-bucket
 * displacement search retries seeds until all names occupy distinct slots, with no empty function slots and no
 * secondary search. UTF-8 samples match the native parser's eight fixed byte positions. This developer tool
 * aligns the registry's fields by visible character width and rewrites its displacement data and size/seed
 * constants; parser code remains hand maintained.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "file-t.h"
#include "string-t.h"

enum { ENTRY_LIMIT = 1024, BUCKET_COUNT = 512, BUCKET_CAPACITY = 32 };

typedef struct {
    char *name;
    string_t *body;
    uint32_t hash;
    size_t slot;
} entry_t;

typedef struct {
    size_t id, count;
    size_t entries[BUCKET_CAPACITY];
} bucket_t;

static string_t *read_source(const char *path)
{
    file_t *file = file_new_cstr(path);
    string_t *text = file ? file_read_all_text(file) : NULL;
    file_free(file);
    return text;
}

static uint32_t sample(const unsigned char *text, size_t length, size_t position)
{
    if (position >= length || (text[position] & 0xc0u) == 0x80u) return 0;
    uint32_t c = text[position];
    if (c < 128) return c;
    unsigned width = c < 224 ? 2 : c < 240 ? 3 : 4;
    if (width > length - position) return 0;
    c &= width == 2 ? 31u : width == 3 ? 15u : 7u;
    for (unsigned i = 1; i < width; ++i) c = (c << 6) | (text[position + i] & 63u);
    return c;
}

static uint32_t keyword_hash(const char *text, uint32_t seed)
{
    size_t length = strlen(text);
    const size_t positions[] = {0, length - 1, length - 2, length - 3, 1, 3, 2, 5};
    uint32_t hash = (seed ^ (uint32_t)length) * UINT32_C(16777619);
    for (size_t i = 0; i < sizeof positions / sizeof *positions; ++i)
        hash = (hash ^ sample((const unsigned char *)text, length, positions[i])) * UINT32_C(16777619);
    return hash;
}

static int bucket_order(const void *left, const void *right)
{
    const bucket_t *a = left, *b = right;
    return a->count != b->count ? (a->count < b->count ? 1 : -1) : (a->id > b->id) - (a->id < b->id);
}

static bool place(entry_t *entries, size_t count, uint32_t seed, unsigned char *displacements)
{
    bucket_t *buckets = calloc(BUCKET_COUNT, sizeof *buckets);
    bool occupied[ENTRY_LIMIT] = {false};
    if (!buckets) return false;
    memset(displacements, 0, BUCKET_COUNT);
    for (size_t i = 0; i < BUCKET_COUNT; ++i) buckets[i].id = i;
    for (size_t i = 0; i < count; ++i) {
        entries[i].hash = keyword_hash(entries[i].name, seed);
        bucket_t *bucket = &buckets[(entries[i].hash >> 16) % BUCKET_COUNT];
        if (bucket->count == BUCKET_CAPACITY) { free(buckets); return false; }
        bucket->entries[bucket->count++] = i;
    }
    qsort(buckets, BUCKET_COUNT, sizeof *buckets, bucket_order);
    bool ok = true;
    for (size_t i = 0; ok && i < BUCKET_COUNT; ++i) {
        const bucket_t *bucket = &buckets[i];
        if (!bucket->count) continue;
        bool found = false;
        for (unsigned displacement = 0; displacement < 256 && !found; ++displacement) {
            bool candidate[ENTRY_LIMIT] = {false};
            bool valid = true;
            for (size_t j = 0; j < bucket->count; ++j) {
                size_t slot = (entries[bucket->entries[j]].hash % count + displacement) % count;
                if (occupied[slot] || candidate[slot]) { valid = false; break; }
                candidate[slot] = true;
            }
            if (!valid) continue;
            displacements[bucket->id] = (unsigned char)displacement;
            for (size_t j = 0; j < bucket->count; ++j) {
                size_t index = bucket->entries[j], slot = (entries[index].hash % count + displacement) % count;
                entries[index].slot = slot;
                occupied[slot] = true;
            }
            found = true;
        }
        ok = found;
    }
    free(buckets);
    return ok;
}

static bool add(entry_t *entries, size_t *count, const char *name, string_t *body)
{
    /* Generator-only deduplication is bounded by ENTRY_LIMIT; generated runtime lookup has exactly one slot. */
    for (size_t i = 0; i < *count; ++i) {
        if (!strcmp(entries[i].name, name)) { string_free(entries[i].body); entries[i].body = body; return true; }
    }
    if (*count == ENTRY_LIMIT) { string_free(body); return false; }
    entries[*count] = (entry_t){.name = strdup(name), .body = body};
    return entries[(*count)++].name != NULL;
}

static bool align_entries(entry_t *entries, size_t count)
{
    string_t **fields[ENTRY_LIMIT] = {0};
    size_t field_counts[ENTRY_LIMIT] = {0}, widths[5] = {0};
    bool ok = true;
    for (size_t i = 0; ok && i < count; ++i) {
        const char *body = string_c_str(entries[i].body);
        const char *first = strchr(body, '{'), *last = strrchr(body, '}');
        string_t *record = string_new();
        ok = first && last && first < last && record &&
             !string_append_bytes(record, first + 1, (size_t)(last - first - 1));
        if (ok) fields[i] = string_split(record, ",", &field_counts[i]);
        string_free(record);
        ok = ok && fields[i] && field_counts[i] >= 3 && field_counts[i] <= 5;
        for (size_t j = 0; ok && j < field_counts[i]; ++j) {
            string_trim(fields[i][j]);
            size_t width = string_length(fields[i][j]);
            if (j + 1 < field_counts[i] && width > widths[j]) widths[j] = width;
        }
    }
    for (size_t i = 0; ok && i < count; ++i) {
        string_t *aligned = string_new_with("{ ");
        ok = aligned != NULL;
        for (size_t j = 0; ok && j < field_counts[i]; ++j) {
            ok = !string_append_string(aligned, fields[i][j]);
            if (j + 1 < field_counts[i]) {
                ok = ok && !string_append_char(aligned, ',');
                size_t padding = widths[j] - string_length(fields[i][j]) + 1;
                for (size_t k = 0; ok && k < padding; ++k) ok = !string_append_char(aligned, ' ');
            }
        }
        ok = ok && !string_append_cstr(aligned, " },");
        if (ok) {
            string_free(entries[i].body);
            entries[i].body = aligned;
        } else {
            string_free(aligned);
        }
    }
    for (size_t i = 0; i < count; ++i) string_split_free(fields[i], field_counts[i]);
    return ok;
}

static string_t *replace_range(string_t *source, const char *begin, const char *end, const string_t *replacement)
{
    if (!source || !replacement) {
        string_free(source);
        return NULL;
    }
    const char *text = string_c_str(source), *first = strstr(text, begin), *last = first ? strstr(first, end) : NULL;
    if (!first || !last) {
        string_free(source);
        return NULL;
    }
    string_t *out = string_new();
    if (!out || string_append_bytes(out, text, (size_t)(first - text)) ||
        string_append_string(out, replacement) || string_append_cstr(out, last + strlen(end))) {
        string_free(out);
        string_free(source);
        return NULL;
    }
    string_free(source);
    return out;
}

/* Rebuild parser registrations and report the exact occupied function-slot count. */
int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "src/expression/expr_stringin.c";
    string_t *source = read_source(path);
    entry_t entries[ENTRY_LIMIT] = {0};
    size_t count = 0;
    bool ok = source != NULL;
    const char *table = ok ? strstr(string_c_str(source), "static const func_entry_t s_funcs[") : NULL;
    const char *end = table ? strstr(table, "\n};") : NULL;
    const char *cursor = table;
    while (ok && cursor && end && cursor < end && (cursor = strstr(cursor, ".kw = \"")) && cursor < end) {
        const char *name = cursor + strlen(".kw = \""), *quote = strchr(name, '"');
        const char *line = quote ? strchr(quote, '\n') : NULL;
        if (!quote || !line || line > end) { ok = false; break; }
        char *key = strndup(name, (size_t)(quote - name));
        const char *body = cursor;
        while (body > table && body[-1] != '{') --body;
        string_t *record = string_new_with("{");
        ok = key && record && !string_append_bytes(record, body, (size_t)(line - body)) && add(entries, &count, key, record);
        free(key);
        cursor = line + 1;
    }
    ok = ok && count && align_entries(entries, count);
    uint32_t seed = UINT32_C(1250077460);
    unsigned char displacements[BUCKET_COUNT];
    bool placed = false;
    for (unsigned attempt = 0; ok && attempt < 65536; ++attempt) {
        seed = UINT32_C(1250077460) + attempt * UINT32_C(2654435769);
        if (place(entries, count, seed, displacements)) { placed = true; break; }
    }
    ok = ok && placed;
    if (ok) {
        string_t *replacement = string_sprintf("static const func_entry_t s_funcs[FUNC_TABLE_SIZE] = {\n");
        for (size_t slot = 0; slot < count; ++slot) {
            for (size_t i = 0; i < count; ++i)
                if (entries[i].slot == slot) string_append_format(replacement, "    [%3zu] = %S\n", slot, entries[i].body);
        }
        string_append_cstr(replacement, "};");
        source = replace_range(source, "static const func_entry_t s_funcs[FUNC_TABLE_SIZE] = {", "\n};", replacement);
        string_free(replacement);
        replacement = string_new_with("static const unsigned char s_func_displacements[FUNC_HASH_BUCKETS] = {\n");
        for (unsigned i = 0; i < BUCKET_COUNT; ++i) {
            if (!(i % 16)) string_append_cstr(replacement, "    ");
            string_append_format(replacement, "%u,%s", displacements[i], i % 16 == 15 ? "\n" : " ");
        }
        string_append_cstr(replacement, "};");
        source = replace_range(source, "static const unsigned char s_func_displacements[FUNC_HASH_BUCKETS] = {", "\n};", replacement);
        string_free(replacement);
        replacement = string_sprintf("#define FUNC_TABLE_SIZE %zu\n", count);
        source = replace_range(source, "#define FUNC_TABLE_SIZE ", "\n", replacement); string_free(replacement);
        replacement = string_sprintf("    unsigned hash = (%uu ^ (unsigned)length) * 16777619u;", seed);
        source = replace_range(source, "    unsigned hash = (", ";", replacement); string_free(replacement);
        file_t *file = file_new_cstr(path);
        ok = source && file && file_write_all_text(file, source);
        file_free(file);
        if (ok) printf("Expression functions: %zu occupied slots; no empty slots; seed %u\n", count, seed);
    }
    for (size_t i = 0; i < count; ++i) { free(entries[i].name); string_free(entries[i].body); }
    string_free(source);
    return ok ? 0 : 1;
}
