/**
 * @file test_waveform.c
 * @brief Independent exact-support, ownership and rounding checks for the public waveform family.
 *
 * Rational neighbours of discontinuities remain exact through arbitrary-width construction. Separately
 * rounded dyadic sources check finite precision and host-rounding independence. References use GMP
 * fractions and one final MPFR rounding, never the implementation's profile decisions or comparisons.
 * Stateful source lifetimes, real complex components and invalid domains require executable fixtures.
 */
#include <errno.h>
#include <fenv.h>
#include <gmp.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t assertions;
static number2_t (*const functions[])(number2_t) = {num2_step, num2_rect, num2_tri, num2_circ};

static void require(bool condition, const char *description)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL waveform: %s\n", description);
        abort();
    }
}

static void export_fraction(mpq_ptr output, number2_t value)
{
    number2_t real = num2_real_part(value);
    require(num2_is_valid(real), "export real component");
    require(test_num2_to_q(real, output), "independent fraction import");
    num2_destroy(&real);
}

static number2_t fraction_owner(mpq_srcptr value)
{
    number2_t result = test_num2_from_q(value);
    require(num2_is_valid(result), "exact input construction");
    return result;
}

static number2_t floating_owner(mpfr_srcptr value)
{
    number2_t result = test_num2_from_mpfr(value);
    require(num2_is_valid(result), "finite input construction");
    return result;
}

static void check_source(number2_t source, mpq_srcptr exact, size_t floating_precision)
{
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    mpq_t magnitude, actual, expected[4], after;
    mpq_inits(magnitude, actual, after, (mpq_ptr)0);
    for (unsigned i = 0; i < 4; ++i)
        mpq_init(expected[i]);
    mpq_abs(magnitude, exact);
    int sign = mpq_sgn(exact), half = mpq_cmp_ui(magnitude, 1, 2), one = mpq_cmp_ui(magnitude, 1, 1);
    mpq_set_ui(expected[0], sign < 0 ? 0 : 1, sign ? 1 : 2);
    mpq_set_ui(expected[1], half > 0 ? 0 : 1, half ? 1 : 2);
    mpq_set_ui(expected[2], 1, 1);
    if (one >= 0)
        mpq_set_ui(expected[2], 0, 1);
    else
        mpq_sub(expected[2], expected[2], magnitude);
    mpq_set_ui(expected[3], one > 0 ? 0 : 1, one ? 1 : 2);
    if (floating_precision && one < 0) {
        mpfr_t rounded;
        mpfr_init2(rounded, floating_precision);
        mpfr_set_q(rounded, expected[2], MPFR_RNDN);
        mpfr_get_q(expected[2], rounded);
        mpfr_clear(rounded);
    }
    int saved = fegetround();
    size_t defaults = num2_get_default_prec_bits();
    for (unsigned component = 0; component < 2; ++component) {
        number2_t owned = component ? num2_create_from_parts(source, NUM2_ZERO) : (number2_t){0};
        number2_t input = component ? owned : source;
        require(num2_is_valid(input), "real complex input");
        for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
            require(!fesetround(modes[m]), "set host rounding");
            for (unsigned operation = 0; operation < 4; ++operation) {
                number2_t result = functions[operation](input);
                require(num2_is_valid(result), "valid result");
                export_fraction(actual, result);
                require(mpq_equal(actual, expected[operation]), "independent exact waveform value");
                if (operation != 2 || !floating_precision || one >= 0)
                    require(num2_is_exact(result), "exact support decision");
                else
                    require(num2_get_prec_bits(result) == floating_precision, "interior finite precision");
                require(fegetround() == modes[m], "preserve host rounding");
                num2_destroy(&result);
            }
        }
        num2_destroy(&owned);
    }
    require(!fesetround(saved), "restore host rounding");
    require(num2_get_default_prec_bits() == defaults, "preserve default precision");
    export_fraction(after, source);
    require(mpq_equal(after, exact), "source remains unchanged and alive");
    for (unsigned i = 0; i < 4; ++i)
        mpq_clear(expected[i]);
    mpq_clears(magnitude, actual, after, (mpq_ptr)0);
}

static void rational_and_integer_cases(void)
{
    mpq_t exact;
    mpq_init(exact);
    for (long numerator = -17; numerator <= 17; ++numerator) {
        for (unsigned denominator = 1; denominator <= 17; ++denominator) {
            mpq_set_si(exact, numerator, denominator);
            mpq_canonicalize(exact);
            number2_t input = num2_create_from_frac(numerator, denominator);
            check_source(input, exact, 0);
            num2_destroy(&input);
        }
    }
    const unsigned widths[] = {15, 16, 17, 31, 32, 33, 63, 64, 65, 127, 128, 129, 256, 4096};
    for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); ++i) {
        mpq_set_ui(exact, 1, 1);
        mpq_mul_2exp(exact, exact, widths[i]);
        mpz_add_ui(mpq_numref(exact), mpq_numref(exact), 1);
        for (unsigned negative = 0; negative < 2; ++negative) {
            if (negative)
                mpq_neg(exact, exact);
            number2_t input = fraction_owner(exact);
            check_source(input, exact, 0);
            num2_destroy(&input);
        }
    }
    mpq_clear(exact);
}

static void support_neighbours(void)
{
    const unsigned precisions[] = {1, 2, 31, 32, 63, 64, 65, 127, 128, 129, 255, 256, 1024, 6656, 16384};
    mpq_t exact, captured;
    mpq_inits(exact, captured, (mpq_ptr)0);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        unsigned precision = precisions[p];
        mpfr_t rounded;
        mpfr_init2(rounded, precision);
        for (unsigned half = 0; half < 2; ++half) {
            for (int side = -1; side <= 1; ++side) {
                mpq_set_ui(exact, 1, 1);
                mpq_mul_2exp(exact, exact, precision);
                if (half)
                    mpq_div_2exp(exact, exact, 1);
                if (side < 0)
                    mpz_sub_ui(mpq_numref(exact), mpq_numref(exact), 1);
                else if (side > 0)
                    mpz_add_ui(mpq_numref(exact), mpq_numref(exact), 1);
                mpq_div_2exp(exact, exact, precision);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    if (negative)
                        mpq_neg(exact, exact);
                    number2_t source = fraction_owner(exact);
                    check_source(source, exact, 0);
                    num2_destroy(&source);
                    mpfr_set_q(rounded, exact, MPFR_RNDN);
                    mpfr_get_q(captured, rounded);
                    source = floating_owner(rounded);
                    check_source(source, captured, precision);
                    num2_destroy(&source);
                }
            }
        }
        mpfr_clear(rounded);
    }
    mpq_clears(exact, captured, (mpq_ptr)0);
}

int main(void)
{
    rational_and_integer_cases();
    support_neighbours();
    mpq_t zero;
    mpq_init(zero);
    number2_t signed_zero = num2_create_from_double(-0.0);
    check_source(signed_zero, zero, num2_get_prec_bits(signed_zero));
    num2_destroy(&signed_zero);
    mpq_clear(zero);
    for (unsigned operation = 0; operation < 4; ++operation) {
        errno = 0;
        number2_t result = functions[operation]((number2_t){0});
        require(!num2_is_valid(result) && errno == EINVAL, "invalid source rejection");
        errno = 0;
        result = functions[operation](NUM2_I);
        require(!num2_is_valid(result) && errno == EDOM, "non-real source rejection");
    }
    printf("PASS public waveform profiles: %zu assertions\n", assertions);
    return 0;
}
