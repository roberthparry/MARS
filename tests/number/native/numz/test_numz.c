/**
 * @file test_numz.c
 * @brief Stateful differential tests of the independent integer backend against GMP.
 *
 * Exercise signed values, unequal lengths, carries, borrows, zero normalisation and
 * every supported destination/input alias. Reproducible random operands supplement
 * structured all-one and sparse words. Owning sums/differences also check complete
 * result lifetimes, exact cancellation and borrowed-input preservation. This local executable does not modify tests.db.
 */
#include <gmp.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_PRIMITIVE_INTERNAL_ACCESS
#include "number2_primitive_internal.h"
#include "test_numz_support.h"

static uint64_t random_state = 0x63d1457ea08b29cf;
static size_t assertions;

static void require(bool ok, const char *message)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "FAIL after %zu checks: %s\n", assertions, message);
        exit(1);
    }
}

static uint64_t random_word(void)
{
    random_state ^= random_state << 13;
    random_state ^= random_state >> 7;
    random_state ^= random_state << 17;
    return random_state;
}

static void import_reference(mpz_t result, const uint64_t *words, size_t count, bool negative)
{
    mpz_import(result, count, -1, sizeof(*words), 0, 0, words);
    if (negative)
        mpz_neg(result, result);
}

static void check_equal(const number2_t *actual, const mpz_t expected)
{
    int order = mpz_cmp_d(expected, 0.0);
    int sign = (order > 0) - (order < 0);
    require(num2_sign_of(actual) == sign, "sign agrees with GMP");
    size_t count = sign ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
    require(num2_word_count(actual) == count, "normalised size agrees with GMP");
    for (size_t i = 0; i < count; ++i)
        require(num2_word(actual, i) == mpz_getlimbn(expected, (mp_size_t)i), "word agrees with GMP");
    require(num2_word(actual, count) == 0, "out-of-range word is zero");
}

static void check_operands(const uint64_t *a, size_t na, bool negative_a,
                           const uint64_t *b, size_t nb, bool negative_b)
{
    number2_t left_value = test_numz_new();
    number2_t *left = &left_value;
    require(num2_is_valid(left_value), "construct live numerical handles");
    number2_t right_value = test_numz_new();
    number2_t *right = &right_value;
    require(num2_is_valid(right_value), "construct live numerical handles");
    number2_t result_value = test_numz_new();
    number2_t *result = &result_value;
    require(num2_is_valid(result_value), "construct live numerical handles");
    require(left && right && result, "allocate values");
    mpz_t za, zb, want;
    mpz_inits(za, zb, want, NULL);
    import_reference(za, a, na, negative_a);
    import_reference(zb, b, nb, negative_b);
    require(num2_set_words(left, a, na, negative_a), "import left");
    require(num2_set_words(right, b, nb, negative_b), "import right");
    check_equal(left, za);
    check_equal(right, zb);
    require(num2_copy(result, left), "copy left value");
    check_equal(result, za);
    require(num2_copy(result, result), "self copy preserves value");
    check_equal(result, za);
    require(num2_copy(result, right), "copy right value");
    check_equal(result, zb);

    bool (*operations[])(const number2_t *, const number2_t *, number2_t *) = {
        num2_add_into, num2_sub_into, num2_mul_into
    };
    void (*references[])(mpz_ptr, mpz_srcptr, mpz_srcptr) = {mpz_add, mpz_sub, mpz_mul};
    number2_t (*owned_operations[])(number2_t, number2_t) = {num2_add, num2_sub};
    for (size_t op = 0; op < 3; ++op) {
        references[op](want, za, zb);
        if (op < 2) {
            require(num2_set_words(left, a, na, negative_a), "restore borrowed owning left input");
            require(num2_set_words(right, b, nb, negative_b), "restore borrowed owning right input");
            number2_t owned = owned_operations[op](*left, *right);
            require(num2_is_valid(owned), "owning arithmetic succeeds");
            check_equal(&owned, want);
            require(num2_set_long(&owned, 17) == 0, "owning result can be independently replaced");
            check_equal(left, za);
            check_equal(right, zb);
            num2_destroy(&owned);
            references[op](want, za, za);
            owned = owned_operations[op](*left, *left);
            require(num2_is_valid(owned), "owning identical-input arithmetic succeeds");
            check_equal(&owned, want);
            num2_destroy(&owned);
            references[op](want, za, zb);
        }
        for (size_t alias = 0; alias < 3; ++alias) {
            require(num2_set_words(left, a, na, negative_a), "restore left");
            require(num2_set_words(right, b, nb, negative_b), "restore right");
            number2_t *destination = alias == 1 ? left : alias == 2 ? right : result;
            require(operations[op](left, right, destination), "arithmetic succeeds");
            check_equal(destination, want);
            if (destination != left)
                check_equal(left, za);
            if (destination != right)
                check_equal(right, zb);
        }
        for (size_t alias = 0; alias < 2; ++alias) {
            require(num2_set_words(left, a, na, negative_a), "restore self operand");
            references[op](want, za, za);
            number2_t *destination = alias ? left : result;
            require(operations[op](left, left, destination), "self arithmetic succeeds");
            check_equal(destination, want);
        }
    }
    require(num2_copy(result, right), "copy succeeds");
    mpz_mul(want, za, zb);
    check_equal(result, want);
    require(num2_copy(result, result), "self copy succeeds");
    check_equal(result, want);
    require(!num2_set_words(result, NULL, 1, false), "reject invalid word input");
    check_equal(result, want);
    require(!num2_add_into(left, right, NULL), "reject NULL destination");
    mpz_clears(za, zb, want, NULL);
    num2_destroy(left);
    num2_destroy(right);
    num2_destroy(result);
}

