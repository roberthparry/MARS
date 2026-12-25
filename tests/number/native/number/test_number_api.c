/**
 * @file test_number_api.c
 * @brief Exercise the by-value numerical API solely through its public header.
 *
 * Check exact construction, independent ownership, zero-success setter/divmod conventions,
 * arithmetic signatures, mathematical integrality and output/input aliases. Native integer arithmetic supplies small
 * independent expectations; powers of ten exercise the decimal parser across word boundaries.
 * The shared MARS harness registers each public-API family and supplies assertions,
 * semantic validity checking and case reporting. Its independent core keeps this
 * executable free of private numerical headers and external numerical libraries.
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

typedef number_t (*binary_t)(const number_t, const number_t);

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static int exact_equal(const void *actual, const void *expected, void *context)
{
    (void)context;
    number_t left = *(const number_t *)actual, right = *(const number_t *)expected;
    number_t difference = num_sub(left, right);
    bool matches = num_is_valid(difference) && num_sign(difference) == 0;
    num_destroy(&difference);
    return matches;
}

static int exact_format(const void *value, test_text_t *output, void *context)
{
    (void)context;
    char *text = num_to_c_string(*(const number_t *)value);
    int status = text ? test_text_append_cstr(output, text) : -1;
    free(text);
    return status;
}

static const test_validity_contract_t exact_contract = {"number-exact", exact_equal, exact_format, NULL};

static bool setup_public_api(void)
{
    test_register_validity_checker("number-exact", &exact_contract);
    return TEST_REQUIRE_VALIDITY_CHECKER("number-exact");
}

TEST_SUITE_SETUP(setup_public_api);

static void equal(number_t left, number_t right)
{
    TEST_ASSERT_VALID_NAMED("number-exact", &left, &right);
}

static void replace(number_t *destination, number_t result)
{
    TEST_ASSERT_TRUE(num_is_valid(result), "arithmetic returns an owning value");
    num_destroy(destination);
    *destination = result;
}

static void check_long(long value)
{
    char text[64];
    TEST_ASSERT_TRUE(snprintf(text, sizeof(text), "%ld", value) > 0, "form independent native decimal expectation");
    number_t native = num_create_from_long(value), parsed = num_create_from_string(text);
    TEST_ASSERT_TRUE(num_is_valid(native) && num_is_valid(parsed), "construct signed long through both APIs");
    TEST_ASSERT_TRUE(num_sign(native) == (value > 0) - (value < 0), "preserve native sign");
    equal(native, parsed);
    number_t copy = num_clone(native);
    TEST_ASSERT_TRUE(num_is_valid(copy), "clone native value");
    num_destroy(&native);
    TEST_ASSERT_TRUE(!num_is_valid(native), "destroy resets the handle");
    equal(copy, parsed);
    TEST_ASSERT_TRUE(num_set_long(&copy, value == LONG_MAX ? LONG_MIN : value + 1) == 0, "setter returns zero on success");
    num_destroy(&copy);
    num_destroy(&parsed);
    num_destroy(&native);
}

static void check_decimal_boundaries(void)
{
    number_t power = num_create_from_long(1), ten = num_create_from_long(10);
    TEST_ASSERT_TRUE(num_is_valid(power) && num_is_valid(ten), "construct power sequence");
    char text[162] = "1";
    for (size_t digits = 1; digits <= 160; ++digits) {
        number_t parsed = num_create_from_string(text);
        TEST_ASSERT_TRUE(num_is_valid(parsed), "parse across native-word chunk boundaries");
        equal(power, parsed);
        num_destroy(&parsed);
        replace(&power, num_mul(power, ten));
        text[digits] = '0';
        text[digits + 1] = '\0';
    }
    num_destroy(&power);
    num_destroy(&ten);
    const char *invalid[] = {NULL, "", "+", "-", "1/0", "--1", "12x3"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
        number_t value = num_create_from_string(invalid[i]);
        TEST_ASSERT_TRUE(!num_is_valid(value), "reject unsupported numerical syntax");
        num_destroy(&value);
    }
    const char *spaced[] = {" 1", "1 "};
    for (size_t i = 0; i < sizeof(spaced) / sizeof(*spaced); ++i) {
        number_t value = num_create_from_string(spaced[i]);
        TEST_ASSERT_TRUE(num_is_valid(value) && num_eq(value, NUM_ONE),
                "the established text API accepts surrounding whitespace");
        num_destroy(&value);
    }
    const char *floating[] = {"1.0", "1e4"};
    const long expected_floating[] = {1, 10000};
    for (size_t i = 0; i < sizeof(floating) / sizeof(*floating); ++i) {
        number_t value = num_create_from_string(floating[i]), expected = num_create_from_long(expected_floating[i]);
        TEST_ASSERT_TRUE(num_is_valid(value) && !num_is_exact(value) && num_eq(value, expected) &&
                num_get_prec_bits(value) == num_get_default_prec_bits(),
                "decimal and scientific syntax use implemented floating storage");
        num_destroy(&value);
        num_destroy(&expected);
    }
    number_t zero = num_new(), signed_zero = num_create_from_string("-0000000000000000000000");
    number_t positive = num_create_from_string("+00019"), nineteen = num_create_from_long(19);
    equal(zero, signed_zero);
    equal(positive, nineteen);
    number_t half = num_create_from_string("1/2"), native_half = num_create_from_frac(1, 2);
    equal(half, native_half);
    num_destroy(&half);
    num_destroy(&native_half);
    num_destroy(&zero);
    num_destroy(&signed_zero);
    num_destroy(&positive);
    num_destroy(&nineteen);
}

static void check_integrality(void)
{
    size_t saved = num_get_default_prec_bits();
    const size_t precisions[] = {1, 7, 53, 106, 256, 1024, 4096};
    const double inputs[] = {0.0, -0.0, 1.0, -1.0, 1.5, -.5, 0x1p70, 0x1p-1000};
    const bool integral[] = {true, true, true, true, false, false, true, false};
    const number_t names[] = {NUM_PI, NUM_E, NUM_PHI, NUM_EULER_MASCHERONI, NUM_CATALAN};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        TEST_ASSERT_TRUE(!num_set_default_prec_bits(precisions[p]), "select predicate precision");
        number_t zero = num_create_from_double(-0.0), tiny = num_create_from_double(0x1p-1000);
        TEST_ASSERT_TRUE(!num_set_prec_bits(&zero, precisions[p]) && !num_set_prec_bits(&tiny, precisions[p]),
                "explicit floating predicate component precision");
        TEST_ASSERT_TRUE(num_is_valid(zero) && num_is_valid(tiny), "construct signed zero and small non-zero component");
        for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            number_t value = num_create_from_double(inputs[i]);
            TEST_ASSERT_TRUE(num_is_valid(value), "construct floating predicate source");
            TEST_ASSERT_TRUE(num_get_prec_bits(value) == 53 && !num_set_prec_bits(&value, precisions[p]),
                    "binary64 capture and explicit predicate working precision");
            bool expected = integral[i] || (i == 4 && precisions[p] == 1);
            errno = E2BIG;
            TEST_ASSERT_TRUE(num_is_integer(value) == expected && errno == E2BIG,
                    "floating integrality follows the stored dyadic without changing errno");
            TEST_ASSERT_TRUE(!num_is_exact(value) && num_get_prec_bits(value) == precisions[p],
                    "mathematical integrality does not change floating storage");
            number_t real = num_create_from_parts(value, zero), nonreal = num_create_from_parts(value, tiny);
            TEST_ASSERT_TRUE(num_is_valid(real) && num_is_valid(nonreal), "construct complex predicate sources");
            errno = E2BIG;
            TEST_ASSERT_TRUE(num_is_integer(real) == expected && !num_is_integer(nonreal) && errno == E2BIG,
                    "real-valued complex integrality never ignores a small imaginary component");
            TEST_ASSERT_TRUE(num_get_default_prec_bits() == precisions[p], "predicate leaves default precision unchanged");
            num_destroy(&real);
            num_destroy(&nonreal);
            num_destroy(&value);
        }
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i) {
            number_t snapshot = num_const_prec(names[i], precisions[p]);
            number_t real = num_create_from_parts(snapshot, zero), nonreal = num_create_from_parts(NUM_ONE, names[i]);
            TEST_ASSERT_TRUE(num_is_valid(snapshot) && num_is_valid(real) && num_is_valid(nonreal),
                    "capture named predicate sources");
            errno = E2BIG;
            TEST_ASSERT_TRUE(!num_is_integer(names[i]) && !num_is_integer(snapshot) &&
                    !num_is_integer(real) && !num_is_integer(nonreal) && errno == E2BIG,
                    "non-integral named identities survive low-precision integral snapshots");
            num_destroy(&snapshot);
            num_destroy(&real);
            num_destroy(&nonreal);
        }
        number_t integer = num_create_from_frac(6, 3), fraction = num_create_from_frac(3, 2);
        errno = E2BIG;
        TEST_ASSERT_TRUE(num_is_integer(integer) && !num_is_integer(fraction) && !num_is_integer((number_t){0}) &&
                errno == E2BIG, "exact and invalid predicate cases retain their previous contracts");
        number_t floating = num_create_from_double(3.0), modulus = num_create_from_long(5);
        number_t rejected[] = {num_mod(floating, modulus), num_lcm(floating, modulus), num_partition(floating)};
        for (size_t i = 0; i < sizeof(rejected) / sizeof(*rejected); ++i) {
            TEST_ASSERT_TRUE(!num_is_valid(rejected[i]), "integer-storage kernels do not reinterpret a floating payload");
            num_destroy(rejected + i);
        }
        number_t three = num_create_from_long(3), power = num_pow(fraction, three);
        number_t expected = num_create_from_frac(27, 8);
        TEST_ASSERT_TRUE(num_eq(power, expected), "exact power dispatch retains its storage-specific integer exponent");
        num_destroy(&three);
        num_destroy(&power);
        num_destroy(&expected);
        num_destroy(&floating);
        num_destroy(&modulus);
        num_destroy(&integer);
        num_destroy(&fraction);
        num_destroy(&zero);
        num_destroy(&tiny);
    }
    TEST_ASSERT_TRUE(!num_set_default_prec_bits(saved), "restore predicate precision policy");
}

static void check_arithmetic(void)
{
    const binary_t operations[] = {num_add, num_sub, num_mul, num_add_slow, num_sub_slow, num_mul_slow};
    for (long left = -24; left <= 24; ++left) {
        for (long right = -24; right <= 24; ++right) {
            number_t a = num_create_from_long(left), b = num_create_from_long(right);
            long expected[] = {left + right, left - right, left * right};
            for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
                number_t result = operations[op](a, b), want = num_create_from_long(expected[op % 3]);
                TEST_ASSERT_TRUE(num_is_valid(result), "by-value arithmetic returns valid independent storage");
                equal(result, want);
                TEST_ASSERT_TRUE(num_set_long(&result, 999) == 0, "mutate owned result independently");
                number_t original_a = num_create_from_long(left), original_b = num_create_from_long(right);
                equal(a, original_a);
                equal(b, original_b);
                num_destroy(&original_a);
                num_destroy(&original_b);
                num_destroy(&want);
                num_destroy_slow(&result);
            }
            num_destroy(&a);
            num_destroy(&b);
        }
    }
    number_t two = num_create_from_long(2), power = num_clone(two);
    for (size_t i = 0; i < 7; ++i)
        replace(&power, num_mul(power, power));
    number_t large = num_create_from_string("340282366920938463463374607431768211456");
    equal(power, large);
    num_destroy(&power);
    num_destroy(&large);
    num_destroy(&two);
}

static void check_division(void)
{
    int (*divide)(const number_t, const number_t, number_t *, number_t *) = num_divmod;
    for (long left = -24; left <= 24; ++left) {
        for (long right = -7; right <= 7; ++right) {
            if (!right)
                continue;
            number_t a = num_create_from_long(left), b = num_create_from_long(right);
            number_t q = {0}, r = {0}, want_q = num_create_from_long(left / right);
            number_t want_r = num_create_from_long(left % right);
            TEST_ASSERT_TRUE(divide(a, b, &q, &r) == 0, "divmod returns zero and initialises cleared outputs");
            equal(q, want_q);
            equal(r, want_r);
            TEST_ASSERT_TRUE(divide(a, b, &a, &b) == 0, "both output slots may be the input handles");
            equal(a, want_q);
            equal(b, want_r);
            num_destroy(&want_q);
            num_destroy(&want_r);
            num_destroy(&q);
            num_destroy(&r);
            num_destroy(&a);
            num_destroy(&b);
        }
    }
    number_t a = num_create_from_long(7), b = num_create_from_long(3), zero = num_new();
    number_t q = num_create_from_long(11), r = num_create_from_long(13);
    number_t keep_q = num_clone(q), keep_r = num_clone(r), invalid = {0};
    TEST_ASSERT_TRUE(divide(a, zero, &q, &r) == -1, "reject zero divisor");
    TEST_ASSERT_TRUE(divide(invalid, b, &q, &r) == -1 && divide(a, invalid, &q, &r) == -1, "reject invalid inputs");
    TEST_ASSERT_TRUE(divide(a, b, NULL, &r) == -1 && divide(a, b, &q, NULL) == -1, "reject NULL outputs");
    TEST_ASSERT_TRUE(divide(a, b, &q, &q) == -1, "reject identical output slot");
    number_t heap = num_create_from_string("340282366920938463463374607431768211456"), alias = heap;
    TEST_ASSERT_TRUE(divide(a, b, &heap, &alias) == -1, "reject shallow-alias heap output payloads");
    num_destroy(&heap);
    equal(q, keep_q);
    equal(r, keep_r);
    num_destroy(&keep_q);
    num_destroy(&keep_r);
    num_destroy(&q);
    num_destroy(&r);
    num_destroy(&zero);
    num_destroy(&a);
    num_destroy(&b);
}

static void check_invalid_values(void)
{
    number_t invalid = {0}, valid = num_create_from_long(7);
    size_t precision = num_get_default_prec_bits();
    errno = E2BIG;
    TEST_ASSERT_TRUE(num_is_nan(invalid) && errno == E2BIG && num_get_default_prec_bits() == precision,
        "cleared-handle NaN query preserves caller state");
    const binary_t operations[] = {num_add, num_sub, num_mul, num_gcd,
                                  num_add_slow, num_sub_slow, num_mul_slow, num_div_slow};
    for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
        number_t failures[] = {operations[op](invalid, valid), operations[op](valid, invalid),
                                operations[op](invalid, invalid)};
        for (size_t i = 0; i < sizeof(failures) / sizeof(*failures); ++i) {
            TEST_ASSERT_TRUE(!num_is_valid(failures[i]), "invalid input returns invalid owning result");
            TEST_ASSERT_TRUE(num_is_nan(failures[i]), "failed arithmetic retains Number's NaN-query convention");
            num_destroy(&failures[i]);
        }
    }
    TEST_ASSERT_TRUE(num_sign(invalid) == 0 && num_set_long(NULL, 9) == -1, "query/setter invalid conventions");
    TEST_ASSERT_TRUE(num_set_long(&invalid, 7) == 0, "setter initialises cleared destination as legacy_num_set_long does");
    equal(invalid, valid);
    number_t copy = num_clone((number_t){0});
    TEST_ASSERT_TRUE(!num_is_valid(copy), "cloning invalid input stays invalid");
    TEST_ASSERT_TRUE(num_is_nan(copy), "a cleared clone keeps the NaN-query convention");
    num_destroy(&copy);
    num_destroy(&invalid);
    num_destroy(&valid);
    TEST_ASSERT_TRUE(num_is_nan(invalid) && num_is_nan(valid), "destroyed handles retain Number's NaN query");
    num_destroy(NULL);
}

static number_t scoped_square(const char *text)
{
    NUM_SCOPE(scope);
    if (!scope)
        return (number_t){0};
    number_t input = num_create_from_string(text);
    return num_scope_detach(num_mul(input, input));
}

static void check_scope(void)
{
    char expected[82];
    expected[0] = '1';
    memset(expected + 1, '0', 80);
    expected[81] = '\0';
    number_t value = scoped_square("10000000000000000000000000000000000000000");
    TEST_ASSERT_TRUE(num_is_valid(value) && !num_scope_is_active(), "public-only automatic scope returns a detached value");
    char *text = num_to_c_string(value);
    TEST_ASSERT_TRUE(text && strcmp(text, expected) == 0, "detached heap result survives cleanup of its heap operand");
    free(text);
    num_destroy_slow(&value);
    TEST_ASSERT_TRUE(!num_is_valid(value), "compatibility destruction clears an owning heap handle");
    num_destroy_slow(&value);
    num_destroy_slow(NULL);
    number_t constant = NUM_PI;
    num_destroy_slow(&constant);
    TEST_ASSERT_TRUE(!num_is_valid(constant) && num_is_valid(NUM_PI), "compatibility destruction preserves shared identities");
}

static void check_gcd(void)
{
    const long left[] = {-84, -84, 0, 0, 17};
    const long right[] = {30, 0, -84, 0, 17};
    const long expected[] = {6, 84, 84, 0, 17};
    binary_t gcd = num_gcd;
    for (size_t i = 0; i < sizeof(left) / sizeof(*left); ++i) {
        number_t a = num_create_from_long(left[i]), b = num_create_from_long(right[i]);
        number_t result = gcd(a, b), want = num_create_from_long(expected[i]);
        TEST_ASSERT_TRUE(num_is_valid(result), "GCD has the public owning, by-value binary signature");
        num_destroy(&a);
        num_destroy(&b);
        equal(result, want);
        num_destroy(&result);
        num_destroy(&want);
    }
}

static void check_native_construction(void)
{
    check_long(LONG_MIN);
    check_long(LONG_MAX);
    for (long value = -512; value <= 512; ++value)
        check_long(value);
}

/* Run public signatures and ownership families through the shared sequential harness. */
int tests_main(void)
{
    TEST_SECTION("Public Number API");
    TEST_RUN_IN_GROUP(check_native_construction, tests, "number,public-api,construction");
    TEST_RUN_IN_GROUP(check_decimal_boundaries, tests, "number,public-api,parsing");
    TEST_RUN_IN_GROUP(check_integrality, tests, "number,public-api,predicates");
    TEST_RUN_IN_GROUP(check_arithmetic, tests, "number,public-api,arithmetic");
    TEST_RUN_IN_GROUP(check_division, tests, "number,public-api,division");
    TEST_RUN_IN_GROUP(check_gcd, tests, "number,public-api,gcd");
    TEST_RUN_IN_GROUP(check_invalid_values, tests, "number,public-api,invalid");
    TEST_RUN_IN_GROUP(check_scope, tests, "number,public-api,ownership");
    return TEST_EXIT_CODE();
}
