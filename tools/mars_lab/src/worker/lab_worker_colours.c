/**
 * @file lab_worker_colours.c
 * @brief Preserve native binding roles alongside plain Lab result source.
 *
 * Uses the expression, equation and matrix renderers' structural binding prefixes to
 * collect exact text segments. The worker emits bounded JSON records; the
 * presentation adapter escapes them and the selected browser theme supplies
 * colours. No mathematical text is parsed, evaluated or substituted here.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_SHARED_EQUATION_INTERNAL_ACCESS
#include "internal/equation_internal.h"
#define MARS_SHARED_MATRIX_INTERNAL_ACCESS
#include "internal/matrix_internal.h"
#define MARS_LAB_WORKER_INTERNAL_ACCESS
#include "lab_worker_internal.h"

static const expr_text_colours_t binding_markers = {
    .constant = "\033]mars:constant\007", .variable = "\033]mars:variable\007", .restore = "\033]mars:end\007"
};

static bool binding_segment(json_t *spans, string_t *source, const char *begin, size_t length, const char *role)
{
    if (!length)
        return true;
    string_t *text = string_new();
    string_t *text_key = string_new_with("text"), *role_key = string_new_with("binding");
    string_t *role_text = string_new_with(role);
    bool copied = text && !string_append_bytes(text, begin, length);
    json_t *span = json_new_object(), *value = copied ? json_new_string(text) : NULL;
    json_t *kind = role_text ? json_new_string(role_text) : NULL;
    bool ok = text && text_key && role_key && span && value && kind &&
              !string_append_string(source, text) && json_object_set(span, text_key, value) &&
              json_object_set(span, role_key, kind) && json_array_append(spans, span);
    string_free(text);
    string_free(text_key);
    string_free(role_key);
    string_free(role_text);
    json_free(span);
    json_free(value);
    json_free(kind);
    return ok;
}

/* Consume one native rendering and keep its role annotations out of copied source. */
static char *binding_text(string_t *rendered)
{
    if (!rendered)
        return NULL;
    if (!strstr(string_c_str(rendered), "\033]mars:")) {
        char *copy = strdup(string_c_str(rendered));
        string_free(rendered);
        return copy;
    }
    const char *input = string_c_str(rendered), *begin = input, *role = "";
    string_t *source = string_new();
    json_t *spans = json_new_array();
    bool ok = source && spans, annotated = false;
    while (ok && *input) {
        if ((unsigned char)*input != 27u) {
            ++input;
            continue;
        }
        const char *next_role = NULL;
        size_t width = 0u;
        if (!strncmp(input, binding_markers.constant, strlen(binding_markers.constant))) {
            next_role = "constant";
            width = strlen(binding_markers.constant);
        } else if (!strncmp(input, binding_markers.variable, strlen(binding_markers.variable))) {
            next_role = "variable";
            width = strlen(binding_markers.variable);
        } else if (!strncmp(input, binding_markers.restore, strlen(binding_markers.restore))) {
            next_role = "";
            width = strlen(binding_markers.restore);
        } else {
            ++input;
            continue;
        }
        ok = binding_segment(spans, source, begin, (size_t)(input - begin), role);
        annotated = true;
        role = next_role;
        begin = input += width;
    }
    ok = ok && binding_segment(spans, source, begin, (size_t)(input - begin), role);
    char *copy = ok ? strdup(string_c_str(source)) : NULL;
    if (copy && annotated && string_byte_length(source) <= 65536u && json_array_size(spans) <= 1024u) {
        json_t *record = json_new_object(), *text = json_new_string(source);
        string_t *source_key = string_new_with("source"), *spans_key = string_new_with("spans");
        bool ready = record && text && source_key && spans_key && json_object_set(record, source_key, text) &&
                     json_object_set(record, spans_key, spans);
        string_t *encoded = ready ? json_to_string(record) : NULL;
        if (encoded)
            printf("binding_style  %s\n", string_c_str(encoded));
        string_free(encoded);
        string_free(source_key);
        string_free(spans_key);
        json_free(text);
        json_free(record);
    }
    string_free(rendered);
    string_free(source);
    json_free(spans);
    return copy;
}

/* Render source and semantic binding segments through the same native traversal. */
char *lab_worker_expression_text(const expr_t *expression, style_t style)
{
    if (style != style_EXPRESSION)
        return expr_to_string(expression, style);
    return binding_text(expr_to_text_coloured(expression, style, &binding_markers));
}

/* Preserve equation binding roles using the native equation renderer. */
char *lab_worker_equation_text(const equation_t *equation, style_t style)
{
    return binding_text(equ_to_text_coloured(equation, style,
                        style == style_EXPRESSION ? &binding_markers : NULL));
}

static string_t *matrix_binding_text(const matrix_t *matrix, mat_string_style_t style, const char *name)
{
    string_t *text = mat_to_text_coloured(matrix, style, style == MAT_STRING_FUNCTION ? NULL : &binding_markers);
    if (text && style == MAT_STRING_FUNCTION && name) {
        string_t *declaration = string_sprintf("matrix %s(", name), *output = string_sprintf("output(%s(", name);
        bool ok = declaration && output && string_replace(text, "matrix mat(", string_c_str(declaration)) >= 0 &&
                  string_replace(text, "output(mat(", string_c_str(output)) >= 0;
        string_free(declaration);
        string_free(output);
        if (!ok) {
            string_free(text);
            return NULL;
        }
    }
    return text;
}

/* Preserve matrix binding roles for every card, including named decomposition Functions. */
char *lab_worker_matrix_text(const matrix_t *matrix, mat_string_style_t style, const char *name)
{
    return binding_text(matrix_binding_text(matrix, style, name));
}

/* Assemble decomposition cards before extracting roles so their complete source has matching metadata. */
char *lab_worker_matrix_pair_text(const matrix_t *values, const matrix_t *vectors, mat_string_style_t style)
{
    string_t *first = matrix_binding_text(values, style, "eigenvalues");
    string_t *second = matrix_binding_text(vectors, style, "eigenvectors");
    string_t *combined = first && second ? string_sprintf(style == MAT_STRING_FUNCTION ? "%S\n\n%S" :
                                                         "eigenvalues\n%S\neigenvectors\n%S", first, second) : NULL;
    string_free(first);
    string_free(second);
    return binding_text(combined);
}
