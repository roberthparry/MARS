/**
 * @file test_number_readme.c
 * @brief Runnable numeric documentation examples.
 *
 * Executes the number guide's examples and verifies their displayed values. The suite runs these after ordinary
 * numeric tests so documentation remains an executable usage reference.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <complex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "test_number.h"

static void number_readme_rational_basic(void)
{
    number_t a = num_create_from_frac(2, 3);
    number_t b = num_create_from_string("5/4");
    number_t product = num_mul(a, b);
    number_t want = num_create_from_frac(5, 6);
    ASSERT_TRUE(fmt_print("(2/3) * (5/4) = {product}\n", FMT(product)) >= 0);
    ASSERT_TRUE(num_eq(product, want));
    num_destroy(&a);
    num_destroy(&b);
    num_destroy(&product);
    num_destroy(&want);
}

static void number_readme_binomial_cardinality(void)
{
    number_t n = num_create_from_long(52);
    number_t k = num_create_from_long(5);
    number_t c = num_binomial(n, k);
    number_t want = num_create_from_long(2598960);
    ASSERT_TRUE(fmt_print("C(52, 5) = {c}\n", FMT(c)) >= 0);
    ASSERT_TRUE(num_eq(c, want));
    num_destroy(&n);
    num_destroy(&k);
    num_destroy(&c);
    num_destroy(&want);
}

void run_number_readme_mersenne_prime_search(void)
{
    static const unsigned want_exponents[] = {2, 3, 5, 7, 13, 17, 19, 31, 61, 89, 107, 127, 521, 607, 1279, 2203};
    number_t two = num_create_from_long(2);
    number_t one = num_create_from_long(1);
    unsigned found = 0u;

    /* Keep the documented search bounded for sequential memory checking. */
    for (unsigned p = 2u; p <= 2203u; ++p) {
        number_t exponent = num_create_from_long((long)p);

        if (num_is_prime(exponent)) {
            number_t mersenne_base = num_pow_int(two, (int)p);
            number_t mersenne = num_sub(mersenne_base, one);

            if (num_is_prime(mersenne)) {
                ASSERT_TRUE(found < (sizeof(want_exponents) / sizeof(want_exponents[0])));
                ASSERT_EQ_INT((int)p, (int)want_exponents[found]);
                if ((found % 4u) == 3u)
                    fmt_print("M_{p:<4d} is prime\n", FMT(p));
                else
                    fmt_print("M_{p:<4d} is prime    ", FMT(p));
                found++;
            }

            num_destroy(&mersenne);
            num_destroy(&mersenne_base);
        }

        num_destroy(&exponent);
    }

    ASSERT_EQ_INT((int)found, (int)(sizeof(want_exponents) / sizeof(want_exponents[0])));

    num_destroy(&two);
    num_destroy(&one);
}

static void number_readme_multiprecision_example(void)
{
    size_t saved_precision = num_get_default_prec_bits();
    const char *gamma_prefix = "1.19929782941531928552681533588795691209235255849";
    const char *lgamma_prefix = "0.18173624337757203797862933229995978550118791690";
    number_t x;
    number_t y;
    number_t gamma_x;
    number_t lgamma_y;

    ASSERT_EQ_INT(num_set_default_prec_bits(256u), 0);
    x = num_create_from_string("2.345");
    y = num_create_from_string("2.345");
    gamma_x = num_gamma(x);
    lgamma_y = num_lgamma(y);

    string_t *gamma_text = fmt_string("{gamma_x:.77n}", FMT(gamma_x));
    string_t *lgamma_text = fmt_string("{lgamma_y:.77n}", FMT(lgamma_y));
    ASSERT_TRUE(gamma_text && strncmp(string_c_str(gamma_text), gamma_prefix, strlen(gamma_prefix)) == 0);
    ASSERT_TRUE(lgamma_text && strncmp(string_c_str(lgamma_text), lgamma_prefix, strlen(lgamma_prefix)) == 0);
    ASSERT_TRUE(fmt_print("gamma(2.345)  = {gamma_x:.77n}\nlgamma(2.345) = {lgamma_y:.77n}\n",
        FMT(gamma_x),
        FMT(lgamma_y)) > 0);
    string_free(gamma_text);
    string_free(lgamma_text);

    num_destroy(&x);
    num_destroy(&y);
    num_destroy(&gamma_x);
    num_destroy(&lgamma_y);
    ASSERT_EQ_INT(num_set_default_prec_bits(saved_precision), 0);
}

