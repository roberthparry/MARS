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

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_DILOG_REFERENCE_ACCESS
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

static void check(number_t real, number_t imaginary)
{
    const char *selection = getenv("NUMBER_DILOG_CASE");
    if (selection && selected != strtoul(selection, NULL, 10))
        return;
    numr_t r = num_real_borrow(real), i = num_real_borrow(imaginary);
    numc_t *source = numc_create(&r, &i);
    require(source, "original complex source");
    number_t before = num_complex_publish(numc_clone(source));
    require(num_is_valid(before), "independent source snapshot");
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
        size_t default_precision = num_get_default_prec_bits();
        number_t published = {0};
        if (use_public) {
            published = num_dilog(before);
            require(num_is_valid(published), "public enclosed complex result");
        } else {
            numc_t *result = numc_dilog(source, precision);
            require(result, "native enclosed complex result");
            published = num_complex_publish(result);
        }
        require(num_is_valid(published), "publish independent result");
        number_t parts[2] = {num_real_part(published), num_imag_part(published)};
        for (unsigned component = 0; component < 2; ++component) {
            require(num_get_effective_prec_bits(parts[component]) == precision, "explicit component precision");
            require(test_num_real_to_mpfr(parts[component], actual), "export actual component");
            if (!mpfr_equal_p(actual, expected[component])) {
                mpfr_fprintf(stderr, "component=%u actual=%Ra expected=%Ra\n", component, actual, expected[component]);
                require(false, "independent nearest-even component");
            }
            ++assertions;
            num_destroy(parts + component);
        }
        number_t after = num_complex_publish(numc_clone(source));
        require(num_eq(before, after), "original complex source unchanged");
        require(fegetround() == modes[mode] && num_get_default_prec_bits() == default_precision,
                "host mode and default unchanged");
        num_destroy(&after);
        num_destroy(&published);
    }
    require(!fesetround(saved_mode), "restore host mode");
    mpfr_clears(expected[0], expected[1], repeated[0], repeated[1], actual, (mpfr_ptr)0);
    numc_free(source);
    num_destroy(&before);
}

static number_t coordinate(double value)
{
    if (!use_public)
        return num_create_from_double(value);
    mpfr_t rounded;
    mpfr_init2(rounded, precision);
    mpfr_set_d(rounded, value, MPFR_RNDN);
    number_t result = test_num_from_mpfr(rounded);
    mpfr_clear(rounded);
    return result;
}

static void check_small_components(void)
{
    number_t denominator = number_shl_floor(NUM_ONE, 20000);
    number_t tiny = num_div(NUM_ONE, denominator), three = num_create_from_long(3);
    number_t triple = num_mul(tiny, three), third = num_div(tiny, three);
    number_t ordinates[] = {tiny, triple, third};
    static const unsigned cases[] = {500, 510, 540};
    for (unsigned index = 0; index < sizeof(ordinates) / sizeof(*ordinates); ++index) {
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = cases[index] + sign;
            number_t imaginary = sign ? num_neg(ordinates[index]) : num_clone(ordinates[index]);
            check(NUM_ZERO, imaginary);
            num_destroy(&imaginary);
        }
    }
    mpfr_t captured;
    mpfr_init2(captured, precision);
    mpfr_set_ui_2exp(captured, 1, -20000, MPFR_RNDN);
    number_t ordinary = test_num_from_mpfr(captured);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 520 + sign;
        number_t imaginary = sign ? num_neg(ordinary) : num_clone(ordinary);
        check(NUM_ZERO, imaginary);
        num_destroy(&imaginary);
    }
    num_destroy(&ordinary);
    num_destroy(&third);
    num_destroy(&triple);
    num_destroy(&three);
    num_destroy(&tiny);
    num_destroy(&denominator);
    denominator = number_shl_floor(NUM_ONE, 1000000);
    number_t negative = num_neg(NUM_ONE), real = num_div(negative, denominator);
    number_t larger = number_shl_floor(denominator, 20000);
    tiny = num_div(NUM_ONE, larger);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 530 + sign;
        number_t imaginary = sign ? num_neg(tiny) : num_clone(tiny);
        check(real, imaginary);
        num_destroy(&imaginary);
    }
    number_t positive = num_neg(real);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 580 + sign;
        number_t imaginary = sign ? num_neg(tiny) : num_clone(tiny);
        check(positive, imaginary);
        num_destroy(&imaginary);
    }
    num_destroy(&positive);
    mpfr_set_si_2exp(captured, -1, -1000000, MPFR_RNDN);
    number_t ordinary_real = test_num_from_mpfr(captured);
    mpfr_set_ui_2exp(captured, 1, -1020000, MPFR_RNDN);
    ordinary = test_num_from_mpfr(captured);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 550 + sign;
        number_t imaginary = sign ? num_neg(ordinary) : num_clone(ordinary);
        check(ordinary_real, imaginary);
        num_destroy(&imaginary);
    }
    positive = num_neg(ordinary_real);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 590 + sign;
        number_t imaginary = sign ? num_neg(ordinary) : num_clone(ordinary);
        check(positive, imaginary);
        num_destroy(&imaginary);
    }
    num_destroy(&positive);
    if (getenv("NUMBER_DILOG_CASE")) {
        number_t extreme = num_div(NUM_ONE, denominator);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 560 + sign;
            number_t imaginary = sign ? num_neg(extreme) : num_clone(extreme);
            check(NUM_ZERO, imaginary);
            num_destroy(&imaginary);
        }
        num_destroy(&extreme);
    }
    num_destroy(&ordinary);
    num_destroy(&ordinary_real);
    num_destroy(&tiny);
    num_destroy(&larger);
    num_destroy(&real);
    num_destroy(&negative);
    num_destroy(&denominator);
    mpfr_clear(captured);
    real = num_create_from_frac(-1, 32);
    denominator = number_shl_floor(NUM_ONE, 80);
    tiny = num_div(NUM_ONE, denominator);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 570 + sign;
        number_t imaginary = sign ? num_neg(tiny) : num_clone(tiny);
        check(real, imaginary);
        num_destroy(&imaginary);
    }
    num_destroy(&tiny);
    num_destroy(&denominator);
    num_destroy(&real);
}

