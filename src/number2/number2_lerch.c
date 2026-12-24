/**
 * @file number2_lerch.c
 * @brief Original-source Lerch dispatch, exact generating polynomials and guarded finite disk work.
 *
 * Original exact, named and Cartesian source coordinates survive every guarded attempt. Non-positive
 * integer orders retain exact rational generating functions when all operands are exact. Other disk
 * values require component error-endpoint decisions and independently wider agreement before publication.
 * Selected accuracy and timing evidence is recorded separately; no external numerical implementation is used.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"
#define MARS_NUMBER2_LERCH_INTERNAL_ACCESS
#include "number2_lerch_internal.h"

typedef struct {
    number2_t inputs[3];
    numr_t scalar[3], zero;
    const numr_t *parts[3][2];
    size_t precision, guard;
    int index;
    bool integral, real, cartesian, named;
} request_t;

/* Integer-order generating functions retain exact original polynomial arithmetic. */
static number2_t rational_polynomial(number2_t z, number2_t a, unsigned degree)
{
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t *current = calloc(degree + 2, sizeof(*current));
    number2_t *next = calloc(degree + 2, sizeof(*next));
    number2_t result = {0};
    if (!current || !next) goto done;
    current[0] = num2_clone(NUM2_ONE);
    for (unsigned n = 0; n < degree; ++n) {
        for (unsigned k = 0; k <= n + 1; ++k) {
            number2_t left = NUM2_ZERO, right = NUM2_ZERO, first = {0}, second = {0};
            if (k <= n) { first = num2_add_long(a, k); left = num2_mul(first, current[k]); }
            if (k) {
                second = num2_sub(num2_create_from_long((long)n + 2 - k), a);
                right = num2_mul(second, current[k - 1]);
            }
            next[k] = num2_add(left, right);
            num2_destroy(&first); num2_destroy(&second); num2_destroy(&left); num2_destroy(&right);
            if (!num2_is_valid(next[k])) goto done;
        }
        for (unsigned k = 0; k <= n; ++k) num2_destroy(current + k);
        number2_t *temporary = current; current = next; next = temporary;
    }
    number2_t value = num2_clone(current[degree]);
    for (unsigned k = degree; k; --k) {
        number2_t product = num2_mul(value, z), sum = num2_add(product, current[k - 1]);
        num2_destroy(&product); num2_destroy(&value); value = sum;
        if (!num2_is_valid(value)) goto done;
    }
    number2_t denominator = num2_pow_int(num2_sub(NUM2_ONE, z), (int)degree + 1);
    result = num2_div(value, denominator);
done:
    free(current); free(next);
    return num2_scope_result(&scope, result);
}

/* Inspect at most257 denominator words to identify exact dyadics through16384 fractional bits. */
static int dyadic_operand(number2_t source, number2_t *numerator, unsigned *bits)
{
    number2_t parts[2] = {num2_real_part(source), num2_imag_part(source)}, n[2] = {0}, d[2] = {0};
    unsigned shifts[2] = {0};
    bool cartesian = num2_backend_of(&source)->kind == NUMBER2_COMPLEX;
    for (unsigned c = 0; c < (cartesian ? 2u : 1u); ++c) {
        if (!num2_get_fraction_parts(parts[c], n + c, d + c)) return -1;
        number2_integer_view_t view;
        if (!num2_integer_borrow(d + c, &view)) return -1;
        if (!view.count || view.count > 257) return 0;
        uint64_t high = view.words[view.count - 1];
        if (!high || (high & (high - 1))) return 0;
        for (size_t k = 0; k + 1 < view.count; ++k) if (view.words[k]) return 0;
        shifts[c] = (unsigned)((view.count - 1) * 64) + (unsigned)__builtin_ctzll(high);
        if (shifts[c] > 16384) return 0;
    }
    *bits = shifts[0] > shifts[1] ? shifts[0] : shifts[1];
    number2_t coordinates[2] = {0};
    for (unsigned c = 0; c < (cartesian ? 2u : 1u); ++c) {
        coordinates[c] = num2_shl(n[c], *bits - shifts[c]);
        if (!num2_is_valid(coordinates[c])) return -1;
    }
    *numerator = cartesian ? num2_create_from_parts(coordinates[0], coordinates[1]) : coordinates[0];
    return num2_is_valid(*numerator) ? 1 : -1;
}

