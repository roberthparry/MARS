/**
 * @file test_error_inverse.c
 * @brief Independent bracketed-MPFR checks for an native public inverse-error family.
 *
 * Reference Newton steps remain inside an independently maintained monotone bracket; early global
 * steps fall back to bisection. Two separately restarted wider references must agree after requested
 * rounding. They supply no seed, coefficient or numerical digits to the native implementation.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

#include "test_numeric_reference.h"
#define MARS_ERROR_INVERSE_REFERENCE_ACCESS
#include "error_inverse_reference.h"

static size_t assertions, selected_precision, selected_case, executed_cases, short_acceptances, short_attempts;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL inverse-error functions p=%zu case=%zu: %s errno=%d\n",
                selected_precision, selected_case, message, errno);
        abort();
    }
}


typedef struct {
    numr_t source;
    size_t precision;
    bool complement;
    unsigned attempts;
} inverse_request_t;

static void *native_inverse(void *context)
{
    inverse_request_t *request = context;
    size_t extra = 80;
    for (unsigned attempt = 0; attempt < 16; ++attempt) {
        size_t working = request->precision + extra;
        if (working > 65500) {
            errno = ERANGE;
            return NULL;
        }
        numf_t *owned = NULL, *result = NULL;
        const numf_t *input = numr_float_operand(&request->source, working, &owned);
        int status = input ? numf_error_inverse_work(input, request->complement, true,
                                                           working, request->precision, &result) : -1;
        numf_free(owned);
        ++request->attempts;
        if (getenv("NUMBER2_ERROR_INVERSE_TRACE"))
            printf("TRACE inverse p=%zu case=%zu working=%zu status=%d errno=%d\n",
                   request->precision, selected_case, working, status, errno);
        if (status < 0)
            return NULL;
        if (status > 0) {
            if (!numf_escape(&result)) {
                numf_free(result);
                return NULL;
            }
            return result;
        }
        extra *= 2;
    }
    errno = ERANGE;
    return NULL;
}

static void check_case(const char *text, bool complement)
{
    ++executed_cases;
    require(!num2_set_default_prec_bits(selected_precision), "set selected precision");
    mpfr_t input, expected, confirmed, actual;
    mpfr_inits2(selected_precision, input, expected, confirmed, actual, (mpfr_ptr)0);
    require(!mpfr_set_str(input, text, 10, MPFR_RNDN), "parse independent input");
    number2_t source = test_num2_from_mpfr(input), snapshot = num2_clone(source);
    require(num2_is_valid(source) && num2_is_valid(snapshot), "capture original dyadic");
    require(error_inverse_reference(expected, input, complement, 512) &&
            error_inverse_reference(confirmed, input, complement, 1024) && mpfr_equal_p(expected, confirmed),
            "two independent wider bracketed reference roundings");
    int saved = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host rounding mode");
        if (selected_precision <= 106) {
            numr_t real = num2_real_borrow(source);
            numf_t *owned = NULL, *short_result = NULL;
            const numf_t *captured = numr_float_operand(&real, selected_precision, &owned);
            int status = captured ? numf_error_inverse_short(captured, complement,
                                                                        selected_precision, &short_result) : -1;
            ++short_attempts;
            require(status >= 0, "short native attempt");
            if (status > 0) {
                ++short_acceptances;
                number2_t short_owner = num2_float_publish(short_result);
                require(num2_is_valid(short_owner) && test_num2_to_mpfr(short_owner, actual) &&
                        mpfr_equal_p(actual, expected), "short accepted rounding independently verified");
                num2_destroy(&short_owner);
            }
            numf_free(owned);
        }
        inverse_request_t request = {num2_real_borrow(source), selected_precision, complement, 0};
        number2_t result = num2_float_publish(numf_workspace_run(native_inverse, &request));
        require(num2_is_valid(result) && test_num2_to_mpfr(result, actual), "native inverse owner");
        if (!mpfr_equal_p(actual, expected))
            mpfr_fprintf(stderr, "native=%Ra expected=%Ra input=%Ra host_mode=%u\n", actual, expected, input, mode);
        require(mpfr_equal_p(actual, expected) &&
                (!mpfr_zero_p(expected) || (mpfr_signbit(actual) != 0) == (mpfr_signbit(expected) != 0)),
                "independent final rounding and zero sign");
        require(num2_get_prec_bits(result) == selected_precision && num2_eq(source, snapshot) &&
                num2_get_default_prec_bits() == selected_precision && fegetround() == modes[mode],
                "unchanged source/default/mode and requested precision");
        num2_destroy(&result);
        result = complement ? num2_erfcinv(source) : num2_erfinv(source);
        require(num2_is_valid(result) && test_num2_to_mpfr(result, actual) && mpfr_equal_p(actual, expected),
                "owning coordinator agrees with independent reference");
        num2_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    num2_destroy(&source);
    num2_destroy(&snapshot);
    mpfr_clears(input, expected, confirmed, actual, (mpfr_ptr)0);
}

static void check_reference_source(mpfr_srcptr input, bool complement)
{
    char *text = NULL;
    require(mpfr_asprintf(&text, "%.*Re", (int)(selected_precision * .3010299956639812) + 16, input) > 0,
            "encode exact full-width fixture");
    check_case(text, complement);
    mpfr_free_str(text);
}

/* Exact and ordinary endpoint sources produce independent signed infinities at the original budget. */
static void check_contract(void)
{
    ++executed_cases;
    selected_case = 5000;
    require(!num2_set_default_prec_bits(selected_precision), "contract precision");
    for (unsigned complement = 0; complement < 2; ++complement) {
        errno = 0;
        number2_t invalid = complement ? num2_erfcinv((number2_t){0}) : num2_erfinv((number2_t){0});
        require(!num2_is_valid(invalid) && errno == EINVAL, "invalid source fails without a result");
        num2_destroy(&invalid);
        for (unsigned endpoint = 0; endpoint < 2; ++endpoint) {
            for (unsigned ordinary = 0; ordinary < 2; ++ordinary) {
                number2_t source = ordinary ? num2_create_from_double(complement ? endpoint ? 2 : 0 :
                                                                                   endpoint ? 1 : -1) :
                    num2_clone(complement ? endpoint ? NUM2_TWO : NUM2_ZERO : endpoint ? NUM2_ONE : NUM2_NEG_ONE);
                number2_t copy = num2_clone(source);
                errno = 0;
                number2_t result = complement ? num2_erfcinv(source) : num2_erfinv(source);
                require(num2_is_valid(result) && num2_is_inf(result) &&
                        !!signbit(num2_to_double(result)) == (complement ? endpoint != 0 : endpoint == 0) &&
                        num2_get_prec_bits(result) == selected_precision && num2_eq(source, copy),
                        "signed endpoint infinity retains precision and leaves its source unchanged");
                num2_destroy(&result);
                num2_destroy(&source);
                num2_destroy(&copy);
            }
        }
    }
}

