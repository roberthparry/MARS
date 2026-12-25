/**
 * @file test_number_primitives.c
 * @brief Exhaust concrete primitive pair dispatch, overflow promotion and ownership boundaries.
 *
 * Explicit fixtures force all eight native representations independently of the
 * public constructor's choice. Exact reference arithmetic checks every type pair,
 * signed extrema, all output aliases and transitions to arbitrary-width storage.
 * Tests see only declaration interfaces, never the private primitive union.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core_internal.h"
#define MARS_NUMBER_PRIMITIVE_INTERNAL_ACCESS
#include "number_primitive_internal.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"

typedef struct {
    number_kind_t kind;
    unsigned bits;
    bool signed_value;
} concrete_t;

static const concrete_t types[] = {
    {NUMBER_U16, 16, false},
    {NUMBER_I16, 16, true},
    {NUMBER_U32, 32, false},
    {NUMBER_I32, 32, true},
    {NUMBER_U64, 64, false},
    {NUMBER_I64, 64, true},
    {NUMBER_U128, 128, false},
    {NUMBER_I128, 128, true},
};

static size_t assertions;
static const char *context = "initialisation";

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Primitive dispatch failure in %s after %zu assertions\n", context, assertions);
        exit(1);
    }
}

static unsigned __int128 mask(unsigned bits)
{
    return bits == 128 ? ~(unsigned __int128)0 : ((unsigned __int128)1 << bits) - 1;
}

static unsigned __int128 fixture_bits(const concrete_t *type, size_t index)
{
    unsigned __int128 limit = mask(type->bits), high = (unsigned __int128)1 << (type->bits - 1);
    const unsigned __int128 values[] = {0, 1, 2, limit, limit - 1, high, high - 1, high + 1};
    return values[index];
}

static void reference(mpz_ptr value, const concrete_t *type, unsigned __int128 raw)
{
    unsigned __int128 pattern = raw & mask(type->bits);
    bool negative = type->signed_value && ((pattern >> (type->bits - 1)) & 1);
    if (negative)
        pattern |= ~mask(type->bits);
    unsigned __int128 magnitude = negative ? 0 - pattern : pattern;
    uint64_t words[] = {(uint64_t)magnitude, (uint64_t)(magnitude >> 64)};
    mpz_import(value, 2, -1, sizeof(*words), 0, 0, words);
    if (negative)
        mpz_neg(value, value);
}

static void equal(number_t value, mpz_srcptr expected)
{
    require(num_is_valid(value));
    require(num_sign(value) == mpz_sgn(expected));
    require(num_is_zero(value) == (mpz_sgn(expected) == 0));
    size_t count = mpz_sgn(expected) ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
    require(num_word_count(&value) == count);
    for (size_t i = 0; i < count; ++i)
        require(num_word(&value, i) == mpz_getlimbn(expected, (mp_size_t)i));
}

static void check_pair(const concrete_t *left_type, const concrete_t *right_type, size_t i, size_t j)
{
    number_t left = num_primitive_from_bits(left_type->kind, fixture_bits(left_type, i));
    number_t right = num_primitive_from_bits(right_type->kind, fixture_bits(right_type, j));
    mpz_t a, b, expected, rest;
    mpz_inits(a, b, expected, rest, NULL);
    reference(a, left_type, fixture_bits(left_type, i));
    reference(b, right_type, fixture_bits(right_type, j));
    require(num_is_zero(left) == (mpz_sgn(a) == 0));
    require(num_is_zero(right) == (mpz_sgn(b) == 0));
    context = "forced type and native ownership";
    require(num_backend_of(&left)->kind == left_type->kind && num_backend_of(&left)->primitive);
    require(num_backend_of(&right)->kind == right_type->kind && num_backend_of(&right)->primitive);
    equal(left, a);
    equal(right, b);
    int order = mpz_cmp(a, b);
    require(num_cmp(left, right) == (order > 0) - (order < 0));
    typedef number_t (*owned_t)(number_t, number_t);
    typedef bool (*reused_t)(const number_t *, const number_t *, number_t *);
    typedef void (*reference_t)(mpz_ptr, mpz_srcptr, mpz_srcptr);
    const owned_t owned[] = {num_add, num_sub, num_mul, num_gcd};
    const reused_t reused[] = {num_add_into, num_sub_into, num_mul_into, num_gcd_into};
    const reference_t oracle[] = {mpz_add, mpz_sub, mpz_mul, mpz_gcd};
    for (size_t operation = 0; operation < sizeof(owned) / sizeof(*owned); ++operation) {
        context = "pair arithmetic and exact overflow";
        oracle[operation](expected, a, b);
        number_t result = owned[operation](left, right);
        equal(result, expected);
        num_destroy(&result);
        context = "left alias and native promotion";
        result = num_clone(left);
        require(reused[operation](&result, &right, &result));
        equal(result, expected);
        num_destroy(&result);
        context = "right alias and native promotion";
        result = num_clone(right);
        require(reused[operation](&left, &result, &result));
        equal(result, expected);
        num_destroy(&result);
        context = "reusable arbitrary-width destination";
        result = num_new_with_arena(NULL);
        require(reused[operation](&left, &right, &result));
        equal(result, expected);
        require(num_backend_of(&result) == &number_numz_backend);
        num_destroy(&result);
    }
    context = "concrete logical dispatch";
    const owned_t logical[] = {num_bit_and, num_bit_or, num_bit_xor};
    const reference_t logical_reference[] = {mpz_and, mpz_ior, mpz_xor};
    for (size_t operation = 0; operation < sizeof(logical) / sizeof(*logical); ++operation) {
        logical_reference[operation](expected, a, b);
        number_t result = logical[operation](left, right);
        equal(result, expected);
        num_destroy(&result);
    }
    mpz_com(expected, a);
    number_t complement = number_complement(left);
    equal(complement, expected);
    num_destroy(&complement);
    if (!j) {
        context = "concrete root and negative-domain dispatch";
        number_t root = num_isqrt(left);
        if (mpz_sgn(a) < 0) {
            require(!num_is_valid(root));
        } else {
            mpz_sqrt(expected, a);
            equal(root, expected);
        }
        num_destroy(&root);
        context = "concrete signed shift boundaries";
        const long distances[] = {-129, -128, -65, -64, -17, -1, 0, 1, 15, 16, 31, 32, 63, 64, 127, 128, 129};
        for (size_t k = 0; k < sizeof(distances) / sizeof(*distances); ++k) {
            long bits = distances[k];
            if (bits >= 0)
                mpz_mul_2exp(expected, a, (mp_bitcnt_t)bits);
            else
                mpz_fdiv_q_2exp(expected, a, (mp_bitcnt_t)-bits);
            number_t result = number_shl_floor(left, bits);
            equal(result, expected);
            num_destroy(&result);
            if (bits >= 0)
                mpz_fdiv_q_2exp(expected, a, (mp_bitcnt_t)bits);
            else
                mpz_mul_2exp(expected, a, (mp_bitcnt_t)-bits);
            result = number_shr_floor(left, bits);
            equal(result, expected);
            num_destroy(&result);
        }
    }
    context = "native quotient/remainder and both aliases";
    number_t quotient = num_clone(left), remainder = num_clone(right);
    if (mpz_sgn(b)) {
        mpz_tdiv_qr(expected, rest, a, b);
        require(num_divmod(quotient, remainder, &quotient, &remainder) == 0);
        equal(quotient, expected);
        equal(remainder, rest);
    } else {
        require(num_divmod(quotient, remainder, &quotient, &remainder) == -1);
        equal(quotient, a);
        equal(remainder, b);
    }
    num_destroy(&quotient);
    num_destroy(&remainder);
    equal(left, a);
    equal(right, b);
    number_t copy = num_clone(left);
    num_destroy(&left);
    equal(copy, a);
    num_destroy(&copy);
    num_destroy(&right);
    mpz_clears(a, b, expected, rest, NULL);
}

static void check_wide_pairs(void)
{
    context = "native/heap coercion and heap clone independence";
    const char *large[] = {"340282366920938463463374607431768211456",
                           "-340282366920938463463374607431768211455",
                           "123456789012345678901234567890123456789012345678901234567890"};
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t n = 0; n < sizeof(large) / sizeof(*large); ++n) {
        number_t heap = num_create_from_string(large[n]);
        require(num_backend_of(&heap) == &number_numz_backend);
        require(mpz_set_str(a, large[n], 10) == 0);
        for (size_t type = 0; type < sizeof(types) / sizeof(*types); ++type) {
            number_t native = num_primitive_from_bits(types[type].kind, fixture_bits(&types[type], 3));
            reference(b, &types[type], fixture_bits(&types[type], 3));
            mpz_add(expected, a, b);
            number_t result = num_add(heap, native);
            equal(result, expected);
            num_destroy(&result);
            mpz_sub(expected, b, a);
            result = num_sub(native, heap);
            equal(result, expected);
            num_destroy(&result);
            mpz_mul(expected, a, b);
            result = num_mul(heap, native);
            equal(result, expected);
            num_destroy(&result);
            require(num_cmp(heap, native) == (mpz_cmp(a, b) > 0 ? 1 : -1));
            num_destroy(&native);
        }
        number_t clone = num_clone(heap);
        num_destroy(&heap);
        equal(clone, a);
        num_destroy(&clone);
    }
    mpz_clears(a, b, expected, NULL);
}

/* Exhaust bit-scan zero cases, every width neighbour and the unsigned-to-negative heap boundary. */
static void check_magnitude_capture(unsigned __int128 magnitude, bool negative)
{
    context = "exact magnitude construction and independent concrete-width selection";
    uint64_t words[] = {(uint64_t)magnitude, (uint64_t)(magnitude >> 64)};
    mpz_t expected;
    mpz_init(expected);
    mpz_import(expected, 2, -1, sizeof(*words), 0, 0, words);
    if (negative)
        mpz_neg(expected, expected);
    number_kind_t kind = NUMBER_INTEGER;
    for (size_t i = 0; i < sizeof(types) / sizeof(*types); ++i) {
        const concrete_t *type = types + i;
        if (type->signed_value != (negative && magnitude))
            continue;
        unsigned __int128 maximum = type->signed_value ? (unsigned __int128)1 << (type->bits - 1) : mask(type->bits);
        if (magnitude <= maximum) {
            kind = type->kind;
            break;
        }
    }
    number_t captured = num_integer_from_u128(magnitude, negative);
    equal(captured, expected);
    require(num_backend_of(&captured)->kind == kind);
    number_t clone = num_clone(captured);
    num_destroy(&captured);
    equal(clone, expected);
    num_destroy(&clone);
    mpz_clear(expected);
}

