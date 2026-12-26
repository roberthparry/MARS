/**
 * @file test_integer_extensions.c
 * @brief Independent and differential tests of the extended exact integer families.
 *
 * Exhaustive signed small cases and generated multiword inputs compare roots,
 * division policies, residue symbols, bit scans, radix interchange and sequences
 * with an independent reference. Stateful generators and ownership transactions
 * remain explicit fixtures; the numerical implementation has no reference dependency.
 * Allocation budgets constrain new allocator calls; already-released storage may be reused.
 * Every successful result must match the independent answer, and failures preserve borrowed inputs.
 */
#include <errno.h>
#include <fenv.h>
#include <gmp.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMBER_PRIMITIVE_INTERNAL_ACCESS
#include "number_primitive.h"

static size_t assertions;
static const char *context;
static long allocation_budget = -1;

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *pointer, size_t size);

static bool allocation_allowed(void)
{
    if (allocation_budget < 0)
        return true;
    if (!allocation_budget) {
        errno = ENOMEM;
        return false;
    }
    --allocation_budget;
    return true;
}

void *__wrap_malloc(size_t size)
{
    return allocation_allowed() ? __real_malloc(size) : NULL;
}

void *__wrap_calloc(size_t count, size_t size)
{
    return allocation_allowed() ? __real_calloc(count, size) : NULL;
}

void *__wrap_realloc(void *pointer, size_t size)
{
    return allocation_allowed() ? __real_realloc(pointer, size) : NULL;
}

static void require(bool ok)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "Integer extension failure: %s, assertion %zu\n", context, assertions);
        exit(1);
    }
}

static void equal(number_t actual, mpz_srcptr expected)
{
    char *a = num_to_c_string(actual), *b = mpz_get_str(NULL, 10, expected);
    if (!a || !b || strcmp(a, b))
        fprintf(stderr, "  actual = %s\nexpected = %s\n", a ? a : "<invalid>", b ? b : "<allocation failure>");
    require(a && b && !strcmp(a, b));
    free(a);
    free(b);
}

static void consume(number_t actual, mpz_srcptr expected)
{
    equal(actual, expected);
    num_destroy(&actual);
}

static number_t from_reference(mpz_srcptr value)
{
    char *text = mpz_get_str(NULL, 10, value);
    number_t result = num_create_from_string(text);
    free(text);
    require(num_is_valid(result));
    return result;
}

static void division_cases(void)
{
    context = "signed division, congruence, accumulation and aliases";
    mpz_t a, b, q, r, expected;
    mpz_inits(a, b, q, r, expected, NULL);
    for (long x = -60; x <= 60; ++x) {
        for (long y = -17; y <= 17; ++y) {
            number_t left = num_create_from_long(x), right = num_create_from_long(y);
            mpz_set_si(a, x);
            mpz_set_si(b, y);
            require(num_is_divisible(left, right) == (bool)mpz_divisible_p(a, b));
            require(num_is_congruent(left, right, right) == (bool)mpz_congruent_p(a, b, b));
            mpz_addmul(a, b, b);
            consume(num_addmul(left, right, right), a);
            mpz_submul(a, b, b);
            mpz_submul(a, b, b);
            consume(num_submul(left, right, right), a);
            mpz_set_si(a, x);
            if (y) {
                for (int mode = 0; mode < 3; ++mode) {
                    number_t actual_q = num_create_from_long(99), actual_r = num_create_from_long(98);
                    require(!num_divmod_round(left, right, (number_round_t)mode, &actual_q, &actual_r));
                    if (!mode)
                        mpz_tdiv_qr(q, r, a, b);
                    else if (mode == 1)
                        mpz_fdiv_qr(q, r, a, b);
                    else
                        mpz_cdiv_qr(q, r, a, b);
                    equal(actual_q, q);
                    equal(actual_r, r);
                    num_destroy(&actual_q);
                    num_destroy(&actual_r);
                }
                number_t exact = num_divexact(left, right);
                if (x % y == 0) {
                    mpz_divexact(expected, a, b);
                    equal(exact, expected);
                } else {
                    require(!num_is_valid(exact));
                }
                num_destroy(&exact);
                mpz_fdiv_qr(q, r, a, b);
                require(!num_divmod_round(left, right, NUMBER_FLOOR, &left, &right));
                equal(left, q);
                equal(right, r);
            }
            num_destroy(&left);
            num_destroy(&right);
        }
    }
    mpz_clears(a, b, q, r, expected, NULL);
}

static void word_congruence_cases(void)
{
    context = "independent one-word congruence operands, signs and modulus boundaries";
    const uint64_t words[] = {0, 1, 2, 3, 65535, 65536, UINT64_C(0xffffffff), UINT64_C(0x100000000),
                              UINT64_C(0x7fffffffffffffff), UINT64_C(0x8000000000000000), UINT64_MAX};
    mpz_t a, b, m;
    mpz_inits(a, b, m, NULL);
    for (size_t i = 0; i < sizeof(words) / sizeof(*words); ++i) {
        for (size_t j = 0; j < sizeof(words) / sizeof(*words); ++j) {
            for (size_t k = 0; k < sizeof(words) / sizeof(*words); ++k) {
                for (unsigned signs = 0; signs < 8; ++signs) {
                    mpz_import(a, 1, -1, sizeof(*words), 0, 0, &words[i]);
                    mpz_import(b, 1, -1, sizeof(*words), 0, 0, &words[j]);
                    mpz_import(m, 1, -1, sizeof(*words), 0, 0, &words[k]);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    if (signs & 4)
                        mpz_neg(m, m);
                    number_t left = num_integer_from_words(&words[i], 1, signs & 1);
                    number_t right = num_integer_from_words(&words[j], 1, signs & 2);
                    number_t modulus = num_integer_from_words(&words[k], 1, signs & 4);
                    require(num_is_valid(left) && num_is_valid(right) && num_is_valid(modulus));
                    require(num_is_congruent(left, right, modulus) == (bool)mpz_congruent_p(a, b, m));
                    num_destroy(&left);
                    num_destroy(&right);
                    num_destroy(&modulus);
                }
            }
        }
    }
    mpz_clears(a, b, m, NULL);
}

static void wide_division_cases(void)
{
    context = "checked cancellation, binary factors and signed rounding across widths";
    mpz_t denominator, quotient, dividend, expected, remainder;
    mpz_inits(denominator, quotient, dividend, expected, remainder, NULL);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x14195);
    const unsigned shifts[] = {0, 1, 31, 63, 64, 65, 129};
    for (unsigned bits = 16; bits <= 2048; bits *= 2) {
        for (unsigned trial = 0; trial < 21; ++trial) {
            mpz_urandomb(denominator, random, bits);
            mpz_setbit(denominator, bits - 1);
            mpz_urandomb(quotient, random, 1 + trial * bits / 21);
            mpz_setbit(quotient, trial * bits / 21);
            mpz_mul_2exp(denominator, denominator, shifts[trial % 7]);
            for (unsigned signs = 0; signs < 4; ++signs) {
                mpz_abs(quotient, quotient);
                mpz_abs(denominator, denominator);
                if (signs & 1)
                    mpz_neg(quotient, quotient);
                if (signs & 2)
                    mpz_neg(denominator, denominator);
                mpz_mul(dividend, quotient, denominator);
                number_t a = from_reference(dividend), b = from_reference(denominator);
                require(num_is_divisible(a, b));
                require(num_is_congruent(a, b, b));
                consume(num_divexact(a, b), quotient);
                num_destroy(&a);
                mpz_add_ui(dividend, dividend, 1);
                a = from_reference(dividend);
                require(!num_is_divisible(a, b));
                require(!num_is_congruent(a, b, b));
                number_t invalid = num_divexact(a, b);
                require(!num_is_valid(invalid));
                num_destroy(&invalid);
                for (int mode = 0; mode < 3; ++mode) {
                    if (mode == NUMBER_FLOOR)
                        mpz_fdiv_qr(expected, remainder, dividend, denominator);
                    else if (mode == NUMBER_CEILING)
                        mpz_cdiv_qr(expected, remainder, dividend, denominator);
                    else
                        mpz_tdiv_qr(expected, remainder, dividend, denominator);
                    number_t q = {0}, r = {0};
                    require(!num_divmod_round(a, b, (number_round_t)mode, &q, &r));
                    equal(q, expected);
                    equal(r, remainder);
                    num_destroy(&q);
                    num_destroy(&r);
                }
                num_destroy(&a);
                num_destroy(&b);
            }
        }
    }
    gmp_randclear(random);
    mpz_clears(denominator, quotient, dividend, expected, remainder, NULL);
}

/* High-word perturbations retain the same low quotient candidate and must still be rejected. */
static void bounded_exact_cases(void)
{
    context = "native exact quotients verify every product word";
    const unsigned divisor_bits[] = {65, 80, 127, 128};
    const unsigned quotient_bits[] = {1, 63, 64, 65, 96, 127, 128};
    mpz_t divisor, quotient, product, changed;
    mpz_inits(divisor, quotient, product, changed, NULL);
    for (size_t d = 0; d < sizeof(divisor_bits) / sizeof(*divisor_bits); ++d) {
        for (unsigned dense = 0; dense < 2; ++dense) {
            mpz_set_ui(divisor, 1);
            mpz_mul_2exp(divisor, divisor, divisor_bits[d] - !dense);
            if (dense)
                mpz_sub_ui(divisor, divisor, 1);
            else
                mpz_add_ui(divisor, divisor, 3);
            for (size_t q = 0; q < sizeof(quotient_bits) / sizeof(*quotient_bits); ++q) {
                mpz_set_ui(quotient, 1);
                mpz_mul_2exp(quotient, quotient, quotient_bits[q] - 1);
                if (quotient_bits[q] > 5)
                    mpz_add_ui(quotient, quotient, 17);
                mpz_mul(product, divisor, quotient);
                number_t a = from_reference(product), b = from_reference(divisor);
                consume(num_divexact(a, b), quotient);
                equal(a, product);
                equal(b, divisor);
                size_t count = (mpz_sizeinbase(product, 2) + 63) / 64;
                for (size_t word = 0; word < count; ++word) {
                    mpz_set(changed, product);
                    mpz_combit(changed, 64 * word);
                    number_t c = from_reference(changed), invalid = num_divexact(c, b);
                    require(!num_is_valid(invalid) && errno == EDOM);
                    equal(c, changed);
                    equal(b, divisor);
                    num_destroy(&invalid);
                    num_destroy(&c);
                }
                num_destroy(&a);
                num_destroy(&b);
            }
        }
    }
    mpz_clears(divisor, quotient, product, changed, NULL);
}

