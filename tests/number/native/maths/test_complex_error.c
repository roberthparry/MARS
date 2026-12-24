/**
 * @file test_complex_error.c
 * @brief Independent public complex error functions and native component-radius regression grids.
 *
 * MPC and MPFR appear only in this developer executable. Two wider, independently restarted
 * alternating series must agree after requested rounding before the candidate is compared. The
 * reference deliberately uses a different expansion and exercises original Cartesian source bits.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

#include "test_numeric_reference.h"

static size_t assertions, selected_precision, selected_case, executed_cases;
static mpc_srcptr exact_source;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex error p=%zu case=%zu: %s errno=%d\n",
                selected_precision, selected_case, message, errno);
        abort();
    }
}

static void reference(mpc_ptr output, mpc_srcptr input, bool complement, unsigned extra)
{
    mpfr_prec_t precision = mpfr_get_prec(mpc_realref(output)) + extra;
    mpc_t step, term, contribution, sum;
    mpc_init2(step, precision);
    mpc_init2(term, precision);
    mpc_init2(contribution, precision);
    mpc_init2(sum, precision);
    mpfr_t norm, total, pi;
    mpfr_inits2(precision, norm, total, pi, (mpfr_ptr)0);
    mpc_mul(step, input, input, MPC_RNDNN);
    mpc_neg(step, step, MPC_RNDNN);
    mpc_set(term, input, MPC_RNDNN);
    mpc_set(sum, term, MPC_RNDNN);
    bool accepted = false;
    for (unsigned n = 1; n < 100000; ++n) {
        mpc_mul(term, term, step, MPC_RNDNN);
        mpc_div_ui(term, term, n, MPC_RNDNN);
        mpc_div_ui(contribution, term, 2 * n + 1, MPC_RNDNN);
        mpc_add(sum, sum, contribution, MPC_RNDNN);
        mpc_norm(norm, contribution, MPFR_RNDU);
        mpc_norm(total, sum, MPFR_RNDD);
        if (mpfr_zero_p(norm) || (!mpfr_zero_p(total) &&
            mpfr_get_exp(norm) + 2 * precision + 32 < mpfr_get_exp(total))) {
            accepted = true;
            break;
        }
    }
    require(accepted, "independent alternating reference converged");
    mpfr_const_pi(pi, MPFR_RNDN);
    mpfr_sqrt(pi, pi, MPFR_RNDN);
    mpc_div_fr(sum, sum, pi, MPC_RNDNN);
    mpc_mul_2ui(sum, sum, 1, MPC_RNDNN);
    if (complement)
        mpc_ui_sub(sum, 1, sum, MPC_RNDNN);
    mpc_set(output, sum, MPC_RNDNN);
    mpfr_clears(norm, total, pi, (mpfr_ptr)0);
    mpc_clear(step);
    mpc_clear(term);
    mpc_clear(contribution);
    mpc_clear(sum);
}

typedef struct {
    numr_t real, imaginary;
    bool complement;
    size_t working;
    __int128 *error;
} native_work_t;

static void *native_workspace(void *context)
{
    const native_work_t *request = context;
    numf_t *owned[2] = {0}, *values[2] = {0};
    const numf_t *r = numr_float_operand(&request->real, request->working, owned);
    const numf_t *i = numr_float_operand(&request->imaginary, request->working, owned + 1);
    bool ok = r && i && numc_error_work_parts(r, i, request->complement, request->working, values, request->error);
    numf_clear(owned, 2);
    numc_t *result = ok ? numc_capture_floats(values[0], values[1]) : NULL;
    numf_clear(values, 2);
    return result;
}

static number2_t native_work(number2_t source, bool complement, size_t working, __int128 *error)
{
    number2_t r = num2_real_part(source), i = num2_imag_part(source);
    native_work_t request = {num2_real_borrow(r), num2_real_borrow(i), complement, working, error};
    number2_t result = num2_complex_publish(numf_workspace_run(native_workspace, &request));
    num2_destroy(&r);
    num2_destroy(&i);
    return result;
}

static void check_case(double r, double i, bool complement)
{
    ++executed_cases;
    require(!num2_set_default_prec_bits(selected_precision), "set precision");
    number2_t real = exact_source ? test_num2_from_mpfr(mpc_realref(exact_source)) : num2_create_from_double(r);
    number2_t imaginary = exact_source ? test_num2_from_mpfr(mpc_imagref(exact_source)) : num2_create_from_double(i);
    number2_t source = num2_create_from_parts(real, imaginary), snapshot = num2_clone(source);
    require(num2_is_valid(source) && num2_is_valid(snapshot), "capture original Cartesian source");
    mpc_t input, expected, confirmed, actual;
    mpc_init2(input, selected_precision);
    mpc_init2(expected, selected_precision);
    mpc_init2(confirmed, selected_precision);
    mpc_init2(actual, selected_precision);
    require(test_num2_to_mpfr(real, mpc_realref(input)) && test_num2_to_mpfr(imaginary, mpc_imagref(input)),
            "read exact stored input");
    reference(expected, input, complement, 512);
    reference(confirmed, input, complement, 1024);
    require(mpc_cmp(expected, confirmed) == 0, "independent wider reference roundings agree");
    size_t working = selected_precision + 320;
    __int128 proposed_error;
    number2_t work = native_work(source, complement, working, &proposed_error);
    number2_t work_real = num2_real_part(work), work_imaginary = num2_imag_part(work);
    mpc_t wide_reference, wide_actual;
    mpc_init2(wide_reference, working + 256);
    mpc_init2(wide_actual, working + 256);
    reference(wide_reference, input, complement, 512);
    require(num2_is_valid(work) && test_num2_to_mpfr(work_real, mpc_realref(wide_actual)) &&
            test_num2_to_mpfr(work_imaginary, mpc_imagref(wide_actual)), "capture unrounded native work");
    require(proposed_error >= LONG_MIN && proposed_error <= LONG_MAX, "proposed radius exponent");
    mpfr_t radius, difference;
    mpfr_inits2(working + 256, radius, difference, (mpfr_ptr)0);
    mpfr_set_ui_2exp(radius, 1, (long)proposed_error, MPFR_RNDU);
    mpfr_sub(difference, mpc_realref(wide_actual), mpc_realref(wide_reference), MPFR_RNDA);
    mpfr_abs(difference, difference, MPFR_RNDU);
    require(mpfr_lessequal_p(difference, radius), "proposed real work enclosure");
    mpfr_sub(difference, mpc_imagref(wide_actual), mpc_imagref(wide_reference), MPFR_RNDA);
    mpfr_abs(difference, difference, MPFR_RNDU);
    require(mpfr_lessequal_p(difference, radius), "proposed imaginary work enclosure");
    mpfr_clears(radius, difference, (mpfr_ptr)0);
    mpc_clear(wide_reference);
    mpc_clear(wide_actual);
    num2_destroy(&work_real);
    num2_destroy(&work_imaginary);
    num2_destroy(&work);
    int saved = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number2_t result = (complement ? num2_erfc(source) : num2_erf(source));
        number2_t a = num2_real_part(result), b = num2_imag_part(result);
        require(num2_is_valid(result) && test_num2_to_mpfr(a, mpc_realref(actual)) &&
                test_num2_to_mpfr(b, mpc_imagref(actual)), "owning native Cartesian result");
        require(mpc_cmp(actual, expected) == 0, "independent final component rounding");
        require(num2_get_effective_prec_bits(a) == selected_precision &&
                num2_get_effective_prec_bits(b) == selected_precision, "both requested component precisions");
        require(fegetround() == modes[mode] && num2_get_default_prec_bits() == selected_precision &&
                num2_eq(source, snapshot), "unchanged sources, defaults and host mode");
        num2_destroy(&a);
        num2_destroy(&b);
        num2_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    mpc_clear(input);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    num2_destroy(&source);
    num2_destroy(&snapshot);
}

static void check_axis_contracts(void)
{
    size_t saved = num2_get_default_prec_bits();
    mpfr_t actual;
    mpfr_init2(actual, 128);
    for (unsigned real_negative = 0; real_negative < 2; ++real_negative) {
        for (unsigned imaginary_negative = 0; imaginary_negative < 2; ++imaginary_negative) {
            require(!num2_set_default_prec_bits(53), "set signed-axis source precision");
            number2_t r = num2_create_from_double(real_negative ? -0.0 : 0.0);
            number2_t i = num2_create_from_double(imaginary_negative ? -0.0 : 0.0);
            number2_t source = num2_create_from_parts(r, i), snapshot = num2_clone(source);
            require(num2_is_valid(source) && num2_is_valid(snapshot), "signed-axis source owners");
            require(!num2_set_default_prec_bits(106), "change default independently of stored source");
            for (unsigned complement = 0; complement < 2; ++complement) {
                ++executed_cases;
                number2_t result = complement ? num2_erfc(source) : num2_erf(source);
                number2_t a = num2_real_part(result), b = num2_imag_part(result);
                require(num2_is_valid(result) && test_num2_to_mpfr(a, actual), "signed-axis real owner");
                if (complement)
                    require(mpfr_cmp_ui(actual, 1) == 0, "complementary zero is one");
                else
                    require(mpfr_zero_p(actual) && (unsigned)(mpfr_signbit(actual) != 0) == real_negative,
                            "entire real signed zero");
                require(test_num2_to_mpfr(b, actual) && mpfr_zero_p(actual) &&
                        (unsigned)(mpfr_signbit(actual) != 0) == imaginary_negative, "retained imaginary signed zero");
                require(num2_get_prec_bits(a) == 53 && num2_get_prec_bits(b) == 53 &&
                        num2_get_default_prec_bits() == 106 && num2_eq(source, snapshot),
                        "independent component/source/default precision");
                num2_destroy(&a);
                num2_destroy(&b);
                num2_destroy(&result);
            }
            num2_destroy(&r);
            num2_destroy(&i);
            num2_destroy(&source);
            num2_destroy(&snapshot);
        }
    }
    require(!num2_set_default_prec_bits(53), "set imaginary-axis precision");
    number2_t zero = num2_create_from_double(-0.0), half = num2_create_from_double(.5);
    number2_t source = num2_create_from_parts(zero, half), result = num2_erf(source);
    number2_t real = num2_real_part(result);
    require(num2_is_valid(result) && test_num2_to_mpfr(real, actual) && mpfr_zero_p(actual) &&
            mpfr_signbit(actual), "pure imaginary entire result retains real zero side");
    num2_destroy(&zero);
    num2_destroy(&half);
    num2_destroy(&source);
    num2_destroy(&real);
    num2_destroy(&result);
    mpfr_clear(actual);
    require(!num2_set_default_prec_bits(saved), "restore axis precision");
}

int main(void)
{
    static const size_t precisions[] = {1, 7, 53, 106, 256, 1024, 4096, 6656};
    static const double cases[][2] = {{.375, .25}, {-.375, .25}, {.375, -.25}, {-.375, -.25},
                                      {0, .5}, {0, -.5}, {1, 0}, {-1, -0.0}, {2, 3}, {-2, 3},
                                      {8, .125}, {.125, 8}, {1e-30, .375}, {.375, 1e-30}};
    const char *precision_choice = getenv("NUMBER2_ERROR_PRECISION"), *case_choice = getenv("NUMBER2_ERROR_CASE");
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        selected_precision = precisions[p];
        if (precision_choice && strtoul(precision_choice, NULL, 10) != selected_precision)
            continue;
        for (unsigned c = 0; c < sizeof(cases) / sizeof(*cases); ++c) {
            for (unsigned complement = 0; complement < 2; ++complement) {
                selected_case = 2 * c + complement;
                if (case_choice && strtoul(case_choice, NULL, 10) != selected_case)
                    continue;
                check_case(cases[c][0], cases[c][1], complement);
            }
        }
        if (selected_precision >= 53) {
            mpc_t dense;
            mpc_init2(dense, selected_precision);
            uint64_t state = UINT64_C(0x3a671e2c9f04d85b);
            for (unsigned sample = 0; sample < 32; ++sample) {
                for (unsigned component = 0; component < 2; ++component) {
                    mpfr_ptr coordinate = component ? mpc_imagref(dense) : mpc_realref(dense);
                    mpfr_set_ui(coordinate, 0, MPFR_RNDN);
                    for (size_t word = 0; word < (selected_precision + 63) / 64; ++word) {
                        state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                        mpfr_mul_2ui(coordinate, coordinate, 64, MPFR_RNDN);
                        mpfr_add_ui(coordinate, coordinate, state | 1, MPFR_RNDN);
                    }
                    require(!mpfr_set_exp(coordinate, (long)((sample >> (component * 2)) % 4) - 2),
                            "set full-width coordinate exponent");
                    if ((sample >> (component + 1)) & 1)
                        mpfr_neg(coordinate, coordinate, MPFR_RNDN);
                }
                exact_source = dense;
                for (unsigned complement = 0; complement < 2; ++complement) {
                    selected_case = 1000 + 2 * sample + complement;
                    if (case_choice && strtoul(case_choice, NULL, 10) != selected_case)
                        continue;
                    check_case(mpfr_get_d(mpc_realref(dense), MPFR_RNDN),
                               mpfr_get_d(mpc_imagref(dense), MPFR_RNDN), complement);
                }
                exact_source = NULL;
            }
            for (unsigned fixture = 0; fixture < 2; ++fixture) {
                mpfr_set_ui(mpc_realref(dense), 17, MPFR_RNDN);
                mpfr_div_ui(mpc_realref(dense), mpc_realref(dense), fixture ? 5 : 43, MPFR_RNDN);
                mpfr_set_si(mpc_imagref(dense), fixture ? 19 : -5, MPFR_RNDN);
                mpfr_div_ui(mpc_imagref(dense), mpc_imagref(dense), fixture ? 7 : 19, MPFR_RNDN);
                exact_source = dense;
                for (unsigned complement = 0; complement < 2; ++complement) {
                    selected_case = 2000 + 2 * fixture + complement;
                    if (case_choice && strtoul(case_choice, NULL, 10) != selected_case)
                        continue;
                    check_case(mpfr_get_d(mpc_realref(dense), MPFR_RNDN),
                               mpfr_get_d(mpc_imagref(dense), MPFR_RNDN), complement);
                }
                exact_source = NULL;
            }
            mpc_clear(dense);
        }
        printf("PASS complex error functions p=%zu\n", selected_precision);
        fflush(stdout);
    }
    if (!precision_choice && !case_choice)
        check_axis_contracts();
    require(executed_cases > 0, "non-empty selected probe");
    mpfr_free_cache();
    printf("PASS complex error functions: %zu assertions\n", assertions);
    return 0;
}
