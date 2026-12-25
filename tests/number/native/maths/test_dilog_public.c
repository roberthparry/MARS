/**
 * @file test_dilog_public.c
 * @brief Independent real, cut-bank and Cartesian checks for the public dilogarithm facade.
 *
 * Directed MPFR real projections and pi*log(x) bounds verify scalar and signed-zero axes.
 * Exact original offsets use independently specified binary differences before reference log1p.
 * Independent MPC Taylor continuation checks non-real output. Stateful precision and host-mode
 * fixtures exercise the experimental public API without changing production test data or releases.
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
#include "test_numeric_reference.h"
#define MARS_NUMBER_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"

static size_t precision, selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL public dilog p=%zu case=%zu: %s errno=%d\n", precision, selected, message, errno);
        abort();
    }
}

static bool capture(number_t source, mpfr_ptr lower, mpfr_ptr upper)
{
    if (num_is_immortal(source) && (source.storage[0] == NUM_PI.storage[0] ||
        source.storage[0] == NUM_PI_3.storage[0])) {
        mpfr_const_pi(lower, MPFR_RNDD);
        mpfr_const_pi(upper, MPFR_RNDU);
        if (source.storage[0] == NUM_PI_3.storage[0]) {
            mpfr_div_ui(lower, lower, 3, MPFR_RNDD);
            mpfr_div_ui(upper, upper, 3, MPFR_RNDU);
        }
        return true;
    }
    if (num_is_immortal(source) && source.storage[0] == NUM_LN2.storage[0]) {
        mpfr_const_log2(lower, MPFR_RNDD);
        mpfr_const_log2(upper, MPFR_RNDU);
        return true;
    }
    return test_num_real_enclose_mpfr(source, lower, upper);
}

static void rounded_endpoints(mpfr_ptr output, mpfr_srcptr lower, mpfr_srcptr upper)
{
    mpfr_t other;
    mpfr_init2(other, precision);
    mpfr_set(output, lower, MPFR_RNDN);
    mpfr_set(other, upper, MPFR_RNDN);
    require(mpfr_equal_p(output, other), "independent endpoints resolve final rounding");
    mpfr_clear(other);
}

static void axis_reference(number_t source, bool cut, int side, size_t offset,
                            size_t working, mpfr_ptr real, mpfr_ptr imaginary)
{
    mpfr_t x, y, a, b, lower, upper, other, pi;
    mpfr_inits2(working, x, y, a, b, lower, upper, other, pi, (mpfr_ptr)0);
    require(capture(source, x, y), "independent original source interval");
    mpfr_li2(a, x, MPFR_RNDD);
    mpfr_li2(b, y, MPFR_RNDD);
    mpfr_min(lower, a, b, MPFR_RNDD);
    mpfr_li2(a, x, MPFR_RNDU);
    mpfr_li2(b, y, MPFR_RNDU);
    mpfr_max(upper, a, b, MPFR_RNDU);
    if (mpfr_cmp_ui(x, 2) < 0 && mpfr_cmp_ui(y, 2) > 0) {
        mpfr_set_ui(other, 2, MPFR_RNDN);
        mpfr_li2(upper, other, MPFR_RNDU);
    }
    rounded_endpoints(real, lower, upper);
    if (!cut)
        mpfr_set_zero(imaginary, side < 0 ? -1 : 1);
    else {
        if (offset) {
            mpfr_set_ui_2exp(x, 1, -(mpfr_exp_t)offset, MPFR_RNDN);
            mpfr_log1p(lower, x, MPFR_RNDD);
            mpfr_log1p(upper, x, MPFR_RNDU);
        } else {
            mpfr_log(lower, x, MPFR_RNDD);
            mpfr_log(upper, y, MPFR_RNDU);
        }
        mpfr_const_pi(pi, MPFR_RNDD);
        mpfr_mul(lower, lower, pi, MPFR_RNDD);
        mpfr_const_pi(pi, MPFR_RNDU);
        mpfr_mul(upper, upper, pi, MPFR_RNDU);
        if (side <= 0) {
            mpfr_neg(lower, lower, MPFR_RNDU);
            mpfr_neg(upper, upper, MPFR_RNDD);
            mpfr_swap(lower, upper);
        }
        rounded_endpoints(imaginary, lower, upper);
    }
    mpfr_clears(x, y, a, b, lower, upper, other, pi, (mpfr_ptr)0);
}

static void check_axis(number_t source, bool cut, int side, size_t offset)
{
    const char *selection = getenv("NUMBER_DILOG_CASE");
    if (selection && selected != strtoul(selection, NULL, 10))
        return;
    mpfr_t expected[2], confirmed[2], actual, zero;
    mpfr_inits2(precision, expected[0], expected[1], confirmed[0], confirmed[1], actual, zero, (mpfr_ptr)0);
    axis_reference(source, cut, side, offset, precision + 192, expected[0], expected[1]);
    axis_reference(source, cut, side, offset, precision + 288, confirmed[0], confirmed[1]);
    require(mpfr_equal_p(expected[0], confirmed[0]) && mpfr_equal_p(expected[1], confirmed[1]),
            "two independent widened references agree");
    mpfr_set_zero(zero, side < 0 ? -1 : 1);
    number_t ordinate = side ? test_num_from_mpfr(zero) : (number_t){0};
    number_t argument = side ? num_create_from_parts(source, ordinate) : num_clone(source);
    number_t snapshot = num_clone(argument);
    require(num_is_valid(argument) && num_is_valid(snapshot), "original scalar/axis fixture");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number_t result = num_dilog(argument);
        require(num_is_valid(result), "public principal result");
        number_t components[2] = {num_real_part(result), num_imag_part(result)};
        for (unsigned component = 0; component < (side || cut ? 2u : 1u); ++component) {
            require(num_get_effective_prec_bits(components[component]) == precision, "component target precision");
            require(test_num_real_to_mpfr(components[component], actual), "export public coordinate");
            if (!mpfr_equal_p(actual, expected[component]) || (mpfr_zero_p(actual) &&
                mpfr_signbit(actual) != mpfr_signbit(expected[component]))) {
                mpfr_fprintf(stderr, "component=%u actual=%Ra expected=%Ra\n", component, actual, expected[component]);
                require(false, "independent nearest-even coordinate and zero sign");
            }
            ++assertions;
        }
        require(num_eq(argument, snapshot), "source unchanged");
        require(num_get_default_prec_bits() == precision && fegetround() == modes[mode], "defaults and host mode");
        num_destroy(components);
        num_destroy(components + 1);
        num_destroy(&result);
    }
    require(!fesetround(saved_mode), "restore host mode");
    num_destroy(&ordinate);
    num_destroy(&argument);
    num_destroy(&snapshot);
    mpfr_clears(expected[0], expected[1], confirmed[0], confirmed[1], actual, zero, (mpfr_ptr)0);
}

int main(void)
{
    NUM_SCOPE(scope);
    const char *budget = getenv("NUMBER_DILOG_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(scope && !num_set_default_prec_bits(precision), "scope and precision");
    static const double values[] = {.5, -0.0, 0, -1, 1, 1.5, 2, -2, -10, 10,
                                    .999, 1.001, .99999, 1.00001, .501, .75, 1.25, 1e-30, -1e-30};
    mpfr_t stored;
    mpfr_init2(stored, precision);
    for (size_t index = 0; index < sizeof(values) / sizeof(*values); ++index) {
        mpfr_set_d(stored, values[index], MPFR_RNDN);
        number_t source = test_num_from_mpfr(stored);
        bool cut = mpfr_cmp_ui(stored, 1) > 0;
        for (unsigned bank = 0; bank < 3; ++bank) {
            selected = 3 * index + bank;
            check_axis(source, cut, bank == 0 ? 0 : bank == 1 ? 1 : -1, 0);
        }
        num_destroy(&source);
    }
    selected = 100;
    check_axis(NUM_PI, true, 0, 0);
    selected = 101;
    check_axis(NUM_PI_3, true, 0, 0);
    selected = 102;
    check_axis(NUM_LN2, false, 0, 0);
    selected = 103;
    check_axis(NUM_PI_3, true, 1, 0);
    selected = 104;
    check_axis(NUM_PI_3, true, -1, 0);
    if (precision <= 256) {
        static const size_t distances[] = {32, 1024, 1000000};
        for (size_t index = 0; index < sizeof(distances) / sizeof(*distances); ++index) {
            selected = 200 + index;
            number_t denominator = number_shl_floor(NUM_ONE, distances[index]);
            number_t epsilon = num_div(NUM_ONE, denominator);
            number_t source = num_add(NUM_ONE, epsilon);
            check_axis(source, true, 0, distances[index]);
            num_destroy(&denominator);
            num_destroy(&epsilon);
            num_destroy(&source);
        }
    }
    mpfr_clear(stored);
    printf("PASS %zu public dilogarithm assertions p=%zu\n", assertions, precision);
    return 0;
}