static void word_exact_cases(void)
{
    context = "odd word divisors, quotient width boundaries and independently perturbed dividend words";
    const uint64_t quotients[] = {0, 1, UINT16_MAX, UINT32_MAX, UINT64_C(0x8000000000000000), UINT64_MAX};
    mpz_t divisor, quotient, product, changed;
    mpz_inits(divisor, quotient, product, changed, NULL);
    for (unsigned low = 1; low <= 255; low += 2) {
        uint64_t word = UINT64_C(0x953e7c26ac914500) | low;
        mpz_import(divisor, 1, -1, sizeof(word), 0, 0, &word);
        number_t b = num_integer_from_words(&word, 1, false);
        for (size_t i = 0; i < sizeof(quotients) / sizeof(*quotients); ++i) {
            mpz_import(quotient, 1, -1, sizeof(*quotients), 0, 0, &quotients[i]);
            mpz_mul(product, divisor, quotient);
            number_t a = from_reference(product);
            consume(num_divexact(a, b), quotient);
            for (unsigned bit = 0; bit <= 64; bit += 64) {
                mpz_set(changed, product);
                mpz_combit(changed, bit);
                require(!mpz_divisible_p(changed, divisor));
                number_t c = from_reference(changed), invalid = num_divexact(c, b);
                require(!num_is_valid(invalid) && errno == EDOM);
                num_destroy(&invalid);
                num_destroy(&c);
            }
            equal(a, product);
            equal(b, divisor);
            num_destroy(&a);
        }
        num_destroy(&b);
    }
    mpz_clears(divisor, quotient, product, changed, NULL);
}

static void bounded_divisibility_cases(void)
{
    context = "magnitude quotient zero/one/two divisibility boundaries retain all signs";
    mpz_t denominator, dividend;
    mpz_inits(denominator, dividend, NULL);
    const unsigned widths[] = {16, 64, 128, 129, 192, 256, 512, 8193};
    for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); ++i) {
        mpz_set_ui(denominator, 1);
        mpz_mul_2exp(denominator, denominator, widths[i] - 1);
        mpz_add_ui(denominator, denominator, 173);
        for (unsigned multiplier = 1; multiplier <= 2; ++multiplier) {
            for (long offset = -1; offset <= 1; ++offset) {
                for (unsigned signs = 0; signs < 4; ++signs) {
                    mpz_abs(denominator, denominator);
                    mpz_mul_ui(dividend, denominator, multiplier);
                    if (offset < 0)
                        mpz_sub_ui(dividend, dividend, 1);
                    else if (offset > 0)
                        mpz_add_ui(dividend, dividend, 1);
                    if (signs & 1)
                        mpz_neg(dividend, dividend);
                    if (signs & 2)
                        mpz_neg(denominator, denominator);
                    number_t a = from_reference(dividend), b = from_reference(denominator);
                    require(num_is_divisible(a, b) == (bool)mpz_divisible_p(dividend, denominator));
                    equal(a, dividend);
                    equal(b, denominator);
                    num_destroy(&a);
                    num_destroy(&b);
                }
            }
        }
    }
    mpz_clears(denominator, dividend, NULL);
}

static void borrowed_root_cases(void)
{
    context = "bounded borrowed roots, allocation-free witnesses and disjoint span guards";
    const unsigned long degrees[] = {3, 4, 5, 7, 17, 67, ULONG_MAX};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const uint64_t sentinel = UINT64_C(0x8752193a2e604fb1);
    uint64_t state = UINT64_C(0x91eec8065a3f127b);
    int previous = fegetround();
    mpz_t n, expected, remainder, actual;
    mpz_inits(n, expected, remainder, actual, NULL);
    for (size_t count = 0; count <= NUMBER_INTEGER_ROOT_WORDS; ++count) {
        for (unsigned pattern = 0; pattern < 8; ++pattern) {
            uint64_t words[NUMBER_INTEGER_ROOT_WORDS], original[NUMBER_INTEGER_ROOT_WORDS];
            for (size_t i = 0; i < count; ++i) {
                state = state * UINT64_C(6364136223846793005) + 1;
                words[i] = pattern == 0 ? UINT64_MAX : pattern == 1 ? 1 : state;
            }
            if (count)
                words[count - 1] = (words[count - 1] >> (pattern * 9)) | 1;
            memcpy(original, words, count * sizeof(*words));
            number_integer_view_t input = {.words = count ? words : NULL, .count = count,
                                             .negative = pattern & 1};
            mpz_import(n, count, -1, sizeof(*words), 0, 0, words);
            for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
                mpz_rootrem(expected, remainder, n, degrees[d]);
                for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                    require(!fesetround(modes[m]));
                    uint64_t guarded[NUMBER_INTEGER_ROOT_WORDS + 2];
                    for (size_t i = 0; i < sizeof(guarded) / sizeof(*guarded); ++i)
                        guarded[i] = sentinel;
                    bool inexact = true;
                    allocation_budget = 0;
                    size_t used = num_integer_root_words(&input, degrees[d], guarded + 1, &inexact);
                    allocation_budget = -1;
                    require(used != SIZE_MAX && used <= count);
                    mpz_import(actual, used, -1, sizeof(*guarded), 0, 0, guarded + 1);
                    require(!mpz_cmp(actual, expected));
                    require(inexact == (mpz_sgn(remainder) != 0));
                    require(guarded[0] == sentinel && guarded[(count ? count : 1) + 1] == sentinel);
                    require(!memcmp(original, words, count * sizeof(*words)) && fegetround() == modes[m]);
                    used = num_integer_root_words(&input, degrees[d], guarded + 1, NULL);
                    require(used != SIZE_MAX && used <= count);
                    mpz_import(actual, used, -1, sizeof(*guarded), 0, 0, guarded + 1);
                    require(!mpz_cmp(actual, expected));
                }
            }
        }
    }
    context = "wide borrowed-root scratch allocation failures preserve outputs";
    uint64_t large[97], guarded[99];
    for (size_t i = 0; i < 97; ++i)
        large[i] = UINT64_MAX - i;
    number_integer_view_t wide = {.words = large, .count = 97};
    mpz_import(n, 97, -1, sizeof(*large), 0, 0, large);
    mpz_rootrem(expected, remainder, n, 3);
    bool succeeded = false;
    for (long budget = 0; budget < 32; ++budget) {
        for (size_t i = 0; i < 99; ++i)
            guarded[i] = sentinel;
        bool witness = false;
        allocation_budget = budget;
        size_t used = num_integer_root_words(&wide, 3, guarded + 1, &witness);
        allocation_budget = -1;
        require(guarded[0] == sentinel && guarded[98] == sentinel);
        if (used == SIZE_MAX) {
            require(errno == ENOMEM && !witness);
            for (size_t i = 1; i < 98; ++i)
                require(guarded[i] == sentinel);
        } else {
            require(used <= 97 && witness == (mpz_sgn(remainder) != 0));
            mpz_import(actual, used, -1, sizeof(*guarded), 0, 0, guarded + 1);
            require(!mpz_cmp(actual, expected));
            succeeded = true;
            break;
        }
    }
    require(succeeded);
    uint64_t word = 1, output = sentinel;
    bool inexact = true;
    number_integer_view_t invalid = {.words = &word, .count = SIZE_MAX};
    require(num_integer_root_words(&invalid, 3, &output, &inexact) == SIZE_MAX && errno == EOVERFLOW);
    invalid.count = 1;
    require(num_integer_root_words(&invalid, 2, &output, &inexact) == SIZE_MAX && errno == EINVAL);
    require(num_integer_root_words(NULL, 3, &output, &inexact) == SIZE_MAX && errno == EINVAL);
    require(num_integer_root_words(&invalid, 3, NULL, &inexact) == SIZE_MAX && errno == EINVAL);
    invalid.words = NULL;
    require(num_integer_root_words(&invalid, 3, &output, &inexact) == SIZE_MAX && errno == EINVAL);
    invalid.words = &word;
    word = 0;
    require(num_integer_root_words(&invalid, 3, &output, &inexact) == SIZE_MAX && errno == EINVAL);
    require(output == sentinel && inexact);
    invalid.words = &word;
    word = 1;
    require(num_integer_cube_root_rounded_words(NULL, 16, false, &output) == SIZE_MAX && errno == EINVAL);
    require(num_integer_cube_root_rounded_words(&invalid, 16, false, NULL) == SIZE_MAX && errno == EINVAL);
    require(num_integer_cube_root_rounded_words(&invalid, 1, false, &output) == SIZE_MAX && errno == EINVAL);
    require(num_integer_cube_root_rounded_words(&invalid, 64, false, &output) == SIZE_MAX && errno == EINVAL);
    invalid.count = SIZE_MAX;
    require(num_integer_cube_root_rounded_words(&invalid, 16, false, &output) == SIZE_MAX && errno == EOVERFLOW);
    require(output == sentinel);
    invalid.words = NULL;
    invalid.count = 0;
    require(num_integer_cube_root_rounded_words(&invalid, 16, false, &output) == 0 && output == sentinel);
    require(num_integer_cube_root_rounded_words(&invalid, 16, true, &output) == 0 && output == sentinel);
    require(!fesetround(previous));
    mpz_clears(n, expected, remainder, actual, NULL);
}

