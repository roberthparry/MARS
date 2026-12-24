/**
 * @file root_capture_fixture.c
 * @brief Construct analytic root-rounding fixtures with independent native unsigned word arithmetic.
 *
 * For L equal to a power of two or one less than a power of two, the source is
 * (L*L or (2*L+1)*(2*L+1))*2^extra+delta. Expanding these squares into three powers
 * of two avoids any numerical-library multiplication. The midpoint displacement and parity of L
 * determine the expected nearest-even neighbour. The retained extra bits keep exact-square
 * perturbations strictly inside their rounding cells. Optional benchmarks independently check
 * these identities against their external reference engines before collecting timings.
 * Complete hexadecimal answers for other numerical families use the same independent word views.
 */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "root_capture_fixture.h"

static size_t significant_words(const uint64_t *words, size_t count)
{
    while (count && !words[count - 1])
        --count;
    return count;
}

/* Share complete native fixture parsing without converting through a numerical implementation. */
bool test_root_dyadic_load_hex(sqlite3_stmt *row, int first, uint64_t **storage, test_root_dyadic_t *value)
{
    if (!row || !storage || !value || first < 0 || sqlite3_column_count(row) < 3 ||
        first > sqlite3_column_count(row) - 3 || sqlite3_column_type(row, first) != SQLITE_TEXT ||
        sqlite3_column_type(row, first + 1) != SQLITE_INTEGER ||
        sqlite3_column_type(row, first + 2) != SQLITE_INTEGER) {
        errno = EINVAL;
        return false;
    }
    const char *hex = (const char *)sqlite3_column_text(row, first);
    if (!hex || !*hex) {
        errno = EINVAL;
        return false;
    }
    int saved = errno;
    size_t digits = strlen(hex);
    if (digits > SIZE_MAX - 15 || (digits + 15) / 16 > SIZE_MAX / sizeof(uint64_t)) {
        errno = EOVERFLOW;
        return false;
    }
    size_t count = (digits + 15) / 16;
    uint64_t *words = calloc(count, sizeof(*words));
    if (!words)
        return false;
    for (size_t i = 0; i < digits; ++i) {
        unsigned char c = (unsigned char)hex[digits - 1 - i];
        unsigned nibble = c >= '0' && c <= '9' ? (unsigned)(c - '0') :
                          c >= 'a' && c <= 'f' ? (unsigned)(c - 'a') + 10 :
                          c >= 'A' && c <= 'F' ? (unsigned)(c - 'A') + 10 : 16;
        if (nibble == 16) {
            free(words);
            errno = EINVAL;
            return false;
        }
        words[i / 16] |= (uint64_t)nibble << ((i % 16) * 4);
    }
    test_root_dyadic_t parsed = {words, count, sqlite3_column_int64(row, first + 1),
                                sqlite3_column_int(row, first + 2) != 0};
    free(*storage);
    *storage = words;
    *value = parsed;
    errno = saved;
    return true;
}

static size_t significant_bits(const uint64_t *words, size_t count)
{
    count = significant_words(words, count);
    return count ? (count - 1) * 64 + 64 - (unsigned)__builtin_clzll(words[count - 1]) : 0;
}

static bool add_power(uint64_t *words, size_t count, size_t bit)
{
    size_t index = bit / 64;
    uint64_t carry = UINT64_C(1) << (bit % 64);
    while (carry && index < count) {
        uint64_t before = words[index];
        words[index] += carry;
        carry = words[index] < before;
        ++index;
    }
    return !carry;
}

static bool subtract_power(uint64_t *words, size_t count, size_t bit)
{
    size_t index = bit / 64;
    uint64_t borrow = UINT64_C(1) << (bit % 64);
    while (borrow && index < count) {
        uint64_t before = words[index];
        words[index] -= borrow;
        borrow = before < borrow;
        ++index;
    }
    return !borrow;
}

