/**
 * @file test_normal_cdf_original.c
 * @brief Check cumulative Gaussian refinement from exact fractions and growing mathematical constants.
 *
 * Stateful fixtures retain their original exact or named coordinates while independent references
 * regenerate them at two wider budgets. Every host rounding mode must give the same final components.
 * Large negative integers exercise finite tails far beyond binary64's exponent range. Source ownership,
 * defaults, signed real-axis limits and independent component precision are checked explicitly.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_COMPLEX_ERROR_FORWARD_REFERENCE_ACCESS
#include "complex_error_forward_reference.h"

typedef struct {
    unsigned kind;
    long numerator;
    unsigned denominator;
} coordinate_t;

typedef struct {
    coordinate_t real;
    coordinate_t imaginary;
    bool cartesian;
} fixture_t;

static unsigned assertions, current_case, current_mode;
static size_t precision;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL original cumulative p=%zu case=%u mode=%u: %s errno=%d\n",
                precision, current_case, current_mode, message, errno);
        abort();
    }
}

static number2_t source_coordinate(coordinate_t fixture)
{
    static const number2_t *const named[] = {&NUM2_PI, &NUM2_E, &NUM2_SQRT_HALF, &NUM2_INV_E, &NUM2_LN2};
    return fixture.kind ? num2_clone(*named[fixture.kind - 1]) :
        num2_create_from_frac(fixture.numerator, fixture.denominator);
}

static void reference_e(mpfr_ptr value)
{
    mpfr_set_ui(value, 1, MPFR_RNDN);
    mpfr_exp(value, value, MPFR_RNDN);
}

static void reference_pi(mpfr_ptr value)
{
    mpfr_const_pi(value, MPFR_RNDN);
}

static void reference_sqrt_half(mpfr_ptr value)
{
    mpfr_set_ui_2exp(value, 1, -1, MPFR_RNDN);
    mpfr_sqrt(value, value, MPFR_RNDN);
}

static void reference_inv_e(mpfr_ptr value)
{
    mpfr_set_si(value, -1, MPFR_RNDN);
    mpfr_exp(value, value, MPFR_RNDN);
}

static void reference_ln2(mpfr_ptr value)
{
    mpfr_const_log2(value, MPFR_RNDN);
}

static void reference_coordinate(mpfr_ptr value, coordinate_t fixture)
{
    static void (*const named[])(mpfr_ptr) = {
        reference_pi, reference_e, reference_sqrt_half, reference_inv_e, reference_ln2
    };
    if (fixture.kind)
        named[fixture.kind - 1](value);
    else {
        mpfr_set_si(value, fixture.numerator, MPFR_RNDN);
        mpfr_div_ui(value, value, fixture.denominator, MPFR_RNDN);
    }
}

static void reference(mpc_ptr output, const fixture_t *fixture, unsigned extra)
{
    mpfr_prec_t working = mpc_get_prec(output) + extra;
    mpc_t argument, value;
    mpc_init2(argument, working);
    mpc_init2(value, working);
    mpfr_t root;
    mpfr_init2(root, working);
    reference_coordinate(mpc_realref(argument), fixture->real);
    reference_coordinate(mpc_imagref(argument), fixture->imaginary);
    bool real_axis = mpfr_zero_p(mpc_imagref(argument));
    mpfr_sqrt_ui(root, 2, MPFR_RNDN);
    mpc_div_fr(argument, argument, root, MPC_RNDNN);
    mpc_neg(argument, argument, MPC_RNDNN);
    if (real_axis) {
        mpfr_erfc(mpc_realref(value), mpc_realref(argument), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(value), 1);
    } else
        require(complex_error_forward_reference(value, argument, true, extra), "independent entire reference");
    mpc_div_2ui(value, value, 1, MPC_RNDNN);
    mpc_set(output, value, MPC_RNDNN);
    mpfr_clear(root);
    mpc_clear(value);
    mpc_clear(argument);
}

int main(void)
{
    const char *selected = getenv("NUMBER2_CDF_PRECISION");
    precision = selected ? strtoul(selected, NULL, 10) : 53;
    require(!num2_set_default_prec_bits(precision), "requested effective precision");
    static const fixture_t fixtures[] = {
        {{0, 1, 3}, {0, 0, 1}, false}, {{0, -7, 11}, {0, 0, 1}, false},
        {{0, 200, 3}, {0, 0, 1}, false}, {{0, -200, 3}, {0, 0, 1}, false},
        {{0, 1000, 1}, {0, 0, 1}, false}, {{0, -1000, 1}, {0, 0, 1}, false},
        {{1, 0, 1}, {0, 0, 1}, false}, {{2, 0, 1}, {0, 0, 1}, false},
        {{3, 0, 1}, {0, 0, 1}, false}, {{4, 0, 1}, {0, 0, 1}, false},
        {{5, 0, 1}, {0, 0, 1}, false}, {{0, 1, 3}, {0, 1, 7}, true},
        {{0, -7, 11}, {0, -3, 7}, true}, {{1, 0, 1}, {5, 0, 1}, true},
        {{0, 0, 1}, {0, 2, 3}, true}, {{0, 1, 3}, {0, 0, 1}, true}
    };
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const char *case_text = getenv("NUMBER2_CDF_CASE");
    int original_mode = fegetround();
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    for (current_case = 0; current_case < sizeof(fixtures) / sizeof(*fixtures); ++current_case) {
        if (case_text && strtoul(case_text, NULL, 10) != current_case)
            continue;
        const fixture_t *fixture = fixtures + current_case;
        number2_t real = source_coordinate(fixture->real), imaginary = source_coordinate(fixture->imaginary);
        number2_t source = fixture->cartesian ? num2_create_from_parts(real, imaginary) : num2_clone(real);
        number2_t snapshot = num2_clone(source);
        require(num2_is_valid(source) && num2_is_valid(snapshot), "original exact or named owner");
        reference(expected, fixture, 512);
        reference(confirmed, fixture, 1024);
        require(!mpc_cmp(expected, confirmed), "independent wider source recaptures agree");
        for (current_mode = 0; current_mode < sizeof(modes) / sizeof(*modes); ++current_mode) {
            require(!fesetround(modes[current_mode]), "select host rounding mode");
            number2_t result = num2_normal_cdf(source);
            require(num2_is_valid(result), "native original-source cumulative owner");
            number2_t r = num2_real_part(result), i = num2_imag_part(result);
            require(test_num2_to_mpfr(r, mpc_realref(actual)), "stored final real coordinate");
            if (fixture->cartesian)
                require(test_num2_to_mpfr(i, mpc_imagref(actual)) &&
                        num2_get_prec_bits(i) == precision, "stored final imaginary coordinate and precision");
            else
                mpfr_set_zero(mpc_imagref(actual), 1);
            if (mpc_cmp(actual, expected))
                mpfr_fprintf(stderr, "observed=(%Ra,%Ra) expected=(%Ra,%Ra)\n",
                             mpc_realref(actual), mpc_imagref(actual),
                             mpc_realref(expected), mpc_imagref(expected));
            require(!mpc_cmp(actual, expected) && num2_get_prec_bits(r) == precision,
                    "both final coordinates match wider mathematical sources");
            require(num2_eq(source, snapshot) && fegetround() == modes[current_mode] &&
                    num2_get_default_prec_bits() == precision, "source, mode and defaults remain unchanged");
            num2_destroy(&i);
            num2_destroy(&r);
            num2_destroy(&result);
        }
        num2_destroy(&snapshot);
        num2_destroy(&source);
        num2_destroy(&imaginary);
        num2_destroy(&real);
    }
    require(!fesetround(original_mode), "restore original host mode");
    mpc_clear(actual);
    mpc_clear(confirmed);
    mpc_clear(expected);
    mpfr_free_cache();
    printf("PASS %u original cumulative assertions p=%zu\n", assertions, precision);
    return 0;
}
