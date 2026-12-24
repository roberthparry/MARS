/**
 * @file test_number2_dispatch.c
 * @brief Verify the representation registry, primitive wiring and invalid-handle rejection.
 *
 * These stateful tests compare public dispatch with the registered integer primitives
 * without exposing an integer layout. Registry, invalid-input, borrowed-view and capture
 * families are registered with MARS's shared sequential harness. Independent differential
 * suites retain broad numerical and alias coverage.
 */
#include <stddef.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#include "test_harness.h"

typedef bool (*binary_t)(const number2_t *, const number2_t *, number2_t *);

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static void equal_long(const number2_t *value, long expected)
{
    number2_t reference = num2_create_from_long(expected), difference = num2_new();
    TEST_ASSERT_TRUE(num2_is_valid(reference) && num2_is_valid(difference), "representation invariant");
    TEST_ASSERT_TRUE(num2_sub_into(value, &reference, &difference), "representation invariant");
    TEST_ASSERT_TRUE(num2_sign_of(&difference) == 0, "representation invariant");
    num2_destroy(&difference);
    num2_destroy(&reference);
}

static void check_registry(void)
{
    const number2_backend_t *integer = num2_backend_for_kind(NUMBER2_INTEGER);
    TEST_ASSERT_TRUE(integer == &number2_numz_backend && integer->kind == NUMBER2_INTEGER && integer->exact,
        "representation invariant");
    TEST_ASSERT_TRUE(integer->create && integer->from_long && integer->from_string && integer->clone && integer->destroy,
        "representation invariant");
    TEST_ASSERT_TRUE(integer->set_long && integer->copy && integer->sign && integer->binary[NUMBER2_ADD] &&
            integer->binary[NUMBER2_SUBTRACT] && integer->binary[NUMBER2_MULTIPLY], "representation invariant");
    TEST_ASSERT_TRUE(integer->binary[NUMBER2_GCD] && integer->divmod && integer->to_text, "representation invariant");
    for (unsigned kind = 0; kind <= NUMBER2_KIND_COUNT; ++kind)
        TEST_ASSERT_TRUE((num2_backend_for_kind((number2_kind_t)kind) != NULL) ==
                (kind >= NUMBER2_INTEGER && kind <= NUMBER2_COMPLEX), "representation invariant");
    TEST_ASSERT_TRUE(!num2_backend_for_kind((number2_kind_t)-1), "representation invariant");
    number2_t values[] = {integer->create(), integer->from_long(-19), integer->from_string("18446744073709551616")};
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        TEST_ASSERT_TRUE(num2_backend_of(&values[i]) == integer, "representation invariant");
        number2_t copy = num2_clone(values[i]);
        TEST_ASSERT_TRUE(num2_backend_of(&copy) == integer && num2_payload(&copy) != num2_payload(&values[i]),
            "representation invariant");
        num2_destroy(&copy);
        TEST_ASSERT_TRUE(!num2_backend_of(&copy) && !num2_payload(&copy), "representation invariant");
        num2_destroy(&values[i]);
        num2_destroy(&values[i]);
        TEST_ASSERT_TRUE(!num2_is_valid(values[i]), "representation invariant");
    }
}

static void check_primitive_wiring(void)
{
    const number2_backend_t *backend = num2_backend_for_kind(NUMBER2_INTEGER);
    number2_t left = backend->from_long(-7), right = backend->from_long(3);
    number2_t result = backend->create(), remainder = backend->create();
    TEST_ASSERT_TRUE(backend->binary[NUMBER2_ADD](num2_payload(&left), num2_payload(&right), num2_payload(&result)),
        "representation invariant");
    equal_long(&result, -4);
    TEST_ASSERT_TRUE(num2_add_into(&left, &right, &result), "representation invariant");
    equal_long(&result, -4);
    TEST_ASSERT_TRUE(backend->binary[NUMBER2_SUBTRACT](num2_payload(&left), num2_payload(&right), num2_payload(&result)),
        "representation invariant");
    equal_long(&result, -10);
    TEST_ASSERT_TRUE(num2_sub_into(&left, &right, &result), "representation invariant");
    equal_long(&result, -10);
    TEST_ASSERT_TRUE(backend->binary[NUMBER2_MULTIPLY](num2_payload(&left), num2_payload(&right), num2_payload(&result)),
        "representation invariant");
    equal_long(&result, -21);
    TEST_ASSERT_TRUE(num2_mul_into(&left, &right, &result), "representation invariant");
    equal_long(&result, -21);
    TEST_ASSERT_TRUE(backend->binary[NUMBER2_GCD](num2_payload(&left), num2_payload(&right), num2_payload(&result)),
        "representation invariant");
    equal_long(&result, 1);
    TEST_ASSERT_TRUE(num2_gcd_into(&left, &right, &result), "representation invariant");
    equal_long(&result, 1);
    TEST_ASSERT_TRUE(backend->divmod(num2_payload(&left), num2_payload(&right),
                            num2_payload(&result), num2_payload(&remainder)), "representation invariant");
    equal_long(&result, -2);
    equal_long(&remainder, -1);
    TEST_ASSERT_TRUE(num2_divmod_into(&left, &right, &result, &remainder), "representation invariant");
    equal_long(&result, -2);
    equal_long(&remainder, -1);
    TEST_ASSERT_TRUE(num2_copy(&result, &left), "representation invariant");
    equal_long(&result, -7);
    TEST_ASSERT_TRUE(num2_set_long_into(&result, 11), "representation invariant");
    equal_long(&result, 11);
    num2_destroy(&remainder);
    num2_destroy(&result);
    num2_destroy(&right);
    num2_destroy(&left);
}