static void check_native_tail_enclosures(void)
{
    int saved = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    mpfr_t source, expected, confirmed, actual, difference, bound;
    mpfr_inits2(512, source, expected, confirmed, actual, difference, bound, (mpfr_ptr)0);
    mpfr_set_prec(confirmed, 1024);
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "native tail host mode");
        for (unsigned index = 0; index <= 760; ++index) {
            long double point = 5 + (long double)index / 8;
            long double value, radius;
            require(numf_error_complement_native(point, &value, &radius), "native complementary radius");
            mpfr_set_ld(source, point, MPFR_RNDN);
            mpfr_erfc(expected, source, MPFR_RNDN);
            mpfr_erfc(confirmed, source, MPFR_RNDN);
            mpfr_set(actual, confirmed, MPFR_RNDN);
            require(mpfr_equal_p(actual, expected), "two wider complementary references");
            mpfr_set_ld(actual, value, MPFR_RNDN);
            mpfr_sub(difference, actual, expected, MPFR_RNDN);
            mpfr_abs(difference, difference, MPFR_RNDN);
            mpfr_set_ld(bound, radius, MPFR_RNDN);
            require(mpfr_cmp(difference, bound) <= 0, "independent native working tail enclosure");
        }
    }
    require(!fesetround(saved), "restore tail host mode");
    mpfr_clears(source, expected, confirmed, actual, difference, bound, (mpfr_ptr)0);
}

