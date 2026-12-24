/**
 * @file test_sinc_complex.c
 * @brief Independent widened-MPC comparisons for the first bounded Cartesian sinc implementation.
 *
 * Both references start from the original stored coordinates and form sin(pi*z)/(pi*z) at
 * separately widened budgets. All host modes, source immutability, final component precision
 * and active caller scopes are checked. No reference state enters the candidate implementation.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t precision, assertions, selected;
static unsigned mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex sinc p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected, mode, message, errno);
        abort();
    }
}

static bool scalar_capture(number2_t source, mpfr_ptr output)
{
    if (!num2_is_exact(source))
        return test_num2_to_mpfr(source, output);
    mpq_t exact;
    mpq_init(exact);
    bool ok = test_num2_to_q(source, exact);
    if (ok)
        mpfr_set_q(output, exact, MPFR_RNDN);
    mpq_clear(exact);
    return ok;
}

static void capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    require(scalar_capture(real, mpc_realref(output)) && scalar_capture(imaginary, mpc_imagref(output)),
            "original or result Cartesian capture");
    num2_destroy(&real);
    num2_destroy(&imaginary);
}

static void reference(mpc_ptr output, mpc_srcptr source, size_t extra)
{
    size_t working = 2 * precision + extra;
    mpc_t angle, value;
    mpfr_t pi;
    mpc_init2(angle, working);
    mpc_init2(value, working);
    mpfr_init2(pi, working);
    mpfr_const_pi(pi, MPFR_RNDN);
    if (mpfr_zero_p(mpc_imagref(source))) {
        if (mpfr_zero_p(mpc_realref(source)))
            mpfr_set_ui(mpc_realref(output), 1, MPFR_RNDN);
        else {
            mpfr_sinpi(mpc_realref(value), mpc_realref(source), MPFR_RNDN);
            mpfr_mul(mpc_realref(angle), pi, mpc_realref(source), MPFR_RNDN);
            mpfr_div(mpc_realref(output), mpc_realref(value), mpc_realref(angle), MPFR_RNDN);
        }
        mpfr_set_zero(mpc_imagref(output), 1);
        goto finish;
    }
    mpc_mul_fr(angle, source, pi, MPC_RNDNN);
    mpc_sin(value, angle, MPC_RNDNN);
    mpc_div(output, value, angle, MPC_RNDNN);
finish:
    mpc_clear(angle);
    mpc_clear(value);
    mpfr_clear(pi);
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *chosen = getenv("NUMBER2_SINC_PRECISION"), *case_choice = getenv("NUMBER2_SINC_CASE");
    precision = chosen ? strtoul(chosen, NULL, 10) : 53;
    require(scope && !num2_set_default_prec_bits(precision), "caller scope and requested precision");
    const double inputs[][2] = {{.125, .25}, {.25, .125}, {.5, .25}, {1, .125}, {-1, .125},
        {.75, -.25}, {-.75, -.125}, {.0625, .0625}, {1.25, .25}, {-.25, -.25}, {.015625, .015625},
        {0, .25}, {0, -.25}, {0, 2}, {0, -2}, {.25, 0}, {.25, -0.0}, {1.25, 0},
        {1.25, -0.0}, {0, 0}, {0, -0.0}, {15.875, 0}, {0, 100}, {0, 1e-100},
        {0, .125}, {0, -.125}, {0, .03125}, {0, -.03125}, {0, 16}, {0, -16},
        {0, 1e-5}, {0, -1e-5}, {0, 32768}, {0, -32768}};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpc_t original, expected, confirmed, actual;
    mpc_init2(original, precision);
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    for (selected = 0; selected < sizeof(inputs) / sizeof(*inputs); ++selected) {
        if (case_choice && selected != strtoul(case_choice, NULL, 10))
            continue;
        number2_t real = num2_create_from_double(inputs[selected][0]);
        number2_t imaginary = num2_create_from_double(inputs[selected][1]);
        number2_t source = num2_create_from_parts(real, imaginary), snapshot = num2_clone(source);
        require(num2_is_valid(source) && num2_is_valid(snapshot), "original Cartesian owner");
        capture(source, original);
        reference(expected, original, 512);
        reference(confirmed, original, 1024);
        require(mpc_cmp(expected, confirmed) == 0, "two widened final reference roundings");
        for (mode = 0; mode < 4; ++mode) {
            require(!fesetround(modes[mode]), "set host mode");
            number2_t result = num2_sinc(source);
            require(num2_is_valid(result), "native owning complex sinc");
            capture(result, actual);
            if (mpc_cmp(actual, expected)) {
                mpfr_fprintf(stderr, "real observed=%Ra expected=%Ra\n", mpc_realref(actual), mpc_realref(expected));
                mpfr_fprintf(stderr, "imag observed=%Ra expected=%Ra\n", mpc_imagref(actual), mpc_imagref(expected));
            }
            require(mpc_cmp(actual, expected) == 0 &&
                    (num2_is_exact(result) || num2_get_prec_bits(result) == precision),
                    "independent component rounding and final precision");
            require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                    fegetround() == modes[mode], "source, default and host mode unchanged");
            num2_destroy(&result);
        }
        require(!fesetround(saved), "restore host mode");
        num2_destroy(&snapshot);
        num2_destroy(&source);
        num2_destroy(&imaginary);
        num2_destroy(&real);
    }
    mpc_clear(original);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpfr_free_cache();
    printf("PASS %zu complex sinc assertions p=%zu\n", assertions, precision);
    return 0;
}
