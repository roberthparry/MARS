/**
 * @file test_numz_div.c
 * @brief Differential signed division tests, including transactional failure and input aliasing.
 *
 * GMP supplies independent truncating-division expectations. Structured quotient/remainder
 * constructions exercise normalisation, exact division and maximum quotient words; random
 * multiword pairs cover unequal sizes and every valid destination/input alias combination.
 * Owning truncation, floor and ceiling division repeat the same signed alias matrix against
 * independent reference results, including owners that compact to primitive storage.
 * Raw quotient spans and by-value remainders are checked at both word alignments,
 * with independent expectations, unchanged inputs and span sentinels.
 * Constructed large quotients straddle recursive word boundaries and all-ones carry chains,
 * with exact and nearly-full remainders against independently formed normalised divisors.
 */
#include <stdio.h>
#include <gmp.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"
#define MARS_NUMZ_WORDS_INTERNAL_ACCESS
#include "numz_words.h"
#include "test_numz_support.h"

static size_t checks;
static uint64_t state = 0x61cbac83671f2de9;

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Division failure after %zu checks: %s\n", checks, message);
        exit(1);
    }
}

static uint64_t random_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static void set_reference(number_t *out, const mpz_t value)
{
    uint64_t words[1024];
    size_t count = 0;
    require(mpz_sizeinbase(value, 2) <= 65536, "fixture fits export storage");
    mpz_export(words, &count, -1, sizeof(*words), 0, 0, value);
    require(num_set_words(out, words, count, mpz_cmp_d(value, 0.0) < 0), "import reference");
}

static void equal(const number_t *actual, const mpz_t expected)
{
    int order = mpz_cmp_d(expected, 0.0);
    int sign = (order > 0) - (order < 0);
    require(num_sign_of(actual) == sign, "division sign");
    size_t count = sign ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
    require(num_word_count(actual) == count, "division result size");
    for (size_t i = 0; i < count; ++i)
        require(num_word(actual, i) == mpz_getlimbn(expected, (mp_size_t)i), "division result word");
}

static void check_pair(const mpz_t a, const mpz_t b)
{
    number_t left_value = test_numz_new(), right_value = test_numz_new();
    number_t *left = &left_value, *right = &right_value;
    require(num_is_valid(left_value) && num_is_valid(right_value), "construct live numerical handles");
    number_t quotient_value = test_numz_new(), remainder_value = test_numz_new();
    number_t *quotient = &quotient_value, *remainder = &remainder_value;
    require(num_is_valid(quotient_value) && num_is_valid(remainder_value), "construct live numerical handles");
    require(left && right && quotient && remainder, "fixture allocation");
    mpz_t q, r;
    mpz_inits(q, r, NULL);
    mpz_tdiv_qr(q, r, a, b);
    number_t *quotients[] = {quotient, left, right};
    number_t *remainders[] = {remainder, left, right};
    for (size_t qi = 0; qi < 3; ++qi) {
        for (size_t ri = 0; ri < 3; ++ri) {
            if (quotients[qi] == remainders[ri])
                continue;
            set_reference(left, a);
            set_reference(right, b);
            require(num_divmod_into(left, right, quotients[qi], remainders[ri]), "division succeeds");
            equal(quotients[qi], q);
            equal(remainders[ri], r);
            if (quotients[qi] != left && remainders[ri] != left)
                equal(left, a);
            if (quotients[qi] != right && remainders[ri] != right)
                equal(right, b);
        }
    }
    static void (*const references[])(mpz_ptr, mpz_ptr, mpz_srcptr, mpz_srcptr) = {
        mpz_tdiv_qr, mpz_fdiv_qr, mpz_cdiv_qr
    };
    for (unsigned mode = NUMBER_TRUNCATE; mode <= NUMBER_CEILING; ++mode) {
        references[mode](q, r, a, b);
        set_reference(left, a);
        set_reference(right, b);
        number_t fresh_q = {0}, fresh_r = {0};
        require(!num_divmod_round(*left, *right, (number_round_t)mode, &fresh_q, &fresh_r),
                "owning rounded division constructs fresh independent destinations");
        equal(&fresh_q, q);
        equal(&fresh_r, r);
        equal(left, a);
        equal(right, b);
        num_destroy(&fresh_q);
        num_destroy(&fresh_r);
        for (size_t qi = 0; qi < 3; ++qi) {
            for (size_t ri = 0; ri < 3; ++ri) {
                if (quotients[qi] == remainders[ri]) continue;
                set_reference(left, a);
                set_reference(right, b);
                int status = mode == NUMBER_TRUNCATE ?
                    num_divmod(*left, *right, quotients[qi], remainders[ri]) :
                    num_divmod_round(*left, *right, (number_round_t)mode, quotients[qi], remainders[ri]);
                require(status == 0, "owning rounded division succeeds with input aliases");
                equal(quotients[qi], q);
                equal(remainders[ri], r);
                if (quotients[qi] != left && remainders[ri] != left) equal(left, a);
                if (quotients[qi] != right && remainders[ri] != right) equal(right, b);
            }
        }
    }
    set_reference(left, a);
    set_reference(right, b);
    require(!num_divmod_into(left, right, left, left), "reject identical destinations");
    equal(left, a);
    require(num_set_words(right, NULL, 0, false), "construct zero divisor");
    set_reference(quotient, a);
    set_reference(remainder, b);
    require(!num_divmod_into(left, right, quotient, remainder), "reject zero divisor");
    equal(quotient, a);
    equal(remainder, b);
    mpz_clears(q, r, NULL);
    num_destroy(left);
    num_destroy(right);
    num_destroy(quotient);
    num_destroy(remainder);
}

/* Independent quotient/remainder expectations also check exact raw aliases,
 * both normalisation extremes and every possible power-of-two divisor. */
