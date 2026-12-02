/**
 * @file calc_format.c
 * @brief Full-precision display and parseable clipboard presentation for calculator answers.
 *
 * Ordinary display uses decimals while preserving native exact values. Explicit fraction and percentage views
 * change presentation only; DMS conversion belongs to calc_angles.c.
 * Clipboard output extracts exact rational components and writes
 * ordinary numeric input syntax so copying and pasting does not lose exactness. Formatting borrows controller
 * values, uses temporary rounded copies where needed, restores the caller's numeric context and never reconstructs operands.
 */
#include "format-t.h"
#include "mars_precision.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "internal/number_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_internal.h"

static string_t *calc_decimal_real(number_t value, unsigned precision)
{
    if (!num_is_exact(value) || num_is_integer(value))
        return num_to_string(value);
    number_t rounded = num_as_inexact_real_prec(value, precision);
    string_t *text = num_is_finite(rounded) ? num_to_string(rounded) : NULL;
    num_destroy(&rounded);
    return text;
}

/* Decimal rendering is independent of the owning exact value and never becomes a calculation operand. */
string_t *calc_value_text(number_t value, unsigned precision)
{
    if (!num_is_finite(value) || precision < 53 || precision > 262144)
        return NULL;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(precision);
    number_t real = num_real_part(value);
    string_t *text = calc_decimal_real(real, precision);
    if (text && !num_is_real(value)) {
        number_t imaginary = num_imag_part(value), magnitude = num_abs(imaginary);
        bool negative = num_lt(imaginary, NUM_ZERO), unit = num_eq(magnitude, NUM_ONE), zero_real = num_is_zero(real);
        string_t *imaginary_text = unit ? string_new() : calc_decimal_real(magnitude, precision);
        string_t *complex = imaginary_text ?
            fmt_string("{real}{sign}{imaginary}i", FMT(real, zero_real ? "" : string_c_str(text)),
                        FMT(sign, zero_real ? (negative ? "-" : "") : (negative ? " - " : " + ")),
                        FMT(imaginary, imaginary_text)) : NULL;
        string_free(imaginary_text);
        num_destroy(&magnitude);
        num_destroy(&imaginary);
        string_free(text);
        text = complex;
    }
    num_destroy(&real);
    num_set_default_prec_bits(saved);
    return text;
}

/* Keep the result's exact representation while presenting rational parts in decimal by default. */
string_t *calc_result_text(const calc_t *calculator)
{
    number_t value = calc_borrow_result(calculator);
    return calc_value_text(value, calc_precision(calculator));
}

static string_t *calc_fraction_text(const calc_t *calculator)
{
    number_t value = calc_borrow_result(calculator);
    return num_is_finite(value) ? num_to_string(value) : NULL;
}

static string_t *calc_percent_text(const calc_t *calculator)
{
    number_t value = calc_borrow_result(calculator);
    if (!num_is_finite(value) || !num_is_real(value))
        return NULL;
    size_t saved = num_get_default_prec_bits(), bits = num_get_prec_bits(value);
    if (!bits)
        bits = calc_precision(calculator);
    num_set_default_prec_bits(bits);
    number_t hundred = num_create_from_long(100), scaled = num_mul(value, hundred);
    string_t *decimal = calc_value_text(scaled, (unsigned)bits);
    string_t *text = decimal ? fmt_string("{decimal}%", FMT(decimal)) : NULL;
    string_free(decimal);
    num_destroy(&scaled);
    num_destroy(&hundred);
    num_set_default_prec_bits(saved);
    return text;
}

static string_t *calc_dms_text(const calc_t *calculator)
{
    number_t value = calc_borrow_result(calculator);
    size_t bits = num_get_prec_bits(value);
    unsigned digits = mars_precision_digits(bits ? (unsigned)bits : calc_precision(calculator));
    return calc_result_dms_text(calculator, digits > 6 ? digits - 6 : 0);
}

/* The four presentation choices share one bounded native dispatch without altering calculator state. */
string_t *calc_result_present(const calc_t *calculator, calc_presentation_t presentation)
{
    static string_t *(*const render[CALC_PRESENTATION_COUNT])(const calc_t *) = {
        [CALC_DECIMAL ] = calc_result_text,
        [CALC_FRACTION] = calc_fraction_text,
        [CALC_PERCENT ] = calc_percent_text,
        [CALC_DMS     ] = calc_dms_text
    };
    return calculator && (unsigned)presentation < CALC_PRESENTATION_COUNT ? render[presentation](calculator) : NULL;
}

static string_t *calc_real_input_text(number_t value)
{
    number_t numerator = NUM_NAN, denominator = NUM_NAN;
    if (!num_get_fraction_parts(value, &numerator, &denominator)) {
        string_t *text = num_to_string(value);
        if (text && !num_is_exact(value) && num_is_zero(value) && string_append_cstr(text, ".0") < 0) {
            string_free(text);
            return NULL;
        }
        return text;
    }
    string_t *top = num_to_string(numerator), *bottom = num_to_string(denominator);
    string_t *text = top && bottom ?
        (num_eq(denominator, NUM_ONE) ? string_clone(top) : fmt_string("{top}/{bottom}", FMT(top), FMT(bottom))) : NULL;
    string_free(bottom);
    string_free(top);
    num_destroy(&denominator);
    num_destroy(&numerator);
    return text;
}

/* Clipboard text uses numeric input syntax rather than presentation-only fraction glyphs. */
string_t *calc_result_input_text(const calc_t *calculator)
{
    number_t value = calc_borrow_result(calculator);
    if (!num_is_finite(value))
        return NULL;
    number_t real = num_real_part(value);
    string_t *real_text = calc_real_input_text(real);
    num_destroy(&real);
    if (!real_text || num_is_real(value))
        return real_text;
    number_t imaginary = num_imag_part(value);
    string_t *imaginary_text = calc_real_input_text(imaginary);
    num_destroy(&imaginary);
    string_t *text = imaginary_text ? fmt_string("({real_text})+({imaginary_text})*i",
                                                FMT(real_text), FMT(imaginary_text)) : NULL;
    string_free(imaginary_text);
    string_free(real_text);
    return text;
}