static void check_original_dyadic_capture(void)
{
    const char *selection = getenv("NUMBER_DILOG_CASE");
    selected = 600;
    if (selection && strtoul(selection, NULL, 10) != selected)
        return;
    size_t before = num_get_default_prec_bits();
    int mode = fegetround();
    number_t denominator = number_shl_floor(NUM_ONE, 20000), three = num_create_from_long(-3);
    number_t dyadic = num_div(three, denominator), third = num_create_from_frac(1, 3);
    numr_t source = num_real_borrow(dyadic), other = num_real_borrow(third);
    numf_t *sentinel = numf_small(7, 53), *output = sentinel;
    require(sentinel, "dyadic output sentinel");
    require(numr_capture_dyadic(&source, 1, &output) == 0 && output == sentinel,
            "original numerator limit declines without changing output");
    require(numr_capture_dyadic(&other, 65024, &output) == 0 && output == sentinel,
            "non-dyadic original fraction declines without changing output");
    numr_t named = num_real_borrow(NUM_LN2);
    require(numr_capture_dyadic(&named, 65024, &output) == 0 && output == sentinel,
            "named irrational source declines");
    require(numr_capture_dyadic(&source, 0, &output) == -1 && errno == EINVAL && output == sentinel,
            "zero numerator budget rejects without changing output");
    require(numr_capture_dyadic(NULL, 2, &output) == -1 && errno == EINVAL && output == sentinel,
            "invalid original rejects without changing output");
    require(numr_capture_dyadic(&source, 2, NULL) == -1 && errno == EINVAL, "missing output rejects");
    output = NULL;
    require(numr_capture_dyadic(&source, 2, &output) == 1 && output, "exact original negative dyadic");
    num_destroy(&dyadic);
    numf_view_t view;
    require(numf_borrow(output, &view) && view.count == 1 && view.words[0] == 3 &&
                view.scale == -20000 && view.negative, "original bits and sign preserved");
    numf_free(output);
    number_t zero = num_create_from_double(-0.0);
    source = num_real_borrow(zero);
    output = NULL;
    require(numr_capture_dyadic(&source, 2, &output) == 1 && output, "ordinary signed zero capture");
    num_destroy(&zero);
    require(numf_borrow(output, &view) && !view.count && view.negative, "negative zero sign preserved");
    numf_free(output);
    numf_free(sentinel);
    num_destroy(&zero);
    num_destroy(&third);
    num_destroy(&dyadic);
    num_destroy(&three);
    num_destroy(&denominator);
    require(num_get_default_prec_bits() == before && fegetround() == mode, "capture preserves ambient state");
}

