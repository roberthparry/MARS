/**
 * @file test_complex_dilog.c
 * @brief Independent Cartesian continuation checks for private and public complex dilogarithms.
 *
 * A widened MPC Taylor continuation follows a path in the source half-plane. Its coefficients
 * come from z*f'(z)=-Log(1-z), independently of the numerical implementation's Bernoulli expansion
 * and reciprocal/reflection reductions. Short steps stay inside analytic disks; explicit tail and
 * arithmetic margins enclose both components before comparison. Stateful cases check precision,
 * conjugation, source preservation and host rounding without altering production test storage.
 * Reciprocal and mapped direct-power references independently cover severely unbalanced inputs;
 * exact fractions, constant-derived values and tiny centres exercise both ordinary and asymptotic work.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "number2-t.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"

static size_t precision, selected, assertions;
static bool use_public;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex dilog p=%zu case=%zu: %s errno=%d\n", precision, selected, message, errno);
        abort();
    }
}

static void check(number2_t real, number2_t imaginary)
{
    const char *selection = getenv("NUMBER2_DILOG_CASE");
    if (selection && selected != strtoul(selection, NULL, 10))
        return;
    numr_t r = num2_real_borrow(real), i = num2_real_borrow(imaginary);
    numc_t *source = numc_create(&r, &i);
    require(source, "original complex source");
    number2_t before = num2_complex_publish(numc_clone(source));
    require(num2_is_valid(before), "independent source snapshot");
    mpfr_t expected[2], repeated[2], actual;
    mpfr_inits2(precision, expected[0], expected[1], repeated[0], repeated[1], actual, (mpfr_ptr)0);
    require(test_dilog_complex_reference(real, imaginary, precision + 192, expected[0], expected[1]),
            "independent Taylor reference");
    require(test_dilog_complex_reference(real, imaginary, precision + 288, repeated[0], repeated[1]),
            "restarted wider Taylor reference");
    require(mpfr_equal_p(expected[0], repeated[0]) && mpfr_equal_p(expected[1], repeated[1]),
            "restarted independent reference agrees");
    if (precision <= 106 && ((selected >= 26 && selected <= 33) || selected == 570 || selected == 571)) {
        require(test_dilog_complex_reference_path(real, imaginary, precision + 320, repeated[0], repeated[1]),
                "independent original-point analytic path for reciprocal-reference overlap");
        require(mpfr_equal_p(expected[0], repeated[0]) && mpfr_equal_p(expected[1], repeated[1]),
                "analytic path and direct reciprocal-power references agree");
    }
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        size_t default_precision = num2_get_default_prec_bits();
        number2_t published = {0};
        if (use_public) {
            published = num2_dilog(before);
            require(num2_is_valid(published), "public enclosed complex result");
        } else {
            numc_t *result = numc_dilog(source, precision);
            require(result, "native enclosed complex result");
            published = num2_complex_publish(result);
        }
        require(num2_is_valid(published), "publish independent result");
        number2_t parts[2] = {num2_real_part(published), num2_imag_part(published)};
        for (unsigned component = 0; component < 2; ++component) {
            require(num2_get_effective_prec_bits(parts[component]) == precision, "explicit component precision");
            require(test_num2_real_to_mpfr(parts[component], actual), "export actual component");
            if (!mpfr_equal_p(actual, expected[component])) {
                mpfr_fprintf(stderr, "component=%u actual=%Ra expected=%Ra\n", component, actual, expected[component]);
                require(false, "independent nearest-even component");
            }
            ++assertions;
            num2_destroy(parts + component);
        }
        number2_t after = num2_complex_publish(numc_clone(source));
        require(num2_eq(before, after), "original complex source unchanged");
        require(fegetround() == modes[mode] && num2_get_default_prec_bits() == default_precision,
                "host mode and default unchanged");
        num2_destroy(&after);
        num2_destroy(&published);
    }
    require(!fesetround(saved_mode), "restore host mode");
    mpfr_clears(expected[0], expected[1], repeated[0], repeated[1], actual, (mpfr_ptr)0);
    numc_free(source);
    num2_destroy(&before);
}

static number2_t coordinate(double value)
{
    if (!use_public)
        return num2_create_from_double(value);
    mpfr_t rounded;
    mpfr_init2(rounded, precision);
    mpfr_set_d(rounded, value, MPFR_RNDN);
    number2_t result = test_num2_from_mpfr(rounded);
    mpfr_clear(rounded);
    return result;
}

static void check_small_components(void)
{
    number2_t denominator = num2_shl(NUM2_ONE, 20000);
    number2_t tiny = num2_div(NUM2_ONE, denominator), three = num2_create_from_long(3);
    number2_t triple = num2_mul(tiny, three), third = num2_div(tiny, three);
    number2_t ordinates[] = {tiny, triple, third};
    static const unsigned cases[] = {500, 510, 540};
    for (unsigned index = 0; index < sizeof(ordinates) / sizeof(*ordinates); ++index) {
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = cases[index] + sign;
            number2_t imaginary = sign ? num2_neg(ordinates[index]) : num2_clone(ordinates[index]);
            check(NUM2_ZERO, imaginary);
            num2_destroy(&imaginary);
        }
    }
    mpfr_t captured;
    mpfr_init2(captured, precision);
    mpfr_set_ui_2exp(captured, 1, -20000, MPFR_RNDN);
    number2_t ordinary = test_num2_from_mpfr(captured);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 520 + sign;
        number2_t imaginary = sign ? num2_neg(ordinary) : num2_clone(ordinary);
        check(NUM2_ZERO, imaginary);
        num2_destroy(&imaginary);
    }
    num2_destroy(&ordinary);
    num2_destroy(&third);
    num2_destroy(&triple);
    num2_destroy(&three);
    num2_destroy(&tiny);
    num2_destroy(&denominator);
    denominator = num2_shl(NUM2_ONE, 1000000);
    number2_t negative = num2_neg(NUM2_ONE), real = num2_div(negative, denominator);
    number2_t larger = num2_shl(denominator, 20000);
    tiny = num2_div(NUM2_ONE, larger);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 530 + sign;
        number2_t imaginary = sign ? num2_neg(tiny) : num2_clone(tiny);
        check(real, imaginary);
        num2_destroy(&imaginary);
    }
    number2_t positive = num2_neg(real);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 580 + sign;
        number2_t imaginary = sign ? num2_neg(tiny) : num2_clone(tiny);
        check(positive, imaginary);
        num2_destroy(&imaginary);
    }
    num2_destroy(&positive);
    mpfr_set_si_2exp(captured, -1, -1000000, MPFR_RNDN);
    number2_t ordinary_real = test_num2_from_mpfr(captured);
    mpfr_set_ui_2exp(captured, 1, -1020000, MPFR_RNDN);
    ordinary = test_num2_from_mpfr(captured);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 550 + sign;
        number2_t imaginary = sign ? num2_neg(ordinary) : num2_clone(ordinary);
        check(ordinary_real, imaginary);
        num2_destroy(&imaginary);
    }
    positive = num2_neg(ordinary_real);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 590 + sign;
        number2_t imaginary = sign ? num2_neg(ordinary) : num2_clone(ordinary);
        check(positive, imaginary);
        num2_destroy(&imaginary);
    }
    num2_destroy(&positive);
    if (getenv("NUMBER2_DILOG_CASE")) {
        number2_t extreme = num2_div(NUM2_ONE, denominator);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 560 + sign;
            number2_t imaginary = sign ? num2_neg(extreme) : num2_clone(extreme);
            check(NUM2_ZERO, imaginary);
            num2_destroy(&imaginary);
        }
        num2_destroy(&extreme);
    }
    num2_destroy(&ordinary);
    num2_destroy(&ordinary_real);
    num2_destroy(&tiny);
    num2_destroy(&larger);
    num2_destroy(&real);
    num2_destroy(&negative);
    num2_destroy(&denominator);
    mpfr_clear(captured);
    real = num2_create_from_frac(-1, 32);
    denominator = num2_shl(NUM2_ONE, 80);
    tiny = num2_div(NUM2_ONE, denominator);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 570 + sign;
        number2_t imaginary = sign ? num2_neg(tiny) : num2_clone(tiny);
        check(real, imaginary);
        num2_destroy(&imaginary);
    }
    num2_destroy(&tiny);
    num2_destroy(&denominator);
    num2_destroy(&real);
}

static void check_original_dyadic_capture(void)
{
    const char *selection = getenv("NUMBER2_DILOG_CASE");
    selected = 600;
    if (selection && strtoul(selection, NULL, 10) != selected)
        return;
    size_t before = num2_get_default_prec_bits();
    int mode = fegetround();
    number2_t denominator = num2_shl(NUM2_ONE, 20000), three = num2_create_from_long(-3);
    number2_t dyadic = num2_div(three, denominator), third = num2_create_from_frac(1, 3);
    numr_t source = num2_real_borrow(dyadic), other = num2_real_borrow(third);
    numf_t *sentinel = numf_small(7, 53), *output = sentinel;
    require(sentinel, "dyadic output sentinel");
    require(numr_capture_dyadic(&source, 1, &output) == 0 && output == sentinel,
            "original numerator limit declines without changing output");
    require(numr_capture_dyadic(&other, 65024, &output) == 0 && output == sentinel,
            "non-dyadic original fraction declines without changing output");
    numr_t named = num2_real_borrow(NUM2_LN2);
    require(numr_capture_dyadic(&named, 65024, &output) == 0 && output == sentinel,
            "named irrational source declines");
    require(numr_capture_dyadic(&source, 0, &output) == -1 && errno == EINVAL && output == sentinel,
            "zero numerator budget rejects without changing output");
    require(numr_capture_dyadic(NULL, 2, &output) == -1 && errno == EINVAL && output == sentinel,
            "invalid original rejects without changing output");
    require(numr_capture_dyadic(&source, 2, NULL) == -1 && errno == EINVAL, "missing output rejects");
    output = NULL;
    require(numr_capture_dyadic(&source, 2, &output) == 1 && output, "exact original negative dyadic");
    num2_destroy(&dyadic);
    numf_view_t view;
    require(numf_borrow(output, &view) && view.count == 1 && view.words[0] == 3 &&
                view.scale == -20000 && view.negative, "original bits and sign preserved");
    numf_free(output);
    number2_t zero = num2_create_from_double(-0.0);
    source = num2_real_borrow(zero);
    output = NULL;
    require(numr_capture_dyadic(&source, 2, &output) == 1 && output, "ordinary signed zero capture");
    num2_destroy(&zero);
    require(numf_borrow(output, &view) && !view.count && view.negative, "negative zero sign preserved");
    numf_free(output);
    numf_free(sentinel);
    num2_destroy(&zero);
    num2_destroy(&third);
    num2_destroy(&dyadic);
    num2_destroy(&three);
    num2_destroy(&denominator);
    require(num2_get_default_prec_bits() == before && fegetround() == mode, "capture preserves ambient state");
}

static void check_coefficient_banks(void)
{
    const char *selection = getenv("NUMBER2_DILOG_CASE");
    selected = 610;
    if (selection && strtoul(selection, NULL, 10) != selected)
        return;
    const numf_t *const *first = numf_dilog_coefficients(257, 2);
    require(first && first[0] && first[1], "first coefficient degree bank");
    numf_t *saved[2] = {numf_clone(first[0]), numf_clone(first[1])};
    require(saved[0] && saved[1], "coefficient generation snapshots");
    size_t original_precision = numf_precision(first[0]);
    const numf_t *const *other = numf_dilog_coefficients(original_precision, 19);
    require(other && other[18], "independent larger degree bank");
    size_t wider = original_precision <= 32000 ? 2 * original_precision : 64000;
    const numf_t *const *grown = numf_dilog_coefficients(wider, 2);
    require(grown && numf_precision(grown[0]) >= wider, "precision growth within the small degree bank");
    require(numf_order(first[0], saved[0]) == 0 && numf_order(first[1], saved[1]) == 0 &&
                numf_precision(first[0]) == original_precision, "older coefficient generation remains immutable");
    const numf_t *const *reused = numf_dilog_coefficients(257, 2);
    require(reused == grown, "direct reuse of the small degree bank");
    for (unsigned index = 0; index < 2; ++index) {
        size_t bits = numf_precision(grown[index]);
        mpfr_t expected, actual;
        mpfr_inits2(bits, expected, actual, (mpfr_ptr)0);
        mpfr_set_si(expected, index ? -1 : 1, MPFR_RNDN);
        mpfr_div_ui(expected, expected, index ? 3600 : 36, MPFR_RNDN);
        number2_t value = num2_float_publish(numf_clone(grown[index]));
        require(num2_is_valid(value) && test_num2_real_to_mpfr(value, actual) && mpfr_equal_p(actual, expected),
                "independent rational coefficient rounding");
        num2_destroy(&value);
        mpfr_clears(expected, actual, (mpfr_ptr)0);
    }
    require(!numf_dilog_coefficients(31, 2) && errno == EINVAL, "invalid coefficient precision");
    require(!numf_dilog_coefficients(257, 0) && errno == EINVAL, "invalid coefficient count");
    require(!numf_dilog_coefficients(257, 22001) && errno == EINVAL, "excessive coefficient count");
    static const size_t precisions[] = {256, 1024, 512};
    static const long denominators[] = {2, 64, 4};
    for (unsigned index = 0; index < sizeof(precisions) / sizeof(*precisions); ++index) {
        number2_t argument = num2_create_from_frac(1, denominators[index]);
        numr_t source = num2_real_borrow(argument);
        number2_t value = num2_float_publish(numf_dilog_germ(&source, precisions[index]));
        mpfr_t expected, actual;
        mpfr_inits2(precisions[index], expected, actual, (mpfr_ptr)0);
        mpfr_set_ui(expected, 1, MPFR_RNDN);
        mpfr_div_ui(expected, expected, denominators[index], MPFR_RNDN);
        mpfr_li2(expected, expected, MPFR_RNDN);
        require(num2_is_valid(value) && test_num2_real_to_mpfr(value, actual) && mpfr_equal_p(actual, expected),
                "dyadic row banks retain independent precision and degree");
        num2_destroy(&value);
        num2_destroy(&argument);
        mpfr_clears(expected, actual, (mpfr_ptr)0);
    }
    numf_clear(saved, 2);
}

/* Direct radius checks exercise the work contract, rather than only its final rounded consumers. */
static void check_short_bound(void)
{
    const char *selection = getenv("NUMBER2_DILOG_CASE");
    if (selection && strtoul(selection, NULL, 10) != 900)
        return;
    selected = 900;
    static const long coordinates[] = {-32, -31, -17, -1, 0, 1, 17, 31, 32};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (size_t x = 0; x < sizeof(coordinates) / sizeof(*coordinates); ++x)
        for (size_t y = 0; y < sizeof(coordinates) / sizeof(*coordinates); ++y) {
            number2_t exact[2] = {num2_create_from_frac(coordinates[x], 256),
                                   num2_create_from_frac(coordinates[y], 256)};
            mpc_t expected;
            mpc_init2(expected, 512);
            mpfr_t uncertainty, observed, distance, bound;
            mpfr_inits2(512, uncertainty, observed, distance, bound, (mpfr_ptr)0);
            require(test_dilog_complex_work_reference(exact[0], exact[1], 512, expected, uncertainty),
                    "independently bounded short defining-power reference");
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]), "select direct-bound host mode");
                numr_t source[2] = {num2_real_borrow(exact[0]), num2_real_borrow(exact[1])};
                numf_t *capture[2] = {numr_float_copy(source, 192), numr_float_copy(source + 1, 192)};
                numf_t *output[2] = {0};
                __int128 radius;
                require(capture[0] && capture[1] &&
                        numc_dilog_work_parts(capture[0], capture[1], 106, output, output + 1, &radius) == 1 &&
                        radius == -118, "short work supplies its complete tightened radius");
                numf_clear(capture, 2);
                mpfr_set_ui_2exp(bound, 1, -118, MPFR_RNDU);
                for (unsigned component = 0; component < 2; ++component) {
                    number2_t owner = num2_float_publish(output[component]);
                    require(num2_is_valid(owner) && test_num2_real_to_mpfr(owner, observed),
                            "short work survives original capture release");
                    mpfr_srcptr reference = component ? mpc_imagref(expected) : mpc_realref(expected);
                    mpfr_sub(distance, observed, reference, MPFR_RNDA);
                    mpfr_abs(distance, distance, MPFR_RNDU);
                    mpfr_add(distance, distance, uncertainty, MPFR_RNDU);
                    require(mpfr_less_p(distance, bound), "direct error and reference uncertainty fit2^-118");
                    num2_destroy(&owner);
                }
                require(fegetround() == modes[mode], "direct-bound host mode preserved");
            }
            num2_destroy(exact);
            num2_destroy(exact + 1);
            mpfr_clears(uncertainty, observed, distance, bound, (mpfr_ptr)0);
            mpc_clear(expected);
        }
    require(!fesetround(saved), "restore direct-bound host mode");
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *budget = getenv("NUMBER2_DILOG_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    use_public = getenv("NUMBER2_DILOG_PUBLIC") != NULL;
    require(scope && !num2_set_default_prec_bits(precision), "scope and precision");
    static const double arguments[][2] = {
        {.125, .125}, {0, .5}, {.5, .5}, {1, 1}, {1, .125},
        {2, .125}, {-.5, .75}, {-1, 1}, {10, 1}, {-16, 16}, {.5, .875}, {.75, .25},
        {16.25, .5}, {-1000, 500}, {1000, 1}, {1, 1000}, {-1024, .5}, {0, 1}, {1e6, 2e6}
    };
    for (size_t index = 0; index < sizeof(arguments) / sizeof(*arguments); ++index)
        for (int sign = 1; sign >= -1; sign -= 2) {
            selected = 2 * index + (sign < 0);
            number2_t real = coordinate(arguments[index][0]);
            number2_t imaginary = coordinate(sign * arguments[index][1]);
            check(real, imaginary);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
    selected = 100;
    number2_t third = num2_create_from_frac(1, 3), fifth = num2_create_from_frac(1, 5);
    check(third, fifth);
    selected = 101;
    number2_t negative = num2_neg(fifth);
    check(third, negative);
    num2_destroy(&third);
    num2_destroy(&fifth);
    num2_destroy(&negative);
    selected = 110;
    check(NUM2_PI, NUM2_LN2);
    selected = 111;
    check(NUM2_LN2, NUM2_PI);
    if (precision <= 256) {
        number2_t denominator = num2_shl(NUM2_ONE, 32);
        number2_t epsilon = num2_div(NUM2_ONE, denominator);
        number2_t below = num2_sub(NUM2_ONE, epsilon), above = num2_add(NUM2_ONE, epsilon);
        selected = 120;
        check(below, epsilon);
        selected = 121;
        check(above, epsilon);
        number2_t minus = num2_neg(epsilon);
        selected = 122;
        check(above, minus);
        num2_destroy(&denominator);
        num2_destroy(&epsilon);
        num2_destroy(&below);
        num2_destroy(&above);
        num2_destroy(&minus);
    }
    const char *selection = getenv("NUMBER2_DILOG_CASE");
    if (precision == 53 && (!selection || strtoul(selection, NULL, 10) == 130 ||
                            strtoul(selection, NULL, 10) == 131)) {
        selected = 130;
        number2_t denominator = num2_shl(NUM2_ONE, 256), epsilon = num2_div(NUM2_ONE, denominator);
        number2_t sixteen = num2_create_from_long(16), outside = num2_add(sixteen, epsilon);
        number2_t ordinate = num2_create_from_frac(1, 2);
        check(outside, ordinate);
        selected = 131;
        precision = 320;
        require(!num2_set_default_prec_bits(precision), "retain the original offset beyond the former boundary");
        check(outside, ordinate);
        precision = 53;
        require(!num2_set_default_prec_bits(precision), "restore precision after the exact boundary fixture");
        num2_destroy(&denominator);
        num2_destroy(&epsilon);
        num2_destroy(&sixteen);
        num2_destroy(&outside);
        num2_destroy(&ordinate);
    }
    if (precision <= 256 || selection) {
        static const unsigned exponents[] = {64, 256, 4096, 1000000};
        for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
            mpfr_t exact;
            mpfr_init2(exact, precision);
            mpfr_set_ui_2exp(exact, 1, exponents[index], MPFR_RNDN);
            number2_t real = test_num2_from_mpfr(exact);
            mpfr_div_2ui(exact, exact, 1, MPFR_RNDN);
            number2_t imaginary = test_num2_from_mpfr(exact);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 200 + 2 * index + sign;
                number2_t ordinate = sign ? num2_neg(imaginary) : num2_clone(imaginary);
                check(real, ordinate);
                num2_destroy(&ordinate);
            }
            number2_t negative = num2_neg(real);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 220 + 2 * index + sign;
                number2_t ordinate = sign ? num2_neg(imaginary) : num2_clone(imaginary);
                check(negative, ordinate);
                num2_destroy(&ordinate);
            }
            num2_destroy(&negative);
            num2_destroy(&real);
            num2_destroy(&imaginary);
            mpfr_clear(exact);
        }
    }
    if (precision <= 256 || selection) {
        static const unsigned exponents[] = {512, 20000, 1000000};
        number2_t half = num2_create_from_frac(1, 2);
        for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
            mpfr_t exact;
            mpfr_init2(exact, precision);
            mpfr_set_si_2exp(exact, -1, exponents[index], MPFR_RNDN);
            number2_t real = test_num2_from_mpfr(exact);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 300 + 2 * index + sign;
                number2_t imaginary = sign ? num2_neg(half) : num2_clone(half);
                check(real, imaginary);
                num2_destroy(&imaginary);
            }
            mpfr_set_ui_2exp(exact, 1, -(long)exponents[index] - 1, MPFR_RNDN);
            number2_t tiny = test_num2_from_mpfr(exact);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 350 + 2 * index + sign;
                number2_t imaginary = sign ? num2_neg(tiny) : num2_clone(tiny);
                check(real, imaginary);
                num2_destroy(&imaginary);
            }
            num2_destroy(&tiny);
            num2_destroy(&real);
            mpfr_clear(exact);
        }
        number2_t magnitude = num2_shl(NUM2_ONE, 20000), real = num2_neg(magnitude);
        number2_t third = num2_create_from_frac(1, 3);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 310 + sign;
            number2_t original_ordinate = sign ? num2_neg(half) : num2_clone(half);
            check(real, original_ordinate);
            num2_destroy(&original_ordinate);
            selected = 320 + sign;
            number2_t imaginary = sign ? num2_neg(third) : num2_clone(third);
            check(real, imaginary);
            num2_destroy(&imaginary);
            selected = 330 + sign;
            imaginary = sign ? num2_neg(NUM2_LN2) : num2_clone(NUM2_LN2);
            check(real, imaginary);
            num2_destroy(&imaginary);
            selected = 340 + sign;
            imaginary = sign ? num2_neg(half) : num2_clone(half);
            check(magnitude, imaginary);
            num2_destroy(&imaginary);
        }
        num2_destroy(&magnitude);
        num2_destroy(&real);
        num2_destroy(&third);
        num2_destroy(&half);
        magnitude = num2_shl(NUM2_ONE, 512);
        real = num2_neg(magnitude);
        number2_t denominator = num2_shl(NUM2_ONE, 20000);
        number2_t tiny = num2_div(NUM2_ONE, denominator);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 400 + sign;
            number2_t imaginary = sign ? num2_neg(tiny) : num2_clone(tiny);
            check(real, imaginary);
            num2_destroy(&imaginary);
        }
        num2_destroy(&tiny);
        num2_destroy(&denominator);
        num2_destroy(&real);
        num2_destroy(&magnitude);
        denominator = num2_shl(NUM2_ONE, 20000);
        tiny = num2_div(NUM2_ONE, denominator);
        number2_t negative_one = num2_neg(NUM2_ONE);
        number2_t negative_fraction = num2_create_from_frac(-3, 2);
        number2_t negative_named = num2_neg(NUM2_LN2);
        number2_t small_denominator = num2_shl(NUM2_ONE, 512);
        number2_t small = num2_div(negative_one, small_denominator);
        number2_t smaller = num2_div(negative_one, denominator);
        number2_t larger_denominator = num2_shl(denominator, 20000);
        number2_t smaller_ordinate = num2_div(NUM2_ONE, larger_denominator);
        number2_t centres[] = {negative_one, negative_fraction, negative_named, small, smaller};
        for (unsigned index = 0; index < sizeof(centres) / sizeof(*centres); ++index) {
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 410 + 10 * index + sign;
                number2_t ordinate = index == 4 ? smaller_ordinate : tiny;
                number2_t imaginary = sign ? num2_neg(ordinate) : num2_clone(ordinate);
                check(centres[index], imaginary);
                num2_destroy(&imaginary);
            }
        }
        size_t shift = (precision + 144) / 2 + 20;
        number2_t boundary_denominator = num2_shl(NUM2_ONE, shift);
        number2_t boundary = num2_div(NUM2_ONE, boundary_denominator);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 460 + sign;
            number2_t imaginary = sign ? num2_neg(boundary) : num2_clone(boundary);
            check(negative_fraction, imaginary);
            num2_destroy(&imaginary);
        }
        number2_t negative_integer = num2_create_from_long(-128);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 470 + sign;
            number2_t imaginary = sign ? num2_neg(tiny) : num2_clone(tiny);
            check(negative_integer, imaginary);
            num2_destroy(&imaginary);
        }
        num2_destroy(&negative_integer);
        num2_destroy(&boundary);
        num2_destroy(&boundary_denominator);
        num2_destroy(&larger_denominator);
        num2_destroy(&smaller_ordinate);
        num2_destroy(&small_denominator);
        num2_destroy(&smaller);
        num2_destroy(&small);
        num2_destroy(&negative_named);
        num2_destroy(&negative_fraction);
        num2_destroy(&negative_one);
        num2_destroy(&tiny);
        num2_destroy(&denominator);
    }
    if (precision <= 256 || selection)
        check_small_components();
    check_original_dyadic_capture();
    check_coefficient_banks();
    if (precision == 53)
        check_short_bound();
    printf("PASS %zu private complex dilogarithm assertions p=%zu\n", assertions, precision);
    return 0;
}
