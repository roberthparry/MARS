/**
 * @file number2_bits.c
 * @brief Exact integer bit inspection and fallbacks for concrete logical methods.
 *
 * Bit queries inspect each representation's infinite two's-complement sequence.
 * Representations without a dedicated method use exact complement and shift
 * fallbacks. The selected portable or native entry points dispatch the public
 * logical operations; owning integer kernels retain private sign-magnitude storage.
 * Inline primitive population queries read their registered extended bit patterns
 * directly instead of constructing temporary magnitude views.
 * No fixed-width wrap or floating conversion occurs.
 */
#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_PRIMITIVE_INTERNAL_ACCESS
#include "number2_primitive_internal.h"

static size_t first_nonzero(const number2_integer_view_t *number)
{
    size_t index = 0;
    while (index < number->count && !number->words[index])
        ++index;
    return index;
}

static uint64_t twos_word(const number2_integer_view_t *number, size_t index, size_t first)
{
    uint64_t word = index < number->count ? number->words[index] : 0;
    if (!number->negative)
        return word;
    return index < first ? 0 : index == first ? 0 - word : ~word;
}

/* Inspect one bit with the integer's unbounded sign extension. */
bool num2_test_bit(const number2_t number, size_t bit_index)
{
    number2_integer_view_t view;
    if (!num2_integer_borrow(&number, &view))
        return false;
    size_t word = bit_index / 64;
    if (word >= view.count)
        return view.negative;
    return (twos_word(&view, word, view.negative ? first_nonzero(&view) : 0) >> (bit_index % 64)) & 1;
}

/* Representations without a complement method retain the exact identity ~x = -(x+1). */
number2_t num2_complement_span(number2_t number)
{
    number2_t incremented = num2_add_long(number, 1), result = num2_neg(incremented);
    num2_destroy(&incremented);
    return result;
}

static number2_t left_shift(number2_t number, unsigned long bits)
{
    return numz_shift_owned(number, bits, true);
}

static number2_t right_shift(number2_t number, unsigned long bits)
{
    return numz_shift_owned(number, bits, false);
}

/* Native shift tables retain the same unbounded span fallback for overflowing results. */
number2_t num2_shift_span(number2_t number, unsigned long distance, bool left)
{
    return left ? left_shift(number, distance) : right_shift(number, distance);
}

static size_t population(const uint64_t *words, size_t count)
{
    size_t result = 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned bits = (unsigned)__builtin_popcountll(words[i]);
        if (result > SIZE_MAX - bits)
            return SIZE_MAX;
        result += bits;
    }
    return result;
}

static size_t distance(const number2_integer_view_t *left, const number2_integer_view_t *right)
{
    size_t count = left->count > right->count ? left->count : right->count;
    size_t first_a = left->negative ? first_nonzero(left) : 0;
    size_t first_b = right->negative ? first_nonzero(right) : 0, result = 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned bits = (unsigned)__builtin_popcountll(twos_word(left, i, first_a) ^ twos_word(right, i, first_b));
        if (result > SIZE_MAX - bits)
            return SIZE_MAX;
        result += bits;
    }
    return result;
}

#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
static inline bool primitive_negative(const number2_backend_t *backend, unsigned __int128 bits) {
    return backend->primitive_signed && (bits >> 127);
}

__attribute__((target("popcnt")))
static size_t population_pair_native(unsigned __int128 bits)
{
    return (size_t)__builtin_popcountll((uint64_t)bits) + __builtin_popcountll((uint64_t)(bits >> 64));
}

__attribute__((target("popcnt")))
static size_t population_native(const uint64_t *words, size_t count)
{
    size_t result = 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned bits = (unsigned)__builtin_popcountll(words[i]);
        if (result > SIZE_MAX - bits)
            return SIZE_MAX;
        result += bits;
    }
    return result;
}

__attribute__((target("popcnt")))
static size_t distance_native(const number2_integer_view_t *left, const number2_integer_view_t *right)
{
    size_t count = left->count > right->count ? left->count : right->count;
    size_t first_a = left->negative ? first_nonzero(left) : 0;
    size_t first_b = right->negative ? first_nonzero(right) : 0, result = 0;
    for (size_t i = 0; i < count; ++i) {
        unsigned bits = (unsigned)__builtin_popcountll(twos_word(left, i, first_a) ^ twos_word(right, i, first_b));
        if (result > SIZE_MAX - bits)
            return SIZE_MAX;
        result += bits;
    }
    return result;
}
#endif

/* Borrow the magnitude once and select a population instruction only on supporting processors. */
size_t num2_popcount(number2_t number)
{
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    const number2_backend_t *backend = num2_backend_of(&number);
    if (backend && backend->primitive && __builtin_cpu_supports("popcnt")) {
        unsigned __int128 bits = backend->native_bits(&number);
        return primitive_negative(backend, bits) ? SIZE_MAX : population_pair_native(bits);
    }
#endif
    number2_integer_view_t view;
    if (!num2_integer_borrow(&number, &view) || view.negative)
        return SIZE_MAX;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    if (__builtin_cpu_supports("popcnt"))
        return population_native(view.words, view.count);
#endif
    return population(view.words, view.count);
}

/* Equal sign extensions cancel; different signs have infinitely many differing bits. */
size_t num2_hamdist(number2_t left, number2_t right)
{
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    const number2_backend_t *a_backend = num2_backend_of(&left), *b_backend = num2_backend_of(&right);
    if (a_backend && b_backend && a_backend->primitive && b_backend->primitive && __builtin_cpu_supports("popcnt")) {
        unsigned __int128 a_bits = a_backend->native_bits(&left), b_bits = b_backend->native_bits(&right);
        return primitive_negative(a_backend, a_bits) != primitive_negative(b_backend, b_bits)
                   ? SIZE_MAX : population_pair_native(a_bits ^ b_bits);
    }
#endif
    number2_integer_view_t a, b;
    if (!num2_integer_borrow(&left, &a) || !num2_integer_borrow(&right, &b) || a.negative != b.negative)
        return SIZE_MAX;
#if defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
    if (__builtin_cpu_supports("popcnt"))
        return distance_native(&a, &b);
#endif
    return distance(&a, &b);
}

/* Inspect complete words, then use one trailing-bit instruction for the first matching span. */
size_t num2_scan_bit(number2_t number, size_t start, bool set)
{
    number2_integer_view_t view;
    if (!num2_integer_borrow(&number, &view))
        return SIZE_MAX;
    size_t count = view.count, first = view.negative ? first_nonzero(&view) : 0, index = start / 64;
    if (index >= count)
        return view.negative == set ? start : SIZE_MAX;
    uint64_t word = twos_word(&view, index, first) ^ (set ? 0 : UINT64_MAX);
    word &= UINT64_MAX << (start % 64);
    for (;;) {
        if (word)
            return index * 64 + (unsigned)__builtin_ctzll(word);
        if (++index >= count)
            return view.negative == set && index <= SIZE_MAX / 64 ? index * 64 : SIZE_MAX;
        word = twos_word(&view, index, first) ^ (set ? 0 : UINT64_MAX);
    }
}

/* Select the existing concrete set/clear route without introducing a second bit representation. */
number2_t num2_toggle_bit(number2_t number, size_t bit_index)
{
    return numz_toggle_bit_owned(number, bit_index);
}
