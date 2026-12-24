/**
 * @file test_complex_gamma.c
 * @brief Independent public complex Gamma/log-Gamma branch, precision and owning-lifetime checks.
 *
 * Two separately widened MPC compositions use zeta-derived coefficients and individually logged
 * recurrence factors. Exact fractions, stored dyadics, conjugates, negative-real reflection and
 * multiple phase turns are checked at selected precisions and all four host rounding modes.
 * Original arguments, defaults and complete result ownership remain part of the assertions.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"

static size_t precision, selected, assertions, selection = SIZE_MAX;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex Gamma p=%zu case=%zu assertion=%zu errno=%d: %s\n",
                precision, selected, assertions, errno, message);
        abort();
    }
}

static void check(number2_t original)
{
    if (selection != SIZE_MAX && selection != selected)
        return;
    mpc_t expected, confirmed;
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        require(test_gamma_complex_reference(original, logarithmic, 160, expected) &&
                test_gamma_complex_reference(original, logarithmic, 256, confirmed) &&
                mpc_cmp(expected, confirmed) == 0, "independently widened analytic reference agreement");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host rounding mode");
            num2_scope_t *scope = num2_scope_enter();
            require(scope != NULL, "source temporary scope");
            number2_t source = num2_clone(original), result = logarithmic ? num2_lgamma(source) : num2_gamma(source);
            require(num2_is_valid(result), "finite public non-real result");
            result = num2_scope_detach(result);
            num2_scope_leave(&scope);
            require(num2_is_valid(result) && num2_get_effective_prec_bits(result) == precision,
                    "result outlives source and has selected precision");
            number2_t parts[] = {num2_real_part(result), num2_imag_part(result)};
            for (unsigned part = 0; part < 2; ++part) {
                mpfr_srcptr reference = part ? mpc_imagref(expected) : mpc_realref(expected);
                require(test_num2_to_mpfr(parts[part], actual), "stored component export");
                if (!mpfr_equal_p(actual, reference))
                    mpfr_fprintf(stderr, "log=%u part=%u actual=%Ra expected=%Ra\n", logarithmic, part, actual, reference);
                require(mpfr_equal_p(actual, reference), "independent nearest-even Cartesian component");
                num2_destroy(parts + part);
            }
            num2_destroy(&result);
            require(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                    "source evaluation preserves host mode and default");
        }
    }
    require(!fesetround(saved_mode), "restore host mode");
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpfr_clear(actual);
}

static void tiny_distances(void)
{
    static const unsigned distances[] = {80, 512, 80, 80};
    mpq_t distance, real;
    mpq_inits(distance, real, NULL);
    for (unsigned index = 0; index < 4; ++index) {
        selected = 12 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        mpq_set_ui(distance, 1, 1);
        mpq_div_2exp(distance, distance, distances[index]);
        mpq_set_si(real, index == 2 ? 1 : -3, 1);
        if (index < 2)
            mpq_add(real, real, distance);
        for (unsigned conjugate = 0; conjugate < 2; ++conjugate) {
            number2_t x = test_num2_from_q(real), y = test_num2_from_q(distance);
            if (conjugate) {
                number2_t opposite = num2_neg(y);
                num2_destroy(&y);
                y = opposite;
            }
            number2_t source = num2_create_from_parts(x, y);
            num2_destroy(&x);
            num2_destroy(&y);
            check(source);
            num2_destroy(&source);
        }
    }
    mpq_clears(distance, real, NULL);
}

static void reference_real(number2_t x, bool logarithmic, mpfr_ptr output)
{
    number2_t source = num2_create_from_parts(x, NUM2_ONE_EIGHTH);
    mpc_t value;
    mpc_init2(value, mpfr_get_prec(output));
    require(test_gamma_complex_reference(source, logarithmic, 160, value), "independent midpoint construction");
    mpfr_set(output, mpc_realref(value), MPFR_RNDN);
    mpc_clear(value);
    num2_destroy(&source);
}

/* A2^-80 independent secant has derivative error O(2^-80). The root shift is O(2^-precision),
 * so exact dyadic neighbours2^(-precision-64) apart straddle the selected output midpoint.
 * No native Gamma value contributes to these sources or their prescribed adjacent answers. */
