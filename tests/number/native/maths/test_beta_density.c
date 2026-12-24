/**
 * @file test_beta_density.c
 * @brief Independent public beta-density endpoint, Cartesian continuation and ownership checks.
 *
 * Stateful fixtures compare exact fractions, complete stored dyadics and independently generated
 * named sources with two widened MPFR compositions. Tiny endpoint distances and near-zero central
 * log densities exercise distinct cancellation mechanisms. Four host modes, released temporary
 * source owners, mirrored shape/coordinate pairs, support-domain failures and original defaults are checked.
 * Separate MPC compositions verify principal complex-coordinate continuations and exact polynomial zeros.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#include "beta_density_reference.h"

static size_t precision, selected, assertions, selection = SIZE_MAX;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL beta density p=%zu case=%zu: %s errno=%d\n", precision, selected, message, errno);
        abort();
    }
}

static void check(const number2_t sources[3])
{
    if (selection != SIZE_MAX && selected != selection)
        return;
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        bool first = test_beta_density_reference(sources, logarithmic, 160, expected);
        bool second = test_beta_density_reference(sources, logarithmic, 256, confirmed);
        if (!first || !second || !mpfr_equal_p(expected, confirmed))
            mpfr_fprintf(stderr, "logarithmic=%u references=%u,%u expected=%Ra confirmed=%Ra\n",
                         logarithmic, first, second, expected, confirmed);
        require(first && second && mpfr_equal_p(expected, confirmed), "independently widened reference agreement");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host mode");
            number2_t owners[3] = {num2_clone(sources[0]), num2_clone(sources[1]), num2_clone(sources[2])};
            require(num2_is_valid(owners[0]) && num2_is_valid(owners[1]) && num2_is_valid(owners[2]),
                    "live original sources");
            number2_t result = logarithmic ? num2_logbeta_pdf(owners[0], owners[1], owners[2]) :
                                             num2_beta_pdf(owners[0], owners[1], owners[2]);
            for (unsigned index = 0; index < 3; ++index)
                num2_destroy(owners + index);
            require(num2_is_valid(result), "independent result survives original source release");
            require(num2_get_effective_prec_bits(result) == precision && test_num2_to_mpfr(result, actual),
                    "requested final precision and stored result export");
            if (!mpfr_equal_p(actual, expected)) {
                mpfr_fprintf(stderr, "logarithmic=%u actual=%Ra expected=%Ra\n", logarithmic, actual, expected);
                require(false, "independent nearest-even value");
            }
            ++assertions;
            require(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                    "host mode and default precision unchanged");
            num2_destroy(&result);
        }
        require(!fesetround(saved_mode), "restore host mode");
    }
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
}

static void fractions(void)
{
    static const long inputs[][6] = {
        {1, 2, 1, 8, 3, 8}, {1, 8, 1, 2, 1, 2}, {17, 43, 17, 43, 103, 43},
        {3, 4, 5, 4, 11, 4}, {1, 3, 2, 1, 3, 1}, {1, 8, 1, 1, 1, 1},
        {1, 3, 1, 1, 3, 2}, {2, 3, 3, 2, 1, 1}, {1, 2, 65, 4, 41, 8}
    };
    for (size_t index = 0; index < sizeof(inputs) / sizeof(*inputs); ++index) {
        selected = index;
        number2_t sources[3];
        for (unsigned part = 0; part < 3; ++part)
            sources[part] = num2_create_from_frac(inputs[index][2 * part], inputs[index][2 * part + 1]);
        check(sources);
        for (unsigned part = 0; part < 3; ++part)
            num2_destroy(sources + part);
    }
}

static void stored_and_named(void)
{
    mpfr_t value;
    mpfr_init2(value, precision);
    for (unsigned dense = 0; dense < 3; ++dense) {
        selected = 20 + dense;
        number2_t sources[3] = {0};
        for (unsigned part = 0; part < 3; ++part) {
            mpfr_set_ui(value, part ? 17 + 43 * part : 17, MPFR_RNDN);
            mpfr_div_ui(value, value, dense ? 43 : 8, MPFR_RNDN);
            if (!part && !dense)
                mpfr_set_d(value, .125, MPFR_RNDN);
            sources[part] = test_num2_from_mpfr(value);
        }
        check(sources);
        for (unsigned part = 0; part < 3; ++part)
            num2_destroy(sources + part);
    }
    selected = 30;
    const number2_t named[] = {NUM2_LN2, NUM2_PI, NUM2_E};
    check(named);
    selected = 31;
    number2_t mixed[] = {num2_const_prec(NUM2_LN2, precision), num2_create_from_frac(5, 4), NUM2_PI};
    check(mixed);
    num2_destroy(mixed);
    num2_destroy(mixed + 1);
    selected = 32;
    number2_t uniform[] = {num2_create_from_double(.125), num2_create_from_double(1), num2_create_from_double(1)};
    check(uniform);
    for (unsigned part = 0; part < 3; ++part)
        num2_destroy(uniform + part);
    for (unsigned mirror = 0; mirror < 2; ++mirror) {
        selected = 33 + mirror;
        number2_t linear[] = {num2_create_from_double(.5), num2_create_from_double(mirror ? 2 : 1),
                              num2_create_from_double(mirror ? 1 : 2)};
        check(linear);
        for (unsigned part = 0; part < 3; ++part)
            num2_destroy(linear + part);
    }
    mpfr_clear(value);
}

static void domain_cases(void)
{
    static const double points[][3] = {
        {0, 1, 1}, {1, 1, 1}, {2, .5, .5}, {-.125, 2, 3}, {.5, 0, 1}, {.5, 1, -1}
    };
    for (unsigned index = 0; index < sizeof(points) / sizeof(*points); ++index) {
        selected = 70 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        number2_t owners[3];
        numr_t source[3];
        for (unsigned part = 0; part < 3; ++part) {
            owners[part] = num2_create_from_double(points[index][part]);
            source[part] = num2_real_borrow(owners[part]);
        }
        for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
            errno = 0;
            numf_t *result = numf_beta_density(source, logarithmic, precision);
            require(!result && errno == EDOM, "proved out-of-domain original input");
            numf_free(result);
        }
        for (unsigned part = 0; part < 3; ++part)
            num2_destroy(owners + part);
    }
}

static void cancellation(void)
{
    static const unsigned exponents[] = {80, 512, 20000};
    mpq_t distance, opposite;
    mpq_inits(distance, opposite, NULL);
    for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
        mpq_set_ui(distance, 3, 1);
        mpq_div_2exp(distance, distance, exponents[index]);
        mpq_set_ui(opposite, 1, 1);
        mpq_sub(opposite, opposite, distance);
        for (unsigned mirror = 0; mirror < 2; ++mirror) {
            selected = 50 + 2 * index + mirror;
            number2_t sources[] = {test_num2_from_q(mirror ? opposite : distance),
                                  num2_create_from_frac(mirror ? 11 : 5, 4),
                                  num2_create_from_frac(mirror ? 5 : 11, 4)};
            check(sources);
            for (unsigned part = 0; part < 3; ++part)
                num2_destroy(sources + part);
        }
    }
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 60 + sign;
        mpq_set_ui(distance, 3, 1);
        mpq_div_2exp(distance, distance, 512);
        mpq_set_ui(opposite, 1, 2);
        if (sign)
            mpq_sub(opposite, opposite, distance);
        else
            mpq_add(opposite, opposite, distance);
        number2_t sources[] = {test_num2_from_q(opposite), NUM2_ONE, NUM2_TWO};
        check(sources);
        num2_destroy(sources);
    }
    mpq_clears(distance, opposite, NULL);
}

static void short_intervals(void)
{
    if (precision != 53)
        return;
    size_t index = 0;
    for (int exponent = -400; exponent < 0; exponent += 31) {
        for (unsigned mantissa = 65; mantissa < 128; mantissa += 19) {
            selected = 100 + index++;
            number2_t sources[] = {num2_create_from_double(ldexp(mantissa / 128.0, exponent + 1)),
                                  num2_create_from_double(.5), num2_create_from_double(.5)};
            check(sources);
            for (unsigned part = 0; part < 3; ++part)
                num2_destroy(sources + part);
        }
    }
    for (int exponent = 2; exponent <= 53; exponent += 3) {
        selected = 200 + (unsigned)exponent;
        number2_t sources[] = {num2_create_from_double(1 - ldexp(1, -exponent)),
                              num2_create_from_double(.5), num2_create_from_double(.5)};
        check(sources);
        for (unsigned part = 0; part < 3; ++part)
            num2_destroy(sources + part);
    }
}

static void public_policies(void)
{
    selected = 300;
    if (selection != SIZE_MAX && selection != selected)
        return;
    static const long coordinates[] = {-1, 0, 1, 2};
    for (unsigned index = 0; index < sizeof(coordinates) / sizeof(*coordinates); ++index) {
        number2_t source = num2_create_from_long(coordinates[index]);
        for (unsigned cartesian = 0; cartesian < 2; ++cartesian) {
            number2_t x = cartesian ? num2_create_from_parts(source, NUM2_ZERO) : num2_clone(source);
            number2_t result = num2_beta_pdf(x, NUM2_ONE, NUM2_ONE);
            number2_t component = num2_real_part(result);
            numr_t zero = num2_real_borrow(component);
            require(num2_is_valid(result) && num2_is_zero(result) && !numr_signbit(&zero),
                    "real density open support gives positive zero");
            num2_destroy(&component);
            require((num2_get_effective_prec_bits(result) == precision) &&
                    (!cartesian || num2_backend_of(&result)->kind == NUMBER2_COMPLEX),
                    "support precision and Cartesian container");
            num2_destroy(&result);
            errno = 0;
            result = num2_logbeta_pdf(x, NUM2_ONE, NUM2_ONE);
            require(!num2_is_valid(result) && errno == EDOM, "log density rejects real support endpoints");
            num2_destroy(&result);
            num2_destroy(&x);
        }
        num2_destroy(&source);
    }
    for (unsigned invalid = 0; invalid < 3; ++invalid) {
        number2_t sources[] = {NUM2_HALF, NUM2_ONE, NUM2_ONE};
        sources[invalid] = (number2_t){0};
        for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
            errno = 0;
            number2_t result = logarithmic ? num2_logbeta_pdf(sources[0], sources[1], sources[2]) :
                                              num2_beta_pdf(sources[0], sources[1], sources[2]);
            require(!num2_is_valid(result) && errno == EINVAL, "invalid original argument rejected");
            num2_destroy(&result);
        }
    }
    for (unsigned shape = 1; shape < 3; ++shape) {
        number2_t sources[] = {NUM2_HALF, NUM2_ONE, NUM2_ONE};
        sources[shape] = NUM2_ZERO;
        errno = 0;
        number2_t result = num2_beta_pdf(sources[0], sources[1], sources[2]);
        require(!num2_is_valid(result) && errno == EDOM, "invalid shape precedes support dispatch");
        num2_destroy(&result);
        sources[shape] = NUM2_I;
        errno = 0;
        result = num2_logbeta_pdf(sources[0], sources[1], sources[2]);
        mpc_t expected, confirmed, actual;
        mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
        require(test_beta_density_complex_reference(sources, true, 160, expected) &&
                test_beta_density_complex_reference(sources, true, 256, confirmed) && !mpc_cmp(expected, confirmed),
                "independently widened non-real shape continuation");
        number2_t real = num2_real_part(result), imaginary = num2_imag_part(result);
        require(num2_is_valid(result) && test_num2_snapshot_to_mpfr(real, mpc_realref(actual)) &&
                test_num2_snapshot_to_mpfr(imaginary, mpc_imagref(actual)) && !mpc_cmp(expected, actual),
                "non-real shape now uses the principal analytic continuation");
        num2_destroy(&real); num2_destroy(&imaginary);
        mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
        num2_destroy(&result);
    }
    number2_t result = {0};
    num2_scope_t *scope = num2_scope_enter();
    require(scope != NULL, "temporary source scope");
    number2_t x = num2_create_from_double(.5), a = num2_create_from_double(1), b = num2_create_from_double(1);
    require(!num2_set_prec_bits(&a, precision + 17) && !num2_set_prec_bits(&b, precision + 9),
            "independent source precisions");
    result = num2_beta_pdf(x, a, b);
    require(num2_is_valid(result) && num2_get_effective_prec_bits(result) == precision + 17,
            "greatest original effective precision");
    result = num2_scope_detach(result);
    num2_scope_leave(&scope);
    require(num2_is_valid(result) && num2_eq(result, NUM2_ONE), "detached result outlives all scoped sources");
    num2_destroy(&result);
    scope = num2_scope_enter();
    require(scope != NULL, "scoped Cartesian polynomial sources");
    number2_t point = num2_create_from_parts(NUM2_ZERO, NUM2_ONE), order = num2_create_from_long(3);
    result = num2_beta_pdf(point, order, NUM2_ONE);
    require(num2_is_valid(result), "scoped exact-polynomial result");
    result = num2_scope_detach(result);
    num2_scope_leave(&scope);
    number2_t expected = num2_create_from_double(-3);
    require(num2_is_valid(result) && num2_eq(result, expected),
            "detached polynomial outlives intermediate and original owners");
    num2_destroy(&expected);
    num2_destroy(&result);
    require(num2_get_default_prec_bits() == precision, "policy checks preserve default precision");
}

/* Repeated exact Cartesian multiplication is independent of the candidate's binary powers. */
static bool complex_polynomial_reference(const number2_t sources[3], mpc_ptr output)
{
    number2_t components[] = {num2_real_part(sources[0]), num2_imag_part(sources[0])};
    mpq_t x, y, a, b, real, imaginary, next_real, next_imaginary, temporary, factor_real, factor_imaginary;
    mpq_inits(x, y, a, b, real, imaginary, next_real, next_imaginary, temporary,
               factor_real, factor_imaginary, NULL);
    bool valid = test_num2_to_q(components[0], x) && test_num2_to_q(components[1], y) &&
                 test_num2_to_q(sources[1], a) && test_num2_to_q(sources[2], b) &&
                 mpz_cmp_ui(mpq_denref(a), 1) == 0 && mpz_cmp_ui(mpq_denref(b), 1) == 0 &&
                 mpq_cmp_ui(a, 1, 1) >= 0 && mpq_cmp_ui(a, 64, 1) <= 0 &&
                 mpq_cmp_ui(b, 1, 1) >= 0 && mpq_cmp_ui(b, 64, 1) <= 0;
    if (valid) {
        unsigned long first = mpz_get_ui(mpq_numref(a)), second = mpz_get_ui(mpq_numref(b));
        mpq_set_ui(real, 1, 1);
        for (unsigned part = 0; part < 2; ++part) {
            mpq_set(factor_real, x);
            mpq_set(factor_imaginary, y);
            if (part) {
                mpq_set_ui(temporary, 1, 1);
                mpq_sub(factor_real, temporary, x);
                mpq_neg(factor_imaginary, y);
            }
            for (unsigned long power = 1; power < (part ? second : first); ++power) {
                mpq_mul(next_real, real, factor_real);
                mpq_mul(temporary, imaginary, factor_imaginary);
                mpq_sub(next_real, next_real, temporary);
                mpq_mul(next_imaginary, real, factor_imaginary);
                mpq_mul(temporary, imaginary, factor_real);
                mpq_add(next_imaginary, next_imaginary, temporary);
                mpq_set(real, next_real);
                mpq_set(imaginary, next_imaginary);
            }
        }
        mpz_bin_uiui(mpq_numref(temporary), first + second - 2, first - 1);
        mpz_mul_ui(mpq_numref(temporary), mpq_numref(temporary), first + second - 1);
        mpz_set_ui(mpq_denref(temporary), 1);
        mpq_mul(real, real, temporary);
        mpq_mul(imaginary, imaginary, temporary);
        mpfr_set_q(mpc_realref(output), real, MPFR_RNDN);
        mpfr_set_q(mpc_imagref(output), imaginary, MPFR_RNDN);
    }
    mpq_clears(x, y, a, b, real, imaginary, next_real, next_imaginary, temporary,
                factor_real, factor_imaginary, NULL);
    num2_destroy(components);
    num2_destroy(components + 1);
    return valid;
}

