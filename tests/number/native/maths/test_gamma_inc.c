/**
 * @file test_gamma_inc.c
 * @brief Independent public incomplete-Gamma precision, continuation and owning-lifetime checks.
 *
 * Original rational and stored sources are compared with independently widened MPFR/MPC defining
 * series. Native continued fractions never contribute to the expected values. Pole identities,
 * exact finite-polynomial roots, signed cut sides and infinitesimal factorial tails supplement the
 * ordinary precision matrix. State, source lifetime and four host modes remain explicit assertions.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#include "gamma_inc_reference.h"

static size_t assertions, precision, selected, selection = SIZE_MAX;
static unsigned active_kind, kind_selection = UINT32_MAX;

static number2_t (*const functions[])(number2_t, number2_t) = {
    num2_gammainc_lower, num2_gammainc_upper, num2_gammainc_P, num2_gammainc_Q
};

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL incomplete Gamma p=%zu case=%zu kind=%u assertion=%zu errno=%d: %s\n",
                precision, selected, active_kind, assertions, errno, message);
        abort();
    }
}

static bool export(number2_t source, mpc_ptr result)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = test_num2_real_to_mpfr(real, mpc_realref(result)) &&
              test_num2_real_to_mpfr(imaginary, mpc_imagref(result));
    num2_destroy(&real);
    num2_destroy(&imaginary);
    return ok;
}

static void check(number2_t shape, number2_t coordinate, bool lower_pole)
{
    if (selection != SIZE_MAX && selection != selected)
        return;
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    size_t saved_default = num2_get_default_prec_bits();
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    for (active_kind = 0; active_kind < 4; ++active_kind) {
        if (kind_selection != UINT32_MAX && kind_selection != active_kind)
            continue;
        if (lower_pole && !active_kind) {
            errno = 0;
            number2_t invalid = functions[active_kind](shape, coordinate);
            require(!num2_is_valid(invalid) && errno == EDOM, "original lower pole rejected");
            num2_destroy(&invalid);
            continue;
        }
        require(test_gamma_inc_reference(shape, coordinate, active_kind, 160, expected) &&
                test_gamma_inc_reference(shape, coordinate, active_kind, 256, confirmed) &&
                !mpc_cmp(expected, confirmed), "independently widened defining reference agreement");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host mode");
            num2_scope_t *scope = num2_scope_enter();
            require(scope != NULL, "source temporary scope");
            number2_t a = num2_clone(shape), z = num2_clone(coordinate);
            number2_t result = functions[active_kind](a, z);
            require(num2_is_valid(result), "finite public result");
            result = num2_scope_detach(result);
            num2_scope_leave(&scope);
            require(num2_is_valid(result) && num2_get_effective_prec_bits(result) == precision,
                    "result outlives both sources at selected precision");
            require(export(result, actual), "Cartesian source-independent export");
            if (mpc_cmp(actual, expected)) {
                mpfr_fprintf(stderr, "actual=%Ra,%Ra expected=%Ra,%Ra\n", mpc_realref(actual), mpc_imagref(actual),
                             mpc_realref(expected), mpc_imagref(expected));
            }
            require(!mpc_cmp(actual, expected), "independent nearest-even components");
            num2_destroy(&result);
            require(fegetround() == modes[mode] && num2_get_default_prec_bits() == saved_default,
                    "defaults and host mode unchanged");
        }
    }
    require(!fesetround(saved), "restore host mode");
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
}

static void real_cases(void)
{
    static const long cases[][4] = {
        {1, 1, 1, 8}, {1, 2, 1, 8}, {3, 2, 1, 8}, {5, 2, 2, 1},
        {2, 1, 3, 1}, {5, 1, 1, 8}, {17, 43, 5, 7}, {103, 43, 17, 8},
        {-1, 2, 1, 8}, {-5, 2, 2, 1}, {0, 1, 1, 8}, {-3, 1, 1, 8},
        {-20, 1, 8, 1}, {1, 3, 128, 1}, {17, 43, 1000, 1}, {64, 1, 4, 1},
        {128, 1, 128, 1}, {2, 1, -1, 1}, {5, 1, -1, 1}, {31, 2, 1024, 1}
    };
    for (unsigned index = 0; index < sizeof(cases) / sizeof(*cases); ++index) {
        selected = index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        number2_t a = num2_create_from_frac(cases[index][0], cases[index][1]);
        number2_t x = num2_create_from_frac(cases[index][2], cases[index][3]);
        check(a, x, index >= 10 && index <= 12);
        num2_destroy(&a);
        num2_destroy(&x);
    }
}

static void tiny_cases(void)
{
    for (unsigned index = 0; index < 3; ++index) {
        selected = 20 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        number2_t denominator = num2_shl(NUM2_ONE, 80);
        number2_t x = index == 2 ? num2_create_from_long(4096) : num2_div(NUM2_ONE, denominator);
        number2_t a = index ? num2_create_from_long(5) : num2_create_from_frac(17, 43);
        check(a, x, false);
        num2_destroy(&a);
        num2_destroy(&x);
        num2_destroy(&denominator);
    }
}

static number2_t exact_component(mpfr_srcptr source)
{
    number2_t stored = test_num2_from_mpfr(source), numerator = {0}, denominator = {0}, result = {0};
    if (num2_is_valid(stored) && num2_get_fraction_parts(stored, &numerator, &denominator))
        result = num2_div(numerator, denominator);
    num2_destroy(&stored);
    num2_destroy(&numerator);
    num2_destroy(&denominator);
    return result;
}

/* Independent Newton fixture preparation places Re(gamma(5,z)) very near zero while its imaginary
 * component is2^-400. Both neighbouring900-bit rational coordinates still request the ambient budget.
 * This exposes double rounding of24-minus-an-invisible-real-tail at one-bit precision. */
