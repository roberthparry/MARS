/**
 * @file test_integer_families.c
 * @brief Differential and independent boundary checks for the complete integer API families.
 *
 * Reference integers exercise signed comparisons, exact powers, modular identities,
 * infinite two's-complement operations, sequences and factor reconstruction. Native
 * rounding checks use an independently configured real reference in tests only.
 * Stateful ownership, aliases and invalid transactions remain explicit C fixtures.
 */
#include <errno.h>
#include <gmp.h>
#include <limits.h>
#include <math.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"

static size_t assertions;
static const char *context;
static uint64_t state = UINT64_C(0x2394a123790bc);

static void require(bool ok)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "Integer family failure in %s after %zu assertions\n", context, assertions);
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

static void equal(number2_t actual, mpz_srcptr expected)
{
    require(num2_is_valid(actual));
    require(num2_sign(actual) == mpz_sgn(expected));
    size_t count = mpz_sgn(expected) ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
    require(num2_word_count(&actual) == count);
    for (size_t i = 0; i < count; ++i)
        require(num2_word(&actual, i) == mpz_getlimbn(expected, (mp_size_t)i));
}

static void consume(number2_t actual, mpz_srcptr expected)
{
    equal(actual, expected);
    num2_destroy(&actual);
}

static number2_t from_reference(mpz_srcptr source)
{
    size_t count = mpz_sgn(source) ? (mpz_sizeinbase(source, 2) + 63) / 64 : 0;
    uint64_t words[512];
    require(count <= sizeof(words) / sizeof(*words));
    for (size_t i = 0; i < count; ++i)
        words[i] = mpz_getlimbn(source, (mp_size_t)i);
    number2_t value = num2_new();
    require(num2_is_valid(value) && num2_set_words(&value, words, count, mpz_sgn(source) < 0));
    return value;
}

static void check_pair(mpz_srcptr a, mpz_srcptr b)
{
    number2_t left = from_reference(a), right = from_reference(b);
    mpz_t want;
    mpz_init(want);
    context = "comparison and predicates";
    int order = mpz_cmp(a, b), sign = (order > 0) - (order < 0);
    require(num2_cmp(left, right) == sign);
    require(num2_eq(left, right) == (sign == 0));
    require(num2_lt(left, right) == (sign < 0) && num2_le(left, right) == (sign <= 0));
    require(num2_gt(left, right) == (sign > 0) && num2_ge(left, right) == (sign >= 0));
    require(num2_is_zero(left) == (mpz_sgn(a) == 0));
    require(num2_is_one(left) == (mpz_cmp_ui(a, 1) == 0));
    require(num2_is_exact(left) && num2_is_integer(left) && num2_is_real(left) && num2_is_finite(left));
    require(num2_bit_length(left) == (mpz_sgn(a) ? mpz_sizeinbase(a, 2) : 0));
    context = "unary signs and real components";
    mpz_neg(want, a);
    consume(num2_neg(left), want);
    mpz_abs(want, a);
    consume(num2_abs(left), want);
    consume(num2_conj(left), a);
    consume(num2_real_part(left), a);
    mpz_set_ui(want, 0);
    consume(num2_imag_part(left), want);
    mpz_set_si(want, mpz_sgn(a));
    consume(num2_sgn(left), want);
    context = "logical operations";
    mpz_and(want, a, b);
    consume(num2_bit_and(left, right), want);
    mpz_ior(want, a, b);
    consume(num2_bit_or(left, right), want);
    mpz_xor(want, a, b);
    consume(num2_bit_xor(left, right), want);
    mpz_com(want, a);
    consume(num2_bit_not(left), want);
    context = "LCM and modular reduction";
    mpz_lcm(want, a, b);
    consume(num2_lcm(left, right), want);
    if (mpz_sgn(b)) {
        mpz_mod(want, a, b);
        consume(num2_mod(left, right), want);
        bool invertible = mpz_invert(want, a, b) != 0;
        number2_t inverse = num2_modinv(left, right);
        require(num2_is_valid(inverse) == invertible);
        if (invertible)
            equal(inverse, want);
        num2_destroy(&inverse);
    }
    context = "Bezout transaction";
    number2_t gcd = {0}, x = {0}, y = {0};
    require(num2_gcdext(left, right, &gcd, &x, &y) == 0);
    mpz_gcd(want, a, b);
    equal(gcd, want);
    number2_t ax = num2_mul(left, x), by = num2_mul(right, y), sum = num2_add(ax, by);
    equal(sum, want);
    num2_destroy(&gcd);
    num2_destroy(&x);
    num2_destroy(&y);
    num2_destroy(&ax);
    num2_destroy(&by);
    num2_destroy(&sum);
    equal(left, a);
    equal(right, b);
    num2_destroy(&left);
    num2_destroy(&right);
    mpz_clear(want);
}

