/**
 * @file test_lambert_complex.c
 * @brief Independent contraction checks for the private bounded complex principal Lambert germ.
 *
 * Quadrants, exact fractions, long source tails and widely separated coordinates exercise native
 * original-source refinement under all host rounding modes. Two independent MPC Picard enclosures
 * determine expected component rounding. Sources, their precision and caller defaults remain unchanged;
 * no reference state enters the native implementation and no memory tool is used.
 */
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_LAMBERT_COMPLEX_REFERENCE_ACCESS
#include "lambert_complex_reference.h"
#define MARS_NUMBER2_LAMBERT_BRANCH_REFERENCE_ACCESS
#include "lambert_branch_reference.h"
#define MARS_NUMBER2_LAMBERT_REFERENCE_ACCESS
#include "lambert_w_reference.h"

static size_t precision, assertions, selected;
static unsigned mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex Lambert germ p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected, mode, message, errno);
        abort();
    }
}

static bool reference(mpc_ptr output, number2_t real, number2_t imaginary, size_t extra, size_t cancellation)
{
    size_t working = 2 * precision + extra + cancellation;
    mpc_t source;
    mpc_init2(source, working);
    bool ok = test_num2_real_to_mpfr(real, mpc_realref(source)) && test_num2_real_to_mpfr(imaginary, mpc_imagref(source)) &&
              lambert_complex_reference(output, source, working);
    mpc_clear(source);
    return ok;
}

static void check(number2_t real, number2_t imaginary, size_t cancellation)
{
    const char *choice = getenv("NUMBER2_LAMBERT_COMPLEX_CASE");
    if (choice && selected != strtoul(choice, NULL, 10))
        return;
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    require(reference(expected, real, imaginary, 512, cancellation) &&
            reference(confirmed, real, imaginary, 1024, cancellation), "two independent Picard enclosures");
    require(mpc_cmp(expected, confirmed) == 0, "independent reference roundings agree");
    number2_t snapshots[2] = {num2_clone(real), num2_clone(imaginary)};
    number2_t cartesian = num2_create_from_parts(real, imaginary);
    numr_t source[2] = {num2_real_borrow(real), num2_real_borrow(imaginary)};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    bool general_principal = getenv("NUMBER2_LAMBERT_GENERAL_PRINCIPAL") != NULL;
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        numc_t *native = general_principal ? numc_lambert_branch(source, source + 1, 0, precision) :
                                            numc_lambert_principal(source, source + 1, precision);
        number2_t value = num2_complex_publish(native);
        require(num2_is_valid(value) && num2_get_prec_bits(value) == precision, "native requested owner precision");
        number2_t r = num2_real_part(value), i = num2_imag_part(value);
        require(test_num2_real_to_mpfr(r, mpc_realref(actual)) &&
                test_num2_real_to_mpfr(i, mpc_imagref(actual)), "native component export");
        if (mpc_cmp(expected, actual))
            mpfr_fprintf(stderr, "observed=(%Ra,%Ra) expected=(%Ra,%Ra)\n", mpc_realref(actual),
                         mpc_imagref(actual), mpc_realref(expected), mpc_imagref(expected));
        require(mpc_cmp(expected, actual) == 0, "independent component rounding");
        require(num2_eq(real, snapshots[0]) && num2_eq(imaginary, snapshots[1]) &&
                num2_get_default_prec_bits() == precision && fegetround() == modes[mode],
                "immutable original coordinates, default and host mode");
        if (num2_get_effective_prec_bits(cartesian) == precision) {
            number2_t published = num2_lambert_W0(cartesian), alias = num2_productlog(cartesian);
            number2_t published_real = num2_real_part(published), published_imaginary = num2_imag_part(published);
            require(num2_is_valid(published) && test_num2_real_to_mpfr(published_real, mpc_realref(actual)),
                    "public principal real component");
            require(test_num2_real_to_mpfr(published_imaginary, mpc_imagref(actual)) && mpc_cmp(expected, actual) == 0 &&
                    num2_get_prec_bits(published) == precision, "public principal component rounding and precision");
            require(num2_is_valid(alias) && num2_eq(alias, published), "public productlog Cartesian alias");
            require(num2_eq(real, snapshots[0]) && num2_eq(imaginary, snapshots[1]) &&
                    num2_get_default_prec_bits() == precision && fegetround() == modes[mode],
                    "public immutable originals, default and host mode");
            num2_destroy(&published_real);
            num2_destroy(&published_imaginary);
            num2_destroy(&published);
            num2_destroy(&alias);
        }
        num2_destroy(&r);
        num2_destroy(&i);
        num2_destroy(&value);
    }
    require(!fesetround(saved), "restore host mode");
    num2_destroy(snapshots);
    num2_destroy(snapshots + 1);
    num2_destroy(&cartesian);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
}