static void midpoint_neighbours(void)
{
    if (precision < 106)
        return;
    mpfr_t x, dx, f0, f1, slope, lower, upper, midpoint, root, input, displacement;
    mpfr_inits2(precision + 128, x, dx, f0, f1, slope, midpoint, root, input, displacement, (mpfr_ptr)0);
    mpfr_init2(lower, precision);
    mpfr_init2(upper, precision);
    mpq_t exact;
    mpq_init(exact);
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        selected = 20 + logarithmic;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        mpfr_set_d(x, .5, MPFR_RNDN);
        mpfr_set_ui_2exp(dx, 1, -80, MPFR_RNDN);
        reference_real(NUM2_HALF, logarithmic, f0);
        mpfr_add(input, x, dx, MPFR_RNDN);
        mpfr_get_q(exact, input);
        number2_t neighbour = test_num2_from_q(exact);
        reference_real(neighbour, logarithmic, f1);
        num2_destroy(&neighbour);
        mpfr_sub(slope, f1, f0, MPFR_RNDN);
        mpfr_div(slope, slope, dx, MPFR_RNDN);
        require(mpfr_sgn(slope) < 0, "independent local decreasing slope");
        mpfr_set(upper, f0, MPFR_RNDN);
        mpfr_set(lower, upper, MPFR_RNDN);
        mpfr_nextbelow(lower);
        mpfr_add(midpoint, lower, upper, MPFR_RNDN);
        mpfr_div_2ui(midpoint, midpoint, 1, MPFR_RNDN);
        mpfr_sub(root, midpoint, f0, MPFR_RNDN);
        mpfr_div(root, root, slope, MPFR_RNDN);
        mpfr_add(root, root, x, MPFR_RNDN);
        mpfr_set_ui_2exp(displacement, 1, -(mpfr_exp_t)precision - 64, MPFR_RNDN);
        for (unsigned side = 0; side < 2; ++side) {
            if (side)
                mpfr_add(input, root, displacement, MPFR_RNDN);
            else
                mpfr_sub(input, root, displacement, MPFR_RNDN);
            mpfr_get_q(exact, input);
            number2_t real = test_num2_from_q(exact), source = num2_create_from_parts(real, NUM2_ONE_EIGHTH);
            mpc_t reference;
            mpc_init2(reference, precision);
            require(test_gamma_complex_reference(source, logarithmic, 160, reference) &&
                    mpfr_equal_p(mpc_realref(reference), side ? lower : upper),
                    "exact source lies on prescribed side of output midpoint");
            mpc_clear(reference);
            check(source);
            num2_destroy(&source);
            num2_destroy(&real);
        }
    }
    mpq_clear(exact);
    mpfr_clears(x, dx, f0, f1, slope, lower, upper, midpoint, root, input, displacement, (mpfr_ptr)0);
}

int main(void)
{
    const char *bits = getenv("NUMBER2_COMPLEX_GAMMA_PRECISION"), *filter = getenv("NUMBER2_COMPLEX_GAMMA_CASE");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    if (filter)
        selection = strtoul(filter, NULL, 10);
    require(!num2_set_default_prec_bits(precision), "set default precision");
    static const long cases[][4] = {
        {1, 8, 1, 8}, {1, 2, 1, 2}, {1, 1, 1, 1}, {2, 1, 3, 1},
        {-1, 2, 1, 4}, {-3, 2, 1, 8}, {-3, 1, 1, 8}, {0, 1, 1, 2},
        {1, 8, 16, 1}, {17, 43, 103, 43}, {-17, 4, 11, 4}, {-33, 2, 1, 8}
    };
    for (unsigned index = 0; index < sizeof(cases) / sizeof(*cases); ++index) {
        selected = index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        for (unsigned conjugate = 0; conjugate < 2; ++conjugate) {
            number2_t real = num2_create_from_frac(cases[index][0], cases[index][1]);
            number2_t imaginary = num2_create_from_frac(conjugate ? -cases[index][2] : cases[index][2], cases[index][3]);
            number2_t source = num2_create_from_parts(real, imaginary);
            num2_destroy(&real);
            num2_destroy(&imaginary);
            check(source);
            num2_destroy(&source);
        }
    }
    tiny_distances();
    midpoint_neighbours();
    mpfr_free_cache();
    printf("PASS %zu complex Gamma assertions p=%zu\n", assertions, precision);
    return 0;
}