static void check_shifts(mpz_srcptr value)
{
    number2_t number = from_reference(value);
    mpz_t want;
    mpz_init(want);
    context = "signed shifts";
    const long distances[] = {-257, -129, -128, -65, -64, -63, -1, 0, 1, 31, 63, 64, 65, 127, 128, 257};
    for (size_t i = 0; i < sizeof(distances) / sizeof(*distances); ++i) {
        long bits = distances[i];
        if (bits >= 0)
            mpz_mul_2exp(want, value, (mp_bitcnt_t)bits);
        else
            mpz_fdiv_q_2exp(want, value, (mp_bitcnt_t)-bits);
        consume(num2_shl(number, bits), want);
        if (bits >= 0)
            mpz_fdiv_q_2exp(want, value, (mp_bitcnt_t)bits);
        else
            mpz_mul_2exp(want, value, (mp_bitcnt_t)-bits);
        consume(num2_shr(number, bits), want);
    }
    context = "bit editing and sign extension";
    const size_t positions[] = {0, 1, 15, 31, 63, 64, 65, 127, 128, 255, 512, 1024};
    for (size_t i = 0; i < sizeof(positions) / sizeof(*positions); ++i) {
        size_t bit = positions[i];
        require(num2_test_bit(number, bit) == (mpz_tstbit(value, bit) != 0));
        mpz_set(want, value);
        mpz_setbit(want, bit);
        consume(num2_set_bit(number, bit), want);
        mpz_set(want, value);
        mpz_clrbit(want, bit);
        consume(num2_clear_bit(number, bit), want);
    }
    require(num2_test_bit(number, SIZE_MAX) == (mpz_sgn(value) < 0));
    context = "nearest-even binary64 conversion";
    mpfr_t real;
    mpfr_init2(real, 2048);
    mpfr_set_z(real, value, MPFR_RNDN);
    double expected = mpfr_get_d(real, MPFR_RNDN), actual = num2_to_double(number);
    require(!memcmp(&actual, &expected, sizeof(actual)));
    mpfr_clear(real);
    num2_destroy(&number);
    mpz_clear(want);
}

static void check_powers(mpz_srcptr value, unsigned long exponent)
{
    number2_t number = from_reference(value), power = num2_create_from_long((long)exponent);
    mpz_t want, magnitude;
    mpz_inits(want, magnitude, NULL);
    context = "integer powers";
    mpz_pow_ui(want, value, exponent);
    consume(num2_pow_int(number, (int)exponent), want);
    consume(num2_pow(number, power), want);
    mpz_mul_si(want, value, -37);
    consume(num2_mul_long(number, -37), want);
    mpz_sub_ui(want, value, 37);
    consume(num2_add_long(number, -37), want);
    context = "integer square root";
    mpz_abs(magnitude, value);
    number2_t positive = from_reference(magnitude);
    mpz_sqrt(want, magnitude);
    consume(num2_isqrt(positive), want);
    mpz_mul(magnitude, want, want);
    number2_t square = from_reference(magnitude);
    consume(num2_isqrt(square), want);
    num2_destroy(&square);
    num2_destroy(&positive);
    context = "exact binary scaling";
    mpz_mul_2exp(want, value, 73);
    consume(num2_ldexp(number, 73), want);
    if (mpz_divisible_2exp_p(value, 3)) {
        mpz_tdiv_q_2exp(want, value, 3);
        consume(num2_ldexp(number, -3), want);
    } else {
        number2_t scaled = num2_ldexp(number, -3), numerator = {0}, denominator = {0};
        require(num2_get_fraction_parts(scaled, &numerator, &denominator));
        mpz_t common, divisor;
        mpz_inits(common, divisor, NULL);
        mpz_set_ui(divisor, 8);
        mpz_gcd(common, value, divisor);
        mpz_divexact(want, value, common);
        consume(numerator, want);
        mpz_divexact(want, divisor, common);
        consume(denominator, want);
        mpz_clears(common, divisor, NULL);
        num2_destroy(&scaled);
    }
    num2_destroy(&power);
    num2_destroy(&number);
    mpz_clears(want, magnitude, NULL);
}