static number2_t gaussian_shift(number2_t value, unsigned bits, bool cartesian)
{
    return cartesian ? num2_mul(value, num2_shl(NUM2_ONE, bits)) : num2_shl(value, bits);
}

typedef struct { __int128 real, imaginary; } gaussian128_t;

/* Bounded captures decline without changing the exact operand or discarding any digits. */
static bool integer128(number2_t value, __int128 *result)
{
    number2_integer_view_t view;
    if (!num2_integer_borrow(&value, &view) || view.count > 2) return false;
    unsigned __int128 magnitude = view.count ? view.words[0] : 0;
    if (view.count == 2) magnitude |= (unsigned __int128)view.words[1] << 64;
    if (magnitude >> 127) return false;
    *result = view.negative ? -(__int128)magnitude : (__int128)magnitude;
    return true;
}

static bool gaussian128(number2_t value, gaussian128_t *result)
{
    return integer128(num2_real_part(value), &result->real) &&
           integer128(num2_imag_part(value), &result->imaginary);
}

static bool gaussian128_product(gaussian128_t a, gaussian128_t b, gaussian128_t *result)
{
    return num2_gaussian128_product(a.real, a.imaginary, b.real, b.imaginary,
                                    &result->real, &result->imaginary);
}

static bool gaussian128_add(gaussian128_t a, gaussian128_t b, gaussian128_t *result)
{
    __int128 real, imaginary;
    if (__builtin_add_overflow(a.real, b.real, &real) ||
        __builtin_add_overflow(a.imaginary, b.imaginary, &imaginary)) return false;
    *result = (gaussian128_t){real, imaginary};
    return true;
}

static bool gaussian128_shift(gaussian128_t value, unsigned bits, gaussian128_t *result)
{
    if (bits >= 127) return false;
    __int128 scale = (__int128)1 << bits, real, imaginary;
    if (__builtin_mul_overflow(value.real, scale, &real) ||
        __builtin_mul_overflow(value.imaginary, scale, &imaginary)) return false;
    *result = (gaussian128_t){real, imaginary};
    return true;
}

static number2_t publish_integer128(__int128 value)
{
    unsigned __int128 magnitude = value < 0 ? -(unsigned __int128)value : (unsigned __int128)value;
    uint64_t words[2] = {(uint64_t)magnitude, (uint64_t)(magnitude >> 64)};
    return num2_integer_from_words(words, words[1] ? 2 : words[0] ? 1 : 0, value < 0);
}

static number2_t publish_gaussian128(gaussian128_t value)
{
    number2_t real = publish_integer128(value.real), imaginary = publish_integer128(value.imaginary);
    return num2_is_valid(real) && num2_is_valid(imaginary) ?
        num2_create_from_parts(real, imaginary) : (number2_t){0};
}

/* Small Gaussian temporaries avoid coefficient owners. Every overflow retries the complete
 * arbitrary-width recurrence; only the final exact quotient acquires persistent coordinates. */
