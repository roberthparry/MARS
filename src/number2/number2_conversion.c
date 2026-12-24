/**
 * @file number2_conversion.c
 * @brief Portable integer byte/radix interchange and checked native real-value conversions.
 *
 * Byte interchange uses a canonical big-endian magnitude independently of host
 * word layout. Power-of-two radices use direct bit extraction; other bases use
 * native-word chunks and exact registered arithmetic. No external engine is used.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_RATIONAL_INTERNAL_ACCESS
#include "number2_rational_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"

static const char digits[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
static const char binary_digits[] = "0123456789abcdefghijklmnopqrstuv";
static const unsigned char radix_digits[256] = {
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
      0,   1,   2,   3,   4,   5,   6,   7,   8,   9, 255, 255, 255, 255, 255, 255,
    255,  10,  11,  12,  13,  14,  15,  16,  17,  18,  19,  20,  21,  22,  23,  24,
     25,  26,  27,  28,  29,  30,  31,  32,  33,  34,  35, 255, 255, 255, 255, 255,
    255,  36,  37,  38,  39,  40,  41,  42,  43,  44,  45,  46,  47,  48,  49,  50,
     51,  52,  53,  54,  55,  56,  57,  58,  59,  60,  61, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
    255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
};

static size_t view_bits(const number2_integer_view_t *view)
{
    return view->count ? view->count * 64 - (unsigned)__builtin_clzll(view->words[view->count - 1]) : 0;
}

/* Decode the canonical wire magnitude once, then let the owner select native or wide storage. */
number2_t num2_create_from_bytes(const unsigned char *bytes, size_t count, bool negative)
{
    if (!bytes && count) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (count > SIZE_MAX - 7) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    size_t words = (count + 7) / 8;
    uint64_t small[4] = {0}, *buffer = words <= 4 ? small : calloc(words, sizeof(*buffer));
    if (!buffer)
        return (number2_t){0};
    for (size_t i = 0; i < count; ++i)
        buffer[i / 8] |= (uint64_t)bytes[count - i - 1] << ((i % 8) * 8);
    number2_t result = num2_integer_from_words(buffer, words, negative);
    if (buffer != small)
        free(buffer);
    return result;
}

/* Export without allocating or exposing concrete representation words. */
int num2_to_bytes(number2_t number, unsigned char *bytes, size_t capacity, size_t *used)
{
    number2_integer_view_t view;
    if (!used || !num2_integer_borrow(&number, &view)) {
        errno = EINVAL;
        return -1;
    }
    size_t bits = view_bits(&view), count = bits / 8 + !!(bits % 8);
    if (bytes && capacity < count) {
        errno = ERANGE;
        return -1;
    }
    if (bytes) {
        for (size_t i = 0; i < count; ++i)
            bytes[count - i - 1] = (unsigned char)(view.words[i / 8] >> ((i % 8) * 8));
    }
    *used = count;
    return 0;
}

/* Signed minima fit exactly when the extra magnitude bit is a lone power of two. */
static bool fits_view(const number2_integer_view_t *view, unsigned bits, bool is_signed)
{
    if (!bits)
        return false;
    size_t actual = view_bits(view);
    if (!is_signed)
        return !view->negative && actual <= bits;
    if (actual < bits)
        return true;
    if (actual != bits || !view->negative)
        return false;
    size_t top = (actual - 1) / 64;
    if (view->words[top] != (UINT64_C(1) << ((actual - 1) % 64)))
        return false;
    for (size_t i = 0; i < top; ++i)
        if (view->words[i])
            return false;
    return true;
}

/* Check the magnitude once, including the asymmetric signed minimum. */
bool num2_fits_integer(number2_t number, unsigned bits, bool is_signed)
{
    number2_integer_view_t view;
    return num2_integer_borrow(&number, &view) && fits_view(&view, bits, is_signed);
}

/* Checked native conversion never silently wraps or truncates. */
bool num2_to_ulong(number2_t number, unsigned long *value)
{
    number2_integer_view_t view;
    if (!value || !num2_integer_borrow(&number, &view) || !fits_view(&view, sizeof(*value) * CHAR_BIT, false))
        return false;
    *value = view.count ? (unsigned long)view.words[0] : 0;
    return true;
}

/* Avoid negating LONG_MIN while converting a signed native boundary. */
bool num2_to_long(number2_t number, long *value)
{
    number2_integer_view_t view;
    if (!value || !num2_integer_borrow(&number, &view) || !fits_view(&view, sizeof(*value) * CHAR_BIT, true))
        return false;
    unsigned long magnitude = view.count ? (unsigned long)view.words[0] : 0;
    *value = view.negative ? (magnitude == (unsigned long)LONG_MAX + 1 ? LONG_MIN : -(long)magnitude) : (long)magnitude;
    return true;
}