static void check_trial_estimate(void)
{
    const uint64_t words[] = {UINT64_MAX, UINT64_MAX, 1};
    numf_view_t source = {.words = words, .count = 3, .precision = 129, .scale = -129};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set trial host mode");
        source.negative = false;
        require(fabs(numf_trial_value(&source) - 1) <= 4 * DBL_EPSILON, "two-word positive trial");
        source.negative = true;
        require(fabs(numf_trial_value(&source) + 1) <= 4 * DBL_EPSILON, "two-word negative trial");
        source.count = 0;
        require(signbit(numf_trial_value(&source)), "trial negative zero");
        source.count = 3;
        require(fegetround() == modes[mode], "trial preserves host mode");
    }
    require(!fesetround(saved), "restore trial host mode");
}

static void check_continuation(number2_t real, number2_t imaginary, int branch)
{
    number2_t source = num2_create_from_parts(real, imaginary);
    size_t output_precision = num2_get_effective_prec_bits(source);
    mpc_t input, expected, confirmed, actual;
    mpc_init2(input, 2 * output_precision + 1024);
    mpc_init2(expected, output_precision);
    mpc_init2(confirmed, output_precision);
    mpc_init2(actual, output_precision);
    require(test_num2_real_to_mpfr(real, mpc_realref(input)) && test_num2_real_to_mpfr(imaginary, mpc_imagref(input)),
            "original continuation coordinates captured independently");
    bool real_root = !branch && num2_is_zero(imaginary) && num2_gt(real, NUM2_ZERO);
    bool verified;
    if (real_root) {
        verified = lambert_w_reference(mpc_realref(expected), mpc_realref(input), false,
                                       2 * output_precision + 512, 0) &&
                   lambert_w_reference(mpc_realref(confirmed), mpc_realref(input), false,
                                       2 * output_precision + 1024, 0);
        mpfr_set_zero(mpc_imagref(expected), 1);
        mpfr_set_zero(mpc_imagref(confirmed), 1);
    } else
        verified = lambert_branch_reference(expected, input, branch, 2 * output_precision + 512) &&
                   lambert_branch_reference(confirmed, input, branch, 2 * output_precision + 1024);
    require(verified && !mpc_cmp(expected, confirmed), "independent continuation and component enclosures");
    number2_t result = branch ? num2_lambert_Wm1(source) : num2_lambert_W0(source);
    number2_t parts[2] = {num2_real_part(result), num2_imag_part(result)};
    require(num2_is_valid(result) && num2_get_prec_bits(result) == output_precision &&
            test_num2_real_to_mpfr(parts[0], mpc_realref(actual)) && test_num2_real_to_mpfr(parts[1], mpc_imagref(actual)) &&
            !mpc_cmp(actual, expected), "public continuation retains original digits and enclosing precision");
    num2_destroy(parts);
    num2_destroy(parts + 1);
    num2_destroy(&result);
    num2_destroy(&source);
    mpc_clear(input);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
}