static int bounded_polynomial(number2_t z_integer, number2_t a_integer, unsigned z_bits,
                              unsigned a_bits, unsigned degree, number2_t *result)
{
    if (degree > 64 || z_bits >= 127 || a_bits >= 127 ||
        z_bits * degree >= 127 || a_bits * degree >= 127) return 0;
    /* Select wider scratch before a likely overflow; this estimate supplies no numerical digits. */
    unsigned factor_bits = 32u - (unsigned)__builtin_clz(degree + 2u);
    if (degree * (a_bits + z_bits + factor_bits + 2u) > 120) return 0;
    gaussian128_t z, a, coefficients[65] = {{1, 0}};
    if (!gaussian128(z_integer, &z) || !gaussian128(a_integer, &a)) return 0;
    __int128 denominator_a = (__int128)1 << a_bits;
    for (unsigned n = 0; n < degree; ++n) {
        for (unsigned remaining = n + 2; remaining; --remaining) {
            unsigned k = remaining - 1;
            gaussian128_t left = {0}, right = {0}, factor;
            __int128 offset;
            if (k <= n) {
                if (__builtin_mul_overflow(denominator_a, (__int128)k, &offset) ||
                    __builtin_add_overflow(a.real, offset, &factor.real)) return 0;
                factor.imaginary = a.imaginary;
                if (!gaussian128_product(factor, coefficients[k], &left)) return 0;
            }
            if (k) {
                if (__builtin_mul_overflow(denominator_a, (__int128)(n + 2 - k), &offset) ||
                    __builtin_sub_overflow(offset, a.real, &factor.real) ||
                    __builtin_sub_overflow((__int128)0, a.imaginary, &factor.imaginary) ||
                    !gaussian128_product(factor, coefficients[k - 1], &right)) return 0;
            }
            if (!gaussian128_add(left, right, coefficients + k)) return 0;
        }
    }
    gaussian128_t value = coefficients[degree], product, shifted;
    for (unsigned k = degree; k; --k) {
        if (!gaussian128_product(value, z, &product) ||
            !gaussian128_shift(coefficients[k - 1], z_bits * (degree - k + 1), &shifted) ||
            !gaussian128_add(product, shifted, &value)) return 0;
    }
    gaussian128_t base, power = {1, 0};
    if (__builtin_sub_overflow((__int128)1 << z_bits, z.real, &base.real) ||
        __builtin_sub_overflow((__int128)0, z.imaginary, &base.imaginary)) return 0;
    for (unsigned exponent = degree + 1; exponent; exponent >>= 1) {
        if ((exponent & 1) && !gaussian128_product(power, base, &power)) return 0;
        if (exponent > 1 && !gaussian128_product(base, base, &base)) return 0;
    }
    if (!gaussian128_shift(value, z_bits, &value) ||
        !gaussian128_shift(power, a_bits * degree, &power)) return 0;
    number2_t numerator = publish_gaussian128(value), denominator = publish_gaussian128(power);
    *result = num2_is_valid(numerator) && num2_is_valid(denominator) ?
        num2_div(numerator, denominator) : (number2_t){0};
    return num2_is_valid(*result) ? 1 : -1;
}

enum { POLYNOMIAL_WORDS = 32 };
typedef struct {
    uint64_t words[POLYNOMIAL_WORDS];
    size_t count;
    bool negative;
} integer_work_t;
typedef struct { integer_work_t parts[2]; } gaussian_work_t;

static void integer_assign(integer_work_t *result, const integer_work_t *value)
{
    memcpy(result->words, value->words, value->count * sizeof(*value->words));
    result->count = value->count; result->negative = value->negative;
}

static bool integer_capture(number2_t source, integer_work_t *result)
{
    number2_integer_view_t view;
    if (!num2_integer_borrow(&source, &view) || view.count > POLYNOMIAL_WORDS) return false;
    if (view.count) memcpy(result->words, view.words, view.count * sizeof(*view.words));
    result->count = view.count; result->negative = view.negative;
    return true;
}

static bool integer_sum(const integer_work_t *left, const integer_work_t *right, bool subtract,
                        integer_work_t *result)
{
    if (left->count >= POLYNOMIAL_WORDS || right->count >= POLYNOMIAL_WORDS) return false;
    number2_integer_view_t a = {.words = left->words, .count = left->count, .negative = left->negative};
    number2_integer_view_t b = {.words = right->words, .count = right->count, .negative = right->negative};
    result->count = num2_integer_sum_words(result->words, &a, &b, subtract, &result->negative);
    return result->count != SIZE_MAX;
}

