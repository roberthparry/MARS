/**
 * @file test_numz_storage.c
 * @brief Stateful caller-owned descriptor, borrowed digit lifetime and allocation-failure regressions.
 *
 * Controlled fixtures expose observations without private layouts. Stack and
 * arena buffers retain their contents across growth and repeated cleanup; values
 * captured before cleanup remain independently valid afterwards. Allocation budgets
 * exercise every descriptor/growth/capture failure and count outstanding owned
 * malloc/calloc blocks, including compiler-folded zero initialisation. Independent
 * byte guards also check owning shifts whose normalised result loses a top word.
 * Independent numerical checks and assertions remain in this test.
 */
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMZ_ARENA_INTERNAL_ACCESS
#include "numz_arena.h"
#define MARS_NUMZ_TEST_INTERNAL_ACCESS
#include "numz_test.h"

static size_t checks, budget = SIZE_MAX, live;
/* At most a handful of fixture allocations are live; this fixed test-only list verifies balanced release. */
static void *blocks[32];
static bool guard_allocations;
static bool guarded[32];
static size_t block_bytes[32];

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void __real_free(void *pointer);
void *__wrap_malloc(size_t size);
void *__wrap_calloc(size_t count, size_t size);
void __wrap_free(void *pointer);

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Storage failure after %zu checks: %s\n", checks, message);
        exit(1);
    }
}

static bool allow_allocation(void)
{
    if (!budget) {
        errno = ENOMEM;
        return false;
    }
    if (budget != SIZE_MAX)
        --budget;
    return true;
}

static void *remember_allocation(void *pointer, size_t bytes, bool with_guards)
{
    if (pointer) {
        if (with_guards) {
            memset(pointer, 0xa5, 16);
            pointer = (unsigned char *)pointer + 16;
            memset((unsigned char *)pointer + bytes, 0xa5, 16);
        }
        size_t slot = 0;
        while (slot < sizeof(blocks) / sizeof(*blocks) && blocks[slot])
            ++slot;
        require(slot < sizeof(blocks) / sizeof(*blocks), "bounded allocation accounting capacity");
        blocks[slot] = pointer;
        guarded[slot] = with_guards;
        block_bytes[slot] = bytes;
        ++live;
    }
    return pointer;
}

/* Restrict this executable's owning allocation calls independently of compiler zero-initialisation folding. */
void *__wrap_malloc(size_t size)
{
    if (!allow_allocation() || (guard_allocations && size > SIZE_MAX - 32))
        return NULL;
    return remember_allocation(__real_malloc(size + (guard_allocations ? 32 : 0)), size, guard_allocations);
}

/* Clang can fold a descriptor's malloc plus zero initialisation into calloc; enforce the same budget there. */
void *__wrap_calloc(size_t count, size_t size)
{
    if (!allow_allocation())
        return NULL;
    if (!guard_allocations)
        return remember_allocation(__real_calloc(count, size), 0, false);
    if ((size && count > SIZE_MAX / size) || count * size > SIZE_MAX - 32)
        return NULL;
    return remember_allocation(__real_calloc(1, count * size + 32), count * size, true);
}

/* Free may also receive untracked external allocations; only remembered blocks affect the fixture count. */
void __wrap_free(void *pointer)
{
    if (pointer) {
        for (size_t slot = 0; slot < sizeof(blocks) / sizeof(*blocks); ++slot) {
            if (blocks[slot] == pointer) {
                if (guarded[slot]) {
                    const unsigned char *bytes = pointer;
                    for (size_t i = 0; i < 16; ++i)
                        require(bytes[(ptrdiff_t)i - 16] == 0xa5 && bytes[block_bytes[slot] + i] == 0xa5,
                                "owned allocation retains both exact byte-boundary guards");
                    pointer = (unsigned char *)pointer - 16;
                }
                blocks[slot] = NULL;
                --live;
                break;
            }
        }
    }
    __real_free(pointer);
}