static void root_cases(void)
{
    borrowed_root_cases();
    context = "integer roots, exact remainders and perfect powers";
    mpz_t n, root, remainder;
    mpz_inits(n, root, remainder, NULL);
    for (long value = -1000; value <= 1000; ++value) {
        number_t number = num_create_from_long(value);
        mpz_set_si(n, value);
        require(num_is_square(number) == (bool)mpz_perfect_square_p(n));
        require(num_is_power(number) == (bool)mpz_perfect_power_p(n));
        for (unsigned degree = 1; degree <= 13; ++degree) {
            number_t r = {0}, rem = {0};
            if (value < 0 && !(degree & 1)) {
                require(num_irootrem(number, degree, &r, &rem) == -1);
                continue;
            }
            require(!num_irootrem(number, degree, &r, &rem));
            mpz_abs(n, n);
            mpz_rootrem(root, remainder, n, degree);
            if (value < 0) {
                mpz_neg(root, root);
                mpz_neg(remainder, remainder);
                mpz_neg(n, n);
            }
            equal(r, root);
            equal(rem, remainder);
            num_destroy(&r);
            num_destroy(&rem);
        }
        num_destroy(&number);
    }
    for (unsigned bits = 128; bits <= 2048; bits *= 2) {
        mpz_set_ui(n, 1);
        mpz_mul_2exp(n, n, bits);
        mpz_add_ui(n, n, 739);
        number_t number = from_reference(n);
        for (unsigned degree = 2; degree <= 19; ++degree) {
            mpz_rootrem(root, remainder, n, degree);
            number_t r = {0}, rem = {0};
            require(!num_irootrem(number, degree, &r, &rem));
            equal(r, root);
            equal(rem, remainder);
            num_destroy(&r);
            num_destroy(&rem);
        }
        num_destroy(&number);
    }
    context = "wide perfect powers and neighbouring non-powers";
    mpz_set_ui(n, 1);
    mpz_mul_2exp(n, n, 129);
    mpz_add_ui(n, n, 173);
    mpz_t power;
    mpz_init(power);
    for (unsigned degree = 2; degree <= 19; ++degree) {
        mpz_pow_ui(power, n, degree);
        for (int delta = -1; delta <= 1; ++delta) {
            if (delta < 0)
                mpz_sub_ui(remainder, power, 1);
            else
                mpz_add_ui(remainder, power, delta);
            number_t value = from_reference(remainder);
            require(num_is_power(value) == (bool)mpz_perfect_power_p(remainder));
            num_destroy(&value);
            mpz_neg(remainder, remainder);
            value = from_reference(remainder);
            require(num_is_power(value) == (bool)mpz_perfect_power_p(remainder));
            num_destroy(&value);
        }
    }
    mpz_clear(power);
    context = "root seed boundaries and exact powers around native promotion";
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x17156);
    mpz_t argument;
    mpz_init(argument);
    for (unsigned bits = 16; bits <= 512; bits += 16) {
        for (unsigned degree = 3; degree <= 23; degree += 2) {
            for (unsigned trial = 0; trial < 3; ++trial) {
                mpz_urandomb(n, random, bits);
                mpz_setbit(n, bits - 1);
                if (trial) {
                    mpz_root(n, n, degree);
                    mpz_pow_ui(n, n, degree);
                    if (trial == 1)
                        mpz_add_ui(n, n, 1);
                    else
                        mpz_sub_ui(n, n, 1);
                }
                mpz_rootrem(root, remainder, n, degree);
                for (unsigned sign = 0; sign < 2; ++sign) {
                    mpz_set(argument, n);
                    if (sign) {
                        mpz_neg(argument, argument);
                        mpz_neg(root, root);
                        mpz_neg(remainder, remainder);
                    }
                    number_t value = from_reference(argument), r = {0}, rem = {0};
                    require(!num_irootrem(value, degree, &r, &rem));
                    equal(r, root);
                    equal(rem, remainder);
                    consume(num_iroot(value, degree), root);
                    require(num_is_power(value) == (bool)mpz_perfect_power_p(argument));
                    num_destroy(&value);
                    num_destroy(&r);
                    num_destroy(&rem);
                }
            }
        }
    }
    const unsigned long trial_bases[] = {2, 3, 7, 13, 257, 547, 563, 601};
    for (size_t i = 0; i < sizeof(trial_bases) / sizeof(*trial_bases); ++i) {
        for (unsigned degree = 2; degree <= 31; ++degree) {
            mpz_ui_pow_ui(n, trial_bases[i], degree);
            for (int offset = -1; offset <= 1; ++offset) {
                if (offset < 0)
                    mpz_sub_ui(argument, n, 1);
                else
                    mpz_add_ui(argument, n, offset);
                for (unsigned sign = 0; sign < 2; ++sign) {
                    if (sign)
                        mpz_neg(argument, argument);
                    number_t value = from_reference(argument);
                    require(num_is_power(value) == (bool)mpz_perfect_power_p(argument));
                    num_destroy(&value);
                }
            }
        }
    }
    context = "bounded odd modular roots at the complete-word boundary";
    const unsigned widths[] = {16, 32, 63, 64, 65, 80};
    const unsigned degrees[] = {3, 5, 13, 31};
    for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
        mpz_set_ui(root, 0);
        mpz_setbit(root, widths[width] - 1);
        mpz_add_ui(root, root, 739);
        mpz_nextprime(root, root);
        for (size_t degree = 0; degree < sizeof(degrees) / sizeof(*degrees); ++degree) {
            mpz_pow_ui(n, root, degrees[degree]);
            for (int delta = -1; delta <= 1; ++delta) {
                if (delta < 0)
                    mpz_sub_ui(argument, n, 1);
                else
                    mpz_add_ui(argument, n, (unsigned long)delta);
                for (unsigned sign = 0; sign < 2; ++sign) {
                    if (sign)
                        mpz_neg(argument, argument);
                    number_t value = from_reference(argument);
                    require(num_is_power(value) == (bool)mpz_perfect_power_p(argument));
                    num_destroy(&value);
                }
            }
        }
    }
    /* The largest word prime exercises a complete-width root without shifting by 64. */
    mpz_set_ui(root, UINT64_MAX - 58);
    for (unsigned degree = 3; degree <= 13; degree += 2) {
        mpz_pow_ui(argument, root, degree);
        number_t value = from_reference(argument);
        require(num_is_power(value));
        num_destroy(&value);
    }
    mpz_clear(argument);
    gmp_randclear(random);
    context = "square residue folding across complete scratch blocks";
    for (unsigned words = 1535; words <= 1537; ++words) {
        mpz_set_ui(root, 1);
        mpz_mul_2exp(root, root, (words * 64 - 2) / 2);
        mpz_add_ui(root, root, 739);
        mpz_mul(n, root, root);
        number_t value = from_reference(n);
        require(num_is_square(value));
        num_destroy(&value);
        mpz_add_ui(n, n, 1);
        value = from_reference(n);
        require(!num_is_square(value));
        num_destroy(&value);
    }
    mpz_clears(n, root, remainder, NULL);
}

