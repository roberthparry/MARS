/**
 * @file number2_format_printf.c
 * @brief Native printf-style Number2 output and shared human numerical presentation.
 *
 * Borrowed exact values retain their fraction spelling. Floating points use exact native decimal
 * rounding; named identities refine decimal endpoints. The existing string parser owns ordinary
 * conversions and this module consumes Number2 values by value for percent-n and percent-N.
 * This optional string-only object remains separate from typed cell-mask adapters.
 */
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string-t.h"
#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_FORMAT_INTERNAL_ACCESS
#include "number2_format_internal.h"

/* Fixed-point endpoints settle named decimal rounding without truncating an entered ordinary point. */
static char *floating_text(const numf_t *source, int precision, bool scientific)
{
    if (!numf_is_named(source)) return num2_float_format_text(source, precision, scientific);
    size_t digits = (size_t)precision;
    if (digits > (SIZE_MAX - 2000u) / 3322u) { errno = EOVERFLOW; return NULL; }
    size_t working = ((digits + 1) * 3322u + 999u) / 1000u + 64;
    uint64_t word = 1;
    while (working < SIZE_MAX / 2 && num2_precision_valid(working + 1)) {
        numf_t *snapshot = numf_with_precision(source, working), *unit = NULL, *lower = NULL, *upper = NULL;
        numf_view_t view;
        if (snapshot && numf_borrow(snapshot, &view)) unit = numf_from_words(&word, 1, view.scale, false, working + 1);
        if (unit) {
            lower = numf_binary(snapshot, unit, NUMF_SUBTRACT, working + 1);
            upper = numf_binary(snapshot, unit, NUMF_ADD, working + 1);
        }
        char *a = lower ? num2_float_format_text(lower, precision, scientific) : NULL;
        char *b = upper ? num2_float_format_text(upper, precision, scientific) : NULL;
        numf_free(snapshot); numf_free(unit); numf_free(lower); numf_free(upper);
        if (!a || !b) { free(a); free(b); return NULL; }
        bool same = !strcmp(a, b);
        free(b);
        if (same) return a;
        free(a);
        working *= 2;
    }
    errno = EOVERFLOW;
    return NULL;
}

/* Recursive component calls share the same dense representation dispatch as public output. */
static string_t *presentation_part(number2_t value, int precision, bool scientific, size_t surrounding_bits);

static string_t *floating_presentation(number2_t value, int precision, bool scientific, size_t surrounding_bits)
{
    (void)surrounding_bits;
    if (precision < 0) {
        size_t digits = num2_get_prec_digits(value);
        if (digits > INT_MAX - 2) { errno = EOVERFLOW; return NULL; }
        precision = (int)digits;
    }
    char *bytes = floating_text(num2_payload(&value), precision, scientific);
    string_t *result = bytes ? string_new_with(bytes) : NULL;
    free(bytes);
    return result;
}

static string_t *exact_presentation(number2_t value, int precision, bool scientific, size_t surrounding_bits)
{
    if (!scientific || !surrounding_bits) return num2_to_string(value);
    char *bytes = num2_exact_format_text(value, surrounding_bits, precision, true);
    string_t *result = bytes ? string_new_with(bytes) : NULL;
    free(bytes);
    return result;
}

/* Complex temporary owners stay in their owning dispatch entry rather than every scalar call frame. */
static string_t *complex_presentation(number2_t value, int precision, bool scientific, size_t surrounding_bits)
{
    (void)surrounding_bits;
    number2_t real = num2_real_part(value), imaginary = num2_imag_part(value);
    bool real_zero = num2_is_zero(real), imaginary_zero = num2_is_zero(imaginary);
    bool negative = num2_sign(imaginary) < 0;
    number2_t magnitude = num2_abs(imaginary);
    bool unit = num2_eq(magnitude, NUM2_ONE);
    size_t bits = num2_get_effective_prec_bits(value);
    string_t *a = presentation_part(real, precision, scientific, imaginary_zero ? 0 : bits);
    string_t *b = NULL, *result = NULL;
    if (!imaginary_zero && !unit) b = presentation_part(magnitude, precision, scientific, bits);
    if (a && (imaginary_zero || unit || b)) {
        if (imaginary_zero) { result = a; a = NULL; }
        else if (real_zero) result = unit ? string_new_with(negative ? "-i" : "i") :
                                             string_sprintf("%s%Si", negative ? "-" : "", b);
        else result = unit ? string_sprintf("%S%si", a, negative ? " - " : " + ") :
                             string_sprintf("%S%s%Si", a, negative ? " - " : " + ", b);
    }
    string_free(a); string_free(b);
    num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&magnitude);
    return result;
}

typedef string_t *(*presentation_method_t)(number2_t, int, bool, size_t);