static void run_case(bool arena_buffer, bool allocate, bool scoped, size_t count,
                     size_t first, size_t second, size_t allocation_budget, bool negative)
{
    uint64_t stack[6], before[6];
    for (size_t i = 0; i < 6; ++i)
        stack[i] = UINT64_C(0x8ac7312a552ef103) ^ i;
    number_arena_t *arena = arena_buffer ? num_arena_new() : NULL;
    numz_arena_scope_t span = {0};
    require(!arena_buffer || (arena && numz_arena_acquire(arena, 6, &span)), "borrow an arena span");
    uint64_t *buffer = arena_buffer ? span.words : stack;
    memcpy(buffer, stack, sizeof(stack));
    memcpy(before, buffer, sizeof(before));
    num_scope_t *scope = scoped ? num_scope_enter() : NULL;
    require(!scoped || scope, "enter an ordinary result ownership scope");
    numz_test_span_t source = {count ? buffer + 1 : NULL, count, negative};
    numz_test_storage_report_t report;
    number_t escaped;
    budget = allocation_budget;
    bool ok = numz_test_storage_lifecycle(&source, count ? 4 : 0, first, second, allocate, &report, &escaped);
    budget = SIZE_MAX;
    require(ok, "valid descriptor lifecycle fixture completed");
    require(report.created == (!allocate || allocation_budget != 0), "descriptor allocation is independent of digits");
    require(memcmp(before, buffer, sizeof(before)) == 0, "borrowed digits and both guards remain untouched");
    if (report.created) {
        size_t capacity = count ? 4 : 0;
        bool owns_words = false;
        const size_t requests[] = {first, second};
        for (size_t round = 0; round < 2; ++round) {
            const numz_test_storage_state_t *state = &report.states[round];
            require(state->used == count && state->sign == (count ? negative ? -1 : 1 : 0),
                    "reserve preserves numerical size and sign");
            for (size_t i = 0; i < count; ++i)
                require(state->words[i] == before[i + 1], "reserve preserves every significant digit");
            if (requests[round] <= capacity) {
                require(state->reserved, "sufficient borrowed or owned capacity cannot fail");
            } else if (state->reserved) {
                capacity = requests[round] < 2 ? 2 : requests[round];
                owns_words = true;
            } else {
                require(state->error == (requests[round] > SIZE_MAX / sizeof(uint64_t) ? EOVERFLOW : ENOMEM),
                        "rejected reserve reports allocation or overflow failure");
            }
            require(state->capacity == capacity && state->owns_words == owns_words,
                    "failed growth preserves storage; successful growth acquires only digits");
        }
        require(report.cleared && report.cleared_again, "stack and allocated descriptors tolerate repeated clear");
    }
    require(report.captured == num_is_valid(escaped), "capture status matches independent result validity");
    memset(buffer, 0, sizeof(before));
    if (arena_buffer) {
        require(numz_arena_release(&span), "descriptor clear did not invalidate its arena scope");
        require(num_arena_trim(arena), "release all temporary arena digits before inspecting the result");
        num_arena_free(arena);
    }
    if (num_is_valid(escaped)) {
        require(num_word_count(&escaped) == count && num_sign(escaped) == (count ? negative ? -1 : 1 : 0),
                "captured result survives descriptor cleanup and borrowed storage destruction");
        for (size_t i = 0; i < count; ++i)
            require(num_word(&escaped, i) == before[i + 1], "escaped digits are independent of the old buffer");
    }
    num_destroy(&escaped);
    num_scope_leave(&scope);
    numz_test_release_idle_storage();
    require(live == 0, "all explicitly allocated descriptors, grown digits and captured owners were released");
}

