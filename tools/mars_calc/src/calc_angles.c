/**
 * @file calc_angles.c
 * @brief Native angle conversions, DMS input and precision-preserving sexagesimal result presentation.
 *
 * Uses number_t throughout decomposition and conversion. Formatting rounds total arcseconds before splitting
 * components, so carries never produce sixty seconds/minutes. Presentation never replaces a stored operand.
 */
#include <math.h>
#include <stdint.h>

#include "format-t.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_angles_internal.h"

static bool calc_angle_negative(number_t value)
{
    return num_lt(value, NUM_ZERO) || (num_is_zero(value) && signbit(num_to_double(value)));
}

static number_t calc_angle_pi(number_t value)
{
    size_t bits = num_get_effective_prec_bits(value), current = num_get_default_prec_bits();
    return num_const_prec(NUM_PI, bits > current ? bits : current);
}

/* The table encodes twice the result; 127 denotes a pole. Reduce the exact integer before dividing. */
bool calc_angle_cardinal(calc_angle_role_t role, number_t degrees, number_t *result)
{
    static const int8_t halves[][4] = {
        [CALC_ANGLE_SIN        - CALC_ANGLE_SIN] = {  0,   2,   0,  -2},
        [CALC_ANGLE_COS        - CALC_ANGLE_SIN] = {  2,   0,  -2,   0},
        [CALC_ANGLE_TAN        - CALC_ANGLE_SIN] = {  0, 127,   0, 127},
        [CALC_ANGLE_SEC        - CALC_ANGLE_SIN] = {  2, 127,  -2, 127},
        [CALC_ANGLE_COSEC      - CALC_ANGLE_SIN] = {127,   2, 127,  -2},
        [CALC_ANGLE_COT        - CALC_ANGLE_SIN] = {127,   0, 127,   0},
        [CALC_ANGLE_VERSIN     - CALC_ANGLE_SIN] = {  0,   2,   4,   2},
        [CALC_ANGLE_VERCOS     - CALC_ANGLE_SIN] = {  4,   2,   0,   2},
        [CALC_ANGLE_COVERSIN   - CALC_ANGLE_SIN] = {  2,   0,   2,   4},
        [CALC_ANGLE_COVERCOS   - CALC_ANGLE_SIN] = {  2,   4,   2,   0},
        [CALC_ANGLE_HAVERSIN   - CALC_ANGLE_SIN] = {  0,   1,   2,   1},
        [CALC_ANGLE_HAVERCOS   - CALC_ANGLE_SIN] = {  2,   1,   0,   1},
        [CALC_ANGLE_HACOVERSIN - CALC_ANGLE_SIN] = {  1,   0,   1,   2},
        [CALC_ANGLE_HACOVERCOS - CALC_ANGLE_SIN] = {  1,   2,   1,   0}
    };
    if (role < CALC_ANGLE_SIN || role > CALC_ANGLE_HACOVERCOS || !result ||
        !num_is_real(degrees) || !num_is_integer(degrees))
        return false;
    NUM_SCOPE(scope);
    number_t turn = num_create_from_long(360), remainder = num_mod(degrees, turn);
    if (num_lt(remainder, NUM_ZERO))
        remainder = num_add(remainder, turn);
    number_t quarter = num_div(remainder, num_create_from_long(90));
    if (!num_is_integer(quarter) || !num_ge(quarter, NUM_ZERO) || !num_lt(quarter, num_create_from_long(4)))
        return false;
    unsigned column = (unsigned)num_to_double(quarter);
    int value = halves[role - CALC_ANGLE_SIN][column];
    *result = value == 127 ? NUM_NAN : num_scope_detach(num_create_from_frac(value, 2));
    return true;
}

/* Divide first so exact multiples of pi avoid an unnecessary rounded product. */
number_t calc_degrees(number_t radians)
{
    NUM_SCOPE(scope);
    number_t pi = calc_angle_pi(radians);
    return num_scope_detach(num_mul(num_div(radians, pi), num_create_from_long(180)));
}

/* Divide by the exact half-turn before multiplying by the native pi constant. */
number_t calc_radians(number_t degrees)
{
    NUM_SCOPE(scope);
    number_t pi = calc_angle_pi(degrees);
    return num_scope_detach(num_mul(num_div(degrees, num_create_from_long(180)), pi));
}

/* Only the degree component carries a sign; minute and second components are magnitudes. */
number_t calc_from_dms(number_t degrees, number_t minutes, number_t seconds)
{
    NUM_SCOPE(scope);
    number_t sixty = num_create_from_long(60), hour = num_create_from_long(3600);
    if (!num_is_finite(degrees) || !num_is_real(degrees) || !num_is_integer(degrees) ||
        !num_is_real(minutes) || !num_is_integer(minutes) || !num_ge(minutes, NUM_ZERO) || !num_lt(minutes, sixty) ||
        !num_is_finite(seconds) || !num_is_real(seconds) || !num_ge(seconds, NUM_ZERO) || !num_lt(seconds, sixty))
        return NUM_NAN;
    number_t value = num_add(num_abs(degrees), num_add(num_div(minutes, sixty), num_div(seconds, hour)));
    return num_scope_detach(calc_angle_negative(degrees) ? num_neg(value) : num_clone(value));
}

static string_t *calc_angle_dms_text(number_t value, unsigned places)
{
    NUM_SCOPE(scope);
    bool negative = calc_angle_negative(value);
    number_t angle = num_abs(value);
    number_t sixty = num_create_from_long(60), hour = num_create_from_long(3600);
    number_t total = num_roundn(num_mul(angle, hour), (int)places);
    number_t degrees = num_floor(num_div(total, hour));
    number_t remainder = num_sub(total, num_mul(degrees, hour));
    number_t minutes = num_floor(num_div(remainder, sixty));
    number_t seconds = num_sub(remainder, num_mul(minutes, sixty));
    if (!num_is_finite(seconds))
        return NULL;
    string_t *mask = places && !num_is_integer(seconds) ? fmt_string("{{seconds:00.#({places})}}", FMT(places)) :
                     string_new_with("{seconds:00}");
    string_t *second_text = mask ? fmt_string(string_c_str(mask), FMT(seconds)) : NULL;
    string_t *text = second_text ? fmt_string("{sign}{degrees:0}°{minutes:00}′{second_text}″",
                                             FMT(sign, negative ? "-" : ""), FMT(degrees), FMT(minutes),
                                             FMT(second_text)) : NULL;
    string_free(second_text);
    string_free(mask);
    return text;
}

/* Interpret the stored angular unit, converting radians before formatting without changing the retained value. */
string_t *calc_result_dms_text(const calc_t *calculator, unsigned decimal_places)
{
    number_t value = calc_borrow_result(calculator);
    if (!num_is_finite(value) || !num_is_real(value) || decimal_places > 78913)
        return NULL;
    size_t saved = num_get_default_prec_bits(), bits = num_get_prec_bits(value);
    if (!bits)
        bits = calc_precision(calculator);
    number_t converted = NUM_NAN;
    if (calc_angle_mode(calculator) == CALC_RADIANS) {
        num_set_default_prec_bits(bits);
        value = converted = calc_degrees(value);
    }
    num_set_default_prec_bits(bits + 64);
    string_t *text = num_is_finite(value) ? calc_angle_dms_text(value, decimal_places) : NULL;
    num_destroy(&converted);
    num_set_default_prec_bits(saved);
    return text;
}