/* Product and sum destinations are disjoint from both source spans at every recurrence call. */
static bool integer_product(const integer_work_t *left, const integer_work_t *right, integer_work_t *result)
{
    if (left->count + right->count > POLYNOMIAL_WORDS) return false;
    result->count = num2_integer_product_span(result->words, left->words, left->count, right->words, right->count);
    if (result->count == SIZE_MAX) return false;
    result->negative = result->count && (left->negative != right->negative);
    return true;
}

static bool integer_shift(const integer_work_t *source, unsigned bits, integer_work_t *result)
{
    if (source->count && source->count + bits / 64 + (bits % 64 != 0) > POLYNOMIAL_WORDS) return false;
    integer_work_t value;
    value.count = num2_integer_shift_left_span(value.words, source->words, source->count, bits);
    value.negative = source->negative;
    integer_assign(result, &value);
    return true;
}

static bool work_capture(number2_t source, gaussian_work_t *result)
{
    return integer_capture(num2_real_part(source), result->parts) &&
           integer_capture(num2_imag_part(source), result->parts + 1);
}

static bool work_product(const gaussian_work_t *a, const gaussian_work_t *b, gaussian_work_t *result)
{
    integer_work_t ac, bd, ad, bc;
    return integer_product(a->parts, b->parts, &ac) &&
           integer_product(a->parts + 1, b->parts + 1, &bd) &&
           integer_product(a->parts, b->parts + 1, &ad) &&
           integer_product(a->parts + 1, b->parts, &bc) &&
           integer_sum(&ac, &bd, true, result->parts) && integer_sum(&ad, &bc, false, result->parts + 1);
}

static bool work_sum(const gaussian_work_t *a, const gaussian_work_t *b, gaussian_work_t *result)
{
    return integer_sum(a->parts, b->parts, false, result->parts) &&
           integer_sum(a->parts + 1, b->parts + 1, false, result->parts + 1);
}

static bool work_shift(const gaussian_work_t *source, unsigned bits, gaussian_work_t *result)
{
    return integer_shift(source->parts, bits, result->parts) &&
           integer_shift(source->parts + 1, bits, result->parts + 1);
}

static number2_t publish_work(const gaussian_work_t *value)
{
    number2_t coordinates[2];
    for (unsigned c = 0; c < 2; ++c) {
        const integer_work_t *part = value->parts + c;
        coordinates[c] = num2_integer_from_words(part->words, part->count, part->negative);
    }
    return num2_is_valid(coordinates[0]) && num2_is_valid(coordinates[1]) ?
        num2_create_from_parts(coordinates[0], coordinates[1]) : (number2_t){0};
}

/* A bounded stack workspace extends the small primitive lane with the selected integer kernels.
 * Capacity rejection leaves the complete arbitrary-width recurrence as the fallback. */