static void check_magnitude_boundaries(void)
{
    for (unsigned bit = 0; bit < 128; ++bit) {
        unsigned __int128 power = (unsigned __int128)1 << bit;
        for (unsigned negative = 0; negative < 2; ++negative) {
            check_magnitude_capture(power - 1, negative);
            check_magnitude_capture(power, negative);
            check_magnitude_capture(power + 1, negative);
        }
    }
    for (unsigned negative = 0; negative < 2; ++negative) {
        check_magnitude_capture(~(unsigned __int128)0 - 1, negative);
        check_magnitude_capture(~(unsigned __int128)0, negative);
    }
}

/* Independent full-width products exercise cross carries, signed minima, square reuse and temporary scopes. */
static void check_full_width_products(void)
{
    uint64_t state = UINT64_C(0x5e7a43b17de093c1);
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        num_scope_t *scope = scoped ? num_scope_enter() : NULL;
        require(!scoped || scope);
        for (size_t sample = 0; sample < 2048; ++sample) {
            uint64_t words[4];
            for (size_t word = 0; word < 4; ++word) {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                words[word] = state;
            }
            unsigned __int128 first = ((unsigned __int128)(words[1] | 1) << 64) | words[0];
            unsigned __int128 second = ((unsigned __int128)(words[3] | 1) << 64) | words[2];
            if (!(sample % 8)) {
                first = ((unsigned __int128)1 << 64) + words[0];
                second = ((unsigned __int128)1 << 64) + words[2];
            }
            for (size_t left_kind = 6; left_kind < 8; ++left_kind) {
                for (size_t right_kind = 6; right_kind < 8; ++right_kind) {
                    context = "full-width owning product and scope registration";
                    number_t left = num_primitive_from_bits(types[left_kind].kind, first);
                    number_t right = num_primitive_from_bits(types[right_kind].kind, second);
                    reference(a, types + left_kind, first);
                    reference(b, types + right_kind, second);
                    mpz_mul(expected, a, b);
                    number_t product = num_mul(left, right);
                    equal(product, expected);
                    num_destroy(&product);
                    mpz_mul(expected, a, a);
                    product = num_mul(left, left);
                    equal(product, expected);
                    num_destroy(&product);
                    equal(left, a);
                    equal(right, b);
                    num_destroy(&left);
                    num_destroy(&right);
                }
            }
        }
        num_scope_leave(&scope);
    }
    mpz_clears(a, b, expected, NULL);
}

