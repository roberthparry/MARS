/**
 * @file test_number2_api.c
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

#include "number2-t.h"
#include "test_harness.h"

typedef number2_t (*binary_t)(const number2_t, const number2_t);

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static int exact_equal(const void *actual, const void *expected, void *context)
{
    (void)context;
    number2_t left = *(const number2_t *)actual, right = *(const number2_t *)expected;
    number2_t difference = num2_sub(left, right);
    bool matches = num2_is_valid(difference) && num2_sign(difference) == 0;
    num2_destroy(&difference);
    return matches;
}

static int exact_format(const void *value, test_text_t *output, void *context)
{
    (void)context;
    char *text = num2_to_c_string(*(const number2_t *)value);
    int status = text ? test_text_append_cstr(output, text) : -1;
    free(text);
    return status;
}

static const test_validity_contract_t exact_contract = {"number2-exact", exact_equal, exact_format, NULL};

static bool setup_public_api(void)
{
    test_register_validity_checker("number2-exact", &exact_contract);
    return TEST_REQUIRE_VALIDITY_CHECKER("number2-exact");
}

TEST_SUITE_SETUP(setup_public_api);

static void equal(number2_t left, number2_t right)
{
    TEST_ASSERT_VALID_NAMED("number2-exact", &left, &right);
}

static void replace(number2_t *destination, number2_t result)
{
    TEST_ASSERT_TRUE(num2_is_valid(result), "arithmetic returns an owning value");
    num2_destroy(destination);
    *destination = result;
}

static void check_long(long value)
{
    char text[64];
    TEST_ASSERT_TRUE(snprintf(text, sizeof(text), "%ld", value) > 0, "form independent native decimal expectation");
    number2_t native = num2_create_from_long(value), parsed = num2_create_from_string(text);
    TEST_ASSERT_TRUE(num2_is_valid(native) && num2_is_valid(parsed), "construct signed long through both APIs");
    TEST_ASSERT_TRUE(num2_sign(native) == (value > 0) - (value < 0), "preserve native sign");
    equal(native, parsed);
    number2_t copy = num2_clone(native);
    TEST_ASSERT_TRUE(num2_is_valid(copy), "clone native value");
    num2_destroy(&native);
    TEST_ASSERT_TRUE(!num2_is_valid(native), "destroy resets the handle");
    equal(copy, parsed);
    TEST_ASSERT_TRUE(num2_set_long(&copy, value == LONG_MAX ? LONG_MIN : value + 1) == 0, "setter returns zero on success");
    num2_destroy(&copy);
    num2_destroy(&parsed);
    num2_destroy(&native);
}

static void check_decimal_boundaries(void)
{
    number2_t power = num2_create_from_long(1), ten = num2_create_from_long(10);
    TEST_ASSERT_TRUE(num2_is_valid(power) && num2_is_valid(ten), "construct power sequence");
    char text[162] = "1";
    for (size_t digits = 1; digits <= 160; ++digits) {
        number2_t parsed = num2_create_from_string(text);
        TEST_ASSERT_TRUE(num2_is_valid(parsed), "parse across native-word chunk boundaries");
        equal(power, parsed);
        num2_destroy(&parsed);
        replace(&power, num2_mul(power, ten));
        text[digits] = '0';
        text[digits + 1] = '\0';
    }
    num2_destroy(&power);
    num2_destroy(&ten);
    const char *invalid[] = {NULL, "", "+", "-", "1/0", " 1", "1 ", "--1", "12x3"};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
        number2_t value = num2_create_from_string(invalid[i]);
        TEST_ASSERT_TRUE(!num2_is_valid(value), "reject unsupported numerical syntax");
        num2_destroy(&value);
    }
    const char *floating[] = {"1.0", "1e4"};
    const long expected_floating[] = {1, 10000};
    for (size_t i = 0; i < sizeof(floating) / sizeof(*floating); ++i) {
        number2_t value = num2_create_from_string(floating[i]), expected = num2_create_from_long(expected_floating[i]);
        TEST_ASSERT_TRUE(num2_is_valid(value) && !num2_is_exact(value) && num2_eq(value, expected) &&
                num2_get_prec_bits(value) == num2_get_default_prec_bits(),
                "decimal and scientific syntax use implemented floating storage");
        num2_destroy(&value);
        num2_destroy(&expected);
    }
    number2_t zero = num2_new(), signed_zero = num2_create_from_string("-0000000000000000000000");
    number2_t positive = num2_create_from_string("+00019"), nineteen = num2_create_from_long(19);
    equal(zero, signed_zero);
    equal(positive, nineteen);
    number2_t half = num2_create_from_string("1/2"), native_half = num2_create_from_frac(1, 2);
    equal(half, native_half);
    num2_destroy(&half);
    num2_destroy(&native_half);
    num2_destroy(&zero);
    num2_destroy(&signed_zero);
    num2_destroy(&positive);
    num2_destroy(&nineteen);
}

static void check_integrality(void)
{
    size_t saved = num2_get_default_prec_bits();
    const size_t precisions[] = {1, 7, 53, 106, 256, 1024, 4096};
    const double inputs[] = {0.0, -0.0, 1.0, -1.0, 1.5, -.5, 0x1p70, 0x1p-1000};
    const bool integral[] = {true, true, true, true, false, false, true, false};
    const number2_t names[] = {NUM2_PI, NUM2_E, NUM2_PHI, NUM2_EULER_MASCHERONI, NUM2_CATALAN};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        TEST_ASSERT_TRUE(!num2_set_default_prec_bits(precisions[p]), "select predicate precision");
        number2_t zero = num2_create_from_double(-0.0), tiny = num2_create_from_double(0x1p-1000);
        TEST_ASSERT_TRUE(num2_is_valid(zero) && num2_is_valid(tiny), "construct signed zero and small non-zero component");
        for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            number2_t value = num2_create_from_double(inputs[i]);
            TEST_ASSERT_TRUE(num2_is_valid(value), "construct floating predicate source");
            bool expected = integral[i] || (i == 4 && precisions[p] == 1);
            errno = E2BIG;
            TEST_ASSERT_TRUE(num2_is_integer(value) == expected && errno == E2BIG,
                    "floating integrality follows the stored dyadic without changing errno");
            TEST_ASSERT_TRUE(!num2_is_exact(value) && num2_get_prec_bits(value) == precisions[p],
                    "mathematical integrality does not change floating storage");
            number2_t real = num2_create_from_parts(value, zero), nonreal = num2_create_from_parts(value, tiny);
            TEST_ASSERT_TRUE(num2_is_valid(real) && num2_is_valid(nonreal), "construct complex predicate sources");
            errno = E2BIG;
            TEST_ASSERT_TRUE(num2_is_integer(real) == expected && !num2_is_integer(nonreal) && errno == E2BIG,
                    "real-valued complex integrality never ignores a small imaginary component");
            TEST_ASSERT_TRUE(num2_get_default_prec_bits() == precisions[p], "predicate leaves default precision unchanged");
            num2_destroy(&real);
            num2_destroy(&nonreal);
            num2_destroy(&value);
        }
        for (size_t i = 0; i < sizeof(names) / sizeof(*names); ++i) {
            number2_t snapshot = num2_const_prec(names[i], precisions[p]);
            number2_t real = num2_create_from_parts(snapshot, zero), nonreal = num2_create_from_parts(NUM2_ONE, names[i]);
            TEST_ASSERT_TRUE(num2_is_valid(snapshot) && num2_is_valid(real) && num2_is_valid(nonreal),
                    "capture named predicate sources");
            errno = E2BIG;
            TEST_ASSERT_TRUE(!num2_is_integer(names[i]) && !num2_is_integer(snapshot) &&
                    !num2_is_integer(real) && !num2_is_integer(nonreal) && errno == E2BIG,
                    "non-integral named identities survive low-precision integral snapshots");
            num2_destroy(&snapshot);
            num2_destroy(&real);
            num2_destroy(&nonreal);
        }
        number2_t integer = num2_create_from_frac(6, 3), fraction = num2_create_from_frac(3, 2);
        errno = E2BIG;
        TEST_ASSERT_TRUE(num2_is_integer(integer) && !num2_is_integer(fraction) && !num2_is_integer((number2_t){0}) &&
                errno == E2BIG, "exact and invalid predicate cases retain their previous contracts");
        number2_t floating = num2_create_from_double(3.0), modulus = num2_create_from_long(5);
        number2_t rejected[] = {num2_mod(floating, modulus), num2_lcm(floating, modulus), num2_partition(floating)};
        for (size_t i = 0; i < sizeof(rejected) / sizeof(*rejected); ++i) {
            TEST_ASSERT_TRUE(!num2_is_valid(rejected[i]), "integer-storage kernels do not reinterpret a floating payload");
            num2_destroy(rejected + i);
        }
        number2_t three = num2_create_from_long(3), power = num2_pow(fraction, three);
        number2_t expected = num2_create_from_frac(27, 8);
        TEST_ASSERT_TRUE(num2_eq(power, expected), "exact power dispatch retains its storage-specific integer exponent");
        num2_destroy(&three);
        num2_destroy(&power);
        num2_destroy(&expected);
        num2_destroy(&floating);
        num2_destroy(&modulus);
        num2_destroy(&integer);
        num2_destroy(&fraction);
        num2_destroy(&zero);
        num2_destroy(&tiny);
    }
    TEST_ASSERT_TRUE(!num2_set_default_prec_bits(saved), "restore predicate precision policy");
}

static void check_arithmetic(void)
{
    const binary_t operations[] = {num2_add, num2_sub, num2_mul, num2_add_slow, num2_sub_slow, num2_mul_slow};
    for (long left = -24; left <= 24; ++left) {
        for (long right = -24; right <= 24; ++right) {
            number2_t a = num2_create_from_long(left), b = num2_create_from_long(right);
            long expected[] = {left + right, left - right, left * right};
            for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
                number2_t result = operations[op](a, b), want = num2_create_from_long(expected[op % 3]);
                TEST_ASSERT_TRUE(num2_is_valid(result), "by-value arithmetic returns valid independent storage");
                equal(result, want);
                TEST_ASSERT_TRUE(num2_set_long(&result, 999) == 0, "mutate owned result independently");
                number2_t original_a = num2_create_from_long(left), original_b = num2_create_from_long(right);
                equal(a, original_a);
                equal(b, original_b);
                num2_destroy(&original_a);
                num2_destroy(&original_b);
                num2_destroy(&want);
                num2_destroy_slow(&result);
            }
            num2_destroy(&a);
            num2_destroy(&b);
        }
    }
    number2_t two = num2_create_from_long(2), power = num2_clone(two);
    for (size_t i = 0; i < 7; ++i)
        replace(&power, num2_mul(power, power));
    number2_t large = num2_create_from_string("340282366920938463463374607431768211456");
    equal(power, large);
    num2_destroy(&power);
    num2_destroy(&large);
    num2_destroy(&two);
}

static void check_division(void)
{
    int (*divide)(const number2_t, const number2_t, number2_t *, number2_t *) = num2_divmod;
    for (long left = -24; left <= 24; ++left) {
        for (long right = -7; right <= 7; ++right) {
            if (!right)
                continue;
            number2_t a = num2_create_from_long(left), b = num2_create_from_long(right);
            number2_t q = {0}, r = {0}, want_q = num2_create_from_long(left / right);
            number2_t want_r = num2_create_from_long(left % right);
            TEST_ASSERT_TRUE(divide(a, b, &q, &r) == 0, "divmod returns zero and initialises cleared outputs");
            equal(q, want_q);
            equal(r, want_r);
            TEST_ASSERT_TRUE(divide(a, b, &a, &b) == 0, "both output slots may be the input handles");
            equal(a, want_q);
            equal(b, want_r);
            num2_destroy(&want_q);
            num2_destroy(&want_r);
            num2_destroy(&q);
            num2_destroy(&r);
            num2_destroy(&a);
            num2_destroy(&b);
        }
    }
    number2_t a = num2_create_from_long(7), b = num2_create_from_long(3), zero = num2_new();
    number2_t q = num2_create_from_long(11), r = num2_create_from_long(13);
    number2_t keep_q = num2_clone(q), keep_r = num2_clone(r), invalid = {0};
    TEST_ASSERT_TRUE(divide(a, zero, &q, &r) == -1, "reject zero divisor");
    TEST_ASSERT_TRUE(divide(invalid, b, &q, &r) == -1 && divide(a, invalid, &q, &r) == -1, "reject invalid inputs");
    TEST_ASSERT_TRUE(divide(a, b, NULL, &r) == -1 && divide(a, b, &q, NULL) == -1, "reject NULL outputs");
    TEST_ASSERT_TRUE(divide(a, b, &q, &q) == -1, "reject identical output slot");
    number2_t heap = num2_create_from_string("340282366920938463463374607431768211456"), alias = heap;
    TEST_ASSERT_TRUE(divide(a, b, &heap, &alias) == -1, "reject shallow-alias heap output payloads");
    num2_destroy(&heap);
    equal(q, keep_q);
    equal(r, keep_r);
    num2_destroy(&keep_q);
    num2_destroy(&keep_r);
    num2_destroy(&q);
    num2_destroy(&r);
    num2_destroy(&zero);
    num2_destroy(&a);
    num2_destroy(&b);
}

static void check_invalid_values(void)
{
    number2_t invalid = {0}, valid = num2_create_from_long(7);
    size_t precision = num2_get_default_prec_bits();
    errno = E2BIG;
    TEST_ASSERT_TRUE(num2_is_nan(invalid) && errno == E2BIG && num2_get_default_prec_bits() == precision,
        "cleared-handle NaN query preserves caller state");
    const binary_t operations[] = {num2_add, num2_sub, num2_mul, num2_gcd,
                                  num2_add_slow, num2_sub_slow, num2_mul_slow, num2_div_slow};
    for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
        number2_t failures[] = {operations[op](invalid, valid), operations[op](valid, invalid),
                                operations[op](invalid, invalid)};
        for (size_t i = 0; i < sizeof(failures) / sizeof(*failures); ++i) {
            TEST_ASSERT_TRUE(!num2_is_valid(failures[i]), "invalid input returns invalid owning result");
            TEST_ASSERT_TRUE(num2_is_nan(failures[i]), "failed arithmetic retains Number's NaN-query convention");
            num2_destroy(&failures[i]);
        }
    }
    TEST_ASSERT_TRUE(num2_sign(invalid) == 0 && num2_set_long(NULL, 9) == -1, "query/setter invalid conventions");
    TEST_ASSERT_TRUE(num2_set_long(&invalid, 7) == 0, "setter initialises cleared destination as num_set_long does");
    equal(invalid, valid);
    number2_t copy = num2_clone((number2_t){0});
    TEST_ASSERT_TRUE(!num2_is_valid(copy), "cloning invalid input stays invalid");
    TEST_ASSERT_TRUE(num2_is_nan(copy), "a cleared clone keeps the NaN-query convention");
    num2_destroy(&copy);
    num2_destroy(&invalid);
    num2_destroy(&valid);
    TEST_ASSERT_TRUE(num2_is_nan(invalid) && num2_is_nan(valid), "destroyed handles retain Number's NaN query");
    num2_destroy(NULL);
}

static number2_t scoped_square(const char *text)
{
    NUM2_SCOPE(scope);
    if (!scope)
        return (number2_t){0};
    number2_t input = num2_create_from_string(text);
    return num2_scope_detach(num2_mul(input, input));
}

static void check_scope(void)
{
    char expected[82];
    expected[0] = '1';
    memset(expected + 1, '0', 80);
    expected[81] = '\0';
    number2_t value = scoped_square("10000000000000000000000000000000000000000");
    TEST_ASSERT_TRUE(num2_is_valid(value) && !num2_scope_is_active(), "public-only automatic scope returns a detached value");
    char *text = num2_to_c_string(value);
    TEST_ASSERT_TRUE(text && strcmp(text, expected) == 0, "detached heap result survives cleanup of its heap operand");
    free(text);
    num2_destroy_slow(&value);
    TEST_ASSERT_TRUE(!num2_is_valid(value), "compatibility destruction clears an owning heap handle");
    num2_destroy_slow(&value);
    num2_destroy_slow(NULL);
    number2_t constant = NUM2_PI;
    num2_destroy_slow(&constant);
    TEST_ASSERT_TRUE(!num2_is_valid(constant) && num2_is_valid(NUM2_PI), "compatibility destruction preserves shared identities");
}

static void check_gcd(void)
{
    const long left[] = {-84, -84, 0, 0, 17};
    const long right[] = {30, 0, -84, 0, 17};
    const long expected[] = {6, 84, 84, 0, 17};
    binary_t gcd = num2_gcd;
    for (size_t i = 0; i < sizeof(left) / sizeof(*left); ++i) {
        number2_t a = num2_create_from_long(left[i]), b = num2_create_from_long(right[i]);
        number2_t result = gcd(a, b), want = num2_create_from_long(expected[i]);
        TEST_ASSERT_TRUE(num2_is_valid(result), "GCD has the public owning, by-value binary signature");
        num2_destroy(&a);
        num2_destroy(&b);
        equal(result, want);
        num2_destroy(&result);
        num2_destroy(&want);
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
    TEST_SECTION("Public Number2 API");
    TEST_RUN_IN_GROUP(check_native_construction, tests, "number2,public-api,construction");
    TEST_RUN_IN_GROUP(check_decimal_boundaries, tests, "number2,public-api,parsing");
    TEST_RUN_IN_GROUP(check_integrality, tests, "number2,public-api,predicates");
    TEST_RUN_IN_GROUP(check_arithmetic, tests, "number2,public-api,arithmetic");
    TEST_RUN_IN_GROUP(check_division, tests, "number2,public-api,division");
    TEST_RUN_IN_GROUP(check_gcd, tests, "number2,public-api,gcd");
    TEST_RUN_IN_GROUP(check_invalid_values, tests, "number2,public-api,invalid");
    TEST_RUN_IN_GROUP(check_scope, tests, "number2,public-api,ownership");
    return TEST_EXIT_CODE();
}