static void check_invalid_arguments(void)
{
    const binary_t operations[] = {num2_add_into, num2_sub_into, num2_mul_into, num2_gcd_into};
    const number2_backend_t *backend = num2_backend_for_kind(NUMBER2_INTEGER);
    number2_t left = backend->from_long(7), right = backend->from_long(3);
    number2_t result = backend->from_long(11), remainder = backend->from_long(13), invalid = {0};
    for (size_t form = 0; form < 2; ++form) {
        number2_t *bad = form ? &invalid : NULL;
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
            TEST_ASSERT_TRUE(!num2_divmod_into(mask & 1 ? bad : &left, mask & 2 ? bad : &right,
                                    mask & 4 ? bad : &result, mask & 8 ? bad : &remainder), "representation invariant");
            equal_long(&result, 11);
            equal_long(&remainder, 13);
        }
        TEST_ASSERT_TRUE(!num2_copy(&result, bad) && !num2_copy(bad, &left), "representation invariant");
        TEST_ASSERT_TRUE(!num2_copy(bad, bad), "representation invariant");
        TEST_ASSERT_TRUE(!num2_set_long_into(bad, 99) && num2_sign_of(bad) == 0, "representation invariant");
        TEST_ASSERT_TRUE(!num2_set_words(bad, NULL, 0, false), "representation invariant");
        TEST_ASSERT_TRUE(num2_word_count(bad) == 0 && num2_word(bad, 99) == 0, "representation invariant");
        equal_long(&result, 11);
    }
    number2_t zero = num2_new();
    TEST_ASSERT_TRUE(!num2_divmod_into(&left, &zero, &result, &remainder), "representation invariant");
    equal_long(&result, 11);
    equal_long(&remainder, 13);
    number2_t alias = result;
    TEST_ASSERT_TRUE(!num2_divmod_into(&left, &right, &result, &alias), "representation invariant");
    equal_long(&result, 11);
    num2_destroy(&zero);
    num2_destroy(&remainder);
    num2_destroy(&result);
    num2_destroy(&right);
    num2_destroy(&left);
}

/* General constructors choose the smallest row; this fixture deliberately retains the requested row. */
static number2_t row_value(const number2_backend_t *backend, unsigned value)
{
    return backend->primitive ? backend->from_bits(value) : backend->from_long(value);
}