static void symbol_cases(void)
{
    context = "quadratic residue symbols";
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    for (long x = -100; x <= 100; ++x) {
        for (long y = -64; y <= 64; ++y) {
            number_t left = num_create_from_long(x), right = num_create_from_long(y);
            mpz_set_si(a, x);
            mpz_set_si(b, y);
            require(num_kronecker(left, right) == mpz_kronecker(a, b));
            if (y > 0 && (y & 1))
                require(num_jacobi(left, right) == mpz_jacobi(a, b));
            if (y > 2 && mpz_probab_prime_p(b, 20))
                require(num_legendre(left, right) == mpz_legendre(a, b));
            num_destroy(&left);
            num_destroy(&right);
        }
    }
    context = "unsigned residue capture crosses every native width and zero/even denominator policy";
    const unsigned native_widths[] = {0, 1, 15, 16, 17, 31, 32, 33, 63, 64, 65, 95, 127, 128};
    for (size_t i = 0; i < sizeof(native_widths) / sizeof(*native_widths); ++i) {
        for (size_t j = 0; j < sizeof(native_widths) / sizeof(*native_widths); ++j) {
            for (unsigned pattern = 0; pattern < 2; ++pattern) {
                mpz_set_ui(a, 1);
                mpz_mul_2exp(a, a, native_widths[i]);
                mpz_sub_ui(a, a, 1);
                if (pattern && mpz_sgn(a))
                    mpz_sub_ui(a, a, 1);
                for (unsigned even = 0; even < 2; ++even) {
                    mpz_set_ui(b, 1);
                    mpz_mul_2exp(b, b, native_widths[j]);
                    mpz_sub_ui(b, b, 1);
                    if (even)
                        mpz_mul_2exp(b, b, 1);
                    number_t x = from_reference(a), y = from_reference(b);
                    require(num_kronecker(x, y) == mpz_kronecker(a, b));
                    if (mpz_sgn(b) && mpz_odd_p(b)) {
                        require(num_jacobi(x, y) == mpz_jacobi(a, b));
                    } else {
                        errno = 0;
                        require(num_jacobi(x, y) == 0 && errno == EDOM);
                    }
                    equal(x, a);
                    equal(y, b);
                    num_destroy(&x);
                    num_destroy(&y);
                }
            }
        }
    }
    context = "wide and mixed-width signed residue symbols";
    num_random_t *random = num_random_new(83147);
    require(random != NULL);
    for (unsigned bits = 65; bits <= 2048; bits += 127) {
        for (unsigned trial = 0; trial < 24; ++trial) {
            number_t first = num_random_bits(random, trial % 3 ? bits : 63);
            number_t second = num_random_bits(random, trial % 4 ? bits : 126);
            number_t scaled = number_shl_floor(second, trial % 130);
            num_destroy(&second);
            second = scaled;
            for (unsigned signs = 0; signs < 4; ++signs) {
                number_t x = signs & 1 ? num_neg(first) : num_clone(first);
                number_t y = signs & 2 ? num_neg(second) : num_clone(second);
                char *xs = num_to_c_string(x), *ys = num_to_c_string(y);
                require(xs && ys && !mpz_set_str(a, xs, 10) && !mpz_set_str(b, ys, 10));
                require(num_kronecker(x, y) == mpz_kronecker(a, b));
                if (mpz_sgn(b) > 0 && mpz_odd_p(b))
                    require(num_jacobi(x, y) == mpz_jacobi(a, b));
                free(xs);
                free(ys);
                num_destroy(&x);
                num_destroy(&y);
            }
            num_destroy(&first);
            num_destroy(&second);
        }
    }
    context = "radix packing across stack and heap workspace boundaries";
    const unsigned large_bits[] = {4096, 4097, 8193};
    const unsigned packed_bases[] = {2, 4, 8, 16, 32};
    for (size_t i = 0; i < sizeof(large_bits) / sizeof(*large_bits); ++i) {
        mpz_set_ui(a, 1);
        mpz_mul_2exp(a, a, large_bits[i]);
        mpz_sub_ui(a, a, 19);
        for (unsigned sign = 0; sign < 2; ++sign) {
            if (sign)
                mpz_neg(a, a);
            number_t number = from_reference(a);
            for (size_t j = 0; j < sizeof(packed_bases) / sizeof(*packed_bases); ++j) {
                unsigned base = packed_bases[j];
                char *actual = num_to_base(number, base), *reference = mpz_get_str(NULL, (int)base, a);
                require(actual && reference && !strcmp(actual, reference));
                consume(num_create_from_base(actual, base), a);
                free(actual);
                free(reference);
            }
            num_destroy(&number);
        }
    }
    num_random_free(random);
    context = "symbol batches near shared prefixes, large quotients and word-boundary shifts";
    const unsigned boundaries[] = {63, 64, 65, 127, 128, 129, 191, 192, 193, 255, 256, 257,
                                   511, 512, 513, 1023, 1024, 2048, 4096};
    mpz_t centre, delta;
    mpz_inits(centre, delta, NULL);
    for (size_t index = 0; index < sizeof(boundaries) / sizeof(*boundaries); ++index) {
        unsigned bits = boundaries[index];
        mpz_set_ui(centre, 1);
        mpz_mul_2exp(centre, centre, bits);
        mpz_add_ui(centre, centre, 137);
        for (unsigned bit = 0; bit <= bits; bit += bit < 8 ? 1 : 17) {
            mpz_set_ui(delta, 1);
            mpz_mul_2exp(delta, delta, bit);
            for (unsigned form = 0; form < 3; ++form) {
                mpz_set(b, centre);
                if (form == 0)
                    mpz_add(a, centre, delta);
                else if (form == 1)
                    mpz_sub(a, centre, delta);
                else {
                    mpz_mul(a, centre, delta);
                    mpz_add_ui(a, a, 1);
                }
                for (unsigned signs = 0; signs < 4; ++signs) {
                    if (signs == 1 || signs == 3)
                        mpz_neg(a, a);
                    if (signs == 2)
                        mpz_neg(b, b);
                    number_t x = from_reference(a), y = from_reference(b);
                    require(num_kronecker(x, y) == mpz_kronecker(a, b));
                    if (mpz_sgn(b) > 0)
                        require(num_jacobi(x, y) == mpz_jacobi(a, b));
                    num_destroy(&x);
                    num_destroy(&y);
                }
            }
        }
    }
    mpz_clears(centre, delta, NULL);
    context = "factor removal";
    for (long x = -300; x <= 300; ++x) {
        if (!x)
            continue;
        for (long y = 2; y < 20; ++y) {
            number_t number = num_create_from_long(x), factor = num_create_from_long(y), reduced = {0};
            size_t multiplicity = 99;
            require(!num_remove_factor(number, factor, &reduced, &multiplicity));
            mpz_set_si(a, x);
            mpz_set_si(b, y);
            mp_bitcnt_t expected = mpz_remove(a, a, b);
            require(multiplicity == expected);
            equal(reduced, a);
            num_destroy(&number);
            num_destroy(&factor);
            num_destroy(&reduced);
        }
    }
    context = "word-factor cancellation, full-width carries, signs and heap scratch";
    const uint64_t factors[] = {2, 3, 6, 65537, UINT64_C(1) << 63, UINT64_MAX - 1, UINT64_MAX - 58};
    const unsigned powers[] = {0, 1, 2, 3, 7, 16, 65, 127};
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t fi = 0; fi < sizeof(factors) / sizeof(*factors); ++fi) {
        mpz_set_ui(b, factors[fi]);
        for (size_t pi = 0; pi < sizeof(powers) / sizeof(*powers); ++pi) {
            mpz_pow_ui(source, b, powers[pi]);
            mpz_add_ui(a, b, 1);
            mpz_mul(source, source, a);
            for (unsigned signs = 0; signs < 4; ++signs) {
                mpz_abs(source, source);
                if (signs & 1)
                    mpz_neg(source, source);
                mp_bitcnt_t removed = mpz_remove(expected, source, b);
                number_t value = from_reference(source), factor = from_reference(b);
                if (signs & 2) {
                    number_t negative = num_neg(factor);
                    num_destroy(&factor);
                    factor = negative;
                }
                size_t actual = SIZE_MAX;
                require(!num_remove_factor(value, factor, &value, &actual));
                require(actual == removed && actual == powers[pi]);
                equal(value, expected);
                num_destroy(&value);
                num_destroy(&factor);
            }
        }
    }
    mpz_clears(source, expected, NULL);
    mpz_clears(a, b, NULL);
}

static void bit_conversion_cases(void)
{
    mpz_t a, b, want;
    mpz_inits(a, b, want, NULL);
    num_random_t *random = num_random_new(731);
    require(random != NULL);
    for (unsigned bits = 0; bits <= 1024; bits += 17) {
        number_t raw = num_random_bits(random, bits);
        char *text = num_to_c_string(raw);
        require(text && !mpz_set_str(a, text, 10));
        free(text);
        for (unsigned sign = 0; sign < 2; ++sign) {
            number_t number = sign ? num_neg(raw) : num_clone(raw);
            if (sign)
                mpz_neg(a, a);
            context = "bit queries with negative sign extension";
            size_t expected = mpz_sgn(a) < 0 ? SIZE_MAX : mpz_popcount(a);
            require(num_popcount(number) == expected);
            for (size_t start = 0; start < bits + 150; start += 13) {
                mp_bitcnt_t index = mpz_scan0(a, start);
                require(num_scan_bit(number, start, false) == (index == (mp_bitcnt_t)-1 ? SIZE_MAX : index));
                index = mpz_scan1(a, start);
                require(num_scan_bit(number, start, true) == (index == (mp_bitcnt_t)-1 ? SIZE_MAX : index));
                mpz_set(want, a);
                mpz_combit(want, start);
                consume(num_toggle_bit(number, start), want);
            }
            mpz_com(b, a);
            number_t other = from_reference(b);
            require(num_hamdist(number, other) == SIZE_MAX);
            num_destroy(&other);
            mpz_add_ui(b, a, 19);
            other = from_reference(b);
            mp_bitcnt_t distance = mpz_hamdist(a, b);
            require(num_hamdist(number, other) == (distance == (mp_bitcnt_t)-1 ? SIZE_MAX : distance));
            num_destroy(&other);
            context = "all radix round trips";
            for (unsigned base = 2; base <= 62; ++base) {
                char *actual = num_to_base(number, base), *reference = mpz_get_str(NULL, (int)base, a);
                require(actual && reference && !strcmp(actual, reference));
                number_t roundtrip = num_create_from_base(actual, base);
                equal(roundtrip, a);
                num_destroy(&roundtrip);
                free(actual);
                free(reference);
            }
            context = "byte interchange and checked conversions";
            size_t length = 0;
            require(!num_to_bytes(number, NULL, 0, &length));
            unsigned char bytes[256];
            require(length <= sizeof(bytes) && !num_to_bytes(number, bytes, sizeof(bytes), &length));
            number_t restored = num_create_from_bytes(bytes, length, num_sign(number) < 0);
            equal(restored, a);
            num_destroy(&restored);
            if (length) {
                size_t unchanged = 919;
                require(num_to_bytes(number, bytes, length - 1, &unchanged) == -1 && unchanged == 919);
            }
            long signed_value = 919;
            unsigned long unsigned_value = 919;
            bool signed_fits = mpz_fits_slong_p(a), unsigned_fits = mpz_fits_ulong_p(a);
            require(num_to_long(number, &signed_value) == signed_fits);
            require(num_to_ulong(number, &unsigned_value) == unsigned_fits);
            require(signed_value == (signed_fits ? mpz_get_si(a) : 919));
            require(unsigned_value == (unsigned_fits ? mpz_get_ui(a) : 919));
            long exponent, ref_exponent;
            double value = num_to_double_exp(number, &exponent), reference = mpz_get_d_2exp(&ref_exponent, a);
            require(value == reference && exponent == ref_exponent);
            num_destroy(&number);
        }
        num_destroy(&raw);
    }
    num_random_free(random);
    mpz_clears(a, b, want, NULL);
}

static void sequence_cases(void)
{
    context = "adjacent sequences and balanced products";
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    for (unsigned long n = 0; n <= 600; ++n) {
        number_t current = {0}, previous = {0};
        require(!num_fibonacci_pair(n, &current, &previous));
        mpz_fib2_ui(a, b, n);
        equal(current, a);
        equal(previous, b);
        num_destroy(&current);
        num_destroy(&previous);
        require(!num_lucas_pair(n, &current, &previous));
        mpz_lucnum2_ui(a, b, n);
        equal(current, a);
        equal(previous, b);
        num_destroy(&current);
        num_destroy(&previous);
        consume(num_lucas(n), a);
        for (unsigned long step = 1; step <= 9; ++step) {
            mpz_mfac_uiui(a, n, step);
            consume(num_multifactorial(n, step), a);
        }
        if (n <= 200) {
            mpz_primorial_ui(a, n);
            consume(num_primorial(n), a);
        }
    }
    context = "primorial sieve seed, word tails and automatic-to-heap boundaries";
    for (unsigned long n = 201; n <= 2113; ++n) {
        mpz_primorial_ui(a, n);
        consume(num_primorial(n), a);
    }
    const unsigned long sieve_boundaries[] = {4095, 4096, 4097, 65535, 65536, 65537, 100000};
    for (size_t i = 0; i < sizeof(sieve_boundaries) / sizeof(*sieve_boundaries); ++i) {
        mpz_primorial_ui(a, sieve_boundaries[i]);
        consume(num_primorial(sieve_boundaries[i]), a);
    }
    const unsigned long large_indices[] = {1000, 10000, 100000};
    for (size_t i = 0; i < sizeof(large_indices) / sizeof(*large_indices); ++i) {
        number_t current = {0}, previous = {0};
        unsigned long n = large_indices[i];
        require(!num_fibonacci_pair(n, &current, &previous));
        mpz_fib2_ui(a, b, n);
        equal(current, a);
        equal(previous, b);
        num_destroy(&current);
        num_destroy(&previous);
        require(!num_lucas_pair(n, &current, &previous));
        mpz_lucnum2_ui(a, b, n);
        equal(current, a);
        equal(previous, b);
        num_destroy(&current);
        num_destroy(&previous);
    }
    mpz_clears(a, b, NULL);
}

