/**
 * @file test_expint_e1_complex.c
 * @brief Original-component complex E1 rounding and absolute-radius checks against widened MPC.
 *
 * Independent references at two budgets must agree before comparisons. All host rounding modes,
 * signed real-axis zeros, source immutability and requested component precision are checked. Raw
 * native component work must lie inside its advertised radius. No memory instrumentation is used.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#include "expint_reference.h"

static size_t assertions, precision, selected_case;
static unsigned selected_mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex E1 p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected_case, selected_mode, message, errno);
        abort();
    }
}

static void capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    require(test_num2_to_mpfr(real, mpc_realref(output)) &&
            test_num2_to_mpfr(imaginary, mpc_imagref(output)), "stored Cartesian result");
    num2_destroy(&real);
    num2_destroy(&imaginary);
}

int main(void)
{
    const char *choice = getenv("NUMBER2_E1_PRECISION"), *case_choice = getenv("NUMBER2_E1_CASE");
    precision = choice ? strtoul(choice, NULL, 10) : 53;
    require(!num2_set_default_prec_bits(precision), "selected precision");
    const double inputs[][2] = {{.5, .25}, {-.5, .25}, {2, 1}, {-2, 1},
        {.5, -.25}, {-.5, -.25}, {0, 1}, {0, -1}, {8, .125}, {-8, .125},
        {8, -.125}, {-8, -.125}, {.37250741078136663446, 1e-30},
        {1, 0}, {1, -0.0}, {-1, 0}, {-1, -0.0}};
    mpc_t input, expected, confirmed, actual, wide;
    mpc_init2(input, precision);
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision + 256);
    mpc_init2(wide, precision + 256);
    mpfr_t distance, radius;
    mpfr_inits2(precision + 256, distance, radius, (mpfr_ptr)0);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    const char *random_choice = getenv("NUMBER2_E1_COMPLEX_RANDOM");
    size_t random_count = random_choice ? strtoul(random_choice, NULL, 10) : 0;
    require(random_count <= 10000, "bounded full-width complex sweep");
    size_t fixed_count = sizeof(inputs) / sizeof(*inputs);
    uint64_t stream = UINT64_C(0x94d049bb133111eb);
    for (selected_case = 0; selected_case < fixed_count + random_count; ++selected_case) {
        if (case_choice && selected_case != strtoul(case_choice, NULL, 10))
            continue;
        number2_t r = {0}, i = {0};
        if (selected_case < fixed_count) {
            r = num2_create_from_double(inputs[selected_case][0]);
            i = num2_create_from_double(inputs[selected_case][1]);
        } else {
            for (unsigned component = 0; component < 2; ++component) {
                mpfr_ptr coordinate = component ? mpc_imagref(input) : mpc_realref(input);
                mpfr_set_zero(coordinate, 1);
                for (size_t word = 0; word < (precision + 63) / 64; ++word) {
                    stream ^= stream >> 12;
                    stream ^= stream << 25;
                    stream ^= stream >> 27;
                    mpfr_mul_2ui(coordinate, coordinate, 64, MPFR_RNDN);
                    mpfr_add_ui(coordinate, coordinate, stream * UINT64_C(0x2545f4914f6cdd1d), MPFR_RNDN);
                }
                long exponent = (long)((selected_case + 5 * component) % 16) - 12;
                mpfr_mul_2si(coordinate, coordinate, exponent - mpfr_get_exp(coordinate), MPFR_RNDN);
                if (stream & 1)
                    mpfr_neg(coordinate, coordinate, MPFR_RNDN);
            }
            r = test_num2_from_mpfr(mpc_realref(input));
            i = test_num2_from_mpfr(mpc_imagref(input));
        }
        number2_t source = num2_create_from_parts(r, i), snapshot = num2_clone(source);
        require(num2_is_valid(source) && num2_is_valid(snapshot), "original source");
        capture(source, input);
        require(expint_E1_reference(expected, input, 512) && expint_E1_reference(confirmed, input, 1024) &&
                mpc_cmp(expected, confirmed) == 0, "two independently widened reference roundings");
        for (selected_mode = 0; selected_mode < 4; ++selected_mode) {
            require(!fesetround(modes[selected_mode]), "set host mode");
            number2_t result = num2_E1(source);
            require(num2_is_valid(result), "native owning complex value");
            capture(result, actual);
            if (mpc_cmp(actual, expected))
                mpc_out_str(stderr, 16, 0, actual, MPC_RNDNN);
            require(mpc_cmp(actual, expected) == 0 && num2_get_effective_prec_bits(result) == precision,
                    "independent component rounding and precision");
            if (mpfr_zero_p(mpc_imagref(input)))
                require(mpfr_signbit(mpc_imagref(actual)) == mpfr_signbit(mpc_imagref(expected)),
                        "derivative-signed real-axis zero");
            require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                    fegetround() == modes[selected_mode], "source, default and host mode unchanged");
            num2_destroy(&result);
        }
        require(!fesetround(original_mode), "restore host mode");
        if (!mpfr_zero_p(mpc_imagref(input))) {
            size_t working = precision + 128;
            numr_t real = num2_real_borrow(r), imaginary = num2_real_borrow(i);
            numf_t *owned[2] = {0}, *work[2] = {0};
            const numf_t *a = numr_float_operand(&real, working + 32, owned);
            const numf_t *b = numr_float_operand(&imaginary, working + 32, owned + 1);
            __int128 errors[2];
            require(a && b && numc_expint_e1_work_parts(a, b, working, work, errors) == 1, "native raw pair");
            numf_clear(owned, 2);
            require(expint_E1_reference(wide, input, 1024), "wider raw-radius reference");
            for (unsigned component = 0; component < 2; ++component) {
                number2_t value = num2_float_publish(work[component]);
                require(num2_is_valid(value) && test_num2_to_mpfr(value, mpc_realref(actual)),
                        "expose raw coordinate");
                mpfr_srcptr target = component ? mpc_imagref(wide) : mpc_realref(wide);
                mpfr_sub(distance, mpc_realref(actual), target, MPFR_RNDN);
                mpfr_abs(distance, distance, MPFR_RNDN);
                require(errors[component] >= LONG_MIN && errors[component] <= LONG_MAX, "radius exponent");
                mpfr_set_ui_2exp(radius, 1, (long)errors[component], MPFR_RNDU);
                require(mpfr_lessequal_p(distance, radius), "independent absolute component-radius bound");
                num2_destroy(&value);
            }
        }
        num2_destroy(&snapshot);
        num2_destroy(&source);
        num2_destroy(&i);
        num2_destroy(&r);
    }
    mpc_clear(input);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpc_clear(wide);
    mpfr_clears(distance, radius, (mpfr_ptr)0);
    mpfr_free_cache();
    printf("PASS %zu complex E1 assertions p=%zu\n", assertions, precision);
    return 0;
}