static void check_bit_boundaries(void)
{
    mpz_t value, want;
    mpz_inits(value, want, NULL);
    for (size_t count = 2; count <= 16; ++count) {
        for (unsigned pattern = 0; pattern < 3; ++pattern) {
            mpz_set_ui(value, 1);
            mpz_mul_2exp(value, value, 64 * count);
            if (pattern == 0)
                mpz_sub_ui(value, value, 1);
            else if (pattern == 2)
                mpz_add_ui(value, value, 1);
            for (unsigned negative = 0; negative < 2; ++negative) {
                if (negative)
                    mpz_neg(value, value);
                check_shifts(value);
                context = "complement carry, borrow and primitive-width boundaries";
                number2_t input = from_reference(value);
                mpz_com(want, value);
                consume(num2_bit_not(input), want);
                equal(input, value);
                context = "whole-word negative shifts with an all-ones quotient";
                mpz_fdiv_q_2exp(want, value, 64);
                consume(num2_shr(input, 64), want);
                mpz_set_si(want, negative ? -1 : 0);
                consume(num2_shl(input, LONG_MIN), want);
                consume(num2_shr(input, LONG_MAX), want);
                equal(input, value);
                num2_destroy(&input);
            }
        }
    }
    mpz_clears(value, want, NULL);
}

/* Exhaust heap-to-primitive compaction and leading-word loss at every intra-word shift distance. */
static void check_heap_shift_tails(void)
{
    const size_t widths[] = {3, 4, 8};
    mpz_t input, expected;
    mpz_inits(input, expected, NULL);
    for (unsigned scoped = 0; scoped < 2; ++scoped) {
        num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
        require(!scoped || scope);
        for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
            for (unsigned pattern = 0; pattern < 2; ++pattern) {
                mpz_set_ui(input, 1);
                mpz_mul_2exp(input, input, pattern ? 64 * widths[width] : 64 * (widths[width] - 1));
                if (pattern)
                    mpz_sub_ui(input, input, 1);
                else
                    mpz_add_ui(input, input, 91);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    if (negative)
                        mpz_neg(input, input);
                    number2_t number = from_reference(input);
                    for (long whole = 0; whole < 5; ++whole) {
                        for (long rest = 0; rest < 64; ++rest) {
                            context = "heap shift tails, exact primitive compaction and scoped ownership";
                            long distance = 64 * whole + rest;
                            mpz_mul_2exp(expected, input, (mp_bitcnt_t)distance);
                            consume(num2_shl(number, distance), expected);
                            mpz_fdiv_q_2exp(expected, input, (mp_bitcnt_t)distance);
                            consume(num2_shr(number, distance), expected);
                            equal(number, input);
                        }
                    }
                    num2_destroy(&number);
                }
            }
        }
        num2_scope_leave(&scope);
    }
    mpz_clears(input, expected, NULL);
}

static void check_power_boundaries(void)
{
    const unsigned powers[] = {0, 1, 2, 3, 4, 5, 7, 8, 15, 16, 17, 31, 32, 33, 63, 64, 65};
    mpz_t value, want;
    mpz_inits(value, want, NULL);
    context = "alternating power buffers, native boundaries and recursive products";
    for (size_t count = 1; count <= 8; ++count) {
        for (unsigned pattern = 0; pattern < 3; ++pattern) {
            mpz_set_ui(value, 1);
            mpz_mul_2exp(value, value, 64 * count - 1);
            if (pattern == 0)
                mpz_sub_ui(value, value, 1);
            else if (pattern == 2)
                mpz_add_ui(value, value, 1);
            for (unsigned negative = 0; negative < 2; ++negative) {
                if (negative)
                    mpz_neg(value, value);
                number2_t input = from_reference(value);
                for (size_t i = 0; i < sizeof(powers) / sizeof(*powers); ++i) {
                    mpz_pow_ui(want, value, powers[i]);
                    consume(num2_pow_int(input, (int)powers[i]), want);
                    equal(input, value);
                }
                num2_destroy(&input);
            }
        }
    }
    context = "non-unit unaddressable powers and arbitrary-width unit exponents";
    number2_t exponent = num2_create_from_string("18446744073709551616");
    number2_t two = num2_create_from_long(2), minus_one = num2_create_from_long(-1), zero = num2_new();
    errno = 0;
    number2_t result = num2_pow(two, exponent);
    require(!num2_is_valid(result) && errno == EOVERFLOW);
    num2_destroy(&result);
    mpz_set_ui(want, 1);
    consume(num2_pow(minus_one, exponent), want);
    mpz_set_ui(want, 0);
    consume(num2_pow(zero, exponent), want);
    num2_destroy(&zero);
    num2_destroy(&minus_one);
    num2_destroy(&two);
    num2_destroy(&exponent);
    mpz_clears(value, want, NULL);
}

static void check_modular_power(mpz_srcptr base, mpz_srcptr modulus, size_t trial)
{
    if (!mpz_sgn(modulus))
        return;
    mpz_t positive, power, want;
    mpz_inits(positive, power, want, NULL);
    mpz_abs(positive, modulus);
    mpz_set_ui(power, trial);
    if (trial & 1)
        mpz_setbit(power, 70);
    context = "modular exponentiation";
    number2_t a = from_reference(base), b = from_reference(power), m = from_reference(positive);
    mpz_powm(want, base, power, positive);
    consume(num2_powmod(a, b, m), want);
    num2_destroy(&a);
    num2_destroy(&b);
    num2_destroy(&m);
    mpz_clears(positive, power, want, NULL);
}

