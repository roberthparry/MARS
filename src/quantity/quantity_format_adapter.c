/**
 * @file quantity_format_adapter.c
 * @brief Compile physical-unit suffixes and numeric masks for typed quantity formatting.
 *
 * Unit names and ordinary compound factors are resolved once per compiled field, through the existing unit
 * perfect hash and dimension parser. Scalar masks reuse a compiled number formatter. Rendering validates
 * dimensions and preserves affine temperature semantics without changing the quantity or requesting data.
 * Fractional unit factors that depend on precision are refreshed from their retained spelling when rendered.
 */
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "internal/number_internal.h"
#define MARS_QUANTITY_INTERNAL_ACCESS
#include "quantity_internal.h"

typedef enum { QUANTITY_FMT_VALUE, QUANTITY_FMT_DMS, QUANTITY_FMT_SI, QUANTITY_FMT_TEXT } quantity_fmt_kind_t;

typedef struct {
    quantity_unit_t unit;
    string_t *label;
    fmt_t *scalar;
    quantity_fmt_kind_t kind;
    style_t style;
    int places;
    bool target, attached, refresh, masked;
} quantity_fmt_plan_t;

static bool quantity_fmt_error(fmt_error_t *error, fmt_code_t code, const char *message)
{
    if (error)
        *error = (fmt_error_t){code, SIZE_MAX, SIZE_MAX, message};
    return false;
}

static fmt_syntax_t quantity_fmt_syntax(const char *text, size_t length)
{
    (void)text;
    (void)length;
    return FMT_SYNTAX_RAW;
}

static void quantity_fmt_release(void *prepared)
{
    quantity_fmt_plan_t *plan = prepared;
    quantity_unit_clear(&plan->unit);
    string_free(plan->label);
    fmt_free(plan->scalar);
    free(plan);
}

static unsigned quantity_fmt_word(const char *text, size_t length)
{
    static const char *const words[] = {"function", "expression", "si", "dms", "TeX"};
    if (!length)
        return 5;
    unsigned slot = (unsigned)(length + (unsigned char)text[0] + 4u * (unsigned char)text[length - 1]) % 5u;
    return strlen(words[slot]) == length && !memcmp(words[slot], text, length) ? slot : 5;
}

static bool quantity_fmt_target(quantity_fmt_plan_t *plan, const char *text, size_t length)
{
    string_t *name = string_new();
    if (!name || string_append_bytes(name, text, length) != 0) {
        string_free(name);
        return false;
    }
    bool ok = quantity_unit_parse(&plan->unit, name);
    if (ok) {
        plan->label = name;
        plan->target = true;
        plan->refresh = !num_is_exact(plan->unit.numerator) || !num_is_exact(plan->unit.denominator);
    } else {
        quantity_unit_clear(&plan->unit);
        string_free(name);
    }
    return ok;
}

/* Lexical boundaries are scanned once; unit names themselves use the owning module's checked perfect hash. */
static size_t quantity_fmt_boundary(const char *text, size_t length, bool *percentage)
{
    bool quoted = false, placeholder = false;
    for (size_t at = 0; at < length; ++at) {
        unsigned char c = (unsigned char)text[at];
        if ((c == '\\' || c == '_' || c == '*') && at + 1 < length) {
            ++at;
            while (at + 1 < length && ((unsigned char)text[at + 1] & 0xc0) == 0x80)
                ++at;
            continue;
        }
        if (c == '"') {
            quoted = !quoted;
            continue;
        }
        if (quoted)
            continue;
        if (c == '[') {
            const char *close = memchr(text + at + 1, ']', length - at - 1);
            if (!close)
                return length;
            at = (size_t)(close - text);
            continue;
        }
        if ((c == 'G' || c == 'g') && length - at >= 7) {
            static const char general[] = "general";
            size_t matched = 1;
            while (matched < 7 && tolower((unsigned char)text[at + matched]) == general[matched])
                ++matched;
            if (matched == 7) {
                at += 6;
                continue;
            }
        }
        if (c == '(' && at && strchr("0#?", text[at - 1])) {
            const char *close = memchr(text + at + 1, ')', length - at - 1);
            if (close && !memchr(text + at + 1, '/', (size_t)(close - text - at - 1))) {
                at = (size_t)(close - text);
                continue;
            }
        }
        if ((c == 'E' || c == 'e') && at + 2 < length && strchr("+-", text[at + 1]) && text[at + 2] == '0') {
            at += 2;
            while (at + 1 < length && text[at + 1] == '0')
                ++at;
            continue;
        }
        if (c == '%')
            *percentage = true;
        if (strchr("0#?", c))
            placeholder = true;
        bool unit_group = c == '(' && placeholder && at + 1 < length &&
                          (isalpha((unsigned char)text[at + 1]) || (unsigned char)text[at + 1] >= 128);
        if (isalpha(c) || c >= 128 || (placeholder && c == '1') || unit_group)
            return at;
    }
    return length;
}

