/**
 * @file test_numz_shift.c
 * @brief Independent exact word-shift, alias and protected-boundary regressions.
 *
 * Public reference word shifts verify every output word and the displaced bits
 * across all non-zero shift distances. Exact aliases, zero lengths, source
 * preservation and inaccessible pages check the complete kernel contracts.
 * Direction-preserving partial overlaps compare the complete surrounding buffer
 * with an independent image, including shifted source words and boundary sentinels.
 * Controlled full-width left shifts check normalisation, whole-word distances and capacity boundaries.
 * Every left-shift oracle also checks the loader-selected entry without replacing the baseline cases.
 * Owning public left shifts separately verify final lengths, carry/no-carry boundaries and both signs.
 */
#include <errno.h>
#include <gmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMZ_SHIFT_INTERNAL_ACCESS
#include "numz_shift.h"

static size_t checks;
static uint64_t state = UINT64_C(0xf17403dbe62ac895);

static void require(bool ok)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Word shift failure after %zu assertions\n", checks);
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

static void check_span(uint64_t *output, uint64_t *input, size_t count, bool alias)
{
    uint64_t saved[257], expected[257];
    require(count <= 257);
    memcpy(saved, input, count * sizeof(*input));
    for (unsigned shift = 1; shift < 64; ++shift) {
        for (unsigned direction = 0; direction < 2; ++direction) {
            memcpy(input, saved, count * sizeof(*input));
            uint64_t reference = 0;
            if (count)
                reference = direction ? mpn_lshift(expected, saved, count, shift)
                                      : mpn_rshift(expected, saved, count, shift);
            uint64_t *destination = alias ? input : output;
            uint64_t carry = direction ? numz_shift_left_words(destination, input, count, shift)
                                       : numz_shift_right_words(destination, input, count, shift);
            require(carry == reference);
            for (size_t i = 0; i < count; ++i)
                require(destination[i] == expected[i]);
            if (!alias)
                require(!memcmp(input, saved, count * sizeof(*input)));
            if (direction) {
                memcpy(input, saved, count * sizeof(*input));
                carry = num_integer_shift_left_carry(destination, input, count, shift);
                require(carry == reference);
                for (size_t i = 0; i < count; ++i) require(destination[i] == expected[i]);
                if (!alias) require(!memcmp(input, saved, count * sizeof(*input)));
            }
            if (!direction) {
                memcpy(input, saved, count * sizeof(*input));
                numz_shift_right_words_discard(destination, input, count, shift);
                for (size_t i = 0; i < count; ++i)
                    require(destination[i] == expected[i]);
                if (!alias)
                    require(!memcmp(input, saved, count * sizeof(*input)));
                memcpy(input, saved, count * sizeof(*input));
                num_integer_shift_right_span(destination, input, count, shift);
                for (size_t i = 0; i < count; ++i)
                    require(destination[i] == expected[i]);
                if (!alias)
                    require(!memcmp(input, saved, count * sizeof(*input)));
            }
        }
    }
    memcpy(input, saved, count * sizeof(*input));
}