/* Exhaust shifted low, middle and high tails, including a zero middle between non-zero outer words. */
static void check_shifted_native_tails(void)
{
    const uint64_t patterns[][2] = {
        {UINT64_C(1),           UINT64_C(0)},
        {UINT64_MAX,           UINT64_C(0)},
        {UINT64_C(0),          UINT64_C(1)},
        {UINT64_C(1),          UINT64_C(1)},
        {UINT64_MAX,           UINT64_C(1)},
        {UINT64_C(0),          UINT64_C(0x8000000000000000)},
        {UINT64_C(0x80000000),  UINT64_C(0x8000000000000001)},
        {UINT64_MAX,           UINT64_MAX},
    };
    mpz_t input, expected;
    mpz_inits(input, expected, NULL);
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        num_scope_t *scope = scoped ? num_scope_enter() : NULL;
        require(!scoped || scope);
        for (size_t kind = 6; kind < 8; ++kind) {
            for (size_t pattern = 0; pattern < sizeof(patterns) / sizeof(*patterns); ++pattern) {
                unsigned __int128 bits = ((unsigned __int128)patterns[pattern][1] << 64) | patterns[pattern][0];
                number_t number = num_primitive_from_bits(types[kind].kind, bits);
                reference(input, types + kind, bits);
                for (long whole = 0; whole < 5; ++whole) {
                    for (long rest = 0; rest < 64; ++rest) {
                        context = "native shifted tail normalisation and scope ownership";
                        long distance = 64 * whole + rest;
                        mpz_mul_2exp(expected, input, (mp_bitcnt_t)distance);
                        number_t result = number_shl_floor(number, distance);
                        equal(result, expected);
                        equal(number, input);
                        num_destroy(&result);
                    }
                }
                num_destroy(&number);
            }
        }
        num_scope_leave(&scope);
    }
    mpz_clears(input, expected, NULL);
}

