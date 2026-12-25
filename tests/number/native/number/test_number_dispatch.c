/**
 * @file test_number_dispatch.c
 * @brief Verify the representation registry, primitive wiring and invalid-handle rejection.
 *
 * These stateful tests compare public dispatch with the registered integer primitives
 * without exposing an integer layout. Registry, invalid-input, borrowed-view and capture
 * families are registered with MARS's shared sequential harness. Independent differential
 * suites retain broad numerical and alias coverage.
 */
#include <stddef.h>
#include <stdint.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core_internal.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch_internal.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#include "test_harness.h"

typedef bool (*binary_t)(const number_t *, const number_t *, number_t *);

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static void equal_long(const number_t *value, long expected)
{
    number_t reference = num_create_from_long(expected), difference = num_new();
    TEST_ASSERT_TRUE(num_is_valid(reference) && num_is_valid(difference), "representation invariant");
    TEST_ASSERT_TRUE(num_sub_into(value, &reference, &difference), "representation invariant");
    TEST_ASSERT_TRUE(num_sign_of(&difference) == 0, "representation invariant");
    num_destroy(&difference);
    num_destroy(&reference);
}

static void check_registry(void)
{
    const number_backend_t *integer = num_backend_for_kind(NUMBER_INTEGER);
    TEST_ASSERT_TRUE(integer == &number_numz_backend && integer->kind == NUMBER_INTEGER && integer->exact,
        "representation invariant");
    TEST_ASSERT_TRUE(integer->create && integer->from_long && integer->from_string && integer->clone && integer->destroy,
        "representation invariant");
    TEST_ASSERT_TRUE(integer->set_long && integer->copy && integer->sign && integer->binary[NUMBER_ADD] &&
            integer->binary[NUMBER_SUBTRACT] && integer->binary[NUMBER_MULTIPLY], "representation invariant");
    TEST_ASSERT_TRUE(integer->binary[NUMBER_GCD] && integer->divmod && integer->to_text, "representation invariant");
    for (unsigned kind = 0; kind <= NUMBER_KIND_COUNT; ++kind)
        TEST_ASSERT_TRUE((num_backend_for_kind((number_kind_t)kind) != NULL) ==
                (kind >= NUMBER_INTEGER && kind <= NUMBER_COMPLEX), "representation invariant");
    TEST_ASSERT_TRUE(!num_backend_for_kind((number_kind_t)-1), "representation invariant");
    number_t values[] = {integer->create(), integer->from_long(-19), integer->from_string("18446744073709551616")};
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        TEST_ASSERT_TRUE(num_backend_of(&values[i]) == integer, "representation invariant");
        number_t copy = num_clone(values[i]);
        TEST_ASSERT_TRUE(num_backend_of(&copy) == integer && num_payload(&copy) != num_payload(&values[i]),
            "representation invariant");
        num_destroy(&copy);
        TEST_ASSERT_TRUE(!num_backend_of(&copy) && !num_payload(&copy), "representation invariant");
        num_destroy(&values[i]);
        num_destroy(&values[i]);
        TEST_ASSERT_TRUE(!num_is_valid(values[i]), "representation invariant");
    }
}

static void check_primitive_wiring(void)
{
    const number_backend_t *backend = num_backend_for_kind(NUMBER_INTEGER);
    number_t left = backend->from_long(-7), right = backend->from_long(3);
    number_t result = backend->create(), remainder = backend->create();
    TEST_ASSERT_TRUE(backend->binary[NUMBER_ADD](num_payload(&left), num_payload(&right), num_payload(&result)),
        "representation invariant");
    equal_long(&result, -4);
    TEST_ASSERT_TRUE(num_add_into(&left, &right, &result), "representation invariant");
    equal_long(&result, -4);
    TEST_ASSERT_TRUE(backend->binary[NUMBER_SUBTRACT](num_payload(&left), num_payload(&right), num_payload(&result)),
        "representation invariant");
    equal_long(&result, -10);
    TEST_ASSERT_TRUE(num_sub_into(&left, &right, &result), "representation invariant");
    equal_long(&result, -10);
    TEST_ASSERT_TRUE(backend->binary[NUMBER_MULTIPLY](num_payload(&left), num_payload(&right), num_payload(&result)),
        "representation invariant");
    equal_long(&result, -21);
    TEST_ASSERT_TRUE(num_mul_into(&left, &right, &result), "representation invariant");
    equal_long(&result, -21);
    TEST_ASSERT_TRUE(backend->binary[NUMBER_GCD](num_payload(&left), num_payload(&right), num_payload(&result)),
        "representation invariant");
    equal_long(&result, 1);
    TEST_ASSERT_TRUE(num_gcd_into(&left, &right, &result), "representation invariant");
    equal_long(&result, 1);
    TEST_ASSERT_TRUE(backend->divmod(num_payload(&left), num_payload(&right),
                            num_payload(&result), num_payload(&remainder)), "representation invariant");
    equal_long(&result, -2);
    equal_long(&remainder, -1);
    TEST_ASSERT_TRUE(num_divmod_into(&left, &right, &result, &remainder), "representation invariant");
    equal_long(&result, -2);
    equal_long(&remainder, -1);
    TEST_ASSERT_TRUE(num_copy(&result, &left), "representation invariant");
    equal_long(&result, -7);
    TEST_ASSERT_TRUE(num_set_long_into(&result, 11), "representation invariant");
    equal_long(&result, 11);
    num_destroy(&remainder);
    num_destroy(&result);
    num_destroy(&right);
    num_destroy(&left);
}