static void check_sequences(void)
{
    mpz_t want;
    mpz_init(want);
    context = "factorial and Fibonacci";
    for (unsigned long n = 0; n <= 256; ++n) {
        mpz_fac_ui(want, n);
        consume(num2_factorial(n), want);
        mpz_fib_ui(want, n);
        consume(num2_fibonacci(n), want);
        if (n <= 32) {
            mpz_ui_pow_ui(want, 10, n);
            consume(num2_pow10((int)n), want);
        }
    }
    mpz_fac_ui(want, 2048);
    consume(num2_factorial(2048), want);
    context = "paired factorial batches across native, carry and tree boundaries";
    for (unsigned long n = 35; n <= 1025; n += 7) {
        mpz_fac_ui(want, n);
        consume(num2_factorial(n), want);
    }
    errno = 0;
    number2_t oversized = num2_factorial(ULONG_MAX);
    require(!num2_is_valid(oversized) && errno == EOVERFLOW);
    num2_destroy(&oversized);
    mpz_fib_ui(want, 10000);
    consume(num2_fibonacci(10000), want);
    context = "integer binomial coefficients";
    for (long upper = -24; upper <= 64; ++upper) {
        number2_t n = num2_create_from_long(upper);
        mpz_t reference;
        mpz_init_set_si(reference, upper);
        for (long lower = -1; lower <= 66; ++lower) {
            number2_t k = num2_create_from_long(lower);
            if (lower < 0)
                mpz_set_ui(want, 0);
            else
                mpz_bin_ui(want, reference, (unsigned long)lower);
            consume(num2_binomial(n, k), want);
            num2_destroy(&k);
        }
        mpz_clear(reference);
        num2_destroy(&n);
    }
    number2_t wide = num2_create_from_string("340282366920938463463374607431768211456");
    number2_t k = num2_create_from_long(7);
    mpz_t reference;
    mpz_init_set_str(reference, "340282366920938463463374607431768211456", 10);
    mpz_bin_ui(want, reference, 7);
    consume(num2_binomial(wide, k), want);
    require(!num2_is_valid(num2_binomial((number2_t){0}, k)));
    num2_destroy(&k);
    k = num2_create_from_long(-1);
    number2_t too_large = num2_binomial(k, wide);
    require(!num2_is_valid(too_large) && errno == EOVERFLOW);
    num2_destroy(&too_large);
    num2_destroy(&k);
    num2_destroy(&wide);
    mpz_clear(reference);
    context = "independent coin-count partition reference";
    mpz_t partitions[151];
    for (size_t i = 0; i <= 150; ++i)
        mpz_init(partitions[i]);
    mpz_set_ui(partitions[0], 1);
    for (size_t coin = 1; coin <= 150; ++coin)
        for (size_t n = coin; n <= 150; ++n)
            mpz_add(partitions[n], partitions[n], partitions[n - coin]);
    for (size_t n = 0; n <= 150; ++n) {
        number2_t input = num2_create_from_long((long)n);
        consume(num2_partition(input), partitions[n]);
        num2_destroy(&input);
        mpz_clear(partitions[n]);
    }
    number2_t negative = num2_create_from_long(-3);
    mpz_set_ui(want, 0);
    consume(num2_partition(negative), want);
    num2_destroy(&negative);
    mpz_clear(want);
}