static void check_outer_bound(mpfr_srcptr coordinate, unsigned index, bool rational, bool imaginary_axis)
{
    selected = 310 + index;
    const char *choice = getenv("NUMBER2_LAMBERT_COMPLEX_CASE");
    if (choice && selected != strtoul(choice, NULL, 10))
        return;
    mpq_t exact;
    mpq_init(exact);
    mpfr_get_q(exact, coordinate);
    number2_t value = rational ? test_num2_from_q(exact) : test_num2_from_mpfr(coordinate);
    number2_t small = num2_create_from_frac(1, 16), snapshot = num2_clone(value);
    numr_t source[2] = {num2_real_borrow(imaginary_axis ? small : value),
                        num2_real_borrow(imaginary_axis ? value : small)};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set outer-bound host mode");
        errno = 0;
        numc_t *result = numc_lambert_principal(source, source + 1, precision);
        require(!result && errno == EDOM, "original source outside bounded rectangle");
        numc_free(result);
        errno = 0;
        check_continuation(imaginary_axis ? small : value, imaginary_axis ? value : small, 0);
        require(num2_eq(value, snapshot) && fegetround() == modes[mode], "outer-bound source and host mode unchanged");
    }
    require(!fesetround(saved), "restore outer-bound host mode");
    num2_destroy(&value);
    num2_destroy(&small);
    num2_destroy(&snapshot);
    mpq_clear(exact);
}