static void midpoint_cases(void)
{
    if (selection != SIZE_MAX && selection != 30 && selection != 31)
        return;
    const size_t working = 1600;
    mpc_t z, value, derivative, exponential;
    mpc_init2(z, working); mpc_init2(value, working);
    mpc_init2(derivative, working); mpc_init2(exponential, working);
    mpfr_t correction, rounded;
    mpfr_init2(correction, working); mpfr_init2(rounded, 900);
    mpfr_sqrt_ui(correction, 5, MPFR_RNDN);
    mpfr_mul_2ui(correction, correction, 1, MPFR_RNDN);
    mpfr_ui_sub(correction, 5, correction, MPFR_RNDN);
    mpfr_sqrt(correction, correction, MPFR_RNDN);
    mpfr_mul_2si(mpc_realref(z), correction, -80, MPFR_RNDN);
    mpfr_set_ui_2exp(mpc_imagref(z), 1, -80, MPFR_RNDN);
    number2_t a = num2_create_from_long(5), imaginary = exact_component(mpc_imagref(z));
    for (unsigned iteration = 0; iteration < 6; ++iteration) {
        number2_t real = exact_component(mpc_realref(z));
        number2_t coordinate = num2_create_from_parts(real, imaginary);
        require(test_gamma_inc_reference(a, coordinate, 0, 160, value), "independent midpoint source refinement");
        num2_destroy(&real);
        num2_destroy(&coordinate);
        mpc_pow_ui(derivative, z, 4, MPC_RNDNN);
        mpc_neg(exponential, z, MPC_RNDNN); mpc_exp(exponential, exponential, MPC_RNDNN);
        mpc_mul(derivative, derivative, exponential, MPC_RNDNN);
        mpfr_div(correction, mpc_realref(value), mpc_realref(derivative), MPFR_RNDN);
        mpfr_sub(mpc_realref(z), mpc_realref(z), correction, MPFR_RNDN);
    }
    for (unsigned side = 0; side < 2; ++side) {
        selected = 30 + side;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        mpfr_set(rounded, mpc_realref(z), side ? MPFR_RNDU : MPFR_RNDD);
        number2_t real = exact_component(rounded), coordinate = num2_create_from_parts(real, imaginary);
        check(a, coordinate, false);
        num2_destroy(&real);
        num2_destroy(&coordinate);
    }
    num2_destroy(&a);
    num2_destroy(&imaginary);
    mpfr_clear(correction); mpfr_clear(rounded);
    mpc_clear(z); mpc_clear(value); mpc_clear(derivative); mpc_clear(exponential);
}