static void check_mixed_owned_arithmetic(void)
{
    const size_t lengths[] = {0, 1, 2, 3, 8};
    const unsigned __int128 bits[] = {
        0, 1, UINT64_MAX, (unsigned __int128)1 << 64,
        ((unsigned __int128)1 << 127) - 1, (unsigned __int128)1 << 127,
        (unsigned __int128)-1, ((unsigned __int128)UINT64_MAX << 64) | 17
    };
    uint64_t heap_words[8];
    for (size_t i = 0; i < 8; ++i)
        heap_words[i] = UINT64_MAX - i;
    mpz_t heap_reference, native_reference, want;
    mpz_inits(heap_reference, native_reference, want, NULL);
    for (size_t length = 0; length < sizeof(lengths) / sizeof(*lengths); ++length) {
        for (unsigned heap_negative = 0; heap_negative < 2; ++heap_negative) {
            number2_t heap = test_numz_new();
            require(num2_is_valid(heap) && num2_set_words(&heap, heap_words, lengths[length], heap_negative),
                    "construct mixed owning heap input");
            import_reference(heap_reference, heap_words, lengths[length], heap_negative);
            for (unsigned type = 0; type < 2; ++type) {
                for (size_t value = 0; value < sizeof(bits) / sizeof(*bits); ++value) {
                    bool negative = type && (__int128)bits[value] < 0;
                    unsigned __int128 magnitude = negative ? 0 - bits[value] : bits[value];
                    uint64_t words[] = {(uint64_t)magnitude, (uint64_t)(magnitude >> 64)};
                    import_reference(native_reference, words, 2, negative);
                    number2_t native = num2_primitive_from_bits(type ? NUMBER2_I128 : NUMBER2_U128, bits[value]);
                    for (unsigned order = 0; order < 2; ++order) {
                        for (unsigned operation = 0; operation < 2; ++operation) {
                            mpz_srcptr a = order ? native_reference : heap_reference;
                            mpz_srcptr b = order ? heap_reference : native_reference;
                            number2_t left = order ? native : heap, right = order ? heap : native;
                            if (operation)
                                mpz_sub(want, a, b);
                            else
                                mpz_add(want, a, b);
                            number2_t result = operation ? num2_sub(left, right) : num2_add(left, right);
                            require(num2_is_valid(result), "mixed owning arithmetic succeeds");
                            check_equal(&result, want);
                            check_equal(&heap, heap_reference);
                            check_equal(&native, native_reference);
                            num2_destroy(&result);
                        }
                    }
                    num2_destroy(&native);
                }
            }
            num2_destroy(&heap);
        }
    }
    mpz_clears(heap_reference, native_reference, want, NULL);
}