/* Every concrete method owns zero rejection, including all mixed input/output rows. */
static void check_zero_division_rows(void)
{
    for (unsigned a = NUMBER2_INTEGER; a <= NUMBER2_I128; ++a) {
        const number2_backend_t *left_backend = num2_backend_for_kind((number2_kind_t)a);
        number2_t left = row_value(left_backend, 7), zero = row_value(left_backend, 0);
        number2_t q = row_value(left_backend, 11), r = row_value(left_backend, 13);
        TEST_ASSERT_TRUE(num2_is_valid(left) && num2_is_valid(zero) && num2_is_valid(q) && num2_is_valid(r),
            "representation invariant");
        TEST_ASSERT_TRUE(!left_backend->divmod(num2_payload(&left), num2_payload(&zero),
                                      num2_payload(&q), num2_payload(&r)), "representation invariant");
        equal_long(&q, 11);
        equal_long(&r, 13);
        num2_destroy(&q);
        num2_destroy(&r);
        num2_destroy(&zero);
        for (unsigned b = NUMBER2_INTEGER; b <= NUMBER2_I128; ++b) {
            const number2_backend_t *right_backend = num2_backend_for_kind((number2_kind_t)b);
            zero = row_value(right_backend, 0);
            TEST_ASSERT_TRUE(num2_is_valid(zero), "representation invariant");
            for (unsigned qi = NUMBER2_INTEGER; qi <= NUMBER2_I128; ++qi) {
                const number2_backend_t *q_backend = num2_backend_for_kind((number2_kind_t)qi);
                for (unsigned ri = NUMBER2_INTEGER; ri <= NUMBER2_I128; ++ri) {
                    const number2_backend_t *r_backend = num2_backend_for_kind((number2_kind_t)ri);
                    q = row_value(q_backend, 11);
                    r = row_value(r_backend, 13);
                    TEST_ASSERT_TRUE(num2_is_valid(q) && num2_is_valid(r), "representation invariant");
                    TEST_ASSERT_TRUE(!num2_divmod_into(&left, &zero, &q, &r), "representation invariant");
                    TEST_ASSERT_TRUE(num2_backend_of(&q) == q_backend && num2_backend_of(&r) == r_backend,
                        "representation invariant");
                    equal_long(&q, 11);
                    equal_long(&r, 13);
                    num2_destroy(&q);
                    num2_destroy(&r);
                }
            }
            equal_long(&zero, 0);
            num2_destroy(&zero);
        }
        equal_long(&left, 7);
        num2_destroy(&left);
    }
}