static void random_secure_cases(void)
{
    context = "deterministic generators and unbiased rejection";
    num_random_t *a = num_random_new(123), *b = num_random_new(123);
    require(a && b);
    unsigned buckets[7] = {0};
    number_t bound = num_create_from_long(7);
    for (unsigned i = 0; i < 7000; ++i) {
        number_t x = num_random_bits(a, i % 521), y = num_random_bits(b, i % 521);
        require(num_eq(x, y) && num_bit_length(x) <= i % 521);
        num_destroy(&x);
        num_destroy(&y);
    }
    for (unsigned i = 0; i < 7000; ++i) {
        number_t value = num_random_below(a, bound);
        unsigned long digit;
        require(num_to_ulong(value, &digit) && digit < 7);
        ++buckets[digit];
        num_destroy(&value);
    }
    for (unsigned i = 0; i < 7; ++i)
        require(buckets[i] > 800 && buckets[i] < 1200);
    num_destroy(&bound);
    for (unsigned bits = 0; bits < 1024; ++bits) {
        number_t value = num_random_runs(a, bits);
        require(num_is_valid(value) && num_bit_length(value) == bits);
        num_destroy(&value);
    }
    context = "fixed-schedule modular powers";
    mpz_t base, exponent, modulus, expected;
    mpz_inits(base, exponent, modulus, expected, NULL);
    for (unsigned bits = 2; bits <= 260; bits += 17) {
        for (unsigned trial = 0; trial < 12; ++trial) {
            number_t x = num_random_bits(a, bits), e = num_create_from_long(1 + trial * 19);
            number_t raw = num_random_bits(a, bits), m = num_set_bit(raw, 0);
            num_destroy(&raw);
            char *xt = num_to_c_string(x), *mt = num_to_c_string(m);
            require(xt && mt);
            mpz_set_str(base, xt, 10);
            mpz_set_str(modulus, mt, 10);
            mpz_set_ui(exponent, 1 + trial * 19);
            free(xt);
            free(mt);
            if (trial & 1) {
                number_t negative = num_neg(x);
                num_destroy(&x);
                x = negative;
                mpz_neg(base, base);
            }
            mpz_powm(expected, base, exponent, modulus);
            consume(num_powmod_sec(x, e, m), expected);
            num_destroy(&x);
            num_destroy(&e);
            num_destroy(&m);
        }
    }
    context = "multiword exponents use every secret bit";
    for (unsigned trial = 0; trial < 4; ++trial) {
        mpz_set_ui(base, 739);
        mpz_set_ui(modulus, 1);
        mpz_mul_2exp(modulus, modulus, 191 + trial);
        mpz_sub_ui(modulus, modulus, 19);
        mpz_set_ui(exponent, 1);
        mpz_mul_2exp(exponent, exponent, 129 + trial);
        mpz_add_ui(exponent, exponent, 173);
        number_t x = from_reference(base), e = from_reference(exponent), m = from_reference(modulus);
        mpz_powm(expected, base, exponent, modulus);
        consume(num_powmod_sec(x, e, m), expected);
        num_destroy(&x);
        num_destroy(&e);
        num_destroy(&m);
    }
    context = "full-width modulus carry and final subtraction boundaries";
    for (unsigned words = 1; words <= 8; ++words) {
        mpz_set_ui(modulus, 1);
        mpz_mul_2exp(modulus, modulus, 64 * words);
        mpz_sub_ui(modulus, modulus, 1);
        mpz_sub_ui(base, modulus, 1);
        mpz_set_ui(exponent, 1);
        mpz_mul_2exp(exponent, exponent, 65);
        for (unsigned parity = 0; parity < 2; ++parity) {
            if (parity)
                mpz_sub_ui(exponent, exponent, 1);
            number_t x = from_reference(base), e = from_reference(exponent), m = from_reference(modulus);
            mpz_powm(expected, base, exponent, modulus);
            consume(num_powmod_sec(x, e, m), expected);
            num_destroy(&x);
            num_destroy(&e);
            num_destroy(&m);
        }
    }
    context = "fixed windows across exponent-word and schedule boundaries";
    for (unsigned bits = 1; bits <= 1030; ++bits) {
        unsigned words = 1 + bits % 9;
        mpz_set_ui(modulus, 1);
        mpz_mul_2exp(modulus, modulus, 64 * words - bits % 13);
        mpz_sub_ui(modulus, modulus, 17);
        mpz_set_si(base, bits & 1 ? -739 : 739);
        for (unsigned pattern = 0; pattern < 3; ++pattern) {
            mpz_set_ui(exponent, 0);
            mpz_setbit(exponent, bits - 1);
            if (pattern == 1) {
                for (unsigned bit = 0; bit < bits; bit += 2)
                    mpz_setbit(exponent, bit);
            } else if (pattern == 2) {
                mpz_mul_2exp(exponent, exponent, 1);
                mpz_sub_ui(exponent, exponent, 1);
            }
            number_t x = from_reference(base), e = from_reference(exponent), m = from_reference(modulus);
            mpz_powm(expected, base, exponent, modulus);
            consume(num_powmod_sec(x, e, m), expected);
            num_destroy(&x);
            num_destroy(&e);
            num_destroy(&m);
        }
    }
    mpz_clears(base, exponent, modulus, expected, NULL);
    num_random_free(a);
    num_random_free(b);
}

/* Even progressions restore both binary factors before publishing one final owner. */
static void double_factorial_ownership_cases(void)
{
    context = "even double factorial primitive boundaries, allocation rollback and detached ownership";
    const unsigned long indices[] = {0, 2, 54, 56, 58, 64, 126, 128, 512, 4096};
    mpz_t expected;
    mpz_init(expected);
    for (size_t i = 0; i < sizeof(indices) / sizeof(*indices); ++i) {
        mpz_2fac_ui(expected, indices[i]);
        for (long budget = 0; budget <= 3; ++budget) {
            errno = 0;
            allocation_budget = budget;
            number_t value = num_multifactorial(indices[i], 2);
            allocation_budget = -1;
            if (num_is_valid(value))
                equal(value, expected);
            else
                require(errno == ENOMEM);
            if (indices[i] <= 56 || (indices[i] == 128 && budget >= 2))
                require(num_is_valid(value));
            num_destroy(&value);
        }
    }
    mpz_2fac_ui(expected, 128);
    number_t retained = {0};
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        number_t value = num_multifactorial(128, 2);
        require(num_is_valid(value));
        retained = num_scope_detach(value);
    }
    require(!num_scope_is_active());
    consume(retained, expected);
    errno = 0;
    number_t invalid = num_multifactorial(ULONG_MAX - 1, 2);
    require(!num_is_valid(invalid) && errno == EOVERFLOW);
    num_destroy(&invalid);
    mpz_clear(expected);
}

static void invalid_cases(void)
{
    context = "invalid inputs preserve outputs";
    number_t invalid = {0}, zero = num_new(), one = num_create_from_long(1), two = num_create_from_long(2);
    number_t q = num_create_from_long(77), r = num_create_from_long(88);
    require(num_divmod_round(one, zero, NUMBER_FLOOR, &q, &r) == -1);
    require(num_divmod_round(one, two, (number_round_t)99, &q, &r) == -1);
    long value;
    require(num_to_long(q, &value) && value == 77);
    require(num_to_long(r, &value) && value == 88);
    require(num_irootrem(one, 0, &q, &r) == -1);
    require(num_irootrem(one, 1, &q, &q) == -1);
    require(num_fibonacci_pair(30, &q, &q) == -1);
    require(num_lucas_pair(30, &q, NULL) == -1);
    require(!num_is_valid(num_multifactorial(3, 0)));
    require(!num_is_valid(num_create_from_base("1!", 16)));
    require(!num_is_valid(num_create_from_base("", 16)));
    require(!num_is_valid(num_create_from_base("2", 2)));
    require(!num_is_valid(num_create_from_base("11", 1)));
    require(!num_is_valid(num_create_from_bytes(NULL, 2, false)));
    require(num_to_base(invalid, 10) == NULL);
    require(num_scan_bit(invalid, 0, true) == SIZE_MAX);
    require(num_popcount(invalid) == SIZE_MAX);
    require(!num_is_valid(num_powmod_sec(one, zero, two)));
    require(!num_is_valid(num_random_bits(NULL, 10)));
    require(!num_is_valid(num_random_below(NULL, two)));
    require(!num_is_valid(num_random_runs(NULL, 10)));
    context = "unsigned root degrees do not narrow to int";
    number_t degree_root = {0}, degree_remainder = {0};
    require(!num_irootrem(zero, ULONG_MAX, &degree_root, &degree_remainder));
    require(num_is_zero(degree_root) && num_is_zero(degree_remainder));
    num_destroy(&degree_root);
    num_destroy(&degree_remainder);
    require(!num_irootrem(one, ULONG_MAX, &degree_root, &degree_remainder));
    require(num_is_one(degree_root) && num_is_zero(degree_remainder));
    num_destroy(&degree_root);
    num_destroy(&degree_remainder);
    context = "native signed minima and width predicates";
    number_t minimum = num_create_from_long(LONG_MIN), maximum = num_create_from_long(LONG_MAX);
    require(num_to_long(minimum, &value) && value == LONG_MIN);
    require(num_to_long(maximum, &value) && value == LONG_MAX);
    require(num_fits_integer(minimum, sizeof(long) * CHAR_BIT, true));
    require(!num_fits_integer(minimum, sizeof(long) * CHAR_BIT - 1, true));
    require(!num_fits_integer(minimum, sizeof(long) * CHAR_BIT, false));
    num_destroy(&minimum);
    num_destroy(&maximum);
    context = "heap-alias outputs rejected without mutation";
    number_t wide = num_factorial(90), alias = wide;
    require(num_irootrem(two, 1, &wide, &alias) == -1);
    require(num_fibonacci_pair(8, &wide, &alias) == -1);
    require(num_lucas_pair(8, &wide, &alias) == -1);
    require(num_divmod_round(two, one, NUMBER_TRUNCATE, &wide, &alias) == -1);
    num_destroy(&wide);
    num_destroy(&zero);
    num_destroy(&one);
    num_destroy(&two);
    num_destroy(&q);
    num_destroy(&r);
}