static void stored_cases(void)
{
    static const long cases[][4] = {
        {1, 2, 1, 8}, {3, 2, 1, 8}, {17, 43, 5, 7}, {1, 3, 128, 1},
        {5, 2, 2, 1}, {103, 43, 17, 8}, {1, 16, 1, 32}, {16, 1, 1, 8},
        {1, 2, 128, 1}, {1, 3, 1, 1}, {3, 4, 3, 4}, {1, 8, 3, 2}, {17, 43, 1000, 1}
    };
    mpfr_t a, x;
    mpfr_inits2(precision, a, x, (mpfr_ptr)0);
    for (unsigned index = 0; index < sizeof(cases) / sizeof(*cases); ++index) {
        selected = 200 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        mpfr_set_si(a, cases[index][0], MPFR_RNDN); mpfr_div_ui(a, a, cases[index][1], MPFR_RNDN);
        mpfr_set_si(x, cases[index][2], MPFR_RNDN); mpfr_div_ui(x, x, cases[index][3], MPFR_RNDN);
        number2_t shape = test_num2_from_mpfr(a), coordinate = test_num2_from_mpfr(x);
        check(shape, coordinate, false);
        num2_destroy(&shape);
        num2_destroy(&coordinate);
    }
    mpfr_clears(a, x, (mpfr_ptr)0);
}

/* Integer transitions include admitted boundaries, neighbouring exclusions and the wider fallback. */
static void integer_transition_cases(void)
{
    static const long cases[][2] = {
        {65, 48}, {65, 49}, {65, 97}, {65, 98}, {127, 128}, {128, 128},
        {255, 192}, {256, 384}, {257, 256}
    };
    mpfr_t shape, coordinate;
    mpfr_inits2(precision, shape, coordinate, (mpfr_ptr)0);
    for (unsigned storage = 0; storage < 2; ++storage) {
        for (unsigned index = 0; index < sizeof(cases) / sizeof(*cases); ++index) {
            selected = (storage ? 900 : 800) + index;
            if (selection != SIZE_MAX && selection != selected)
                continue;
            mpfr_set_si(shape, cases[index][0], MPFR_RNDN);
            mpfr_set_si(coordinate, cases[index][1], MPFR_RNDN);
            number2_t a = storage ? test_num2_from_mpfr(shape) : num2_create_from_long(cases[index][0]);
            number2_t x = storage ? test_num2_from_mpfr(coordinate) : num2_create_from_long(cases[index][1]);
            check(a, x, false);
            num2_destroy(&a);
            num2_destroy(&x);
        }
    }
    mpfr_clears(shape, coordinate, (mpfr_ptr)0);
}

/* Stored adjacent values expose full-width significands on each side of the coarse transition gates. */
static void integer_transition_boundaries(void)
{
    mpfr_t shape, coordinate;
    mpfr_inits2(precision, shape, coordinate, (mpfr_ptr)0);
    for (unsigned index = 0; index < 12; ++index) {
        selected = 1000 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        mpfr_set_ui(shape, index < 6 ? 65 : 256, MPFR_RNDN);
        mpfr_set(coordinate, shape, MPFR_RNDN);
        unsigned boundary = (index % 6) / 2;
        if (boundary != 1) {
            mpfr_mul_ui(coordinate, coordinate, 3, MPFR_RNDN);
            mpfr_div_2ui(coordinate, coordinate, boundary ? 1 : 2, MPFR_RNDN);
        }
        if (index & 1)
            mpfr_nextabove(coordinate);
        else
            mpfr_nextbelow(coordinate);
        number2_t a = test_num2_from_mpfr(shape), x = test_num2_from_mpfr(coordinate);
        check(a, x, false);
        num2_destroy(&a);
        num2_destroy(&x);
    }
    mpfr_clears(shape, coordinate, (mpfr_ptr)0);
}

