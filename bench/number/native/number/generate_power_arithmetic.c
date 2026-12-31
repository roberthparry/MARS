/**
 * @file generate_power_arithmetic.c
 * @brief Independent oracle fixtures for exact arithmetic, powers and elementary numerical boundaries.
 *
 * GMP constructs canonical rational squares, products and quotients. MPFR and MPC round the original decimal
 * sources at each selected binary precision and evaluate powers, roots, Cartesian arithmetic and logarithms independently.
 * Rounded answers are exported as exact rational text, with signed zero retained separately in decimal notation.
 * This developer-only oracle writes SQL to standard output and never invokes Number or modifies
 * the shared test database. The --roots option exports only general principal-root cases, confirmed at two
 * independent working precisions. The --wide-elementary option exports guarded real and complex
 * elementary cases through 16384 bits; --wide-bessel exports the 8192-bit cylinder-grid boundary.
 * Ordinary builds and tests use the stored fixtures without these libraries.
 */
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void require(bool condition)
{
    if (!condition) {
        fputs("Power arithmetic reference generation failed\n", stderr);
        exit(1);
    }
}

static void rational_squares(void)
{
    static const char *const inputs[] = {
        "0/11", "17/1", "1/2", "-6/9", "7/13", "-7/13",
        "18446744073709551615/18446744073709551614",
        "340282366920938463463374607431768211457/18446744073709551616",
        "-340282366920938463463374607431768211457/18446744073709551616",
        "97128534091520311412078115857277804694847051212062325796074342369690095336188259720191897149915705664060543/"
        "68647976601306097149819007990813932172694353001433054093944634591855431833976560521225596406614545549772963"
    };
    mpq_t source, answer;
    mpq_inits(source, answer, NULL);
    for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
        require(mpq_set_str(source, inputs[i], 10) == 0);
        mpq_canonicalize(source);
        mpq_mul(answer, source, source);
        char *text = mpq_get_str(NULL, 10, answer);
        require(text != NULL);
        printf("    ('rational_square_%02zu','rational_square','%s','%s',32),\n", i, inputs[i], text);
        free(text);
    }
    mpq_clears(source, answer, NULL);
}

