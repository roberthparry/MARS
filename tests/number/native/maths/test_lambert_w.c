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

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_LAMBERT_REFERENCE_ACCESS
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

static bool reference(mpfr_ptr output, number2_t source, bool lower, size_t distance, size_t extra,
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
        ok = test_num2_real_to_mpfr(source, target);
    ok = ok && lambert_w_reference(output, target, lower, working, distance);
    mpfr_clear(target);
    return ok;
}

static void check(number2_t source, bool lower, size_t distance, unsigned named)
{
    const char *choice = getenv("NUMBER2_LAMBERT_CASE");
    if (choice && selected != strtoul(choice, NULL, 10))
        return;
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    require(reference(expected, source, lower, distance, 512, named) &&
            reference(confirmed, source, lower, distance, 1024, named), "two widened Halley roots");
    require(mpfr_equal_p(expected, confirmed), "independent reference roundings agree");
    number2_t snapshot = num2_clone(source);
    numr_t original = num2_real_borrow(source);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number2_t value = num2_float_publish(numf_lambert_w(&original, lower, precision));
        require(num2_is_valid(value) && test_num2_real_to_mpfr(value, actual), "native real branch result");
        if (!mpfr_equal_p(actual, expected))
            mpfr_fprintf(stderr, "observed=%Ra expected=%Ra\n", actual, expected);
        require(mpfr_equal_p(actual, expected) && num2_get_prec_bits(value) == precision,
                "independent rounding and requested precision");
        require(!mpfr_zero_p(expected) || !!mpfr_signbit(actual) == !!mpfr_signbit(expected),
                "principal signed zero");
        require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                fegetround() == modes[mode], "immutable originals, default and host mode");
        /* Public calls follow stored operand precision; wider originals additionally exercise the
         * private enclosure's independently chosen smaller output budget above. */
        if (num2_get_effective_prec_bits(source) == precision) {
            number2_t published = lower ? num2_lambert_Wm1(source) : num2_lambert_W0(source);
            require(num2_is_valid(published) && test_num2_real_to_mpfr(published, actual) && mpfr_equal_p(actual, expected) &&
                    (!mpfr_zero_p(expected) || !!mpfr_signbit(actual) == !!mpfr_signbit(expected)),
                    "public branch reproduces independent rounding and signed zero");
            require(named == 1 ? num2_is_exact(published) : num2_get_prec_bits(published) == precision,
                    "public exact identity or stored output precision");
            if (!lower) {
                number2_t alias = num2_productlog(source);
                require(num2_is_valid(alias) && num2_eq(alias, published), "public productlog alias");
                num2_destroy(&alias);
            }
            num2_destroy(&published);
        }
        num2_destroy(&value);
    }
    require(!fesetround(saved), "restore host mode");
    num2_destroy(&snapshot);
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *budget = getenv("NUMBER2_LAMBERT_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(scope && !num2_set_default_prec_bits(precision), "scope and precision");
    const double values[] = {0, 1e-100, .001, .125, .5, 1, 2, 10, 1e100, -.001, -.125, -.25, -.35, -0.0};
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        number2_t source = num2_create_from_double(values[i]);
        selected = i;
        check(source, false, 0, 0);
        if (values[i] < 0) {
            selected = 100 + i;
            check(source, true, 0, 0);
        }
        num2_destroy(&source);
    }
    selected = 200;
    check(NUM2_E, false, 0, 1);
    selected = 201;
    check(NUM2_PI, false, 0, 2);
    number2_t fraction = num2_create_from_frac(-1, 3);
    selected = 202;
    check(fraction, false, 0, 0);
    selected = 203;
    check(fraction, true, 0, 0);
    num2_destroy(&fraction);
    const size_t snapshot_precisions[] = {1, 7, 106, 6656};
    for (size_t i = 0; i <= sizeof(snapshot_precisions) / sizeof(*snapshot_precisions); ++i) {
        number2_t branch_point = i ? num2_const_prec(NUM2_NEG_INV_E, snapshot_precisions[i - 1]) :
                                    num2_clone(NUM2_NEG_INV_E);
        number2_t e = i ? num2_const_prec(NUM2_E, snapshot_precisions[i - 1]) : num2_clone(NUM2_E);
        number2_t principal = num2_lambert_W0(branch_point), lower = num2_lambert_Wm1(branch_point);
        number2_t unit = num2_productlog(e);
        require(num2_is_exact(principal) && num2_is_exact(lower) && num2_is_exact(unit) &&
                num2_eq(principal, NUM2_NEG_ONE) && num2_eq(lower, NUM2_NEG_ONE) && num2_eq(unit, NUM2_ONE),
                "named branch point and e identities survive snapshot precision");
        require(num2_is_immortal(principal) && num2_is_immortal(lower) && num2_is_immortal(unit) &&
                num2_get_default_prec_bits() == precision, "exact identities retain immortal ownership");
        num2_destroy(&principal);
        num2_destroy(&lower);
        num2_destroy(&unit);
        num2_destroy(&branch_point);
        num2_destroy(&e);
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
        number2_t source = test_num2_from_mpfr(dense);
        selected = 600 + i;
        check(source, false, 0, 0);
        num2_destroy(&source);
        if (i < 8) {
            mpfr_neg(dense, dense, MPFR_RNDN);
            source = test_num2_from_mpfr(dense);
            selected = 700 + i;
            check(source, false, 0, 0);
            selected = 800 + i;
            check(source, true, 0, 0);
            num2_destroy(&source);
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
            number2_t source = test_num2_from_mpfr(target);
            selected = 900 + 4 * i + 2 * side;
            check(source, false, 0, 0);
            ++selected;
            check(source, true, 0, 0);
            num2_destroy(&source);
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
        number2_t source = test_num2_from_mpfr(target);
        selected = 300 + i;
        check(source, false, distances[i], 0);
        selected = 400 + i;
        check(source, true, distances[i], 0);
        num2_destroy(&source);
        mpfr_clears(target, delta, (mpfr_ptr)0);
    }
    const double invalids[] = {-1, 0, 1};
    const char *choice = getenv("NUMBER2_LAMBERT_CASE");
    for (size_t i = 0; i < sizeof(invalids) / sizeof(*invalids); ++i) {
        selected = 500 + i;
        if (choice && selected != strtoul(choice, NULL, 10))
            continue;
        number2_t source = num2_create_from_double(invalids[i]);
        numr_t original = num2_real_borrow(source);
        errno = 0;
        numf_t *value = numf_lambert_w(&original, true, precision);
        require(!value && errno == EDOM, "lower branch real domain");
        numf_free(value);
        errno = 0;
        number2_t published = num2_lambert_Wm1(source);
        if (!invalids[i])
            require(!num2_is_valid(published) && errno == EDOM, "public lower branch excludes zero");
        else
            require(num2_is_valid(published) && !num2_is_real(published),
                    "public lower branch continues outside its real domain; independent phase checks cover its digits");
        num2_destroy(&published);
        if (!i) {
            errno = 0;
            value = numf_lambert_w(&original, false, precision);
            require(!value && errno == EDOM, "principal branch real domain");
            numf_free(value);
        }
        num2_destroy(&source);
    }
    number2_t invalid = num2_lambert_W0((number2_t){0});
    require(!num2_is_valid(invalid) && errno == EINVAL, "public invalid input");
    num2_destroy(&invalid);
    number2_t cartesian = num2_create_from_parts(NUM2_ONE, NUM2_ONE);
    invalid = num2_lambert_W0(cartesian);
    require(num2_is_valid(invalid) && !num2_is_real(invalid),
            "public principal Cartesian continuation; independent phase checks cover its digits");
    num2_destroy(&invalid);
    num2_destroy(&cartesian);
    printf("PASS %zu real Lambert W assertions p=%zu\n", assertions, precision);
    return 0;
}