/* Views remain independently stable when their owners share a representation or the same handle. */
static void check_borrowed_views(void)
{
    number2_t invalid = {0};
    number2_integer_view_t first, second;
    TEST_ASSERT_TRUE(!num2_integer_borrow(NULL, &first), "representation invariant");
    TEST_ASSERT_TRUE(!num2_integer_borrow(&invalid, &first), "representation invariant");
    for (unsigned kind = NUMBER2_INTEGER; kind <= NUMBER2_I128; ++kind) {
        const number2_backend_t *backend = num2_backend_for_kind((number2_kind_t)kind);
        TEST_ASSERT_TRUE(backend->complement && backend->shift_left && backend->shift_right, "representation invariant");
        number2_t left = backend->from_long(127), right = backend->from_long(33);
        TEST_ASSERT_TRUE(num2_is_valid(left) && num2_is_valid(right), "representation invariant");
        TEST_ASSERT_TRUE(num2_integer_borrow_pair(&left, &right, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.count == 1 && second.count == 1 && !first.negative && !second.negative,
            "representation invariant");
        TEST_ASSERT_TRUE(first.words[0] == 127 && second.words[0] == 33, "representation invariant");
        TEST_ASSERT_TRUE(num2_integer_borrow_pair(&left, &left, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.words[0] == 127 && second.words[0] == 127, "representation invariant");
        TEST_ASSERT_TRUE(!num2_integer_borrow_pair(&left, &right, &first, &first), "representation invariant");
        TEST_ASSERT_TRUE(!num2_integer_borrow_pair(NULL, &right, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(!num2_integer_borrow_pair(&left, &invalid, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(!num2_integer_borrow_pair(&left, &right, NULL, &second), "representation invariant");
        TEST_ASSERT_TRUE(num2_integer_borrow(&left, &first), "representation invariant");
        TEST_ASSERT_TRUE(num2_integer_borrow(&right, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.words[0] == 127 && second.words[0] == 33, "representation invariant");
        if (!backend->primitive || backend->primitive_signed) {
            number2_t negative = backend->from_long(-127);
            TEST_ASSERT_TRUE(num2_integer_borrow(&negative, &first), "representation invariant");
            TEST_ASSERT_TRUE(first.count == 1 && first.negative && first.words[0] == 127, "representation invariant");
            num2_destroy(&negative);
        }
        num2_destroy(&left);
        num2_destroy(&right);
    }
    const char *large[] = {"340282366920938463463374607431768211455",
                           "-170141183460469231731687303715884105728",
                           "680564733841876926926749214863536422912"};
    for (size_t i = 0; i < sizeof(large) / sizeof(*large); ++i) {
        number2_t value = num2_create_from_string(large[i]);
        TEST_ASSERT_TRUE(num2_integer_borrow_pair(&value, &value, &first, &second), "representation invariant");
        TEST_ASSERT_TRUE(first.count == num2_word_count(&value) && first.count == second.count, "representation invariant");
        TEST_ASSERT_TRUE(first.negative == (large[i][0] == '-') && first.negative == second.negative, "representation invariant");
        for (size_t word = 0; word < first.count; ++word)
            TEST_ASSERT_TRUE(first.words[word] == num2_word(&value, word) && first.words[word] == second.words[word],
                "representation invariant");
        num2_destroy(&value);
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
            number2_t word = num2_integer_from_u64(candidates[i]);
            number2_t general = num2_integer_from_u128(candidates[i], false);
            TEST_ASSERT_TRUE(num2_is_valid(word) && num2_is_valid(general), "representation invariant");
            TEST_ASSERT_TRUE(num2_backend_of(&word) == num2_backend_of(&general), "representation invariant");
            number2_kind_t expected = candidates[i] <= UINT16_MAX ? NUMBER2_U16 :
                                      candidates[i] <= UINT32_MAX ? NUMBER2_U32 : NUMBER2_U64;
            TEST_ASSERT_TRUE(num2_backend_of(&word)->kind == expected, "representation invariant");
            TEST_ASSERT_TRUE(num2_eq(word, general), "representation invariant");
            TEST_ASSERT_TRUE(num2_word(&word, 0) == candidates[i] && num2_word(&word, 1) == 0, "representation invariant");
            TEST_ASSERT_TRUE(num2_sign(word) == (candidates[i] != 0), "representation invariant");
            num2_destroy(&word);
            num2_destroy(&general);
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
            number2_t value = num2_integer_from_negative_u128(magnitude);
            number2_t general = num2_integer_from_u128(magnitude, true);
            TEST_ASSERT_TRUE(num2_is_valid(value) && num2_eq(value, general), "representation invariant");
            TEST_ASSERT_TRUE(num2_backend_of(&value) == num2_backend_of(&general), "representation invariant");
            TEST_ASSERT_TRUE(num2_sign(value) == (magnitude ? -1 : 0), "representation invariant");
            TEST_ASSERT_TRUE(num2_word_count(&value) == (magnitude >> 64 ? 2 : magnitude != 0), "representation invariant");
            TEST_ASSERT_TRUE(num2_word(&value, 0) == (uint64_t)magnitude, "representation invariant");
            TEST_ASSERT_TRUE(num2_word(&value, 1) == (uint64_t)(magnitude >> 64), "representation invariant");
            num2_destroy(&value);
            num2_destroy(&general);
            number2_t positive = num2_integer_from_u128(magnitude, false);
            number2_kind_t kind = magnitude <= UINT16_MAX ? NUMBER2_U16 :
                                    magnitude <= UINT32_MAX ? NUMBER2_U32 :
                                    magnitude <= UINT64_MAX ? NUMBER2_U64 : NUMBER2_U128;
            TEST_ASSERT_TRUE(num2_is_valid(positive) && num2_backend_of(&positive)->kind == kind, "representation invariant");
            TEST_ASSERT_TRUE(num2_sign(positive) == (magnitude != 0), "representation invariant");
            TEST_ASSERT_TRUE(num2_word_count(&positive) == (magnitude >> 64 ? 2 : magnitude != 0), "representation invariant");
            TEST_ASSERT_TRUE(num2_word(&positive, 0) == (uint64_t)magnitude, "representation invariant");
            TEST_ASSERT_TRUE(num2_word(&positive, 1) == (uint64_t)(magnitude >> 64), "representation invariant");
            num2_destroy(&positive);
        }
    }
}

/* Retain the registry, concrete operation, failure and borrowed-lifetime checks. */
int tests_main(void)
{
    TEST_SECTION("Number2 representation dispatch");
    TEST_RUN_IN_GROUP(check_registry, tests, "number2,dispatch,registry");
    TEST_RUN_IN_GROUP(check_primitive_wiring, tests, "number2,dispatch,arithmetic");
    TEST_RUN_IN_GROUP(check_invalid_arguments, tests, "number2,dispatch,invalid");
    TEST_RUN_IN_GROUP(check_zero_division_rows, tests, "number2,dispatch,division");
    TEST_RUN_IN_GROUP(check_borrowed_views, tests, "number2,dispatch,lifetime");
    TEST_RUN_IN_GROUP(check_unsigned_capture, tests, "number2,dispatch,capture");
    TEST_RUN_IN_GROUP(check_pair_capture, tests, "number2,dispatch,capture");
    return TEST_EXIT_CODE();
}
