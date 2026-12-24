/**
 * @file division_fixture.c
 * @brief Expand exact division-midpoint fixtures with independent native unsigned word arithmetic.
 *
 * A sparse or dense retained quotient Q gives the exact numerator (2Q+1)D plus a displacement.
 * The product is expanded into a shifted divisor and one or three unshifted divisors, without
 * numerical-library multiplication or division. Removing trailing zeros preserves every original
 * numerator bit, and midpoint parity supplies the analytically rounded integer. Optional benchmark
 * references verify the construction separately before ordinary tests use it without an oracle.
 */
#include <errno.h>
#include <stdlib.h>

#include "division_fixture.h"

static size_t significant_words(const uint64_t *words, size_t count)
{
    while (count && !words[count - 1])
        --count;
    return count;
}

static bool accumulate(uint64_t *left, size_t capacity, const uint64_t *right, size_t count, bool subtract)
{
    uint64_t carry = 0;
    for (size_t i = 0; i < capacity; ++i) {
        uint64_t word = i < count ? right[i] : 0, before = left[i];
        if (subtract) {
            uint64_t difference = before - word;
            left[i] = difference - carry;
            carry = (before < word) | (difference < carry);
        } else {
            __uint128_t sum = (__uint128_t)before + word + carry;
            left[i] = (uint64_t)sum;
            carry = (uint64_t)(sum >> 64);
        }
    }
    return !carry;
}

static size_t remove_trailing_zeros(uint64_t *words, size_t count)
{
    size_t low = 0;
    while (low < count && !words[low])
        ++low;
    unsigned shift = low < count ? (unsigned)__builtin_ctzll(words[low]) : 0;
    for (size_t i = 0; i < count - low; ++i) {
        uint64_t value = words[i + low] >> shift;
        if (shift && i + low + 1 < count)
            value |= words[i + low + 1] << (64 - shift);
        words[i] = value;
    }
    for (size_t i = count - low; i < count; ++i)
        words[i] = 0;
    return low * 64 + shift;
}

/* Derive exact source and answer words without any candidate or reference numerical operation. */
bool test_division_fixture_make(const uint64_t *divisor, size_t count, size_t precision,
        bool dense, bool odd, int offset, test_division_fixture_t *fixture)
{
    if (!fixture || fixture->source_words || fixture->expected_words || !divisor || !count || count > 2048 ||
        !(divisor[0] & 1) || !divisor[count - 1] || precision < 2 || precision > 131072 || offset < -1 || offset > 1) {
        errno = EINVAL;
        return false;
    }
    size_t capacity = count + (precision + 65) / 64 + 1, answer_capacity = (precision + 64) / 64 + 1;
    uint64_t *source = calloc(capacity, sizeof(*source)), *expected = calloc(answer_capacity, sizeof(*expected));
    if (!source || !expected) {
        free(source);
        free(expected);
        errno = ENOMEM;
        return false;
    }
    size_t power = precision + dense, word_shift = power / 64;
    unsigned bit_shift = (unsigned)(power % 64);
    for (size_t i = 0; i < count; ++i) {
        source[i + word_shift] |= divisor[i] << bit_shift;
        if (bit_shift)
            source[i + word_shift + 1] |= divisor[i] >> (64 - bit_shift);
    }
    unsigned repetitions = odd ? (dense ? 1 : 3) : (dense ? 3 : 1);
    bool ok = true;
    for (unsigned i = 0; i < repetitions; ++i)
        ok = accumulate(source, capacity, divisor, count, dense) && ok;
    uint64_t unit = 1;
    if (offset)
        ok = accumulate(source, capacity, &unit, 1, offset < 0) && ok;
    size_t result_power = dense ? precision : precision - 1;
    expected[result_power / 64] = UINT64_C(1) << (result_power % 64);
    if (dense) {
        uint64_t adjustment = odd ? 1 : 2;
        ok = accumulate(expected, answer_capacity, &adjustment, 1, true) && ok;
    } else if (odd)
        ok = accumulate(expected, answer_capacity, &unit, 1, false) && ok;
    if (offset > 0 || (!offset && odd))
        ok = accumulate(expected, answer_capacity, &unit, 1, false) && ok;
    if (!ok) {
        free(source);
        free(expected);
        errno = EINVAL;
        return false;
    }
    size_t used = significant_words(source, capacity);
    size_t scale = remove_trailing_zeros(source, used);
    used = significant_words(source, used);
    size_t bits = used ? (used - 1) * 64 + 64 - (unsigned)__builtin_clzll(source[used - 1]) : 0;
    *fixture = (test_division_fixture_t){source, used, bits, (int64_t)scale,
                                       expected, significant_words(expected, answer_capacity)};
    return true;
}

/* Release the two independent owned word arrays and expire their recorded views. */
void test_division_fixture_clear(test_division_fixture_t *fixture)
{
    if (!fixture)
        return;
    free(fixture->source_words);
    free(fixture->expected_words);
    *fixture = (test_division_fixture_t){0};
}