static void check_scoped_complements(void)
{
    mpz_t input, expected;
    mpz_inits(input, expected, NULL);
    for (size_t kind = 0; kind < sizeof(types) / sizeof(*types); ++kind) {
        for (size_t pattern = 0; pattern < 8; ++pattern) {
            context = "scoped concrete complement, signed extrema and full-width promotion";
            num_scope_t *scope = num_scope_enter();
            require(scope != NULL);
            unsigned __int128 bits = fixture_bits(types + kind, pattern);
            reference(input, types + kind, bits);
            mpz_com(expected, input);
            number_t number = num_primitive_from_bits(types[kind].kind, bits);
            number_t result = number_complement(number);
            equal(number, input);
            equal(result, expected);
            num_destroy(&number);
            if (pattern & 1)
                num_destroy(&result);
            num_scope_leave(&scope);
            require(scope == NULL);
        }
    }
    mpz_clears(input, expected, NULL);
}

/* Every concrete signed width must preserve its infinite extension when editing the 128-bit boundary. */
static void check_concrete_bit_updates(void)
{
    const size_t positions[] = {0, 15, 16, 31, 32, 63, 64, 73, 126, 127, 128, 129, 255};
    mpz_t input, expected;
    mpz_inits(input, expected, NULL);
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        for (size_t kind = 0; kind < sizeof(types) / sizeof(*types); ++kind) {
            for (size_t pattern = 0; pattern < 8; ++pattern) {
                context = "concrete bit edits, sign extension, whole-word promotion and scoped ownership";
                num_scope_t *scope = scoped ? num_scope_enter() : NULL;
                require(!scoped || scope);
                unsigned __int128 bits = fixture_bits(types + kind, pattern);
                reference(input, types + kind, bits);
                number_t number = num_primitive_from_bits(types[kind].kind, bits);
                for (size_t i = 0; i < sizeof(positions) / sizeof(*positions); ++i) {
                    for (unsigned set = 0; set < 2; ++set) {
                        mpz_set(expected, input);
                        if (set)
                            mpz_setbit(expected, positions[i]);
                        else
                            mpz_clrbit(expected, positions[i]);
                        number_t result = set ? num_set_bit(number, positions[i]) :
                                                num_clear_bit(number, positions[i]);
                        equal(result, expected);
                        equal(number, input);
                        if (mpz_cmp(input, expected) == 0)
                            require(num_backend_of(&result) == num_backend_of(&number));
                        if (!scoped || ((pattern + i + set) & 1))
                            num_destroy(&result);
                    }
                }
                num_destroy(&number);
                num_scope_leave(&scope);
                require(scope == NULL);
            }
        }
    }
    mpz_clears(input, expected, NULL);
}