int main(void)
{
    static const size_t precisions[] = {53, 64, 65, 106, 107, 128, 256, 512, 1024, 4096, 6656};
    static const struct {
        const char *input;
        bool complement;
    } cases[] = {{"0", false}, {"-0", false}, {"0.125", false}, {"-0.125", false},
                 {"0.5", false}, {"-0.5", false}, {"0.9", false}, {"-0.9", false},
                 {"0.9999999999999999", false}, {"-0.9999999999999999", false},
                 {"1e-30", false}, {"1e-1000", false}, {"0.01", true}, {"0.125", true},
                 {"0.5", true}, {"0.875", true}, {"1", true}, {"1.5", true}, {"1.99", true},
                 {"1.999999999999", true}, {"1e-30", true}, {"1e-100", true}, {"1e-1000", true}};
    const char *precision_choice = getenv("NUMBER2_ERROR_INVERSE_PRECISION");
    const char *case_choice = getenv("NUMBER2_ERROR_INVERSE_CASE");
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        selected_precision = precisions[p];
        if (precision_choice && strtoul(precision_choice, NULL, 10) != selected_precision)
            continue;
        for (unsigned index = 0; index < sizeof(cases) / sizeof(*cases); ++index) {
            selected_case = index;
            if (case_choice && strtoul(case_choice, NULL, 10) != selected_case)
                continue;
            check_case(cases[index].input, cases[index].complement);
        }
        if (selected_precision <= 106 && !case_choice && getenv("NUMBER2_ERROR_INVERSE_RANDOM")) {
            uint64_t state = UINT64_C(0xbd54c89129fac7e3);
            mpfr_t random, low;
            mpfr_inits2(selected_precision + 64, random, low, (mpfr_ptr)0);
            for (unsigned index = 0; index < 256; ++index) {
                mpfr_set_prec(random, selected_precision + 64);
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                mpfr_set_uj(random, state, MPFR_RNDN);
                mpfr_div_2ui(random, random, 64, MPFR_RNDN);
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                mpfr_set_uj(low, state, MPFR_RNDN);
                mpfr_div_2ui(low, low, 128, MPFR_RNDN);
                mpfr_add(random, random, low, MPFR_RNDN);
                mpfr_prec_round(random, selected_precision, MPFR_RNDN);
                bool complement = (index & 2) != 0;
                if (complement)
                    mpfr_mul_2ui(random, random, 1, MPFR_RNDN);
                else if (index & 1)
                    mpfr_neg(random, random, MPFR_RNDN);
                selected_case = 1000 + index;
                check_reference_source(random, complement);
            }
            mpfr_set_prec(random, selected_precision);
            for (unsigned row = 1; row < 15; ++row) {
                mpfr_set_ui(random, row, MPFR_RNDN);
                mpfr_div_2ui(random, random, 4, MPFR_RNDN);
                selected_case = 1800 + 2 * row;
                check_reference_source(random, false);
                mpfr_ui_sub(random, 1, random, MPFR_RNDN);
                ++selected_case;
                check_reference_source(random, true);
            }
            for (unsigned row = 0; row < 14; ++row)
                for (unsigned side = 0; side < 3; ++side) {
                    mpfr_set_ui(random, 2 * row + 1, MPFR_RNDN);
                    mpfr_div_2ui(random, random, 5, MPFR_RNDN);
                    if (side == 0)
                        mpfr_nextbelow(random);
                    else if (side == 2)
                        mpfr_nextabove(random);
                    selected_case = 2000 + 3 * row + side;
                    check_reference_source(random, false);
                }
            if (getenv("NUMBER2_ERROR_INVERSE_WIDE_TAIL")) {
                static const unsigned exponents[] = {40, 48, 53, 64, 100, 300, 1000, 3322};
                for (unsigned index = 0; index < 32; ++index) {
                    mpfr_set_prec(random, selected_precision + 64);
                    state ^= state << 13;
                    state ^= state >> 7;
                    state ^= state << 17;
                    mpfr_set_uj(random, state, MPFR_RNDN);
                    mpfr_div_2ui(random, random, 64, MPFR_RNDN);
                    state ^= state << 13;
                    state ^= state >> 7;
                    state ^= state << 17;
                    mpfr_set_uj(low, state, MPFR_RNDN);
                    mpfr_div_2ui(low, low, 128, MPFR_RNDN);
                    mpfr_add(random, random, low, MPFR_RNDN);
                    mpfr_add_ui(random, random, 1, MPFR_RNDN);
                    unsigned exponent = exponents[index % 8];
                    mpfr_div_2ui(random, random, exponent, MPFR_RNDN);
                    mpfr_prec_round(random, selected_precision, MPFR_RNDN);
                    selected_case = 4000 + 2 * index;
                    check_reference_source(random, true);
                    if (exponent + 8 < selected_precision) {
                        mpfr_ui_sub(random, 1, random, MPFR_RNDN);
                        ++selected_case;
                        check_reference_source(random, false);
                    }
                }
            }
            mpfr_clears(random, low, (mpfr_ptr)0);
            for (unsigned index = 0; selected_precision == 53 && index < 128; ++index) {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                double mantissa = 1 + ldexp((double)(state >> 12), -52);
                double input = ldexp(mantissa, -50 - (int)(state % 950));
                char text[64];
                snprintf(text, sizeof(text), "%.17g", input);
                selected_case = 3000 + index;
                check_case(text, true);
            }
            if (getenv("NUMBER2_ERROR_INVERSE_TAIL_BOUNDS"))
                check_native_tail_enclosures();
        }
        if (!case_choice || strtoul(case_choice, NULL, 10) == 5000)
            check_contract();
        printf("PASS inverse-error functions p=%zu\n", selected_precision);
        fflush(stdout);
    }
    require(executed_cases > 0, "non-empty selected probe");
    mpfr_free_cache();
    printf("PASS inverse-error functions: %zu assertions; short intervals %zu/%zu accepted\n",
           assertions, short_acceptances, short_attempts);
    return 0;
}