static void complex_reference(const number2_t sources[3], bool logarithmic, size_t guard, mpc_ptr result)
{
    if (!logarithmic && complex_polynomial_reference(sources, result))
        return;
    size_t working = precision + guard;
    mpfr_t real, imaginary, a, b, sum, normalisation, temporary;
    mpfr_inits2(working, real, imaginary, a, b, sum, normalisation, temporary, (mpfr_ptr)0);
    number2_t real_source = num2_real_part(sources[0]), imaginary_source = num2_imag_part(sources[0]);
    require(test_num2_real_to_mpfr(real_source, real) && test_num2_real_to_mpfr(imaginary_source, imaginary) &&
            test_num2_real_to_mpfr(sources[1], a) && test_num2_real_to_mpfr(sources[2], b),
            "independent original Cartesian reference capture");
    num2_destroy(&real_source);
    num2_destroy(&imaginary_source);
    mpc_t z, complement, first, second;
    mpc_init2(z, working);
    mpc_init2(complement, working);
    mpc_init2(first, working);
    mpc_init2(second, working);
    mpc_set_fr_fr(z, real, imaginary, MPC_RNDNN);
    mpc_ui_sub(complement, 1, z, MPC_RNDNN);
    mpc_log(first, z, MPC_RNDNN);
    mpc_log(second, complement, MPC_RNDNN);
    mpfr_add(sum, a, b, MPFR_RNDN);
    mpfr_lngamma(normalisation, a, MPFR_RNDN);
    mpfr_lngamma(temporary, b, MPFR_RNDN);
    mpfr_add(normalisation, normalisation, temporary, MPFR_RNDN);
    mpfr_lngamma(temporary, sum, MPFR_RNDN);
    mpfr_sub(normalisation, normalisation, temporary, MPFR_RNDN);
    mpfr_sub_ui(a, a, 1, MPFR_RNDN);
    mpfr_sub_ui(b, b, 1, MPFR_RNDN);
    mpc_mul_fr(first, first, a, MPC_RNDNN);
    mpc_mul_fr(second, second, b, MPC_RNDNN);
    mpc_add(first, first, second, MPC_RNDNN);
    mpc_sub_fr(first, first, normalisation, MPC_RNDNN);
    if (!logarithmic)
        mpc_exp(first, first, MPC_RNDNN);
    mpc_set(result, first, MPC_RNDNN);
    mpc_clear(z);
    mpc_clear(complement);
    mpc_clear(first);
    mpc_clear(second);
    mpfr_clears(real, imaginary, a, b, sum, normalisation, temporary, (mpfr_ptr)0);
}