/* Round a borrowed exact scaled quotient on binary64's actual normal or subnormal grid. */
static double ratio_double(numf_view_t numerator, numf_view_t denominator)
{
    uint64_t encoded = (uint64_t)numerator.negative << 63;
    if (!numerator.count) { double zero = 0; return zero; }
    int64_t nbits = (int64_t)((numerator.count - 1) * 64 + 64 - __builtin_clzll(numerator.words[numerator.count - 1]));
    int64_t dbits = (int64_t)((denominator.count - 1) * 64 + 64 - __builtin_clzll(denominator.words[denominator.count - 1]));
    int64_t exponent = nbits - dbits + numerator.scale;
    numf_view_t magnitude = numerator, boundary = denominator;
    magnitude.negative = false;
    boundary.scale = exponent;
    if (numf_order_views(&magnitude, &boundary) < 0) --exponent;
    if (exponent > 1023) {
        encoded |= UINT64_C(0x7ff0000000000000);
    } else if (exponent == -1075) {
        boundary.scale = -1075;
        encoded |= numf_order_views(&magnitude, &boundary) > 0;
    } else if (exponent >= -1074) {
        size_t precision = exponent >= -1022 ? 53 : (size_t)(exponent + 1075);
        numf_t *rounded = numf_binary_views(&numerator, &denominator, NUMF_DIVIDE, precision);
        double result = rounded ? numf_to_double(rounded) : NAN;
        numf_free(rounded);
        return result;
    }
    double result;
    memcpy(&result, &encoded, sizeof(result));
    return result;
}

/* Preserve the exact subtraction residual in raw words, avoiding fraction owners and repeated reduction. */
static qfloat_t rational_qfloat(number2_t value)
{
    double high = num2_to_double(value);
    if (!isfinite(high)) return (qfloat_t){high, 0};
    if (!high) return (qfloat_t){high, high};
    numq_view_t original;
    if (!numq_borrow(num2_payload(&value), &original)) return QF_NAN;
    size_t last = original.denominator_count - 1;
    uint64_t top = original.denominator[last];
    if (!(top & (top - 1))) {
        size_t first = 0;
        while (first < last && !original.denominator[first]) ++first;
        if (first == last) {
            numf_view_t source = {.words = original.numerator, .count = original.numerator_count,
                                  .scale = -(int64_t)(last * 64 + __builtin_ctzll(top)),
                                  .negative = original.negative};
            return numf_view_to_qfloat(&source, high);
        }
    }
    int64_t scale;
    bool negative;
    uint64_t word = numf_double_parts(high, &scale, &negative);
    size_t count = original.numerator_count > original.denominator_count ?
                   original.numerator_count : original.denominator_count;
    if (count > SIZE_MAX / (3 * sizeof(uint64_t)) - 20) { errno = EOVERFLOW; return QF_NAN; }
    count += 20; /* Finite binary64 contributes at most1074 shift bits and one product word. */
    uint64_t automatic[3 * 128];
    uint64_t *storage = count <= 128 ? automatic : malloc(3 * count * sizeof(*storage));
    if (!storage) return QF_NAN;
    uint64_t *product = storage, *shifted = storage + count, *difference = storage + 2 * count;
    size_t used = num2_integer_product_span(product, original.denominator, original.denominator_count, &word, 1);
    if (used == SIZE_MAX) { if (storage != automatic) free(storage); return QF_NAN; }
    number2_integer_view_t left = {.words = original.numerator, .count = original.numerator_count};
    number2_integer_view_t right = {.words = product, .count = used};
    if (scale < 0) {
        left.count = num2_integer_shift_left_span(shifted, left.words, left.count, (size_t)-scale);
        left.words = shifted;
    } else if (scale) {
        right.count = num2_integer_shift_left_span(shifted, right.words, right.count, (size_t)scale);
        right.words = shifted;
    }
    bool residual_negative;
    size_t residual_count = num2_integer_sum_words(difference, &left, &right, true, &residual_negative);
    double low = NAN;
    if (residual_count != SIZE_MAX) {
        numf_view_t numerator = {.words = difference, .count = residual_count, .scale = scale < 0 ? scale : 0,
                                .negative = original.negative != residual_negative};
        numf_view_t denominator = {.words = original.denominator, .count = original.denominator_count};
        low = ratio_double(numerator, denominator);
    }
    if (storage != automatic) free(storage);
    return isnan(low) ? QF_NAN : (qfloat_t){high, low};
}