static int word_polynomial(number2_t z_integer, number2_t a_integer, unsigned z_bits,
                           unsigned a_bits, unsigned degree, number2_t *result)
{
    gaussian_work_t z, a, coefficients[65];
    if (degree > 64 || !work_capture(z_integer, &z) || !work_capture(a_integer, &a)) return 0;
    coefficients[0].parts[0] = (integer_work_t){.words = {1}, .count = 1};
    coefficients[0].parts[1].count = 0; coefficients[0].parts[1].negative = false;
    for (unsigned n = 0; n < degree; ++n) {
        for (unsigned remaining = n + 2; remaining; --remaining) {
            unsigned k = remaining - 1;
            gaussian_work_t left, right, factor;
            left.parts[0].count = left.parts[1].count = right.parts[0].count = right.parts[1].count = 0;
            left.parts[0].negative = left.parts[1].negative = false;
            right.parts[0].negative = right.parts[1].negative = false;
            integer_work_t offset;
            offset.words[0] = k; offset.count = k != 0; offset.negative = false;
            if (k <= n) {
                if (!integer_shift(&offset, a_bits, &offset) ||
                    !integer_sum(a.parts, &offset, false, factor.parts)) return 0;
                integer_assign(factor.parts + 1, a.parts + 1);
                if (!work_product(&factor, coefficients + k, &left)) return 0;
            }
            if (k) {
                offset.words[0] = n + 2 - k; offset.count = 1; offset.negative = false;
                if (!integer_shift(&offset, a_bits, &offset) ||
                    !integer_sum(&offset, a.parts, true, factor.parts)) return 0;
                integer_assign(factor.parts + 1, a.parts + 1);
                factor.parts[1].negative = factor.parts[1].count && !factor.parts[1].negative;
                if (!work_product(&factor, coefficients + k - 1, &right)) return 0;
            }
            if (!work_sum(&left, &right, coefficients + k)) return 0;
        }
    }
    gaussian_work_t value, product, shifted, base, power;
    for (unsigned c = 0; c < 2; ++c) integer_assign(value.parts + c, coefficients[degree].parts + c);
    for (unsigned k = degree; k; --k) {
        if (!work_product(&value, &z, &product) ||
            !work_shift(coefficients + k - 1, z_bits * (degree - k + 1), &shifted) ||
            !work_sum(&product, &shifted, &value)) return 0;
    }
    integer_work_t one = {.words = {1}, .count = 1}, denominator;
    if (!integer_shift(&one, z_bits, &denominator) || !integer_sum(&denominator, z.parts, true, base.parts))
        return 0;
    integer_assign(base.parts + 1, z.parts + 1);
    base.parts[1].negative = base.parts[1].count && !base.parts[1].negative;
    integer_assign(power.parts, &one);
    power.parts[1].count = 0; power.parts[1].negative = false;
    for (unsigned exponent = degree + 1; exponent; exponent >>= 1) {
        if ((exponent & 1) && !work_product(&power, &base, &power)) return 0;
        if (exponent > 1 && !work_product(&base, &base, &base)) return 0;
    }
    if (!work_shift(&value, z_bits, &value) || !work_shift(&power, a_bits * degree, &power)) return 0;
    number2_t numerator = publish_work(&value), divisor = publish_work(&power);
    *result = num2_is_valid(numerator) && num2_is_valid(divisor) ?
        num2_div(numerator, divisor) : (number2_t){0};
    return num2_is_valid(*result) ? 1 : -1;
}

/* Q_(n,k)=2^(n*a_bits)*P_(n,k) has integer Gaussian coefficients. Keeping their
 * common binary denominator separate removes all coefficient-loop rational reductions. */