static void check_midpoint_neighbours(void)
{
    if (precision > 512)
        return;
    mpc_t point, exponential, input;
    mpc_init2(point, 2 * precision + 256);
    mpc_init2(exponential, 2 * precision + 256);
    mpc_init2(input, 2 * precision + 256);
    mpfr_t half, delta;
    mpfr_inits2(2 * precision + 256, half, delta, (mpfr_ptr)0);
    for (unsigned component = 0; component < 2; ++component) {
        for (unsigned side = 0; side < 2; ++side) {
            mpc_set_d_d(point, .0625, .03125, MPC_RNDNN);
            mpfr_ptr centre = component ? mpc_imagref(point) : mpc_realref(point);
            mpfr_set_ui_2exp(half, 1, -(mpfr_exp_t)precision - 4 - component, MPFR_RNDN);
            mpfr_set_ui_2exp(delta, 1, -2 * (mpfr_exp_t)precision - 128, MPFR_RNDN);
            if (!side)
                mpfr_neg(delta, delta, MPFR_RNDN);
            mpfr_add(centre, centre, half, MPFR_RNDN);
            mpfr_add(centre, centre, delta, MPFR_RNDN);
            mpc_exp(exponential, point, MPC_RNDNN);
            mpc_mul(input, point, exponential, MPC_RNDNN);
            mpq_t exact;
            mpq_init(exact);
            mpfr_get_q(exact, mpc_realref(input));
            number2_t real = test_num2_from_q(exact);
            mpfr_get_q(exact, mpc_imagref(input));
            number2_t imaginary = test_num2_from_q(exact);
            mpq_clear(exact);
            selected = 400 + 2 * component + side;
            check(real, imaginary, 0);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
    }
    mpfr_clears(half, delta, (mpfr_ptr)0);
    mpc_clear(point);
    mpc_clear(exponential);
    mpc_clear(input);
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *budget = getenv("NUMBER2_LAMBERT_COMPLEX_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(scope && !num2_set_default_prec_bits(precision), "scope and precision");
    check_trial_estimate();
    const double coordinates[][2] = {
        {.125, .125}, {.125, -.0625}, {-.125, .125}, {-.125, -.125},
        {.03125, .0625}, {-.0625, .03125}, {-.125, -.001}, {.001, .125}
    };
    for (size_t i = 0; i < sizeof(coordinates) / sizeof(*coordinates); ++i) {
        number2_t real = num2_create_from_double(coordinates[i][0]);
        number2_t imaginary = num2_create_from_double(coordinates[i][1]);
        selected = i;
        check(real, imaginary, 0);
        num2_destroy(&real);
        num2_destroy(&imaginary);
    }
    number2_t real = num2_create_from_frac(-1, 10), imaginary = num2_create_from_frac(1, 12);
    selected = 100;
    check(real, imaginary, 0);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    mpfr_t coordinate, delta;
    mpfr_inits2(precision + 192, coordinate, delta, (mpfr_ptr)0);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 2035);
    for (size_t index = 0; index < 16; ++index) {
        mpfr_urandomb(coordinate, random);
        mpfr_add_ui(coordinate, coordinate, 1, MPFR_RNDN);
        mpfr_div_2ui(coordinate, coordinate, 5, MPFR_RNDN);
        if (index & 1)
            mpfr_neg(coordinate, coordinate, MPFR_RNDN);
        real = test_num2_from_mpfr(coordinate);
        mpfr_urandomb(coordinate, random);
        mpfr_add_ui(coordinate, coordinate, 1, MPFR_RNDN);
        mpfr_div_2ui(coordinate, coordinate, 5, MPFR_RNDN);
        if (index & 2)
            mpfr_neg(coordinate, coordinate, MPFR_RNDN);
        imaginary = test_num2_from_mpfr(coordinate);
        selected = 200 + index;
        check(real, imaginary, 0);
        num2_destroy(&real);
        num2_destroy(&imaginary);
    }
    gmp_randclear(random);
    mpfr_set_ui_2exp(coordinate, 1, -3, MPFR_RNDN);
    mpfr_set_ui_2exp(delta, 1, -(mpfr_exp_t)precision - 137, MPFR_RNDN);
    mpfr_sub(coordinate, coordinate, delta, MPFR_RNDN);
    real = test_num2_from_mpfr(coordinate);
    imaginary = num2_create_from_frac(-1, 16);
    selected = 101;
    check(real, imaginary, 0);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    mpfr_set_ui_2exp(coordinate, 1, -3, MPFR_RNDN);
    mpfr_add(coordinate, coordinate, delta, MPFR_RNDN);
    for (unsigned sign = 0; sign < 2; ++sign) {
        for (unsigned axis = 0; axis < 2; ++axis)
            for (unsigned exact = 0; exact < 2; ++exact)
                check_outer_bound(coordinate, 4 * sign + 2 * axis + exact, exact, axis);
        mpfr_neg(coordinate, coordinate, MPFR_RNDN);
    }
    check_midpoint_neighbours();
    const unsigned cancellations[] = {256, 1200};
    for (size_t i = 0; i < sizeof(cancellations) / sizeof(*cancellations); ++i) {
        if (i && precision > 512)
            continue;
        mpfr_set_ui_2exp(coordinate, 1, -(mpfr_exp_t)cancellations[i], MPFR_RNDN);
        real = num2_create_from_frac(1, 16);
        imaginary = test_num2_from_mpfr(coordinate);
        selected = 102 + i;
        check(real, imaginary, cancellations[i]);
        num2_destroy(&real);
        num2_destroy(&imaginary);
    }
    mpfr_clears(coordinate, delta, (mpfr_ptr)0);
    real = num2_create_from_frac(1, 4);
    imaginary = num2_create_from_frac(1, 16);
    numr_t r = num2_real_borrow(real), i = num2_real_borrow(imaginary), zero = num2_real_borrow(NUM2_ZERO);
    errno = 0;
    numc_t *invalid = numc_lambert_principal(&r, &i, precision);
    require(!invalid && errno == EDOM, "explicit prototype source bound");
    numc_free(invalid);
    errno = 0;
    invalid = numc_lambert_principal(&zero, &i, precision);
    require(!invalid && errno == EDOM, "prototype axes remain separate");
    numc_free(invalid);
    check_continuation(imaginary, imaginary, -1);
    check_continuation(NUM2_ZERO, imaginary, 0);
    check_continuation(imaginary, NUM2_ZERO, 0);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    printf("PASS %zu complex Lambert principal assertions p=%zu\n", assertions, precision);
    return 0;
}