static void check_word_kernel(size_t count, uint64_t divisor, size_t pattern)
{
    uint64_t *input = malloc((count + 2) * sizeof(*input));
    uint64_t *output = malloc((count + 2) * sizeof(*output));
    require(input && output, "allocate word-division spans");
    uint64_t seed = UINT64_C(0x718c36fa423dd);
    for (size_t i = 0; i < count; ++i) {
        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;
        input[i] = seed;
    }
    if (count) {
        input[count - 1] = pattern == 1 ? 1 : input[count - 1] | (UINT64_C(1) << 63);
        if (pattern == 2) {
            input[count - 1] = divisor > 1 ? divisor - 1 : 1;
            if (count > 1)
                input[count - 2] = UINT64_MAX;
        } else if (pattern == 3) {
            for (size_t i = 0; i < count; ++i)
                input[i] = UINT64_MAX;
        }
    }
    mpz_t a, q, r;
    mpz_inits(a, q, r, NULL);
    mpz_import(a, count, -1, sizeof(*input), 0, 0, input);
    mpz_tdiv_qr_ui(q, r, a, divisor);
    size_t expected = mpz_sgn(q) ? (mpz_sizeinbase(q, 2) + 63) / 64 : 0;
    const uint64_t sentinel = UINT64_C(0x3976b531ca08fe24);
    for (size_t alias = 0; alias < 2; ++alias) {
        for (size_t i = 0; i < count + 2; ++i)
            output[i] = sentinel;
        if (alias)
            memcpy(output + 1, input, count * sizeof(*input));
        numz_word_division_t result = numz_words_div_word(count ? output + 1 : NULL,
                                                          count ? (alias ? output + 1 : input) : NULL,
                                                          count, divisor);
        require(result.quotient_count == expected, "word division quotient length");
        require(result.remainder == mpz_get_ui(r), "word division remainder");
        for (size_t i = 0; i < count; ++i)
            require(output[i + 1] == mpz_getlimbn(q, (mp_size_t)i), "word division quotient digit");
        require(output[0] == sentinel && output[count + 1] == sentinel, "word division span boundaries");
    }
    /* Independently exercise the wider reciprocal on every retained fixture,
     * even when the selected backend's crossover does not use it. */
    for (size_t consumed = 0; consumed < 3; ++consumed) {
        for (size_t alias = 0; alias < 2; ++alias) {
            for (size_t i = 0; i < count + 2; ++i)
                output[i] = sentinel;
            if (alias)
                memcpy(output + 1, input, count * sizeof(*input));
            size_t remaining = count;
            uint64_t prefix = 0;
            if (consumed && count && (input[count - 1] < divisor || divisor >= (UINT64_C(1) << 63))) {
                --remaining;
                output[count] = input[count - 1] / divisor;
                prefix = input[count - 1] % divisor;
            }
            if (consumed == 2 && (remaining & 1)) {
                --remaining;
                __uint128_t pair = ((__uint128_t)prefix << 64) | input[remaining];
                output[remaining + 1] = (uint64_t)(pair / divisor);
                prefix = (uint64_t)(pair % divisor);
            }
            numz_word_division_t result = numz_divide_word_pairs(count ? output + 1 : NULL,
                                                                  count ? (alias ? output + 1 : input) : NULL,
                                                                  count, divisor, remaining, prefix);
            require(result.quotient_count == expected && result.remainder == mpz_get_ui(r),
                    "wide reciprocal scalar results agree with GMP");
            for (size_t i = 0; i < count; ++i) {
                require(output[i + 1] == mpz_getlimbn(q, (mp_size_t)i), "wide reciprocal quotient digit");
                require(input[i] == mpz_getlimbn(a, (mp_size_t)i), "wide reciprocal preserves disjoint input");
            }
            require(output[0] == sentinel && output[count + 1] == sentinel, "wide reciprocal span boundaries");
        }
    }
    if (count) {
        for (size_t position = 0; position < 2; ++position) {
            /* The raw kernel now returns the remainder by value. Preserve
             * its original fixtures at both word-alignment offsets, checking
             * source immutability; owning tests retain all remainder aliases. */
            for (size_t i = 0; i < count + 2; ++i)
                input[i] = sentinel;
            for (size_t i = 0; i < count; ++i)
                input[position + i] = mpz_getlimbn(a, (mp_size_t)i);
            numz_word_division_t result = numz_words_div_word(output + 1, input + position, count, divisor);
            require(result.quotient_count == expected && result.remainder == mpz_get_ui(r),
                    "returned remainder and quotient agree with GMP at both alignments");
            for (size_t i = 0; i < count; ++i) {
                require(output[i + 1] == mpz_getlimbn(q, (mp_size_t)i), "quotient agrees at both input alignments");
                require(input[position + i] == mpz_getlimbn(a, (mp_size_t)i), "all disjoint input words remain unchanged");
            }
            require(output[0] == sentinel && output[count + 1] == sentinel && input[position + count] == sentinel,
                    "input and output span boundaries remain intact");
        }
    }
    mpz_clears(a, q, r, NULL);
    free(input);
    free(output);
}

/* Exact multiples force the reciprocal's lower estimate to be corrected;
 * a zero low quotient digit forces that correction to carry into the high one. */
static void check_wide_carry(uint64_t divisor, uint64_t q_high, uint64_t q_low, uint64_t rest)
{
    mpz_t a, q;
    mpz_inits(a, q, NULL);
    mpz_set_ui(q, q_high);
    mpz_mul_2exp(q, q, 64);
    mpz_add_ui(q, q, q_low);
    mpz_mul_ui(a, q, divisor);
    mpz_add_ui(a, a, rest);
    uint64_t input[4], output[6];
    size_t count;
    mpz_export(input, &count, -1, sizeof(*input), 0, 0, a);
    require(count <= 3, "wide correction fixture fits three words");
    const uint64_t sentinel = UINT64_C(0xabec491ff725ca62);
    for (size_t alias = 0; alias < 2; ++alias) {
        for (size_t i = 0; i < 6; ++i)
            output[i] = sentinel;
        if (alias)
            memcpy(output + 1, input, count * sizeof(*input));
        numz_word_division_t result = numz_divide_word_pairs(output + 1, alias ? output + 1 : input,
                                                              count, divisor, count, 0);
        require(result.quotient_count == 2 && result.remainder == rest, "wide correction scalar results");
        for (size_t i = 0; i < count; ++i)
            require(output[i + 1] == mpz_getlimbn(q, (mp_size_t)i), "wide correction quotient carry");
        require(output[0] == sentinel && output[count + 1] == sentinel, "wide correction span boundaries");
    }
    mpz_clears(a, q, NULL);
}

static void check_nulls(void)
{
    number_t a_value = test_numz_new(), b_value = test_numz_new(), q_value = test_numz_new(), r_value = test_numz_new();
    number_t *a = &a_value, *b = &b_value, *q = &q_value, *r = &r_value;
    require(num_is_valid(a_value) && num_is_valid(b_value) && num_is_valid(q_value) && num_is_valid(r_value),
            "construct live numerical handles");
    require(a && b && q && r, "allocate rejected-argument values");
    uint64_t av = 7, bv = 3, qv = 11, rv = 13;
    require(num_set_words(a, &av, 1, false) && num_set_words(b, &bv, 1, false) &&
            num_set_words(q, &qv, 1, false) && num_set_words(r, &rv, 1, false), "set null fixtures");
    require(!num_divmod_into(a, b, NULL, r) && !num_divmod_into(a, b, q, NULL) &&
            !num_divmod_into(NULL, b, q, r) && !num_divmod_into(a, NULL, q, r), "reject each NULL argument");
    require(num_word_count(q) == 1 && num_word(q, 0) == qv && num_sign_of(q) == 1 &&
            num_word_count(r) == 1 && num_word(r, 0) == rv && num_sign_of(r) == 1,
            "NULL rejections preserve both results");
    require(num_divmod_into(a, a, q, r), "identical positive input object");
    require(num_word(q, 0) == 1 && num_sign_of(q) == 1 && num_word_count(r) == 0,
            "identical inputs produce one and zero");
    require(num_set_words(a, &av, 1, true) && num_divmod_into(a, a, a, r),
            "identical negative input object aliases quotient");
    require(num_word(a, 0) == 1 && num_sign_of(a) == 1 && num_word_count(r) == 0,
            "negative identical inputs produce positive one");
    require(num_set_words(a, &av, 1, true) && num_divmod_into(a, a, q, a),
            "identical negative input object aliases remainder");
    require(num_word(q, 0) == 1 && num_sign_of(q) == 1 && num_word_count(a) == 0,
            "identical aliased remainder is zero");
    num_destroy(a);
    num_destroy(b);
    num_destroy(q);
    num_destroy(r);
}

/* A separate seed preserves the existing signed and word-division fixture sequence. */
static uint64_t digit_random(uint64_t *seed)
{
    *seed ^= *seed << 13;
    *seed ^= *seed >> 7;
    *seed ^= *seed << 17;
    return *seed;
}