static void complex_cases(void)
{
    static const long cases[][8] = {
        {1, 2, 0, 1, -1, 1, 0, 1}, {-1, 2, 0, 1, -1, 1, 0, 1},
        {1, 3, 0, 1, -1, 1, 0, 1}, {1, 1, 1, 8, 1, 2, 1, 2},
        {1, 2, 1, 4, 1, 8, 1, 8}, {-1, 2, 1, 4, 1, 2, 1, 4},
        {17, 43, 103, 43, 5, 7, 11, 13}, {3, 1, 0, 1, -1, 1, 1, 1},
        {3, 1, 0, 1, -1, 1, -1, 1}, {2, 1, 0, 1, 1, 1, 1, 1},
        {0, 1, 0, 1, 1, 1, 1, 1}, {-3, 1, 0, 1, -1, 1, 1, 1},
        {-1, 2, 0, 1, 3, 1, 4, 1}, {1, 3, 0, 1, 128, 1, 4, 1}
    };
    for (unsigned index = 0; index < sizeof(cases) / sizeof(*cases); ++index) {
        selected = 100 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        number2_t parts[4];
        for (unsigned part = 0; part < 4; ++part)
            parts[part] = num2_create_from_frac(cases[index][2 * part], cases[index][2 * part + 1]);
        number2_t a = num2_create_from_parts(parts[0], parts[1]);
        number2_t z = num2_create_from_parts(parts[2], parts[3]);
        check(a, z, index == 10 || index == 11);
        num2_destroy(&a);
        num2_destroy(&z);
        for (unsigned part = 0; part < 4; ++part)
            num2_destroy(parts + part);
    }
}

static void policies(void)
{
    size_t saved_precision = precision;
    for (unsigned index = 0; index < 9; ++index) {
        selected = 300 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        if (!index) {
            for (active_kind = 0; active_kind < 4; ++active_kind) {
                errno = 0;
                number2_t invalid = functions[active_kind]((number2_t){0}, NUM2_ONE);
                require(!num2_is_valid(invalid) && errno == EINVAL, "missing original shape rejected");
                num2_destroy(&invalid);
                errno = 0;
                invalid = functions[active_kind](NUM2_ONE, (number2_t){0});
                require(!num2_is_valid(invalid) && errno == EINVAL, "missing original coordinate rejected");
                num2_destroy(&invalid);
                errno = 0;
                invalid = functions[active_kind](NUM2_ZERO, NUM2_ZERO);
                require(!num2_is_valid(invalid) && errno == EDOM, "joint pole and zero rejected");
                num2_destroy(&invalid);
            }
            continue;
        }
        number2_t a = {0}, x = {0};
        if (index <= 3) {
            a = index == 1 ? num2_clone(NUM2_HALF) : index == 2 ? num2_neg(NUM2_HALF) :
                num2_create_from_parts(NUM2_HALF, NUM2_ONE);
            x = num2_clone(NUM2_ZERO);
        } else if (index == 4 || index == 5) {
            a = num2_create_from_frac(index == 4 ? 1 : -1, 2);
            mpfr_t zero;
            mpfr_init2(zero, precision);
            mpfr_set_zero(zero, -1);
            number2_t imaginary = test_num2_from_mpfr(zero);
            x = num2_create_from_parts(NUM2_NEG_ONE, imaginary);
            num2_destroy(&imaginary);
            mpfr_clear(zero);
        } else if (index == 6) {
            a = num2_clone(NUM2_PI);
            x = num2_clone(NUM2_LN2);
        } else if (index == 7) {
            a = num2_create_from_frac(17, 43);
            x = num2_clone(NUM2_E);
        } else {
            mpfr_t first, second;
            mpfr_init2(first, saved_precision + 7); mpfr_init2(second, saved_precision + 13);
            mpfr_set_d(first, .5, MPFR_RNDN); mpfr_set_ui(second, 1, MPFR_RNDN);
            a = test_num2_from_mpfr(first);
            x = test_num2_from_mpfr(second);
            require(num2_get_prec_bits(a) == saved_precision + 7 &&
                    num2_get_prec_bits(x) == saved_precision + 13, "mixed stored source budgets");
            mpfr_clear(first); mpfr_clear(second);
            precision = saved_precision + 13;
        }
        check(a, x, false);
        precision = saved_precision;
        num2_destroy(&a);
        num2_destroy(&x);
    }
}

