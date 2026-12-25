/**
 * @file test_sinc.c
 * @brief Independent original-source MPFR checks for the isolated normalised-sinc implementation.
 *
 * Two reference budgets reconstruct stored, fractional and named arguments before sinpi and
 * division. All host modes, effective precision, caller scopes and immutable source handles are
 * checked. Exact near-integer fractions retain their original distance before either reference.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#include "test_numeric_reference.h"

static size_t precision, assertions, selected;
static unsigned mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL sinc p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected, mode, message, errno);
        abort();
    }
}

static bool capture(number_t source, mpfr_ptr output)
{
    if (!num_is_exact(source))
        return test_num_to_mpfr(source, output);
    mpq_t exact;
    mpq_init(exact);
    bool ok = test_num_to_q(source, exact);
    if (ok)
        mpfr_set_q(output, exact, MPFR_RNDN);
    mpq_clear(exact);
    return ok;
}

static void reference(mpfr_ptr output, number_t source, unsigned kind, size_t distance, size_t extra)
{
    size_t working = 2 * precision + extra + distance;
    mpfr_t x, value, denominator;
    mpfr_inits2(working, x, value, denominator, (mpfr_ptr)0);
    if (kind == 1) {
        mpfr_set_ui(x, 17, MPFR_RNDN);
        mpfr_div_ui(x, x, 43, MPFR_RNDN);
    } else if (kind == 2)
        mpfr_const_pi(x, MPFR_RNDN);
    else
        require(capture(source, x), "original stored or exact source");
    if (mpfr_zero_p(x))
        mpfr_set_ui(output, 1, MPFR_RNDN);
    else {
        mpfr_sinpi(value, x, MPFR_RNDN);
        mpfr_const_pi(denominator, MPFR_RNDN);
        mpfr_mul(denominator, denominator, x, MPFR_RNDN);
        mpfr_div(output, value, denominator, MPFR_RNDN);
    }
    mpfr_clears(x, value, denominator, (mpfr_ptr)0);
}

static void check(number_t source, unsigned kind, size_t distance)
{
    number_t snapshot = num_clone(source);
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    reference(expected, source, kind, distance, 512);
    reference(confirmed, source, kind, distance, 1024);
    require(mpfr_equal_p(expected, confirmed), "two independently widened final roundings");
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number_t result = num_sinc(source);
        require(num_is_valid(result) && capture(result, actual), "native owning sinc result");
        if (!mpfr_equal_p(actual, expected))
            mpfr_fprintf(stderr, "observed=%Ra expected=%Ra\n", actual, expected);
        require(mpfr_equal_p(actual, expected) &&
                (num_is_exact(result) || num_get_prec_bits(result) == precision),
                "independent rounding and final precision");
        require(num_eq(source, snapshot) && num_get_default_prec_bits() == precision &&
                fegetround() == modes[mode], "source, default and host mode unchanged");
        num_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
    num_destroy(&snapshot);
}

int main(void)
{
    NUM_SCOPE(scope);
    const char *chosen = getenv("NUMBER_SINC_PRECISION"), *case_choice = getenv("NUMBER_SINC_CASE");
    precision = chosen ? strtoul(chosen, NULL, 10) : 53;
    require(scope && !num_set_default_prec_bits(precision), "caller scope and requested precision");
    const double values[] = {-15.875, -5.25, -2, -1.5, -1, -.5, -.25, -1e-100, 0, 1e-100,
                             .125, .25, .375, .5, .75, 1, 1.25, 2, 7.875, 15.875, 1e100};
    size_t count = sizeof(values) / sizeof(*values);
    for (selected = 0; selected < count + 2; ++selected) {
        if (case_choice && selected != strtoul(case_choice, NULL, 10))
            continue;
        unsigned kind = selected < count ? 0 : (unsigned)(selected - count + 1);
        number_t source = kind == 1 ? num_create_from_frac(17, 43) : kind == 2 ? num_clone(NUM_PI) :
                           num_create_from_double(values[selected]);
        require(num_is_valid(source), "original source construction");
        check(source, kind, 0);
        num_destroy(&source);
    }
    const unsigned distances[] = {5, 137, 1024};
    const long centres[] = {4, 1, -1, 2, -2, 5, -5};
    for (size_t centre = 0; centre < sizeof(centres) / sizeof(*centres); ++centre) {
        number_t point = num_create_from_frac(centres[centre], 4);
        for (size_t index = 0; index < sizeof(distances) / sizeof(*distances); ++index) {
            number_t two = num_create_from_long(2), denominator = num_pow_int(two, distances[index]);
            number_t middle = num_mul(denominator, point);
            for (unsigned below = 0; below < 2; ++below) {
                selected = 100 + 100 * centre + 2 * index + below;
                if (case_choice && selected != strtoul(case_choice, NULL, 10))
                    continue;
                number_t numerator = below ? num_sub(middle, NUM_ONE) : num_add(middle, NUM_ONE);
                number_t source = num_div(numerator, denominator);
                require(num_is_valid(source) && num_is_exact(source), "exact boundary neighbour");
                check(source, 0, distances[index]);
                num_destroy(&source);
                num_destroy(&numerator);
            }
            num_destroy(&middle);
            num_destroy(&denominator);
            num_destroy(&two);
        }
        num_destroy(&point);
    }
    const unsigned exponents[] = {7, 137, 1024, 4096};
    for (size_t index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
        number_t two = num_create_from_long(2), power = num_pow_int(two, exponents[index]);
        number_t fraction = num_create_from_frac(17, 43);
        for (unsigned odd = 0; odd < 2; ++odd) {
            number_t whole = odd ? num_add(power, NUM_ONE) : num_clone(power);
            for (unsigned negative = 0; negative < 2; ++negative) {
                number_t signed_whole = negative ? num_neg(whole) : num_clone(whole);
                for (unsigned below = 0; below < 2; ++below) {
                    selected = 2000 + 8 * index + 4 * odd + 2 * negative + below;
                    if (case_choice && selected != strtoul(case_choice, NULL, 10))
                        continue;
                    number_t source = below ? num_sub(signed_whole, fraction) :
                                               num_add(signed_whole, fraction);
                    require(num_is_valid(source) && num_is_exact(source), "large exact fractional source");
                    check(source, 0, exponents[index] + 64);
                    num_destroy(&source);
                }
                num_destroy(&signed_whole);
            }
            num_destroy(&whole);
        }
        num_destroy(&fraction);
        num_destroy(&power);
        num_destroy(&two);
    }
    mpfr_free_cache();
    printf("PASS %zu sinc assertions p=%zu\n", assertions, precision);
    return 0;
}