/* Keep borrowed integer/Cartesian views out of the direct floating dispatch frame. */
static __attribute__((noinline)) qfloat_t exact_qfloat(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!backend) { errno = EINVAL; return QF_NAN; }
    if (backend->kind == NUMBER2_COMPLEX) {
        const numc_t *value = num2_payload(&number);
        if (!numc_is_real(value)) { errno = EDOM; return QF_NAN; }
        return num2_to_qfloat(numr_borrow_number(numc_component(value, NUMC_REAL)));
    }
    if (backend->kind == NUMBER2_RATIONAL) return rational_qfloat(number);
    double high = num2_to_double(number);
    if (!isfinite(high)) return (qfloat_t){high, 0};
    number2_integer_view_t value;
    if (!num2_integer_borrow(&number, &value)) return QF_NAN;
    if (!value.count || (value.count == 1 && value.words[0] <= (UINT64_C(1) << 53)))
        return (qfloat_t){high, 0};
    numf_view_t source = {.words = value.words, .count = value.count, .negative = value.negative};
    return numf_view_to_qfloat(&source, high);
}

/* Native output retains the independently typed real component and every original residual digit. */
qfloat_t num2_to_qfloat(const number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend && backend->kind == NUMBER2_FLOAT) {
        return numf_to_qfloat(num2_payload(&number));
    }
    return exact_qfloat(number);
}

/* Separate exponent extraction avoids overflow even for integers far beyond binary64. */
double num2_to_double_exp(number2_t number, long *exponent)
{
    if (exponent && num2_is_valid(number) && num2_backend_of(&number)->kind == NUMBER2_RATIONAL)
        return num2_rational_double(number, exponent);
    number2_integer_view_t view;
    if (!exponent || !num2_integer_borrow(&number, &view)) {
        errno = EINVAL;
        return NAN;
    }
    size_t bits = view_bits(&view);
    if (bits > LONG_MAX) {
        errno = EOVERFLOW;
        return NAN;
    }
    if (!bits) {
        *exponent = 0;
        return 0;
    }
    size_t retained = bits < 53 ? bits : 53, start = bits - retained;
    uint64_t top = view.words[start / 64] >> (start % 64);
    if (start % 64 && start / 64 + 1 < view.count)
        top |= view.words[start / 64 + 1] << (64 - start % 64);
    top &= (UINT64_C(1) << retained) - 1;
    *exponent = (long)bits;
    double mantissa = ldexp((double)top, -(int)retained);
    return view.negative ? -mantissa : mantissa;
}

static unsigned digit_value(unsigned char c, unsigned base)
{
    unsigned digit = radix_digits[c];
    return base <= 36 && digit >= 36 && digit < 62 ? digit - 26 : digit;
}

static number2_t parse_binary_radix(const char *text, unsigned base, bool negative)
{
    size_t length = strlen(text);
    unsigned width = (unsigned)__builtin_ctz(base);
    if (length > (SIZE_MAX - 63) / width) {
        errno = EOVERFLOW;
        return (number2_t){0};
    }
    size_t count = (length * width + 63) / 64;
    uint64_t small[64], *words = count <= 64 ? small : malloc(count * sizeof(*words));
    if (!words)
        return (number2_t){0};
    bool ok = true;
    if (64 % width == 0) {
        size_t group = 64 / width, leading = length % group;
        if (!leading)
            leading = group;
        for (size_t position = 0, output = count; output; --output) {
            size_t end = position + (output == count ? leading : group);
            uint64_t word = 0;
            while (position < end) {
                unsigned digit = digit_value((unsigned char)text[position++], base);
                if (digit >= base) {
                    errno = EINVAL;
                    ok = false;
                    break;
                }
                word = (word << width) | digit;
            }
            if (!ok)
                break;
            words[output - 1] = word;
        }
        goto capture;
    }
    memset(words, 0, count * sizeof(*words));
    for (size_t i = 0; i < length; ++i) {
        unsigned digit = digit_value((unsigned char)text[length - i - 1], base);
        if (digit >= base) {
            errno = EINVAL;
            ok = false;
            break;
        }
        size_t bit = i * width;
        unsigned shift = bit % 64;
        words[bit / 64] |= (uint64_t)digit << shift;
        if (shift + width > 64)
            words[bit / 64 + 1] |= (uint64_t)digit >> (64 - shift);
    }
capture:;
    number2_t result = ok ? num2_integer_from_words(words, count, negative) : (number2_t){0};
    if (words != small)
        free(words);
    return result;
}