/* A bounded deterministic source grid exercises the accepted short lane and its wider fallbacks. */
static void source_grid(void)
{
    mpfr_t a, x;
    mpfr_inits2(precision, a, x, (mpfr_ptr)0);
    for (unsigned index = 0; index < 48; ++index) {
        selected = 400 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        mpfr_set_ui(a, 1 + index % 17, MPFR_RNDN);
        mpfr_div_2ui(a, a, 1 + index % 5, MPFR_RNDN);
        mpfr_set_ui(x, 1 + (index * 17) % 31, MPFR_RNDN);
        mpfr_mul_2si(x, x, (long)(index % 9) - 5, MPFR_RNDN);
        number2_t shape = test_num2_from_mpfr(a), coordinate = test_num2_from_mpfr(x);
        check(shape, coordinate, false);
        num2_destroy(&shape);
        num2_destroy(&coordinate);
    }
    mpfr_clears(a, x, (mpfr_ptr)0);
}

static void source_boundaries(void)
{
    mpfr_t a, x;
    mpfr_inits2(precision, a, x, (mpfr_ptr)0);
    for (unsigned index = 0; index < 12; ++index) {
        selected = 500 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        mpfr_set_d(a, .5, MPFR_RNDN);
        mpfr_set_d(x, .125, MPFR_RNDN);
        mpfr_ptr changed = index < 4 ? a : x;
        if (index < 2) {
            mpfr_set_ui(a, 1, MPFR_RNDN);
            mpfr_set_ui(x, 128, MPFR_RNDN);
        } else if (index < 4)
            mpfr_set_ui(a, 16, MPFR_RNDN);
        else if (index < 6)
            mpfr_set_ui(x, 1, MPFR_RNDN);
        else if (index < 8)
            mpfr_set_ui_2exp(x, 1, -4, MPFR_RNDN);
        else {
            mpfr_set_d(a, index < 10 ? 1.5 : .0625, MPFR_RNDN);
            mpfr_set_ui(x, 4, MPFR_RNDN);
        }
        if (index & 1)
            mpfr_nextabove(changed);
        else
            mpfr_nextbelow(changed);
        number2_t shape = test_num2_from_mpfr(a), coordinate = test_num2_from_mpfr(x);
        check(shape, coordinate, false);
        num2_destroy(&shape);
        num2_destroy(&coordinate);
    }
    mpfr_clears(a, x, (mpfr_ptr)0);
}

/* The independent defining-series reference is transformed back to the unrounded Pochhammer
 * sum. Both wider constructions must lie inside the candidate's claimed absolute component radius. */
static void short_radius(number2_t a, number2_t z, const number2_t components[4])
{
    active_kind = 0;
    numr_t sources[4];
    for (unsigned part = 0; part < 4; ++part)
        sources[part] = num2_real_borrow(components[part]);
    numf_t *work[2] = {0};
    __int128 error = 12345;
    int status = numc_gamma_inc_series_short(sources, work, &error);
    if (precision > 53) {
        require(!status && !work[0] && !work[1] && error == 12345, "short series declines wider original storage");
        return;
    }
    require(status > 0 && work[0] && work[1] && error < 0 && error > -1000, "finite short-series enclosure");
    mpc_t actual, reference, shape, coordinate, exponential, inverse;
    mpc_init2(actual, 320); mpc_init2(reference, 320); mpc_init2(shape, 320);
    mpc_init2(coordinate, 320); mpc_init2(exponential, 320); mpc_init2(inverse, 320);
    for (unsigned part = 0; part < 2; ++part) {
        number2_t point = num2_float_publish(work[part]);
        work[part] = NULL;
        require(test_num2_real_to_mpfr(point, part ? mpc_imagref(actual) : mpc_realref(actual)),
                "exact unrounded short component export");
        num2_destroy(&point);
    }
    require(export(a, shape) && export(z, coordinate), "independent original series source capture");
    mpc_neg(inverse, shape, MPC_RNDNN); mpc_pow(inverse, coordinate, inverse, MPC_RNDNN);
    mpc_exp(exponential, coordinate, MPC_RNDNN);
    mpfr_t difference, radius;
    mpfr_inits2(320, difference, radius, (mpfr_ptr)0);
    mpfr_set_ui_2exp(radius, 1, (mpfr_exp_t)error, MPFR_RNDN);
    for (unsigned widening = 0; widening < 2; ++widening) {
        require(test_gamma_inc_reference(a, z, 0, widening ? 256 : 160, reference),
                "independent defining-series work reference");
        mpc_mul(reference, reference, exponential, MPC_RNDNN);
        mpc_mul(reference, reference, inverse, MPC_RNDNN);
        for (unsigned part = 0; part < 2; ++part) {
            mpfr_sub(difference, part ? mpc_imagref(actual) : mpc_realref(actual),
                     part ? mpc_imagref(reference) : mpc_realref(reference), MPFR_RNDA);
            mpfr_abs(difference, difference, MPFR_RNDU);
            require(mpfr_cmp(difference, radius) < 0, "unrounded component lies within its claimed radius");
        }
    }
    mpfr_clears(difference, radius, (mpfr_ptr)0);
    mpc_clear(actual); mpc_clear(reference); mpc_clear(shape); mpc_clear(coordinate);
    mpc_clear(exponential); mpc_clear(inverse);
}