static void check_primes(void)
{
    context = "deterministic word primality and neighbours";
    for (long i = -10; i < 3000; ++i) {
        bool prime = i >= 2;
        for (long divisor = 2; prime && divisor <= i / divisor; ++divisor)
            if (!(i % divisor))
                prime = false;
        number2_t value = num2_create_from_long(i);
        require(num2_is_prime(value) == prime);
        require(num2_prove_prime(value) == (prime ? NUMBER2_PRIMALITY_PRIME : NUMBER2_PRIMALITY_COMPOSITE));
        if (i <= 128) {
            mpz_t reference;
            mpz_init_set_si(reference, i);
            mpz_nextprime(reference, reference);
            consume(num2_next_prime(value), reference);
            if (i > 2) {
                long previous = i - 1;
                for (;;) {
                    bool found = previous >= 2;
                    for (long d = 2; found && d <= previous / d; ++d)
                        if (!(previous % d))
                            found = false;
                    if (found)
                        break;
                    --previous;
                }
                mpz_set_si(reference, previous);
                consume(num2_prev_prime(value), reference);
            }
            mpz_clear(reference);
        }
        num2_destroy(&value);
    }
    const char *cases[] = {"341550071728321", "3825123056546413051", "18446744073709551557",
                           "18446744073709551615", "170141183460469231731687303715884105727"};
    mpz_t reference;
    mpz_init(reference);
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        number2_t value = num2_create_from_string(cases[i]);
        require(mpz_set_str(reference, cases[i], 10) == 0);
        require(num2_is_prime(value) == (mpz_probab_prime_p(reference, 50) != 0));
        if (i == 4)
            require(num2_prove_prime(value) == NUMBER2_PRIMALITY_UNKNOWN);
        num2_destroy(&value);
    }
    context = "complete factor reconstruction and owned entries";
    const char *inputs[] = {"1", "2", "360", "1000036000099", "18446744073709551615",
                            "18446744073709551616", "340282366920938463463374607431768211456"};
    for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
        number2_t value = num2_create_from_string(inputs[i]);
        number2_factors_t *factors = num2_factors(value);
        require(factors != NULL);
        num2_destroy(&value);
        number2_t product = num2_create_from_long(1);
        for (size_t j = 0; j < factors->count; ++j) {
            require(num2_is_prime(factors->items[j].prime) && factors->items[j].exponent > 0);
            if (j)
                require(num2_lt(factors->items[j - 1].prime, factors->items[j].prime));
            number2_t term = num2_pow_int(factors->items[j].prime, (int)factors->items[j].exponent);
            number2_t next = num2_mul(product, term);
            num2_destroy(&term);
            num2_destroy(&product);
            product = next;
        }
        require(mpz_set_str(reference, inputs[i], 10) == 0);
        consume(product, reference);
        num2_factors_free(factors);
    }
    num2_factors_free(NULL);
    mpz_clear(reference);
}

static void check_modulus_boundaries(void)
{
    context = "direct residues, divisor normalisation, signs and borrowed inputs";
    static const size_t widths[] = {1, 2, 3, 4, 8, 32, 300};
    mpz_t divisor, numerator, quotient, tail, expected, zero;
    mpz_inits(divisor, numerator, quotient, tail, expected, zero, NULL);
    for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
        for (unsigned shape = 0; shape < 3; ++shape) {
            mpz_set_ui(divisor, 1);
            mpz_mul_2exp(divisor, divisor, 64 * (widths[width] - 1) + (shape ? 63 : 0));
            if (shape == 2) {
                mpz_mul_2exp(divisor, divisor, 1);
                mpz_sub_ui(divisor, divisor, 1);
            } else {
                mpz_add_ui(divisor, divisor, 51);
            }
            for (unsigned power = 0; power < 4; ++power) {
                mpz_set_ui(quotient, power);
                if (power == 3) {
                    mpz_mul_2exp(quotient, quotient, 130);
                    mpz_add_ui(quotient, quotient, 7);
                }
                for (unsigned remainder = 0; remainder < 4; ++remainder) {
                    mpz_set_ui(tail, remainder);
                    if (remainder == 2)
                        mpz_fdiv_q_2exp(tail, divisor, 1);
                    else if (remainder == 3)
                        mpz_sub_ui(tail, divisor, 1);
                    mpz_mul(numerator, divisor, quotient);
                    mpz_add(numerator, numerator, tail);
                    for (unsigned signs = 0; signs < 4; ++signs) {
                        if (signs & 1)
                            mpz_neg(numerator, numerator);
                        if (signs & 2)
                            mpz_neg(divisor, divisor);
                        number2_t a = from_reference(numerator), b = from_reference(divisor);
                        mpz_mod(expected, numerator, divisor);
                        consume(num2_mod(a, b), expected);
                        consume(num2_mod(b, b), zero);
                        equal(a, numerator);
                        equal(b, divisor);
                        num2_destroy(&a);
                        num2_destroy(&b);
                        if (signs & 1)
                            mpz_neg(numerator, numerator);
                        if (signs & 2)
                            mpz_neg(divisor, divisor);
                    }
                }
            }
        }
    }
    mpz_clears(divisor, numerator, quotient, tail, expected, zero, NULL);
}

