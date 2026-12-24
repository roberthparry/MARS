/**
 * @file test_lambert_branches.c
 * @brief Independent phase-interval checks for public selected complex Lambert branches.
 *
 * Original Cartesian inputs and both signs of integer phase labels are checked against two
 * independently restarted directed-MPFR scalar references. All host rounding modes exercise the
 * native local-disk and quadrant-window certificate. The public selector shares the qualified native solver; no memory
 * tool or production implementation is introduced here.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>

#include "number2-t.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_LAMBERT_BRANCH_REFERENCE_ACCESS
#include "lambert_branch_reference.h"
#define MARS_NUMBER2_LAMBERT_REFERENCE_ACCESS
#include "lambert_w_reference.h"

static size_t precision, selected, assertions;
static int branch;
static unsigned mode;
static bool frontend;
static unsigned alias_route;
static bool scalar_targets;

static number2_t evaluate(number2_t label, number2_t source, int index)
{
    static number2_t (*const principal[])(number2_t) = {NULL, num2_lambert_W0, num2_productlog};
    if (!alias_route || (index != 0 && index != -1))
        return num2_lambert_Wn(label, source);
    return index ? num2_lambert_Wm1(source) : principal[alias_route](source);
}

static bool reference(mpc_ptr output, mpc_srcptr source, size_t working)
{
    bool real_root = ((selected == 12 || selected == 21) && !branch) ||
                     (selected == 17 && (branch == 0 || branch == -1)) ||
                     (selected == 18 && (branch == 0 || branch == 1));
    if (!real_root)
        return lambert_branch_reference(output, source, branch, working);
    bool lower = branch != 0;
    if (!lambert_w_reference(mpc_realref(output), mpc_realref(source), lower, working, 0))
        return false;
    bool negative = !scalar_targets && (!!mpfr_signbit(mpc_imagref(source)) != lower);
    mpfr_set_zero(mpc_imagref(output), negative ? -1 : 1);
    return true;
}

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL selected Lambert p=%zu case=%zu branch=%d mode=%u: %s errno=%d\n",
                precision, selected, branch, mode, message, errno);
        abort();
    }
}

static void check(double real, double imaginary)
{
    mpc_t source, expected, confirmed, actual;
    mpc_init2(source, precision);
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    mpfr_set_d(mpc_realref(source), real, MPFR_RNDN);
    mpfr_set_d(mpc_imagref(source), imaginary, MPFR_RNDN);
    require(reference(expected, source, 2 * precision + 512) &&
            reference(confirmed, source, 2 * precision + 1024),
            "two independently restarted directed scalar references");
    require(mpc_cmp(expected, confirmed) == 0, "reference component roundings agree");
    number2_t r = test_num2_from_mpfr(mpc_realref(source)), i = test_num2_from_mpfr(mpc_imagref(source));
    number2_t cartesian = scalar_targets ? num2_clone(r) : num2_create_from_parts(r, i);
    mpfr_t label_value;
    mpfr_init2(label_value, 128);
    mpfr_set_si(label_value, branch, MPFR_RNDN);
    number2_t label = test_num2_from_mpfr(label_value);
    mpfr_clear(label_value);
    number2_t snapshots[2] = {num2_clone(r), num2_clone(i)};
    numr_t coordinates[2] = {num2_real_borrow(r), num2_real_borrow(i)};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host rounding mode");
        number2_t result = frontend ? evaluate(label, cartesian, branch) :
            num2_complex_publish(numc_lambert_branch(coordinates, coordinates + 1, branch, precision));
        require(num2_is_valid(result) && num2_get_prec_bits(result) == precision, "native owner and output precision");
        number2_t parts[2] = {num2_real_part(result), num2_imag_part(result)};
        require(test_num2_real_to_mpfr(parts[0], mpc_realref(actual)) &&
                test_num2_real_to_mpfr(parts[1], mpc_imagref(actual)), "native component export");
        if (mpc_cmp(actual, expected))
            mpfr_fprintf(stderr, "observed=(%Ra,%Ra) expected=(%Ra,%Ra)\n", mpc_realref(actual),
                         mpc_imagref(actual), mpc_realref(expected), mpc_imagref(expected));
        require(mpc_cmp(actual, expected) == 0, "independent branch and component rounding");
        require((!mpfr_zero_p(mpc_realref(expected)) ||
                    !!mpfr_signbit(mpc_realref(actual)) == !!mpfr_signbit(mpc_realref(expected))) &&
                (!mpfr_zero_p(mpc_imagref(expected)) ||
                    !!mpfr_signbit(mpc_imagref(actual)) == !!mpfr_signbit(mpc_imagref(expected))),
                "exact axial zero signs");
        require(num2_eq(r, snapshots[0]) && num2_eq(i, snapshots[1]) &&
                fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                "immutable original coordinates, host mode and defaults");
        num2_destroy(parts);
        num2_destroy(parts + 1);
        num2_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    num2_destroy(&r);
    num2_destroy(&i);
    num2_destroy(&cartesian);
    num2_destroy(&label);
    num2_destroy(snapshots);
    num2_destroy(snapshots + 1);
    mpc_clear(source);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
}

static void check_source_bounds(void)
{
    mpfr_t coordinate;
    mpfr_init2(coordinate, precision + 512);
    mpfr_set_ui(coordinate, 16, MPFR_RNDN);
    mpfr_nextabove(coordinate);
    mpq_t exact;
    mpq_init(exact);
    for (unsigned negative = 0; negative < 2; ++negative) {
        if (negative)
            mpfr_neg(coordinate, coordinate, MPFR_RNDN);
        mpfr_get_q(exact, coordinate);
        for (unsigned rational = 0; rational < 2; ++rational) {
            number2_t outside = rational ? test_num2_from_q(exact) : test_num2_from_mpfr(coordinate);
            number2_t snapshot = num2_clone(outside);
            for (unsigned imaginary_axis = 0; imaginary_axis < 2; ++imaginary_axis) {
                number2_t source = imaginary_axis ? num2_create_from_parts(NUM2_ONE, outside) :
                                                   num2_create_from_parts(outside, NUM2_ONE);
                const int indices[] = {0, -1, 1};
                for (unsigned label_index = 0; label_index < sizeof(indices) / sizeof(*indices); ++label_index) {
                    number2_t label = num2_create_from_long(indices[label_index]);
                    errno = 0;
                    number2_t result = evaluate(label, source, indices[label_index]);
                    require(!num2_is_valid(result) && errno == EDOM && num2_eq(outside, snapshot),
                            "original float and exact fraction outside either coordinate bound");
                    num2_destroy(&result);
                    num2_destroy(&label);
                }
                num2_destroy(&source);
            }
            num2_destroy(&snapshot);
            num2_destroy(&outside);
        }
    }
    mpq_clear(exact);
    mpfr_clear(coordinate);
}

static void check_frontend_contract(void)
{
    if (!frontend)
        return;
    selected = 9000;
    branch = 0;
    mpfr_t large;
    mpfr_init2(large, 128);
    mpfr_set_ui_2exp(large, 1, 31, MPFR_RNDN);
    number2_t missing = {0};
    number2_t invalid_labels[] = {num2_create_from_frac(1, 2), num2_create_from_parts(NUM2_ONE, NUM2_ONE),
                                  test_num2_from_mpfr(large), num2_clone(NUM2_PI), missing};
    mpfr_clear(large);
    for (size_t index = 0; index < sizeof(invalid_labels) / sizeof(*invalid_labels); ++index) {
        errno = 0;
        number2_t value = num2_lambert_Wn(invalid_labels[index], NUM2_ONE);
        require(!num2_is_valid(value) && errno == (index == 4 ? EINVAL : EDOM), "invalid branch label contract");
        num2_destroy(&value);
        num2_destroy(invalid_labels + index);
    }
    errno = 0;
    number2_t value = num2_lambert_Wn(NUM2_ZERO, (number2_t){0});
    require(!num2_is_valid(value) && errno == EINVAL, "invalid target contract");
    num2_destroy(&value);
    errno = 0;
    value = num2_lambert_Wn(NUM2_NEG_ONE, NUM2_ZERO);
    require(!num2_is_valid(value) && errno == EDOM, "non-principal zero target is outside the finite domain");
    num2_destroy(&value);
    number2_t positive_zero = num2_create_from_double(0.0), negative_zero = num2_create_from_double(-0.0);
    number2_t named_real[] = {NUM2_E, NUM2_NEG_INV_E, NUM2_NEG_INV_E};
    const int named_labels[] = {0, 0, -1};
    for (size_t index = 0; index < sizeof(named_real) / sizeof(*named_real); ++index) {
        number2_t source = num2_create_from_parts(named_real[index], positive_zero);
        number2_t real_label = num2_create_from_long(named_labels[index]);
        number2_t label = num2_create_from_parts(real_label, positive_zero);
        value = num2_lambert_Wn(label, source);
        number2_t real_part = num2_real_part(value), imaginary_part = num2_imag_part(value);
        numr_t imaginary_view = num2_real_borrow(imaginary_part);
        require(num2_is_valid(value) && num2_eq(real_part, index ? NUM2_NEG_ONE : NUM2_ONE) &&
                num2_is_zero(imaginary_part) && numr_signbit(&imaginary_view) == (index == 2) &&
                num2_get_prec_bits(value) == precision, "named real-axis identities and real-valued complex labels");
        num2_destroy(&real_part);
        num2_destroy(&imaginary_part);
        num2_destroy(&value);
        num2_destroy(&label);
        num2_destroy(&real_label);
        num2_destroy(&source);
    }
    const int labels[] = {0, -1, 0, 1};
    number2_t expected_imaginary[] = {NUM2_PI_2, NUM2_NEG_PI_2, NUM2_NEG_PI_2, NUM2_PI_2};
    for (size_t index = 0; index < sizeof(labels) / sizeof(*labels); ++index) {
        number2_t zero = index < 2 ? positive_zero : negative_zero;
        number2_t source = num2_create_from_parts(NUM2_NEG_PI_2, zero), label = num2_create_from_long(labels[index]);
        value = num2_lambert_Wn(label, source);
        number2_t parts[2] = {num2_real_part(value), num2_imag_part(value)};
        number2_t expected_value = num2_const_prec(expected_imaginary[index], precision);
        const char *identity = num2_constant_name(parts[1]);
        require(num2_is_valid(value) && num2_is_zero(parts[0]) && num2_eq(parts[1], expected_value) &&
                num2_get_prec_bits(value) == precision && identity &&
                !strcmp(identity, num2_constant_name(expected_imaginary[index])),
                "named axial pi/2 identity and enclosing precision");
        num2_destroy(&expected_value);
        num2_destroy(parts);
        num2_destroy(parts + 1);
        num2_destroy(&value);
        num2_destroy(&source);
        num2_destroy(&label);
    }
    number2_t real = num2_create_from_frac(-1, 8), source = num2_create_from_parts(real, positive_zero);
    value = num2_lambert_Wn(NUM2_NEG_ONE, source);
    number2_t parts[2] = {num2_real_part(value), num2_imag_part(value)};
    mpfr_t input, expected, actual, zero;
    mpfr_init2(input, 2 * precision + 512);
    mpfr_inits2(precision, expected, actual, zero, (mpfr_ptr)0);
    mpfr_set_si_2exp(input, -1, -3, MPFR_RNDN);
    require(lambert_w_reference(expected, input, true, 2 * precision + 512, 0) &&
            test_num2_real_to_mpfr(parts[0], actual) && mpfr_equal_p(expected, actual) &&
            test_num2_real_to_mpfr(parts[1], zero) && mpfr_zero_p(zero) && mpfr_signbit(zero) &&
            num2_get_prec_bits(value) == precision, "exact real component and higher-precision complex zero");
    num2_destroy(parts);
    num2_destroy(parts + 1);
    num2_destroy(&value);
    num2_destroy(&source);
    num2_destroy(&real);
    mpfr_clears(input, expected, actual, zero, (mpfr_ptr)0);
    num2_destroy(&positive_zero);
    num2_destroy(&negative_zero);
    check_source_bounds();
    require(num2_get_default_prec_bits() == precision, "contract checks preserve caller precision");
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *budget = getenv("NUMBER2_LAMBERT_BRANCH_PRECISION");
    const char *choice = getenv("NUMBER2_LAMBERT_BRANCH_CASE");
    const char *phase = getenv("NUMBER2_LAMBERT_BRANCH_LABEL");
    const char *alias = getenv("NUMBER2_LAMBERT_BRANCH_ALIAS");
    alias_route = alias ? strtoul(alias, NULL, 10) : 0;
    scalar_targets = getenv("NUMBER2_LAMBERT_BRANCH_SCALAR") != NULL;
    frontend = getenv("NUMBER2_LAMBERT_BRANCH_FRONTEND") != NULL;
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(scope && alias_route < 3 && !num2_set_default_prec_bits(precision), "scope, route and precision");
    static const double coordinates[][2] = {
        {.125, .125}, {-.125, .125}, {.125, -.125}, {-.125, -.125},
        {1, 1}, {-1, 1}, {1, -1}, {-1, -1}, {4, 2}, {-4, 2}, {16, .03125}, {-.375, .03125},
        {1, 0}, {-1, 0}, {0, 1}, {0, -1}, {-1, -0.0}, {-.125, 0}, {-.125, -0.0},
        {.0625, .0625}, {0, .0625}, {.0625, 0}
    };
    static const int labels[] = {0, -1, 1, -2, 2, -5, 5, INT_MIN, INT_MAX};
    for (selected = 0; selected < sizeof(coordinates) / sizeof(*coordinates); ++selected) {
        if (choice && selected != strtoul(choice, NULL, 10))
            continue;
        if (scalar_targets && (coordinates[selected][1] != 0 || selected == 16 || selected == 18))
            continue;
        if (!choice && precision > 256 && selected != 0 && selected != 5 && selected != 11 &&
            selected != 13 && selected != 14)
            continue;
        for (size_t index = 0; index < sizeof(labels) / sizeof(*labels); ++index) {
            branch = labels[index];
            if (phase && branch != strtol(phase, NULL, 10))
                continue;
            if (!frontend && (((selected == 12 || selected == 21) && !branch) ||
                (selected == 17 && (branch == 0 || branch == -1)) ||
                (selected == 18 && (branch == 0 || branch == 1))))
                continue;
            if (!phase && index >= 7 && (selected != 0 || precision > 256))
                continue;
            check(coordinates[selected][0], coordinates[selected][1]);
        }
    }
    check_frontend_contract();
    printf("PASS %zu selected complex Lambert assertions p=%zu\n", assertions, precision);
    return 0;
}