static void cartesian_grid(void)
{
    static const long choices[][8] = {
        {1, 8, 1, 8, 1, 8, 1, 8}, {1, 2, 1, 4, 1, 8, -1, 8},
        {5, 4, -3, 2, 1, 2, 1, 2}, {8, 1, 4, 1, 2, 1, -2, 1},
        {17, 43, 71, 53, 23, 41, -11, 17}, {31, 8, -7, 4, 9, 8, 5, 4},
        {1, 8, 63, 8, 31, 8, 31, 8}, {63, 8, -1, 8, 1, 8, -1, 8}
    };
    mpfr_t stored;
    mpfr_init2(stored, precision);
    for (unsigned entry = 0; entry < 2 * (sizeof(choices) / sizeof(*choices)); ++entry) {
        unsigned index = entry % (sizeof(choices) / sizeof(*choices));
        bool floating = entry >= sizeof(choices) / sizeof(*choices);
        selected = (floating ? 700 : 600) + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        number2_t parts[4];
        for (unsigned part = 0; part < 4; ++part) {
            if (floating) {
                mpfr_set_si(stored, choices[index][2 * part], MPFR_RNDN);
                mpfr_div_ui(stored, stored, choices[index][2 * part + 1], MPFR_RNDN);
                parts[part] = test_num2_from_mpfr(stored);
            } else
                parts[part] = num2_create_from_frac(choices[index][2 * part], choices[index][2 * part + 1]);
        }
        number2_t a = num2_create_from_parts(parts[0], parts[1]);
        number2_t z = num2_create_from_parts(parts[2], parts[3]);
        check(a, z, false);
        if (floating && precision >= 53)
            short_radius(a, z, parts);
        num2_destroy(&a);
        num2_destroy(&z);
        for (unsigned part = 0; part < 4; ++part)
            num2_destroy(parts + part);
    }
    mpfr_clear(stored);
}

int main(void)
{
    const char *bits = getenv("NUMBER2_GAMMA_INC_PRECISION"), *filter = getenv("NUMBER2_GAMMA_INC_CASE");
    const char *kind = getenv("NUMBER2_GAMMA_INC_KIND");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    if (filter)
        selection = strtoul(filter, NULL, 10);
    if (kind)
        kind_selection = (unsigned)strtoul(kind, NULL, 10);
    require(!num2_set_default_prec_bits(precision), "set precision");
    real_cases();
    tiny_cases();
    complex_cases();
    midpoint_cases();
    stored_cases();
    integer_transition_cases();
    integer_transition_boundaries();
    policies();
    source_grid();
    source_boundaries();
    cartesian_grid();
    mpfr_free_cache();
    printf("PASS %zu incomplete Gamma assertions p=%zu\n", assertions, precision);
    return 0;
}
