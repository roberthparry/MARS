/**
 * @file number2_fraction.c
 * @brief Exact rational powers, concrete-type rounding and final binary64 conversion.
 *
 * Integer numerator/denominator arithmetic preserves every input digit until the
 * explicitly requested rounding step. Decimal rounding uses exact halves away
 * from zero; binary64 uses ties to even, including subnormal and overflow edges.
 * Decimal quantisation is implemented by number2_round_decimal.c. Integer rounding here dispatches
 * exact, floating and Cartesian representations independently; floating
 * coordinates keep their precision, signed zeros and classified non-finite values.
 * Ordinary binary64 conversion borrows original rational words and creates only its rounded finite
 * quotient. Separate-exponent conversion retains the exact integer-owner path. All intermediate
 * owners follow the established numeric scope contract.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"

static void clear(number2_t *values, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        num2_destroy(values + i);
}

/* A signed integer exponent acts independently on the already coprime parts. */
number2_t num2_rational_power(number2_t base, number2_t exponent)
{
    if (!num2_is_valid(base) || !num2_integer_storage(exponent) ||
        (num2_is_zero(base) && num2_sign(exponent) < 0)) {
        errno = EDOM;
        return (number2_t){0};
    }
    number2_t t[5] = {0}, result = {0};
    if (!num2_get_fraction_parts(base, t, t + 1))
        return result;
    t[2] = num2_abs(exponent);
    if (!num2_is_valid(t[2]))
        goto finish;
    t[3] = num2_pow(t[0], t[2]);
    if (!num2_is_valid(t[3]))
        goto finish;
    t[4] = num2_pow(t[1], t[2]);
    if (num2_is_valid(t[4])) {
        numq_t *value = num2_sign(exponent) < 0 ? numq_capture_canonical(t[4], t[3]) :
                                                               numq_capture_canonical(t[3], t[4]);
        result = num2_rational_publish(value);
    }
finish:
    clear(t, 5);
    return result;
}

static number2_t rounded_exact_integer(number2_t number, number2_round_t mode, bool nearest)
{
    if (num2_integer_storage(number))
        return num2_clone(number);
    number2_t t[4] = {0}, result = {0};
    if (!num2_get_fraction_parts(number, t, t + 1))
        return result;
    if (num2_divmod_round(t[0], t[1], mode, t + 2, t + 3))
        goto finish;
    if (nearest) {
        number2_t magnitude = num2_abs(t[3]), twice = {0};
        if (num2_is_valid(magnitude))
            twice = num2_mul_long(magnitude, 2);
        num2_destroy(&magnitude);
        if (!num2_is_valid(twice))
            goto finish;
        bool up = num2_ge(twice, t[1]);
        num2_destroy(&twice);
        if (up)
            result = num2_add_long(t[2], num2_sign(number));
        else
            result = num2_clone(t[2]);
    } else {
        result = num2_clone(t[2]);
    }
finish:
    clear(t, 4);
    return result;
}

static number2_t floor_exact(number2_t number)
{
    return num2_with_display(rounded_exact_integer(number, NUMBER2_FLOOR, false), NUM2_DISPLAY_EXACT);
}

static number2_t ceil_exact(number2_t number)
{
    return num2_with_display(rounded_exact_integer(number, NUMBER2_CEILING, false), NUM2_DISPLAY_EXACT);
}

static number2_t round_exact(number2_t number)
{
    return num2_with_display(rounded_exact_integer(number, NUMBER2_TRUNCATE, true), NUM2_DISPLAY_EXACT);
}

static number2_t clone_integral(number2_t number)
{
    return num2_with_display(num2_clone(number), NUM2_DISPLAY_EXACT);
}

static number2_t rounded_complex(number2_t number, unsigned index, number2_t (*operation)(number2_t))
{
    numc_t *captured = NULL;
    int status = numc_integral_capture((const numc_t *)number.storage[0], index, &captured);
    if (status)
        return num2_complex_publish_integral(captured);
    number2_t real = num2_real_part(number), imaginary = num2_imag_part(number);
    number2_t r = num2_is_valid(real) ? operation(real) : (number2_t){0};
    number2_t i = num2_is_valid(imaginary) ? operation(imaginary) : (number2_t){0};
    number2_t result = num2_is_valid(r) && num2_is_valid(i) ? num2_create_from_parts(r, i) : (number2_t){0};
    num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&r); num2_destroy(&i);
    return result;
}

static number2_t floor_complex(number2_t number)
{
    return rounded_complex(number, 0, num2_floor);
}

static number2_t ceil_complex(number2_t number)
{
    return rounded_complex(number, 1, num2_ceil);
}

static number2_t round_complex(number2_t number)
{
    return rounded_complex(number, 2, num2_round);
}

/* One concrete-type table keeps integer ownership, exact division and floating kernels distinct. */
static number2_t rounded_value(number2_t number, unsigned operation)
{
    static number2_t (*const methods[NUMBER2_KIND_COUNT][3])(number2_t) = {
        [NUMBER2_INTEGER]  = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_U16]      = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_I16]      = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_U32]      = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_I32]      = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_U64]      = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_I64]      = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_U128]     = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_I128]     = {clone_integral,   clone_integral,  clone_integral},
        [NUMBER2_RATIONAL] = {floor_exact,      ceil_exact,      round_exact},
        [NUMBER2_FLOAT]    = {num2_float_floor, num2_float_ceil, num2_float_round},
        [NUMBER2_COMPLEX]  = {floor_complex,    ceil_complex,    round_complex},
    };
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend || (unsigned)backend->kind >= NUMBER2_KIND_COUNT || !methods[backend->kind][operation]) {
        errno = EINVAL;
        return (number2_t){0};
    }
    return methods[backend->kind][operation](number);
}