/* Strict parsing rejects partial strings, whitespace and out-of-radix digits. */
number2_t num2_create_from_base(const char *text, unsigned base)
{
    if (!text || base < 2 || base > 62) {
        errno = EINVAL;
        return (number2_t){0};
    }
    bool negative = *text == '-';
    if (*text == '-' || *text == '+')
        ++text;
    if (!*text) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (!(base & (base - 1)))
        return parse_binary_radix(text, base, negative);
    number2_t result = num2_new();
    unsigned long chunk = 0, scale = 1;
    for (const unsigned char *p = (const unsigned char *)text;; ++p) {
        unsigned digit = *p ? digit_value(*p, base) : 0;
        if (*p && digit >= base) {
            num2_destroy(&result);
            errno = EINVAL;
            return result;
        }
        if (!*p || scale > ULONG_MAX / base) {
            number2_t multiplier = num2_integer_from_u128(scale, false);
            number2_t addend = num2_integer_from_u128(chunk, false);
            number2_t next = num2_addmul(addend, result, multiplier);
            num2_destroy(&multiplier);
            num2_destroy(&addend);
            num2_destroy(&result);
            result = next;
            chunk = 0;
            scale = 1;
        }
        if (!*p || !num2_is_valid(result))
            break;
        chunk = chunk * base + digit;
        scale *= base;
    }
    if (negative) {
        number2_t signed_result = num2_neg(result);
        num2_destroy(&result);
        result = signed_result;
    }
    return result;
}

/* Repeated word-radix divisions retain every digit; binary radices read words directly. */
char *num2_to_base(number2_t number, unsigned base)
{
    number2_integer_view_t view;
    if (!num2_integer_borrow(&number, &view) || base < 2 || base > 62) {
        errno = EINVAL;
        return NULL;
    }
    if (base == 10)
        return num2_to_c_string(number);
    size_t bits = view_bits(&view);
    if (bits > SIZE_MAX - 3) {
        errno = EOVERFLOW;
        return NULL;
    }
    unsigned binary_width = !(base & (base - 1)) ? (unsigned)__builtin_ctz(base) : 0;
    size_t length = binary_width ? bits / binary_width + !!(bits % binary_width) : bits;
    char *buffer = malloc(length + 3);
    if (!buffer)
        return NULL;
    size_t used = 0;
    if (binary_width) {
        if (view.negative)
            buffer[used++] = '-';
        if (!bits)
            buffer[used++] = '0';
        if (bits && 64 % binary_width == 0) {
            char *end = buffer + used + length;
            size_t remaining = length;
            for (size_t i = 0; i < view.count; ++i) {
                size_t count = remaining < 64 / binary_width ? remaining : 64 / binary_width;
                uint64_t word = view.words[i];
                for (size_t j = 0; j < count; ++j) {
                    *--end = binary_digits[word & (base - 1)];
                    word >>= binary_width;
                }
                remaining -= count;
            }
            buffer[used + length] = 0;
            return buffer;
        }
        for (size_t position = length; position-- > 0;) {
            size_t bit = position * binary_width;
            uint64_t word = view.words[bit / 64] >> (bit % 64);
            if (bit % 64 + binary_width > 64 && bit / 64 + 1 < view.count)
                word |= view.words[bit / 64 + 1] << (64 - bit % 64);
            buffer[used++] = binary_digits[word & (base - 1)];
        }
        buffer[used] = 0;
        return buffer;
    } else {
        unsigned long radix = base;
        unsigned width = 1;
        while (radix <= ULONG_MAX / base) {
            radix *= base;
            ++width;
        }
        number2_t value = num2_abs(number), divisor = num2_integer_from_u128(radix, false);
        while (num2_is_valid(value) && !num2_is_zero(value)) {
            number2_t quotient = {0}, remainder = {0};
            if (num2_divmod(value, divisor, &quotient, &remainder)) {
                num2_destroy(&value);
                break;
            }
            unsigned long chunk = (unsigned long)num2_word(&remainder, 0);
            bool last = num2_is_zero(quotient);
            for (unsigned i = 0; i < width; ++i) {
                unsigned d = chunk % base;
                buffer[used++] = base <= 36 && d >= 10 ? (char)('a' + d - 10) : digits[d];
                chunk /= base;
                if (last && !chunk)
                    break;
            }
            num2_destroy(&remainder);
            num2_destroy(&value);
            value = quotient;
        }
        bool ok = num2_is_valid(value) && num2_is_valid(divisor);
        num2_destroy(&value);
        num2_destroy(&divisor);
        if (!ok) {
            free(buffer);
            return NULL;
        }
    }
    if (!used)
        buffer[used++] = '0';
    if (view.negative)
        buffer[used++] = '-';
    buffer[used] = 0;
    for (size_t i = 0; i < used / 2; ++i) {
        char c = buffer[i];
        buffer[i] = buffer[used - i - 1];
        buffer[used - i - 1] = c;
    }
    return buffer;
}