static void check_digit(uint64_t high, uint64_t low, uint64_t divisor,
                         mpz_t numerator, mpz_t denominator, mpz_t quotient, mpz_t remainder)
{
    require(divisor && high < divisor, "bounded estimate preconditions");
    uint64_t words[] = {low, high};
    mpz_import(numerator, 2, -1, sizeof(*words), 0, 0, words);
    mpz_import(denominator, 1, -1, sizeof(divisor), 0, 0, &divisor);
    mpz_tdiv_qr(quotient, remainder, numerator, denominator);
    numz_digit_division_t actual = numz_divide_digit(high, low, divisor);
    require(actual.quotient == mpz_getlimbn(quotient, 0), "bounded estimate quotient agrees with GMP");
    require(actual.remainder == mpz_getlimbn(remainder, 0), "bounded estimate remainder agrees with GMP");
    require(actual.remainder < divisor, "bounded estimate remainder is reduced");
}

static void check_digit_kernel(void)
{
    mpz_t numerator, denominator, quotient, remainder;
    mpz_inits(numerator, denominator, quotient, remainder, NULL);
    const uint64_t lows[] = {0, 1, UINT64_C(0x8000000000000000), UINT64_MAX};
    for (unsigned bit = 0; bit < 64; ++bit) {
        uint64_t power = UINT64_C(1) << bit;
        uint64_t divisors[] = {power, power > 1 ? power - 1 : UINT64_MAX, power + 1};
        for (size_t i = 0; i < 3; ++i) {
            uint64_t divisor = divisors[i];
            uint64_t highs[] = {0, divisor / 2, divisor - 1};
            for (size_t h = 0; h < 3; ++h)
                for (size_t l = 0; l < sizeof(lows) / sizeof(*lows); ++l)
                    check_digit(highs[h], lows[l], divisor, numerator, denominator, quotient, remainder);
        }
    }
    uint64_t seed = UINT64_C(0x529e301eabfc7149);
    for (size_t trial = 0; trial < 65536; ++trial) {
        uint64_t divisor = digit_random(&seed) | 1;
        uint64_t high = digit_random(&seed) % divisor;
        uint64_t low = digit_random(&seed);
        check_digit(high, low, divisor, numerator, denominator, quotient, remainder);
    }
    mpz_clears(numerator, denominator, quotient, remainder, NULL);
}

/* Raw streaming spans cover every normalisation shift independently of owner dispatch. */
static void check_pair_span_kernel(void)
{
    uint64_t seed = UINT64_C(0x9d352a61f7c84b03), sentinel = UINT64_C(0xab63ef94c278501d);
    mpz_t a, b, expected_q, expected_r, actual;
    mpz_inits(a, b, expected_q, expected_r, actual, NULL);
    for (size_t count = 2; count <= 8; ++count) {
        for (unsigned shift = 0; shift < 64; ++shift) {
            for (unsigned pattern = 0; pattern < 7; ++pattern) {
                uint64_t original[8], input[10], quotient[10], remainder[4];
                uint64_t divisor[2] = {pattern == 1 ? 0 : pattern == 2 || pattern >= 4 ? UINT64_MAX : digit_random(&seed),
                    (pattern >= 4 ? UINT64_MAX : digit_random(&seed) | (UINT64_C(1) << 63)) >> shift};
                unsigned __int128 denominator = (unsigned __int128)divisor[1] << 64 | divisor[0];
                for (size_t i = 0; i < count; ++i)
                    original[i] = pattern == 1 || pattern >= 5 ? UINT64_MAX : pattern == 2 ? 0 : digit_random(&seed);
                original[count - 1] |= 1;
                if (pattern == 6)
                    original[count - 1] = UINT64_MAX - 1;
                mpz_import(a, count, -1, sizeof(*original), 0, 0, original);
                mpz_import(b, 2, -1, sizeof(*divisor), 0, 0, divisor);
                mpz_tdiv_qr(expected_q, expected_r, a, b);
                for (unsigned alias = 0; alias < 3; ++alias) {
                    memcpy(input + 1, original, count * sizeof(*input));
                    input[0] = input[count + 1] = quotient[0] = quotient[count] =
                        remainder[0] = remainder[3] = sentinel;
                    uint64_t *q = alias == 1 ? input + 1 : quotient + 1;
                    uint64_t *r = alias == 2 ? input + 1 : remainder + 1;
                    size_t used = numz_divide_pair_words(q, r, input + 1, count, denominator);
                    require(used <= count - 1 && (!used || q[used - 1]), "streamed quotient length");
                    mpz_import(actual, used, -1, sizeof(*q), 0, 0, q);
                    require(mpz_cmp(actual, expected_q) == 0, "streamed pair quotient agrees with reference");
                    mpz_import(actual, 2, -1, sizeof(*r), 0, 0, r);
                    require(mpz_cmp(actual, expected_r) == 0, "streamed pair remainder agrees with reference");
                    require(input[0] == sentinel && input[count + 1] == sentinel &&
                            quotient[0] == sentinel && quotient[count] == sentinel &&
                            remainder[0] == sentinel && remainder[3] == sentinel, "streamed pair boundaries");
                    if (!alias)
                        require(!memcmp(input + 1, original, count * sizeof(*input)), "streamed input unchanged");
                }
            }
        }
    }
    /* Append near-radix pair shapes without changing the historical random sequence above. */
    static const size_t counts[] = {2, 3, 8, 17, 32};
    static const uint64_t offsets[] = {1, 2, 3, 17, UINT64_C(1) << 32, UINT64_MAX};
    for (size_t length = 0; length < sizeof counts / sizeof *counts; ++length) {
        size_t count = counts[length];
        for (unsigned shift = 0; shift < 64; ++shift) {
            for (size_t offset = 0; offset < sizeof offsets / sizeof *offsets; ++offset) {
                unsigned __int128 denominator = (~(unsigned __int128)0 - offsets[offset] + 1) >> shift;
                uint64_t divisor[] = {(uint64_t)denominator, (uint64_t)(denominator >> 64)};
                uint64_t input[34], original[32], quotient[34], remainder[4];
                for (size_t i = 0; i < count; ++i)
                    original[i] = offset & 1 ? UINT64_MAX : digit_random(&seed);
                original[count - 1] |= 1;
                mpz_import(a, count, -1, sizeof *original, 0, 0, original);
                mpz_import(b, 2, -1, sizeof *divisor, 0, 0, divisor);
                mpz_tdiv_qr(expected_q, expected_r, a, b);
                for (unsigned alias = 0; alias < 3; ++alias) {
                    memcpy(input + 1, original, count * sizeof *input);
                    input[0] = input[count + 1] = quotient[0] = quotient[count] =
                        remainder[0] = remainder[3] = sentinel;
                    uint64_t *q = alias == 1 ? input + 1 : quotient + 1;
                    uint64_t *r = alias == 2 ? input + 1 : remainder + 1;
                    size_t used = numz_divide_pair_words(q, r, input + 1, count, denominator);
                    mpz_import(actual, used, -1, sizeof *q, 0, 0, q);
                    require(mpz_cmp(actual, expected_q) == 0, "near-radix pair quotient agrees with reference");
                    mpz_import(actual, 2, -1, sizeof *r, 0, 0, r);
                    require(mpz_cmp(actual, expected_r) == 0, "near-radix pair remainder agrees with reference");
                    require(input[0] == sentinel && input[count + 1] == sentinel &&
                            quotient[0] == sentinel && quotient[count] == sentinel &&
                            remainder[0] == sentinel && remainder[3] == sentinel, "near-radix pair boundaries");
                    if (!alias) require(!memcmp(input + 1, original, count * sizeof *input), "near-radix source unchanged");
                }
            }
        }
    }
    mpz_clears(a, b, expected_q, expected_r, actual, NULL);
}