static const presentation_method_t presentations[NUMBER2_KIND_COUNT] = {
    [NUMBER2_INTEGER]  = exact_presentation,
    [NUMBER2_U16]      = exact_presentation,
    [NUMBER2_I16]      = exact_presentation,
    [NUMBER2_U32]      = exact_presentation,
    [NUMBER2_I32]      = exact_presentation,
    [NUMBER2_U64]      = exact_presentation,
    [NUMBER2_I64]      = exact_presentation,
    [NUMBER2_U128]     = exact_presentation,
    [NUMBER2_I128]     = exact_presentation,
    [NUMBER2_RATIONAL] = exact_presentation,
    [NUMBER2_FLOAT]    = floating_presentation,
    [NUMBER2_COMPLEX]  = complex_presentation,
};

static string_t *presentation_part(number2_t value, int precision, bool scientific, size_t surrounding_bits)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (!backend) { errno = EINVAL; return NULL; }
    return presentations[backend->kind](value, precision, scientific, surrounding_bits);
}

/* Keep one numerical presentation implementation for typed adapters and retained printf conversions. */
string_t *num2_format_presentation(number2_t value, int precision, bool scientific)
{
    return presentation_part(value, precision, scientific, 0);
}

static int append_padding(string_t *text, size_t count, char fill)
{
    char padding[64];
    memset(padding, fill, sizeof(padding));
    while (count) {
        size_t chunk = count < sizeof(padding) ? count : sizeof(padding);
        if (string_append_chars(text, padding, chunk)) return -1;
        count -= chunk;
    }
    return 0;
}

static string_format_result_t printf_conversion(string_t *output, const string_format_spec_t *spec,
                                                 va_list arguments, void *context)
{
    (void)context;
    if (spec->conversion != 'n' && spec->conversion != 'N') return STRING_FORMAT_UNHANDLED;
    if (spec->length[0]) { errno = EINVAL; return STRING_FORMAT_ERROR; }
    int width = spec->width_from_argument ? va_arg(arguments, int) : spec->width;
    int precision = spec->precision_from_argument ? va_arg(arguments, int) : spec->precision;
    bool left = spec->flag_left || width < 0;
    size_t columns = width < 0 ? (size_t)(-(int64_t)width) : (size_t)width;
    if (columns > INT_MAX) { errno = EOVERFLOW; return STRING_FORMAT_ERROR; }
    number2_t value = va_arg(arguments, number2_t);
    string_t *core = num2_format_presentation(value, precision, spec->conversion == 'N');
    if (!core) return STRING_FORMAT_ERROR;
    if ((spec->flag_sign || spec->flag_space) && string_c_str(core)[0] != '-') {
        string_t *signed_core = string_sprintf("%c%S", spec->flag_sign ? '+' : ' ', core);
        string_free(core); core = signed_core;
        if (!core) return STRING_FORMAT_ERROR;
    }
    size_t bytes = string_byte_length(core), padding = columns > bytes ? columns - bytes : 0;
    const char *characters = string_c_str(core);
    size_t sign = !left && spec->flag_zero && (*characters == '-' || *characters == '+' || *characters == ' ');
    bool ok = (!sign || !string_append_chars(output, characters, sign)) &&
              (left || !append_padding(output, padding, spec->flag_zero ? '0' : ' ')) &&
              !(sign ? string_append_chars(output, characters + sign, bytes - sign) :
                       string_append_string(output, core)) &&
              (!left || !append_padding(output, padding, ' '));
    string_free(core);
    return ok ? STRING_FORMAT_HANDLED : STRING_FORMAT_ERROR;
}

/* Share the string module's parser while consuming borrowed Number2 arguments by value. */
string_t *num2_vsprintf_text(const char *format, va_list arguments)
{
    if (!format) { errno = EINVAL; return NULL; }
    return string_vsprintf_with_callback(format, arguments, printf_conversion, NULL);
}

/* Variadic ownership and error rules are identical to the va_list entry. */
string_t *num2_sprintf_text(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    string_t *result = num2_vsprintf_text(format, arguments);
    va_end(arguments);
    return result;
}

/* Preserve the full required byte count even when the caller requests a truncated copy. */
int num2_vsprintf(char *output, size_t capacity, const char *format, va_list arguments)
{
    if (capacity && !output) { errno = EINVAL; return -1; }
    string_t *text = num2_vsprintf_text(format, arguments);
    if (!text) return -1;
    size_t bytes = string_byte_length(text);
    if (bytes > INT_MAX) { string_free(text); errno = EOVERFLOW; return -1; }
    if (capacity) {
        size_t used = bytes < capacity - 1 ? bytes : capacity - 1;
        memcpy(output, string_c_str(text), used);
        output[used] = '\0';
    }
    string_free(text);
    return (int)bytes;
}

/* Format borrowed scalar arguments into the caller's bounded buffer. */
int num2_sprintf(char *output, size_t capacity, const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int result = num2_vsprintf(output, capacity, format, arguments);
    va_end(arguments);
    return result;
}

/* Retain the established printf-style entry without owning any argument or stream. */
int num2_printf(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    string_t *text = num2_vsprintf_text(format, arguments);
    va_end(arguments);
    if (!text) return -1;
    size_t bytes = string_byte_length(text);
    int result = bytes <= INT_MAX && fwrite(string_c_str(text), 1, bytes, stdout) == bytes ? (int)bytes : -1;
    if (bytes > INT_MAX) errno = EOVERFLOW;
    string_free(text);
    return result;
}