static void allocation_failure_cases(void)
{
    context = "allocation failures preserve owning destinations";
    number_t negative_wide = num_create_from_string("-340282366920938463463374607431768211455");
    number_t root_before = num_create_from_long(77), remainder_before = num_create_from_long(88);
    require(num_is_valid(negative_wide));
    allocation_budget = 0;
    int native_status = num_irootrem(negative_wide, 129, &root_before, &remainder_before);
    allocation_budget = -1;
    long unchanged_root, unchanged_remainder;
    if (native_status) {
        require(native_status == -1 && num_to_long(root_before, &unchanged_root) && unchanged_root == 77 &&
                num_to_long(remainder_before, &unchanged_remainder) && unchanged_remainder == 88);
    } else {
        /* Recycled storage can complete the operation without calling the failing allocator.
         * Here1<2^128-1<2^129 proves the truncated odd root is -1 and the remainder is input+1. */
        number_t expected_remainder = num_add_long(negative_wide, 1);
        require(num_eq(root_before, NUM_NEG_ONE) && num_eq(remainder_before, expected_remainder));
        num_destroy(&expected_remainder);
    }
    num_destroy(&negative_wide);
    num_destroy(&root_before);
    num_destroy(&remainder_before);
    number_t number = num_factorial(180), factor = num_create_from_long(3);
    number_t modulus = num_add_long(number, 1), exponent = num_create_from_long(173);
    number_t expected_root = num_iroot(number, 3), expected_power = num_powmod(number, exponent, modulus);
    number_t expected_sequence = num_lucas(1800);
    require(num_is_valid(expected_root) && num_is_valid(expected_power) && num_is_valid(expected_sequence));
    for (long budget = 0; budget < 48; ++budget) {
        allocation_budget = budget;
        number_t single_root = num_iroot(number, 3);
        allocation_budget = -1;
        require(!num_is_valid(single_root) || num_eq(single_root, expected_root));
        num_destroy(&single_root);
        number_t q = num_create_from_long(77), r = num_create_from_long(88);
        allocation_budget = budget;
        int status = num_irootrem(number, 3, &q, &r);
        allocation_budget = -1;
        if (status) {
            long x, y;
            require(num_to_long(q, &x) && x == 77 && num_to_long(r, &y) && y == 88);
        } else {
            require(num_eq(q, expected_root));
        }
        num_destroy(&q);
        num_destroy(&r);
        q = num_create_from_long(77);
        r = num_create_from_long(88);
        allocation_budget = budget;
        status = num_divmod_round(modulus, factor, NUMBER_CEILING, &q, &r);
        allocation_budget = -1;
        if (status) {
            long x, y;
            require(num_to_long(q, &x) && x == 77 && num_to_long(r, &y) && y == 88);
        } else {
            number_t product = num_mul(q, factor);
            number_t reconstructed = num_add(product, r);
            require(num_eq(reconstructed, modulus));
            require(num_sign(r) <= 0);
            num_destroy(&product);
            num_destroy(&reconstructed);
        }
        num_destroy(&q);
        num_destroy(&r);
        allocation_budget = budget;
        number_t result = num_lucas(1800);
        allocation_budget = -1;
        require(!num_is_valid(result) || num_eq(result, expected_sequence));
        num_destroy(&result);
        allocation_budget = budget;
        result = num_powmod_sec(number, exponent, modulus);
        allocation_budget = -1;
        require(!num_is_valid(result) || num_eq(result, expected_power));
        num_destroy(&result);
        allocation_budget = budget;
        char *text = num_to_base(number, 62);
        allocation_budget = -1;
        if (text) {
            result = num_create_from_base(text, 62);
            require(num_eq(result, number));
            num_destroy(&result);
            free(text);
        }
        size_t count = 999;
        q = num_create_from_long(77);
        allocation_budget = budget;
        status = num_remove_factor(number, factor, &q, &count);
        allocation_budget = -1;
        if (status) {
            long x;
            require(count == 999 && num_to_long(q, &x) && x == 77);
        } else {
            number_t power = num_create_from_long((long)count), f = num_pow(factor, power);
            result = num_mul(q, f);
            require(num_eq(result, number));
            num_destroy(&result);
            num_destroy(&power);
            num_destroy(&f);
        }
        num_destroy(&q);
    }
    num_destroy(&number);
    num_destroy(&factor);
    num_destroy(&modulus);
    num_destroy(&exponent);
    num_destroy(&expected_root);
    num_destroy(&expected_power);
    num_destroy(&expected_sequence);
}

static void decimal_allocation_cases(void)
{
    context = "decimal allocation failures preserve source digits and free unpublished text";
    const size_t lengths[] = {0, 1, 2, 31, 32, 33, 64, 128, 512};
    uint64_t words[512], state = UINT64_C(0x982371423b5a);
    for (size_t i = 0; i < sizeof(words) / sizeof(*words); ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        words[i] = state | 1;
    }
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        for (unsigned kind = 0; kind < 4; ++kind) {
            number_t value = kind & 2 ? num_new_with_arena(NULL) : num_new();
            require(num_is_valid(value) && num_set_words(&value, words, lengths[i], kind & 1));
            char *expected = num_to_c_string(value);
            require(expected != NULL);
            for (long budget = 0; budget < 4; ++budget) {
                errno = 0;
                allocation_budget = budget;
                char *text = num_to_c_string(value);
                int error = errno;
                allocation_budget = -1;
                require(text ? !strcmp(text, expected) : error == ENOMEM);
                free(text);
                require(num_word_count(&value) == lengths[i]);
                for (size_t j = 0; j < lengths[i]; ++j)
                    require(num_word(&value, j) == words[j]);
            }
            free(expected);
            num_destroy(&value);
        }
    }
}

static void mixed_word_exact_cases(void)
{
    char description[160];
    const uint64_t quotients[] = {0, 1, 2, UINT16_MAX, UINT64_C(1) << 32, UINT64_MAX};
    const uint64_t divisors[] = {0, 1, 2, 3, UINT64_C(0x100000001), UINT64_MAX};
    mpz_t product, expected, changed;
    mpz_inits(product, expected, changed, NULL);
    for (size_t i = 0; i < sizeof(quotients) / sizeof(*quotients); ++i) {
        for (size_t j = 0; j < sizeof(divisors) / sizeof(*divisors); ++j) {
            for (unsigned signs = 0; signs < 4; ++signs) {
                snprintf(description, sizeof(description), "mixed heap words: quotient row %zu, divisor row %zu, signs %u",
                         i, j, signs);
                context = description;
                mpz_set_ui(product, quotients[i]);
                mpz_mul_ui(product, product, divisors[j]);
                if (signs & 1)
                    mpz_neg(product, product);
                mpz_set_ui(expected, quotients[i]);
                if ((signs & 1) != ((signs >> 1) & 1))
                    mpz_neg(expected, expected);
                number_t a = from_reference(product), b = num_new_with_arena(NULL);
                require(num_is_valid(b) && num_set_words(&b, &divisors[j], 1, signs & 2));
                number_t factor = num_new_with_arena(NULL);
                require(num_is_valid(factor) && num_set_words(&factor, &quotients[i], 1, signs & 1));
                number_t multiplied = num_mul(factor, b);
                mpz_set(changed, product);
                if (signs & 2)
                    mpz_neg(changed, changed);
                equal(multiplied, changed);
                num_destroy(&multiplied);
                num_destroy(&factor);
                errno = 0;
                number_t result = num_divexact(a, b);
                if (divisors[j])
                    equal(result, expected);
                else
                    require(!num_is_valid(result) && errno == EDOM);
                num_destroy(&result);
                equal(a, product);
                require(num_word(&b, 0) == divisors[j]);
                if (divisors[j] > 1) {
                    mpz_add_ui(changed, product, 1);
                    number_t inexact = from_reference(changed);
                    errno = 0;
                    result = num_divexact(inexact, b);
                    require(!num_is_valid(result) && errno == EDOM);
                    equal(inexact, changed);
                    num_destroy(&result);
                    num_destroy(&inexact);
                }
                num_destroy(&a);
                num_destroy(&b);
            }
        }
    }
    mpz_clears(product, expected, changed, NULL);
}

static void exact_owner_cases(void)
{
    context = "checked quotient owners preserve inputs across allocation failures and scope exit";
    number_t divisor = num_create_from_string("340282366920938463463374607431768211457");
    number_t quotient = num_factorial(70), product = num_mul(divisor, quotient);
    number_t inexact = num_add_long(product, 1);
    require(num_is_valid(divisor) && num_is_valid(quotient) && num_is_valid(product) && num_is_valid(inexact));
    for (long budget = 0; budget < 8; ++budget) {
        errno = 0;
        allocation_budget = budget;
        number_t result = num_divexact(product, divisor);
        int error = errno;
        allocation_budget = -1;
        require(num_is_valid(result) ? num_eq(result, quotient) : error == ENOMEM);
        num_destroy(&result);
        errno = 0;
        allocation_budget = budget;
        result = num_divexact(inexact, divisor);
        error = errno;
        allocation_budget = -1;
        require(!num_is_valid(result) && (error == EDOM || error == ENOMEM));
        num_destroy(&result);
        number_t reconstructed = num_mul(divisor, quotient);
        require(num_eq(reconstructed, product));
        num_destroy(&reconstructed);
    }
    number_t retained = {0};
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        number_t result = num_divexact(product, divisor);
        require(num_eq(result, quotient));
        retained = num_scope_detach(result);
    }
    require(!num_scope_is_active() && num_eq(retained, quotient));
    num_destroy(&retained);
    num_destroy(&divisor);
    num_destroy(&quotient);
    num_destroy(&product);
    num_destroy(&inexact);

    context = "binary divisor normalisation retains an extra quotient capacity word";
    mpz_t denominator, expected, dividend;
    mpz_inits(denominator, expected, dividend, NULL);
    const unsigned powers[] = {64, 128, 256};
    const unsigned quotient_bits[] = {1, 127, 193, 511};
    for (size_t i = 0; i < sizeof(powers) / sizeof(*powers); ++i) {
        mpz_set_ui(denominator, 0);
        mpz_setbit(denominator, powers[i]);
        mpz_setbit(denominator, 63);
        for (size_t j = 0; j < sizeof(quotient_bits) / sizeof(*quotient_bits); ++j) {
            mpz_set_ui(expected, 1);
            mpz_setbit(expected, quotient_bits[j] - 1);
            mpz_mul(dividend, denominator, expected);
            number_t left = from_reference(dividend), right = from_reference(denominator);
            consume(num_divexact(left, right), expected);
            num_destroy(&left);
            num_destroy(&right);
        }
    }
    mpz_clears(denominator, expected, dividend, NULL);
}