/* Every reciprocal and half-word carry is checked independently, with exact aliasing and canaries. */
static void check_small_span_kernel(void)
{
    const size_t lengths[] = {0, 1, 2, 3, 4, 5, 8, 17, 64, 65};
    const uint64_t sentinel = UINT64_C(0xab63ef94c278501d);
    uint64_t seed = UINT64_C(0x5419ed7bce2136a5);
    mpz_t input, quotient, actual;
    mpz_inits(input, quotient, actual, NULL);
    for (uint64_t divisor = 2; divisor <= 65535; ++divisor) {
        for (size_t n = 0; n < sizeof(lengths) / sizeof(*lengths); ++n) {
            size_t count = lengths[n];
            if (divisor > 256 && count != 3)
                continue;
            for (unsigned pattern = 0; pattern < 8; ++pattern) {
                uint64_t source[65], output[67], alias[67];
                for (size_t i = 0; i < count; ++i)
                    source[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX : pattern == 2 ?
                        UINT64_C(0xffffffff) : pattern == 3 ? UINT64_C(0xffffffff00000000) :
                        pattern == 4 ? divisor - 1 : pattern == 5 ? divisor : digit_random(&seed);
                if (count && pattern >= 6)
                    source[count - 1] = pattern == 6 ? divisor - 1 : divisor;
                mpz_import(input, count, -1, sizeof(*source), 0, 0, source);
                uint64_t remainder = mpz_tdiv_q_ui(quotient, input, divisor);
                for (unsigned route = 0; route < 2; ++route) {
                    memcpy(alias + 1, source, count * sizeof(*source));
                    output[0] = output[count + 1] = alias[0] = alias[count + 1] = sentinel;
                    uint64_t direct = route ? num_integer_divide_word_span(output + 1, source, count, divisor) :
                                              numz_divide_small_span(output + 1, source, count, divisor);
                    uint64_t inplace = route ? num_integer_divide_word_span(alias + 1, alias + 1, count, divisor) :
                                               numz_divide_small_span(alias + 1, alias + 1, count, divisor);
                    require(direct == remainder && inplace == remainder, "small-divisor exact remainders");
                    require(output[0] == sentinel && output[count + 1] == sentinel &&
                            alias[0] == sentinel && alias[count + 1] == sentinel, "small-divisor span boundaries");
                    require(!memcmp(output + 1, alias + 1, count * sizeof(*source)), "small-divisor exact alias");
                    mpz_import(actual, count, -1, sizeof(*source), 0, 0, output + 1);
                    require(mpz_cmp(actual, quotient) == 0, "small-divisor quotient agrees with reference");
                }
            }
        }
    }
    mpz_clears(input, quotient, actual, NULL);
}

static void check_normalised_case(const uint64_t *input, size_t count, const uint64_t *divisor, size_t divisor_count)
{
    uint64_t dividend[520], quotient[520], saved_divisor[520];
    const uint64_t sentinel = UINT64_C(0xae519c1a9b732eef);
    size_t quotient_count = count - divisor_count + 1;
    require(count >= divisor_count && count <= 512 && divisor_count >= 2, "normalised fixture sizes");
    dividend[0] = dividend[count + 2] = quotient[0] = quotient[quotient_count + 1] = sentinel;
    memcpy(dividend + 1, input, (count + 1) * sizeof(*input));
    memcpy(saved_divisor, divisor, divisor_count * sizeof(*divisor));
    mpz_t a, b, expected_q, expected_r, actual;
    mpz_inits(a, b, expected_q, expected_r, actual, NULL);
    mpz_import(a, count + 1, -1, sizeof(*input), 0, 0, input);
    mpz_import(b, divisor_count, -1, sizeof(*divisor), 0, 0, divisor);
    mpz_tdiv_qr(expected_q, expected_r, a, b);
    typedef void (*normalised_kernel_t)(uint64_t *, uint64_t *, size_t, const uint64_t *, size_t);
    static const normalised_kernel_t exact_kernels[] = {
        numz_divide_normalised,
#if defined(MARS_NUMZ_SHORT_DIVIDE_NATIVE)
        numz_divide_normalised_x86_64, numz_divide_normalised_bmi2, numz_divide_normalised_adx,
#endif
    };
    size_t exact_count = sizeof(exact_kernels) / sizeof(*exact_kernels);
#if defined(MARS_NUMZ_SHORT_DIVIDE_NATIVE)
    if (!__builtin_cpu_supports("bmi2")) exact_count -= 2;
    else if (!__builtin_cpu_supports("adx")) --exact_count;
#endif
    for (size_t k = 0; k < exact_count; ++k) {
        memcpy(dividend + 1, input, (count + 1) * sizeof(*input));
        exact_kernels[k](quotient + 1, dividend + 1, count, divisor, divisor_count);
        mpz_import(actual, quotient_count, -1, sizeof(*quotient), 0, 0, quotient + 1);
        require(mpz_cmp(actual, expected_q) == 0, "normalised quotient agrees with GMP");
        mpz_import(actual, divisor_count, -1, sizeof(*dividend), 0, 0, dividend + 1);
        require(mpz_cmp(actual, expected_r) == 0, "normalised remainder agrees with GMP");
        require(dividend[0] == sentinel && dividend[count + 2] == sentinel &&
                quotient[0] == sentinel && quotient[quotient_count + 1] == sentinel, "normalised span sentinels");
        require(!memcmp(divisor, saved_divisor, divisor_count * sizeof(*divisor)),
                "normalised divisor remains unchanged");
        for (size_t i = divisor_count + 1; i <= count + 1; ++i)
            require(dividend[i] == 0, "consumed high dividend words are cleared");
    }
    if (divisor_count >= 3 && divisor_count <= 16 && !input[count]) {
        memcpy(dividend + 1, input, (count + 1) * sizeof(*input));
        size_t used = num_integer_divide_normalised_words(quotient + 1, dividend + 1, count,
                                                           divisor, divisor_count);
        mpz_import(actual, used, -1, sizeof(*quotient), 0, 0, quotient + 1);
        require(mpz_cmp(actual, expected_q) == 0, "prepared finite quotient agrees with independent reference");
        require(used == (mpz_sgn(expected_q) ? (mpz_sizeinbase(expected_q, 2) + 63) / 64 : 0),
                "prepared quotient length is canonical");
        mpz_import(actual, divisor_count, -1, sizeof(*dividend), 0, 0, dividend + 1);
        require(mpz_cmp(actual, expected_r) == 0, "prepared finite remainder agrees with independent reference");
        require(dividend[0] == sentinel && dividend[count + 2] == sentinel &&
                quotient[0] == sentinel && quotient[quotient_count + 1] == sentinel,
                "prepared quotient and dividend span guards");
        require(!memcmp(divisor, saved_divisor, divisor_count * sizeof(*divisor)),
                "prepared divisor remains unchanged");
    }
    if (divisor_count >= 3 && divisor_count <= 128 && !input[count]) {
        typedef size_t (*bounded_kernel_t)(uint64_t *, uint64_t *, size_t, const uint64_t *, size_t);
        static const bounded_kernel_t kernels[] = {
            num_integer_divide_bounded_words,
            numz_divide_bounded_recursive,
#if defined(MARS_NUMZ_SHORT_DIVIDE_NATIVE)
            numz_divide_bounded_x86_64, numz_divide_bounded_bmi2,
#endif
        };
        size_t kernel_count = sizeof(kernels) / sizeof(*kernels);
#if defined(MARS_NUMZ_SHORT_DIVIDE_NATIVE)
        if (!__builtin_cpu_supports("bmi2"))
            --kernel_count;
#endif
        for (size_t k = 0; k < kernel_count; ++k) {
            if (k == 1 && divisor_count < 48)
                continue;
            memcpy(dividend + 1, input, (count + 1) * sizeof(*input));
            for (size_t j = 1; j <= quotient_count + 1; ++j)
                quotient[j] = UINT64_MAX;
            quotient[quotient_count + 2] = sentinel;
            size_t used = kernels[k](quotient + 1, dividend + 1, count, divisor, divisor_count);
            mpz_import(actual, used, -1, sizeof(*quotient), 0, 0, quotient + 1);
            mpz_sub(actual, actual, expected_q);
            if (mpz_sgn(actual) < 0)
                gmp_fprintf(stderr, "Bounded division count=%zu divisor=%zu kernel=%zu used=%zu surplus=%Zx\n"
                            "Expected=%Zx\nDividend=%Zx\nDivisor=%Zx\n",
                            count, divisor_count, k, used, actual, expected_q, a, b);
            require(mpz_sgn(actual) >= 0, "short quotient remains an upper bound");
            mpz_set_ui(expected_r, 2 * (quotient_count + 1) + 4);
            require(mpz_cmp(actual, expected_r) <= 0, "short quotient surplus satisfies its complete bound");
            require(dividend[0] == sentinel && dividend[count + 2] == sentinel &&
                    quotient[0] == sentinel && quotient[quotient_count + 2] == sentinel, "short quotient span guards");
            require(!memcmp(divisor, saved_divisor, divisor_count * sizeof(*divisor)), "short divisor remains unchanged");
        }
    }
    mpz_clears(a, b, expected_q, expected_r, actual, NULL);
}

static void check_normalised_kernel(void)
{
    const uint64_t half = UINT64_C(1) << 63;
    uint64_t subtract_back_divisor[] = {1, 0, half};
    uint64_t subtract_back_input[] = {0, 0, 0, half, 0};
    check_normalised_case(subtract_back_input, 4, subtract_back_divisor, 3);
    uint64_t two_corrections_divisor[] = {UINT64_MAX, half};
    uint64_t two_corrections_input[] = {0, half, half - 1, 0};
    check_normalised_case(two_corrections_input, 3, two_corrections_divisor, 2);
    uint64_t maximum_input[] = {0, 0, half, 0};
    check_normalised_case(maximum_input, 3, two_corrections_divisor, 2);
    uint64_t dividend[258], divisor[129], seed = UINT64_C(0xc41e532698fa71e9);
    for (size_t n = 2; n <= 129; ++n) {
        for (size_t pattern = 0; pattern < 6; ++pattern) {
            size_t count = pattern < 2 ? n : pattern < 4 ? n + 1 : 2 * n - 1;
            for (size_t i = 0; i <= count; ++i)
                dividend[i] = digit_random(&seed);
            for (size_t i = 0; i < n; ++i)
                divisor[i] = digit_random(&seed);
            divisor[n - 1] |= half;
            if (pattern == 1)
                for (size_t i = 0; i < n; ++i)
                    divisor[i] = UINT64_MAX;
            if (pattern == 2) {
                memset(divisor, 0, n * sizeof(*divisor));
                divisor[n - 1] = half;
            }
            dividend[count] = pattern & 1 ? divisor[n - 1] - 1 : 0;
            check_normalised_case(dividend, count, divisor, n);
        }
    }
    /* Append long quotients at both reciprocal endpoints without changing the earlier fixture sequence. */
    for (size_t n = 2; n <= 129; ++n) {
        size_t count = 2 * n - 1;
        for (size_t endpoint = 0; endpoint < 2; ++endpoint) {
            for (size_t i = 0; i <= count; ++i)
                dividend[i] = digit_random(&seed);
            for (size_t i = 0; i < n; ++i)
                divisor[i] = digit_random(&seed);
            divisor[n - 1] = endpoint ? UINT64_MAX : half;
            dividend[count] = endpoint ? divisor[n - 1] - 1 : 0;
            check_normalised_case(dividend, count, divisor, n);
        }
    }
    /* Four quotient words select reciprocal estimates. Adjacent high divisors,
     * extreme lower words and near-full incoming remainders guard both corrections. */
    const uint64_t low_divisors[] = {0, 1, half, UINT64_MAX};
    for (unsigned bit = 0; bit < 64; ++bit) {
        uint64_t centre = half | (UINT64_C(1) << bit);
        for (unsigned neighbour = 0; neighbour < 3; ++neighbour) {
            uint64_t top = centre + neighbour - 1;
            if (top < half)
                continue;
            divisor[1] = top;
            for (size_t low = 0; low < sizeof(low_divisors) / sizeof(*low_divisors); ++low) {
                divisor[0] = low_divisors[low];
                const uint64_t highs[] = {0, top / 2, top - 1};
                for (size_t h = 0; h < sizeof(highs) / sizeof(*highs); ++h) {
                    for (unsigned pattern = 0; pattern < 2; ++pattern) {
                        for (size_t i = 0; i < 5; ++i)
                            dividend[i] = pattern ? UINT64_MAX : 0;
                        dividend[5] = highs[h];
                        check_normalised_case(dividend, 5, divisor, 2);
                    }
                }
            }
        }
    }
    /* Exercise the complete controlled dividend limit without changing the established fixture stream. */
    uint64_t long_dividend[513], long_divisor[128], long_seed = UINT64_C(0x141155137affcd29);
    const size_t divisor_lengths[] = {3, 16, 64, 128};
    for (size_t k = 0; k < sizeof(divisor_lengths) / sizeof(*divisor_lengths); ++k) {
        size_t n = divisor_lengths[k];
        for (unsigned pattern = 0; pattern < 6; ++pattern) {
            for (size_t i = 0; i < 512; ++i)
                long_dividend[i] = pattern == 0 ? UINT64_MAX : pattern == 1 ? 0 : digit_random(&long_seed);
            long_dividend[511] |= 1;
            long_dividend[512] = 0;
            for (size_t i = 0; i < n; ++i)
                long_divisor[i] = pattern == 3 ? 0 : pattern == 4 ? UINT64_MAX : digit_random(&long_seed);
            long_divisor[n - 1] |= half;
            if (pattern == 5)
                long_divisor[n - 1] = UINT64_MAX;
            check_normalised_case(long_dividend, 512, long_divisor, n);
        }
    }
}

static void check_recursive_upper_boundaries(void)
{
    uint64_t divisor[128], input[513], seed = UINT64_C(0xf872d610b9493e25);
    const uint64_t half = UINT64_C(1) << 63;
    mpz_t d, q, u, remainder;
    mpz_inits(d, q, u, remainder, NULL);
    for (size_t n = 3; n <= 128; ++n) {
        const size_t quotient_words[] = {24, n / 3, n / 2, n - 1, n, n + 1};
        for (unsigned pattern = 0; pattern < 4; ++pattern) {
            for (size_t i = 0; i < n; ++i)
                divisor[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX : digit_random(&seed);
            divisor[n - 1] = pattern == 1 ? UINT64_MAX : pattern == 3 ? half + 1 : half;
            mpz_import(d, n, -1, sizeof(*divisor), 0, 0, divisor);
            for (size_t shape = 0; shape < sizeof(quotient_words) / sizeof(*quotient_words); ++shape) {
                for (unsigned neighbour = 0; neighbour < 3; ++neighbour) {
                    mpz_set_ui(q, 1);
                    mpz_mul_2exp(q, q, quotient_words[shape] * 64);
                    if (!neighbour)
                        mpz_sub_ui(q, q, 1);
                    else if (neighbour == 2)
                        mpz_add_ui(q, q, 1);
                    for (unsigned endpoint = 0; endpoint < 2; ++endpoint) {
                        if (endpoint)
                            mpz_sub_ui(remainder, d, 1);
                        else
                            mpz_set_ui(remainder, 0);
                        mpz_mul(u, q, d);
                        mpz_add(u, u, remainder);
                        memset(input, 0, sizeof(input));
                        size_t count;
                        mpz_export(input, &count, -1, sizeof(*input), 0, 0, u);
                        require(count <= 512, "constructed recursive quotient remains within scratch limits");
                        check_normalised_case(input, count, divisor, n);
                    }
                }
            }
        }
    }
    mpz_clears(d, q, u, remainder, NULL);
}

static void check_power_two_division(void)
{
    const size_t extra_bits[] = {257, 511, 512, 1023, 1024, 4095, 4096, 32000};
    mpz_t a, b, q;
    mpz_inits(a, b, q, NULL);
    for (size_t trial = 0; trial < 193 + sizeof(extra_bits) / sizeof(*extra_bits); ++trial) {
        size_t bits = trial < 193 ? 64 + trial : extra_bits[trial - 193];
        mpz_ui_pow_ui(b, 2, bits);
        for (size_t pattern = 0; pattern < 5; ++pattern) {
            mpz_abs(b, b);
            if (pattern < 3) {
                mpz_set(a, b);
                if (!pattern)
                    mpz_sub_ui(a, a, 1);
                else if (pattern == 2)
                    mpz_add_ui(a, a, 1);
            } else {
                mpz_ui_pow_ui(q, 2, 129);
                mpz_add_ui(q, q, 3);
                mpz_mul(a, b, q);
                if (pattern == 3) {
                    mpz_add(a, a, b);
                    mpz_sub_ui(a, a, 1);
                }
            }
            for (size_t signs = 0; signs < 4; ++signs) {
                mpz_abs(a, a);
                mpz_abs(b, b);
                if (signs & 1)
                    mpz_neg(a, a);
                if (signs & 2)
                    mpz_neg(b, b);
                check_pair(a, b);
            }
        }
    }
    mpz_clears(a, b, q, NULL);
}

/* Full-span cancellation must reject inexact neighbours as well as recover exact quotients. */
static void check_cancel_kernel(void)
{
    mpz_t divisor, quotient, dividend, expected, rest;
    mpz_inits(divisor, quotient, dividend, expected, rest, NULL);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x10334);
    const uint64_t sentinel = UINT64_C(0xa3185ee521434797);
    /* Retain the original random stream and append the four-word scheduled row. */
    const size_t divisor_counts[] = {2, 5, 8, 11, 14, 17, 20, 23, 4};
    for (size_t width = 0; width < sizeof(divisor_counts) / sizeof(*divisor_counts); ++width) {
        size_t nb = divisor_counts[width];
        for (size_t nq = 1; nq <= 27; nq += 2) {
            for (unsigned pattern = 0; pattern < 4; ++pattern) {
                mpz_urandomb(divisor, random, nb * 64);
                mpz_setbit(divisor, nb * 64 - 1 - pattern % 2);
                mpz_setbit(divisor, 0);
                mpz_urandomb(quotient, random, nq * 64);
                mpz_setbit(quotient, nq * 64 - 1);
                if (pattern == 2) {
                    mpz_set_ui(quotient, 1);
                    mpz_mul_2exp(quotient, quotient, nq * 64);
                    mpz_sub_ui(quotient, quotient, 1);
                }
                mpz_mul(dividend, divisor, quotient);
                for (unsigned neighbour = 0; neighbour < 3; ++neighbour) {
                    mpz_add_ui(dividend, dividend, neighbour != 0);
                    uint64_t a[64], b[32], q[64], before[32];
                    size_t na, nd;
                    mpz_export(a + 1, &na, -1, sizeof(*a), 0, 0, dividend);
                    mpz_export(b + 1, &nd, -1, sizeof(*b), 0, 0, divisor);
                    require(nd == nb && na + 2 < 64, "cancellation fixture bounds");
                    a[0] = a[na + 2] = sentinel;
                    a[na + 1] = 0;
                    b[0] = b[nb + 1] = sentinel;
                    memcpy(before, b, (nb + 2) * sizeof(*b));
                    size_t capacity = na - nb + 1;
                    q[0] = q[capacity + 1] = sentinel;
                    uint64_t inverse = numz_odd_inverse_bytes[(b[1] & 255) / 2];
                    for (unsigned i = 0; i < 3; ++i)
                        inverse *= 2 - b[1] * inverse;
                    size_t used = numz_divide_cancel(q + 1, a + 1, na, b + 1, nb, inverse);
                    mpz_tdiv_qr(expected, rest, dividend, divisor);
                    require((used != 0) == (mpz_sgn(rest) == 0), "cancellation proves exactness");
                    if (used) {
                        mpz_import(rest, used, -1, sizeof(*q), 0, 0, q + 1);
                        require(mpz_cmp(rest, expected) == 0, "cancellation quotient");
                        require(q[used] != 0, "cancellation normalisation");
                    }
                    require(a[0] == sentinel && a[na + 2] == sentinel, "cancellation dividend sentinels");
                    require(q[0] == sentinel && q[capacity + 1] == sentinel, "cancellation quotient sentinels");
                    require(!memcmp(b, before, (nb + 2) * sizeof(*b)), "cancellation retains divisor");
                }
            }
        }
    }
    gmp_randclear(random);
    mpz_clears(divisor, quotient, dividend, expected, rest, NULL);
}

/* Independently invert every odd low span, including non-exact inputs and both native alignments. */
static void check_low_odd_kernel(void)
{
    mpz_t a, b, modulus, inverse, expected, actual;
    mpz_inits(a, b, modulus, inverse, expected, actual, NULL);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x10494);
    const uint64_t sentinel = UINT64_C(0x37a2918bc4d05e6f);
    for (size_t count = 1; count <= 64; ++count) {
        mpz_set_ui(modulus, 1);
        mpz_mul_2exp(modulus, modulus, 64 * count);
        for (unsigned pattern = 0; pattern < 8; ++pattern) {
            mpz_urandomb(a, random, count * 64);
            mpz_urandomb(b, random, count * 64);
            mpz_setbit(b, 0);
            if (pattern == 1)
                mpz_set_ui(a, 0);
            else if (pattern == 2)
                mpz_sub_ui(a, modulus, 1);
            else if (pattern == 3)
                mpz_set_ui(b, 1);
            else if (pattern == 4)
                mpz_sub_ui(b, modulus, 1);
            require(mpz_invert(inverse, b, modulus) != 0, "odd divisor has low-span inverse");
            mpz_mul(expected, a, inverse);
            mpz_mod(expected, expected, modulus);
            for (size_t alignment = 1; alignment <= 2; ++alignment) {
                uint64_t dividend[68] = {0}, divisor[68] = {0}, quotient[68], saved[68];
                size_t used;
                mpz_export(dividend + alignment, &used, -1, sizeof(*dividend), 0, 0, a);
                mpz_export(divisor + alignment, &used, -1, sizeof(*divisor), 0, 0, b);
                for (size_t i = 0; i < 68; ++i)
                    quotient[i] = sentinel;
                dividend[alignment - 1] = dividend[alignment + count] = sentinel;
                memcpy(saved, divisor, sizeof(saved));
                uint64_t inv = numz_odd_inverse_bytes[(divisor[alignment] & 255) / 2];
                for (unsigned i = 0; i < 3; ++i)
                    inv *= 2 - divisor[alignment] * inv;
                numz_divide_low_odd(quotient + alignment, dividend + alignment, count, divisor + alignment, inv);
                mpz_import(actual, count, -1, sizeof(*quotient), 0, 0, quotient + alignment);
                require(mpz_cmp(actual, expected) == 0, "low quotient agrees with modular inverse");
                require(dividend[alignment - 1] == sentinel && dividend[alignment + count] == sentinel,
                        "low quotient numerator boundaries");
                require(quotient[alignment - 1] == sentinel && quotient[alignment + count] == sentinel,
                        "low quotient destination boundaries");
                require(!memcmp(saved, divisor, sizeof(saved)), "low quotient leaves divisor unchanged");
            }
        }
    }
    gmp_randclear(random);
    mpz_clears(a, b, modulus, inverse, expected, actual, NULL);
}