static bool quantity_fmt_prepare(const fmt_options_t *options, void **prepared, fmt_error_t *error)
{
    /* Compiled plans outlive the caller's numerical scope and never capture a quantity value. */
    NUM_SCOPE_SUSPEND(suspended);
    quantity_fmt_plan_t *plan = calloc(1, sizeof *plan);
    *prepared = plan;
    if (!plan)
        return quantity_fmt_error(error, FMT_ERROR_MEMORY, "cannot allocate quantity format plan");
    plan->places = -1;
    const char *text = options->presentation;
    size_t length = strlen(text);
    if (length > 65536)
        return quantity_fmt_error(error, FMT_ERROR_RANGE, "quantity presentation exceeds 64 KiB");
    const char *word = text;
    size_t word_length = length;
    while (word_length && isspace((unsigned char)*word)) {
        ++word;
        --word_length;
    }
    while (word_length && isspace((unsigned char)word[word_length - 1]))
        --word_length;
    if (word_length > 1 && *word == '.') {
        char *end = NULL;
        errno = 0;
        unsigned long places = strtoul(word + 1, &end, 10);
        if (end != word + 1 && !errno && places <= 10000 && !strcmp(end, "dms")) {
            plan->places = (int)places;
            word = end;
            word_length = 3;
        }
    }
    unsigned token = quantity_fmt_word(word, word_length);
    if (token == 0 || token == 1 || token == 4) {
        static const style_t styles[] = {style_FUNCTION, style_EXPRESSION, style_UNBOUND, style_UNBOUND, style_LATEX};
        plan->kind = QUANTITY_FMT_TEXT;
        plan->style = styles[token];
        return true;
    }
    if (token == 3) {
        plan->kind = QUANTITY_FMT_DMS;
        return quantity_fmt_target(plan, "deg", 3) ||
               quantity_fmt_error(error, FMT_ERROR_MEMORY, "cannot prepare angular unit");
    }
    if (token == 2)
        plan->kind = QUANTITY_FMT_SI;
    else if (word_length && quantity_fmt_target(plan, word, word_length))
        length = 0;
    else if (word_length) {
        bool percentage = false;
        size_t boundary = quantity_fmt_boundary(text, length, &percentage);
        if (boundary < length) {
            if (!quantity_fmt_target(plan, text + boundary, length - boundary))
                return quantity_fmt_error(error, FMT_ERROR_ARGUMENT, "unknown quantity target unit or malformed mask");
            plan->attached = true;
            length = boundary;
        } else if (percentage) {
            if (!quantity_fmt_target(plan, "1", 1))
                return quantity_fmt_error(error, FMT_ERROR_MEMORY, "cannot prepare dimensionless percentage");
            plan->attached = true;
        }
    }
    if (token == 2)
        length = 0;
    plan->masked = length != 0;
    string_t *pattern = string_new_with("{value");
    bool ok = pattern && (!length || (string_append_cstr(pattern, ":mask:") >= 0 &&
               string_append_bytes(pattern, text, length) == 0)) && string_append_cstr(pattern, "}") >= 0;
    fmt_arg_t argument = FMT(value, NUM_ZERO);
    plan->scalar = ok ? fmt_compile(string_c_str(pattern), &argument, 1, error) : NULL;
    string_free(pattern);
    return plan->scalar != NULL || quantity_fmt_error(error, error && error->code ? error->code : FMT_ERROR_MEMORY,
                                                      "cannot compile quantity scalar mask");
}

