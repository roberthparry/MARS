/**
 * @file test_polynomial.c
 * @brief Exact rational reference checks for owning Chebyshev, Hermite and harmonic polynomial families.
 *
 * Independent three-term recurrences and forward harmonic sums evaluate rational Cartesian components without rounding.
 * Floating checks round that exact reference once with MPFR. The implementation instead uses binary
 * doubling or integer-coefficient Horner evaluation, so the reference does not mirror its algorithm.
 * Stateful precision, source ownership and host-rounding fixtures are kept as executable C checks.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpfr.h>

#include "number-t.h"
#include "test_numeric_reference.h"

typedef struct {
    mpq_t real, imaginary;
} rational_complex_t;

static size_t assertions;
static number_t (*const functions[])(number_t, number_t) = {
    num_chebyshev_Tn, num_chebyshev_Un, num_hermite_Hn, num_harmonic_poly
};

static void require(bool condition, const char *description)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL polynomial: %s\n", description);
        abort();
    }
}

static void reference(rational_complex_t *out, const rational_complex_t *input, unsigned degree, unsigned family)
{
    test_polynomial_reference(out->real, out->imaginary, input->real, input->imaginary, degree, family);
}

static number_t exact_owner(mpq_srcptr value)
{
    number_t result = test_num_from_q(value);
    require(num_is_valid(result), "exact input construction");
    return result;
}

static number_t finite_owner(mpfr_srcptr value)
{
    number_t result = test_num_from_mpfr(value);
    require(num_is_valid(result), "finite input construction");
    return result;
}

static void export_fraction(mpq_ptr out, number_t input)
{
    require(num_is_real(input), "real export source");
    require(test_num_to_q(input, out), "independent exact import");
}

static void check(number_t source, const rational_complex_t *exact, unsigned degree, size_t precision)
{
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    rational_complex_t expected;
    mpq_inits(expected.real, expected.imaginary, (mpq_ptr)0);
    mpq_t actual;
    mpq_init(actual);
    mpfr_t rounded;
    mpfr_init2(rounded, precision ? precision : 64);
    int saved = fegetround();
    size_t defaults = num_get_default_prec_bits();
    number_t source_real = num_real_part(source), source_imaginary = num_imag_part(source);
    bool exact_real = num_is_exact(source_real), exact_imaginary = num_is_exact(source_imaginary);
    num_destroy(&source_real);
    num_destroy(&source_imaginary);
    number_t order = num_create_from_long(degree);
    for (unsigned family = 0; family < sizeof(functions) / sizeof(*functions); ++family) {
        reference(&expected, exact, degree, family);
        if (precision) {
            if (degree != 1 || !exact_real) {
                mpfr_set_q(rounded, expected.real, MPFR_RNDN);
                mpfr_get_q(expected.real, rounded);
            }
            if (degree != 1 || !exact_imaginary) {
                mpfr_set_q(rounded, expected.imaginary, MPFR_RNDN);
                mpfr_get_q(expected.imaginary, rounded);
            }
        }
        for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "set host rounding");
            number_t result = functions[family](order, source);
            if (!num_is_valid(result))
                fprintf(stderr, "family=%u degree=%u precision=%zu errno=%d\n", family, degree, precision, errno);
            require(num_is_valid(result), "owning polynomial result");
            number_t real = num_real_part(result), imaginary = num_imag_part(result);
            export_fraction(actual, real);
            if (!mpq_equal(actual, expected.real))
                gmp_fprintf(stderr, "family=%u degree=%u precision=%zu real=%Qd expected=%Qd\n",
                            family, degree, precision, actual, expected.real);
            require(mpq_equal(actual, expected.real), "correctly rounded real polynomial");
            export_fraction(actual, imaginary);
            require(mpq_equal(actual, expected.imaginary), "correctly rounded imaginary polynomial");
            require(precision || num_is_exact(result), "preserve exact components");
            require(!precision || !degree || num_get_effective_prec_bits(result) == precision,
                    "preserve requested polynomial precision");
            require(fegetround() == modes[mode], "preserve host rounding");
            num_destroy(&real);
            num_destroy(&imaginary);
            num_destroy(&result);
        }
    }
    require(!fesetround(saved), "restore host rounding");
    require(num_get_default_prec_bits() == defaults, "preserve defaults");
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    export_fraction(actual, real);
    require(mpq_equal(actual, exact->real), "unchanged live real source");
    export_fraction(actual, imaginary);
    require(mpq_equal(actual, exact->imaginary), "unchanged live imaginary source");
    num_destroy(&real);
    num_destroy(&imaginary);
    num_destroy(&order);
    mpfr_clear(rounded);
    mpq_clears(actual, expected.real, expected.imaginary, (mpq_ptr)0);
}

static void named_sources(void)
{
    const size_t precisions[] = {1, 2, 53, 256, 1024};
    const unsigned degrees[] = {0, 1, 2, 8, 32};
    size_t defaults = num_get_default_prec_bits();
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num_set_default_prec_bits(precision), "set named-source precision");
        number_t snapshot = num_const_prec(NUM_PI, precision);
        rational_complex_t captured, expected;
        mpq_inits(captured.real, captured.imaginary, expected.real, expected.imaginary, (mpq_ptr)0);
        mpfr_t pi, rounded;
        mpfr_init2(pi, precision + 512);
        mpfr_init2(rounded, precision);
        mpfr_const_pi(pi, MPFR_RNDN);
        mpfr_get_q(captured.real, pi);
        mpq_t actual;
        mpq_init(actual);
        for (unsigned family = 0; family < sizeof(functions) / sizeof(*functions); ++family) {
            for (unsigned n = 0; n < sizeof(degrees) / sizeof(*degrees); ++n) {
                number_t order = num_create_from_long(degrees[n]);
                reference(&expected, &captured, degrees[n], family);
                mpfr_set_q(rounded, expected.real, MPFR_RNDN);
                mpfr_get_q(expected.real, rounded);
                for (unsigned owned = 0; owned < 2; ++owned) {
                    number_t input = owned ? snapshot : NUM_PI;
                    number_t result = functions[family](order, input);
                    require(num_is_valid(result), "named-constant polynomial result");
                    export_fraction(actual, result);
                    require(mpq_equal(actual, expected.real), "regenerate named source during refinement");
                    require(!degrees[n] || num_get_effective_prec_bits(result) == precision,
                            "named result precision");
                    num_destroy(&result);
                }
                num_destroy(&order);
            }
            for (unsigned owned = 0; owned < 2; ++owned) {
                errno = 0;
                number_t result = functions[family](owned ? snapshot : NUM_PI, NUM_ONE);
                require(!num_is_valid(result) && errno == EDOM, "irrational named degree remains invalid");
                num_destroy(&result);
            }
        }
        require(num_get_prec_bits(snapshot) == precision, "retain named snapshot precision");
        require(num_is_immortal(NUM_PI), "preserve shared constant");
        num_destroy(&snapshot);
        mpq_clears(actual, captured.real, captured.imaginary, expected.real, expected.imaginary, (mpq_ptr)0);
        mpfr_clears(pi, rounded, (mpfr_ptr)0);
    }
    require(!num_set_default_prec_bits(defaults), "restore named-source precision");
}

static void mixed_components(void)
{
    const size_t precisions[] = {53, 256, 1024};
    const unsigned degrees[] = {1, 2, 3, 4, 8, 16, 32};
    size_t defaults = num_get_default_prec_bits();
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num_set_default_prec_bits(precision), "set mixed-component precision");
        for (unsigned floating_real = 0; floating_real < 2; ++floating_real) {
            rational_complex_t captured;
            mpq_inits(captured.real, captured.imaginary, (mpq_ptr)0);
            mpq_set_si(captured.real, 1, 3);
            mpq_set_si(captured.imaginary, -2, 5);
            mpfr_t rounded;
            mpfr_init2(rounded, precision);
            mpfr_set_q(rounded, floating_real ? captured.real : captured.imaginary, MPFR_RNDN);
            mpfr_get_q(floating_real ? captured.real : captured.imaginary, rounded);
            number_t real = floating_real ? finite_owner(rounded) : exact_owner(captured.real);
            number_t imaginary = floating_real ? exact_owner(captured.imaginary) : finite_owner(rounded);
            number_t input = num_create_from_parts(real, imaginary);
            number_t two = num_create_from_long(2);
            number_t products[2] = {num_mul(input, two), num_mul(two, input)};
            for (unsigned order = 0; order < 2; ++order) {
                number_t restored = num_div(products[order], two);
                require(num_is_valid(restored) && num_eq(restored, input), "exact scalar round trip");
                number_t components[2] = {num_real_part(restored), num_imag_part(restored)};
                require(num_is_exact(components[floating_real ? 1 : 0]), "retain exact component under scaling");
                require(!num_is_exact(components[floating_real ? 0 : 1]), "retain floating component under scaling");
                num_destroy(components);
                num_destroy(components + 1);
                num_destroy(&restored);
                num_destroy(products + order);
            }
            num_destroy(&two);
            for (unsigned n = 0; n < sizeof(degrees) / sizeof(*degrees); ++n)
                check(input, &captured, degrees[n], precision);
            num_destroy(&input);
            num_destroy(&real);
            num_destroy(&imaginary);
            mpfr_clear(rounded);
            mpq_clears(captured.real, captured.imaginary, (mpq_ptr)0);
        }
    }
    require(!num_set_default_prec_bits(defaults), "restore mixed-component precision");
}

/* A floating zero must not hide an exact rational displacement from a polynomial root. */
static void mixed_axis_roots(void)
{
    const size_t precisions[] = {1, 2, 53, 106, 256};
    const unsigned offsets[] = {128, 512, 4096};
    const long centres[][2] = {{-2, 1}, {0, 1}, {1, 2}, {-1, 2}};
    const unsigned degrees[] = {2, 3, 5};
    size_t defaults = num_get_default_prec_bits();
    rational_complex_t captured;
    mpq_inits(captured.real, captured.imaginary, (mpq_ptr)0);
    mpq_t delta;
    mpq_init(delta);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        require(!num_set_default_prec_bits(precisions[p]), "set mixed-axis precision");
        for (size_t offset = 0; offset < sizeof(offsets) / sizeof(*offsets); ++offset) {
            mpq_set_ui(delta, 1, 1);
            mpq_div_2exp(delta, delta, offsets[offset]);
            for (size_t centre = 0; centre < sizeof(centres) / sizeof(*centres); ++centre) {
                for (unsigned axis = 0; axis < 2; ++axis) {
                    mpq_ptr exact = axis ? captured.imaginary : captured.real;
                    mpq_ptr structural_zero = axis ? captured.real : captured.imaginary;
                    mpq_set_si(exact, centres[centre][0], (unsigned long)centres[centre][1]);
                    mpq_add(exact, exact, delta);
                    mpq_set_ui(structural_zero, 0, 1);
                    number_t component = exact_owner(exact);
                    number_t zero = num_create_from_double(centre & 1 ? -0.0 : 0.0);
                    number_t input = num_create_from_parts(axis ? zero : component, axis ? component : zero);
                    for (size_t n = 0; n < sizeof(degrees) / sizeof(*degrees); ++n)
                        check(input, &captured, degrees[n], precisions[p]);
                    num_destroy(&input);
                    num_destroy(&zero);
                    num_destroy(&component);
                }
            }
        }
    }
    mpq_clears(delta, captured.real, captured.imaginary, (mpq_ptr)0);
    require(!num_set_default_prec_bits(defaults), "restore mixed-axis precision");
}