/* Keep this fixture's random stream separate from all established signed division cases. */
static void check_small_prepared_remainders(void)
{
    const uint32_t divisors[] = {2, 3, 5, 65521, 65536, 131071, 131072, (1U << 27) - 1, 1U << 27};
    uint64_t seed = UINT64_C(0x8e0cfb5c5e4d3147);
    const uint64_t sentinel = UINT64_C(0xdcf5ab8354e63271);
    for (size_t trial = 0; trial < 4096; ++trial) {
        seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
        uint32_t divisor = trial < sizeof divisors / sizeof *divisors ? divisors[trial] :
                          2 + (uint32_t)(seed % ((1U << 27) - 1));
        uint32_t powers[18] = {0}, saved_powers[18];
        uint64_t residue = 1;
        powers[0] = powers[17] = (uint32_t)sentinel;
        for (size_t i = 0; i < 16; ++i) {
            powers[i + 1] = (uint32_t)residue;
            residue = (residue << 32) % divisor;
        }
        memcpy(saved_powers, powers, sizeof powers);
        for (size_t count = 0; count <= 8; ++count) {
            for (unsigned pattern = 0; pattern < 3; ++pattern) {
                uint64_t words[10], saved[10];
                for (size_t i = 0; i < 10; ++i) words[i] = sentinel;
                for (size_t i = 0; i < count; ++i) {
                    seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17;
                    words[i + 1] = !pattern ? 0 : pattern == 1 ? UINT64_MAX : seed;
                }
                memcpy(saved, words, sizeof words);
                uint64_t expected = count ? mpn_mod_1(words + 1, (mp_size_t)count, divisor) : 0;
                uint64_t actual = numz_remainder_small_prepared(count ? words + 1 : NULL, count,
                                                               divisor, count ? powers + 1 : NULL,
                                                               UINT64_MAX / divisor);
                require(actual == expected, "prepared half-word remainder agrees exactly with independent division");
                require(!memcmp(saved, words, sizeof words), "prepared reduction preserves source and boundaries");
                require(!memcmp(saved_powers, powers, sizeof powers), "prepared reduction preserves coefficients");
            }
        }
    }
}