/* Owning clones, sign copies and results remain independent across both storage classes and scope exits. */
static void check_owner_boundaries(void)
{
    uint64_t words[130];
    for (size_t i = 0; i < 130; ++i)
        words[i] = UINT64_C(0x9e3779b97f4a7c15) ^ (UINT64_C(0xbf58476d1ce4e5b9) * (i + 1));
    static const size_t widths[] = {16, 32, 64, 124, 125, 126, 127, 128, 129, 130};
    for (size_t index = 0; index < sizeof(widths) / sizeof(*widths); ++index) {
        size_t count = widths[index];
        for (unsigned negative = 0; negative < 2; ++negative) {
            for (unsigned scoped = 0; scoped < 2; ++scoped) {
                num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                require(!scoped || scope, "enter independent owning boundary scope");
                mpz_t reference, twice, opposite;
                mpz_inits(reference, twice, opposite, NULL);
                import_reference(reference, words, count, negative);
                mpz_mul_ui(twice, reference, 2);
                mpz_neg(opposite, reference);
                number2_t input = num2_new();
                require(num2_is_valid(input) && num2_set_words(&input, words, count, negative),
                        "capture allocation-boundary source");
                number2_t copy = num2_clone(input), negated = num2_neg(input);
                check_equal(&copy, reference);
                check_equal(&negated, opposite);
                number2_t sum = num2_add(input, copy), difference = num2_sub(input, negated);
                check_equal(&sum, twice);
                check_equal(&difference, twice);
                number2_t (*logical[])(number2_t, number2_t) = {num2_bit_and, num2_bit_or, num2_bit_xor};
                void (*reference_logical[])(mpz_ptr, mpz_srcptr, mpz_srcptr) = {mpz_and, mpz_ior, mpz_xor};
                mpz_t expected;
                mpz_init(expected);
                for (size_t operation = 0; operation < 3; ++operation) {
                    reference_logical[operation](expected, reference, opposite);
                    number2_t bits = logical[operation](input, negated);
                    check_equal(&bits, expected);
                    num2_destroy(&bits);
                }
                mpz_com(expected, reference);
                number2_t complement = num2_bit_not(input);
                check_equal(&complement, expected);
                num2_destroy(&complement);
                mpz_clear(expected);
                number2_t retained = num2_scope_detach(num2_clone(sum));
                require(num2_is_valid(retained), "detach independently owned boundary clone");
                num2_destroy(&difference);
                num2_destroy(&sum);
                num2_destroy(&copy);
                num2_destroy(&negated);
                num2_destroy(&input);
                num2_scope_leave(&scope);
                check_equal(&retained, twice);
                require(num2_set_long(&retained, 17) == 0, "replace independently owned boundary clone");
                mpz_set_ui(reference, 17);
                check_equal(&retained, reference);
                num2_destroy(&retained);
                mpz_clears(reference, twice, opposite, NULL);
            }
        }
    }
}

typedef struct {
    number2_t value;
    bool ok;
} owner_transfer_t;

/* Exclusive transfer exercises live controls after their creating thread's idle cache has been reclaimed. */
static void *transfer_owner(void *context)
{
    owner_transfer_t *transfer = context;
    number2_t copy = num2_clone(transfer->value);
    number2_t idle = num2_neg(transfer->value);
    transfer->ok = num2_is_valid(copy) && num2_is_valid(idle);
    num2_destroy(&idle);
    num2_destroy(&transfer->value);
    transfer->value = copy;
    return NULL;
}

static void check_thread_owners(void)
{
    uint64_t words[130];
    for (size_t i = 0; i < 130; ++i)
        words[i] = UINT64_C(0xd6e8feb86659fd93) * (i + 1);
    mpz_t expected;
    mpz_init(expected);
    static const size_t widths[] = {16, 32, 64, 124, 125, 126, 127, 128, 129, 130};
    for (size_t index = 0; index < sizeof(widths) / sizeof(*widths); ++index) {
        size_t count = widths[index];
        for (unsigned negative = 0; negative < 2; ++negative) {
            number2_t source = num2_new();
            require(num2_is_valid(source) && num2_set_words(&source, words, count, negative),
                    "construct exclusive thread-transfer source");
            import_reference(expected, words, count, negative);
            owner_transfer_t transfer = {.value = num2_clone(source)};
            require(num2_is_valid(transfer.value), "capture transferable independent owner");
            for (unsigned pass = 0; pass < 2; ++pass) {
                pthread_t thread;
                require(pthread_create(&thread, NULL, transfer_owner, &transfer) == 0,
                        "start exclusive owner-transfer worker");
                require(pthread_join(thread, NULL) == 0 && transfer.ok, "join owner-transfer worker");
                check_equal(&transfer.value, expected);
                check_equal(&source, expected);
            }
            require(num2_set_long(&transfer.value, 23) == 0, "replace transferred owner after its creating thread exits");
            num2_destroy(&transfer.value);
            num2_destroy(&source);
        }
    }
    mpz_clear(expected);
}