/* Advertise integer presentation independently of the concrete rounded storage. */
number2_t num2_floor(const number2_t number)
{
    return rounded_value(number, 0);
}

/* Use exact ceiling division rather than negating an inexact approximation. */
number2_t num2_ceil(const number2_t number)
{
    return rounded_value(number, 1);
}

/* Compare twice the exact remainder to resolve halves away from zero. */
number2_t num2_round(const number2_t number)
{
    return rounded_value(number, 2);
}

/* Scale a rational to a bounded integer significand before the sole binary64 rounding. */
static double rational_double_owned(number2_t value, long *exponent)
{
    number2_t t[8] = {0};
    double result = NAN;
    if (!num2_get_fraction_parts(value, t, t + 1))
        return result;
    bool negative = num2_sign(t[0]) < 0;
    t[2] = num2_abs(t[0]);
    if (!num2_is_valid(t[2]))
        goto finish;
    size_t nb = num2_bit_length(t[2]), db = num2_bit_length(t[1]);
    if (nb > LONG_MAX || db > LONG_MAX) {
        errno = EOVERFLOW;
        goto finish;
    }
    long e = (long)nb - (long)db;
    if (!exponent && (e > 1024 || e < -1075)) {
        result = e > 1024 ? INFINITY : 0.0;
        result = negative ? -result : result;
        goto finish;
    }
    t[3] = num2_shl(e >= 0 ? t[1] : t[2], e >= 0 ? e : -e);
    if (!num2_is_valid(t[3]))
        goto finish;
    if (e >= 0 ? num2_lt(t[2], t[3]) : num2_lt(t[3], t[1]))
        --e;
    if (exponent && e < 52 - LONG_MAX) {
        errno = EOVERFLOW;
        goto finish;
    }
    long shift = exponent || e >= -1022 ? 52 - e : 1074;
    if ((e < 0 && shift < 0) || (e > 0 && shift > 1074)) {
        errno = EOVERFLOW;
        goto finish;
    }
    t[4] = num2_shl(shift >= 0 ? t[2] : t[1], shift >= 0 ? shift : -shift);
    if (!num2_is_valid(t[4]))
        goto finish;
    number2_t dividend = shift >= 0 ? t[4] : t[2], divisor = shift >= 0 ? t[1] : t[4];
    if (num2_divmod(dividend, divisor, t + 5, t + 6))
        goto finish;
    t[7] = num2_mul_long(t[6], 2);
    if (!num2_is_valid(t[7]))
        goto finish;
    unsigned long significand;
    if (!num2_to_ulong(t[5], &significand))
        goto finish;
    int order = num2_cmp(t[7], divisor);
    if (order > 0 || (!order && (significand & 1)))
        ++significand;
    if ((exponent || e >= -1022) && significand == (UINT64_C(1) << 53)) {
        significand >>= 1;
        ++e;
    }
    if (exponent) {
        if (e == LONG_MAX) {
            errno = EOVERFLOW;
            goto finish;
        }
        *exponent = e + 1;
        result = ldexp((double)significand, -53);
    } else {
        uint64_t bits = e > 1023 ? UINT64_C(0x7ff0000000000000) :
                        e < -1022 ? significand : ((uint64_t)(e + 1023) << 52) |
                                                        (significand - (UINT64_C(1) << 52));
        memcpy(&result, &bits, sizeof(result));
    }
    result = negative ? -result : result;
finish:
    clear(t, 8);
    return result;
}

/* Borrow exact components until the one target-grid rounding; subnormal precision follows its fixed grid. */
static double rational_binary64(number2_t value)
{
    numq_view_t source;
    if (!numq_borrow(num2_payload(&value), &source)) { errno = EINVAL; return NAN; }
    uint64_t encoded = source.negative ? UINT64_C(1) << 63 : 0;
    bool overflow = source.numerator_count > source.denominator_count &&
        source.numerator_count - source.denominator_count > 18;
    bool underflow = source.denominator_count > source.numerator_count &&
        source.denominator_count - source.numerator_count > 18;
    /* The remaining exponent lies within +/-1216, even when native long is only32 bits. */
    long exponent = source.numerator_count && !overflow && !underflow ? num2_get_exponent2(value) : 0;
    if (source.numerator_count && (overflow || exponent > 1023)) {
        encoded |= UINT64_C(0x7ff0000000000000);
    } else if (source.numerator_count && !underflow && exponent >= -1075) {
        if (exponent == -1075) return rational_double_owned(value, NULL);
        size_t precision = exponent >= -1022 ? 53 : (size_t)(exponent + 1075);
        numf_view_t numerator = {.words = source.numerator, .count = source.numerator_count,
                                  .negative = source.negative};
        numf_view_t denominator = {.words = source.denominator, .count = source.denominator_count};
        numf_t *rounded = numf_binary_views(&numerator, &denominator, NUMF_DIVIDE, precision);
        double result = rounded ? numf_to_double(rounded) : NAN;
        numf_free(rounded);
        return result;
    }
    double result;
    memcpy(&result, &encoded, sizeof(result));
    return result;
}

/* Select the original-source quotient path or the existing separately normalised mantissa policy. */
double num2_rational_double(number2_t value, long *exponent)
{
    return exponent ? rational_double_owned(value, exponent) : rational_binary64(value);
}