/* T3(x+1.5i) has imaginary part18*(x*x-1); retain exact neighbours of x=1. */
static void mixed_zero_curves(void)
{
    const size_t precisions[] = {2, 53, 256};
    const unsigned offsets[] = {128, 512, 2048};
    rational_complex_t captured;
    mpq_inits(captured.real, captured.imaginary, (mpq_ptr)0);
    mpq_set_ui(captured.imaginary, 3, 2);
    size_t defaults = num_get_default_prec_bits();
    for (unsigned p = 0; p < 3; ++p) {
        require(!num_set_default_prec_bits(precisions[p]), "set mixed zero-curve precision");
        for (unsigned offset = 0; offset < 3; ++offset) {
            mpz_set_ui(mpq_denref(captured.real), 1);
            mpz_mul_2exp(mpq_denref(captured.real), mpq_denref(captured.real), offsets[offset]);
            mpz_set(mpq_numref(captured.real), mpq_denref(captured.real));
            mpz_add_ui(mpq_numref(captured.real), mpq_numref(captured.real), 1);
            number_t real = exact_owner(captured.real), imaginary = num_create_from_double(1.5);
            number_t input = num_create_from_parts(real, imaginary);
            check(input, &captured, 3, precisions[p]);
            num_destroy(&input);
            num_destroy(&real);
            num_destroy(&imaginary);
        }
    }
    require(!num_set_default_prec_bits(defaults), "restore mixed zero-curve precision");
    mpq_clears(captured.real, captured.imaginary, (mpq_ptr)0);
}

