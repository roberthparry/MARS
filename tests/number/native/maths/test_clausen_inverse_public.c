/**
 * @file test_clausen_inverse_public.c
 * @brief Public selected inverse Clausen precision, ownership, domain and independent accuracy checks.
 *
 * Independent MPFR/MPC references determine expected rounded components before public calls. Stateful
 * fixtures cover exact/named sources, mixed component precisions, altered defaults, signed real axes,
 * tiny transverse coordinates and immediate source release under all four host rounding modes.
 * The public API is the only numerical implementation interface used by this programme.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_CLAUSEN_REFERENCE_ACCESS
#include "clausen_reference.h"

static size_t precision, selected, assertions, selection = SIZE_MAX;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL public inverse Cl2 p=%zu case=%zu: %s errno=%d\n",
                precision, selected, message, errno);
        abort();
    }
}

static bool wanted(void)
{
    return selection == SIZE_MAX || selected == selection;
}

static void check(number_t real, number_t imaginary, bool cartesian, size_t target)
{
    if (!wanted())
        return;
    mpfr_t expected[2], confirmed[2], actual;
    mpfr_inits2(target, expected[0], expected[1], confirmed[0], confirmed[1], actual, (mpfr_ptr)0);
    if (!cartesian || num_is_zero(imaginary)) {
        require(test_clausen2_inverse_reference(real, 160, expected[0]) &&
                test_clausen2_inverse_reference(real, 256, confirmed[0]) &&
                mpfr_equal_p(expected[0], confirmed[0]), "two independent real inverse output cells");
        mpfr_set_zero(expected[1], 1);
    } else {
        require(test_clausen2_complex_inverse_reference(real, imaginary, 160, expected[0], expected[1]) &&
                test_clausen2_complex_inverse_reference(real, imaginary, 256, confirmed[0], confirmed[1]) &&
                mpfr_equal_p(expected[0], confirmed[0]) && mpfr_equal_p(expected[1], confirmed[1]),
                "two independent Cartesian inverse enclosures");
    }
    number_t source = cartesian ? num_create_from_parts(real, imaginary) : num_clone(real);
    number_t saved_source = num_clone(source);
    require(num_is_valid(source) && num_is_valid(saved_source) &&
            num_get_effective_prec_bits(source) == target, "public source and independent expected precision");
    size_t source_precision = num_get_prec_bits(source), default_precision = num_get_default_prec_bits();
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "select public host mode");
        number_t temporary = num_clone(source);
        number_t result = num_clausen2inv(temporary);
        num_destroy(&temporary);
        require(num_is_valid(result) && num_get_effective_prec_bits(result) == target,
                "independent public result survives complete source release at expected precision");
        number_t parts[2] = {0};
        parts[0] = cartesian ? num_real_part(result) : num_clone(result);
        if (cartesian)
            parts[1] = num_imag_part(result);
        for (unsigned coordinate = 0; coordinate < (cartesian ? 2u : 1u); ++coordinate) {
            require(num_get_effective_prec_bits(parts[coordinate]) == target &&
                    test_num_real_to_mpfr(parts[coordinate], actual), "exact public component export and precision");
            if (!mpfr_equal_p(actual, expected[coordinate]) ||
                (mpfr_zero_p(actual) && mpfr_signbit(actual) != mpfr_signbit(expected[coordinate]))) {
                mpfr_fprintf(stderr, "component=%u actual=%Ra expected=%Ra\n", coordinate, actual, expected[coordinate]);
                require(false, "independent nearest-even result and zero side");
            }
            ++assertions;
        }
        require(num_eq(source, saved_source) && num_get_prec_bits(source) == source_precision,
                "full public source and stored precision preserved");
        require(num_get_default_prec_bits() == default_precision && fegetround() == modes[mode],
                "default precision and host mode preserved");
        num_destroy(parts);
        num_destroy(parts + 1);
        num_destroy(&result);
    }
    require(!fesetround(saved_mode), "restore public host mode");
    num_destroy(&source);
    num_destroy(&saved_source);
    mpfr_clears(expected[0], expected[1], confirmed[0], confirmed[1], actual, (mpfr_ptr)0);
}

static void reject(number_t source, int expected)
{
    if (!wanted())
        return;
    errno = 0;
    number_t result = num_clausen2inv(source);
    require(!num_is_valid(result) && (expected ? errno == expected : errno == EDOM || errno == ERANGE),
            "public invalid/domain/resource result");
    num_destroy(&result);
}

int main(void)
{
    NUM_SCOPE(scope);
    const char *budget = getenv("NUMBER_CLAUSEN_INV_PRECISION");
    const char *choice = getenv("NUMBER_CLAUSEN_INV_PUBLIC_CASE");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    if (choice)
        selection = strtoul(choice, NULL, 10);
    require(scope && !num_set_default_prec_bits(precision), "scope and public precision");
    static const double real_values[] = {0, -0.0, .125, .5, .9, 1};
    mpfr_t value;
    mpfr_init2(value, precision);
    for (size_t index = 0; index < sizeof(real_values) / sizeof(*real_values); ++index) {
        selected = index;
        mpfr_set_d(value, real_values[index], MPFR_RNDN);
        number_t source = test_num_from_mpfr(value);
        check(source, NUM_ZERO, false, precision);
        num_destroy(&source);
    }
    selected = 20;
    number_t fraction = num_create_from_frac(1, 3);
    check(fraction, NUM_ZERO, false, precision);
    num_destroy(&fraction);
    selected = 21;
    check(NUM_LN2, NUM_ZERO, false, precision);
    selected = 22;
    check(NUM_CATALAN, NUM_ZERO, false, precision);
    selected = 23;
    check(NUM_EULER_MASCHERONI, NUM_ZERO, false, precision);
    selected = 24;
    number_t owned = num_const_prec(NUM_LN2, precision);
    check(owned, NUM_ZERO, false, precision);
    num_destroy(&owned);
    selected = 30;
    if (wanted()) {
        require(test_clausen2_reference(NUM_PI_3, 256, value), "independent maximum source");
        mpfr_nextbelow(value);
        number_t source = test_num_from_mpfr(value);
        check(source, NUM_ZERO, false, precision);
        num_destroy(&source);
    }
    static const double points[][2] = {{.125,.125}, {.5,.25}, {.9,.125}, {1.01,.125},
                                      {3,.25}, {.5,-.25}, {1.0149,.000001}};
    for (size_t index = 0; index < sizeof(points) / sizeof(*points); ++index) {
        selected = 100 + index;
        if (!wanted() || (precision < 8 && index >= 3))
            continue;
        mpfr_set_d(value, points[index][0], MPFR_RNDN);
        number_t real = test_num_from_mpfr(value);
        mpfr_set_d(value, points[index][1], MPFR_RNDN);
        number_t imaginary = test_num_from_mpfr(value);
        check(real, imaginary, true, precision);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    selected = 120;
    number_t real_fraction = num_create_from_frac(1, 3), imaginary_fraction = num_create_from_frac(1, 7);
    check(real_fraction, imaginary_fraction, true, precision);
    num_destroy(&real_fraction);
    num_destroy(&imaginary_fraction);
    selected = 121;
    number_t eighth = num_create_from_frac(1, 8);
    check(NUM_LN2, eighth, true, precision);
    num_destroy(&eighth);
    static const long exponents[] = {-80, -512, -20000};
    for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
        selected = 130 + index;
        if (!wanted())
            continue;
        mpfr_set_ui_2exp(value, 3, exponents[index], MPFR_RNDN);
        number_t imaginary = test_num_from_mpfr(value);
        number_t real = num_create_from_double(.5);
        check(real, imaginary, true, precision);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 140 + sign;
        number_t zero = num_create_from_double(sign ? -0.0 : 0.0), half = num_create_from_double(.5);
        check(half, zero, true, precision);
        num_destroy(&zero);
        num_destroy(&half);
    }
    selected = 142;
    number_t negative_zero = num_create_from_double(-0.0);
    check(negative_zero, negative_zero, true, precision);
    num_destroy(&negative_zero);
    selected = 150;
    mpfr_set_d(value, .5, MPFR_RNDN);
    number_t source = test_num_from_mpfr(value);
    require(!num_set_default_prec_bits(precision + 64), "different caller default");
    check(source, NUM_ZERO, false, precision);
    require(!num_set_default_prec_bits(precision), "restore caller default");
    num_destroy(&source);
    selected = 151;
    number_t real = num_create_from_double(.5);
    mpfr_set_prec(value, precision + 64);
    mpfr_set_d(value, .125, MPFR_RNDN);
    number_t imaginary = test_num_from_mpfr(value);
    check(real, imaginary, true, precision + 64);
    num_destroy(&real);
    num_destroy(&imaginary);
    mpfr_set_prec(value, precision);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 160 + sign;
        if (!wanted())
            continue;
        require(test_clausen2_reference(NUM_PI_3, 256, value), "stationary complex original target");
        mpfr_nextbelow(value);
        number_t stationary = test_num_from_mpfr(value);
        mpfr_set_si_2exp(value, sign ? -3 : 3, -20000, MPFR_RNDN);
        number_t transverse = test_num_from_mpfr(value);
        check(stationary, transverse, true, precision);
        num_destroy(&stationary);
        num_destroy(&transverse);
    }
    selected = 200;
    reject((number_t){0}, EINVAL);
    selected = 201;
    reject(NUM_NEG_ONE, EDOM);
    selected = 202;
    number_t excessive = num_create_from_frac(51, 50);
    reject(excessive, EDOM);
    num_destroy(&excessive);
    static const double excluded[][2] = {{-.5,.25}, {0,.25}, {.125,1}, {4,.125}};
    for (unsigned index = 0; index < sizeof(excluded) / sizeof(*excluded); ++index) {
        selected = 210 + index;
        number_t r = num_create_from_double(excluded[index][0]);
        number_t i = num_create_from_double(excluded[index][1]);
        number_t target = num_create_from_parts(r, i);
        reject(target, index < 2 ? EDOM : 0);
        num_destroy(&target);
        num_destroy(&r);
        num_destroy(&i);
    }
    mpfr_clear(value);
    printf("PASS %zu public inverse Clausen assertions p=%zu\n", assertions, precision);
    return 0;
}