/* Derive the complete exact source and expected answer without using a numerical backend. */
bool test_root_capture_load(sqlite3_stmt *row, test_root_capture_fixture_t *fixture)
{
    if (!row || !fixture) {
        errno = EINVAL;
        return false;
    }
    *fixture = (test_root_capture_fixture_t){0};
    sqlite3_int64 bits = sqlite3_column_int64(row, 1);
    int kind = sqlite3_column_int(row, 2), position = sqlite3_column_int(row, 3);
    int extra = sqlite3_column_int(row, 4), delta = sqlite3_column_int(row, 5);
    if (bits < 1 || bits > 65536 || kind < 0 || kind > 1 || position < 0 || position > 1 ||
        extra < 8 || extra > 129 || delta < -1 || delta > 1) {
        errno = EINVAL;
        return false;
    }
    size_t precision = (size_t)bits;
    bool square = position != 0;
    size_t source_capacity = (2 * (precision + 1) + (size_t)extra + 63) / 64 + 1;
    size_t answer_capacity = (precision + 64) / 64;
    uint64_t *source = calloc(source_capacity, sizeof(*source));
    uint64_t *answer = calloc(answer_capacity, sizeof(*answer));
    if (!source || !answer) {
        free(source);
        free(answer);
        errno = ENOMEM;
        return false;
    }
    bool ok;
    if (kind) {
        size_t power = precision + !square;
        ok = add_power(source, source_capacity, 2 * power + (size_t)extra) &&
             subtract_power(source, source_capacity, power + 1 + (size_t)extra) &&
             add_power(source, source_capacity, (size_t)extra);
        for (size_t i = 0; i < precision / 64; ++i)
            answer[i] = UINT64_MAX;
        if (precision % 64)
            answer[precision / 64] = (UINT64_C(1) << (precision % 64)) - 1;
    } else if (square) {
        ok = add_power(source, source_capacity, 2 * (precision - 1) + (size_t)extra);
        ok = add_power(answer, answer_capacity, precision - 1) && ok;
    } else {
        ok = add_power(source, source_capacity, 2 * precision + (size_t)extra) &&
             add_power(source, source_capacity, precision + 1 + (size_t)extra) &&
             add_power(source, source_capacity, (size_t)extra);
        ok = add_power(answer, answer_capacity, precision - 1) && ok;
    }
    if (delta < 0)
        ok = subtract_power(source, source_capacity, 0) && ok;
    else if (delta > 0)
        ok = add_power(source, source_capacity, 0) && ok;
    if (!square && (delta > 0 || (!delta && (answer[0] & 1))))
        ok = add_power(answer, answer_capacity, 0) && ok;
    if (!ok) {
        free(source);
        free(answer);
        errno = EINVAL;
        return false;
    }
    fixture->identity = (unsigned)sqlite3_column_int(row, 0);
    fixture->precision = precision;
    fixture->source_words = source;
    fixture->source_count = significant_words(source, source_capacity);
    fixture->source_bits = significant_bits(source, fixture->source_count);
    fixture->source_scale = 2 * (int64_t)sqlite3_column_int(row, 6) - extra - (square ? 0 : 2);
    fixture->expected_words = answer;
    fixture->expected_count = significant_words(answer, answer_capacity);
    fixture->expected_scale = sqlite3_column_int(row, 6);
    return true;
}

/* Clear owning fixture storage without changing numerical policies. */
void test_root_capture_clear(test_root_capture_fixture_t *fixture)
{
    if (!fixture)
        return;
    free(fixture->source_words);
    free(fixture->expected_words);
    *fixture = (test_root_capture_fixture_t){0};
}

static uint64_t shifted_word(const uint64_t *words, size_t count, size_t offset)
{
    size_t index = offset / 64;
    unsigned shift = (unsigned)(offset % 64);
    uint64_t result = index < count ? words[index] >> shift : 0;
    if (shift && index + 1 < count)
        result |= words[index + 1] << (64 - shift);
    return result;
}

static size_t trailing_bits(const uint64_t *words, size_t count)
{
    size_t index = 0;
    while (index < count && !words[index])
        ++index;
    return index < count ? index * 64 + (unsigned)__builtin_ctzll(words[index]) : 0;
}

/* Compare canonical bit strings and absolute binary scales without numerical conversion. */
bool test_root_dyadic_equal(test_root_dyadic_t left, test_root_dyadic_t right)
{
    if ((left.count && !left.words) || (right.count && !right.words) || left.negative != right.negative)
        return false;
    size_t a_bits = significant_bits(left.words, left.count), b_bits = significant_bits(right.words, right.count);
    if (!a_bits || !b_bits)
        return a_bits == b_bits;
    size_t a_low = trailing_bits(left.words, left.count), b_low = trailing_bits(right.words, right.count);
    if ((__int128)left.scale + a_low != (__int128)right.scale + b_low || a_bits - a_low != b_bits - b_low)
        return false;
    size_t count = (a_bits - a_low + 63) / 64;
    for (size_t i = 0; i < count; ++i)
        if (shifted_word(left.words, left.count, a_low + 64 * i) !=
            shifted_word(right.words, right.count, b_low + 64 * i))
            return false;
    return true;
}