static number2_t dyadic_polynomial(number2_t z, number2_t a, unsigned degree, bool *handled)
{
    number2_t z_integer = {0}, a_integer = {0};
    unsigned z_bits = 0, a_bits = 0;
    int first = dyadic_operand(z, &z_integer, &z_bits);
    int second = first > 0 ? dyadic_operand(a, &a_integer, &a_bits) : 0;
    *handled = first < 0 || second < 0 || (first > 0 && second > 0);
    if (first <= 0 || second <= 0) return (number2_t){0};
    bool cartesian = num2_backend_of(&z_integer)->kind == NUMBER2_COMPLEX ||
                     num2_backend_of(&a_integer)->kind == NUMBER2_COMPLEX;
    if (cartesian) {
        number2_t bounded = {0};
        int status = bounded_polynomial(z_integer, a_integer, z_bits, a_bits, degree, &bounded);
        if (status) return bounded;
        status = word_polynomial(z_integer, a_integer, z_bits, a_bits, degree, &bounded);
        if (status) return bounded;
    }
    number2_t *coefficients = calloc(degree + 2, sizeof(*coefficients));
    if (!coefficients) return (number2_t){0};
    coefficients[0] = NUM2_ONE;
    number2_t denominator_a = num2_shl(NUM2_ONE, a_bits), result = {0};
    for (unsigned n = 0; n < degree; ++n) {
        for (unsigned remaining = n + 2; remaining; --remaining) {
            unsigned k = remaining - 1;
            number2_t left = NUM2_ZERO, right = NUM2_ZERO, first_factor = {0}, second_factor = {0};
            if (k <= n) {
                first_factor = num2_add(a_integer, num2_mul_long(denominator_a, k));
                left = num2_mul(first_factor, coefficients[k]);
            }
            if (k) {
                second_factor = num2_sub(num2_mul_long(denominator_a, (long)n + 2 - k), a_integer);
                right = num2_mul(second_factor, coefficients[k - 1]);
            }
            number2_t next = num2_add(left, right);
            num2_destroy(coefficients + k); coefficients[k] = next;
            num2_destroy(&first_factor); num2_destroy(&second_factor); num2_destroy(&left); num2_destroy(&right);
            if (!num2_is_valid(next)) goto done;
        }
    }
    number2_t value = num2_clone(coefficients[degree]);
    for (unsigned k = degree; k; --k) {
        number2_t product = num2_mul(value, z_integer);
        number2_t shifted = gaussian_shift(coefficients[k - 1], z_bits * (degree - k + 1), cartesian);
        number2_t next = num2_add(product, shifted);
        num2_destroy(&product); num2_destroy(&shifted); num2_destroy(&value); value = next;
        if (!num2_is_valid(value)) goto done;
    }
    number2_t base = num2_sub(num2_shl(NUM2_ONE, z_bits), z_integer);
    number2_t power = num2_pow_int(base, (int)degree + 1);
    number2_t denominator = gaussian_shift(power, a_bits * degree, cartesian);
    result = num2_div(gaussian_shift(value, z_bits, cartesian), denominator);
done:
    free(coefficients);
    return result;
}

/* Composing families share the same exact generating polynomial before any final numerical capture. */
number2_t num2_lerch_generating_polynomial(number2_t z, number2_t a, unsigned degree)
{
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    bool handled = false;
    number2_t result = dyadic_polynomial(z, a, degree, &handled);
    if (!handled) result = rational_polynomial(z, a, degree);
    return num2_scope_result(&scope, result);
}

/* Preserve every ordinary stored bit. Named coordinates regenerate at the composing budget,
 * then deliberately lose their identity so fraction extraction reads that finite snapshot. */
static number2_t exact_coordinate(number2_t source, size_t working)
{
    if (num2_is_exact(source)) return num2_clone(source);
    if (num2_constant_name(source)) {
        numr_t original = num2_real_borrow(source);
        numf_t *capture = numr_float_copy(&original, working + 64);
        numf_view_t view;
        numf_t *snapshot = capture && numf_borrow(capture, &view) ?
            numf_from_words(view.words, view.count, view.scale, view.negative, working + 64) : NULL;
        numf_free(capture);
        source = num2_float_publish(snapshot);
        if (!num2_is_valid(source)) return (number2_t){0};
    }
    number2_t numerator = {0}, denominator = {0};
    if (!num2_get_fraction_parts(source, &numerator, &denominator)) return (number2_t){0};
    return num2_div(numerator, denominator);
}

static number2_t exact_operand(number2_t source, size_t working, bool cartesian)
{
    number2_t real = exact_coordinate(num2_real_part(source), working);
    if (!num2_is_valid(real) || !cartesian) return real;
    number2_t imaginary = exact_coordinate(num2_imag_part(source), working);
    return num2_is_valid(imaginary) ? num2_create_from_parts(real, imaginary) : (number2_t){0};
}