int main(int argc, char **argv)
{
    if (argc > 1) {
        if (!strcmp(argv[1], "axis-roots"))
            mixed_axis_roots();
        else if (!strcmp(argv[1], "zero-curves"))
            mixed_zero_curves();
        else
            mixed_components();
        printf("PASS isolated mixed polynomial components: %zu assertions\n", assertions);
        return 0;
    }
    const unsigned degrees[] = {0, 1, 2, 3, 4, 5, 8, 15, 16, 31, 32, 63, 64};
    const size_t precisions[] = {1, 2, 53, 106, 256, 1024, 6656};
    const long numerators[] = {0, 1, -5, 17}, denominators[] = {1, 3, 7, 5};
    rational_complex_t exact;
    mpq_inits(exact.real, exact.imaginary, (mpq_ptr)0);
    for (unsigned complex = 0; complex < 2; ++complex) {
        for (size_t sample = 0; sample < sizeof(numerators) / sizeof(*numerators); ++sample) {
            mpq_set_si(exact.real, numerators[sample], denominators[sample]);
            mpq_set_si(exact.imaginary, complex ? -2 : 0, 5);
            number_t real = exact_owner(exact.real), imaginary = exact_owner(exact.imaginary);
            number_t source = complex ? num_create_from_parts(real, imaginary) : num_clone(real);
            for (size_t n = 0; n < sizeof(degrees) / sizeof(*degrees); ++n)
                check(source, &exact, degrees[n], 0);
            num_destroy(&source);
            num_destroy(&real);
            num_destroy(&imaginary);
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                rational_complex_t captured;
                mpq_inits(captured.real, captured.imaginary, (mpq_ptr)0);
                mpfr_t rounded;
                mpfr_init2(rounded, precisions[p]);
                mpfr_set_q(rounded, exact.real, MPFR_RNDN);
                mpfr_get_q(captured.real, rounded);
                real = finite_owner(rounded);
                mpfr_set_q(rounded, exact.imaginary, MPFR_RNDN);
                mpfr_get_q(captured.imaginary, rounded);
                imaginary = finite_owner(rounded);
                source = complex ? num_create_from_parts(real, imaginary) : num_clone(real);
                for (size_t n = 0; n < sizeof(degrees) / sizeof(*degrees); ++n)
                    check(source, &captured, degrees[n], precisions[p]);
                num_destroy(&source);
                num_destroy(&real);
                num_destroy(&imaginary);
                mpfr_clear(rounded);
                mpq_clears(captured.real, captured.imaginary, (mpq_ptr)0);
            }
        }
    }
    for (unsigned family = 0; family < sizeof(functions) / sizeof(*functions); ++family) {
        number_t integral = num_create_from_double(3.0), result = functions[family](integral, NUM_ONE);
        require(num_is_valid(result), "integral floating degree");
        num_destroy(&result);
        num_destroy(&integral);
        const number_t *const invalid[] = {&NUM_HALF, &NUM_NEG_ONE, &NUM_I, NULL};
        for (unsigned i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
            errno = 0;
            number_t bad = invalid[i] ? *invalid[i] : (number_t){0};
            result = functions[family](bad, NUM_ONE);
            require(!num_is_valid(result) && errno == (i == 3 ? EINVAL : EDOM), "invalid degree rejection");
        }
        result = functions[family](NUM_ONE, (number_t){0});
        require(!num_is_valid(result), "invalid argument rejection");
    }
    named_sources();
    mixed_components();
    mixed_axis_roots();
    mixed_zero_curves();
    mpq_clears(exact.real, exact.imaginary, (mpq_ptr)0);
    printf("PASS public polynomial families: %zu assertions\n", assertions);
    return 0;
}
