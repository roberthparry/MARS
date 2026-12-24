/**
 * @file number2_powers.c
 * @brief Exact powers, precision-preserving radix scaling and integer square roots.
 *
 * Repeated squaring borrows magnitudes into reusable scratch. Floor roots select
 * concrete native or arbitrary-width span kernels through the common operation
 * table. Negative powers and binary scaling preserve rational values; floor
 * square roots retain their integer-only domain.
 */
#include <errno.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMZ_PRODUCTS_INTERNAL_ACCESS
#include "numz_products.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

/* Read an arbitrary-width non-negative exponent without narrowing it to a native index. */
number2_t num2_pow(const number2_t base, const number2_t exponent)
{
    if (!num2_is_valid(base) || !num2_is_valid(exponent)) {
        errno = EDOM;
        return (number2_t){0};
    }
    if (num2_backend_of(&base)->kind >= NUMBER2_FLOAT || !num2_integer_storage(exponent))
        return num2_numeric_power(base, exponent);
    if (!num2_integer_storage(base) || num2_sign(exponent) < 0)
        return num2_rational_power(base, exponent);
    return numz_power_owned(base, exponent);
}

/* Native exponents retain exact fractions for negative powers. */
number2_t num2_pow_int(const number2_t base, int exponent)
{
    if (num2_is_valid(base) && num2_backend_of(&base)->kind >= NUMBER2_FLOAT) {
        number2_t power = num2_create_from_long(exponent), result = num2_numeric_power(base, power);
        num2_destroy(&power);
        return result;
    }
    if (exponent < 0) {
        bool unit = num2_is_valid(base) && num2_word_count(&base) == 1 && num2_word(&base, 0) == 1;
        if (unit)
            return num2_create_from_long(num2_sign(base) < 0 && exponent % 2 ? -1 : 1);
    }
    if (!num2_is_valid(base)) {
        errno = EDOM;
        return (number2_t){0};
    }
    if (!num2_integer_storage(base) || exponent < 0) {
        number2_t e = num2_create_from_long(exponent), result = num2_rational_power(base, e);
        num2_destroy(&e);
        return result;
    }
    return numz_power_unsigned_owned(base, (unsigned long)exponent);
}

/* Decimal scaling construction stays exact for either exponent sign. */
number2_t num2_pow10(int exponent10)
{
    number2_t ten = num2_create_from_long(10), result = num2_pow_int(ten, exponent10);
    num2_destroy(&ten);
    return result;
}

/* Keep exact power construction and its owning temporaries out of the floating dispatch frame. */
static __attribute__((noinline)) number2_t exact_decimal_scale(number2_t number, int exponent10)
{
    if (num2_is_zero(number)) return num2_clone(number);
    number2_t scale = num2_pow10(exponent10);
    number2_t result = num2_is_valid(scale) ? num2_mul(number, scale) : (number2_t){0};
    num2_destroy(&scale);
    return result;
}

static __attribute__((noinline, cold)) number2_t invalid_decimal_scale(void)
{
    errno = EINVAL;
    return (number2_t){0};
}

/* Concrete finite/Cartesian rows avoid a rounded factor; exact rows retain the complete decimal power. */
#if defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
number2_t num2_mul_pow10_fallback(const number2_t number, int exponent10)
#else
number2_t num2_mul_pow10(const number2_t number, int exponent10)
#endif
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) return invalid_decimal_scale();
    if (!exponent10) return num2_clone(number);
    return backend->exact ? exact_decimal_scale(number, exponent10) : backend->multiply_pow10(number, exponent10);
}

/* Binary scaling preserves every fractional bit through exact rational division. */
number2_t num2_ldexp(const number2_t number, int exponent2)
{
    if (!num2_is_valid(number))
        return (number2_t){0};
    if (num2_backend_of(&number)->kind == NUMBER2_FLOAT)
        return num2_float_publish(numf_scaled(num2_payload(&number), exponent2, false, num2_get_prec_bits(number)));
    if (num2_backend_of(&number)->kind == NUMBER2_COMPLEX) {
        number2_t two = num2_create_from_long(2), power = num2_pow_int(two, exponent2);
        number2_t result = num2_mul(number, power);
        num2_destroy(&two);
        num2_destroy(&power);
        return result;
    }
    if (!num2_integer_storage(number) || exponent2 < 0) {
        number2_t n = {0}, d = {0}, shifted = {0}, result = {0};
        if (!num2_get_fraction_parts(number, &n, &d))
            return result;
        unsigned long distance = exponent2 < 0 ? 0ul - (unsigned long)exponent2 : (unsigned long)exponent2;
        shifted = num2_shl(exponent2 < 0 ? d : n, (long)distance);
        if (num2_is_valid(shifted))
            result = exponent2 < 0 ? num2_div(n, shifted) : num2_div(shifted, d);
        num2_destroy(&n);
        num2_destroy(&d);
        num2_destroy(&shifted);
        return result;
    }
    return num2_shl(number, exponent2);
}

/* Select the concrete exact root method without constructing intermediate owning numbers. */
number2_t num2_isqrt(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend && backend->exact && backend->integer_root)
        return backend->integer_root(number);
    errno = EDOM;
    return (number2_t){0};
}