static string_t *quantity_fmt_render(const void *data, const fmt_options_t *options, fmt_error_t *error)
{
    const quantity_t *quantity;
    memcpy(&quantity, data, sizeof quantity);
    const quantity_fmt_plan_t *plan = options->prepared;
    if (!quantity || !plan) {
        quantity_fmt_error(error, FMT_ERROR_ARGUMENT, "quantity is NULL or its format was not prepared");
        return NULL;
    }
    NUM_SCOPE(scope);
    if (plan->kind == QUANTITY_FMT_TEXT)
        return quantity_to_string(quantity, plan->style);
    quantity_t *coherent = plan->kind == QUANTITY_FMT_SI ? quantity_to_si(quantity) : NULL;
    const quantity_t *source = coherent ? coherent : quantity;
    if (plan->kind == QUANTITY_FMT_SI && !coherent)
        return NULL;
    quantity_unit_t refreshed = {0};
    const quantity_unit_t *unit = plan->target ? &plan->unit : &source->unit;
    bool valid = !plan->refresh || quantity_unit_parse(&refreshed, plan->label);
    if (plan->refresh)
        unit = &refreshed;
    valid = valid && quantity_dimensions_equal(&source->unit, unit) && (!source->point || unit->point_allowed);
    number_t value = valid ? quantity_convert_value(source->value, &source->unit, unit, source->point) : NUM_NAN;
    string_t *out = NULL;
    if (!valid || !num_is_finite(value))
        quantity_fmt_error(error, FMT_ERROR_TYPE, "quantity target unit is incompatible with its dimensions or kind");
    else if (plan->masked && !num_is_real(value))
        quantity_fmt_error(error, FMT_ERROR_TYPE, "quantity numeric masks require a real scalar");
    else if (plan->kind == QUANTITY_FMT_DMS) {
        if (!num_is_real(value))
            quantity_fmt_error(error, FMT_ERROR_TYPE, "DMS requires a finite real angle");
        else
            out = num_to_dms(value, false, plan->places);
    }
    else {
        fmt_arg_t argument = FMT(value);
        string_t *scalar = fmt_render(plan->scalar, &argument, 1, error);
        const string_t *label = plan->target ? plan->label : source->unit.name;
        bool dimensionless = !strcmp(string_c_str(label), "1");
        bool difference = !source->point && quantity_unit_is_temperature(unit);
        bool is_complex_value = !num_is_real(value);
        out = scalar ? string_new() : NULL;
        bool joined = out && (!difference || string_append_cstr(out, "difference(") >= 0) &&
                      (!is_complex_value || string_append_cstr(out, "(") >= 0) &&
                      string_append_string(out, scalar) >= 0 &&
                      (!is_complex_value || string_append_cstr(out, ")") >= 0) &&
                      (dimensionless || plan->attached || string_append_cstr(out, " ") >= 0) &&
                      (dimensionless || string_append_string(out, label) >= 0) &&
                      (!difference || string_append_cstr(out, ")") >= 0);
        if (!joined) {
            string_free(out);
            out = NULL;
        }
        string_free(scalar);
    }
    num_destroy(&value);
    quantity_unit_clear(&refreshed);
    quantity_free(coherent);
    return out;
}

static const fmt_adapter_t quantity_fmt_adapter = {
    .render = quantity_fmt_render,
    .numeric = true,
    .native_syntax = quantity_fmt_syntax,
    .prepare = quantity_fmt_prepare,
    .release = quantity_fmt_release,
};

/* Capture only a borrowed pointer; compiled formats own unit metadata independently of the quantity value. */
fmt_arg_t fmt_arg_quantity(const quantity_t *quantity)
{
    return fmt_arg_adapter(&quantity_fmt_adapter, &quantity, sizeof quantity);
}