static void check_arithmetic_temporaries(void)
{
    const size_t lengths[] = {2, 3, 4, 8};
    for (size_t item = 0; item < sizeof(lengths) / sizeof(*lengths); ++item) {
        size_t count = lengths[item];
        uint64_t first[8] = {3}, second[8] = {5};
        first[count - 1] = second[count - 1] = 1;
        number_t a = num_new(), b = num_new();
        require(num_set_words(&a, first, count, false) && num_set_words(&b, second, count, false),
                "construct independent wide operands before imposing the result budget");
        size_t baseline = live;
        budget = 0;
        number_t rejected = num_mul(a, b);
        budget = SIZE_MAX;
        require(!num_is_valid(rejected) && live == baseline, "failed final product capture retains no temporary owner");
        budget = 1;
        number_t product = num_mul(a, b);
        size_t remaining = budget;
        budget = SIZE_MAX;
        require(num_is_valid(product) && remaining == 0 && live == baseline + 1,
                "bounded heap product allocates only its final persistent owner");
        require(num_word_count(&product) == 2 * count - 1, "sparse exact product has the independent expected size");
        for (size_t word = 0; word < 2 * count - 1; ++word) {
            uint64_t expected = word == 0 ? 15 : word == count - 1 ? 8 : word == 2 * count - 2 ? 1 : 0;
            require(num_word(&product, word) == expected, "sparse product agrees with the independent algebraic expansion");
        }
        num_destroy(&product);
        numz_test_release_idle_storage();
        second[0] = 1;
        require(num_set_words(&b, second, count, false), "reuse the divisor's persistent capacity");
        number_t q = {0}, r = {0};
        budget = 0;
        int status = num_divmod(a, b, &q, &r);
        budget = SIZE_MAX;
        require(status == 0 && live == baseline, "bounded heap division with native outputs allocates no result owners");
        require(num_eq(q, num_create_from_long(1)) && num_eq(r, num_create_from_long(2)),
                "independent quotient and remainder survive both temporary descriptors");
        num_destroy(&q);
        num_destroy(&r);
        num_destroy(&a);
        num_destroy(&b);
        numz_test_release_idle_storage();
        require(live == 0, "arithmetic temporaries and persistent inputs release independently");
    }
    budget = 1;
    number_t parsed = num_create_from_string("340282366920938463463374607431768211457");
    size_t remaining = budget;
    budget = SIZE_MAX;
    require(num_is_valid(parsed) && remaining == 0 && live == 1,
            "bounded decimal parsing allocates only the captured persistent result");
    require(num_word_count(&parsed) == 3 && num_word(&parsed, 0) == 1 &&
            num_word(&parsed, 1) == 0 && num_word(&parsed, 2) == 1, "parsed value is exactly two to power128 plus one");
    num_destroy(&parsed);
    numz_test_release_idle_storage();
    require(live == 0, "parsed result retained no temporary descriptor");
}

static void check_shift_allocation_boundaries(void)
{
    const size_t lengths[] = {3, 4, 5, 8, 9, 17};
    guard_allocations = true;
    for (size_t item = 0; item < sizeof(lengths) / sizeof(*lengths); ++item) {
        size_t count = lengths[item];
        for (unsigned high = 0; high < 2; ++high) {
            uint64_t words[17], saved[17];
            for (size_t i = 0; i < count; ++i)
                words[i] = UINT64_C(0x9da3b47e9165c281) ^ i;
            words[count - 1] = high ? UINT64_C(1) << 63 : 1;
            memcpy(saved, words, count * sizeof(*words));
            number_t input = num_new();
            require(num_set_words(&input, words, count, false), "construct a guarded shift source");
            for (size_t whole = 0; whole < 3 && whole < count; ++whole) {
                for (unsigned rest = 1; rest < 64; ++rest) {
                    size_t expected_count = count - whole;
                    if (!(words[count - 1] >> rest))
                        --expected_count;
                    number_t result = number_shr_floor(input, (long)(whole * 64 + rest));
                    require(num_is_valid(result) && num_word_count(&result) == expected_count,
                            "guarded shift has the independently normalised size");
                    for (size_t i = 0; i < expected_count; ++i) {
                        uint64_t next = i + whole + 1 < count ? words[i + whole + 1] : 0;
                        uint64_t expected = (words[i + whole] >> rest) | (next << (64 - rest));
                        require(num_word(&result, i) == expected, "guarded shift preserves every expected word");
                    }
                    num_destroy(&result);
                }
            }
            require(memcmp(words, saved, count * sizeof(*words)) == 0, "shift source fixture is unchanged");
            for (size_t i = 0; i < count; ++i)
                require(num_word(&input, i) == saved[i], "owning shifts preserve the borrowed input value");
            num_destroy(&input);
            numz_test_release_idle_storage();
            require(live == 0, "all guarded shift owners have been released");
        }
    }
    guard_allocations = false;
}

/* Exercise every storage origin, ownership scope, sign and failure position without external memory tools. */
int main(void)
{
    static const size_t requests[][2] = {{0, 0}, {1, 2}, {4, 4}, {5, 17}, {17, 5},
                                        {SIZE_MAX, 17}, {17, SIZE_MAX}};
    for (unsigned mode = 0; mode < 8; ++mode)
        for (size_t count = 0; count <= 4; ++count)
            for (size_t request = 0; request < sizeof(requests) / sizeof(*requests); ++request)
                for (unsigned negative = 0; negative < 2; ++negative)
                    for (size_t limit = 0; limit < 7; ++limit)
                        run_case(mode & 1, mode & 2, mode & 4, count, requests[request][0], requests[request][1],
                                 limit == 6 ? SIZE_MAX : limit, negative);
    check_arithmetic_temporaries();
    check_shift_allocation_boundaries();
    printf("PASS caller-owned integer storage: %zu assertions\n", checks);
    return 0;
}