static void number_readme_complex_example(void)
{
    size_t saved_digits = num_get_default_prec_digits();
    number_t z;
    number_t exp_z;

    ASSERT_EQ_INT(num_set_default_prec_digits(50u), 0);
    z = num_create_from_string("1 + 1i");
    exp_z = num_exp(z);

    ASSERT_TRUE(!num_is_real(exp_z));
    ASSERT_TRUE(fmt_print("exp(1 + i) = {exp_z}\n", FMT(exp_z)) > 0);

    num_destroy(&z);
    num_destroy(&exp_z);
    ASSERT_EQ_INT(num_set_default_prec_digits(saved_digits), 0);
}

static void number_readme_struve_L_example(void)
{
    /* README example: modified Struve L (docs/number.md). */
    NUM_SCOPE(scope);
    number_t value = num_struve_L(NUM_ZERO, NUM_ONE);
    fmt_print("L_0(1) = {value:.16n}\n", FMT(value));
    char output[80];
    num_sprintf(output, sizeof(output), "L_0(1) = %.16n", value);
    ASSERT_TRUE(strcmp(output, "L_0(1) = 0.7102431859378909") == 0);
}

static void number_readme_bessel_I_example(void)
{
    /* README example: modified Bessel I (docs/number.md). */
    NUM_SCOPE(scope);
    number_t bessel = num_bessel_I(NUM_ZERO, NUM_ONE);
    fmt_print("I_0(1) = {bessel:.16n}\n", FMT(bessel));
    char output[80];
    num_sprintf(output, sizeof(output), "I_0(1) = %.16n", bessel);
    ASSERT_TRUE(strcmp(output, "I_0(1) = 1.266065877752008") == 0);
}

static void number_readme_struve_H_example(void)
{
    /* README example: ordinary Struve H (docs/number.md). */
    NUM_SCOPE(scope);
    number_t ordinary = num_struve_H(NUM_ZERO, NUM_ONE);
    fmt_print("H_0(1) = {ordinary:.15n}\n", FMT(ordinary));
    char output[80];
    num_sprintf(output, sizeof(output), "H_0(1) = %.15n", ordinary);
    ASSERT_TRUE(strcmp(output, "H_0(1) = 0.568656627048288") == 0);
}

static void number_readme_sgn_example(void)
{
    /* README example: real signs and complex directions (docs/number.md). */
    NUM_SCOPE(scope);
    number_t sign = num_sgn(num_create_from_frac(-2, 3));
    fmt_print("sgn(-2/3) = {value:.0f}\n", FMT(value, num_to_double(sign)));
    char output[80];
    snprintf(output, sizeof(output), "sgn(-2/3) = %.0f\n", num_to_double(sign));
    ASSERT_TRUE(strcmp(output, "sgn(-2/3) = -1\n") == 0);
    number_t direction = num_sgn(num_create_from_string("3+4i"));
    string_t *native = fmt_string("{direction:.1n}", FMT(direction));
    ASSERT_TRUE(native && !strcmp(string_c_str(native), "⅗ + ⅘i"));
    string_free(native);
    string_t *text = fmt_string("sgn(3 + 4i) = {direction:0.0}\n", FMT(direction));
    fmt_print("{text}", FMT(text));
    ASSERT_TRUE(text && !strcmp(string_c_str(text), "sgn(3 + 4i) = 0.6 + 0.8i\n"));
    string_free(text);
}

/* README example: exact physical definitions remain available at double precision. */
static void number_readme_physical_example(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(53);
    number_t numerator = {0}, denominator = {0};
    bool ok = num_get_fraction_parts(NUM_ELEMENTARY_CHARGE, &numerator, &denominator);
    ASSERT_TRUE(ok);
    string_t *top = num_to_string(numerator), *bottom = num_to_string(denominator);
    fmt_print("elementary charge: {top}/{bottom} C\n", FMT(top), FMT(bottom));
    ASSERT_TRUE(strcmp(string_c_str(top), "801088317") == 0);
    ASSERT_TRUE(strcmp(string_c_str(bottom), "5000000000000000000000000000") == 0);
    string_free(top);
    string_free(bottom);
    num_destroy(&numerator);
    num_destroy(&denominator);
    num_set_default_prec_bits(saved);
}

/* README example: shared Riemann zeta value and derivative (docs/number.md). */
static void number_readme_zeta_pair(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(256);
    number_t s = num_create_from_string("2.25"), derivative;
    number_t value = num_zeta_pair(s, &derivative);
    fmt_print("zeta(2.25) = {value:.6f}; derivative = {derivative:.6f}\n",
        FMT(value, num_to_double(value)),
        FMT(derivative, num_to_double(derivative)));
    char output[128];
    snprintf(output, sizeof output, "zeta(2.25) = %.6f; derivative = %.6f",
             num_to_double(value), num_to_double(derivative));
    ASSERT_TRUE(!strcmp(output, "zeta(2.25) = 1.460212; derivative = -0.580229"));
    num_destroy(&value);
    num_destroy(&derivative);
    num_destroy(&s);
    num_set_default_prec_bits(saved);
}

