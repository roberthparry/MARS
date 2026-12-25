/**
 * @file test_sinc_inverse.c
 * @brief Independent widened-root checks for the native decreasing inverse-sinc branch.
 *
 * Stored, fractional, named and near-one targets regenerate independently in each reference.
 * Host modes, final precision, immutable inputs and surrounding numerical scopes are checked.
 * Reference libraries provide no candidate digits or iteration data.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_INVSINC_REFERENCE_ACCESS
#include "invsinc_reference.h"

static size_t precision, assertions, selected;
static unsigned mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL inverse sinc p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected, mode, message, errno);
        abort();
    }
}

static bool capture(number_t source, mpfr_ptr output)
{
    if (!num_is_exact(source))
        return test_num_to_mpfr(source, output);
    mpq_t fraction;
    mpq_init(fraction);
    bool ok = test_num_to_q(source, fraction);
    if (ok)
        mpfr_set_q(output, fraction, MPFR_RNDN);
    mpq_clear(fraction);
    return ok;
}

static void reference(mpfr_ptr output, number_t source, unsigned kind, size_t distance, size_t extra)
{
    size_t working = 2 * precision + distance + extra;
    mpfr_t target;
    mpfr_init2(target, working);
    if (kind == 1) {
        mpfr_set_ui(target, 17, MPFR_RNDN);
        mpfr_div_ui(target, target, 43, MPFR_RNDN);
    } else if (kind == 2) {
        mpfr_const_pi(target, MPFR_RNDN);
        mpfr_ui_div(target, 2, target, MPFR_RNDN);
    } else if (kind == 3)
        mpfr_const_euler(target, MPFR_RNDN);
    else if (kind == 4) {
        mpfr_const_pi(target, MPFR_RNDN);
        mpfr_mul_2ui(target, target, 1, MPFR_RNDN);
        mpfr_log(target, target, MPFR_RNDN);
        mpfr_div_2ui(target, target, 1, MPFR_RNDN);
    }
    else
        require(capture(source, target), "original stored or exact target");
    require(invsinc_reference(output, target, working, distance), "independent reference convergence");
    mpfr_clear(target);
}

static void check(number_t source, unsigned kind, size_t distance)
{
    number_t snapshot = num_clone(source);
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    reference(expected, source, kind, distance, 512);
    reference(confirmed, source, kind, distance, 1024);
    require(mpfr_equal_p(expected, confirmed), "two independently widened reference roundings");
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number_t value = num_invsinc(source);
        require(num_is_valid(value) && capture(value, actual), "native owning inverse result");
        if (!mpfr_equal_p(actual, expected))
            mpfr_fprintf(stderr, "observed=%Ra expected=%Ra\n", actual, expected);
        require(mpfr_equal_p(actual, expected) && (num_is_exact(value) || num_get_prec_bits(value) == precision),
                "independent rounding and requested precision");
        require(num_eq(source, snapshot) && num_get_default_prec_bits() == precision &&
                fegetround() == modes[mode], "source, default and host mode unchanged");
        num_destroy(&value);
    }
    require(!fesetround(saved), "restore host mode");
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
    num_destroy(&snapshot);
}

static void check_axes(void)
{
    const double values[] = {0, .125, .5, .875, 1};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (size_t v = 0; v < sizeof(values) / sizeof(*values); ++v) {
        number_t real = num_create_from_double(values[v]);
        mpfr_t expected, confirmed, observed;
        mpfr_inits2(precision + 64, expected, confirmed, observed, (mpfr_ptr)0);
        precision += 64;
        reference(expected, real, 0, 0, 512);
        reference(confirmed, real, 0, 0, 1024);
        precision -= 64;
        require(mpfr_equal_p(expected, confirmed), "widened axis context references");
        for (unsigned negative = 0; negative < 2; ++negative) {
            number_t zero = num_create_from_double(negative ? -0.0 : 0.0);
            require(!num_set_prec_bits(&zero, precision + 64), "higher-precision imaginary zero");
            number_t source = num_create_from_parts(real, zero), snapshot = num_clone(source);
            for (mode = 0; mode < 4; ++mode) {
                selected = 3000 + v * 2 + negative;
                require(!fesetround(modes[mode]), "axis host mode");
                number_t value = num_invsinc(source);
                number_t r = num_real_part(value), i = num_imag_part(value);
                require(num_is_valid(value) && capture(r, observed) && mpfr_equal_p(expected, observed),
                        "axis real root and independent rounding");
                require(capture(i, observed) && mpfr_zero_p(observed) &&
                        !!mpfr_signbit(observed) == !negative, "analytic inverse-germ imaginary zero sign");
                require(num_get_prec_bits(value) == precision + 64 && num_eq(source, snapshot) &&
                        num_get_default_prec_bits() == precision && fegetround() == modes[mode],
                        "axis precision, originals, default and host mode");
                num_destroy(&i);
                num_destroy(&r);
                num_destroy(&value);
            }
            num_destroy(&snapshot);
            num_destroy(&source);
            num_destroy(&zero);
        }
        mpfr_clears(expected, confirmed, observed, (mpfr_ptr)0);
        num_destroy(&real);
    }
    require(!fesetround(saved_mode), "restore axis host mode");
}

int main(void)
{
    NUM_SCOPE(scope);
    const char *choice = getenv("NUMBER_INVSINC_PRECISION"), *case_choice = getenv("NUMBER_INVSINC_CASE");
    const char *random_choice = getenv("NUMBER_INVSINC_RANDOM");
    precision = choice ? strtoul(choice, NULL, 10) : 53;
    require(scope && !num_set_default_prec_bits(precision), "scope and requested precision");
    const double values[] = {0, 1e-100, .001, .125, .25, .375, .5, .625, .75, .875, .99,
                             0x1.fffffffffffffp-1, 1};
    size_t count = sizeof(values) / sizeof(*values);
    for (selected = 0; selected < count + 4; ++selected) {
        if (case_choice && selected != strtoul(case_choice, NULL, 10))
            continue;
        unsigned kind = selected < count ? 0 : (unsigned)(selected - count + 1);
        number_t source = kind == 1 ? num_create_from_frac(17, 43) : kind == 2 ? num_clone(NUM_2_PI) :
                           kind == 3 ? num_clone(NUM_EULER_MASCHERONI) :
                           kind == 4 ? num_clone(NUM_LOG_SQRT_2PI) :
                                       num_create_from_double(values[selected]);
        require(num_is_valid(source), "original source");
        check(source, kind, selected == 11 ? 53 : 0);
        num_destroy(&source);
    }
    if (!case_choice) {
        const unsigned distances[] = {5, 137, 1024, 4096};
        for (size_t i = 0; i < sizeof(distances) / sizeof(*distances); ++i) {
            selected = 1000 + i;
            number_t two = num_create_from_long(2), denominator = num_pow_int(two, distances[i]);
            number_t gap = num_div(NUM_ONE, denominator), source = num_sub(NUM_ONE, gap);
            check(source, 0, distances[i]);
            selected = 1100 + i;
            check(gap, 0, 0);
            num_destroy(&source);
            num_destroy(&gap);
            num_destroy(&denominator);
            num_destroy(&two);
        }
    }
    size_t random_count = random_choice ? strtoul(random_choice, NULL, 10) : 32;
    require(random_count <= 4096, "bounded deterministic full-width sweep");
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 0x97a416u);
    mpfr_t generated;
    mpfr_init2(generated, precision);
    for (size_t i = 0; i < random_count && !case_choice; ++i) {
        selected = 2000 + i;
        mpfr_urandomb(generated, random);
        mpfr_div_2ui(generated, generated, 1, MPFR_RNDN);
        mpfr_add_d(generated, generated, .25, MPFR_RNDN);
        number_t source = test_num_from_mpfr(generated);
        require(num_is_valid(source), "full-width original target");
        check(source, 0, 0);
        num_destroy(&source);
    }
    mpfr_clear(generated);
    gmp_randclear(random);
    if (!case_choice)
        check_axes();
    const long invalid[][2] = {{-1, 1}, {-1, 8}, {9, 8}, {2, 1}};
    for (selected = 0; selected < sizeof(invalid) / sizeof(*invalid); ++selected) {
        number_t source = num_create_from_frac(invalid[selected][0], invalid[selected][1]);
        errno = 0;
        number_t value = num_invsinc(source);
        require(!num_is_valid(value) && errno == EDOM, "real branch domain rejection");
        num_destroy(&value);
        num_destroy(&source);
    }
    errno = 0;
    number_t absent = num_invsinc((number_t){0});
    require(!num_is_valid(absent) && errno == EINVAL, "invalid source rejection");
    number_t nonreal = num_create_from_parts(NUM_HALF, NUM_QUARTER);
    errno = 0;
    number_t uncontinued = num_invsinc(nonreal);
    require(!num_is_valid(uncontinued) && errno == EDOM, "documented unfinished non-real continuation");
    num_destroy(&uncontinued);
    num_destroy(&nonreal);
    mpfr_free_cache();
    printf("PASS %zu inverse-sinc assertions p=%zu\n", assertions, precision);
    return 0;
}
