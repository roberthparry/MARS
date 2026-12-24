/**
 * @file test_normal_cdf.c
 * @brief Check an isolated cumulative Gaussian implementation against two wider independent evaluations.
 *
 * Stored finite input bits are captured explicitly before each reference. Real values use MPFR's direct
 * complement with an independently generated square root; genuinely complex values use the independent
 * alternating entire error series. Two work budgets must agree after final component rounding. Analytic
 * real-axis zero signs are checked independently; all four host rounding modes leave the result invariant.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_COMPLEX_ERROR_FORWARD_REFERENCE_ACCESS
#include "complex_error_forward_reference.h"

static unsigned assertions, current_case, current_mode;
static size_t precision;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL normal cumulative p=%zu case=%u mode=%u: %s errno=%d\n",
                precision, current_case, current_mode, message, errno);
        abort();
    }
}

static void reference(mpc_ptr output, mpc_srcptr input, unsigned extra)
{
    mpfr_prec_t working = mpc_get_prec(output) + extra;
    mpc_t argument, value;
    mpc_init2(argument, working);
    mpc_init2(value, working);
    mpfr_t root;
    mpfr_init2(root, working);
    mpfr_sqrt_ui(root, 2, MPFR_RNDN);
    mpc_div_fr(argument, input, root, MPC_RNDNN);
    mpc_neg(argument, argument, MPC_RNDNN);
    bool real_axis = mpfr_zero_p(mpc_imagref(input));
    if (real_axis) {
        mpfr_erfc(mpc_realref(value), mpc_realref(argument), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(value), mpfr_signbit(mpc_imagref(input)) ? -1 : 1);
    } else
        require(complex_error_forward_reference(value, argument, true, extra), "independent entire series");
    mpc_div_2ui(value, value, 1, MPC_RNDNN);
    mpc_set(output, value, MPC_RNDNN);
    mpfr_clear(root);
    mpc_clear(argument);
    mpc_clear(value);
}

int main(void)
{
    const char *selected = getenv("NUMBER2_CDF_PRECISION");
    precision = selected ? strtoul(selected, NULL, 10) : 53;
    require(!num2_set_default_prec_bits(precision), "requested precision");
    static const struct {
        double real, imaginary;
        bool cartesian;
    } cases[] = {
        {-16, 0, false}, {-8, 0, false}, {-2, 0, false}, {-.5, 0, false}, {-0.0, 0, false},
        {0, 0, false}, {.375, 0, false}, {.5, 0, false}, {1, 0, false}, {2, 0, false},
        {8, 0, false}, {16, 0, false}, {.25, .5, true}, {2, 1, true}, {-.25, .5, true},
        {.25, -.5, true}, {-.25, -.5, true}, {0, 1, true}, {-0.0, -1, true},
        {1, 0, true}, {1, -0.0, true}, {-1, 0, true}, {-1, -0.0, true},
        {8, .25, true}, {-8, -.25, true}, {16, .5, true}, {-16, .5, true},
        {.99, 1e-30, true}, {.99, -1e-30, true}, {-.99, 1e-30, true}, {-.99, -1e-30, true}
    };
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    mpc_t input, expected, confirmed, actual;
    mpc_init2(input, precision);
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    for (current_case = 0; current_case < sizeof(cases) / sizeof(*cases); ++current_case) {
        number2_t r = num2_create_from_double(cases[current_case].real);
        number2_t i = num2_create_from_double(cases[current_case].imaginary);
        require(test_num2_to_mpfr(r, mpc_realref(input)) && test_num2_to_mpfr(i, mpc_imagref(input)),
                "capture original stored components");
        reference(expected, input, 512);
        reference(confirmed, input, 1024);
        require(mpc_cmp(expected, confirmed) == 0, "two independent final roundings agree");
        number2_t source = cases[current_case].cartesian ? num2_create_from_parts(r, i) : num2_clone(r);
        require(num2_is_valid(source), "source owner");
        for (current_mode = 0; current_mode < sizeof(modes) / sizeof(*modes); ++current_mode) {
            require(!fesetround(modes[current_mode]), "select host rounding mode");
            number2_t result = num2_normal_cdf(source);
            require(num2_is_valid(result), "native final owner");
            number2_t real = num2_real_part(result);
            number2_t imaginary = num2_imag_part(result);
            require(test_num2_to_mpfr(real, mpc_realref(actual)), "capture result real coordinate");
            if (cases[current_case].cartesian)
                require(test_num2_to_mpfr(imaginary, mpc_imagref(actual)), "capture result imaginary coordinate");
            else
                mpfr_set_zero(mpc_imagref(actual), 1);
            require(mpc_cmp(actual, expected) == 0 && num2_get_effective_prec_bits(real) == precision,
                    "native common endpoint rounding and precision");
            if (cases[current_case].cartesian && mpfr_zero_p(mpc_imagref(input)))
                require(mpfr_zero_p(mpc_imagref(actual)) &&
                        mpfr_signbit(mpc_imagref(actual)) == mpfr_signbit(mpc_imagref(input)),
                        "positive derivative preserves the analytic zero side");
            num2_destroy(&imaginary);
            num2_destroy(&real);
            num2_destroy(&result);
        }
        num2_destroy(&source);
        num2_destroy(&i);
        num2_destroy(&r);
    }
    const char *random_text = getenv("NUMBER2_CDF_RANDOM");
    size_t random_count = random_text ? strtoul(random_text, NULL, 10) : 0;
    const char *unit_text = getenv("NUMBER2_CDF_RANDOM_UNIT");
    size_t unit_count = unit_text ? strtoul(unit_text, NULL, 10) : 0;
    require(random_count <= 1000000 && unit_count <= 1000000, "bounded deterministic random sweeps");
    uint64_t stream = UINT64_C(0x94d049bb133111eb);
    for (size_t k = 0; k < random_count + unit_count; ++k) {
        bool unit_interval = k >= random_count;
        current_case = unit_interval ? 2000000 + k - random_count : 1000 + k;
        stream ^= stream >> 12;
        stream ^= stream << 25;
        stream ^= stream >> 27;
        uint64_t sample = stream * UINT64_C(0x2545f4914f6cdd1d);
        double x = ldexp((double)(sample >> 11), unit_interval ? -53 : -54);
        if (sample & 1)
            x = -x;
        mpfr_set_d(mpc_realref(input), x, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(input), 1);
        reference(expected, input, 256);
        reference(confirmed, input, 512);
        require(mpc_cmp(expected, confirmed) == 0, "two random reference roundings agree");
        number2_t source = num2_create_from_double(x);
        for (current_mode = 0; current_mode < sizeof(modes) / sizeof(*modes); ++current_mode) {
            require(!fesetround(modes[current_mode]), "select random host rounding mode");
            number2_t result = num2_normal_cdf(source);
            require(num2_is_valid(result) && test_num2_to_mpfr(result, mpc_realref(actual)) &&
                    mpfr_equal_p(mpc_realref(actual), mpc_realref(expected)), "random native final rounding");
            num2_destroy(&result);
        }
        num2_destroy(&source);
    }
    const char *full_text = getenv("NUMBER2_CDF_RANDOM_FULL");
    size_t full_count = full_text ? strtoul(full_text, NULL, 10) : 0;
    require(full_count <= 1000000, "bounded full-width source sweep");
    mpfr_t full_source, low;
    mpfr_inits2(precision + 128, full_source, low, (mpfr_ptr)0);
    for (size_t k = 0; k < full_count; ++k) {
        current_case = 3000000 + k;
        mpfr_set_prec(full_source, precision + 128);
        stream ^= stream >> 12;
        stream ^= stream << 25;
        stream ^= stream >> 27;
        mpfr_set_uj(full_source, stream, MPFR_RNDN);
        mpfr_div_2ui(full_source, full_source, 64, MPFR_RNDN);
        stream ^= stream >> 12;
        stream ^= stream << 25;
        stream ^= stream >> 27;
        mpfr_set_uj(low, stream, MPFR_RNDN);
        mpfr_div_2ui(low, low, 128, MPFR_RNDN);
        mpfr_add(full_source, full_source, low, MPFR_RNDN);
        mpfr_prec_round(full_source, precision, MPFR_RNDN);
        if (stream & 1)
            mpfr_neg(full_source, full_source, MPFR_RNDN);
        mpfr_set(mpc_realref(input), full_source, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(input), 1);
        reference(expected, input, 256);
        reference(confirmed, input, 512);
        require(!mpc_cmp(expected, confirmed), "independent full-width reference roundings agree");
        number2_t source = test_num2_from_mpfr(full_source), snapshot = num2_clone(source);
        require(num2_is_valid(source) && num2_is_valid(snapshot), "full-width immutable dyadic owners");
        for (current_mode = 0; current_mode < sizeof(modes) / sizeof(*modes); ++current_mode) {
            require(!fesetround(modes[current_mode]), "select full-width host rounding mode");
            number2_t result = num2_normal_cdf(source);
            require(num2_is_valid(result) && test_num2_to_mpfr(result, mpc_realref(actual)) &&
                    mpfr_equal_p(mpc_realref(actual), mpc_realref(expected)) &&
                    num2_get_prec_bits(result) == precision && num2_eq(source, snapshot),
                    "full-width common endpoint rounding, precision and source preservation");
            num2_destroy(&result);
        }
        num2_destroy(&snapshot);
        num2_destroy(&source);
    }
    mpfr_clears(full_source, low, (mpfr_ptr)0);
    require(!fesetround(original_mode), "restore host rounding mode");
    mpc_clear(input);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpfr_free_cache();
    printf("PASS %u normal cumulative assertions p=%zu\n", assertions, precision);
    return 0;
}
