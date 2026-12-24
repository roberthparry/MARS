/**
 * @file test_error.c
 * @brief Independent public real error-function and finite-work enclosure regression grid.
 *
 * MPFR supplies reference values only. Each work approximation must lie within its proposed radius
 * before the ordinary integer endpoint mechanism may accept a final owner. Source captures remain
 * immutable; ambiguous or cancelled results recapture them with additional working bits.
 * This developer programme is not linked into the numerical archive or ordinary test catalogue.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"

static size_t assertions, selected_precision, executed_cases;
static double selected_input;
static bool selected_complement;
static mpfr_srcptr exact_source;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL real error functions p=%zu x=%.17g complement=%d: %s errno=%d\n",
                selected_precision, selected_input, selected_complement, message, errno);
        abort();
    }
}

typedef struct {
    const numf_t *source;
    size_t working;
    bool complement;
    __int128 error;
} work_request_t;

static void *evaluate(void *context)
{
    work_request_t *request = context;
    numf_t *result = numf_error_work(request->source, request->complement, request->working,
                                           selected_precision, &request->error);
    if (result && !numf_escape(&result)) {
        numf_free(result);
        result = NULL;
    }
    return result;
}

static void check_case(void)
{
    ++executed_cases;
    size_t precision = selected_precision;
    require(!num2_set_default_prec_bits(precision), "set source precision");
    number2_t source = exact_source ? test_num2_from_mpfr(exact_source) : num2_create_from_double(selected_input);
    number2_t snapshot = num2_clone(source);
    require(num2_is_valid(source) && num2_is_valid(snapshot), "capture source");
    numr_t real = num2_real_borrow(source);
    numf_t *owned = NULL;
    const numf_t *finite = numr_float_operand(&real, precision, &owned);
    require(finite && !owned, "borrow original finite value");
    mpfr_t input, expected, reference, actual, difference, radius;
    mpfr_init2(input, precision);
    mpfr_init2(expected, precision);
    mpfr_inits2(precision + 256, reference, actual, difference, radius, (mpfr_ptr)0);
    require(test_num2_to_mpfr(source, input), "export original dyadic");
    if (selected_complement)
        mpfr_erfc(expected, input, MPFR_RNDN);
    else
        mpfr_erf(expected, input, MPFR_RNDN);
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host rounding mode");
        number2_t result = (selected_complement ? num2_erfc(source) : num2_erf(source));
        require(num2_is_valid(result) && test_num2_to_mpfr(result, actual) && mpfr_equal_p(actual, expected),
                "owning candidate rounding in every host mode");
        require(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                "unchanged host mode and precision");
        num2_destroy(&result);
    }
    require(!fesetround(saved_mode), "restore host mode");
    const char *extra_selection = getenv("NUMBER2_ERROR_EXTRA");
    size_t extra = extra_selection ? (size_t)strtoull(extra_selection, NULL, 10) : 80;
    bool accepted = false;
    for (unsigned retry = 0; retry < 12; ++retry) {
        size_t working = precision + extra;
        work_request_t request = {finite, working, selected_complement, 0};
        numf_t *approximation = numf_workspace_run(evaluate, &request);
        require(approximation != NULL, "native work owner");
        number2_t exposed = num2_float_publish(approximation);
        require(num2_is_valid(exposed), "expose work owner");
        mpfr_set_prec(reference, working + 256);
        mpfr_set_prec(actual, working + 256);
        mpfr_set_prec(difference, working + 256);
        mpfr_set_prec(radius, working + 256);
        if (selected_complement)
            mpfr_erfc(reference, input, MPFR_RNDN);
        else
            mpfr_erf(reference, input, MPFR_RNDN);
        require(test_num2_to_mpfr(exposed, actual), "export work digits");
        mpfr_sub(difference, actual, reference, MPFR_RNDN);
        mpfr_abs(difference, difference, MPFR_RNDN);
        numf_t *rounded = NULL;
        int status;
        if (request.error == INT64_MIN) {
            require(mpfr_zero_p(difference), "structural exact result");
            rounded = numf_with_precision(approximation, precision);
            status = rounded ? 1 : -1;
        } else {
            require(request.error >= LONG_MIN && request.error <= LONG_MAX, "reference radius exponent");
            mpfr_set_ui_2exp(radius, 1, (long)request.error, MPFR_RNDU);
            require(mpfr_lessequal_p(difference, radius), "proposed absolute error enclosure");
            __int128 top = numf_top(approximation);
            __int128 allowance = request.error - top + working;
            status = top == INT64_MIN || allowance > UINT_MAX ? 0 :
                     numf_round_relative(approximation, allowance < 0 ? 0 : (unsigned)allowance,
                                          precision, &rounded);
        }
        if (getenv("NUMBER2_ERROR_TRACE"))
            printf("TRACE p=%zu x=%.17g complement=%d working=%zu error=%lld status=%d\n",
                   precision, selected_input, selected_complement, working, (long long)request.error, status);
        num2_destroy(&exposed);
        require(status >= 0, "final endpoint decision");
        if (status > 0) {
            number2_t result = num2_float_publish(rounded);
            require(num2_is_valid(result) && test_num2_to_mpfr(result, actual), "independent final owner");
            require(mpfr_equal_p(actual, expected), "independent final rounding");
            require(!mpfr_zero_p(expected) || mpfr_signbit(actual) == mpfr_signbit(expected), "zero sign");
            require(num2_get_effective_prec_bits(result) == precision, "requested final precision");
            num2_destroy(&result);
            accepted = true;
            break;
        }
        extra *= 2;
    }
    require(accepted && num2_eq(source, snapshot), "converged without source mutation");
    num2_destroy(&snapshot);
    num2_destroy(&source);
    mpfr_clears(input, expected, reference, actual, difference, radius, (mpfr_ptr)0);
}

static void check_original_sources(void)
{
    const size_t precisions[] = {53, 106, 256, 1024};
    size_t saved = num2_get_default_prec_bits();
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        selected_precision = precisions[p];
        require(!num2_set_default_prec_bits(selected_precision), "set exact/named precision");
        number2_t sources[] = {NUM2_PI, num2_create_from_frac(17, 43), num2_create_from_frac(-17, 43)};
        mpfr_t input, wide, expected, confirmed, actual;
        mpfr_inits2(selected_precision, expected, confirmed, actual, (mpfr_ptr)0);
        mpfr_inits2(selected_precision + 1024, input, wide, (mpfr_ptr)0);
        for (unsigned index = 0; index < sizeof(sources) / sizeof(*sources); ++index) {
            number2_t snapshot = num2_clone(sources[index]);
            require(num2_is_valid(sources[index]) && num2_is_valid(snapshot), "retain original exact/named source");
            for (unsigned complement = 0; complement < 2; ++complement) {
                ++executed_cases;
                for (unsigned pass = 0; pass < 2; ++pass) {
                    mpfr_set_prec(input, selected_precision + (pass ? 1024 : 512));
                    mpfr_set_prec(wide, mpfr_get_prec(input));
                    if (!index)
                        mpfr_const_pi(input, MPFR_RNDN);
                    else {
                        mpfr_set_si(input, index == 1 ? 17 : -17, MPFR_RNDN);
                        mpfr_div_ui(input, input, 43, MPFR_RNDN);
                    }
                    if (complement)
                        mpfr_erfc(wide, input, MPFR_RNDN);
                    else
                        mpfr_erf(wide, input, MPFR_RNDN);
                    mpfr_set(pass ? confirmed : expected, wide, MPFR_RNDN);
                }
                require(mpfr_equal_p(expected, confirmed), "two wider original-source reference roundings");
                number2_t result = complement ? num2_erfc(sources[index]) : num2_erf(sources[index]);
                require(num2_is_valid(result) && test_num2_to_mpfr(result, actual) && mpfr_equal_p(actual, expected),
                        "public exact/named result");
                require(num2_get_prec_bits(result) == selected_precision &&
                        num2_get_default_prec_bits() == selected_precision && num2_eq(sources[index], snapshot),
                        "exact/named precision and source preservation");
                num2_destroy(&result);
            }
            num2_destroy(&snapshot);
            num2_destroy(sources + index);
        }
        mpfr_clears(input, wide, expected, confirmed, actual, (mpfr_ptr)0);
    }
    require(!num2_set_default_prec_bits(saved), "restore exact/named precision");
}

int main(void)
{
    const size_t precisions[] = {1, 7, 32, 53, 64, 65, 106, 107, 128, 256, 512, 1024, 4096, 6656};
    const double inputs[] = {0, -0.0, .125, -.125, 1, -1, 2, -2, 4, -4, 8, -8, 10, -10, 16, -16,
                              32, -32, 1e-100, -1e-100, .375, -.375, .49999999999999994, -.49999999999999994,
                              64, -64, 90.5, -90.5, 128, -128};
    const char *precision_selection = getenv("NUMBER2_ERROR_PRECISION"), *case_selection = getenv("NUMBER2_ERROR_CASE");
    size_t chosen_precision = precision_selection ? (size_t)strtoull(precision_selection, NULL, 10) : SIZE_MAX;
    size_t chosen_case = case_selection ? (size_t)strtoull(case_selection, NULL, 10) : SIZE_MAX;
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        selected_precision = precisions[p];
        if (chosen_precision != SIZE_MAX && chosen_precision != selected_precision)
            continue;
        for (size_t input = 0; input < sizeof(inputs) / sizeof(*inputs); ++input) {
            selected_input = inputs[input];
            for (unsigned complement = 0; complement < 2; ++complement) {
                if (chosen_case != SIZE_MAX && chosen_case != 2 * input + complement)
                    continue;
                selected_complement = complement;
                check_case();
            }
        }
        if (selected_precision == 53) {
            uint64_t state = UINT64_C(0x8f61d0a37b4259ce);
            for (unsigned sample = 0; sample < 256; ++sample) {
                state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                selected_input = ldexp((double)(state >> 11), -54 - (int)(sample % 14));
                if (sample & 1)
                    selected_input = -selected_input;
                for (unsigned complement = 0; complement < 2; ++complement) {
                    if (chosen_case != SIZE_MAX && chosen_case != 1000 + 2 * sample + complement)
                        continue;
                    selected_complement = complement;
                    check_case();
                }
            }
        }
        if (selected_precision == 106 || selected_precision == 256 || selected_precision == 1024) {
            uint64_t state = UINT64_C(0x5a61d03c9e7248bf);
            mpfr_t exact;
            mpfr_init2(exact, selected_precision);
            for (unsigned sample = 0; sample < 256; ++sample) {
                mpfr_set_ui(exact, 0, MPFR_RNDN);
                for (size_t word = 0; word < (selected_precision + 63) / 64; ++word) {
                    state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
                    mpfr_mul_2ui(exact, exact, 64, MPFR_RNDN);
                    mpfr_add_ui(exact, exact, word + 1 == (selected_precision + 63) / 64 ? state | 1 : state,
                                MPFR_RNDN);
                }
                require(!mpfr_set_exp(exact, -1 - (long)(sample % 14)), "full-width source exponent");
                if (sample & 1)
                    mpfr_neg(exact, exact, MPFR_RNDN);
                exact_source = exact;
                selected_input = mpfr_get_d(exact, MPFR_RNDN);
                for (unsigned complement = 0; complement < 2; ++complement) {
                    size_t base = selected_precision == 106 ? 2000 : selected_precision == 256 ? 3000 : 4000;
                    if (chosen_case != SIZE_MAX && chosen_case != base + 2 * sample + complement)
                        continue;
                    selected_complement = complement;
                    check_case();
                }
                exact_source = NULL;
            }
            mpfr_clear(exact);
        }
        for (unsigned sample = 0; sample < 64; ++sample) {
            selected_input = 4 + sample * .4375;
            if (sample & 1)
                selected_input = -selected_input;
            for (unsigned complement = 0; complement < 2; ++complement) {
                if (chosen_case != SIZE_MAX && chosen_case != 5000 + 2 * sample + complement)
                    continue;
                selected_complement = complement;
                check_case();
            }
        }
        printf("PASS real error functions p=%zu\n", selected_precision);
        fflush(stdout);
    }
    if (!precision_selection && !case_selection)
        check_original_sources();
    require(executed_cases > 0, "non-empty selected probe");
    mpfr_free_cache();
    printf("PASS real error functions: %zu assertions\n", assertions);
    return 0;
}
