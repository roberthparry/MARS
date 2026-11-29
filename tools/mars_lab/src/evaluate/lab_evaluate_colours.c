/**
 * @file lab_evaluate_colours.c
 * @brief Merge native binding roles with lossless Lab display metadata.
 *
 * Worker records describe exact segments produced by the mathematical renderer.
 * This adapter validates their concatenation and merges them with existing
 * lexical spans in one bounded pass. It never recognises binding syntax or
 * evaluates mathematics. CSS classes defer colours to the current theme.
 */
#include <string.h>

#include "string-t.h"
#define MARS_LAB_EVALUATE_INTERNAL_ACCESS
#include "lab_evaluate_internal.h"
#define MARS_LAB_PRESENTATION_INTERNAL_ACCESS
#include "lab_presentation_internal.h"
#define MARS_LAB_SYNTAX_INTERNAL_ACCESS
#include "lab_syntax_internal.h"

static bool binding_record_valid(const json_t *record)
{
    const string_t *source = json_string_value(lab_eval_get(record, "source"));
    const json_t *spans = lab_eval_get(record, "spans");
    size_t count = json_array_size(spans), offset = 0u;
    if (!source || !count || count > 1024u || string_byte_length(source) > 65536u ||
        strlen(string_c_str(source)) != string_byte_length(source))
        return false;
    for (size_t i = 0u; i < count; ++i) {
        const json_t *span = json_array_get(spans, i);
        const string_t *text = json_string_value(lab_eval_get(span, "text"));
        const char *role = lab_eval_text(span, "binding");
        size_t length = text ? string_byte_length(text) : 0u;
        if (!length || length > string_byte_length(source) - offset ||
            (*role && strcmp(role, "constant") && strcmp(role, "variable")) ||
            memcmp(string_c_str(source) + offset, string_c_str(text), length))
            return false;
        offset += length;
    }
    return offset == string_byte_length(source);
}

/* Index only exact, bounded native records; ordinary result fields stay unchanged. */
json_t *lab_pres_binding_styles(const json_t *fields)
{
    const string_t *records = json_string_value(lab_eval_get(fields, "binding_styles"));
    json_t *index = json_new_object();
    size_t count = 0u;
    string_t **lines = records ? string_split(records, "\n", &count) : NULL;
    bool ok = index && (!records || !string_byte_length(records) || lines);
    /* A calculation supplies a small fixed family of cards and derived renderings. */
    for (size_t i = 0u; ok && i < count && i < 64u; ++i) {
        if (string_byte_length(lines[i]) > 1048576u)
            continue;
        json_t *record = json_from_text(lines[i]);
        if (binding_record_valid(record)) {
            const string_t *source = json_string_value(lab_eval_get(record, "source"));
            ok = json_object_set(index, source, record);
        }
        json_free(record);
    }
    string_split_free(lines, count);
    if (!ok) {
        json_free(index);
        return NULL;
    }
    return index;
}

/* Split lexical spans only at native binding boundaries, preserving exact Unicode bytes. */
bool lab_pres_binding_markup(json_t *entry, const json_t *styles)
{
    const string_t *source = json_string_value(lab_eval_get(entry, "source"));
    const json_t *record = source ? json_object_get(styles, source) : NULL;
    const json_t *roles = lab_eval_get(record, "spans"), *tokens = lab_eval_get(entry, "spans");
    size_t role_count = json_array_size(roles), token_count = json_array_size(tokens);
    if (!role_count || !token_count)
        return true;
    json_t *merged = json_new_array();
    size_t r = 0u, t = 0u, role_used = 0u, token_used = 0u;
    bool ok = merged != NULL;
    while (ok && r < role_count && t < token_count) {
        const json_t *role = json_array_get(roles, r), *token = json_array_get(tokens, t);
        const string_t *role_text = json_string_value(lab_eval_get(role, "text"));
        const string_t *token_text = json_string_value(lab_eval_get(token, "text"));
        size_t available = string_byte_length(role_text) - role_used;
        size_t length = string_byte_length(token_text) - token_used;
        if (available < length)
            length = available;
        if (!length || memcmp(string_c_str(role_text) + role_used, string_c_str(token_text) + token_used, length)) {
            json_free(merged);
            return true;
        }
        string_t *text = string_substr(token_text, token_used, length);
        json_t *span = json_new_object();
        ok = text && span && lab_eval_set(span, "text", string_c_str(text)) &&
             lab_eval_set(span, "kind", lab_eval_text(token, "kind")) &&
             lab_eval_set(span, "binding", lab_eval_text(role, "binding"));
        const char *display = lab_eval_text(token, "display");
        if (ok && *display)
            ok = lab_eval_set(span, "display", display);
        if (!lab_pres_append(merged, span))
            ok = false;
        string_free(text);
        role_used += length;
        token_used += length;
        if (role_used == string_byte_length(role_text)) {
            ++r;
            role_used = 0u;
        }
        if (token_used == string_byte_length(token_text)) {
            ++t;
            token_used = 0u;
        }
    }
    if (ok && r == role_count && t == token_count)
        ok = lab_pres_syntax_html(entry, merged) && lab_eval_put(entry, "spans", json_clone(merged));
    json_free(merged);
    return ok;
}