/* Keep every concrete type pair, signed boundary and ownership route in the regression suite. */
int main(void)
{
    check_magnitude_boundaries();
    check_full_width_products();
    check_shifted_native_tails();
    check_scoped_complements();
    for (size_t a = 0; a < sizeof(types) / sizeof(*types); ++a) {
        const number_backend_t *backend = num_backend_for_kind(types[a].kind);
        require(backend && backend->primitive && backend->from_bits && backend->native_bits);
        require(backend == &number_primitive_backends[types[a].kind - NUMBER_U16]);
        require(backend->kind == types[a].kind);
        number_t zero = backend->create();
        require(num_backend_of(&zero) == backend && num_is_zero(zero));
        num_destroy(&zero);
        for (size_t b = 0; b < sizeof(types) / sizeof(*types); ++b)
            for (size_t i = 0; i < 8; ++i)
                for (size_t j = 0; j < 8; ++j)
                    check_pair(&types[a], &types[b], i, j);
    }
    check_wide_pairs();
    check_concrete_bit_updates();
    context = "independent inline output values";
    number_t a = num_create_from_long(7), b = num_create_from_long(3);
    number_t q = num_create_from_long(11), r = q;
    require(num_divmod(a, b, &q, &r) == 0);
    require(num_word(&q, 0) == 2 && num_word(&r, 0) == 1);
    num_destroy(&a);
    num_destroy(&b);
    num_destroy(&q);
    num_destroy(&r);
    printf("PASS concrete primitive pairs: %zu assertions\n", assertions);
    return 0;
}
