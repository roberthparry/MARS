/**
 * @file number2_arithmetic_c.c
 * @brief Portable owning arithmetic, logical and sign entry points with direct concrete dispatch.
 *
 * Homogeneous integer operands use their table's owning column, avoiding a
 * temporary destination and its subsequent copy. Mixed operands retain the
 * existing exact coercion path. This independent C implementation is used
 * when complete x86-64 entry points are not selected.
 */
#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_PRIMITIVE_INTERNAL_ACCESS
#include "number2_primitive_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"

/* A non-negative native word always has an allocation-free unsigned representation. */
number2_t num2_integer_from_u64(uint64_t magnitude)
{
    return num2_primitive_from_bits(num2_primitive_kind(magnitude, false), magnitude);
}

/* Select the same exact width policy as the native entry and capture only the final owning result. */
number2_t num2_integer_from_u128(unsigned __int128 magnitude, bool negative)
{
    number2_kind_t kind = num2_primitive_kind(magnitude, negative);
    if (kind != NUMBER2_INTEGER)
        return num2_primitive_from_bits(kind, negative ? 0 - magnitude : magnitude);
    number2_t result;
    /* Every non-negative native magnitude fits U128; only a negative promotion reaches this owner. */
    numz_owned_negative_pair(&result, (uint64_t)magnitude, (uint64_t)(magnitude >> 64));
    return result;
}

/* Share canonical magnitude construction when a caller already selected the negative sign. */
number2_t num2_integer_from_negative_u128(unsigned __int128 magnitude)
{
    return num2_integer_from_u128(magnitude, true);
}

/* Clone with the source representation while keeping ownership independent. */
number2_t num2_clone(number2_t value)
{
    const number2_backend_t *backend = num2_backend_of(&value);
    if (num2_immortal_handle(&value))
        return value;
    return backend ? backend->clone(value) : (number2_t){0};
}

/* Copy the exact magnitude without an intermediate numerical conversion. */
number2_t num2_abs(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    return backend ? backend->with_sign(number, NUMBER2_SIGN_POSITIVE) : (number2_t){0};
}

/* Reverse the concrete sign without a separate sign query and second dispatch. */
number2_t num2_neg(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    return backend ? backend->with_sign(number, NUMBER2_SIGN_REVERSE) : (number2_t){0};
}

/* Intersect exact infinite bit sequences, retaining each input's sign extension. */
number2_t num2_bit_and(const number2_t a, const number2_t b)
{
    return num2_primitive_bitwise(&a, &b, NUMBER2_BITWISE_AND);
}

/* Unite exact infinite bit sequences without fixed-width truncation. */
number2_t num2_bit_or(const number2_t a, const number2_t b)
{
    return num2_primitive_bitwise(&a, &b, NUMBER2_BITWISE_OR);
}

/* Apply exclusive OR to two unbounded signed integer bit sequences. */
number2_t num2_bit_xor(const number2_t a, const number2_t b)
{
    return num2_primitive_bitwise(&a, &b, NUMBER2_BITWISE_XOR);
}

/* Every registered representation supplies its concrete or explicit fallback complement method. */
number2_t num2_bit_not(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    return backend ? backend->complement(number) : num2_complement_span(number);
}

/* Negative left-shift distances use arithmetic right shift without negating LONG_MIN. */
number2_t num2_shl(const number2_t number, long bits)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend)
        return backend->shift_left(number, bits);
    unsigned long distance = bits < 0 ? (unsigned long)(-(bits + 1)) + 1 : (unsigned long)bits;
    return num2_shift_span(number, distance, bits >= 0);
}

/* Negative right-shift distances multiply by the corresponding exact power of two. */
number2_t num2_shr(const number2_t number, long bits)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend)
        return backend->shift_right(number, bits);
    unsigned long distance = bits < 0 ? (unsigned long)(-(bits + 1)) + 1 : (unsigned long)bits;
    return num2_shift_span(number, distance, bits < 0);
}

/* Set one bit with exact signed two's-complement semantics. */
number2_t num2_set_bit(const number2_t number, size_t bit_index)
{
    return numz_change_bit_owned(number, bit_index, true);
}

/* Clear one bit with exact signed two's-complement semantics. */
number2_t num2_clear_bit(const number2_t number, size_t bit_index)
{
    return numz_change_bit_owned(number, bit_index, false);
}

/* Read sign from a borrowed by-value handle through its concrete row. */
int num2_sign(const number2_t value)
{
    return num2_sign_of(&value);
}

/* Return native sums directly, preserving checked promotion and mixed-operand semantics. */
number2_t num2_add(const number2_t left, const number2_t right)
{
    const number2_backend_t *backend = num2_backend_of(&left);
    if (backend && backend == num2_backend_of(&right))
        return backend->owned_binary[NUMBER2_ADD](&left, &right);
    return num2_primitive_owned(&left, &right, NUMBER2_ADD);
}

/* Return native differences directly, preserving signed results and exact overflow. */
number2_t num2_sub(const number2_t left, const number2_t right)
{
    const number2_backend_t *backend = num2_backend_of(&left);
    if (backend && backend == num2_backend_of(&right))
        return backend->owned_binary[NUMBER2_SUBTRACT](&left, &right);
    return num2_primitive_owned(&left, &right, NUMBER2_SUBTRACT);
}

/* Return native products directly, retaining the existing exact widening policy. */
number2_t num2_mul(const number2_t left, const number2_t right)
{
    const number2_backend_t *backend = num2_backend_of(&left);
    if (backend && backend == num2_backend_of(&right))
        return backend->owned_binary[NUMBER2_MULTIPLY](&left, &right);
    return num2_primitive_owned(&left, &right, NUMBER2_MULTIPLY);
}

/* Return exact non-negative GCDs through the same owning concrete column as arithmetic. */
number2_t num2_gcd(const number2_t left, const number2_t right)
{
    const number2_backend_t *backend = num2_backend_of(&left);
    if (backend && backend == num2_backend_of(&right))
        return backend->owned_binary[NUMBER2_GCD](&left, &right);
    return num2_primitive_owned(&left, &right, NUMBER2_GCD);
}