static void check_invalid_arguments(void)
{
    const binary_t operations[] = {num_add_into, num_sub_into, num_mul_into, num_gcd_into};
    const number_backend_t *backend = num_backend_for_kind(NUMBER_INTEGER);
    number_t left = backend->from_long(7), right = backend->from_long(3);
    number_t result = backend->from_long(11), remainder = backend->from_long(13), invalid = {0};
    for (size_t form = 0; form < 2; ++form) {
        number_t *bad = form ? &invalid : NULL;
        for (size_t mask = 1; mask < 8; ++mask) {
            for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
                TEST_ASSERT_TRUE(!operations[op](mask & 1 ? bad : &left, mask & 2 ? bad : &right,
                                         mask & 4 ? bad : &result), "representation invariant");
                equal_long(&result, 11);
                equal_long(&left, 7);
                equal_long(&right, 3);
            }
        }
        for (size_t mask = 1; mask < 16; ++mask) {
            TEST_ASSERT_TRUE(!num_divmod_into(mask & 1 ? bad : &left, mask & 2 ? bad : &right,
                                    mask & 4 ? bad : &result, mask & 8 ? bad : &remainder), "representation invariant");
            equal_long(&result, 11);
            equal_long(&remainder, 13);
        }
        TEST_ASSERT_TRUE(!num_copy(&result, bad) && !num_copy(bad, &left), "representation invariant");
        TEST_ASSERT_TRUE(!num_copy(bad, bad), "representation invariant");
        TEST_ASSERT_TRUE(!num_set_long_into(bad, 99) && num_sign_of(bad) == 0, "representation invariant");
        TEST_ASSERT_TRUE(!num_set_words(bad, NULL, 0, false), "representation invariant");
        TEST_ASSERT_TRUE(num_word_count(bad) == 0 && num_word(bad, 99) == 0, "representation invariant");
        equal_long(&result, 11);
    }
    number_t zero = num_new();
    TEST_ASSERT_TRUE(!num_divmod_into(&left, &zero, &result, &remainder), "representation invariant");
    equal_long(&result, 11);
    equal_long(&remainder, 13);
    number_t alias = result;
    TEST_ASSERT_TRUE(!num_divmod_into(&left, &right, &result, &alias), "representation invariant");
    equal_long(&result, 11);
    num_destroy(&zero);
    num_destroy(&remainder);
    num_destroy(&result);
    num_destroy(&right);
    num_destroy(&left);
}

/* General constructors choose the smallest row; this fixture deliberately retains the requested row. */
static number_t row_value(const number_backend_t *backend, unsigned value)
{
    return backend->primitive ? backend->from_bits(value) : backend->from_long(value);
}