static void check_lcm_boundaries(void)
{
    context = "bounded LCM cofactors, mixed widths and unchanged borrowed operands";
    static const size_t widths[] = {1, 2, 3, 4, 8, 32, 128};
    static const unsigned factor_bits[] = {0, 63, 127, 191};
    mpz_t left, right, common, expected;
    mpz_inits(left, right, common, expected, NULL);
    for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
        for (size_t factor = 0; factor < sizeof(factor_bits) / sizeof(*factor_bits); ++factor) {
            for (unsigned shape = 0; shape < 4; ++shape) {
                mpz_set_ui(common, 1);
                if (factor_bits[factor]) {
                    mpz_mul_2exp(common, common, factor_bits[factor]);
                    mpz_add_ui(common, common, 1);
                }
                mpz_set_ui(left, 1);
                mpz_mul_2exp(left, left, 64 * widths[width] - 1);
                mpz_add_ui(left, left, 3);
                mpz_set_ui(right, shape ? 19 : 1);
                if (shape == 2) {
                    mpz_mul_2exp(right, right, 64 * widths[width] - 3);
                    mpz_add_ui(right, right, 7);
                } else if (shape == 3) {
                    mpz_set(right, left);
                }
                mpz_mul(left, left, common);
                mpz_mul(right, right, common);
                mpz_lcm(expected, left, right);
                for (unsigned signs = 0; signs < 4; ++signs) {
                    if (signs & 1)
                        mpz_neg(left, left);
                    if (signs & 2)
                        mpz_neg(right, right);
                    number2_t a = from_reference(left), b = from_reference(right);
                    consume(num2_lcm(a, b), expected);
                    consume(num2_lcm(b, a), expected);
                    equal(a, left);
                    equal(b, right);
                    num2_destroy(&a);
                    num2_destroy(&b);
                    if (signs & 1)
                        mpz_neg(left, left);
                    if (signs & 2)
                        mpz_neg(right, right);
                }
            }
        }
    }
    mpz_clears(left, right, common, expected, NULL);
}

static void check_domains(void)
{
    context = "invalid domains and transactional output aliases";
    number2_t invalid = {0}, zero = num2_new(), one = num2_create_from_long(1), two = num2_create_from_long(2);
    require(!num2_is_integer(invalid) && !num2_is_exact(invalid) && !num2_is_real(invalid));
    require(!num2_is_finite(invalid) && !num2_is_zero(invalid) && !num2_is_one(invalid));
    require(!num2_eq(invalid, invalid) && !num2_lt(invalid, one) && !num2_le(invalid, one));
    require(!num2_gt(one, invalid) && !num2_ge(one, invalid));
    require(isnan(num2_to_double(invalid)));
    require(!num2_is_prime(invalid) && num2_prove_prime(invalid) == NUMBER2_PRIMALITY_UNKNOWN);
    number2_t negative = num2_create_from_long(-1);
    number2_t failures[] = {num2_neg(invalid), num2_abs(invalid), num2_isqrt(negative), num2_mod(one, zero),
                            num2_powmod(one, negative, two),
                            num2_powmod(one, one, zero), num2_modinv(zero, two), num2_prev_prime(two),
                            num2_sgn(invalid), num2_bit_not(invalid),
                            num2_bit_and(invalid, one), num2_bit_and(one, invalid),
                            num2_bit_or(invalid, one), num2_bit_or(one, invalid),
                            num2_bit_xor(invalid, one), num2_bit_xor(one, invalid),
                            num2_shl(invalid, LONG_MIN), num2_shr(invalid, LONG_MAX),
                            num2_shl(invalid, 1), num2_shr(invalid, -1),
                            num2_set_bit(invalid, 17), num2_clear_bit(invalid, 17)};
    for (size_t i = 0; i < sizeof(failures) / sizeof(*failures); ++i) {
        require(!num2_is_valid(failures[i]));
        num2_destroy(&failures[i]);
    }
    number2_t half = num2_create_from_frac(1, 2), tenth = num2_create_from_frac(1, 10);
    number2_t fractions[] = {num2_pow(two, negative), num2_pow_int(two, -1), num2_pow10(-1)};
    for (size_t i = 0; i < sizeof(fractions) / sizeof(*fractions); ++i) {
        require(num2_eq(fractions[i], i == 2 ? tenth : half));
        num2_destroy(fractions + i);
    }
    num2_destroy(&half);
    num2_destroy(&tenth);
    context = "extreme signed shift distances retain sign extension";
    number2_t shifted_zero = num2_shl(zero, LONG_MIN), shifted_positive = num2_shl(one, LONG_MIN);
    number2_t shifted_negative = num2_shl(negative, LONG_MIN), right_negative = num2_shr(negative, LONG_MAX);
    require(num2_eq(shifted_zero, zero) && num2_eq(shifted_positive, zero));
    require(num2_eq(shifted_negative, negative) && num2_eq(right_negative, negative));
    num2_destroy(&shifted_zero);
    num2_destroy(&shifted_positive);
    num2_destroy(&shifted_negative);
    num2_destroy(&right_negative);
    number2_t g = num2_create_from_long(17), x = num2_create_from_long(19), y = num2_create_from_long(23);
    require(num2_gcdext(one, two, &g, &g, &y) == -1);
    number2_t heap = num2_create_from_string("340282366920938463463374607431768211456"), alias = heap;
    require(num2_gcdext(one, two, &g, &heap, &alias) == -1);
    num2_destroy(&heap);
    require(num2_word(&g, 0) == 17 && num2_word(&x, 0) == 19 && num2_word(&y, 0) == 23);
    number2_t a = num2_create_from_long(-84), b = num2_create_from_long(30);
    require(num2_gcdext(a, b, &g, &a, &b) == 0);
    number2_t ax = num2_mul_long(a, -84), by = num2_mul_long(b, 30), sum = num2_add(ax, by);
    require(num2_eq(sum, g) && num2_word(&g, 0) == 6);
    num2_destroy(&ax);
    num2_destroy(&by);
    num2_destroy(&sum);
    num2_destroy(&g);
    num2_destroy(&x);
    num2_destroy(&y);
    num2_destroy(&a);
    num2_destroy(&b);
    require(num2_factors(zero) == NULL && num2_factors(negative) == NULL);
    number2_t unit = num2_pow_int(negative, INT_MIN);
    require(num2_is_one(unit));
    num2_destroy(&unit);
    unit = num2_shl(negative, LONG_MIN);
    require(num2_eq(unit, negative));
    num2_destroy(&unit);
    num2_destroy(&negative);
    num2_destroy(&zero);
    num2_destroy(&one);
    num2_destroy(&two);
}

