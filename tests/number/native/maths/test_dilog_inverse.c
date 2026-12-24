/**
 * @file test_dilog_inverse.c
 * @brief Independent MPFR bracket and rounding-cell checks for private real inverse Li2 work.
 *
 * MPFR Newton iterations propose a root independently of the native algorithm. Directed Li2
 * values at both exact rounding-cell midpoints prove that the original target selects the
 * proposed nearest-even output. Two wider budgets, original exact fractions, tiny halfway
 * sources and all host rounding modes check numerical and ownership behaviour. These are
 * ordinary stateful numerical tests; production data and release candidates are unchanged.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"

static size_t precision, selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL inverse Li2 p=%zu case=%zu: %s errno=%d\n", precision, selected, message, errno);
        abort();
    }
}

static void check(number2_t source)
{
    const char *selection = getenv("NUMBER2_DILOGINV_CASE");
    if (selection && selected != strtoul(selection, NULL, 10))
        return;
    printf("BEGIN private inverse Li2 p=%zu case=%zu\n", precision, selected);
    fflush(stdout);
    require(num2_is_valid(source), "live original target");
    number2_t snapshot = num2_clone(source);
    bool frontend = getenv("NUMBER2_DILOGINV_PUBLIC") != NULL;
    size_t target = frontend ? num2_get_effective_prec_bits(source) : precision;
    mpfr_t expected, confirmed, observed;
    mpfr_inits2(target, expected, confirmed, observed, (mpfr_ptr)0);
    require(test_dilog_inverse_reference(source, 192, expected) && test_dilog_inverse_reference(source, 288, confirmed),
            "independent rounding-cell endpoint proofs");
    require(mpfr_equal_p(expected, confirmed), "two widened references agree");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (unsigned index = 0; index < sizeof(modes) / sizeof(*modes); ++index) {
        require(!fesetround(modes[index]), "set host mode");
        numr_t original = num2_real_borrow(source);
        number2_t result = frontend ? num2_diloginv(source) :
            num2_float_publish(numf_dilog_inverse(&original, target));
        require(num2_is_valid(result), "native selected root");
        require(num2_get_effective_prec_bits(result) == target, "requested result precision");
        require(test_num2_real_to_mpfr(result, observed), "export native rounded root");
        if (!mpfr_equal_p(expected, observed))
            mpfr_fprintf(stderr, "actual=%Ra expected=%Ra\n", observed, expected);
        require(mpfr_equal_p(expected, observed), "independent nearest-even root");
        require(!mpfr_zero_p(observed) || !!mpfr_signbit(expected) == !!mpfr_signbit(observed),
                "signed-zero identity");
        require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                fegetround() == modes[index], "source, default and host mode preserved");
        num2_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    num2_destroy(&snapshot);
    mpfr_clears(expected, confirmed, observed, (mpfr_ptr)0);
}

static void check_public_axes(void)
{
    if (!getenv("NUMBER2_DILOGINV_PUBLIC"))
        return;
    mpfr_t expected, actual;
    mpfr_inits2(precision, expected, actual, (mpfr_ptr)0);
    require(test_dilog_inverse_reference(NUM2_HALF, 192, expected), "independent axis root");
    for (unsigned side = 0; side < 2; ++side) {
        number2_t zero = num2_create_from_double(side ? -0.0 : 0.0);
        number2_t source = num2_create_from_parts(NUM2_HALF, zero);
        number2_t root = num2_diloginv(source);
        require(num2_is_valid(root), "public real-axis root");
        number2_t real = num2_real_part(root), imaginary = num2_imag_part(root);
        require(test_num2_real_to_mpfr(real, actual) && mpfr_equal_p(actual, expected),
                "public Cartesian root coordinate");
        require(test_num2_real_to_mpfr(imaginary, actual) && mpfr_zero_p(actual) &&
                !!mpfr_signbit(actual) == !!side, "Cartesian imaginary zero sign");
        num2_destroy(&zero);
        num2_destroy(&source);
        num2_destroy(&root);
        num2_destroy(&real);
        num2_destroy(&imaginary);
    }
    number2_t nonreal = num2_create_from_parts(NUM2_HALF, NUM2_ONE);
    errno = 0;
    number2_t unsupported = num2_diloginv(nonreal);
    require(!num2_is_valid(unsupported) && errno == EDOM, "non-real continuation fails explicitly");
    errno = 0;
    require(!num2_is_valid(num2_diloginv((number2_t){0})) && errno == EINVAL, "invalid public source rejected");
    num2_destroy(&nonreal);
    num2_destroy(&unsupported);
    mpfr_clears(expected, actual, (mpfr_ptr)0);
}

/* Preserve original exact targets and exercise tiny dyadic tie decisions before exposing an API. */
int main(void)
{
    const char *budget = getenv("NUMBER2_DILOGINV_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(!num2_set_default_prec_bits(precision), "set test precision");
    static const char *const values[] = {
        "0", "-100", "-10", "-2", "-1", "-1/2", "-1/3", "1/3", "1/2", "1", "3/2", "41/25", "16449/10000"
    };
    for (selected = 0; selected < sizeof(values) / sizeof(*values); ++selected) {
        number2_t source = num2_create_from_string(values[selected]);
        check(source);
        num2_destroy(&source);
    }
    number2_t denominator = num2_shl(NUM2_ONE, 20000);
    for (unsigned index = 0; index < 4; ++index) {
        selected = 100 + index;
        number2_t numerator = num2_create_from_long(index & 1 ? -3 : 3);
        number2_t source = num2_div(numerator, denominator);
        if (index > 1) {
            number2_t ordinary = num2_const_prec(source, precision + 64);
            num2_destroy(&source);
            source = ordinary;
        }
        check(source);
        num2_destroy(&source);
        num2_destroy(&numerator);
    }
    number2_t triple = num2_create_from_long(3);
    number2_t non_dyadic = num2_mul(denominator, triple);
    for (unsigned index = 0; index < 2; ++index) {
        selected = 110 + index;
        number2_t numerator = num2_create_from_long(index ? -1 : 1);
        number2_t source = num2_div(numerator, non_dyadic);
        check(source);
        num2_destroy(&source);
        num2_destroy(&numerator);
    }
    num2_destroy(&triple);
    num2_destroy(&non_dyadic);
    num2_destroy(&denominator);
    selected = 120;
    number2_t negative_zero = num2_create_from_double(-0.0);
    check(negative_zero);
    num2_destroy(&negative_zero);
    for (unsigned index = 0; index < 2; ++index) {
        selected = 200 + index;
        size_t offset = index ? 1024 : 256;
        size_t working = precision + 512 > offset + 512 ? precision + 512 : offset + 512;
        mpfr_t endpoint, distance;
        mpfr_inits2(working, endpoint, distance, (mpfr_ptr)0);
        mpfr_const_pi(endpoint, MPFR_RNDN);
        mpfr_sqr(endpoint, endpoint, MPFR_RNDN);
        mpfr_div_ui(endpoint, endpoint, 6, MPFR_RNDN);
        mpfr_set_ui_2exp(distance, 1, -(mpfr_exp_t)offset, MPFR_RNDN);
        mpfr_sub(endpoint, endpoint, distance, MPFR_RNDN);
        number2_t source = test_num2_from_mpfr(endpoint);
        check(source);
        num2_destroy(&source);
        mpfr_clears(endpoint, distance, (mpfr_ptr)0);
    }
    selected = 300;
    check(NUM2_LN2);
    selected = 301;
    check(NUM2_PI_3);
    numr_t invalid = {0}, outside = num2_real_borrow(NUM2_PI);
    errno = 0;
    require(!numf_dilog_inverse(&invalid, precision) && errno == EINVAL, "invalid original rejected");
    errno = 0;
    require(!numf_dilog_inverse(&outside, precision) && errno == EDOM, "out-of-domain target rejected");
    errno = 0;
    numr_t one = num2_real_borrow(NUM2_ONE);
    require(!numf_dilog_inverse(&one, 0) && errno == EINVAL, "invalid precision rejected");
    check_public_axes();
    printf("PASS %zu %s inverse Li2 assertions p=%zu\n", assertions,
            getenv("NUMBER2_DILOGINV_PUBLIC") ? "public" : "private", precision);
    return 0;
}
