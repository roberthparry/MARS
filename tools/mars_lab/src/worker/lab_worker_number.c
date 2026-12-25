/**
 * @file lab_worker_number.c
 * @brief Human-readable numerical values for native Lab result cards.
 *
 * Keeps significant digits supplied by the number module, uses ordinary decimal
 * notation where practical, and writes small magnitudes with Unicode powers of
 * ten. Real and imaginary components are formatted independently; no nonzero
 * component is discarded. This presentation helper does not alter stored values
 * or original calculation sources. Exceptionally large integer records use the
 * native bounded scientific formatter before transport. Numerical error
 * visibility uses the requested absolute/relative accuracy, with three significant
 * digits for a visible estimate, without changing the estimate itself.
 */

#include "number-t.h"
#include "string-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "internal/number_internal.h"
#define MARS_SHARED_NUMBER_FORMAT_INTERNAL_ACCESS
#include "internal/number_format_internal.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_LAB_WORKER_INTERNAL_ACCESS
#include "lab_worker_internal.h"

/* Keep guarded arithmetic and every native numeric renderer on the same selected precision. */
void lab_worker_set_precision(int digits)
{
    if (digits <= 0)
        return;
    num_set_default_prec_digits((size_t)digits + 8u);
    expr_set_large_integer_precision_local(digits);
}

/* Keep source records bounded before any mode-specific layout or transport encoding. */
string_t *lab_worker_number_source_text(number_t value)
{
    int digits = expr_get_large_integer_precision_local();
    if (digits <= 0)
        digits = (int)num_get_default_prec_digits();
    return num_is_real(value) && num_is_exact(value) && num_is_integer(value)
               ? numi_format_integer_display_text(value, digits) : num_to_string(value);
}

static string_t *lab_worker_number_real(number_t value, int precision, bool expand_positive)
{
    string_t *raw = num_is_exact(value) && num_is_integer(value)
                        ? numi_format_integer_display_text(value, precision)
                        : num_sprintf_text("%.*n", precision, value);
    string_view_t view = string_view_all(raw);
    size_t length = string_view_length(view), marker = 0u;
    unsigned char byte = 0u;
    while (marker < length && string_view_peek_ascii(view, marker, &byte) && byte != 'e' && byte != 'E')
        ++marker;
    if (!raw || marker == length)
        return raw;

    size_t position = marker + 1u;
    bool negative = string_view_peek_ascii(view, position, &byte) && byte == '-';
    if (string_view_peek_ascii(view, position, &byte) && (byte == '+' || byte == '-'))
        ++position;
    size_t exponent_start = position, exponent = 0u;
    while (string_view_peek_ascii(view, position, &byte) && byte >= '0' && byte <= '9') {
        /* Saturate: never expand unbounded decimal output for enormous exponents. */
        exponent = exponent <= 4096u ? exponent * 10u + (size_t)(byte - '0') : 4097u;
        ++position;
    }
    if (position != length || position == exponent_start)
        return raw;

    string_t *out = string_new();
    bool ok = out != NULL;
    if (expand_positive && !negative && exponent <= 4096u) {
        size_t digits = 0u;
        for (size_t i = 0u; ok && i < marker; ++i) {
            string_view_peek_ascii(view, i, &byte);
            if (byte == '.')
                continue;
            ok = string_append_char(out, (char)byte) == 0;
            digits += byte >= '0' && byte <= '9';
        }
        while (ok && digits++ < exponent + 1u)
            ok = string_append_char(out, '0') == 0;
    } else {
        static const char *const superscripts[] = {"⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹"};
        string_view_t mantissa = string_view_slice(view, 0u, marker);
        ok = ok && string_append_format(out, "%W×10%s", mantissa, negative ? "⁻" : "") >= 0;
        while (exponent_start + 1u < length &&
               string_view_peek_ascii(view, exponent_start, &byte) && byte == '0')
            ++exponent_start;
        for (size_t i = exponent_start; ok && i < length; ++i) {
            string_view_peek_ascii(view, i, &byte);
            ok = string_append_cstr(out, superscripts[byte - '0']) == 0;
        }
    }
    string_free(raw);
    if (!ok) {
        string_free(out);
        out = NULL;
    }
    return out;
}

/* Format borrowed values without changing their precision, exactness or components. */
string_t *lab_worker_number_text(number_t value, int precision)
{
    if (precision <= 0)
        precision = (int)num_get_default_prec_digits();
    if (num_is_real(value) || !num_is_finite(value))
        return lab_worker_number_real(value, precision, true);

    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    number_t magnitude = num_abs(imaginary);
    /* Match number's complex formatting: render components at the requested working precision. */
    size_t bits = num_get_effective_prec_bits(value);
    number_t real_decimal = num_as_inexact_real_prec(real, bits);
    number_t imag_decimal = num_as_inexact_real_prec(magnitude, bits);
    string_t *a = num_is_zero(real) ? string_new() : lab_worker_number_real(real_decimal, precision, true);
    string_t *b = num_is_one(magnitude) ? string_new() : lab_worker_number_real(imag_decimal, precision, true);
    bool negative = num_sign(imaginary) < 0;
    const char *separator = num_is_zero(real) ? (negative ? "-" : "") : (negative ? " - " : " + ");
    string_t *out = a && b ? string_sprintf("%S%s%Si", a, separator, b) : NULL;
    string_free(b);
    string_free(a);
    num_destroy(&imag_decimal);
    num_destroy(&real_decimal);
    num_destroy(&magnitude);
    num_destroy(&imaginary);
    num_destroy(&real);
    return out;
}

/* Keep numerical diagnostics visible unless their finite estimate is below the requested accuracy. */
bool lab_worker_error_visible(number_t value, number_t error, int precision)
{
    if (precision <= 0)
        precision = (int)num_get_default_prec_digits();
    if (!num_is_finite(value) || !num_is_finite(error) || !num_is_real(error) || num_sign(error) < 0)
        return true;
    /* Scale the error by an integer power: an exactly equal rational must not disappear through rounding. */
    number_t digits = num_create_from_long(precision), scale = num_pow(NUM_TEN, digits);
    number_t scaled_error = num_mul(error, scale), magnitude = num_abs(value);
    bool visible = !num_is_finite(scaled_error) || !num_is_finite(magnitude) ||
                   !num_lt(scaled_error, num_gt(magnitude, NUM_ONE) ? magnitude : NUM_ONE);
    num_destroy(&scaled_error);
    num_destroy(&magnitude);
    num_destroy(&scale);
    num_destroy(&digits);
    return visible;
}

/* Round displayed estimates only after comparing their full values with the requested accuracy. */
string_t *lab_worker_error_text(number_t value, number_t error, int precision)
{
    if (!lab_worker_error_visible(value, error, precision))
        return string_new();
    /* Select decimal presentation explicitly for exact fractions and integer estimates too. */
    size_t bits = num_get_effective_prec_bits(error);
    number_t decimal = num_is_real(error) ? num_as_inexact_real_prec(error, bits) :
                                          num_as_complex_prec(error, bits);
    string_t *text = num_is_real(decimal) || !num_is_finite(decimal)
                         ? lab_worker_number_real(decimal, 3, false) : lab_worker_number_text(decimal, 3);
    num_destroy(&decimal);
    return text;
}