static number2_t polynomial_work(const void *context, size_t precision)
{
    const request_t *request = context;
    if (precision > 15936) { errno = ERANGE; return (number2_t){0}; }
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t z = exact_operand(request->inputs[0], precision, request->cartesian);
    number2_t a = exact_operand(request->inputs[2], precision, request->cartesian);
    number2_t exact = num2_is_valid(z) && num2_is_valid(a) ?
        num2_lerch_generating_polynomial(z, a, (unsigned)-request->index) : (number2_t){0};
    number2_t coordinates[2] = {0}, result = {0};
    for (unsigned c = 0; num2_is_valid(exact) && c < (request->cartesian ? 2u : 1u); ++c) {
        number2_t component = c ? num2_imag_part(exact) : num2_real_part(exact);
        numr_t original = num2_real_borrow(component);
        coordinates[c] = num2_float_publish(numr_float_copy(&original, precision));
        if (!num2_is_valid(coordinates[c])) break;
    }
    if (num2_is_valid(coordinates[0])) {
        if (!request->cartesian) result = coordinates[0];
        else if (num2_is_valid(coordinates[1])) result = num2_create_from_parts(coordinates[0], coordinates[1]);
    }
    return num2_scope_result(&scope, result);
}

/* A nearby negative integer shift needs its original distance before finite capture. */
static bool guard(request_t *request)
{
    request->guard = 128;
    if (numr_sign(request->parts[2][0]) > 0) return true;
    numf_t *trial = numr_float_copy(request->parts[2][0], 64);
    if (!trial) return false;
    double value = numf_to_double(trial);
    numf_free(trial);
    if (!(value <= 0 && value >= -128)) return true;
    long nearest = (long)round(value);
    number2_t anchor = num2_create_from_long(nearest);
    numr_t centre = num2_real_borrow(anchor);
    numr_t difference = numr_binary(request->parts[2][0], &centre, NUMR_SUBTRACT, 64);
    num2_destroy(&anchor);
    numf_t *real = numr_kind(&difference) ? numr_float_copy(&difference, 64) : NULL;
    numf_t *imaginary = real ? numr_float_copy(request->parts[2][1], 64) : NULL;
    numr_destroy(&difference);
    bool ok = real && imaginary;
    bool exact_real_anchor = ok && numf_top(real) == INT64_MIN;
    __int128 distance = ok ? numf_top(real) : 0;
    if (ok && numf_top(imaginary) > distance) distance = numf_top(imaginary);
    numf_free(real); numf_free(imaginary);
    /* A separately stored imaginary displacement does not erase an exactly integral real
     * coordinate. Extra cancellation guards are needed only for a non-zero real displacement. */
    if (exact_real_anchor) return true;
    if (ok && distance != INT64_MIN && distance < -32) {
        if (128 - distance > 8192) { errno = ERANGE; return false; }
        request->guard = (size_t)(128 - distance);
    }
    return ok;
}

static void *evaluate(void *context)
{
    const request_t *request = context;
    numf_t *previous[2] = {0};
    void *answer = NULL;
    for (size_t extra = request->guard; request->precision + extra + 32 <= 15936;
         extra += extra < request->guard + 64 ? 32 : extra / 2) {
        size_t working = request->precision + extra;
        numf_t *captured[3][2] = {{0}}, *value[2] = {0}, *rounded[2] = {0};
        const numf_t *sources[3][2] = {{0}};
        bool ok = true;
        for (unsigned k = 0; ok && k < 3; ++k) {
            for (unsigned c = 0; ok && c < 2; ++c) {
                sources[k][c] = numr_float_operand(request->parts[k][c], working + 32, captured[k] + c);
                ok = sources[k][c] != NULL;
            }
        }
        __int128 error = 0;
        if (ok) ok = numc_lerch_work_parts(sources, request->real, working, value, &error);
        int status = ok ? 1 : -1;
        for (unsigned c = 0; status > 0 && c < (request->real ? 1u : 2u); ++c)
            status = numf_round_absolute(value[c], error + 4, request->precision, rounded + c);
        if (status > 0 && request->real && request->cartesian) {
            rounded[1] = numf_small(0, request->precision);
            if (!rounded[1]) status = -1;
        }
        bool agreement = status > 0 && numf_same_rounding(previous[0], rounded[0]) &&
                         (!request->cartesian || numf_same_rounding(previous[1], rounded[1]));
        for (unsigned k = 0; k < 3; ++k) numf_clear(captured[k], 2);
        numf_clear(value, 2); numf_clear(previous, 2);
        if (agreement) {
            if (request->cartesian) answer = numc_capture_floats(rounded[0], rounded[1]);
            else if (numf_escape(rounded)) { answer = rounded[0]; rounded[0] = NULL; }
            numf_clear(rounded, 2); break;
        }
        previous[0] = rounded[0]; previous[1] = rounded[1];
        if (status < 0) break;
        errno = ERANGE;
    }
    numf_clear(previous, 2);
    return answer;
}