static void complex_cases(void)
{
    static const long cases[][8] = {
        {1, 8, 1, 8, 1, 2, 1, 2}, {3, 4, 1, 2, 5, 4, 11, 4},
        {-1, 4, 1, 2, 1, 8, 3, 8}, {2, 1, 1, 3, 3, 2, 5, 4},
        {1, 2, 1, 8, 2, 1, 2, 1}, {0, 1, 1, 1, 3, 1, 1, 1},
        {1, 8, 1, 8, 1, 1, 1, 1}
    };
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned index = 0; index < sizeof(cases) / sizeof(*cases); ++index) {
        selected = 400 + index;
        if (selection != SIZE_MAX && selection != selected)
            continue;
        for (unsigned conjugate = 0; conjugate < 2; ++conjugate) {
            number2_t real = num2_create_from_frac(cases[index][0], cases[index][1]);
            number2_t imaginary = num2_create_from_frac(conjugate ? -cases[index][2] : cases[index][2], cases[index][3]);
            number2_t sources[] = {num2_create_from_parts(real, imaginary),
                                  num2_create_from_frac(cases[index][4], cases[index][5]),
                                  num2_create_from_frac(cases[index][6], cases[index][7])};
            num2_destroy(&real);
            num2_destroy(&imaginary);
            mpc_t expected, confirmed;
            mpc_init2(expected, precision);
            mpc_init2(confirmed, precision);
            mpfr_t actual;
            mpfr_init2(actual, precision);
            for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
                complex_reference(sources, logarithmic, 160, expected);
                complex_reference(sources, logarithmic, 256, confirmed);
                require(mpc_cmp(expected, confirmed) == 0, "independently widened Cartesian agreement");
                for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                    require(!fesetround(modes[mode]), "select Cartesian host mode");
                    number2_t owners[] = {num2_clone(sources[0]), num2_clone(sources[1]), num2_clone(sources[2])};
                    number2_t result = logarithmic ? num2_logbeta_pdf(owners[0], owners[1], owners[2]) :
                                                      num2_beta_pdf(owners[0], owners[1], owners[2]);
                    for (unsigned part = 0; part < 3; ++part)
                        num2_destroy(owners + part);
                    require(num2_is_valid(result) && num2_backend_of(&result)->kind == NUMBER2_COMPLEX &&
                            num2_get_effective_prec_bits(result) == precision, "independent Cartesian result precision");
                    number2_t components[] = {num2_real_part(result), num2_imag_part(result)};
                    for (unsigned part = 0; part < 2; ++part) {
                        mpfr_srcptr reference = part ? mpc_imagref(expected) : mpc_realref(expected);
                        require(test_num2_to_mpfr(components[part], actual), "Cartesian finite result export");
                        if (!mpfr_equal_p(actual, reference))
                            mpfr_fprintf(stderr, "log=%u part=%u actual=%Ra expected=%Ra\n",
                                         logarithmic, part, actual, reference);
                        require(mpfr_equal_p(actual, reference), "independent Cartesian nearest-even component");
                        num2_destroy(components + part);
                    }
                    num2_destroy(&result);
                    require(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                            "Cartesian calls preserve host mode and default");
                }
            }
            mpc_clear(expected);
            mpc_clear(confirmed);
            mpfr_clear(actual);
            for (unsigned part = 0; part < 3; ++part)
                num2_destroy(sources + part);
        }
    }
    require(!fesetround(saved_mode), "restore Cartesian host mode");
}

int main(void)
{
    const char *bits = getenv("NUMBER2_BETA_DENSITY_PRECISION"), *filter = getenv("NUMBER2_BETA_DENSITY_CASE");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    if (filter)
        selection = strtoul(filter, NULL, 10);
    require(!num2_set_default_prec_bits(precision), "select default precision");
    fractions();
    stored_and_named();
    cancellation();
    short_intervals();
    domain_cases();
    public_policies();
    complex_cases();
    mpfr_free_cache();
    printf("PASS %zu beta density assertions p=%zu\n", assertions, precision);
    return 0;
}
