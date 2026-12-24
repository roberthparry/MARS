/**
 * @file test_clausen.c
 * @brief Independent real Clausen accuracy, source-lifetime and floating-mode checks.
 *
 * Stateful fixtures exercise original exact fractions, ordinary dyadics, named constants, large
 * periodic reductions and tiny endpoint gaps. Independent widened even-zeta sums determine final
 * rounding before native results are inspected. Test-only references never enter numerical builds.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_CLAUSEN_REFERENCE_ACCESS
#include "clausen_reference.h"

static size_t precision, selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL real Clausen p=%zu case=%zu: %s errno=%d\n", precision, selected, message, errno);
        abort();
    }
}

static void check(number2_t source)
{
    const char *selection = getenv("NUMBER2_CLAUSEN_CASE");
    if (selection && selected != strtoul(selection, NULL, 10))
        return;
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    require(test_clausen2_reference(source, 192, expected), "independent reference enclosure");
    require(test_clausen2_reference(source, 256, confirmed) && mpfr_equal_p(expected, confirmed),
            "independently wider reference agrees");
    number2_t saved = num2_clone(source);
    require(num2_is_valid(saved), "original source snapshot");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int initial = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host rounding mode");
        number2_t result = num2_clausen2(source);
        require(num2_is_valid(result), "native real Clausen owner");
        require(test_num2_real_to_mpfr(result, actual), "capture exact candidate");
        if (!mpfr_equal_p(actual, expected) || (mpfr_zero_p(actual) &&
            mpfr_signbit(actual) != mpfr_signbit(expected))) {
            mpfr_fprintf(stderr, "actual=%Ra expected=%Ra\n", actual, expected);
            require(false, "independent nearest-even result and zero sign");
        }
        ++assertions;
        require(num2_get_effective_prec_bits(result) == precision, "output precision");
        require(num2_eq(source, saved), "original source unchanged");
        require(num2_get_default_prec_bits() == precision && fegetround() == modes[mode],
                "default precision and host mode unchanged");
        num2_destroy(&result);
    }
    require(!fesetround(initial), "restore host mode");
    num2_destroy(&saved);
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
}

static void check_complex(number2_t real, number2_t imaginary)
{
    const char *selection = getenv("NUMBER2_CLAUSEN_CASE");
    if (selection && selected != strtoul(selection, NULL, 10))
        return;
    mpfr_t expected[2], confirmed[2], actual;
    mpfr_inits2(precision, expected[0], expected[1], confirmed[0], confirmed[1], actual, (mpfr_ptr)0);
    require(test_clausen2_complex_reference(real, imaginary, 192, expected[0], expected[1]),
            "independent Cartesian power reference");
    require(test_clausen2_complex_reference(real, imaginary, 256, confirmed[0], confirmed[1]) &&
            mpfr_equal_p(expected[0], confirmed[0]) && mpfr_equal_p(expected[1], confirmed[1]),
            "independently wider Cartesian reference agrees");
    number2_t source = num2_create_from_parts(real, imaginary);
    number2_t saved = num2_clone(source);
    require(num2_is_valid(source) && num2_is_valid(saved), "original Cartesian source and snapshot");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int initial = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set Cartesian host rounding mode");
        number2_t result = num2_clausen2(source);
        require(num2_is_valid(result), "native holomorphic Clausen owner");
        number2_t parts[2] = {num2_real_part(result), num2_imag_part(result)};
        for (unsigned c = 0; c < 2; ++c) {
            require(num2_get_effective_prec_bits(parts[c]) == precision, "independent component precision");
            require(test_num2_real_to_mpfr(parts[c], actual), "exact Cartesian candidate capture");
            if (!mpfr_equal_p(actual, expected[c])) {
                mpfr_fprintf(stderr, "component=%u actual=%Ra expected=%Ra\n", c, actual, expected[c]);
                require(false, "independent Cartesian nearest-even result");
            }
            ++assertions;
        }
        require(num2_eq(source, saved), "Cartesian source unchanged");
        require(num2_get_default_prec_bits() == precision && fegetround() == modes[mode],
                "Cartesian defaults and host mode unchanged");
        num2_destroy(parts);
        num2_destroy(parts + 1);
        num2_destroy(&result);
    }
    require(!fesetround(initial), "restore Cartesian host mode");
    num2_destroy(&source);
    num2_destroy(&saved);
    mpfr_clears(expected[0], expected[1], confirmed[0], confirmed[1], actual, (mpfr_ptr)0);
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *budget = getenv("NUMBER2_CLAUSEN_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(scope && !num2_set_default_prec_bits(precision), "scope and precision policy");
    static const double values[] = {0, -0.0, .125, -.125, .5, -.5, 1, -1, 1.5, -1.5,
                                    1.99, 2, 2.01, 3, 3.14, 3.15, 4, 6.28, 6.3, 10, -10, 100};
    mpfr_t stored;
    mpfr_init2(stored, precision);
    for (size_t index = 0; index < sizeof(values) / sizeof(*values); ++index) {
        selected = index;
        mpfr_set_d(stored, values[index], MPFR_RNDN);
        number2_t source = test_num2_from_mpfr(stored);
        check(source);
        num2_destroy(&source);
    }
    selected = 100;
    check(NUM2_PI);
    selected = 101;
    check(NUM2_2PI);
    selected = 102;
    check(NUM2_PI_2);
    selected = 103;
    check(NUM2_PI_3);
    selected = 104;
    number2_t denominator = num2_create_from_long(7);
    number2_t fraction = num2_div(NUM2_ONE, denominator);
    check(fraction);
    num2_destroy(&fraction);
    num2_destroy(&denominator);
    selected = 105;
    mpfr_const_pi(stored, MPFR_RNDN);
    number2_t snapshot = test_num2_from_mpfr(stored);
    check(snapshot);
    num2_destroy(&snapshot);
    static const long shifts[] = {-512, -20000, 80, 300};
    for (size_t index = 0; index < sizeof(shifts) / sizeof(*shifts); ++index) {
        selected = 200 + index;
        mpfr_set_ui_2exp(stored, 3, shifts[index], MPFR_RNDN);
        number2_t source = test_num2_from_mpfr(stored);
        check(source);
        num2_destroy(&source);
    }
    static const double points[][2] = {{.125,.25},{1,.25},{2,.25},{3,.25},{.125,1},{1,1},{3,1},
                                      {1,2},{1,10},{1,1000},{-.125,.25},{.125,-.25},{-3,-2},{10,2},
                                      {.125,.000001},{3,.000001},{.000001,.125},{.5,.5}};
    for (size_t index = 0; index < sizeof(points) / sizeof(*points); ++index) {
        selected = 300 + index;
        mpfr_set_d(stored, points[index][0], MPFR_RNDN);
        number2_t real = test_num2_from_mpfr(stored);
        mpfr_set_d(stored, points[index][1], MPFR_RNDN);
        number2_t imaginary = test_num2_from_mpfr(stored);
        check_complex(real, imaginary);
        num2_destroy(&real);
        num2_destroy(&imaginary);
    }
    number2_t half = num2_create_from_double(.5), two = num2_create_from_long(2);
    selected = 400;
    check_complex(NUM2_PI, half);
    selected = 401;
    check_complex(NUM2_PI, two);
    selected = 402;
    check_complex(NUM2_PI_2, half);
    selected = 403;
    check_complex(NUM2_PI_3, half);
    static const double boundary_x[] = {.125, 1, 1.984375, 2, 2.015625, 3, 3.140625, 3.15625};
    static const double boundary_y[] = {.00000095367431640625, .9990234375, 1, 1.0009765625,
                                        1.9990234375, 2, 7.9990234375, 8, 8.0009765625, 511, 512, 513};
    for (size_t x = 0; x < sizeof(boundary_x) / sizeof(*boundary_x); ++x)
        for (size_t y = 0; y < sizeof(boundary_y) / sizeof(*boundary_y); ++y) {
            selected = 500 + 16 * x + y;
            mpfr_set_d(stored, boundary_x[x], MPFR_RNDN);
            number2_t real = test_num2_from_mpfr(stored);
            mpfr_set_d(stored, boundary_y[y], MPFR_RNDN);
            number2_t imaginary = test_num2_from_mpfr(stored);
            check_complex(real, imaginary);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
    number2_t owned_pi = num2_const_prec(NUM2_PI, precision);
    number2_t zero = num2_clausen2(owned_pi);
    num2_destroy(&owned_pi);
    require(num2_is_valid(zero) && num2_is_zero(zero) && num2_get_effective_prec_bits(zero) == precision,
            "owned named pi identity and independent result lifetime");
    num2_destroy(&zero);
    number2_t cut = num2_create_from_parts(NUM2_ZERO, half);
    errno = 0;
    number2_t rejected = num2_clausen2(cut);
    require(!num2_is_valid(rejected) && errno == EDOM, "imaginary-axis vertical cut excluded");
    num2_destroy(&cut);
    cut = num2_create_from_parts(NUM2_2PI, half);
    errno = 0;
    rejected = num2_clausen2(cut);
    require(!num2_is_valid(rejected) && errno == EDOM, "named periodic vertical cut excluded");
    num2_destroy(&cut);
    num2_destroy(&half);
    num2_destroy(&two);
    mpfr_clear(stored);
    printf("PASS %zu public Clausen assertions p=%zu\n", assertions, precision);
    return 0;
}