/* Equal cross factors cancel before products, including signs introduced by rational division. */
static void rational_cross_cancellations(void)
{
    static const unsigned widths[] = {16, 64, 65, 128, 129, 256, 512, 1024, 2048};
    mpz_t a, b, c;
    mpz_inits(a, b, c, NULL);
    mpq_t left, right, answer;
    mpq_inits(left, right, answer, NULL);
    puts("\n-- Independent exact products and quotients with one or two equal cross factors.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t w = 0; w < sizeof widths / sizeof *widths; ++w) {
        mpz_set_ui(a, 1); mpz_mul_2exp(a, a, widths[w]);
        mpz_add_ui(b, a, 1); mpz_add_ui(c, a, 3); mpz_sub_ui(a, a, 1);
        for (unsigned pattern = 0; pattern < 3; ++pattern)
            for (unsigned signs = 0; signs < 4; ++signs)
                for (unsigned divide = 0; divide < 2; ++divide) {
                    mpq_set_num(left, pattern == 1 ? b : a);
                    mpq_set_den(left, pattern == 1 ? a : b);
                    mpq_set_num(right, pattern == 1 ? a : pattern == 2 ? b : c);
                    mpq_set_den(right, pattern == 1 ? c : a);
                    if (signs & 1) mpq_neg(left, left);
                    if (signs & 2) mpq_neg(right, right);
                    if (divide) mpq_inv(right, right);
                    if (divide) mpq_div(answer, left, right);
                    else mpq_mul(answer, left, right);
                    char *x = mpq_get_str(NULL, 10, left), *y = mpq_get_str(NULL, 10, right);
                    char *expected = mpq_get_str(NULL, 10, answer);
                    require(x && y && expected);
                    printf("    ('rational_cross_%u_%u_%u_%u','rational_%s','%s;%s','%s',32)%c\n",
                           widths[w], pattern, signs, divide, divide ? "divide" : "multiply", x, y, expected,
                           w + 1 == sizeof widths / sizeof *widths && pattern == 2 && signs == 3 && divide ? '\n' : ',');
                    free(x); free(y); free(expected);
                }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpq_clears(left, right, answer, NULL);
    mpz_clears(a, b, c, NULL);
}

/* Signed extended reductions are checked against independent non-negative GCDs and their exact identity. */
static void integer_bezout_cases(void)
{
    static const unsigned widths[] = {16, 64, 65, 128, 256, 512, 1024, 2048};
    mpz_t a, b, gcd;
    mpz_inits(a, b, gcd, NULL);
    puts("\n-- Independent signed extended-GCD fixtures, including zero axes and common binary factors.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t w = 0; w < sizeof widths / sizeof *widths; ++w)
        for (unsigned pattern = 0; pattern < 4; ++pattern)
            for (unsigned signs = 0; signs < 4; ++signs) {
                mpz_set_ui(a, 1); mpz_mul_2exp(a, a, widths[w]); mpz_add_ui(a, a, 17);
                mpz_set_ui(b, 1); mpz_mul_2exp(b, b, widths[w] / 2 + 1); mpz_add_ui(b, b, 9);
                if (pattern == 1) { mpz_mul_2exp(a, a, 65); mpz_mul_2exp(b, b, 65); }
                if (pattern == 2) mpz_set_ui(a, 0);
                if (pattern == 3) mpz_set_ui(b, 0);
                if (signs & 1) mpz_neg(a, a);
                if (signs & 2) mpz_neg(b, b);
                mpz_gcd(gcd, a, b);
                char *x = mpz_get_str(NULL, 10, a), *y = mpz_get_str(NULL, 10, b);
                char *expected = mpz_get_str(NULL, 10, gcd);
                require(x && y && expected);
                printf("    ('integer_bezout_%u_%u_%u','integer_bezout','%s;%s','%s',32)%c\n",
                       widths[w], pattern, signs, x, y, expected,
                       w + 1 == sizeof widths / sizeof *widths && pattern == 3 && signs == 3 ? '\n' : ',');
                free(x); free(y); free(expected);
            }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpz_clears(a, b, gcd, NULL);
}

/* Emit the exact dyadic result rather than a decimal tolerance or a self-computed expectation. */
static void print_component(mpfr_srcptr value)
{
    if (mpfr_zero_p(value)) {
        fputs(mpfr_signbit(value) ? "-0.0" : "0.0", stdout);
        return;
    }
    require(mpfr_number_p(value));
    mpq_t exact;
    mpq_init(exact);
    mpfr_get_q(exact, value);
    char *text = mpq_get_str(NULL, 10, exact);
    require(text != NULL);
    fputs(text, stdout);
    free(text);
    mpq_clear(exact);
}

/* Both coordinates are rounded at the input precision before a single MPC result rounding. */
static void complex_powers(void)
{
    static const unsigned precisions[] = {2, 3, 16, 53, 106, 256, 512, 4096};
    static const unsigned exponents[] = {2, 3, 4, 7, 16, 31, 64};
    static const char *const inputs[][2] = {
        {"1.23456789", "0.125"}, {"-1.23456789", "0.875"}, {"1.23456789", "-0.875"},
        {"1.0", "1.0"}, {"1.0", "-1.0"}, {"1.0", "0.9999999999999999999999999"},
        {"1e30", "1e-30"}
    };
    mpc_t source, answer;
    mpc_init2(source, 2);
    mpc_init2(answer, 2);
    puts("\n-- Cartesian powers: independent MPC expectations, including exact cancellation and scale gaps.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpc_set_prec(source, precisions[p]);
        mpc_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(mpfr_set_str(mpc_realref(source), inputs[i][0], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(source), inputs[i][1], 10, MPFR_RNDN) == 0);
            for (size_t e = 0; e < sizeof exponents / sizeof *exponents; ++e) {
                mpc_pow_ui(answer, source, exponents[e], MPC_RNDNN);
                printf("    ('complex_power_%u_%zu_%zu','complex_integer_power','%u %u %s;%s','",
                       precisions[p], i, e, precisions[p], exponents[e], inputs[i][0], inputs[i][1]);
                print_component(mpc_realref(answer));
                putchar(';');
                print_component(mpc_imagref(answer));
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       i + 1 == sizeof inputs / sizeof *inputs && e + 1 == sizeof exponents / sizeof *exponents ?
                       '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(source);
    mpc_clear(answer);
}

/* Addition and subtraction cover ordinary, cancelling and widely separated component pairs. */
static void complex_sums(bool products)
{
    static const unsigned precisions[] = {2, 16, 53, 106, 256, 512, 1024, 4096};
    static const char *const inputs[][4] = {
        {"1.23456789", "0.125", "0.87654321", "-0.875"},
        {"1.00000000000000001", "-0.99999999999999999", "-1.0", "1.0"},
        {"1e300", "1e-300", "-1e299", "-1e-299"},
        {"-0.0", "0.0", "-0.0", "-0.0"},
        {"-1.23456789", "0.875", "-1.23456789", "0.875"},
        {"1.25", "1e-300", "1e-300", "1.25"}
    };
    mpc_t left, right, answer;
    mpc_init2(left, 2); mpc_init2(right, 2); mpc_init2(answer, 2);
    puts(products ? "\n-- Cartesian products: independently rounded MPC coordinates." :
                    "\n-- Cartesian sums: exact independently rounded MPC coordinates.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpc_set_prec(left, precisions[p]); mpc_set_prec(right, precisions[p]); mpc_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(mpfr_set_str(mpc_realref(left), inputs[i][0], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(left), inputs[i][1], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_realref(right), inputs[i][2], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(right), inputs[i][3], 10, MPFR_RNDN) == 0);
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                if (products) {
                    if (subtract) mpc_sqr(answer, left, MPC_RNDNN);
                    else mpc_mul(answer, left, right, MPC_RNDNN);
                } else {
                    if (subtract) mpc_sub(answer, left, right, MPC_RNDNN);
                    else mpc_add(answer, left, right, MPC_RNDNN);
                }
                printf("    ('complex_%s_%u_%zu_%u','complex_%s','%u 0 %s;%s|%s;%s','",
                       products ? "product" : "sum", precisions[p], i, subtract,
                       products ? subtract ? "square" : "multiply" : subtract ? "subtract" : "add", precisions[p],
                       inputs[i][0], inputs[i][1], inputs[i][2], inputs[i][3]);
                print_component(mpc_realref(answer)); putchar(';'); print_component(mpc_imagref(answer));
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       i + 1 == sizeof inputs / sizeof *inputs && subtract ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(left); mpc_clear(right); mpc_clear(answer);
}

/* Quotients include exact dyadic answers, cancellation and strongly unbalanced magnitudes. */
static void complex_quotients(void)
{
    static const unsigned precisions[] = {
        2, 16, 53, 106, 256, 512, 1024, 2031, 2032, 2033, 2047, 2048, 2049, 4095, 4096, 4097, 8192
    };
    static const char *const inputs[][4] = {
        {"1.23456789", "0.125", "0.87654321", "-0.875"},
        {"1.0", "1.0", "1.0", "-1.0"},
        {"1e300", "1e-300", "-1e299", "-1e-299"},
        {"-0.0", "0.0", "-0.0", "-1.0"},
        {"-1.23456789", "0.875", "-1.23456789", "0.875"},
        {"1.25", "1e-300", "1e-300", "1.25"},
        {"0.7", "0.125", "0.7", "0.125"},
        {"0.3", "0.4", "0.3", "0.4"},
        {"1.0", "0.0", "0.7", "0.125"}
    };
    mpc_t left, right, answer;
    mpc_init2(left, 2); mpc_init2(right, 2); mpc_init2(answer, 2);
    puts("\n-- Cartesian quotients: independently rounded MPC components and exact dyadic boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpc_set_prec(left, precisions[p]); mpc_set_prec(right, precisions[p]); mpc_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(mpfr_set_str(mpc_realref(left), inputs[i][0], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(left), inputs[i][1], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_realref(right), inputs[i][2], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(right), inputs[i][3], 10, MPFR_RNDN) == 0);
            for (unsigned inverse = 0; inverse < 2; ++inverse) {
                if (inverse) mpc_ui_div(answer, 1, right, MPC_RNDNN);
                else mpc_div(answer, left, right, MPC_RNDNN);
                printf("    ('complex_quotient_%u_%zu_%u','complex_%s','%u 0 %s;%s|%s;%s','",
                       precisions[p], i, inverse, inverse ? "reciprocal" : "divide", precisions[p],
                       inputs[i][0], inputs[i][1], inputs[i][2], inputs[i][3]);
                print_component(mpc_realref(answer)); putchar(';'); print_component(mpc_imagref(answer));
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       i + 1 == sizeof inputs / sizeof *inputs && inverse ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(left); mpc_clear(right); mpc_clear(answer);
}

/* Principal logarithmic powers retain the original rounded coordinates on both cut sides. */
static void complex_general_powers(bool wide_only)
{
    static const unsigned precisions[] = {2, 16, 53, 106, 256, 512, 768, 1024, 2048, 4096, 8192, 16384};
    static const char *const inputs[][4] = {
        {"0.7", "0.125", "0.7", "0.125"}, {"0.7", "-0.125", "-0.75", "0.25"},
        {"-1.2", "0.375", "0.5", "-0.125"}, {"-1.2", "-0.375", "1.25", "0.75"},
        {"1.0000000000000000001", "0.000125", "0.125", "-0.25"},
        {"-1.2", "-0.0", "0.5", "0.125"}, {"1.0", "1.0", "1.0", "1.0"},
        {"1e30", "1e-30", "0.7", "0.125"},
        {"-1.0", "0.0", "0.5", "0.125"}, {"-1.0", "-0.0", "1.0", "0.125"},
        {"-1.0", "0.0", "-0.5", "-0.25"}, {"0.0", "1.0", "1.0", "0.125"},
        {"0.0", "-1.0", "2.0", "0.125"}, {"-0.0", "1.0", "3.0", "-0.125"},
        {"0.0", "-1.0", "-4.0", "0.125"}, {"-1.0", "-0.0", "-2.0", "-0.125"}
    };
    mpc_t left, right, answer;
    mpc_init2(left, 2); mpc_init2(right, 2); mpc_init2(answer, 2);
    puts("\n-- Principal Cartesian powers: independent MPC values on ordinary, axial and separated-scale inputs.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        if (wide_only && precisions[p] < 8192) continue;
        mpc_set_prec(left, precisions[p]); mpc_set_prec(right, precisions[p]); mpc_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(mpfr_set_str(mpc_realref(left), inputs[i][0], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(left), inputs[i][1], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_realref(right), inputs[i][2], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(right), inputs[i][3], 10, MPFR_RNDN) == 0);
            mpc_pow(answer, left, right, MPC_RNDNN);
            printf("    ('complex_general_power_%u_%zu','complex_general_power','%u 0 %s;%s|%s;%s','",
                   precisions[p], i, precisions[p], inputs[i][0], inputs[i][1], inputs[i][2], inputs[i][3]);
            print_component(mpc_realref(answer)); putchar(';'); print_component(mpc_imagref(answer));
            printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                   i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(left); mpc_clear(right); mpc_clear(answer);
}

/* Adjacent admissible real bins and both imaginary signs protect inverse-hyperbolic enclosure boundaries. */
static void complex_acosh_cases(bool wide_only)
{
    static const unsigned precisions[] = {2, 16, 53, 106, 256, 512, 1024, 2048, 4096, 8192, 16384};
    static const char *const inputs[][2] = {
        {"1.24999999999999999", "0.125"}, {"1.25", "0.125"}, {"1.75", "-0.5"},
        {"2.0", "0.125"}, {"2.345", "0.125"}, {"2.345", "-0.125"},
        {"2.5", "0.99999999999"}, {"2.50000000000000001", "-0.5"},
        {"2.625", "0.5"}, {"2.6666666666666667", "0.0625"}
    };
    mpc_t source, answer;
    mpc_init2(source, 2); mpc_init2(answer, 2);
    puts("\n-- Cartesian acosh: independent MPC values on both sides of each bounded enclosure edge.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        if (wide_only && precisions[p] < 8192) continue;
        mpc_set_prec(source, precisions[p]); mpc_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(mpfr_set_str(mpc_realref(source), inputs[i][0], 10, MPFR_RNDN) == 0);
            require(mpfr_set_str(mpc_imagref(source), inputs[i][1], 10, MPFR_RNDN) == 0);
            mpc_acosh(answer, source, MPC_RNDNN);
            printf("    ('complex_acosh_%u_%zu','complex_acosh','%u 0 %s;%s|1.0;1.0','", precisions[p], i,
                   precisions[p], inputs[i][0], inputs[i][1]);
            print_component(mpc_realref(answer)); putchar(';'); print_component(mpc_imagref(answer));
            printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                   i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(source); mpc_clear(answer);
}

/* Keep exact primality expectations separate from whichever witness/proof route the owner selects. */
static void primality_cases(void)
{
    static const unsigned exponents[] = {67, 71, 79, 83, 89, 97, 101, 107, 113, 127, 128, 131, 521, 607};
    static const unsigned divisors[] = {3, 53, 101, 149, 191, 271};
    mpz_t value;
    mpz_init(value);
    puts("\n-- Independent primality fixtures cover whole Mersenne and screened-divisor families.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t i = 0; i < sizeof exponents / sizeof *exponents; ++i) {
        mpz_set_ui(value, 1); mpz_mul_2exp(value, value, exponents[i]); mpz_sub_ui(value, value, 1);
        char *text = mpz_get_str(NULL, 10, value);
        require(text != NULL);
        printf("    ('mersenne_prime_%u','integer_primality','%s','%u',32),\n",
               exponents[i], text, mpz_probab_prime_p(value, 80) != 0);
        free(text);
    }
    for (size_t i = 0; i < sizeof divisors / sizeof *divisors; ++i) {
        mpz_set_ui(value, 1); mpz_mul_2exp(value, value, 127); mpz_sub_ui(value, value, 1);
        mpz_mul_ui(value, value, divisors[i]);
        char *text = mpz_get_str(NULL, 10, value);
        require(text != NULL && !mpz_probab_prime_p(value, 80));
        printf("    ('screened_composite_%u','integer_primality','%s','0',32)%c\n",
               divisors[i], text, i + 1 == sizeof divisors / sizeof *divisors ? '\n' : ',');
        free(text);
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpz_clear(value);
}

/* Independent prime, composite, square and strong-pseudoprime fixtures exercise the complete wide policy. */
static void bpsw_cases(void)
{
    static const unsigned widths[] = {65, 80, 127, 128, 129, 255, 256, 511, 512, 513, 1024, 2048};
    static const unsigned offsets[] = {1, 3, 17, 739};
    static const char *const pseudoprimes[] = {
        "318665857834031151167461", "3317044064679887385961981"
    };
    mpz_t prime, value;
    mpz_inits(prime, value, NULL);
    puts("\n-- Wide primality: independently checked squares, strong pseudoprimes and prime neighbours.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t w = 0; w < sizeof widths / sizeof *widths; ++w) {
        for (size_t o = 0; o < sizeof offsets / sizeof *offsets; ++o) {
            mpz_set_ui(prime, 1); mpz_mul_2exp(prime, prime, widths[w] - 1);
            mpz_add_ui(prime, prime, offsets[o]); mpz_nextprime(prime, prime);
            for (unsigned form = 0; form < 5; ++form) {
                if (!form) mpz_set(value, prime);
                else if (form == 1) mpz_sub_ui(value, prime, 2);
                else if (form == 2) mpz_add_ui(value, prime, 2);
                else if (form == 3) mpz_mul(value, prime, prime);
                else { mpz_add_ui(value, prime, 2); mpz_mul(value, value, prime); }
                char *text = mpz_get_str(NULL, 10, value);
                require(text != NULL);
                printf("    ('bpsw_%u_%u_%u','integer_primality','%s','%u',32),\n",
                       widths[w], offsets[o], form, text, mpz_probab_prime_p(value, 80) != 0);
                free(text);
            }
        }
    }
    for (size_t i = 0; i < sizeof pseudoprimes / sizeof *pseudoprimes; ++i) {
        require(!mpz_set_str(value, pseudoprimes[i], 10) && !mpz_probab_prime_p(value, 80));
        printf("    ('bpsw_strong_pseudoprime_%zu','integer_primality','%s','0',32)%c\n", i,
               pseudoprimes[i], i + 1 == sizeof pseudoprimes / sizeof *pseudoprimes ? '\n' : ',');
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpz_clears(prime, value, NULL);
}

/* Base-two exponentials cover the bounded certified reduction and its ordinary fallbacks. */
static void real_exponentials(void)
{
    static const unsigned precisions[] = {2, 16, 53, 106, 256, 512, 768, 1024, 2048, 4096};
    static const char *const inputs[] = {"0.0", "-0.0", "0.7", "-0.7", "0.9999999999999999", "1.125",
                                        "1e-90", "-1e-90", "10.25", "-12.125"};
    mpfr_t source, answer;
    mpfr_inits2(2, source, answer, (mpfr_ptr)0);
    puts("\n-- Base-two exponentials: independent MPFR values at the exact requested precision.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(mpfr_set_str(source, inputs[i], 10, MPFR_RNDN) == 0);
            mpfr_exp2(answer, source, MPFR_RNDN);
            printf("    ('real_exp2_%u_%zu','real_exp2','%u 0 %s','", precisions[p], i, precisions[p], inputs[i]);
            print_component(answer);
            printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                   i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Unit-binade sources cross natural-exponential reduction admission and exact expm1 subtraction boundaries. */
static void real_natural_exponentials(void)
{
    static const unsigned precisions[] = {53, 64, 127, 128, 129, 255, 256, 257, 511, 512};
    static const char *const inputs[] = {"0.5", "-0.5", "0.7", "-0.7", "0.6931471805599453",
        "-0.6931471805599453", "0.9999999999999999", "1.0", "2.345", "-7.99", "1e-90", "-1e-90"};
    static int (*const functions[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {mpfr_exp, mpfr_expm1};
    mpfr_t source, answer;
    mpfr_inits2(53, source, answer, (mpfr_ptr)0);
    puts("\n-- Natural exponentials: independent MPFR unit-binade, anchor and guarded-precision boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t operation = 0; operation < sizeof functions / sizeof *functions; ++operation) {
            for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
                require(!mpfr_set_str(source, inputs[i], 10, MPFR_RNDN));
                functions[operation](answer, source, MPFR_RNDN);
                printf("    ('real_natural_exponential_%u_%zu_%zu','real_elementary','%u %zu %s','",
                       precisions[p], operation, i, precisions[p], operation + 9, inputs[i]);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       operation + 1 == sizeof functions / sizeof *functions &&
                       i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Exact rounded inputs protect logarithmic reduction, reconstruction and zero cancellation. */
static void real_logarithms(void)
{
    static const unsigned precisions[] = {2, 32, 52, 53, 54, 64, 106, 256, 512, 768, 1024,
                                          2048, 2049, 2111, 3071, 3072, 4095, 4096, 8192, 8193, 16384};
    static const char *const inputs[] = {"0.7", "0.125", "1.0000000000000000001",
        "0.9999999999999999999", "1.5", "2.0", "32.0", "1e30", "1e-30", "1e600", "1e-600",
        "1e10000", "1e-10000", "1.000000000000001", "1.234567890123456789", "2.345", "12345.6789",
        "2.345678", "1.000000000116415321826934814453125", "1.00000000023283064365386962890625",
        "1.0000000004656612873077392578125", "0.999999999883584678173065185546875",
        "1.0000152587890625", "1.000030517578125", "1.00000762939453125"};
    static int (*const functions[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_log, mpfr_log1p, mpfr_log2, mpfr_log10
    };
    mpfr_t source, answer;
    mpfr_inits2(2, source, answer, (mpfr_ptr)0);
    puts("\n-- Real logarithms: independent MPFR results across reductions and cancellation boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t operation = 0; operation < sizeof functions / sizeof *functions; ++operation) {
            for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
                require(mpfr_set_str(source, inputs[i], 10, MPFR_RNDN) == 0);
                functions[operation](answer, source, MPFR_RNDN);
                printf("    ('real_logarithm_%u_%zu_%zu','real_logarithm','%u %zu %s','",
                       precisions[p], operation, i, precisions[p], operation, inputs[i]);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       operation + 1 == sizeof functions / sizeof *functions &&
                       i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Public inverse-hyperbolic results cross short admission and wide logarithmic correction boundaries. */
static void short_elementary_cases(void)
{
    static const unsigned precisions[] = {
        32, 53, 56, 58, 59, 64, 106, 512, 1024, 2047, 2048, 2049, 2111, 4096, 4097, 8192
    };
    static const char *const inputs[3][8] = {
        {"0.0", "-0.0", "0.7", "-0.7", "1e-20", "0.25", "-0.25", "1e600"},
        {"1.0", "1.00000000000000000001", "1.125", "1.5", "2.0", "8.0", "1e20", "1e600"},
        {"0.0", "-0.0", "0.7", "-0.7", "1e-20", "0.125", "-0.125", "0.9999735"}
    };
    static int (*const functions[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {mpfr_asinh, mpfr_acosh, mpfr_atanh};
    mpfr_t source, answer;
    mpfr_inits2(32, source, answer, (mpfr_ptr)0);
    puts("\n-- Elementary inverses: independent MPFR results around guarded work and correction boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t operation = 0; operation < sizeof functions / sizeof *functions; ++operation) {
            for (size_t i = 0; i < 8; ++i) {
                require(mpfr_set_str(source, inputs[operation][i], 10, MPFR_RNDN) == 0);
                functions[operation](answer, source, MPFR_RNDN);
                printf("    ('real_elementary_%u_%zu_%zu','real_elementary','%u %zu %s','",
                       precisions[p], operation, i, precisions[p], operation + 4, inputs[operation][i]);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       operation + 1 == sizeof functions / sizeof *functions && i == 7 ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Exact-square cubic powers cross their complete source-span admission edges in both signs and directions. */
static void cubic_significands(void)
{
    static const unsigned precisions[] = {639, 640, 641, 703, 704, 705, 767, 768, 769, 1023, 1024, 1025, 1088};
    static const char *const inputs[] = {"0.7", "-0.7", "1.23456789", "-1.23456789", "1e300", "1e-300"};
    static const long exponents[] = {3, -3};
    mpfr_t source, answer;
    mpfr_inits2(2, source, answer, (mpfr_ptr)0);
    puts("\n-- Cubic powers: independent captured inputs around exact-square word-span boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t e = 0; e < sizeof exponents / sizeof *exponents; ++e) {
            for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
                require(!mpfr_set_str(source, inputs[i], 10, MPFR_RNDN));
                mpfr_pow_si(answer, source, exponents[e], MPFR_RNDN);
                printf("    ('cubic_significand_%u_%zu_%zu','integer_power','%u %ld %s','", precisions[p], e, i,
                       precisions[p], exponents[e], inputs[i]);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       e + 1 == sizeof exponents / sizeof *exponents &&
                       i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Positive cube roots retain independent nearest-even answers around finite and word-size boundaries. */
static void real_cube_roots(void)
{
    static const unsigned precisions[] = {2, 16, 32, 53, 64, 65, 106, 127, 128, 129, 255, 256, 257,
                                          383, 384, 385, 511, 512, 513, 768, 1024, 4096, 8192};
    static const char *const inputs[] = {"0.0", "-0.0", "0.7", "1.23456789", "1.0", "8.0",
        "27.0", "1e-300", "1e300", "1e-600", "1e600", "0.9999999999999999999"};
    mpfr_t source, answer;
    mpfr_inits2(2, source, answer, (mpfr_ptr)0);
    puts("\n-- Positive cube roots: independent MPFR results around word and dispatch boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(!mpfr_set_str(source, inputs[i], 10, MPFR_RNDN));
            mpfr_cbrt(answer, source, MPFR_RNDN);
            printf("    ('real_cube_root_%u_%zu','real_elementary','%u 13 %s','", precisions[p], i,
                   precisions[p], inputs[i]);
            print_component(answer);
            printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                   i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Short polynomial admission, the positive grid and its wider fallback share complete independent answers. */
static void wide_error_cases(void)
{
    static const unsigned precisions[] = {32, 53, 54, 106, 256, 512, 768, 1024, 2048, 4096};
    static const char *const inputs[] = {"0.7", "-0.7", "1.0", "2.0", "4.0", "7.5", "8.0", "-8.0",
        "0.75", "-0.75", "0.7500000000000001", "-0.7500000000000001"};
    static int (*const functions[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {mpfr_erf, mpfr_erfc};
    mpfr_t source, answer;
    mpfr_inits2(256, source, answer, (mpfr_ptr)0);
    puts("\n-- Error functions: independent MPFR results across short admission, bounded grids and fallbacks.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t operation = 0; operation < sizeof functions / sizeof *functions; ++operation) {
            for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
                require(mpfr_set_str(source, inputs[i], 10, MPFR_RNDN) == 0);
                functions[operation](answer, source, MPFR_RNDN);
                printf("    ('real_error_%u_%zu_%zu','real_elementary','%u %zu %s','",
                       precisions[p], operation, i, precisions[p], operation + 7, inputs[i]);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       operation + 1 == sizeof functions / sizeof *functions &&
                       i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Exact quotients and reduced proper/improper fractions share one independent integer-divisor cohort. */
static void short_integer_divisions(void)
{
    static const unsigned widths[] = {192, 256, 512, 2048};
    static const char *const divisors[] = {"1", "18", "18446744073709551557", "18446744073709551616",
                                          "36893488147419103259", "340282366920938463463374607431768211454"};
    mpz_t quotient, denominator;
    mpz_inits(quotient, denominator, NULL);
    mpq_t answer;
    mpq_init(answer);
    puts("\n-- Wide integer division: independent exact quotients and canonical remainders.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t width = 0; width < sizeof widths / sizeof *widths; ++width) {
        mpz_set_ui(quotient, 1); mpz_mul_2exp(quotient, quotient, widths[width]); mpz_add_ui(quotient, quotient, 37);
        for (size_t divisor = 0; divisor < sizeof divisors / sizeof *divisors; ++divisor) {
            require(mpz_set_str(denominator, divisors[divisor], 10) == 0);
            for (unsigned pattern = 0; pattern < 4; ++pattern) {
                mpz_mul(mpq_numref(answer), quotient, denominator);
                if (pattern & 1) mpz_add_ui(mpq_numref(answer), mpq_numref(answer), 6);
                if (pattern & 2) mpz_neg(mpq_numref(answer), mpq_numref(answer));
                mpz_set(mpq_denref(answer), denominator);
                if (pattern == 3) mpz_neg(mpq_denref(answer), mpq_denref(answer));
                char *numerator = mpz_get_str(NULL, 10, mpq_numref(answer));
                char *denominator_text = mpz_get_str(NULL, 10, mpq_denref(answer));
                mpq_canonicalize(answer);
                char *expected = mpq_get_str(NULL, 10, answer);
                require(numerator && denominator_text && expected);
                printf("    ('short_integer_divide_%u_%zu_%u','rational_divide','%s;%s','%s',32)%c\n",
                       widths[width], divisor, pattern, numerator, denominator_text, expected,
                       width + 1 == sizeof widths / sizeof *widths &&
                       divisor + 1 == sizeof divisors / sizeof *divisors && pattern == 3 ? '\n' : ',');
                free(numerator); free(denominator_text); free(expected);
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpq_clear(answer); mpz_clears(quotient, denominator, NULL);
}

/* Neighbour searches cross both sides of the native-word boundary and use independent primality evidence. */
static void neighbouring_primes(void)
{
    static const unsigned widths[] = {64, 65, 127, 128, 256, 360, 361, 362, 510, 511, 512, 1024, 1636, 1637, 1638};
    static const unsigned offsets[] = {0, 1, 17};
    mpz_t source, answer;
    mpz_inits(source, answer, NULL);
    puts("\n-- Neighbouring primes: independent ascending/descending answers across integer widths.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t w = 0; w < sizeof widths / sizeof *widths; ++w) {
        for (size_t o = 0; o < sizeof offsets / sizeof *offsets; ++o) {
            mpz_set_ui(source, 1); mpz_mul_2exp(source, source, widths[w]); mpz_add_ui(source, source, offsets[o]);
            for (unsigned previous = 0; previous < 2; ++previous) {
                if (previous) {
                    mpz_sub_ui(answer, source, 1);
                    while (!mpz_probab_prime_p(answer, 80)) mpz_sub_ui(answer, answer, 1);
                } else mpz_nextprime(answer, source);
                char *input = mpz_get_str(NULL, 10, source), *expected = mpz_get_str(NULL, 10, answer);
                require(input && expected);
                printf("    ('neighbour_prime_%u_%u_%u','integer_%s_prime','%s','%s',32)%c\n", widths[w], offsets[o],
                       previous, previous ? "previous" : "next", input, expected,
                       w + 1 == sizeof widths / sizeof *widths && o + 1 == sizeof offsets / sizeof *offsets &&
                       previous ? '\n' : ',');
                free(input); free(expected);
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpz_clears(source, answer, NULL);
}

/* Scalar reciprocals retain the full exponent range, including values outside binary64. */
static void real_reciprocals(void)
{
    static const unsigned precisions[] = {2, 16, 53, 106, 256, 512, 1024, 4096};
    static const char *const inputs[] = {"0.0", "-0.0", "1.23456789", "-1.5", "1e300", "1e-300"};
    mpfr_t source, answer;
    mpfr_inits2(2, source, answer, (mpfr_ptr)0);
    puts("\n-- Scalar reciprocals: independent MPFR rounding at every requested bit.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(mpfr_set_str(source, inputs[i], 10, MPFR_RNDN) == 0);
            mpfr_ui_div(answer, 1, source, MPFR_RNDN);
            printf("    ('real_reciprocal_%u_%zu','real_reciprocal','%u 0 %s','", precisions[p], i,
                   precisions[p], inputs[i]);
            if (mpfr_inf_p(answer)) fputs(mpfr_signbit(answer) ? "-inf" : "inf", stdout);
            else print_component(answer);
            printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                   i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Independent exact product accumulations cover signs, carry growth and near-total cancellation. */
static void integer_accumulations(void)
{
    static const unsigned widths[] = {192, 512, 2048};
    mpz_t a, b, c, product, answer;
    mpz_inits(a, b, c, product, answer, NULL);
    puts("\n-- Exact integer accumulations: independent signs, carry and cancellation boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (unsigned w = 0; w < sizeof widths / sizeof *widths; ++w) {
        for (unsigned pattern = 0; pattern < 6; ++pattern) {
            for (unsigned signs = 0; signs < 8; ++signs) {
                mpz_set_ui(b, 1); mpz_mul_2exp(b, b, widths[w]); mpz_add_ui(b, b, 37);
                mpz_set_ui(c, 1); mpz_mul_2exp(c, c, widths[w] - 17); mpz_add_ui(c, c, 19);
                if (pattern == 3) mpz_set(c, b);
                if (pattern == 4) mpz_set_ui(c, 5);
                if (pattern == 5) { mpz_set_ui(c, 1); mpz_mul_2exp(c, c, 128); mpz_sub_ui(c, c, 1); }
                mpz_mul(product, b, c);
                if (pattern == 1 || pattern == 2) {
                    mpz_set(a, product);
                    if (pattern == 2) mpz_sub_ui(a, a, 1);
                } else {
                    mpz_set_ui(a, 1);
                    mpz_mul_2exp(a, a, pattern == 3 ? 2 * widths[w] + 16 : widths[w]);
                    mpz_add_ui(a, a, 3);
                }
                if (signs & 1) mpz_neg(a, a);
                if (signs & 2) mpz_neg(b, b);
                if (signs & 4) mpz_neg(c, c);
                for (unsigned subtract = 0; subtract < 2; ++subtract) {
                    mpz_set(answer, a);
                    if (subtract) mpz_submul(answer, b, c);
                    else mpz_addmul(answer, b, c);
                    char *inputs[] = {mpz_get_str(NULL, 10, a), mpz_get_str(NULL, 10, b),
                                      mpz_get_str(NULL, 10, c), mpz_get_str(NULL, 10, answer)};
                    require(inputs[0] && inputs[1] && inputs[2] && inputs[3]);
                    printf("    ('integer_accumulation_%u_%u_%u_%u','integer_%s','%s;%s;%s','%s',32)%c\n",
                           widths[w], pattern, signs, subtract, subtract ? "submul" : "addmul",
                           inputs[0], inputs[1], inputs[2], inputs[3],
                           w + 1 == sizeof widths / sizeof *widths && pattern == 5 && signs == 7 && subtract ? '\n' : ',');
                    for (unsigned i = 0; i < 4; ++i) free(inputs[i]);
                }
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpz_clears(a, b, c, product, answer, NULL);
}

static void real_pair_cases(const char *operation, const unsigned precisions[], size_t precision_count,
                            const char *const inputs[][2], size_t input_count,
                            int (*evaluate)(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t))
{
    mpfr_t base, exponent, answer;
    mpfr_inits2(53, base, exponent, answer, (mpfr_ptr)0);
    printf("\n-- Independently rounded original operands and MPFR answers: %s.\n", operation);
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < precision_count; ++p) {
        mpfr_set_prec(base, precisions[p]); mpfr_set_prec(exponent, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < input_count; ++i) {
            require(!mpfr_set_str(base, inputs[i][0], 10, MPFR_RNDN));
            require(!mpfr_set_str(exponent, inputs[i][1], 10, MPFR_RNDN));
            evaluate(answer, base, exponent, MPFR_RNDN);
            printf("    ('%s_%u_%zu','%s','%u;%s;%s','", operation, precisions[p], i, operation,
                   precisions[p], inputs[i][0], inputs[i][1]);
            print_component(answer);
            printf("',32)%c\n", p + 1 == precision_count && i + 1 == input_count ? '\n' : ',');
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(base, exponent, answer, (mpfr_ptr)0);
}

static void real_general_powers(void)
{
    static const unsigned precisions[] = {2, 3, 16, 53, 64, 106, 256, 512, 768, 1024, 2048, 4096};
    static const char *const inputs[][2] = {
        {"0.7", "0.3"}, {"1.25", "-0.7"}, {"0.375", "2.345"}, {"2.345", "0.7"},
        {"0.5", "-3.7"}, {"1.0001", "0.1"}, {"0.7", "-13.25"}, {"1.0000000000000000001", "0.125"},
        {"1.23456789", "3.5"}, {"1.23456789", "-3.5"}, {"1.23456789", "15.5"},
        {"0.7", "1.5"}, {"0.7", "7.5"}, {"1.0000000000000000001", "2.5"}
    };
    real_pair_cases("real_general_power", precisions, sizeof precisions / sizeof *precisions,
                    inputs, sizeof inputs / sizeof *inputs, mpfr_pow);
}

static void real_arguments(void)
{
    static const unsigned precisions[] = {2, 3, 16, 32, 53, 64, 80, 89, 90, 106, 256, 512, 2048, 4096};
    static const char *const inputs[][2] = {
        {"0.7", "0.7"}, {"0.7", "-0.7"}, {"-0.7", "0.7"}, {"-0.7", "-0.7"},
        {"0.7", "0.7000000000000001"}, {"1.5", "0.7"}, {"0.0", "0.7"}, {"-0.0", "-0.7"},
        {"0.7", "0.0"}, {"-0.7", "-0.0"}, {"1e600", "1e600"}, {"-1e600", "1e600"},
        {"1e-600", "-1e-600"}, {"-1e-600", "-1e-600"}, {"0.5", "-0.75"},
        {"-0.5", "0.75"}, {"-0.5", "-0.75"}, {"0.75", "-0.5"}, {"-0.75", "-0.5"},
        {"0.5", "-0.75000000000000001"}, {"1.5e-600", "1e-600"}, {"1.5e600", "1e600"}
    };
    real_pair_cases("real_argument", precisions, sizeof precisions / sizeof *precisions,
                    inputs, sizeof inputs / sizeof *inputs, mpfr_atan2);
}

static int oracle_bessel_j(mpfr_ptr result, mpfr_srcptr order, mpfr_srcptr argument, mpfr_rnd_t rounding)
{
    return mpfr_jn(result, mpfr_get_si(order, MPFR_RNDN), argument, rounding);
}

static int oracle_bessel_y(mpfr_ptr result, mpfr_srcptr order, mpfr_srcptr argument, mpfr_rnd_t rounding)
{
    return mpfr_yn(result, mpfr_get_si(order, MPFR_RNDN), argument, rounding);
}

static void real_bessel_cases(bool wide_only)
{
    static const unsigned precisions[] = {2, 53, 64, 106, 256, 512, 768, 1024, 2048, 4096, 8192, 8193};
    static const char *const inputs[][2] = {
        {"0.0", "0.7"}, {"1.0", "0.7"}, {"2.0", "0.7"}, {"-2.0", "-0.7"},
        {"2.0", "63.75"}, {"0.0", "64.0"}, {"1.0", "-32.1"}, {"2.0", "1e-100"},
        {"2.0", "64.1"}, {"2.0", "-0.7"}
    };
    size_t first = wide_only ? 10 : 0;
    real_pair_cases("real_bessel_j", precisions + first, sizeof precisions / sizeof *precisions - first,
                    inputs, sizeof inputs / sizeof *inputs, oracle_bessel_j);
    static const char *const second_inputs[][2] = {
        {"0.0", "0.7"}, {"1.0", "0.7"}, {"2.0", "0.7"}, {"3.0", "1.0"},
        {"-2.0", "2.345"}, {"8.0", "32.0"}, {"2.0", "63.75"}, {"2.0", "1e-100"},
        {"32.0", "0.7"}, {"32.0", "63.75"}, {"64.0", "1.0"}, {"128.0", "0.7"}
    };
    real_pair_cases("real_bessel_y", precisions, sizeof precisions / sizeof *precisions,
                    second_inputs, sizeof second_inputs / sizeof *second_inputs, oracle_bessel_y);
}

static void integer_factorials(void)
{
    static const unsigned long indices[] = {1023, 1024, 1025, 2047, 2048, 2049, 3071, 3072,
        4095, 4096, 4097, 4999, 5000, 5001, 8191, 8192, 8193, 16384, 16385, 32767, 32768, 32769};
    mpz_t answer;
    mpz_init(answer);
    puts("\n-- Independent exact factorials across native packing and prime-swing halving boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t i = 0; i < sizeof indices / sizeof *indices; ++i) {
        mpz_fac_ui(answer, indices[i]);
        char *text = mpz_get_str(NULL, 10, answer);
        require(text != NULL);
        printf("    ('integer_factorial_%lu','integer_factorial','%lu','%s',32)%c\n", indices[i], indices[i], text,
               i + 1 == sizeof indices / sizeof *indices ? '\n' : ',');
        free(text);
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpz_clear(answer);
}

/* Gamma and log-gamma keep independent exact rounded answers across shifted Stirling work budgets. */
static void real_gamma_cases(void)
{
    static const unsigned precisions[] = {2, 53, 106, 256, 512, 768, 1024, 2048, 4096};
    static const char *const inputs[2][10] = {
        {"0.7", "1.25", "12.5", "31.75", "0.0009765625",
         "0.5", "1.0000000000000001", "9.875", "-0.7", "-12.25"},
        {"0.7", "1.25", "12.5", "31.75", "0.0009765625",
         "0.5", "1.0000000000000001", "9.875", "1.125", "64.5"}
    };
    static int (*const functions[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {mpfr_gamma, mpfr_lngamma};
    mpfr_t source, answer;
    mpfr_inits2(2, source, answer, (mpfr_ptr)0);
    puts("\n-- Independent gamma and positive-real log-gamma answers, including reflection and shifted products.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t operation = 0; operation < sizeof functions / sizeof *functions; ++operation) {
            for (size_t i = 0; i < 10; ++i) {
                /* A two-bit source must remain off the negative integer poles. */
                const char *input = precisions[p] == 2 && !operation && i == 9 ? "-0.375" : inputs[operation][i];
                require(!mpfr_set_str(source, input, 10, MPFR_RNDN));
                functions[operation](answer, source, MPFR_RNDN);
                require(mpfr_number_p(answer));
                printf("    ('real_gamma_%u_%zu_%zu','real_elementary','%u %zu %s','",
                       precisions[p], operation, i, precisions[p], operation + 11, input);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       operation + 1 == sizeof functions / sizeof *functions && i == 9 ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

static void real_trigonometric_cases(void)
{
    static const unsigned precisions[] = {2, 46, 47, 52, 53, 54, 58, 64, 65, 106, 255, 256, 257, 511, 512, 1024, 1536,
                                          2047, 2048, 2049, 2111, 4096};
    static const char *const inputs[] = {
        "0.7", "-0.7", "0.015625", "-1.5", "1.5707963", "3.141592653589793",
        "63.75", "-64.1", "1e-100", "65.0", "0.0000152587890625", "-0.00000762939453125"
    };
    static const struct {
        const char *name;
        int (*evaluate)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    } operations[] = {
        {"sin", mpfr_sin}, {"cos", mpfr_cos}, {"sinh", mpfr_sinh},
        {"cosh", mpfr_cosh}, {"sec", mpfr_sec}, {"sech", mpfr_sech},
        {"tan", mpfr_tan}, {"tanh", mpfr_tanh}, {"cot", mpfr_cot}, {"coth", mpfr_coth}
    };
    mpfr_t source, answer;
    mpfr_inits2(53, source, answer, (mpfr_ptr)0);
    for (size_t operation = 0; operation < sizeof operations / sizeof *operations; ++operation) {
        puts("\n-- Independent circular and hyperbolic answers across dyadic-window and phase boundaries.");
        puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
        for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
            mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
            for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
                require(!mpfr_set_str(source, inputs[i], 10, MPFR_RNDN));
                operations[operation].evaluate(answer, source, MPFR_RNDN);
                printf("    ('real_trig_%s_%u_%zu','real_trig_%s','%u;%s','", operations[operation].name,
                       precisions[p], i, operations[operation].name, precisions[p], inputs[i]);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       i + 1 == sizeof inputs / sizeof *inputs ? '\n' : ',');
            }
        }
        puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
             "    expected=excluded.expected,precision=excluded.precision;");
    }
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Product rounding is deliberately separate from the final sum, including near-total cancellation. */
static void real_accumulations(void)
{
    static const unsigned precisions[] = {2, 3, 53, 64, 106, 256, 512, 513, 768, 1024, 2048, 4096};
    static const char *const inputs[][3] = {
        {"0.7", "0.7", "0.7"}, {"-0.7", "0.7", "-0.7"},
        {"1.0", "1.0000000000000001", "0.9999999999999999"},
        {"1.0", "0.7", "0.7"}, {"0.0", "-0.0", "0.7"}, {"-0.0", "-0.0", "0.7"},
        {"1e600", "1e300", "1e300"}, {"1e-600", "1e-300", "1e-300"},
        {"1.23456789", "-1.23456789", "-1.23456789"},
        {"-0.49", "0.7", "0.7"}, {"1.0", "0.7", "1.4"}, {"1.0", "-0.7", "1.4"}
    };
    mpfr_t a, b, c, product, answer;
    mpfr_inits2(53, a, b, c, product, answer, (mpfr_ptr)0);
    puts("\n-- Independently rounded product, followed by separately rounded accumulation.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(a, precisions[p]); mpfr_set_prec(b, precisions[p]); mpfr_set_prec(c, precisions[p]);
        mpfr_set_prec(product, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            require(!mpfr_set_str(a, inputs[i][0], 10, MPFR_RNDN));
            require(!mpfr_set_str(b, inputs[i][1], 10, MPFR_RNDN));
            require(!mpfr_set_str(c, inputs[i][2], 10, MPFR_RNDN));
            mpfr_mul(product, b, c, MPFR_RNDN);
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                if (subtract) mpfr_sub(answer, a, product, MPFR_RNDN);
                else mpfr_add(answer, a, product, MPFR_RNDN);
                printf("    ('real_%s_%u_%zu','real_%s','%u;%s;%s;%s','", subtract ? "submul" : "addmul",
                       precisions[p], i, subtract ? "submul" : "addmul", precisions[p],
                       inputs[i][0], inputs[i][1], inputs[i][2]);
                print_component(answer);
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       i + 1 == sizeof inputs / sizeof *inputs && subtract ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(a, b, c, product, answer, (mpfr_ptr)0);
}

/* Cartesian accumulation rounds the complete complex product before the independently rounded final sum. */
static void complex_accumulations(void)
{
    static const unsigned precisions[] = {2, 53, 106, 256, 512, 1024, 4096};
    static const char *const inputs[][6] = {
        {"0.7", "0.125", "0.7", "0.125", "0.7", "0.125"},
        {"-0.474375", "-0.175", "0.7", "0.125", "0.7", "0.125"},
        {"-0.0", "0.0", "0.0", "-0.0", "-0.0", "0.0"},
        {"1e600", "-1e-600", "1e300", "1e-300", "-1e300", "1e-300"},
        {"1.0", "-1.0", "1.0000000000000001", "0.9999999999999999", "0.5", "-0.5"},
        {"-1.23456789", "0.875", "1.23456789", "-0.125", "-0.7", "0.875"}
    };
    mpc_t a, b, c, product, answer;
    mpc_init2(a, 2); mpc_init2(b, 2); mpc_init2(c, 2); mpc_init2(product, 2); mpc_init2(answer, 2);
    puts("\n-- Cartesian products and final accumulation retain separate independent MPC roundings.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpc_set_prec(a, precisions[p]); mpc_set_prec(b, precisions[p]); mpc_set_prec(c, precisions[p]);
        mpc_set_prec(product, precisions[p]); mpc_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            mpc_ptr values[] = {a, b, c};
            for (unsigned part = 0; part < 3; ++part) {
                require(!mpfr_set_str(mpc_realref(values[part]), inputs[i][2 * part], 10, MPFR_RNDN));
                require(!mpfr_set_str(mpc_imagref(values[part]), inputs[i][2 * part + 1], 10, MPFR_RNDN));
            }
            mpc_mul(product, b, c, MPC_RNDNN);
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                if (subtract) mpc_sub(answer, a, product, MPC_RNDNN);
                else mpc_add(answer, a, product, MPC_RNDNN);
                const char *operation = subtract ? "complex_submul" : "complex_addmul";
                printf("    ('%s_%u_%zu','%s','%u|%s;%s|%s;%s|%s;%s','", operation, precisions[p], i,
                       operation, precisions[p], inputs[i][0], inputs[i][1], inputs[i][2], inputs[i][3],
                       inputs[i][4], inputs[i][5]);
                print_component(mpc_realref(answer)); putchar(';'); print_component(mpc_imagref(answer));
                printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                       i + 1 == sizeof inputs / sizeof *inputs && subtract ? '\n' : ',');
            }
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(a); mpc_clear(b); mpc_clear(c); mpc_clear(product); mpc_clear(answer);
}

static int general_roots(void)
{
    static const struct { const char *name, *input, *base, *order; } cases[] = {
        {"imaginary_order", "i;i", "(0 1)", "(0 1)"},
        {"negative_imaginary_order", "i;-i", "(0 1)", "(0 -1)"},
        {"negative_axis_imaginary_order", "-1;i", "(-1 0)", "(0 1)"},
        {"cartesian_radicand", "1+i;i", "(1 1)", "(0 1)"},
        {"cartesian_order", "2;1+i", "(2 0)", "(1 1)"},
        {"cartesian_both", "-3-4i;2+3i", "(-3 -4)", "(2 3)"},
        {"fractional_order", "64;1.5", "(64 0)", "(1.5 0)"},
        {"negative_order", "16;-2", "(16 0)", "(-2 0)"},
        {"reciprocal_order", "4;-1", "(4 0)", "(-1 0)"},
        {"identity_order", "3+4i;1", "(3 4)", "(1 0)"},
        {"floating_integer_order", "81;4.0", "(81 0)", "(4 0)"},
        {"large_integer_order", "16;2147483648", "(16 0)", "(2147483648 0)"},
        {"small_positive_order", "2;0.125", "(2 0)", "(0.125 0)"},
        {"zero_radicand", "0;1.5", "(0 0)", "(1.5 0)"},
        {"zero_complex_order", "0;1+i", "(0 0)", "(1 1)"}
    };
    static const unsigned precisions[] = {53, 106, 256, 332, 512};
    mpc_t base, order, reciprocal, answer;
    mpc_init2(base, 1024); mpc_init2(order, 1024); mpc_init2(reciprocal, 1024); mpc_init2(answer, 1024);
    puts("\n-- MPC principal-power oracle, independently confirmed at 1024 and 1536 bits.");
    puts("-- Regenerate with bench/number/native/number/generate_power_arithmetic.c --roots.");
    puts("CREATE TABLE IF NOT EXISTS number_general_root_cases (\n"
         "    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,\n"
         "    precision INTEGER NOT NULL, enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0,1))\n"
         ") WITHOUT ROWID;");
    puts("INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES\n"
         "    ('number.general_root','tests/number/test_number_public_api.c','tests.run_number_public_api_tests',\n"
         "     'number_general_root_cases',NULL)\n"
         "ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,\n"
         "    table_name=excluded.table_name,operation=excluded.operation;");
    puts("INSERT INTO number_general_root_cases(name,operation,input,expected,precision) VALUES");
    for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
        char *reference = NULL;
        for (unsigned pass = 0; pass < 2; ++pass) {
            mpfr_prec_t bits = pass ? 1536 : 1024;
            mpc_set_prec(base, bits); mpc_set_prec(order, bits);
            mpc_set_prec(reciprocal, bits); mpc_set_prec(answer, bits);
            require(!mpc_set_str(base, cases[i].base, 10, MPC_RNDNN));
            require(!mpc_set_str(order, cases[i].order, 10, MPC_RNDNN));
            mpc_ui_div(reciprocal, 1, order, MPC_RNDNN);
            mpc_pow(answer, base, reciprocal, MPC_RNDNN);
            char *text = NULL;
            require(mpfr_asprintf(&text, "%.210Rg%+.210Rgi", mpc_realref(answer), mpc_imagref(answer)) > 0);
            if (!pass) reference = text;
            else {
                require(!strcmp(reference, text));
                mpfr_free_str(text);
            }
        }
        for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p)
            printf("    ('root_%s_%u','value','%s','%s',%u)%c\n", cases[i].name, precisions[p],
                   cases[i].input, reference, precisions[p],
                   i + 1 == sizeof cases / sizeof *cases && p + 1 == sizeof precisions / sizeof *precisions ? '\n' : ',');
        mpfr_free_str(reference);
    }
    puts("ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected,precision=excluded.precision;");
    puts("INSERT INTO number_general_root_cases(name,operation,input,expected,precision) VALUES\n"
         "    ('root_zero_order','domain','2;0','NAN',256),\n"
         "    ('root_nan_order','domain','2;NAN','NAN',256),\n"
         "    ('root_infinite_order','domain','2;inf','NAN',256),\n"
         "    ('root_negative_infinite_order','domain','2;-inf','NAN',256),\n"
         "    ('root_zero_negative_order','domain','0;-2','NAN',256),\n"
         "    ('root_zero_imaginary_order','domain','0;i','NAN',256),\n"
         "    ('root_zero_negative_complex_order','domain','0;-1+i','NAN',256)\n"
         "ON CONFLICT(name) DO UPDATE SET input=excluded.input,expected=excluded.expected,precision=excluded.precision;");
    mpc_clear(answer); mpc_clear(reciprocal); mpc_clear(order); mpc_clear(base);
    return ferror(stdout) ? 1 : 0;
}

/* The principal root of a negative real is |x|^(1/3)*(1+i*sqrt(3))/2, not the real cube root.
 * Confirm both final components at two independent guard budgets before recording the pair. */
static void print_principal_cube_root(mpfr_srcptr source, mpfr_prec_t bits)
{
    mpfr_t real, imaginary, previous_real, previous_imaginary;
    mpfr_inits2(bits, real, imaginary, previous_real, previous_imaginary, (mpfr_ptr)0);
    for (unsigned pass = 0; pass < 2; ++pass) {
        mpfr_set_prec(real, bits + 128 * (pass + 1));
        mpfr_set_prec(imaginary, bits + 128 * (pass + 1));
        mpfr_abs(real, source, MPFR_RNDN);
        mpfr_cbrt(real, real, MPFR_RNDN);
        mpfr_div_2ui(real, real, 1, MPFR_RNDN);
        mpfr_sqrt_ui(imaginary, 3, MPFR_RNDN);
        mpfr_mul(imaginary, imaginary, real, MPFR_RNDN);
        mpfr_prec_round(real, bits, MPFR_RNDN);
        mpfr_prec_round(imaginary, bits, MPFR_RNDN);
        if (pass)
            require(mpfr_equal_p(real, previous_real) && mpfr_equal_p(imaginary, previous_imaginary));
        else {
            mpfr_set(previous_real, real, MPFR_RNDN);
            mpfr_set(previous_imaginary, imaginary, MPFR_RNDN);
        }
    }
    print_component(real); putchar(';'); print_component(imaginary);
    mpfr_clears(real, imaginary, previous_real, previous_imaginary, (mpfr_ptr)0);
}

/* Independent final rounding covers recursive roots and both sides of the wide guarded-work boundary. */
static void wide_elementary_cases(void)
{
    static const unsigned precisions[] = {3071, 3072, 6143, 6144, 8192, 8193, 16384};
    static const struct {
        unsigned index;
        const char *input;
        int (*evaluate)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    } operations[] = {
        { 0, "2.345678", mpfr_log},   { 1, "0.7", mpfr_log1p},
        { 4, "0.7", mpfr_asinh},      { 4, "-0.7", mpfr_asinh},
        { 5, "2.345", mpfr_acosh},    { 5, "1.00000000000000000001", mpfr_acosh},
        { 9, "0.7", mpfr_exp},        {10, "-0.7", mpfr_expm1},
        {14, "0.7", mpfr_acos},       {14, "0.99999999999999999999", mpfr_acos},
        {15, "-0.7", mpfr_asin},      {15, "0.99999999999999999999", mpfr_asin},
        {17, "0.7", mpfr_exp2},      {17, "-0.7", mpfr_exp2},
        {18, "0.7", mpfr_exp10},     {18, "-0.7", mpfr_exp10},
        {13, "0.7", mpfr_cbrt},      {13, "-0.7", mpfr_cbrt}
    };
    mpfr_t source, answer;
    mpfr_inits2(32, source, answer, (mpfr_ptr)0);
    puts("\n-- Independent MPFR answers at wide elementary enclosure and endpoint boundaries.");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]); mpfr_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof operations / sizeof *operations; ++i) {
            require(!mpfr_set_str(source, operations[i].input, 10, MPFR_RNDN));
            bool principal_cube = operations[i].index == 13 && mpfr_sgn(source) < 0;
            if (!principal_cube) operations[i].evaluate(answer, source, MPFR_RNDN);
            printf("    ('wide_elementary_%u_%zu','real_elementary','%u %u %s','", precisions[p], i,
                   precisions[p], operations[i].index, operations[i].input);
            if (principal_cube) print_principal_cube_root(source, precisions[p]);
            else print_component(answer);
            printf("',32)%c\n", p + 1 == sizeof precisions / sizeof *precisions &&
                   i + 1 == sizeof operations / sizeof *operations ? '\n' : ',');
        }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, answer, (mpfr_ptr)0);
}

/* Export the established catalogue, or a selected independently generated boundary family. */
int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--roots"))
        return general_roots();
    if (argc == 2 && !strcmp(argv[1], "--wide-elementary")) {
        wide_elementary_cases();
        complex_general_powers(true);
        complex_acosh_cases(true);
        return ferror(stdout) ? 1 : 0;
    }
    if (argc == 2 && !strcmp(argv[1], "--wide-bessel")) {
        real_bessel_cases(true);
        return ferror(stdout) ? 1 : 0;
    }
    if (argc != 1)
        return 2;
    static const unsigned precisions[] = {2, 3, 16, 53, 64, 106, 256, 512, 640, 641, 768, 1024, 4096};
    static const long exponents[] = {-3, 0, 1, 2, 3, 4, 7, 16, 31, 64, 65};
    static const char *const inputs[] = {"1.23456789", "-1.23456789", "1.5", "-0.5", "0.0", "-0.0"};
    puts("\n-- Independently generated by bench/number/native/number/generate_power_arithmetic.c.");
    puts("CREATE TABLE IF NOT EXISTS number_power_arithmetic_cases (\n"
         "    name TEXT PRIMARY KEY, operation TEXT NOT NULL, input TEXT NOT NULL, expected TEXT NOT NULL,\n"
         "    precision INTEGER NOT NULL DEFAULT 32 CHECK (precision BETWEEN 1 AND 10000),\n"
         "    enabled INTEGER NOT NULL DEFAULT 1 CHECK (enabled IN (0, 1))\n"
         ") WITHOUT ROWID;");
    puts("INSERT INTO test_case_runner(module,source,parent,table_name,operation) VALUES\n"
         "    ('number.power_arithmetic','tests/number/test_number_public_api.c','tests.run_number_public_api_tests',\n"
         "     'number_power_arithmetic_cases',NULL)\n"
         "ON CONFLICT(module) DO UPDATE SET source=excluded.source,parent=excluded.parent,\n"
         "    table_name=excluded.table_name,operation=excluded.operation;");
    puts("INSERT INTO number_power_arithmetic_cases(name,operation,input,expected,precision) VALUES");
    rational_squares();
    mpfr_t source, answer;
    mpfr_inits2(2, source, answer, (mpfr_ptr)0);
    mpq_t exact;
    mpq_init(exact);
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        mpfr_set_prec(source, precisions[p]);
        mpfr_set_prec(answer, precisions[p]);
        for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i)
            for (size_t e = 0; e < sizeof exponents / sizeof *exponents; ++e) {
                require(mpfr_set_str(source, inputs[i], 10, MPFR_RNDN) == 0);
                mpfr_pow_si(answer, source, exponents[e], MPFR_RNDN);
                char *text = NULL;
                if (mpfr_number_p(answer) && !mpfr_zero_p(answer)) {
                    mpfr_get_q(exact, answer);
                    text = mpq_get_str(NULL, 10, exact);
                    require(text != NULL);
                }
                const char *special = mpfr_inf_p(answer) ? (mpfr_signbit(answer) ? "-inf" : "inf") :
                    mpfr_signbit(answer) ? "-0.0" : "0.0";
                printf("    ('integer_power_%u_%zu_%zu','integer_power','%u %ld %s','%s',32)%c\n",
                       precisions[p], i, e, precisions[p], exponents[e], inputs[i], text ? text : special,
                       p + 1 == sizeof precisions / sizeof *precisions && i + 1 == sizeof inputs / sizeof *inputs &&
                           e + 1 == sizeof exponents / sizeof *exponents ? '\n' : ',');
                free(text);
            }
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpq_clear(exact);
    mpfr_clears(source, answer, (mpfr_ptr)0);
    complex_powers();
    complex_sums(false);
    complex_sums(true);
    complex_quotients();
    complex_general_powers(false);
    complex_acosh_cases(false);
    real_reciprocals();
    primality_cases();
    bpsw_cases();
    real_exponentials();
    real_natural_exponentials();
    real_logarithms();
    short_elementary_cases();
    real_cube_roots();
    cubic_significands();
    wide_error_cases();
    short_integer_divisions();
    rational_cross_cancellations();
    integer_bezout_cases();
    neighbouring_primes();
    integer_accumulations();
    real_general_powers();
    real_arguments();
    real_accumulations();
    complex_accumulations();
    real_bessel_cases(false);
    integer_factorials();
    real_gamma_cases();
    real_trigonometric_cases();
    return ferror(stdout) ? 1 : 0;
}