static void signed_owner_cases(void)
{
    context = "independent signed copies retain allocation failure and temporary-scope policy";
    number_t original = num_factorial(70), negative = num_neg(original), retained = {0};
    require(num_is_valid(original) && num_is_valid(negative));
    for (long budget = 0; budget < 3; ++budget) {
        errno = 0;
        allocation_budget = budget;
        number_t result = num_neg(original);
        int error = errno;
        allocation_budget = -1;
        require(num_is_valid(result) ? num_eq(result, negative) : error == ENOMEM);
        num_destroy(&result);
        errno = 0;
        allocation_budget = budget;
        result = num_abs(negative);
        error = errno;
        allocation_budget = -1;
        require(num_is_valid(result) ? num_eq(result, original) : error == ENOMEM);
        num_destroy(&result);
    }
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        number_t result = num_neg(negative);
        require(num_eq(result, original));
        retained = num_scope_detach(result);
    }
    require(num_eq(retained, original) && !num_scope_is_active());
    num_destroy(&retained);
    num_destroy(&negative);
    num_destroy(&original);
}

static void shifted_owner_cases(void)
{
    context = "native shift promotion has at most one allocation and retains scoped ownership";
    const unsigned widths[] = {64, 128};
    const long distances[] = {1, 63, 64, 65, 73, 127, 128};
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); ++i) {
        mpz_set_ui(source, 1);
        mpz_mul_2exp(source, source, widths[i]);
        mpz_sub_ui(source, source, 1);
        number_t input = from_reference(source);
        for (size_t j = 0; j < sizeof(distances) / sizeof(*distances); ++j) {
            mpz_mul_2exp(expected, source, (unsigned long)distances[j]);
            for (long budget = 0; budget < 2; ++budget) {
                errno = 0;
                allocation_budget = budget;
                number_t shifted = number_shl_floor(input, distances[j]);
                int error = errno;
                allocation_budget = -1;
                if (num_is_valid(shifted)) {
                    equal(shifted, expected);
                } else {
                    require(!budget && mpz_sizeinbase(expected, 2) > 128 && error == ENOMEM);
                }
                num_destroy(&shifted);
                equal(input, source);
            }
            number_t retained = {0};
            {
                NUM_SCOPE(scope);
                require(scope != NULL);
                number_t shifted = number_shl_floor(input, distances[j]);
                equal(shifted, expected);
                retained = num_scope_detach(shifted);
            }
            require(!num_scope_is_active());
            equal(retained, expected);
            num_destroy(&retained);
        }
        num_destroy(&input);
    }
    mpz_clears(source, expected, NULL);
}

static void logical_owner_cases(void)
{
    context = "bounded logical owners retain exact widths, failure transactions and borrowed inputs";
    static const struct {
        number_t (*operation)(number_t, number_t);
        void (*reference)(mpz_ptr, mpz_srcptr, mpz_srcptr);
    } methods[] = {
        {num_bit_and, mpz_and},
        {num_bit_or, mpz_ior},
        {num_bit_xor, mpz_xor},
    };
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t left_count = 3; left_count <= 9; ++left_count) {
        for (size_t right_count = 2; right_count <= 9; ++right_count) {
            for (unsigned pattern = 0; pattern < 3; ++pattern) {
                mpz_set_ui(a, 1);
                mpz_mul_2exp(a, a, 64 * left_count);
                mpz_sub_ui(a, a, 1);
                mpz_set_ui(b, 1);
                mpz_mul_2exp(b, b, 64 * right_count - 1);
                if (pattern == 1)
                    mpz_add_ui(b, b, 1);
                else if (pattern == 2)
                    mpz_sub_ui(b, b, 1);
                number_t left = from_reference(a), right = from_reference(b);
                for (size_t method = 0; method < sizeof(methods) / sizeof(*methods); ++method) {
                    methods[method].reference(expected, a, b);
                    for (long budget = 0; budget <= 1; ++budget) {
                        errno = 0;
                        allocation_budget = budget;
                        number_t result = methods[method].operation(left, right);
                        int error = errno;
                        allocation_budget = -1;
                        if (num_is_valid(result))
                            equal(result, expected);
                        else
                            require(!budget && mpz_sizeinbase(expected, 2) > 128 && error == ENOMEM);
                        num_destroy(&result);
                        equal(left, a);
                        equal(right, b);
                    }
                }
                num_destroy(&left);
                num_destroy(&right);
            }
        }
        for (unsigned pattern = 0; pattern < 3; ++pattern) {
            mpz_set_ui(a, 1);
            mpz_mul_2exp(a, a, 64 * left_count - (pattern == 2));
            if (pattern == 0)
                mpz_sub_ui(a, a, 1);
            else if (pattern == 2)
                mpz_add_ui(a, a, 1);
            for (unsigned negative = 0; negative < 2; ++negative) {
                if (negative)
                    mpz_neg(a, a);
                number_t input = from_reference(a);
                mpz_com(expected, a);
                for (long budget = 0; budget <= 1; ++budget) {
                    errno = 0;
                    allocation_budget = budget;
                    number_t result = number_complement(input);
                    int error = errno;
                    allocation_budget = -1;
                    if (num_is_valid(result))
                        equal(result, expected);
                    else
                        require(!budget && error == ENOMEM);
                    num_destroy(&result);
                    equal(input, a);
                }
                num_destroy(&input);
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
}

static void logical_top_capture_cases(void)
{
    context = "logical compaction reuses the computed top digit of a shortened result";
    mpz_t source, other, expected;
    mpz_inits(source, other, expected, NULL);
    for (size_t count = 3; count <= 9; ++count) {
        mpz_set_ui(source, 1);
        mpz_mul_2exp(source, source, 64 * count);
        mpz_sub_ui(source, source, 1);
        number_t left = from_reference(source);
        for (size_t top = 0; top < count; ++top) {
            mpz_set(other, source);
            mpz_clrbit(other, 64 * top + 17);
            number_t right = from_reference(other);
            mpz_xor(expected, source, other);
            consume(num_bit_xor(left, right), expected);
            equal(left, source);
            equal(right, other);
            num_destroy(&right);
            mpz_set_ui(other, 1);
            mpz_mul_2exp(other, other, 64 * top + 17);
            right = from_reference(other);
            mpz_and(expected, source, other);
            consume(num_bit_and(left, right), expected);
            equal(left, source);
            equal(right, other);
            num_destroy(&right);
        }
        num_destroy(&left);
    }
    mpz_clears(source, other, expected, NULL);
}

static void symbol_normalisation_cases(void)
{
    context = "pair reciprocity preserves low-word zero reductions and whole-word shift parity";
    const unsigned widths[] = {64, 95, 126};
    const unsigned shifts[] = {0, 1, 2, 31, 32, 63, 64, 65, 95, 126, 127};
    mpz_t a, b, difference;
    mpz_inits(a, b, difference, NULL);
    for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
        for (unsigned low = 1; low <= 7; low += 2) {
            mpz_set_ui(b, low);
            mpz_setbit(b, widths[width]);
            for (size_t shift = 0; shift < sizeof(shifts) / sizeof(*shifts); ++shift) {
                mpz_set_ui(difference, 0);
                mpz_setbit(difference, shifts[shift]);
                for (unsigned subtract = 0; subtract < 2; ++subtract) {
                    if (subtract)
                        mpz_sub(a, b, difference);
                    else
                        mpz_add(a, b, difference);
                    for (unsigned negative = 0; negative < 2; ++negative) {
                        if (negative)
                            mpz_neg(a, a);
                        for (unsigned denominator_negative = 0; denominator_negative < 2; ++denominator_negative) {
                            if (denominator_negative)
                                mpz_neg(b, b);
                            number_t left = from_reference(a), right = from_reference(b);
                            require(num_kronecker(left, right) == mpz_kronecker(a, b));
                            if (!denominator_negative)
                                require(num_jacobi(left, right) == mpz_jacobi(a, b));
                            equal(left, a);
                            equal(right, b);
                            num_destroy(&left);
                            num_destroy(&right);
                        }
                        mpz_abs(b, b);
                    }
                }
            }
        }
    }
    mpz_clears(a, b, difference, NULL);
}

static void idempotent_bit_owner_cases(void)
{
    context = "unchanged signed bits retain independent owners, allocation failure and detached scope lifetimes";
    const struct {
        number_t (*operation)(number_t, size_t);
        void (*reference)(mpz_ptr, mp_bitcnt_t);
    } methods[] = {
        {num_set_bit, mpz_setbit},
        {num_clear_bit, mpz_clrbit},
    };
    mpz_t source, expected;
    mpz_inits(source, expected, NULL);
    for (size_t count = 3; count <= 9; ++count) {
        const size_t positions[] = {0, 1, 63, 64, 65, 127, 128, 64 * count - 1};
        for (unsigned pattern = 0; pattern < 3; ++pattern) {
            mpz_set_ui(source, 1);
            mpz_mul_2exp(source, source, 64 * count - 1);
            if (pattern == 1)
                mpz_sub_ui(source, source, 1);
            else if (pattern == 2)
                mpz_add_ui(source, source, 1);
            for (unsigned negative = 0; negative < 2; ++negative) {
                if (negative)
                    mpz_neg(source, source);
                for (size_t method = 0; method < sizeof(methods) / sizeof(*methods); ++method) {
                    for (size_t bit = 0; bit < sizeof(positions) / sizeof(*positions); ++bit) {
                        mpz_set(expected, source);
                        methods[method].reference(expected, positions[bit]);
                        for (long budget = 0; budget <= 1; ++budget) {
                            number_t input = from_reference(source);
                            errno = 0;
                            allocation_budget = budget;
                            number_t result = methods[method].operation(input, positions[bit]);
                            int error = errno;
                            allocation_budget = -1;
                            equal(input, source);
                            num_destroy(&input);
                            if (!num_is_valid(result))
                                require(!num_is_valid(result) && error == ENOMEM);
                            else
                                equal(result, expected);
                            if (budget)
                                require(num_is_valid(result));
                            num_destroy(&result);
                        }
                        number_t input = from_reference(source), retained = {0};
                        {
                            NUM_SCOPE(scope);
                            require(scope != NULL);
                            number_t result = methods[method].operation(input, positions[bit]);
                            equal(result, expected);
                            retained = num_scope_detach(result);
                        }
                        num_destroy(&input);
                        require(!num_scope_is_active());
                        equal(retained, expected);
                        num_destroy(&retained);
                    }
                }
            }
        }
    }
    mpz_clears(source, expected, NULL);
}

static void native_long_capture_cases(void)
{
    context = "native long construction retains canonical short values and both full-width limits without allocation";
    const long values[] = {LONG_MIN, LONG_MIN + 1, -65537, -65536, -32769, -32768, -1,
                           0, 1, 32767, 32768, 65535, 65536, LONG_MAX - 1, LONG_MAX};
    mpz_t expected;
    mpz_init(expected);
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        mpz_set_si(expected, values[i]);
        allocation_budget = 0;
        number_t result = num_create_from_long(values[i]);
        allocation_budget = -1;
        equal(result, expected);
        num_destroy(&result);
    }
    mpz_clear(expected);
}