/* Every concrete method owns zero rejection, including all mixed input/output rows. */
static void check_zero_division_rows(void)
{
    for (unsigned a = NUMBER_INTEGER; a <= NUMBER_I128; ++a) {
        const number_backend_t *left_backend = num_backend_for_kind((number_kind_t)a);
        number_t left = row_value(left_backend, 7), zero = row_value(left_backend, 0);
        number_t q = row_value(left_backend, 11), r = row_value(left_backend, 13);
        TEST_ASSERT_TRUE(num_is_valid(left) && num_is_valid(zero) && num_is_valid(q) && num_is_valid(r),
            "representation invariant");
        TEST_ASSERT_TRUE(!left_backend->divmod(num_payload(&left), num_payload(&zero),
                                      num_payload(&q), num_payload(&r)), "representation invariant");
        equal_long(&q, 11);
        equal_long(&r, 13);
        num_destroy(&q);
        num_destroy(&r);
        num_destroy(&zero);
        for (unsigned b = NUMBER_INTEGER; b <= NUMBER_I128; ++b) {
            const number_backend_t *right_backend = num_backend_for_kind((number_kind_t)b);
            zero = row_value(right_backend, 0);
            TEST_ASSERT_TRUE(num_is_valid(zero), "representation invariant");
            for (unsigned qi = NUMBER_INTEGER; qi <= NUMBER_I128; ++qi) {
                const number_backend_t *q_backend = num_backend_for_kind((number_kind_t)qi);
                for (unsigned ri = NUMBER_INTEGER; ri <= NUMBER_I128; ++ri) {
                    const number_backend_t *r_backend = num_backend_for_kind((number_kind_t)ri);
                    q = row_value(q_backend, 11);
                    r = row_value(r_backend, 13);
                    TEST_ASSERT_TRUE(num_is_valid(q) && num_is_valid(r), "representation invariant");
                    TEST_ASSERT_TRUE(!num_divmod_into(&left, &zero, &q, &r), "representation invariant");
                    TEST_ASSERT_TRUE(num_backend_of(&q) == q_backend && num_backend_of(&r) == r_backend,
                        "representation invariant");
                    equal_long(&q, 11);
                    equal_long(&r, 13);
                    num_destroy(&q);
                    num_destroy(&r);
                }
            }
            equal_long(&zero, 0);
            num_destroy(&zero);
        }
        equal_long(&left, 7);
        num_destroy(&left);
    }
}