static void check_coefficient_banks(void)
{
    const char *selection = getenv("NUMBER_DILOG_CASE");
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
        number_t value = num_float_publish(numf_clone(grown[index]));
        require(num_is_valid(value) && test_num_real_to_mpfr(value, actual) && mpfr_equal_p(actual, expected),
                "independent rational coefficient rounding");
        num_destroy(&value);
        mpfr_clears(expected, actual, (mpfr_ptr)0);
    }
    require(!numf_dilog_coefficients(31, 2) && errno == EINVAL, "invalid coefficient precision");
    require(!numf_dilog_coefficients(257, 0) && errno == EINVAL, "invalid coefficient count");
    require(!numf_dilog_coefficients(257, 22001) && errno == EINVAL, "excessive coefficient count");
    static const size_t precisions[] = {256, 1024, 512};
    static const long denominators[] = {2, 64, 4};
    for (unsigned index = 0; index < sizeof(precisions) / sizeof(*precisions); ++index) {
        number_t argument = num_create_from_frac(1, denominators[index]);
        numr_t source = num_real_borrow(argument);
        number_t value = num_float_publish(numf_dilog_germ(&source, precisions[index]));
        mpfr_t expected, actual;
        mpfr_inits2(precisions[index], expected, actual, (mpfr_ptr)0);
        mpfr_set_ui(expected, 1, MPFR_RNDN);
        mpfr_div_ui(expected, expected, denominators[index], MPFR_RNDN);
        mpfr_li2(expected, expected, MPFR_RNDN);
        require(num_is_valid(value) && test_num_real_to_mpfr(value, actual) && mpfr_equal_p(actual, expected),
                "dyadic row banks retain independent precision and degree");
        num_destroy(&value);
        num_destroy(&argument);
        mpfr_clears(expected, actual, (mpfr_ptr)0);
    }
    numf_clear(saved, 2);
}

/* Direct radius checks exercise the work contract, rather than only its final rounded consumers. */
static void check_short_bound(void)
{
    const char *selection = getenv("NUMBER_DILOG_CASE");
    if (selection && strtoul(selection, NULL, 10) != 900)
        return;
    selected = 900;
    static const long coordinates[] = {-32, -31, -17, -1, 0, 1, 17, 31, 32};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (size_t x = 0; x < sizeof(coordinates) / sizeof(*coordinates); ++x)
        for (size_t y = 0; y < sizeof(coordinates) / sizeof(*coordinates); ++y) {
            number_t exact[2] = {num_create_from_frac(coordinates[x], 256),
                                   num_create_from_frac(coordinates[y], 256)};
            mpc_t expected;
            mpc_init2(expected, 512);
            mpfr_t uncertainty, observed, distance, bound;
            mpfr_inits2(512, uncertainty, observed, distance, bound, (mpfr_ptr)0);
            require(test_dilog_complex_work_reference(exact[0], exact[1], 512, expected, uncertainty),
                    "independently bounded short defining-power reference");
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]), "select direct-bound host mode");
                numr_t source[2] = {num_real_borrow(exact[0]), num_real_borrow(exact[1])};
                numf_t *capture[2] = {numr_float_copy(source, 192), numr_float_copy(source + 1, 192)};
                numf_t *output[2] = {0};
                __int128 radius;
                require(capture[0] && capture[1] &&
                        numc_dilog_work_parts(capture[0], capture[1], 106, output, output + 1, &radius) == 1 &&
                        radius == -118, "short work supplies its complete tightened radius");
                numf_clear(capture, 2);
                mpfr_set_ui_2exp(bound, 1, -118, MPFR_RNDU);
                for (unsigned component = 0; component < 2; ++component) {
                    number_t owner = num_float_publish(output[component]);
                    require(num_is_valid(owner) && test_num_real_to_mpfr(owner, observed),
                            "short work survives original capture release");
                    mpfr_srcptr reference = component ? mpc_imagref(expected) : mpc_realref(expected);
                    mpfr_sub(distance, observed, reference, MPFR_RNDA);
                    mpfr_abs(distance, distance, MPFR_RNDU);
                    mpfr_add(distance, distance, uncertainty, MPFR_RNDU);
                    require(mpfr_less_p(distance, bound), "direct error and reference uncertainty fit2^-118");
                    num_destroy(&owner);
                }
                require(fegetround() == modes[mode], "direct-bound host mode preserved");
            }
            num_destroy(exact);
            num_destroy(exact + 1);
            mpfr_clears(uncertainty, observed, distance, bound, (mpfr_ptr)0);
            mpc_clear(expected);
        }
    require(!fesetround(saved), "restore direct-bound host mode");
}

