/**
 * @file number2_format.c
 * @brief Optional number2 adapters for exact masks, mathematical text and atomic numerical input.
 *
 * Rendering imports native integer words or decimal coefficients without a floating-point conversion or
 * numerical round trip. Input uses the exact literal constructors through the scanner's staged callbacks.
 * This separate object leaves the standalone numerical library independent of MARS formatting.
 */
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_FORMAT_INTERNAL_ACCESS
#include "number2_format_internal.h"

_Static_assert(sizeof(number2_t) <= FMT_ADAPTER_CAPACITY, "Number2 handle exceeds the formatting payload capacity");

static bool validate(const fmt_options_t *options, fmt_error_t *error)
{
    const char *style = options->presentation;
    bool ordinary = !*style || !strcmp(style, "n") || !strcmp(style, "N");
    bool ok = options->mask || (!options->alternate &&
              (ordinary || !strcmp(style, "dms") || (options->precision < 0 && !strcmp(style, "d"))));
    if (!ok && error)
        *error = (fmt_error_t){FMT_ERROR_TYPE, SIZE_MAX, SIZE_MAX, "unsupported number2 exact presentation"};
    return ok;
}

static string_t *render(const void *data, const fmt_options_t *options, fmt_error_t *error)
{
    number2_t number;
    memcpy(&number, data, sizeof(number));
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!options->mask && !strcmp(options->presentation, "dms")) {
        string_t *text = num2_to_dms(number, true, options->precision);
        if (!text && error) {
            fmt_code_t code = errno == ENOMEM ? FMT_ERROR_MEMORY :
                              errno == EOVERFLOW ? FMT_ERROR_RANGE : FMT_ERROR_ARGUMENT;
            *error = (fmt_error_t){code, SIZE_MAX, SIZE_MAX, "number2 angle presentation failed"};
        }
        return text;
    }
    if (!options->mask && (options->presentation[0] == 'n' || options->presentation[0] == 'N')) {
        string_t *text = num2_format_presentation(number, options->precision, options->presentation[0] == 'N');
        if (!text && error) {
            fmt_code_t code = errno == ENOMEM ? FMT_ERROR_MEMORY :
                              errno == EOVERFLOW ? FMT_ERROR_RANGE : FMT_ERROR_ARGUMENT;
            *error = (fmt_error_t){code, SIZE_MAX, SIZE_MAX, "number2 numerical presentation failed"};
        }
        return text;
    }
    if (backend && backend->kind == NUMBER2_COMPLEX && options->mask) {
        number2_t real = num2_real_part(number), imaginary = num2_imag_part(number);
        bool negative = num2_sign(imaginary) < 0;
        number2_t magnitude = num2_abs(imaginary);
        string_t *result = render(&real, options, error), *part = render(&magnitude, options, error);
        if (!result || !part || string_append_cstr(result, negative ? " - " : " + ") ||
            string_append_string(result, part) || string_append_char(result, 'i')) {
            string_free(result);
            result = NULL;
        }
        string_free(part);
        num2_destroy(&real);
        num2_destroy(&imaginary);
        num2_destroy(&magnitude);
        return result;
    }
    if (backend && backend->kind == NUMBER2_FLOAT && options->mask) {
        if (!num2_is_finite(number))
            return fmt_mask_real(options, num2_to_double(number), error);
        number2_t n = {0}, d = {0};
        number2_integer_view_t a, b;
        numf_view_t value;
        string_t *result = NULL;
        if (num2_float_ratio(number, &n, &d) && num2_integer_borrow(&n, &a) && num2_integer_borrow(&d, &b) &&
            numf_borrow(num2_payload(&number), &value))
            result = fmt_mask_ratio_words(options, a.words, a.count, b.words, b.count, value.negative, error);
        num2_destroy(&n);
        num2_destroy(&d);
        return result;
    }
    if (backend && backend->kind == NUMBER2_RATIONAL && options->mask) {
        numq_view_t view;
        if (!numq_borrow(num2_payload(&number), &view))
            return NULL;
        return fmt_mask_ratio_words(options, view.numerator, view.numerator_count, view.denominator,
                                    view.denominator_count, view.negative, error);
    }
    if (backend && backend->kind == NUMBER2_RATIONAL && !options->mask)
        return num2_to_string(number);
    char *text = num2_to_c_string(number);
    if (!text) {
        if (error) {
            fmt_code_t code = errno == ENOMEM ? FMT_ERROR_MEMORY :
                              errno == EOVERFLOW ? FMT_ERROR_RANGE : FMT_ERROR_ARGUMENT;
            *error = (fmt_error_t){code, SIZE_MAX, SIZE_MAX, "number2 decimal conversion failed"};
        }
        return NULL;
    }
    bool negative = text[0] == '-';
    const char *digits = text + negative;
    size_t count = strlen(digits);
    string_t *result = NULL;
    if (!options->mask)
        result = string_new_with(text);
    else if (count <= INT_MAX)
        result = fmt_mask_decimal(options, digits, (int)count, negative, error);
    else if (error)
        *error = (fmt_error_t){FMT_ERROR_RANGE, SIZE_MAX, SIZE_MAX, "number2 decimal coefficient is too long"};
    free(text);
    return result;
}