/* Views remain independently stable when their owners share a representation or the same handle. */
static void check_borrowed_views(void)
{
    number_t invalid = {0};
    number_integer_view_t first, second;
    TEST_ASSERT_TRUE(!num_integer_borrow(NULL, &first), "representation invariant");
    TEST_ASSERT_TRUE(!num_integer_borrow(&invalid, &first), "representation invariant");
    for (unsigned kind = NUMBER_INTEGER; kind <= NUMBER_I128; ++kind) {
        const number_backend_t *backend = num_backend_for_kind((number_kind_t)kind);
        TEST_ASSERT_TRUE(backend->complement && backend->shift_left && backend->shift_right, "representation invariant");
        number_t left = backend->from_long(127), right = backend->from_long(33);
        TEST_ASSERT_TRUE(num_is_valid(left) && num_is_valid(right), "representation invariant");
        TEST_ASSERT_TRUE(num_integer_borrow_pair(&left, &right, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.count == 1 && second.count == 1 && !first.negative && !second.negative,
            "representation invariant");
        TEST_ASSERT_TRUE(first.words[0] == 127 && second.words[0] == 33, "representation invariant");
        TEST_ASSERT_TRUE(num_integer_borrow_pair(&left, &left, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.words[0] == 127 && second.words[0] == 127, "representation invariant");
        TEST_ASSERT_TRUE(!num_integer_borrow_pair(&left, &right, &first, &first), "representation invariant");
        TEST_ASSERT_TRUE(!num_integer_borrow_pair(NULL, &right, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(!num_integer_borrow_pair(&left, &invalid, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(!num_integer_borrow_pair(&left, &right, NULL, &second), "representation invariant");
        TEST_ASSERT_TRUE(num_integer_borrow(&left, &first), "representation invariant");
        TEST_ASSERT_TRUE(num_integer_borrow(&right, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.words[0] == 127 && second.words[0] == 33, "representation invariant");
        if (!backend->primitive || backend->primitive_signed) {
            number_t negative = backend->from_long(-127);
            TEST_ASSERT_TRUE(num_integer_borrow(&negative, &first), "representation invariant");
            TEST_ASSERT_TRUE(first.count == 1 && first.negative && first.words[0] == 127, "representation invariant");
            num_destroy(&negative);
        }
        num_destroy(&left);
        num_destroy(&right);
    }
    const char *large[] = {"340282366920938463463374607431768211455",
                           "-170141183460469231731687303715884105728",
                           "680564733841876926926749214863536422912"};
    for (size_t i = 0; i < sizeof(large) / sizeof(*large); ++i) {
        number_t value = num_create_from_string(large[i]);
        TEST_ASSERT_TRUE(num_integer_borrow_pair(&value, &value, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.count == num_word_count(&value) && first.count == second.count, "representation invariant");
        TEST_ASSERT_TRUE(first.negative == (large[i][0] == '-') && first.negative == second.negative, "representation invariant");
        for (size_t word = 0; word < first.count; ++word)
            TEST_ASSERT_TRUE(first.words[word] == num_word(&value, word) && first.words[word] == second.words[word],
                "representation invariant");
        num_destroy(&value);
    }
}

/* Check representation routing before the extensive integer differential suites. */
/* Every unsigned boundary must retain the same canonical type and exact bits as the general constructor. */
static void check_unsigned_capture(void)
{
    for (unsigned bit = 0; bit < 64; ++bit) {
        uint64_t centre = UINT64_C(1) << bit;
        const uint64_t candidates[] = {centre - 1, centre, centre + 1, UINT64_MAX};
        for (size_t i = 0; i < sizeof(candidates) / sizeof(*candidates); ++i) {
            number_t word = num_integer_from_u64(candidates[i]);
            number_t general = num_integer_from_u128(candidates[i], false);
            TEST_ASSERT_TRUE(num_is_valid(word) && num_is_valid(general), "representation invariant");
            TEST_ASSERT_TRUE(num_backend_of(&word) == num_backend_of(&general), "representation invariant");
            number_kind_t expected = candidates[i] <= UINT16_MAX ? NUMBER_U16 :
                                      candidates[i] <= UINT32_MAX ? NUMBER_U32 : NUMBER_U64;
            TEST_ASSERT_TRUE(num_backend_of(&word)->kind == expected, "representation invariant");
            TEST_ASSERT_TRUE(num_eq(word, general), "representation invariant");
            TEST_ASSERT_TRUE(num_word(&word, 0) == candidates[i] && num_word(&word, 1) == 0, "representation invariant");
            TEST_ASSERT_TRUE(num_sign(word) == (candidates[i] != 0), "representation invariant");
            num_destroy(&word);
            num_destroy(&general);
        }
    }
}

/* Native pair captures retain canonical signed/unsigned types and both exact magnitude words. */
static void check_pair_capture(void)
{
    for (unsigned bit = 0; bit < 128; ++bit) {
        unsigned __int128 base = (unsigned __int128)1 << bit;
        const unsigned __int128 candidates[] = {base - 1, base, base + 1, ~(unsigned __int128)0};
        for (size_t i = 0; i < sizeof(candidates) / sizeof(*candidates); ++i) {
            unsigned __int128 magnitude = candidates[i];
            number_t value = num_integer_from_negative_u128(magnitude);
            number_t general = num_integer_from_u128(magnitude, true);
            TEST_ASSERT_TRUE(num_is_valid(value) && num_eq(value, general), "representation invariant");
            TEST_ASSERT_TRUE(num_backend_of(&value) == num_backend_of(&general), "representation invariant");
            TEST_ASSERT_TRUE(num_sign(value) == (magnitude ? -1 : 0), "representation invariant");
            TEST_ASSERT_TRUE(num_word_count(&value) == (magnitude >> 64 ? 2 : magnitude != 0), "representation invariant");
            TEST_ASSERT_TRUE(num_word(&value, 0) == (uint64_t)magnitude, "representation invariant");
            TEST_ASSERT_TRUE(num_word(&value, 1) == (uint64_t)(magnitude >> 64), "representation invariant");
            num_destroy(&value);
            num_destroy(&general);
            number_t positive = num_integer_from_u128(magnitude, false);
            number_kind_t kind = magnitude <= UINT16_MAX ? NUMBER_U16 :
                                    magnitude <= UINT32_MAX ? NUMBER_U32 :
                                    magnitude <= UINT64_MAX ? NUMBER_U64 : NUMBER_U128;
            TEST_ASSERT_TRUE(num_is_valid(positive) && num_backend_of(&positive)->kind == kind, "representation invariant");
            TEST_ASSERT_TRUE(num_sign(positive) == (magnitude != 0), "representation invariant");
            TEST_ASSERT_TRUE(num_word_count(&positive) == (magnitude >> 64 ? 2 : magnitude != 0), "representation invariant");
            TEST_ASSERT_TRUE(num_word(&positive, 0) == (uint64_t)magnitude, "representation invariant");
            TEST_ASSERT_TRUE(num_word(&positive, 1) == (uint64_t)(magnitude >> 64), "representation invariant");
            num_destroy(&positive);
        }
    }
}

/* Retain the registry, concrete operation, failure and borrowed-lifetime checks. */
int tests_main(void)
{
    TEST_SECTION("Number representation dispatch");
    TEST_RUN_IN_GROUP(check_registry, tests, "number,dispatch,registry");
    TEST_RUN_IN_GROUP(check_primitive_wiring, tests, "number,dispatch,arithmetic");
    TEST_RUN_IN_GROUP(check_invalid_arguments, tests, "number,dispatch,invalid");
    TEST_RUN_IN_GROUP(check_zero_division_rows, tests, "number,dispatch,division");
    TEST_RUN_IN_GROUP(check_borrowed_views, tests, "number,dispatch,lifetime");
    TEST_RUN_IN_GROUP(check_unsigned_capture, tests, "number,dispatch,capture");
    TEST_RUN_IN_GROUP(check_pair_capture, tests, "number,dispatch,capture");
    return TEST_EXIT_CODE();
}