int main(void)
{
    NUM_SCOPE(scope);
    const char *budget = getenv("NUMBER_DILOG_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    use_public = getenv("NUMBER_DILOG_PUBLIC") != NULL;
    require(scope && !num_set_default_prec_bits(precision), "scope and precision");
    static const double arguments[][2] = {
        {.125, .125}, {0, .5}, {.5, .5}, {1, 1}, {1, .125},
        {2, .125}, {-.5, .75}, {-1, 1}, {10, 1}, {-16, 16}, {.5, .875}, {.75, .25},
        {16.25, .5}, {-1000, 500}, {1000, 1}, {1, 1000}, {-1024, .5}, {0, 1}, {1e6, 2e6}
    };
    for (size_t index = 0; index < sizeof(arguments) / sizeof(*arguments); ++index)
        for (int sign = 1; sign >= -1; sign -= 2) {
            selected = 2 * index + (sign < 0);
            number_t real = coordinate(arguments[index][0]);
            number_t imaginary = coordinate(sign * arguments[index][1]);
            check(real, imaginary);
            num_destroy(&real);
            num_destroy(&imaginary);
        }
    selected = 100;
    number_t third = num_create_from_frac(1, 3), fifth = num_create_from_frac(1, 5);
    check(third, fifth);
    selected = 101;
    number_t negative = num_neg(fifth);
    check(third, negative);
    num_destroy(&third);
    num_destroy(&fifth);
    num_destroy(&negative);
    selected = 110;
    check(NUM_PI, NUM_LN2);
    selected = 111;
    check(NUM_LN2, NUM_PI);
    if (precision <= 256) {
        number_t denominator = number_shl_floor(NUM_ONE, 32);
        number_t epsilon = num_div(NUM_ONE, denominator);
        number_t below = num_sub(NUM_ONE, epsilon), above = num_add(NUM_ONE, epsilon);
        selected = 120;
        check(below, epsilon);
        selected = 121;
        check(above, epsilon);
        number_t minus = num_neg(epsilon);
        selected = 122;
        check(above, minus);
        num_destroy(&denominator);
        num_destroy(&epsilon);
        num_destroy(&below);
        num_destroy(&above);
        num_destroy(&minus);
    }
    const char *selection = getenv("NUMBER_DILOG_CASE");
    if (precision == 53 && (!selection || strtoul(selection, NULL, 10) == 130 ||
                            strtoul(selection, NULL, 10) == 131)) {
        selected = 130;
        number_t denominator = number_shl_floor(NUM_ONE, 256), epsilon = num_div(NUM_ONE, denominator);
        number_t sixteen = num_create_from_long(16), outside = num_add(sixteen, epsilon);
        number_t ordinate = num_create_from_frac(1, 2);
        check(outside, ordinate);
        selected = 131;
        precision = 320;
        require(!num_set_default_prec_bits(precision), "retain the original offset beyond the former boundary");
        check(outside, ordinate);
        precision = 53;
        require(!num_set_default_prec_bits(precision), "restore precision after the exact boundary fixture");
        num_destroy(&denominator);
        num_destroy(&epsilon);
        num_destroy(&sixteen);
        num_destroy(&outside);
        num_destroy(&ordinate);
    }
    if (precision <= 256 || selection) {
        static const unsigned exponents[] = {64, 256, 4096, 1000000};
        for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
            mpfr_t exact;
            mpfr_init2(exact, precision);
            mpfr_set_ui_2exp(exact, 1, exponents[index], MPFR_RNDN);
            number_t real = test_num_from_mpfr(exact);
            mpfr_div_2ui(exact, exact, 1, MPFR_RNDN);
            number_t imaginary = test_num_from_mpfr(exact);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 200 + 2 * index + sign;
                number_t ordinate = sign ? num_neg(imaginary) : num_clone(imaginary);
                check(real, ordinate);
                num_destroy(&ordinate);
            }
            number_t negative = num_neg(real);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 220 + 2 * index + sign;
                number_t ordinate = sign ? num_neg(imaginary) : num_clone(imaginary);
                check(negative, ordinate);
                num_destroy(&ordinate);
            }
            num_destroy(&negative);
            num_destroy(&real);
            num_destroy(&imaginary);
            mpfr_clear(exact);
        }
    }
    if (precision <= 256 || selection) {
        static const unsigned exponents[] = {512, 20000, 1000000};
        number_t half = num_create_from_frac(1, 2);
        for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
            mpfr_t exact;
            mpfr_init2(exact, precision);
            mpfr_set_si_2exp(exact, -1, exponents[index], MPFR_RNDN);
            number_t real = test_num_from_mpfr(exact);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 300 + 2 * index + sign;
                number_t imaginary = sign ? num_neg(half) : num_clone(half);
                check(real, imaginary);
                num_destroy(&imaginary);
            }
            mpfr_set_ui_2exp(exact, 1, -(long)exponents[index] - 1, MPFR_RNDN);
            number_t tiny = test_num_from_mpfr(exact);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 350 + 2 * index + sign;
                number_t imaginary = sign ? num_neg(tiny) : num_clone(tiny);
                check(real, imaginary);
                num_destroy(&imaginary);
            }
            num_destroy(&tiny);
            num_destroy(&real);
            mpfr_clear(exact);
        }
        number_t magnitude = number_shl_floor(NUM_ONE, 20000), real = num_neg(magnitude);
        number_t third = num_create_from_frac(1, 3);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 310 + sign;
            number_t original_ordinate = sign ? num_neg(half) : num_clone(half);
            check(real, original_ordinate);
            num_destroy(&original_ordinate);
            selected = 320 + sign;
            number_t imaginary = sign ? num_neg(third) : num_clone(third);
            check(real, imaginary);
            num_destroy(&imaginary);
            selected = 330 + sign;
            imaginary = sign ? num_neg(NUM_LN2) : num_clone(NUM_LN2);
            check(real, imaginary);
            num_destroy(&imaginary);
            selected = 340 + sign;
            imaginary = sign ? num_neg(half) : num_clone(half);
            check(magnitude, imaginary);
            num_destroy(&imaginary);
        }
        num_destroy(&magnitude);
        num_destroy(&real);
        num_destroy(&third);
        num_destroy(&half);
        magnitude = number_shl_floor(NUM_ONE, 512);
        real = num_neg(magnitude);
        number_t denominator = number_shl_floor(NUM_ONE, 20000);
        number_t tiny = num_div(NUM_ONE, denominator);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 400 + sign;
            number_t imaginary = sign ? num_neg(tiny) : num_clone(tiny);
            check(real, imaginary);
            num_destroy(&imaginary);
        }
        num_destroy(&tiny);
        num_destroy(&denominator);
        num_destroy(&real);
        num_destroy(&magnitude);
        denominator = number_shl_floor(NUM_ONE, 20000);
        tiny = num_div(NUM_ONE, denominator);
        number_t negative_one = num_neg(NUM_ONE);
        number_t negative_fraction = num_create_from_frac(-3, 2);
        number_t negative_named = num_neg(NUM_LN2);
        number_t small_denominator = number_shl_floor(NUM_ONE, 512);
        number_t small = num_div(negative_one, small_denominator);
        number_t smaller = num_div(negative_one, denominator);
        number_t larger_denominator = number_shl_floor(denominator, 20000);
        number_t smaller_ordinate = num_div(NUM_ONE, larger_denominator);
        number_t centres[] = {negative_one, negative_fraction, negative_named, small, smaller};
        for (unsigned index = 0; index < sizeof(centres) / sizeof(*centres); ++index) {
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 410 + 10 * index + sign;
                number_t ordinate = index == 4 ? smaller_ordinate : tiny;
                number_t imaginary = sign ? num_neg(ordinate) : num_clone(ordinate);
                check(centres[index], imaginary);
                num_destroy(&imaginary);
            }
        }
        size_t shift = (precision + 144) / 2 + 20;
        number_t boundary_denominator = number_shl_floor(NUM_ONE, shift);
        number_t boundary = num_div(NUM_ONE, boundary_denominator);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 460 + sign;
            number_t imaginary = sign ? num_neg(boundary) : num_clone(boundary);
            check(negative_fraction, imaginary);
            num_destroy(&imaginary);
        }
        number_t negative_integer = num_create_from_long(-128);
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 470 + sign;
            number_t imaginary = sign ? num_neg(tiny) : num_clone(tiny);
            check(negative_integer, imaginary);
            num_destroy(&imaginary);
        }
        num_destroy(&negative_integer);
        num_destroy(&boundary);
        num_destroy(&boundary_denominator);
        num_destroy(&larger_denominator);
        num_destroy(&smaller_ordinate);
        num_destroy(&small_denominator);
        num_destroy(&smaller);
        num_destroy(&small);
        num_destroy(&negative_named);
        num_destroy(&negative_fraction);
        num_destroy(&negative_one);
        num_destroy(&tiny);
        num_destroy(&denominator);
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