static void check_overlap(uint64_t *buffer, size_t count, size_t gap, bool left, unsigned pattern)
{
    /* Added overlap fixtures must not replace the existing tests' deterministic input stream. */
    uint64_t saved_state = state;
    uint64_t saved[512], expected[512], shifted[257];
    size_t footprint = count + gap;
    require(count && count <= 257 && gap && footprint <= 512);
    for (size_t i = 0; i < footprint; ++i)
        saved[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX :
                   pattern == 2 ? (i & 1 ? UINT64_MAX : 1) : random_word();
    size_t source = left ? 0 : gap, destination = left ? gap : 0;
    for (unsigned bits = 1; bits < 64; ++bits) {
        memcpy(buffer, saved, footprint * sizeof(*buffer));
        memcpy(expected, saved, footprint * sizeof(*expected));
        uint64_t reference = left ? mpn_lshift(shifted, saved + source, count, bits) :
                                    mpn_rshift(shifted, saved + source, count, bits);
        memcpy(expected + destination, shifted, count * sizeof(*shifted));
        uint64_t carry = left ? numz_shift_left_words(buffer + destination, buffer + source, count, bits) :
                                numz_shift_right_words(buffer + destination, buffer + source, count, bits);
        require(carry == reference && !memcmp(buffer, expected, footprint * sizeof(*buffer)));
        if (left) {
            memcpy(buffer, saved, footprint * sizeof(*buffer));
            carry = num_integer_shift_left_carry(buffer + destination, buffer + source, count, bits);
            require(carry == reference && !memcmp(buffer, expected, footprint * sizeof(*buffer)));
        }
        if (!left) {
            memcpy(buffer, saved, footprint * sizeof(*buffer));
            numz_shift_right_words_discard(buffer + destination, buffer + source, count, bits);
            require(!memcmp(buffer, expected, footprint * sizeof(*buffer)));
            memcpy(buffer, saved, footprint * sizeof(*buffer));
            num_integer_shift_right_span(buffer + destination, buffer + source, count, bits);
            require(!memcmp(buffer, expected, footprint * sizeof(*buffer)));
        }
    }
    state = saved_state;
}

static void check_controlled_left_spans(void)
{
    uint64_t input[16], saved[16], output[24];
    const uint64_t sentinel = UINT64_C(0xb3fc124d795ea068);
    const size_t shifts[] = {0, 1, 31, 32, 63, 64, 65, 127, 128, 129, 191, 192, 193};
    for (size_t i = 0; i < 16; ++i)
        input[i] = UINT64_C(0xd17403dbe62ac895) ^ ((i + 1) * UINT64_C(0x9e3779b97f4a7c15));
    memcpy(saved, input, sizeof(input));
    mpz_t original, expected;
    mpz_inits(original, expected, NULL);
    for (size_t count = 0; count <= 16; ++count) {
        mpz_import(original, count, -1, sizeof(uint64_t), 0, 0, input);
        number_integer_view_t view = {.words = input, .count = count};
        for (size_t s = 0; s < sizeof(shifts) / sizeof(*shifts); ++s) {
            size_t shift = shifts[s], capacity = count ? count + shift / 64 + (shift % 64 != 0) : 0;
            mpz_mul_2exp(expected, original, shift);
            for (unsigned checked = 0; checked < 2; ++checked) {
                for (size_t i = 0; i < 24; ++i)
                    output[i] = sentinel;
                errno = EBUSY;
                size_t used = checked ? num_integer_shift_left_words(output + 1, &view, shift) :
                    num_integer_shift_left_span(output + 1, input, count, shift);
                require(used == mpz_size(expected) && errno == EBUSY);
                require(!memcmp(input, saved, sizeof(input)));
                for (size_t i = 0; i < capacity; ++i)
                    require(output[i + 1] == mpz_getlimbn(expected, i));
                require(output[0] == sentinel);
                for (size_t i = capacity + 1; i < 24; ++i)
                    require(output[i] == sentinel);
            }
        }
    }
    errno = EBUSY;
    require(num_integer_shift_left_span(NULL, NULL, 0, SIZE_MAX) == 0 && errno == EBUSY);
    number_integer_view_t empty = {0};
    require(num_integer_shift_left_words(NULL, &empty, SIZE_MAX) == 0 && errno == EBUSY);
    mpz_clears(original, expected, NULL);
}

static void check_boundaries(void)
{
    long page = sysconf(_SC_PAGESIZE);
    require(page > 0 && (size_t)page >= 257 * sizeof(uint64_t));
    size_t bytes = 3 * (size_t)page;
    void *source = mmap(NULL, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    void *destination = mmap(NULL, bytes, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    require(source != MAP_FAILED && destination != MAP_FAILED);
    uint64_t *input_page = (uint64_t *)((char *)source + page);
    uint64_t *output_page = (uint64_t *)((char *)destination + page);
    require(!mprotect(input_page, page, PROT_READ | PROT_WRITE));
    require(!mprotect(output_page, page, PROT_READ | PROT_WRITE));
    const size_t counts[] = {1, 2, 3, 4, 7, 8, 15, 16, 17, 63, 64, 65, 127, 128, 129, 256, 257};
    for (size_t i = 0; i < sizeof(counts) / sizeof(*counts); ++i) {
        size_t count = counts[i];
        for (unsigned edge = 0; edge < 2; ++edge) {
            uint64_t *input = input_page + (edge ? page / sizeof(uint64_t) - count : 0);
            uint64_t *output = output_page + (edge ? page / sizeof(uint64_t) - count : 0);
            for (size_t word = 0; word < count; ++word)
                input[word] = random_word();
            check_span(output, input, count, false);
            check_span(input, input, count, true);
        }
        const size_t gaps[] = {1, 2, 3, 7, 16, 31};
        for (size_t gap = 0; gap < sizeof(gaps) / sizeof(*gaps); ++gap) {
            size_t footprint = count + gaps[gap];
            for (unsigned edge = 0; edge < 2; ++edge) {
                uint64_t *buffer = input_page + (edge ? page / sizeof(uint64_t) - footprint : 0);
                check_overlap(buffer, count, gaps[gap], false, 3);
                check_overlap(buffer, count, gaps[gap], true, 3);
            }
        }
    }
    require(!munmap(source, bytes) && !munmap(destination, bytes));
}

/* Public owners must retain the exact significant length independently of their reserved carry slot. */
static void check_owning_left(void)
{
    uint64_t saved_state = state;
    const size_t lengths[] = {3, 4, 7, 8, 15, 16, 17, 31, 32};
    const unsigned whole[] = {0, 1, 4};
    uint64_t words[32], expected[37];
    mpz_t source, shifted;
    mpz_inits(source, shifted, (mpz_ptr)0);
    for (size_t length = 0; length < sizeof lengths / sizeof *lengths; ++length) {
        size_t count = lengths[length];
        for (unsigned pattern = 0; pattern < 2; ++pattern) {
            for (size_t i = 0; i < count; ++i) words[i] = random_word();
            words[count - 1] = pattern ? UINT64_MAX : 1;
            for (unsigned negative = 0; negative < 2; ++negative) {
                number_t value = num_integer_from_words(words, count, negative);
                require(num_is_valid(value));
                mpz_import(source, count, -1, sizeof(uint64_t), 0, 0, words);
                for (size_t w = 0; w < sizeof whole / sizeof *whole; ++w) {
                    for (unsigned bits = 0; bits < 64; ++bits) {
                        unsigned distance = whole[w] * 64 + bits;
                        mpz_mul_2exp(shifted, source, distance);
                        size_t used = 0;
                        mpz_export(expected, &used, -1, sizeof(uint64_t), 0, 0, shifted);
                        number_t answer = num_shl(value, distance);
                        number_integer_view_t view, original;
                        require(num_integer_borrow(&answer, &view) && view.count == used &&
                                view.negative == (bool)negative && !memcmp(view.words, expected, used * sizeof(*expected)));
                        require(num_integer_borrow(&value, &original) && original.count == count &&
                                original.negative == (bool)negative && !memcmp(original.words, words, count * sizeof(*words)));
                        num_destroy(&answer);
                    }
                }
                num_destroy(&value);
            }
        }
    }
    mpz_clears(source, shifted, (mpz_ptr)0);
    state = saved_state;
}

/* Preserve ordinary sentinel fixtures separately from the protected source/output edges. */
int main(void)
{
    check_owning_left();
    check_controlled_left_spans();
    require(numz_shift_left_words(NULL, NULL, 0, 1) == 0);
    require(num_integer_shift_left_carry(NULL, NULL, 0, 1) == 0);
    require(numz_shift_right_words(NULL, NULL, 0, 63) == 0);
    numz_shift_right_words_discard(NULL, NULL, 0, 63);
    num_integer_shift_right_span(NULL, NULL, 0, 63);
    uint64_t input[259], output[259];
    const uint64_t sentinel = UINT64_C(0xb3fc124d795ea068);
    for (size_t count = 1; count <= 257; ++count) {
        for (unsigned pattern = 0; pattern < 4; ++pattern) {
            for (size_t i = 0; i < count + 2; ++i) {
                input[i] = pattern == 0 ? 0 : pattern == 1 ? UINT64_MAX :
                           pattern == 2 ? (i & 1 ? UINT64_MAX : 1) : random_word();
                output[i] = sentinel;
            }
            input[0] = input[count + 1] = sentinel;
            check_span(output + 1, input + 1, count, false);
            require(output[0] == sentinel && output[count + 1] == sentinel);
            check_span(input + 1, input + 1, count, true);
            require(input[0] == sentinel && input[count + 1] == sentinel);
        }
    }
    const size_t gaps[] = {1, 2, 3, 4, 7, 8, 15, 16, 17, 63};
    uint64_t overlapping[512];
    for (size_t count = 1; count <= 257; ++count) {
        for (size_t gap = 0; gap < sizeof(gaps) / sizeof(*gaps); ++gap) {
            size_t footprint = count + gaps[gap];
            overlapping[0] = overlapping[footprint + 1] = sentinel;
            for (unsigned pattern = 0; pattern < 4; ++pattern) {
                check_overlap(overlapping + 1, count, gaps[gap], false, pattern);
                check_overlap(overlapping + 1, count, gaps[gap], true, pattern);
                require(overlapping[0] == sentinel && overlapping[footprint + 1] == sentinel);
            }
        }
    }
    check_boundaries();
    printf("PASS word shifts and protected boundaries: %zu assertions\n", checks);
    return 0;
}
