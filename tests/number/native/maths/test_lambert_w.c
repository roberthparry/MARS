/**
 * @file test_lambert_w.c
 * @brief Independent widened-MPFR Halley checks for the public native finite real Lambert branches.
 *
 * Original dyadics, fractions, growing constants and branch-point neighbours are compared at several
 * precisions and under all host rounding modes. The reference performs cubic Halley steps, while
 * native acceptance depends on a derivative/residual enclosure. No reference state enters native work.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_LAMBERT_REFERENCE_ACCESS
#include "lambert_w_reference.h"

static size_t precision, assertions, selected;
static unsigned mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL real Lambert W p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected, mode, message, errno);
        abort();
    }
}

static bool reference(mpfr_ptr output, number_t source, bool lower, size_t distance, size_t extra,
                      unsigned named)
{
    size_t working = 2 * precision + distance + extra;
    mpfr_t target;
    mpfr_init2(target, working);
    bool ok = true;
    if (named == 1) {
        mpfr_set_ui(target, 1, MPFR_RNDN);
        mpfr_exp(target, target, MPFR_RNDN);
    } else if (named == 2)
        mpfr_const_pi(target, MPFR_RNDN);
    else
        ok = test_num_real_to_mpfr(source, target);
    ok = ok && lambert_w_reference(output, target, lower, working, distance);
    mpfr_clear(target);
    return ok;
}

static void check(number_t source, bool lower, size_t distance, unsigned named)
{
    const char *choice = getenv("NUMBER_LAMBERT_CASE");
    if (choice && selected != strtoul(choice, NULL, 10))
        return;
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    require(reference(expected, source, lower, distance, 512, named) &&
            reference(confirmed, source, lower, distance, 1024, named), "two widened Halley roots");
    require(mpfr_equal_p(expected, confirmed), "independent reference roundings agree");
    number_t snapshot = num_clone(source);
    numr_t original = num_real_borrow(source);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number_t value = num_float_publish(numf_lambert_w(&original, lower, precision));
        require(num_is_valid(value) && test_num_real_to_mpfr(value, actual), "native real branch result");
        if (!mpfr_equal_p(actual, expected))
            mpfr_fprintf(stderr, "observed=%Ra expected=%Ra\n", actual, expected);
        require(mpfr_equal_p(actual, expected) && num_get_prec_bits(value) == precision,
                "independent rounding and requested precision");
        require(!mpfr_zero_p(expected) || !!mpfr_signbit(actual) == !!mpfr_signbit(expected),
                "principal signed zero");
        require(num_eq(source, snapshot) && num_get_default_prec_bits() == precision &&
                fegetround() == modes[mode], "immutable originals, default and host mode");
        /* Public calls follow stored operand precision; wider originals additionally exercise the
         * private enclosure's independently chosen smaller output budget above. */
        if (num_get_effective_prec_bits(source) == precision) {
            number_t published = lower ? num_lambert_Wm1(source) : num_lambert_W0(source);
            require(num_is_valid(published) && test_num_real_to_mpfr(published, actual) && mpfr_equal_p(actual, expected) &&
                    (!mpfr_zero_p(expected) || !!mpfr_signbit(actual) == !!mpfr_signbit(expected)),
                    "public branch reproduces independent rounding and signed zero");
            require(named == 1 ? num_is_exact(published) : num_get_prec_bits(published) == precision,
                    "public exact identity or stored output precision");
            if (!lower) {
                number_t alias = num_productlog(source);
                require(num_is_valid(alias) && num_eq(alias, published), "public productlog alias");
                num_destroy(&alias);
            }
            num_destroy(&published);
        }
        num_destroy(&value);
    }
    require(!fesetround(saved), "restore host mode");
    num_destroy(&snapshot);
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
}