/* Coin-by-coin counting independently verifies recurrence widths and multiword carries. */
static void check_partition_widths(void)
{
    context = "packed partition recurrence across primitive and multiword widths";
    const size_t indices[] = {151, 255, 256, 406, 407, 511, 512, 1023, 1024, 4095, 4096};
    mpz_t *reference = malloc(4097 * sizeof(*reference));
    require(reference != NULL);
    for (size_t i = 0; i <= 4096; ++i)
        mpz_init(reference[i]);
    mpz_set_ui(reference[0], 1);
    for (size_t coin = 1; coin <= 4096; ++coin)
        for (size_t i = coin; i <= 4096; ++i)
            mpz_add(reference[i], reference[i], reference[i - coin]);
    for (size_t j = 0; j < sizeof(indices) / sizeof(*indices); ++j) {
        number2_t input = num2_create_from_long((long)indices[j]);
        consume(num2_partition(input), reference[indices[j]]);
        num2_destroy(&input);
    }
    for (size_t i = 0; i <= 4096; ++i)
        mpz_clear(reference[i]);
    free(reference);
}

/* Independent high-bit constructions force exact logical results across every storage-width boundary. */
static void check_logical_result_widths(void)
{
    context = "logical cancellation, unequal inputs and exact result widths";
    static const size_t widths[] = {3, 4, 8, 17, 129};
    mpz_t a, b, low, expected;
    mpz_inits(a, b, low, expected, NULL);
    for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); ++i) {
        for (size_t tail = 0; tail <= 3 && tail < widths[i]; ++tail) {
            mpz_set_ui(low, 0);
            if (tail) {
                mpz_setbit(low, 64 * tail - 1);
                mpz_add_ui(low, low, 5);
            }
            for (unsigned shape = 0; shape < 3; ++shape) {
                for (unsigned signs = 0; signs < 4; ++signs) {
                    mpz_set(a, low);
                    mpz_setbit(a, 64 * widths[i] - 1);
                    mpz_set(b, shape == 0 ? a : low);
                    if (shape == 0)
                        mpz_xor(b, b, low);
                    else if (shape == 1)
                        mpz_setbit(b, 64 * widths[i] - 2);
                    if (signs & 1)
                        mpz_neg(a, a);
                    if (signs & 2)
                        mpz_neg(b, b);
                    number2_t left = from_reference(a), right = from_reference(b);
                    mpz_and(expected, a, b);
                    consume(num2_bit_and(left, right), expected);
                    consume(num2_bit_and(right, left), expected);
                    mpz_ior(expected, a, b);
                    consume(num2_bit_or(left, right), expected);
                    consume(num2_bit_or(right, left), expected);
                    mpz_xor(expected, a, b);
                    consume(num2_bit_xor(left, right), expected);
                    consume(num2_bit_xor(right, left), expected);
                    equal(left, a);
                    equal(right, b);
                    num2_destroy(&left);
                    num2_destroy(&right);
                }
            }
        }
    }
    mpz_clears(a, b, low, expected, NULL);
}