static void primitive_long_conversion_cases(void)
{
    context = "checked long conversions cover every concrete primitive width without allocation or output mutation";
    const unsigned widths[] = {16, 16, 32, 32, 64, 64, 128, 128};
    const unsigned __int128 boundaries[] = {
        0, 1, 2, (unsigned long)LONG_MAX, (unsigned __int128)LONG_MAX + 1,
        (unsigned long)ULONG_MAX, (unsigned __int128)ULONG_MAX + 1,
        (unsigned __int128)(__int128)LONG_MIN, (unsigned __int128)-1, (unsigned __int128)1 << 127
    };
    uint64_t state = UINT64_C(0x95d40ba7823c61ef);
    for (size_t row = 0; row < sizeof(widths) / sizeof(*widths); ++row) {
        unsigned width = widths[row];
        bool signed_kind = (row & 1) != 0;
        unsigned __int128 mask = width == 128 ? ~(unsigned __int128)0 : ((unsigned __int128)1 << width) - 1;
        size_t count = width == 16 ? 65536 : 8192;
        for (size_t i = 0; i < count + sizeof(boundaries) / sizeof(*boundaries); ++i) {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            uint64_t low = state;
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            unsigned __int128 bits = (unsigned __int128)state << 64 | low;
            if (i >= count) bits = boundaries[i - count];
            else if (width == 16) bits = i;
            else if (width == 128 && i % 4 == 0) bits = low;
            else if (width == 128 && i % 4 == 1) bits = (unsigned __int128)(__int128)(int64_t)low;
            bits &= mask;
            bool negative = signed_kind && (bits >> (width - 1));
            __int128 extended = (__int128)(negative ? bits | ~mask : bits);
            bool signed_fits = negative ? extended >= LONG_MIN : bits <= LONG_MAX;
            bool unsigned_fits = !negative && bits <= ULONG_MAX;
            allocation_budget = 0;
            number_t number = number_primitive_backends[row].from_bits(bits);
            long signed_result = 919;
            unsigned long unsigned_result = 929;
            errno = EDOM;
            require(num_to_long(number, &signed_result) == signed_fits && errno == EDOM);
            require(num_to_ulong(number, &unsigned_result) == unsigned_fits && errno == EDOM);
            require(signed_result == (signed_fits ? (long)extended : 919));
            require(unsigned_result == (unsigned_fits ? (unsigned long)bits : 929));
            require(!num_to_long(number, NULL) && !num_to_ulong(number, NULL) && errno == EDOM);
            num_destroy(&number);
            allocation_budget = -1;
        }
    }
    number_t invalid = {0};
    long signed_result = 919;
    unsigned long unsigned_result = 929;
    errno = EDOM;
    require(!num_to_long(invalid, &signed_result) && signed_result == 919 && errno == EDOM);
    require(!num_to_ulong(invalid, &unsigned_result) && unsigned_result == 929 && errno == EDOM);
}

static void promoted_pair_cases(void)
{
    context = "negative pair promotion retains signed boundaries, transactional allocation and scoped lifetimes";
    const unsigned __int128 boundary = (unsigned __int128)1 << 127;
    const unsigned __int128 magnitudes[] = {boundary - 1, boundary, boundary + 1, ~(unsigned __int128)0};
    mpz_t expected;
    mpz_init(expected);
    for (size_t i = 0; i < sizeof(magnitudes) / sizeof(*magnitudes); ++i) {
        unsigned __int128 magnitude = magnitudes[i];
        const uint64_t words[] = {(uint64_t)magnitude, (uint64_t)(magnitude >> 64)};
        mpz_import(expected, 2, -1, sizeof(*words), 0, 0, words);
        mpz_neg(expected, expected);
        number_t input = num_integer_from_u128(magnitude - 1, false);
        require(num_is_valid(input));
        for (unsigned route = 0; route < 2; ++route) {
            for (long budget = 0; budget <= 1; ++budget) {
                errno = 0;
                allocation_budget = budget;
                number_t result = route ? number_complement(input) : num_integer_from_negative_u128(magnitude);
                int error = errno;
                allocation_budget = -1;
                if (num_is_valid(result))
                    equal(result, expected);
                else
                    require(!budget && magnitude > boundary && error == ENOMEM);
                num_destroy(&result);
                require(num_word(&input, 0) == (uint64_t)(magnitude - 1));
                require(num_word(&input, 1) == (uint64_t)((magnitude - 1) >> 64));
            }
            number_t retained = {0};
            {
                NUM_SCOPE(scope);
                require(scope != NULL);
                number_t result = route ? number_complement(input) : num_integer_from_negative_u128(magnitude);
                equal(result, expected);
                retained = num_scope_detach(result);
            }
            require(!num_scope_is_active());
            equal(retained, expected);
            num_destroy(&retained);
        }
        num_destroy(&input);
    }
    mpz_clear(expected);
}

static void captured_span_cases(void)
{
    context = "bounded imports preserve all words, zero tails, allocation failures and detached lifetimes";
    uint64_t words[20], original[20];
    mpz_t expected;
    mpz_init(expected);
    for (size_t count = 0; count <= 17; ++count) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            for (size_t i = 0; i < sizeof(words) / sizeof(*words); ++i)
                words[i] = i < count ? UINT64_C(0x8000000000000001) + 7 * i : 0;
            memcpy(original, words, sizeof(words));
            mpz_import(expected, count, -1, sizeof(*words), 0, 0, words);
            if (negative)
                mpz_neg(expected, expected);
            for (size_t tail = 0; tail <= 2; ++tail) {
                for (long budget = 0; budget <= 1; ++budget) {
                    errno = 0;
                    allocation_budget = budget;
                    number_t result = num_integer_from_words(words, count + tail, negative);
                    int error = errno;
                    allocation_budget = -1;
                    bool heap = count > 2 || (negative && count == 2);
                    if (num_is_valid(result))
                        equal(result, expected);
                    else
                        require(!budget && heap && error == ENOMEM);
                    num_destroy(&result);
                    require(!memcmp(words, original, sizeof(words)));
                }
            }
            number_t retained = {0};
            {
                NUM_SCOPE(scope);
                require(scope != NULL);
                number_t result = num_integer_from_words(words, count, negative);
                equal(result, expected);
                retained = num_scope_detach(result);
            }
            require(!num_scope_is_active());
            equal(retained, expected);
            num_destroy(&retained);
        }
    }
    mpz_set_ui(expected, 0);
    consume(num_integer_from_words(NULL, 0, true), expected);
    require(!num_is_valid(num_integer_from_words(NULL, 1, false)));
    mpz_clear(expected);
}

static void scoped_cases(void)
{
    context = "new families retain automatic cleanup and detached result lifetimes";
    num_random_t *random = num_random_new(9173);
    require(random != NULL);
    number_t retained = {0};
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        number_t source = num_random_bits(random, 512), cubed = num_pow_int(source, 3);
        number_t root = num_iroot(cubed, 3);
        require(num_eq(root, source));
        number_t current = {0}, previous = {0};
        require(!num_lucas_pair(2000, &current, &previous));
        number_t combined = num_addmul(current, root, previous);
        retained = num_scope_detach(combined);
    }
    require(!num_scope_is_active() && num_is_valid(retained));
    char *text = num_to_base(retained, 62);
    require(text != NULL);
    number_t restored = num_create_from_base(text, 62);
    require(num_eq(retained, restored));
    free(text);
    num_destroy(&retained);
    num_destroy(&restored);
    num_random_free(random);
}

int main(void)
{
    division_cases();
    word_congruence_cases();
    wide_division_cases();
    bounded_exact_cases();
    word_exact_cases();
    bounded_divisibility_cases();
    root_cases();
    symbol_cases();
    symbol_normalisation_cases();
    bit_conversion_cases();
    sequence_cases();
    double_factorial_ownership_cases();
    random_secure_cases();
    invalid_cases();
    allocation_failure_cases();
    decimal_allocation_cases();
    mixed_word_exact_cases();
    exact_owner_cases();
    signed_owner_cases();
    shifted_owner_cases();
    logical_owner_cases();
    logical_top_capture_cases();
    idempotent_bit_owner_cases();
    native_long_capture_cases();
    promoted_pair_cases();
    captured_span_cases();
    scoped_cases();
    primitive_long_conversion_cases();
    printf("Integer extensions: %zu assertions passed\n", assertions);
    return 0;
}