/* README example: named angles return native special values without replay context. */
static void number_readme_angles(void)
{
    NUM_SCOPE(scope);
    number_t sine = num_sin(NUM_PI);
    number_t cosine = num_cos(num_div(NUM_PI, NUM_TWO));
    number_t tangent = num_tan(num_div(NUM_PI, num_create_from_long(4)));
    string_t *output = fmt_string("sin(π) = {sine}\ncos(π/2) = {cosine}\ntan(π/4) = {tangent}\n",
                                  FMT(sine), FMT(cosine), FMT(tangent));
    if (output) fmt_print("{output}", FMT(output));
    TEST_ASSERT_TRUE(output && !strcmp(string_c_str(output), "sin(π) = 0\ncos(π/2) = 0\ntan(π/4) = 1\n"),
                     "native exact-angle README transcript");
    string_free(output);
}

static void number_readme_display_categories(void)
{
    number_t cosine = num_cos(NUM_ZERO), factorial = num_factorial(5);
    bool exact_storage = num_is_exact(cosine);
    bool floating_display = num_display_kind(cosine) == NUM_DISPLAY_FLOATING;
    bool factorial_exact = num_display_kind(factorial) == NUM_DISPLAY_EXACT;
    number_t decimal = num_create_from_double(79.25);
    number_t imaginary = num_mul(NUM_I, decimal), mixed = num_add(NUM_HALF, imaginary);
    bool mixed_display = num_display_kind(mixed) == NUM_DISPLAY_MIXED;
    bool real_exact = num_component_display(mixed, false) == NUM_DISPLAY_EXACT;
    bool imaginary_floating = num_component_display(mixed, true) == NUM_DISPLAY_FLOATING;
    int bytes = fmt_print("cos(0): exact storage={exact_storage}, floating display={floating_display}\n"
                          "5!: exact display={factorial_exact}\n"
                          "1/2 + 79.25i: mixed display={mixed_display}, real exact={real_exact}, "
                          "imaginary floating={imaginary_floating}\n",
                          FMT(exact_storage), FMT(floating_display), FMT(factorial_exact), FMT(mixed_display),
                          FMT(real_exact), FMT(imaginary_floating));
    num_destroy(&mixed);
    num_destroy(&imaginary);
    num_destroy(&decimal);
    num_destroy(&factorial);
    num_destroy(&cosine);
    ASSERT_TRUE(bytes >= 0 && exact_storage && floating_display && factorial_exact &&
                mixed_display && real_exact && imaginary_floating);
}

/* Run the documented constant output with the ordinary self-contained README suite. */
void example_number_certified_constants(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(256);
    number_t catalan = num_const(NUM_CATALAN);
    number_t apery = num_const(NUM_APERY);
    int bytes = fmt_print("Catalan: {catalan:0.0(12)}\nApéry: {apery:0.0(12)}\n", FMT(catalan), FMT(apery));
    num_destroy(&catalan);
    num_destroy(&apery);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(bytes == (int)strlen("Catalan: 0.915965594177\nApéry: 1.202056903160\n"),
                     "README named constants produce the complete documented output");
}

/* README example: the complete imaginary-order root programme in docs/number.md. */
static void number_readme_general_root(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(256);
    number_t value = num_root(NUM_I, NUM_I);
    string_t *text = fmt_string("root(i, i): {value:0.0(12)}\n", FMT(value));
    TEST_ASSERT_TRUE(text && !strcmp(string_c_str(text), "root(i, i): 4.810477380965\n"),
                     "README imaginary-order root produces the documented principal value");
    int bytes = fmt_print("root(i, i): {value:0.0(12)}\n", FMT(value));
    TEST_ASSERT_TRUE(bytes == (int)strlen("root(i, i): 4.810477380965\n"), "README root output byte count");
    string_free(text);
    num_destroy(&value);
    num_set_default_prec_bits(saved);
}

void run_number_readme_example_tests(void)
{
    number_readme_rational_basic();
    number_readme_binomial_cardinality();
    number_readme_multiprecision_example();
    number_readme_complex_example();
    number_readme_struve_L_example();
    number_readme_bessel_I_example();
    number_readme_struve_H_example();
    run_number_bessel_y_readme_tests();
    number_readme_sgn_example();
    number_readme_physical_example();
    number_readme_zeta_pair();
    number_readme_angles();
    number_readme_display_categories();
    number_readme_general_root();
}
