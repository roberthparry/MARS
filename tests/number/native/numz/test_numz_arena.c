/**
 * @file test_numz_arena.c
 * @brief Stateful scratch-arena lifetime, nesting, failure and arithmetic ownership regressions.
 *
 * Sentinels check stable live spans across growth and strict LIFO restoration.
 * Explicit budgets exercise failure without relying on operating-system memory
 * exhaustion. GMP independently checks persistent numerical values, including
 * every quotient/remainder alias after rejected work. A batch of simultaneously
 * live results measures shared scratch retention against ordinary result-owned
 * workspace. These native tests do not invoke memory-analysis tools.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_ARENA_INTERNAL_ACCESS
#include "numz_arena.h"
#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"

static size_t checks;

static void require(bool ok, const char *message)
{
    ++checks;
    if (!ok) {
        fprintf(stderr, "Arena failure after %zu checks: %s\n", checks, message);
        exit(1);
    }
}

static void fill(uint64_t *words, size_t count, uint64_t tag)
{
    for (size_t i = 0; i < count; ++i)
        words[i] = tag ^ i;
}

static void check_words(const uint64_t *words, size_t count, uint64_t tag)
{
    for (size_t i = 0; i < count; ++i)
        require(words[i] == (tag ^ i), "live scoped word remains unchanged");
}

static void equal(const number2_t *value, mpz_srcptr reference)
{
    int sign = mpz_sgn(reference);
    size_t count = sign ? (mpz_sizeinbase(reference, 2) + 63) / 64 : 0;
    require(num2_sign_of(value) == sign && num2_word_count(value) == count, "persistent sign and length");
    for (size_t i = 0; i < count; ++i)
        require(num2_word(value, i) == mpz_getlimbn(reference, (mp_size_t)i), "persistent value agrees with GMP");
}

static void same_view(numz_arena_view_t a, numz_arena_view_t b)
{
    require(a.reserved_words == b.reserved_words && a.live_words == b.live_words && a.peak_words == b.peak_words &&
            a.blocks == b.blocks && a.allocations == b.allocations && a.references == b.references,
            "rejected scope leaves allocator counters unchanged");
}

static void check_nesting(void)
{
    number2_arena_t *arena = num2_arena_new();
    require(arena != NULL && num2_arena_capacity(arena) == 512, "inline arena creation");
    require(num2_arena_capacity(NULL) == 0 && !num2_arena_trim(NULL) &&
            !num2_arena_set_limit(NULL, 512), "NULL arena public queries");
    numz_arena_scope_t a = {0}, b = {0}, c = {0};
    require(!numz_arena_release(NULL) && !numz_arena_release(&a), "reject inactive scope release");
    require(!numz_arena_acquire(NULL, 1, &a) && !numz_arena_acquire(arena, 1, NULL), "reject NULL acquisition");
    numz_arena_view_t before, after;
    require(numz_arena_inspect(arena, &before), "inspect idle arena");
    require(!numz_arena_acquire(arena, SIZE_MAX, &a), "reject word-count overflow");
    require(numz_arena_inspect(arena, &after), "inspect failed acquisition");
    same_view(before, after);
    require(numz_arena_acquire(arena, 63, &a), "acquire odd inline prefix");
    require((uintptr_t)a.words % 16 == 0, "inline span alignment");
    fill(a.words, 63, UINT64_C(0x1835ac));
    require(!numz_arena_acquire(arena, 1, &a), "reject active-token reuse");
    require(!num2_arena_trim(arena) && !num2_arena_set_limit(arena, 4096), "reject active reconfiguration");
    require(numz_arena_acquire(arena, 0, &b) && b.words == NULL, "empty nested scope");
    require(!numz_arena_release(&a), "reject out-of-order empty-scope release");
    require(numz_arena_release(&b), "release empty scope");
    require(numz_arena_acquire(arena, 1, &b), "aligned request beyond odd inline prefix grows safely");
    require((uintptr_t)b.words % 16 == 0, "grown span alignment");
    b.words[0] = UINT64_C(0x3fba41);
    require(numz_arena_acquire(arena, 257, &c), "grow with two live outer spans");
    fill(c.words, 257, UINT64_C(0x187cbf));
    check_words(a.words, 63, UINT64_C(0x1835ac));
    require(b.words[0] == UINT64_C(0x3fba41), "outer heap span survives growth");
    require(!numz_arena_release(&a) && !numz_arena_release(&b), "reject out-of-order grown-scope releases");
    check_words(c.words, 257, UINT64_C(0x187cbf));
    require(numz_arena_release(&c), "restore second scope");
    require(numz_arena_acquire(arena, 5, &c), "reuse enclosing block after rewind");
    fill(c.words, 5, UINT64_C(0x3579));
    require(b.words[0] == UINT64_C(0x3fba41), "alignment padding protects enclosing word");
    require(numz_arena_release(&c) && numz_arena_release(&b), "restore inline scope");
    check_words(a.words, 63, UINT64_C(0x1835ac));
    require(numz_arena_release(&a) && !numz_arena_release(&a), "release and reject duplicate release");
    require(numz_arena_inspect(arena, &before), "inspect cached growth");
    require(numz_arena_acquire(arena, 257, &a) && numz_arena_release(&a), "reuse largest idle block directly");
    require(numz_arena_inspect(arena, &after), "inspect reused growth");
    require(after.allocations == before.allocations && after.reserved_words == before.reserved_words &&
            after.references == 1 && after.live_words == 0, "reuse performs no new allocation or retained scope");
    require(num2_arena_trim(arena) && num2_arena_capacity(arena) == 512, "trim returns to inline capacity");
    num2_arena_free(arena);
    num2_arena_free(NULL);
}

static void check_random_scopes(void)
{
    number2_arena_t *arena = num2_arena_new();
    require(arena != NULL, "allocate random-scope arena");
    numz_arena_scope_t scopes[16] = {0};
    size_t counts[16] = {0}, depth = 0;
    uint64_t tags[16] = {0}, seed = UINT64_C(0x175bd83ef);
    for (size_t step = 0; step < 10000; ++step) {
        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;
        if (!depth || (depth < 16 && (seed & 3))) {
            counts[depth] = (size_t)(seed % 301);
            tags[depth] = seed;
            require(numz_arena_acquire(arena, counts[depth], &scopes[depth]), "random nested acquisition");
            require(!counts[depth] || (uintptr_t)scopes[depth].words % 16 == 0, "random scope alignment");
            fill(scopes[depth].words, counts[depth], tags[depth]);
            ++depth;
        } else {
            --depth;
            check_words(scopes[depth].words, counts[depth], tags[depth]);
            require(numz_arena_release(&scopes[depth]), "random scope rewind");
        }
        if (step % 97 == 0)
            for (size_t i = 0; i < depth; ++i)
                check_words(scopes[i].words, counts[i], tags[i]);
    }
    while (depth) {
        --depth;
        check_words(scopes[depth].words, counts[depth], tags[depth]);
        require(numz_arena_release(&scopes[depth]), "final random scope rewind");
    }
    numz_arena_view_t view;
    require(numz_arena_inspect(arena, &view) && !view.live_words && view.references == 1,
            "random scope lifetimes close completely");
    num2_arena_free(arena);
}

static void check_budget_failures(void)
{
    number2_arena_t *arena = num2_arena_new();
    require(arena && num2_arena_set_limit(arena, 512), "set exact inline budget");
    numz_arena_scope_t parent = {0}, child = {0};
    require(numz_arena_acquire(arena, 64, &parent), "fill limited inline block");
    fill(parent.words, 64, UINT64_C(0x357aae));
    numz_arena_view_t before, after;
    require(numz_arena_inspect(arena, &before), "inspect limited active arena");
    require(!numz_arena_acquire(arena, 1, &child), "nested request respects total retained budget");
    require(numz_arena_inspect(arena, &after), "inspect rejected budget growth");
    same_view(before, after);
    check_words(parent.words, 64, UINT64_C(0x357aae));
    require(numz_arena_release(&parent), "release limited parent");
    uint64_t words[65];
    fill(words, 65, UINT64_MAX);
    mpz_t original;
    mpz_init(original);
    mpz_import(original, 40, -1, sizeof(*words), 0, 0, words);
    for (size_t square = 0; square < 2; ++square) {
        for (size_t alias = 0; alias < 3; ++alias) {
            number2_t a_value = num2_new_with_arena(arena), b_value = num2_new_with_arena(arena);
            number2_t *a = &a_value, *b = &b_value;
            require(num2_is_valid(a_value) && num2_is_valid(b_value), "construct live numerical handles");
            number2_t out_value = num2_new_with_arena(arena);
            number2_t *out = &out_value;
            require(num2_is_valid(out_value), "construct live numerical handles");
            uint64_t sentinel = 7;
            require(a && b && out && num2_set_words(a, words, 40, false) &&
                    num2_set_words(b, words, 40, false) && num2_set_words(out, &sentinel, 1, false),
                    "construct limited product values");
            number2_t *destination = alias == 1 ? a : alias == 2 ? b : out;
            require(!num2_mul_into(a, square ? a : b, destination), "product rejects insufficient arena capacity");
            equal(a, original);
            equal(b, original);
            require(num2_word_count(out) == 1 && num2_word(out, 0) == sentinel,
                    "failed product preserves the other destination");
            num2_destroy(a);
            num2_destroy(b);
            num2_destroy(out);
        }
    }
    mpz_clear(original);
    const size_t q_slots[] = {4, 2, 3, 4, 4, 2, 3};
    const size_t r_slots[] = {5, 5, 5, 2, 3, 3, 2};
    for (size_t alias = 0; alias < 7; ++alias) {
        number2_t owned_values[6];
        number2_t *values[6];
        mpz_t expected[6];
        for (size_t i = 0; i < 6; ++i) {
            owned_values[i] = num2_new_with_arena(arena);
            values[i] = &owned_values[i];
            mpz_init(expected[i]);
            size_t count = i == 0 || i == 2 ? 65 : i == 1 || i == 3 ? 33 : 1;
            require(values[i] && num2_set_words(values[i], words, count, i & 1), "construct division alias");
            mpz_import(expected[i], count, -1, sizeof(*words), 0, 0, words);
            if (i & 1)
                mpz_neg(expected[i], expected[i]);
        }
        size_t a = q_slots[alias] == 2 || r_slots[alias] == 2 ? 2 : 0;
        size_t b = q_slots[alias] == 3 || r_slots[alias] == 3 ? 3 : 1;
        require(!num2_divmod_into(values[a], values[b], values[q_slots[alias]], values[r_slots[alias]]),
                "multiword division rejects arena exhaustion for every alias");
        for (size_t i = 0; i < 6; ++i) {
            equal(values[i], expected[i]);
            num2_destroy(values[i]);
            mpz_clear(expected[i]);
        }
    }
    require(numz_arena_inspect(arena, &after) && after.references == 1 && !after.live_words,
            "failed arithmetic releases every value and scope reference");
    require(num2_arena_set_limit(arena, 8192) && numz_arena_acquire(arena, 128, &child) &&
            numz_arena_release(&child), "raise budget and recover after failure");
    require(!num2_arena_set_limit(arena, 512), "reject lowering limit below cached capacity");
    require(num2_arena_trim(arena) && num2_arena_set_limit(arena, 512), "trim before lowering budget");
    num2_arena_free(arena);
}

static void check_division_arena_choice(void)
{
    number2_arena_t *arena = num2_arena_new(), *limited = num2_arena_new();
    number2_t a_value = num2_new(), b_value = num2_new(), q_value = num2_new();
    number2_t *a = &a_value, *b = &b_value, *q = &q_value;
    require(num2_is_valid(a_value) && num2_is_valid(b_value) && num2_is_valid(q_value),
            "construct live numerical handles");
    number2_t r_value = num2_new_with_arena(arena), restricted_q_value = num2_new_with_arena(limited);
    number2_t *r = &r_value, *restricted_q = &restricted_q_value;
    require(num2_is_valid(r_value) && num2_is_valid(restricted_q_value), "construct live numerical handles");
    require(arena && limited && a && b && q && r && restricted_q, "allocate independently associated outputs");
    require(num2_arena_set_limit(limited, 512), "limit only quotient arena");
    uint64_t words[65];
    fill(words, 65, UINT64_MAX);
    require(num2_set_words(a, words, 65, true) && num2_set_words(b, words, 33, false),
            "import arena-selection inputs");
    mpz_t za, zb, zq, zr;
    mpz_inits(za, zb, zq, zr, NULL);
    mpz_import(za, 65, -1, sizeof(*words), 0, 0, words);
    mpz_neg(za, za);
    mpz_import(zb, 33, -1, sizeof(*words), 0, 0, words);
    mpz_tdiv_qr(zq, zr, za, zb);
    require(num2_divmod_into(a, b, q, r), "use remainder arena when quotient has none");
    equal(q, zq);
    equal(r, zr);
    require(numz_value_capacity_words(q) == 33, "quotient keeps only persistent capacity");
    numz_arena_view_t before, after;
    numz_divide_plan_t plan = numz_divide_plan(65, 33);
    require(numz_arena_inspect(arena, &before) && before.peak_words == plan.workspace_words && !before.live_words,
            "remainder arena supplied the selected division workspace");
    uint64_t qs = 17, rs = 19;
    require(num2_set_words(restricted_q, &qs, 1, false) && num2_set_words(r, &rs, 1, false),
            "restore output sentinels for preferred-arena failure");
    require(!num2_divmod_into(a, b, restricted_q, r), "quotient arena takes precedence over remainder arena");
    require(num2_word_count(restricted_q) == 1 && num2_word(restricted_q, 0) == qs &&
            num2_word_count(r) == 1 && num2_word(r, 0) == rs, "preferred-arena failure is transactional");
    require(numz_arena_inspect(arena, &after), "inspect unused fallback arena");
    same_view(before, after);
    uint64_t divisor = 3;
    require(num2_set_words(b, &divisor, 1, false), "construct word divisor");
    mpz_set_ui(zb, divisor);
    mpz_tdiv_qr(zq, zr, za, zb);
    require(num2_divmod_into(a, b, restricted_q, r), "word division needs no arena despite small budget");
    equal(restricted_q, zq);
    equal(r, zr);
    require(numz_arena_inspect(limited, &after) && !after.live_words && !after.peak_words,
            "word division leaves scratch entirely unused");
    const unsigned shifts[] = {0, 17, 63};
    uint64_t power[33] = {0};
    for (size_t i = 0; i < sizeof(shifts) / sizeof(*shifts); ++i) {
        power[32] = UINT64_C(1) << shifts[i];
        require(num2_set_words(b, power, 33, false), "construct a multiword power-of-two divisor");
        mpz_import(zb, 33, -1, sizeof(*power), 0, 0, power);
        mpz_tdiv_qr(zq, zr, za, zb);
        require(num2_divmod_into(a, b, restricted_q, r), "power-of-two division bypasses the restricted arena");
        equal(restricted_q, zq);
        equal(r, zr);
        require(numz_arena_inspect(limited, &after) && !after.live_words && !after.peak_words,
                "shift-and-mask division leaves scratch entirely unused");
    }
    num2_destroy(a);
    num2_destroy(b);
    num2_destroy(q);
    num2_destroy(r);
    num2_destroy(restricted_q);
    num2_arena_free(arena);
    num2_arena_free(limited);
    mpz_clears(za, zb, zq, zr, NULL);
}

static void check_shared_results(void)
{
    number2_arena_t *arena = num2_arena_new();
    number2_t a_value = num2_new(), b_value = num2_new();
    number2_t *a = &a_value, *b = &b_value;
    require(num2_is_valid(a_value) && num2_is_valid(b_value), "construct live numerical handles");
    require(arena && a && b, "allocate persistent batch inputs");
    uint64_t left[64], right[32];
    fill(left, 64, UINT64_C(0xe471ad87213));
    fill(right, 32, UINT64_C(0x91263ae128));
    require(num2_set_words(a, left, 64, false) && num2_set_words(b, right, 32, true), "import batch inputs");
    mpz_t za, zb, product;
    mpz_inits(za, zb, product, NULL);
    mpz_import(za, 64, -1, sizeof(*left), 0, 0, left);
    mpz_import(zb, 32, -1, sizeof(*right), 0, 0, right);
    mpz_neg(zb, zb);
    mpz_mul(product, za, zb);
    number2_t owned_ordinary[32], owned_shared[32];
    number2_t *ordinary[32], *shared[32];
    size_t ordinary_words = 0, shared_words = 0, allocations = 0;
    numz_arena_scope_t parent = {0};
    require(numz_arena_acquire(arena, 19, &parent), "hold a scope while arithmetic nests beneath it");
    fill(parent.words, 19, UINT64_C(0x871435));
    for (size_t i = 0; i < 32; ++i) {
        owned_ordinary[i] = num2_new();
        ordinary[i] = &owned_ordinary[i];
        owned_shared[i] = num2_new_with_arena(arena);
        shared[i] = &owned_shared[i];
        require(ordinary[i] && shared[i] && num2_mul_into(a, b, ordinary[i]) && num2_mul_into(a, b, shared[i]),
                "compute independent persistent results with shared scratch");
        equal(ordinary[i], product);
        equal(shared[i], product);
        ordinary_words += numz_value_capacity_words(ordinary[i]);
        shared_words += numz_value_capacity_words(shared[i]);
        numz_arena_view_t view;
        require(numz_arena_inspect(arena, &view) && view.live_words == 19, "arithmetic restores enclosing scope");
        if (!i)
            allocations = view.allocations;
        require(view.allocations == allocations, "later results reuse the first scratch allocation");
        check_words(parent.words, 19, UINT64_C(0x871435));
    }
    require(numz_arena_release(&parent), "release enclosing arithmetic scope");
    size_t cached_bytes = num2_arena_capacity(arena);
    require(shared_words * sizeof(uint64_t) + cached_bytes < ordinary_words * sizeof(uint64_t),
            "shared scratch reduces total retained storage across persistent results");
    printf("Arena storage: 32 results; ordinary=%zu bytes; arena values=%zu bytes; shared scratch=%zu bytes\n",
           ordinary_words * sizeof(uint64_t), shared_words * sizeof(uint64_t), cached_bytes);
    require(num2_arena_trim(arena), "trim scratch while results remain live");
    num2_arena_free(arena);
    for (size_t i = 0; i < 32; ++i) {
        equal(ordinary[i], product);
        equal(shared[i], product);
        if (!i) {
            require(num2_mul_into(a, b, shared[i]), "value-retained arena survives release of caller reference");
            equal(shared[i], product);
        }
        num2_destroy(ordinary[i]);
        num2_destroy(shared[i]);
    }
    num2_destroy(a);
    num2_destroy(b);
    mpz_clears(za, zb, product, NULL);
}

/* Exercise stateful allocator safety and independent numerical ownership. */
int main(void)
{
    check_nesting();
    check_random_scopes();
    check_budget_failures();
    check_division_arena_choice();
    check_shared_results();
    printf("PASS: %zu scratch-arena assertions\n", checks);
    return 0;
}