/* Exercise dense sign identities, sparse fallbacks and their native owner's narrow-result transfer. */
static void check_signed_logical_shapes(void)
{
    context = "signed logical shapes, scopes, input aliasing and primitive compaction";
    const size_t widths[] = {3, 4, 5, 8, 17, 129};
    number2_t (*const methods[])(number2_t, number2_t) = {num2_bit_and, num2_bit_or, num2_bit_xor};
    void (*const references[])(mpz_ptr, mpz_srcptr, mpz_srcptr) = {mpz_and, mpz_ior, mpz_xor};
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (size_t row = 0; row < sizeof(widths) / sizeof(*widths); ++row) {
        for (size_t column = 0; column < sizeof(widths) / sizeof(*widths); ++column) {
            for (unsigned pattern = 0; pattern < 9; ++pattern) {
                uint64_t first[129], second[129];
                for (size_t i = 0; i < widths[row]; ++i)
                    first[i] = pattern == 0 ? random_word() : pattern == 1 ? UINT64_MAX :
                               pattern == 2 ? UINT64_C(0x5555555555555555) : 0;
                for (size_t i = 0; i < widths[column]; ++i)
                    second[i] = pattern == 0 ? random_word() : pattern == 1 ? UINT64_MAX :
                                pattern == 2 ? UINT64_C(0xaaaaaaaaaaaaaaaa) : 0;
                first[widths[row] - 1] |= UINT64_C(1) << 63;
                second[widths[column] - 1] |= UINT64_C(1) << 63;
                if (pattern == 3 || pattern == 4 || pattern == 7) {
                    first[0] = 1;
                    second[0] = pattern == 4 ? UINT64_MAX : 1;
                } else if (pattern == 5) {
                    first[widths[row] / 2] = 1;
                    second[widths[column] / 2] = 2;
                } else if (pattern == 6) {
                    first[0] = UINT64_MAX;
                    second[0] = 1;
                } else if (pattern == 8) {
                    for (size_t i = 0; i < widths[row]; ++i)
                        first[i] = UINT64_C(0xaaaaaaaaaaaaaaaa);
                    for (size_t i = 0; i < widths[column]; ++i)
                        second[i] = UINT64_C(0x5555555555555555);
                    ++first[0];
                    ++second[0];
                }
                for (unsigned scoped = 0; scoped < 2; ++scoped) {
                    num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
                    require(!scoped || scope != NULL);
                    for (unsigned signs = 1; signs < 4; ++signs) {
                        mpz_import(a, widths[row], -1, sizeof(*first), 0, 0, first);
                        mpz_import(b, widths[column], -1, sizeof(*second), 0, 0, second);
                        if (signs & 1)
                            mpz_neg(a, a);
                        if (signs & 2)
                            mpz_neg(b, b);
                        number2_t left = from_reference(a), right = from_reference(b);
                        for (unsigned operation = 0; operation < 3; ++operation) {
                            references[operation](expected, a, b);
                            consume(methods[operation](left, right), expected);
                            consume(methods[operation](right, left), expected);
                            references[operation](expected, a, a);
                            consume(methods[operation](left, left), expected);
                        }
                        equal(left, a);
                        equal(right, b);
                        num2_destroy(&left);
                        num2_destroy(&right);
                    }
                    num2_scope_leave(&scope);
                }
            }
        }
    }
    mpz_clears(a, b, expected, NULL);
}

/* Exercise existing and newly added integer families before any representation change. */
int main(void)
{
    check_signed_logical_shapes();
    context = "initialisation";
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    for (long left = -24; left <= 24; ++left) {
        mpz_set_si(a, left);
        for (long right = -12; right <= 12; ++right) {
            mpz_set_si(b, right);
            check_pair(a, b);
        }
        check_shifts(a);
        check_powers(a, (unsigned long)(left + 24) % 9);
    }
    for (size_t trial = 0; trial < 160; ++trial) {
        uint64_t words[8];
        size_t count = trial % 8 + 1;
        for (size_t i = 0; i < count; ++i)
            words[i] = random_word();
        mpz_import(a, count, -1, sizeof(*words), 0, 0, words);
        for (size_t i = 0; i < count; ++i)
            words[i] = random_word();
        mpz_import(b, count, -1, sizeof(*words), 0, 0, words);
        if (trial & 1)
            mpz_neg(a, a);
        if (trial & 2)
            mpz_neg(b, b);
        check_pair(a, b);
        check_shifts(a);
        check_powers(a, trial % 7);
        check_modular_power(a, b, trial);
    }
    context = "wide binary64 ties and overflow";
    const unsigned positions[] = {52, 53, 54, 63, 64, 127, 128, 1023, 1024, 1087};
    for (size_t i = 0; i < sizeof(positions) / sizeof(*positions); ++i) {
        mpz_set_ui(a, 1);
        mpz_mul_2exp(a, a, positions[i]);
        mpz_add_ui(a, a, 1);
        check_shifts(a);
        mpz_neg(a, a);
        check_shifts(a);
    }
    check_bit_boundaries();
    check_heap_shift_tails();
    check_power_boundaries();
    check_sequences();
    check_primes();
    check_modulus_boundaries();
    check_lcm_boundaries();
    check_domains();
    check_partition_widths();
    check_logical_result_widths();
    mpz_clears(a, b, NULL);
    printf("PASS integer families: %zu assertions\n", assertions);
    return 0;
}
