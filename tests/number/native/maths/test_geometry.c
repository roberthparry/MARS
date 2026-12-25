/**
 * @file test_geometry.c
 * @brief Independent public Cartesian-angle, signed-zero and exact-source conversion checks.
 *
 * Captured binary inputs are compared at their stored precision against MPFR atan2. Exact rational
 * inputs use two independently increased reference budgets before final rounding. Component arguments,
 * source lifetime, mixed precision and opposed extreme exponents exercise the public numerical boundary.
 * All fixtures are generated mathematical checks; no memory-analysis runtime or network is required.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <gmp.h>
#include <limits.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdlib.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"

static size_t assertions;
static const char *context;

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Geometry failure: %s assertion=%zu errno=%d\n", context, assertions, errno);
        exit(1);
    }
}

static void equal(number_t value, mpfr_srcptr expected, size_t precision)
{
    require(num_is_valid(value) && num_is_real(value));
    require(num_get_prec_bits(value) == precision);
    char *text = num_to_c_string(value);
    require(text != NULL);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    require(!mpfr_set_str(actual, text, 10, MPFR_RNDN));
    if (!mpfr_equal_p(actual, expected) || mpfr_signbit(actual) != mpfr_signbit(expected)) {
        fprintf(stderr, "actual=%s expected=", text);
        mpfr_out_str(stderr, 10, 0, expected, MPFR_RNDN);
        fputc('\n', stderr);
        require(false);
    }
    require(true);
    mpfr_clear(actual);
    free(text);
}

static void cartesian(void)
{
    const size_t precisions[] = {1, 2, 3, 16, 53, 80, 106, 128, 256, 1024, 4096, 6656, 8192, 16384};
    const double coordinates[] = {0.0, -0.0, 1.0, -1.0, .125, -.125, .3141592653589793, -1.3141592653589793};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    char label[160];
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num_set_default_prec_bits(precision));
        mpfr_t y, x, expected;
        mpfr_inits2(precision, y, x, expected, (mpfr_ptr)0);
        for (size_t a = 0; a < sizeof(coordinates) / sizeof(*coordinates); ++a) {
            for (size_t b = 0; b < sizeof(coordinates) / sizeof(*coordinates); ++b) {
                if (precision > 1024 && (a + b) % 5)
                    continue;
                snprintf(label, sizeof(label), "Cartesian precision=%zu y=%a x=%a", precision,
                         coordinates[a], coordinates[b]);
                context = label;
                int mode = modes[(a + b + p) % 4];
                require(!fesetround(mode));
                number_t ordinate = num_create_from_double(coordinates[a]);
                number_t abscissa = num_create_from_double(coordinates[b]);
                require(num_is_valid(ordinate) && num_is_valid(abscissa));
                mpfr_set_d(y, coordinates[a], MPFR_RNDN);
                mpfr_set_d(x, coordinates[b], MPFR_RNDN);
                mpfr_atan2(expected, y, x, MPFR_RNDN);
                number_t angle = num_atan2(ordinate, abscissa);
                equal(angle, expected, precision);
                require(fegetround() == mode);
                number_t point = num_create_from_parts(abscissa, ordinate);
                number_t argument = num_arg(point);
                equal(argument, expected, precision);
                num_destroy(&point);
                num_destroy(&ordinate);
                num_destroy(&abscissa);
                equal(argument, expected, precision);
                num_destroy(&argument);
                num_destroy(&angle);
            }
        }
        mpfr_clears(y, x, expected, (mpfr_ptr)0);
    }
    require(!fesetround(saved));
}

static void rational_coordinates(void)
{
    const long numerators[] = {-31, -1, 0, 1, 19};
    const size_t precisions[] = {3, 53, 106, 256, 1024};
    mpq_t sources[2];
    mpq_inits(sources[0], sources[1], NULL);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num_set_default_prec_bits(precision));
        mpfr_t y, x, first, second;
        mpfr_inits2(precision + 256, y, x, (mpfr_ptr)0);
        mpfr_inits2(precision, first, second, (mpfr_ptr)0);
        for (size_t a = 0; a < sizeof(numerators) / sizeof(*numerators); ++a) {
            for (size_t b = 0; b < sizeof(numerators) / sizeof(*numerators); ++b) {
                context = "exact rational Cartesian sources are reconverted at guarded precision";
                mpq_set_si(sources[0], numerators[a], 23);
                mpq_set_si(sources[1], numerators[b], 29);
                mpfr_set_prec(y, precision + 256);
                mpfr_set_prec(x, precision + 256);
                mpfr_set_q(y, sources[0], MPFR_RNDN);
                mpfr_set_q(x, sources[1], MPFR_RNDN);
                mpfr_atan2(first, y, x, MPFR_RNDN);
                mpfr_set_prec(y, precision + 320);
                mpfr_set_prec(x, precision + 320);
                mpfr_set_q(y, sources[0], MPFR_RNDN);
                mpfr_set_q(x, sources[1], MPFR_RNDN);
                mpfr_atan2(second, y, x, MPFR_RNDN);
                require(mpfr_equal_p(first, second) && mpfr_signbit(first) == mpfr_signbit(second));
                number_t ordinate = num_create_from_frac(numerators[a], 23);
                number_t abscissa = num_create_from_frac(numerators[b], 29);
                number_t angle = num_atan2(ordinate, abscissa);
                equal(angle, first, precision);
                num_destroy(&ordinate);
                num_destroy(&abscissa);
                num_destroy(&angle);
            }
        }
        mpfr_clears(y, x, first, second, (mpfr_ptr)0);
    }
    mpq_clears(sources[0], sources[1], NULL);
}

static void extreme_exponents(void)
{
    context = "opposed extreme exponents retain a finite argument without overflowing the ratio";
    require(!num_set_default_prec_bits(128));
    const uint64_t word = 1;
    mpfr_t expected;
    mpfr_init2(expected, 128);
    mpfr_const_pi(expected, MPFR_RNDN);
    mpfr_div_2ui(expected, expected, 1, MPFR_RNDN);
    for (unsigned signs = 0; signs < 4; ++signs) {
        numf_t *y = numf_from_words(&word, 1, INT64_MAX - 4096, signs & 1, 128);
        numf_t *x = numf_from_words(&word, 1, INT64_MIN + 4096, signs & 2, 128);
        number_t ordinate = num_float_publish(y), abscissa = num_float_publish(x);
        number_t angle = num_atan2(ordinate, abscissa);
        mpfr_setsign(expected, expected, signs & 1, MPFR_RNDN);
        equal(angle, expected, 128);
        num_destroy(&ordinate);
        num_destroy(&abscissa);
        num_destroy(&angle);
    }
    mpfr_clear(expected);
}

static void complex_continuation(void)
{
    const size_t precisions[] = {16, 53, 106, 128, 256, 1024};
    const double coordinates[][4] = {{.3141592653589793, -.2718281828459045, 1.3141592653589793, .125},
                                      {0, .5, .25, -.5}, {1, 1, 1, 1}, {-.25, .75, -.5, -.125},
                                      {0, 0, .25, .5}, {1, -.5, 2, 0}, {.75, 0, -.5, .25}};
    char label[128];
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num_set_default_prec_bits(precision));
        for (size_t j = 0; j < sizeof(coordinates) / sizeof(*coordinates); ++j) {
            snprintf(label, sizeof(label), "complex atan2 continuation precision=%zu fixture=%zu", precision, j);
            context = label;
            number_t y = num_create_from_cdouble(__builtin_complex(coordinates[j][0], coordinates[j][1]));
            number_t x = num_create_from_cdouble(__builtin_complex(coordinates[j][2], coordinates[j][3]));
            mpc_t sources[2], first, second, wide;
            mpc_init2(sources[0], precision);
            mpc_init2(sources[1], precision);
            mpc_init2(first, precision);
            mpc_init2(second, precision);
            mpc_init2(wide, precision + 256);
            mpc_set_d_d(sources[0], coordinates[j][0], coordinates[j][1], MPC_RNDNN);
            mpc_set_d_d(sources[1], coordinates[j][2], coordinates[j][3], MPC_RNDNN);
            mpc_div(wide, sources[0], sources[1], MPC_RNDNN);
            mpc_atan(wide, wide, MPC_RNDNN);
            mpc_set(first, wide, MPC_RNDNN);
            mpc_set_prec(wide, precision + 320);
            mpc_div(wide, sources[0], sources[1], MPC_RNDNN);
            mpc_atan(wide, wide, MPC_RNDNN);
            mpc_set(second, wide, MPC_RNDNN);
            require(mpc_cmp(first, second) == 0);
            number_t angle = num_atan2(y, x);
            number_t real = num_real_part(angle), imaginary = num_imag_part(angle);
            equal(real, mpc_realref(first), precision);
            equal(imaginary, mpc_imagref(first), precision);
            num_destroy(&y);
            num_destroy(&x);
            num_destroy(&angle);
            num_destroy(&real);
            num_destroy(&imaginary);
            mpc_clear(sources[0]);
            mpc_clear(sources[1]);
            mpc_clear(first);
            mpc_clear(second);
            mpc_clear(wide);
        }
    }
}

static void precision_and_validation(void)
{
    context = "mixed stored precisions choose the greater operand budget without changing inputs";
    require(!num_set_default_prec_bits(106));
    number_t y = num_create_from_double(.3141592653589793);
    require(!num_set_default_prec_bits(256));
    number_t x = num_create_from_double(-1.3141592653589793);
    require(!num_set_default_prec_bits(53));
    number_t angle = num_atan2(y, x);
    mpfr_t a, b, expected;
    mpfr_inits2(256, a, b, expected, (mpfr_ptr)0);
    mpfr_set_d(a, .3141592653589793, MPFR_RNDN);
    mpfr_set_d(b, -1.3141592653589793, MPFR_RNDN);
    mpfr_atan2(expected, a, b, MPFR_RNDN);
    equal(angle, expected, 256);
    require(num_get_prec_bits(y) == 106 && num_get_prec_bits(x) == 256);
    require(num_get_default_prec_bits() == 53);
    num_destroy(&angle);

    context = "invalid Cartesian inputs fail without modifying either live source";
    number_t invalid = {0};
    errno = 0;
    angle = num_atan2(y, invalid);
    require(!num_is_valid(angle) && errno == EINVAL);
    errno = 0;
    angle = num_atan2(invalid, x);
    require(!num_is_valid(angle) && errno == EINVAL);
    errno = 0;
    angle = num_arg(invalid);
    require(!num_is_valid(angle) && errno == EINVAL);
    num_destroy(&y);
    num_destroy(&x);
    mpfr_clears(a, b, expected, (mpfr_ptr)0);
}

/* Execute ordinary deterministic public geometry checks without a memory-analysis runtime. */
int main(int argc, char **argv)
{
    int selected = argc > 1 ? atoi(argv[1]) : -1;
    if (selected < 0 || selected == 0)
        cartesian();
    if (selected < 0 || selected == 1)
        rational_coordinates();
    if (selected < 0 || selected == 2)
        extreme_exponents();
    if (selected < 0 || selected == 3)
        complex_continuation();
    if (selected < 0 || selected == 4)
        precision_and_validation();
    printf("PASS public Cartesian geometry: %zu assertions\n", assertions);
    return 0;
}