/* Check raw kernels and then retain every signed, transactional and aliasing fixture. */
int main(void)
{
    check_small_prepared_remainders();
    check_small_span_kernel();
    check_low_odd_kernel();
    check_digit_kernel();
    check_normalised_kernel();
    check_recursive_upper_boundaries();
    check_pair_span_kernel();
    require(test_numz_setup(), "initialise scratch policy");
    mpz_t a, b, q, r;
    mpz_inits(a, b, q, r, NULL);
    uint64_t words[512];
    for (size_t trial = 0; trial < 5000; ++trial) {
        size_t na = trial % 9 == 0 ? 0 : 1 + random_word() % 256;
        size_t nb = 1 + random_word() % 256;
        for (size_t i = 0; i < 512; ++i)
            words[i] = random_word();
        mpz_import(a, na, -1, sizeof(*words), 0, 0, words);
        for (size_t i = 0; i < 512; ++i)
            words[i] = random_word();
        words[nb - 1] = trial % 4 == 0 ? 1 : words[nb - 1] | 1;
        mpz_import(b, nb, -1, sizeof(*words), 0, 0, words);
        if (trial & 1)
            mpz_neg(a, a);
        if (trial & 2)
            mpz_neg(b, b);
        check_pair(a, b);
    }
    for (size_t bits = 1; bits <= 8192; bits = bits * 2 + 1) {
        for (size_t offset = 0; offset < 4; ++offset) {
            mpz_ui_pow_ui(b, 2, bits);
            mpz_add_ui(b, b, offset);
            mpz_ui_pow_ui(q, 2, bits + 64);
            mpz_sub_ui(q, q, 1);
            mpz_sub_ui(r, b, 1);
            mpz_mul(a, b, q);
            mpz_add(a, a, r);
            check_pair(a, b);
            check_pair(b, b);
            mpz_mul(a, b, q);
            check_pair(a, b);
        }
    }
    /* Append new fixtures so the historical random sequence remains intact. */
    check_nulls();
    check_power_two_division();
    const size_t lengths[] = {0, 1, 2, 3, 4, 5, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 257};
    const uint64_t divisors[] = {1, 2, 3, 17, UINT64_MAX / 2, UINT64_C(1) << 63,
                                 (UINT64_C(1) << 63) + 1, UINT64_MAX};
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        for (size_t j = 0; j < sizeof(divisors) / sizeof(*divisors); ++j) {
            for (size_t pattern = 0; pattern < 4; ++pattern)
                check_word_kernel(lengths[i], divisors[j], pattern);
            mpz_set_ui(a, 0);
            if (lengths[i]) {
                mpz_ui_pow_ui(a, 2, lengths[i] * 64);
                mpz_sub_ui(a, a, 1);
            }
            mpz_set_ui(b, divisors[j]);
            for (size_t signs = 0; signs < 4; ++signs) {
                mpz_abs(a, a);
                mpz_abs(b, b);
                if (signs & 1)
                    mpz_neg(a, a);
                if (signs & 2)
                    mpz_neg(b, b);
                check_pair(a, b);
            }
        }
        for (unsigned bit = 0; bit < 64; ++bit)
            for (size_t pattern = 0; pattern < 2; ++pattern)
                check_word_kernel(lengths[i], UINT64_C(1) << bit, pattern != 0);
    }
    uint64_t division_seed = UINT64_C(0x49cb172e7fd30a65);
    for (size_t trial = 0; trial < 4096; ++trial) {
        division_seed ^= division_seed << 13;
        division_seed ^= division_seed >> 7;
        division_seed ^= division_seed << 17;
        uint64_t divisor = division_seed >> (trial % 64);
        if (!divisor)
            divisor = 1;
        check_word_kernel(6 + trial % 28, divisor, trial % 4);
    }
    for (unsigned shift = 0; shift < 64; ++shift) {
        uint64_t divisor = UINT64_MAX >> shift;
        const uint64_t digits[] = {1, UINT64_MAX};
        for (size_t high = 0; high < 2; ++high)
            for (size_t low = 0; low < 2; ++low)
                for (size_t rest = 0; rest < 2; ++rest)
                    check_wide_carry(divisor, digits[high], low ? UINT64_MAX : 0, rest ? divisor - 1 : 0);
    }
    const unsigned shifts[] = {0, 1, 2, 16, 31, 32, 33, 63};
    const uint64_t gaps[] = {0, 1, UINT32_MAX - UINT64_C(1), UINT32_MAX, UINT64_C(0x100000000),
                              UINT64_C(0xffffffffffff),
                              UINT64_C(0x1000000000000), UINT64_C(0x1000000000001),
                              UINT64_C(0xfffffffffffff), UINT64_C(0x10000000000000),
                              UINT64_C(0x10000000000001)};
    const size_t boundaries[] = {31, 32, 33, 64, 65, 128, 129, 257};
    for (size_t i = 0; i < sizeof(shifts) / sizeof(*shifts); ++i)
        for (size_t j = 0; j < sizeof(gaps) / sizeof(*gaps); ++j)
            for (size_t k = 0; k < sizeof(boundaries) / sizeof(*boundaries); ++k)
                for (size_t pattern = 0; pattern < 2; ++pattern)
                    check_word_kernel(boundaries[k], (UINT64_MAX - gaps[j]) >> shifts[i], pattern);
    /* Every non-unit divisor of B-1 has repeated reciprocal digits after
     * normalisation. Adjacent divisors guard the equality dispatch boundary. */
    const uint64_t factors[] = {3, 5, 17, 257, 641, 65537, 6700417};
    const size_t repeated_lengths[] = {15, 16, 17, 23, 24, 25, 30, 31, 32, 33, 64, 65, 128, 129, 257};
    for (unsigned subset = 1; subset < 128; ++subset) {
        uint64_t divisor = 1;
        for (size_t i = 0; i < sizeof(factors) / sizeof(*factors); ++i) {
            if (subset & (1u << i)) {
                require(divisor <= UINT64_MAX / factors[i], "factor product fits one word");
                divisor *= factors[i];
            }
        }
        require(UINT64_MAX % divisor == 0, "repeated-reciprocal fixture divides B-1");
        for (size_t neighbour = 0; neighbour < 3; ++neighbour) {
            if (neighbour == 2 && divisor == UINT64_MAX)
                continue;
            uint64_t d = neighbour == 0 ? divisor - 1 : neighbour == 1 ? divisor : divisor + 1;
            for (size_t i = 0; i < sizeof(repeated_lengths) / sizeof(*repeated_lengths); ++i)
                for (size_t pattern = 0; pattern < 4; ++pattern)
                    check_word_kernel(repeated_lengths[i], d, pattern);
        }
    }
    /* Endpoint inputs cover maximum quotients/remainders and exact
     * divisibility at every original normalisation shift preserving it. */
    const size_t endpoint_lengths[] = {5, 6, 7, 16, 17, 31, 32, 33, 64, 65, 128, 129, 257};
    for (unsigned shift = 0; shift <= 32; ++shift) {
        mpz_set_ui(b, UINT64_C(0xffffffff00000000) >> shift);
        for (size_t i = 0; i < sizeof(endpoint_lengths) / sizeof(*endpoint_lengths); ++i) {
            mpz_ui_pow_ui(q, 2, 64 * (endpoint_lengths[i] - 1));
            mpz_mul(a, b, q);
            mpz_sub_ui(a, a, 1);
            check_pair(a, b);
            mpz_add_ui(q, q, 1);
            mpz_mul(a, b, q);
            check_pair(a, b);
        }
    }
    /* These centres include accepted and rejected lower-estimate bounds.
     * Independent GMP quotients check neighbouring divisors, full-width
     * corrections, loop cutovers and both raw span alignments. */
    const uint64_t lower_centres[] = {
        UINT64_C(0x8000000000000001), UINT64_C(0x8000000000000002), UINT64_C(0x8000000000000003),
        UINT64_C(0x8000000100000000), UINT64_C(0x9000000000000001), UINT64_C(0xa000000000000001),
        UINT64_C(0xb000000000000001), UINT64_C(0xc000000000000001), UINT64_C(0xd000000000000001),
        UINT64_C(0xe000000000000001), UINT64_C(0xf000000000000001), UINT64_C(0xfffe000000000002)};
    const size_t lower_lengths[] = {31, 32, 33, 63, 64, 65, 127, 128, 129, 257};
    for (size_t i = 0; i < sizeof(lower_centres) / sizeof(*lower_centres); ++i) {
        for (size_t neighbour = 0; neighbour < 3; ++neighbour) {
            uint64_t divisor = lower_centres[i] + neighbour - 1;
            mpz_set_ui(b, divisor);
            for (size_t j = 0; j < sizeof(lower_lengths) / sizeof(*lower_lengths); ++j) {
                for (size_t pattern = 0; pattern < 4; ++pattern)
                    check_word_kernel(lower_lengths[j], divisor, pattern);
                mpz_ui_pow_ui(q, 2, 64 * (lower_lengths[j] - 1));
                mpz_sub_ui(q, q, 2);
                mpz_mul(a, b, q);
                check_pair(a, b);
                mpz_add_ui(a, a, divisor - 1);
                check_pair(a, b);
                uint64_t wrap_rest = -divisor + 1;
                if (wrap_rest < divisor) {
                    mpz_mul(a, b, q);
                    mpz_add_ui(a, a, wrap_rest);
                    check_pair(a, b);
                }
            }
        }
    }
    uint64_t lower_seed = UINT64_C(0x8736c159d2f09ab1);
    for (size_t trial = 0; trial < 512; ++trial) {
        lower_seed ^= lower_seed << 13;
        lower_seed ^= lower_seed >> 7;
        lower_seed ^= lower_seed << 17;
        uint64_t divisor = lower_seed | (UINT64_C(1) << 63);
        check_word_kernel(32 + trial % 226, divisor, trial % 4);
    }
    /* Append bounded-pair boundaries without altering the established random stream. */
    for (unsigned shift = 0; shift < 64; ++shift) {
        for (unsigned neighbour = 0; neighbour < 3; ++neighbour) {
            mpz_set_ui(b, 1);
            mpz_mul_2exp(b, b, 64 + shift);
            if (!neighbour)
                mpz_sub_ui(b, b, 1);
            else if (neighbour == 2)
                mpz_add_ui(b, b, 1);
            for (unsigned endpoint = 0; endpoint < 4; ++endpoint) {
                mpz_set(a, b);
                if (!endpoint)
                    mpz_sub_ui(a, a, 1);
                else if (endpoint == 2)
                    mpz_add_ui(a, a, 1);
                else if (endpoint == 3) {
                    mpz_set_ui(a, 1);
                    mpz_mul_2exp(a, a, 128);
                    mpz_sub_ui(a, a, 1);
                }
                for (unsigned signs = 0; signs < 4; ++signs) {
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    check_pair(a, b);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                }
            }
        }
    }
    check_cancel_kernel();
    mpz_clears(a, b, q, r, NULL);
    require(test_numz_finish(), "all arena fixtures and scopes released");
    printf("PASS: %zu signed quotient/remainder assertions, including transactional failures\n", checks);
    return 0;
}