static number2_t lerch(number2_t z, number2_t s, number2_t a)
{
    number2_t inputs[3] = {z, s, a};
    request_t request = {.inputs = {z, s, a}, .real = true, .zero = num2_real_borrow(NUM2_ZERO)};
    bool exact = true;
    for (unsigned k = 0; k < 3; ++k) {
        const number2_backend_t *backend = num2_backend_of(inputs + k);
        if (!backend) { errno = EINVAL; return (number2_t){0}; }
        size_t bits = num2_get_prec_bits(inputs[k]);
        if (bits > request.precision) request.precision = bits;
        exact = exact && num2_is_exact(inputs[k]);
        request.real = request.real && num2_is_real(inputs[k]);
        if (backend->kind == NUMBER2_COMPLEX) {
            request.cartesian = true;
            for (unsigned c = 0; c < 2; ++c)
                request.parts[k][c] = numc_component(num2_payload(inputs + k), c ? NUMC_IMAGINARY : NUMC_REAL);
        } else {
            request.scalar[k] = num2_real_borrow(inputs[k]);
            request.parts[k][0] = request.scalar + k; request.parts[k][1] = &request.zero;
        }
        if (k != 1) request.named = request.named || numr_is_named(request.parts[k][0]) ||
                                                   numr_is_named(request.parts[k][1]);
    }
    if (num2_is_zero(z)) return num2_pow(a, num2_neg(s));
    if (num2_is_zero(s)) return num2_div(NUM2_ONE, num2_sub(NUM2_ONE, z));
    if (num2_eq(z, NUM2_ONE)) return num2_zetah(s, a);
    if (num2_is_real(a) && !num2_gt(a, NUM2_ZERO)) { errno = EDOM; return (number2_t){0}; }
    request.integral = num2_is_integer(s) && num2_int_argument(s, &request.index);
    if (!request.precision) request.precision = num2_get_default_prec_bits();
    if (request.precision > 8192) { errno = ERANGE; return (number2_t){0}; }
    if (request.integral && request.index <= 0 && request.index >= -64) {
        if (exact) return num2_lerch_generating_polynomial(z, a, (unsigned)-request.index);
        return request.named ? num2_refine_math(&request, request.precision, polynomial_work) :
            polynomial_work(&request, request.precision);
    }
    if (!guard(&request)) return (number2_t){0};
    void *value = numf_workspace_run(evaluate, &request);
    return request.cartesian ? num2_complex_publish(value) : num2_float_publish(value);
}

/* Preserve original sources and release all composing identity temporaries before returning. */
number2_t num2_lerch_phi(const number2_t z, const number2_t s, const number2_t a)
{
    NUM2_SCOPE(scope);
    if (!scope) return (number2_t){0};
    number2_t result = lerch(z, s, a);
    if (num2_is_valid(result) && num2_backend_of(&result)->kind != NUMBER2_COMPLEX &&
        (num2_backend_of(&z)->kind == NUMBER2_COMPLEX || num2_backend_of(&s)->kind == NUMBER2_COMPLEX ||
         num2_backend_of(&a)->kind == NUMBER2_COMPLEX)) {
        size_t bits = num2_get_prec_bits(result);
        number2_t zero = bits ? num2_float_publish(numf_small(0, bits)) : NUM2_ZERO;
        result = num2_is_valid(zero) ? num2_create_from_parts(result, zero) : (number2_t){0};
    }
    return num2_scope_result(&scope, result);
}