/* Reserve a native sexagesimal suffix before the shared compiler considers spreadsheet date masks. */
static fmt_syntax_t native_syntax(const char *text, size_t length)
{
    if (length < 3 || memcmp(text + length - 3, "dms", 3))
        return FMT_SYNTAX_DEFAULT;
    if (length > 3) {
        unsigned char before = (unsigned char)text[length - 4];
        if ((before >= 'a' && before <= 'z') || (before >= 'A' && before <= 'Z') || before == '_')
            return FMT_SYNTAX_DEFAULT;
    }
    /* Explicit mask syntax may occur after alignment or colour prefixes; its bounded text must be inspected. */
    for (size_t i = 0; i + 5 <= length; ++i)
        if (text[i] == 'm' && !memcmp(text + i, "mask:", 5)) return FMT_SYNTAX_DEFAULT;
    return FMT_SYNTAX_OPTIONS;
}

static const fmt_adapter_t adapter = {.validate = validate, .render = render, .numeric = true,
                                      .native_syntax = native_syntax};

/* Capture the opaque handle without allocation or ownership transfer. */
fmt_arg_t fmt_arg_number2(number2_t value)
{
    return fmt_arg_adapter(&adapter, &value, sizeof(value));
}

static bool scan_parse(const string_t *text, const fmt_options_t *options, void **prepared, fmt_error_t *error)
{
    const char *style = options->presentation;
    if (*style && strcmp(style, "n") && strcmp(style, "N")) {
        *error = (fmt_error_t){FMT_ERROR_TYPE, SIZE_MAX, SIZE_MAX, "unsupported numerical input presentation"};
        return false;
    }
    number2_t *value = malloc(sizeof(*value));
    if (!value) {
        *error = (fmt_error_t){FMT_ERROR_MEMORY, SIZE_MAX, SIZE_MAX, "cannot stage exact-number input"};
        return false;
    }
    *prepared = value;
    errno = 0;
    *value = num2_create_from_text(text);
    if (num2_is_valid(*value))
        return true;
    fmt_code_t code = errno == ENOMEM ? FMT_ERROR_MEMORY : errno == EOVERFLOW ? FMT_ERROR_RANGE : FMT_ERROR_ARGUMENT;
    *error = (fmt_error_t){code, SIZE_MAX, SIZE_MAX, "invalid numerical literal input"};
    return false;
}

static void scan_commit(void *destination, void *prepared)
{
    number2_t previous;
    memcpy(&previous, destination, sizeof(previous));
    num2_destroy(&previous);
    memcpy(destination, prepared, sizeof(previous));
    *(number2_t *)prepared = (number2_t){0};
}

static void scan_release(void *prepared)
{
    num2_destroy(prepared);
    free(prepared);
}

/* Register exact literal input through the generic scanner's staged ownership contract. */
const fmt_scan_adapter_t *fmt_scan_adapter_number2(void)
{
    static const fmt_scan_adapter_t input = {.size = sizeof(number2_t), .parse = scan_parse,
                                            .commit = scan_commit, .release = scan_release};
    return &input;
}