int main(void)
{
    NUM_SCOPE(scope);
    const char *budget = getenv("NUMBER_LAMBERT_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(scope && !num_set_default_prec_bits(precision), "scope and precision");
    const double values[] = {0, 1e-100, .001, .125, .5, 1, 2, 10, 1e100, -.001, -.125, -.25, -.35, -0.0};
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        number_t source = num_create_from_double(values[i]);
        selected = i;
        check(source, false, 0, 0);
        if (values[i] < 0) {
            selected = 100 + i;
            check(source, true, 0, 0);
        }
        num_destroy(&source);
    }
    selected = 200;
    check(NUM_E, false, 0, 1);
    selected = 201;
    check(NUM_PI, false, 0, 2);
    number_t fraction = num_create_from_frac(-1, 3);
    selected = 202;
    check(fraction, false, 0, 0);
    selected = 203;
    check(fraction, true, 0, 0);
    num_destroy(&fraction);
    const size_t snapshot_precisions[] = {1, 7, 106, 6656};
    for (size_t i = 0; i <= sizeof(snapshot_precisions) / sizeof(*snapshot_precisions); ++i) {
        number_t branch_point = i ? num_const_prec(NUM_NEG_INV_E, snapshot_precisions[i - 1]) :
                                    num_clone(NUM_NEG_INV_E);
        number_t e = i ? num_const_prec(NUM_E, snapshot_precisions[i - 1]) : num_clone(NUM_E);
        number_t principal = num_lambert_W0(branch_point), lower = num_lambert_Wm1(branch_point);
        number_t unit = num_productlog(e);
        require(num_is_exact(principal) && num_is_exact(lower) && num_is_exact(unit) &&
                num_eq(principal, NUM_NEG_ONE) && num_eq(lower, NUM_NEG_ONE) && num_eq(unit, NUM_ONE),
                "named branch point and e identities survive snapshot precision");
        require(num_is_immortal(principal) && num_is_immortal(lower) && num_is_immortal(unit) &&
                num_get_default_prec_bits() == precision, "exact identities retain immortal ownership");
        num_destroy(&principal);
        num_destroy(&lower);
        num_destroy(&unit);
        num_destroy(&branch_point);
        num_destroy(&e);
    }
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x6b5f2u);
    mpfr_t dense;
    mpfr_init2(dense, precision);
    for (unsigned i = 0; i < 16; ++i) {
        mpfr_urandomb(dense, random);
        mpfr_add_ui(dense, dense, 1, MPFR_RNDN);
        mpfr_mul_2si(dense, dense, i < 8 ? -(long)(33 + 4 * i) : 2, MPFR_RNDN);
        number_t source = test_num_from_mpfr(dense);
        selected = 600 + i;
        check(source, false, 0, 0);
        num_destroy(&source);
        if (i < 8) {
            mpfr_neg(dense, dense, MPFR_RNDN);
            source = test_num_from_mpfr(dense);
            selected = 700 + i;
            check(source, false, 0, 0);
            selected = 800 + i;
            check(source, true, 0, 0);
            num_destroy(&source);
        }
    }
    mpfr_clear(dense);
    gmp_randclear(random);
    /* Original inputs on both sides of the quarter-sized fast-domain boundary may capture to
     * the same work value. Their independently retained tails must still determine rounding. */
    const size_t quarter_distances[] = {53, 160, 193};
    for (size_t i = 0; i < sizeof(quarter_distances) / sizeof(*quarter_distances); ++i) {
        mpfr_t target, delta;
        mpfr_inits2(precision + quarter_distances[i] + 64, target, delta, (mpfr_ptr)0);
        for (unsigned side = 0; side < 2; ++side) {
            mpfr_set_si_2exp(target, -1, -2, MPFR_RNDN);
            mpfr_set_si_2exp(delta, side ? 1 : -1, -(mpfr_exp_t)quarter_distances[i], MPFR_RNDN);
            mpfr_add(target, target, delta, MPFR_RNDN);
            number_t source = test_num_from_mpfr(target);
            selected = 900 + 4 * i + 2 * side;
            check(source, false, 0, 0);
            ++selected;
            check(source, true, 0, 0);
            num_destroy(&source);
        }
        mpfr_clears(target, delta, (mpfr_ptr)0);
    }
    const size_t distances[] = {26, 137, 1024, 4096};
    for (size_t i = 0; i < sizeof(distances) / sizeof(*distances); ++i) {
        mpfr_t target, delta;
        mpfr_inits2(distances[i] + precision + 64, target, delta, (mpfr_ptr)0);
        mpfr_set_ui(target, 1, MPFR_RNDN);
        mpfr_exp(target, target, MPFR_RNDN);
        mpfr_ui_div(target, 1, target, MPFR_RNDN);
        mpfr_neg(target, target, MPFR_RNDN);
        mpfr_set_ui_2exp(delta, 1, -(mpfr_exp_t)distances[i], MPFR_RNDN);
        mpfr_add(target, target, delta, MPFR_RNDN);
        number_t source = test_num_from_mpfr(target);
        selected = 300 + i;
        check(source, false, distances[i], 0);
        selected = 400 + i;
        check(source, true, distances[i], 0);
        num_destroy(&source);
        mpfr_clears(target, delta, (mpfr_ptr)0);
    }
    const double invalids[] = {-1, 0, 1};
    const char *choice = getenv("NUMBER_LAMBERT_CASE");
    for (size_t i = 0; i < sizeof(invalids) / sizeof(*invalids); ++i) {
        selected = 500 + i;
        if (choice && selected != strtoul(choice, NULL, 10))
            continue;
        number_t source = num_create_from_double(invalids[i]);
        numr_t original = num_real_borrow(source);
        errno = 0;
        numf_t *value = numf_lambert_w(&original, true, precision);
        require(!value && errno == EDOM, "lower branch real domain");
        numf_free(value);
        errno = 0;
        number_t published = num_lambert_Wm1(source);
        if (!invalids[i])
            require(!num_is_valid(published) && errno == EDOM, "public lower branch excludes zero");
        else
            require(num_is_valid(published) && !num_is_real(published),
                    "public lower branch continues outside its real domain; independent phase checks cover its digits");
        num_destroy(&published);
        if (!i) {
            errno = 0;
            value = numf_lambert_w(&original, false, precision);
            require(!value && errno == EDOM, "principal branch real domain");
            numf_free(value);
        }
        num_destroy(&source);
    }
    number_t invalid = num_lambert_W0((number_t){0});
    require(!num_is_valid(invalid) && errno == EINVAL, "public invalid input");
    num_destroy(&invalid);
    number_t cartesian = num_create_from_parts(NUM_ONE, NUM_ONE);
    invalid = num_lambert_W0(cartesian);
    require(num_is_valid(invalid) && !num_is_real(invalid),
            "public principal Cartesian continuation; independent phase checks cover its digits");
    num_destroy(&invalid);
    num_destroy(&cartesian);
    printf("PASS %zu real Lambert W assertions p=%zu\n", assertions, precision);
    return 0;
}