static void check_long_additions(size_t count)
{
    uint64_t *a = calloc(count, sizeof(*a));
    uint64_t *b = calloc(count, sizeof(*b));
    number2_t left_value = test_numz_new(), right_value = test_numz_new(), result_value = test_numz_new();
    number2_t *left = &left_value, *right = &right_value, *result = &result_value;
    require(num2_is_valid(left_value) && num2_is_valid(right_value) && num2_is_valid(result_value),
            "construct live numerical handles");
    require(a && b && left && right && result, "allocate full-precision fixtures");
    mpz_t za, zb, want;
    mpz_inits(za, zb, want, NULL);
    for (size_t pattern = 0; pattern < 4; ++pattern) {
        for (size_t i = 0; i < count; ++i) {
            a[i] = pattern < 2 ? (uint64_t)-1 : pattern == 2 ? 0 : random_word();
            b[i] = pattern == 1 ? (uint64_t)-1 : pattern == 2 ? (uint64_t)-1 : random_word();
        }
        if (pattern == 0) {
            for (size_t i = 0; i < count; ++i)
                b[i] = 0;
            b[0] = 1;
        }
        if (pattern == 2) {
            a[count - 1] = 1;
            b[count - 1] = 0;
        }
        for (size_t signs = 0; signs < 4; ++signs) {
            import_reference(za, a, count, signs & 1);
            import_reference(zb, b, count, signs & 2);
            for (size_t operation = 0; operation < 2; ++operation) {
                if (operation)
                    mpz_sub(want, za, zb);
                else
                    mpz_add(want, za, zb);
                for (size_t alias = 0; alias < 3; ++alias) {
                    require(num2_set_words(left, a, count, signs & 1), "restore long left operand");
                    require(num2_set_words(right, b, count, signs & 2), "restore long right operand");
                    number2_t *out = alias == 1 ? left : alias == 2 ? right : result;
                    bool ok = operation ? num2_sub_into(left, right, out) : num2_add_into(left, right, out);
                    require(ok, "long carry/borrow chain succeeds");
                    check_equal(out, want);
                }
                require(num2_set_words(left, a, count, signs & 1), "restore long borrowed left input");
                require(num2_set_words(right, b, count, signs & 2), "restore long borrowed right input");
                number2_t owned = operation ? num2_sub(*left, *right) : num2_add(*left, *right);
                require(num2_is_valid(owned), "long owning carry/borrow chain succeeds");
                check_equal(&owned, want);
                check_equal(left, za);
                check_equal(right, zb);
                num2_destroy(&owned);
            }
        }
    }
    mpz_clears(za, zb, want, NULL);
    num2_destroy(left);
    num2_destroy(right);
    num2_destroy(result);
    free(a);
    free(b);
}

int main(void)
{
    require(test_numz_setup(), "initialise scratch policy");
    if (sizeof(mp_limb_t) != sizeof(uint64_t)) {
        fprintf(stderr, "The differential word reader requires 64-bit GMP limbs.\n");
        return 1;
    }
    check_owner_boundaries();
    check_thread_owners();
    if (getenv("NUMBER2_NUMZ_OWNER_BOUNDARY")) {
        require(test_numz_finish(), "owning boundary scopes released");
        printf("PASS isolated owning boundaries: %zu assertions\n", assertions);
        return 0;
    }
    uint64_t left[256], right[256];
    const size_t lengths[] = {0, 1, 2, 3, 4, 7, 8, 16, 31, 32, 64, 128, 256};
    for (size_t a = 0; a < sizeof(lengths) / sizeof(*lengths); ++a) {
        for (size_t b = 0; b < sizeof(lengths) / sizeof(*lengths); ++b) {
            for (size_t pattern = 0; pattern < 5; ++pattern) {
                for (size_t i = 0; i < 256; ++i) {
                    left[i] = pattern == 0 ? 0 : pattern == 1 ? (uint64_t)-1 : random_word();
                    right[i] = pattern == 0 ? 0 : pattern == 1 ? (uint64_t)-1 : random_word();
                    if (pattern == 2) {
                        left[i] &= 1;
                        right[i] &= 1;
                    }
                }
                for (size_t signs = 0; signs < 4; ++signs)
                    check_operands(left, lengths[a], signs & 1, right, lengths[b], signs & 2);
            }
        }
    }
    for (size_t trial = 0; trial < 3000; ++trial) {
        size_t na = random_word() % 129;
        size_t nb = random_word() % 129;
        for (size_t i = 0; i < 129; ++i) {
            left[i] = random_word();
            right[i] = random_word();
        }
        check_operands(left, na, trial & 1, right, nb, trial & 2);
    }
    for (size_t count = 4; count <= 8; ++count) {
        for (size_t i = 0; i < count; ++i) {
            left[i] = 0;
            right[i] = (uint64_t)-1;
        }
        left[count - 1] = 1;
        for (size_t signs = 0; signs < 4; ++signs)
            check_operands(left, count, signs & 1, right, 3, signs & 2);
        for (size_t i = 0; i < count; ++i)
            left[i] = (uint64_t)-1;
        for (size_t signs = 0; signs < 4; ++signs)
            check_operands(left, count, signs & 1, right, 3, signs & 2);
    }
    check_mixed_owned_arithmetic();
    check_long_additions(1024);
    check_long_additions(4096);
    require(test_numz_finish(), "all arena fixtures and scopes released");
    printf("PASS: %zu integer differential assertions; all signs and destination aliases\n", assertions);
    return 0;
}
