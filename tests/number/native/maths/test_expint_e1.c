/**
 * @file test_expint_e1.c
 * @brief Independent real E1 and absolute-work-radius checks for the isolated native prototype.
 *
 * Two wider MPFR evaluations must agree after requested rounding. Exact fractions and named sources
 * regenerate before reference evaluation; finite dyadics retain their stored bits. All host modes,
 * precision, immutable input and ownership behaviour are checked without memory instrumentation.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"

static size_t assertions, precision, selected_case;
static unsigned selected_mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL real E1 p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected_case, selected_mode, message, errno);
        abort();
    }
}

static void source_value(mpfr_ptr output, number_t original, unsigned kind)
{
    if (kind == 1) {
        mpfr_set_ui(output, 17, MPFR_RNDN);
        mpfr_div_ui(output, output, 43, MPFR_RNDN);
    } else if (kind == 2)
        mpfr_const_pi(output, MPFR_RNDN);
    else if (kind == 3) {
        mpfr_set_si(output, -17, MPFR_RNDN);
        mpfr_div_ui(output, output, 43, MPFR_RNDN);
    } else if (kind == 4) {
        mpfr_const_pi(output, MPFR_RNDN);
        mpfr_div_2ui(output, output, 1, MPFR_RNDN);
        mpfr_neg(output, output, MPFR_RNDN);
    }
    else
        require(test_num_to_mpfr(original, output), "original stored input bits");
}

static void reference(mpfr_ptr output, number_t original, unsigned kind, size_t working)
{
    mpfr_t source, value;
    mpfr_inits2(working, source, value, (mpfr_ptr)0);
    source_value(source, original, kind);
    mpfr_neg(source, source, MPFR_RNDN);
    mpfr_eint(value, source, MPFR_RNDN);
    mpfr_neg(value, value, MPFR_RNDN);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(source, value, (mpfr_ptr)0);
}

static void check(number_t source, unsigned kind)
{
    number_t snapshot = num_clone(source);
    mpfr_t expected, confirmed, actual, wide, difference, radius;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_inits2(precision + 256, wide, difference, radius, (mpfr_ptr)0);
    reference(expected, source, kind, precision + 512);
    reference(confirmed, source, kind, precision + 1024);
    require(mpfr_equal_p(expected, confirmed), "two wider reference roundings");
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (selected_mode = 0; selected_mode < 4; ++selected_mode) {
        require(!fesetround(modes[selected_mode]), "set host mode");
        number_t result = num_E1(source);
        require(num_is_valid(result) && test_num_to_mpfr(result, actual), "owning finite result");
        if (!mpfr_equal_p(actual, expected))
            mpfr_fprintf(stderr, "observed=%Ra expected=%Ra\n", actual, expected);
        require(mpfr_equal_p(actual, expected) && num_get_prec_bits(result) == precision,
                "independent final rounding and precision");
        require(num_eq(source, snapshot) && fegetround() == modes[selected_mode] &&
                num_get_default_prec_bits() == precision, "unchanged source, mode and default");
        num_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    numr_t real = num_real_borrow(source);
    numf_t *owned = NULL, *work = NULL;
    size_t working = precision + 128;
    const numf_t *capture = numr_float_operand(&real, working + 32, &owned);
    __int128 error = 0;
    numf_t *mapped = capture ? numf_scaled(capture, 0, true, working + 32) : NULL;
    int status = mapped ? numf_expint_work(mapped, working, &work, &error) : -1;
    numf_free(mapped);
    if (status > 0) {
        work = numf_scaled_take(work, 0, true);
        if (!work)
            status = -1;
    }
    require(capture && status == 1, "native raw work");
    numf_free(owned);
    number_t exposed = num_float_publish(work);
    mpfr_set_prec(actual, precision + 256);
    reference(wide, source, kind, precision + 1024);
    require(num_is_valid(exposed) && test_num_to_mpfr(exposed, actual), "expose raw native work");
    mpfr_sub(difference, actual, wide, MPFR_RNDN);
    mpfr_abs(difference, difference, MPFR_RNDN);
    require(error >= LONG_MIN && error <= LONG_MAX, "absolute radius exponent");
    mpfr_set_ui_2exp(radius, 1, (long)error, MPFR_RNDU);
    require(mpfr_lessequal_p(difference, radius), "independent absolute work radius");
    num_destroy(&exposed);
    num_destroy(&snapshot);
    mpfr_clears(expected, confirmed, actual, wide, difference, radius, (mpfr_ptr)0);
}

int main(void)
{
    const char *chosen = getenv("NUMBER_E1_PRECISION"), *case_choice = getenv("NUMBER_E1_CASE");
    precision = chosen ? strtoul(chosen, NULL, 10) : 53;
    require(!num_set_default_prec_bits(precision), "set requested precision");
    static const double inputs[] = {.125, .5, 1, 2, 5, 10, 20, 100, 1000, .37250741078136663446, 1e-100,
        -.125, -.5, -1, -2, -10, -100, -1000, -1e-100, .0625, .03125, 1024};
    for (selected_case = 0; selected_case < sizeof(inputs) / sizeof(*inputs) + 4; ++selected_case) {
        if (case_choice && strtoul(case_choice, NULL, 10) != selected_case)
            continue;
        unsigned kind = selected_case < sizeof(inputs) / sizeof(*inputs) ? 0 :
                        selected_case - sizeof(inputs) / sizeof(*inputs) + 1;
        number_t source = kind == 1 ? num_create_from_frac(17, 43) :
                           kind == 2 ? num_clone(NUM_PI) :
                           kind == 3 ? num_create_from_frac(-17, 43) :
                           kind == 4 ? num_clone(NUM_NEG_PI_2) : num_create_from_double(inputs[selected_case]);
        require(num_is_valid(source), "original source");
        check(source, kind);
        num_destroy(&source);
    }
    const char *random_choice = getenv("NUMBER_E1_RANDOM");
    size_t random_count = random_choice ? strtoul(random_choice, NULL, 10) : 0;
    require(random_count <= 10000, "bounded full-width sweep");
    uint64_t stream = UINT64_C(0x94d049bb133111eb);
    mpfr_t generated;
    mpfr_init2(generated, precision);
    for (size_t index = 0; index < random_count; ++index) {
        selected_case = 1000 + index;
        mpfr_set_zero(generated, 1);
        for (size_t word = 0; word < (precision + 63) / 64; ++word) {
            stream ^= stream >> 12;
            stream ^= stream << 25;
            stream ^= stream >> 27;
            mpfr_mul_2ui(generated, generated, 64, MPFR_RNDN);
            mpfr_add_ui(generated, generated, stream * UINT64_C(0x2545f4914f6cdd1d), MPFR_RNDN);
        }
        long exponent = getenv("NUMBER_E1_RANDOM_LARGE") ? 7 + (long)(index % 4) : (long)(index % 9) - 4;
        mpfr_mul_2si(generated, generated, exponent - mpfr_get_exp(generated), MPFR_RNDN);
        number_t source = test_num_from_mpfr(generated);
        require(num_is_valid(source), "full-width original source");
        check(source, 0);
        num_destroy(&source);
    }
    if (getenv("NUMBER_E1_BOUNDARIES")) {
        require(precision == 53 || precision == 106, "short boundary target budget");
        for (unsigned row = 0; row < 225; ++row) {
            int exponent = (int)(row / 16) - 4;
            for (unsigned side = 0; side < 4; ++side) {
                selected_case = 20000 + 4 * row + side;
                unsigned numerator = 2 * (16 + row % 16) + (side ? 1 : 0);
                mpfr_set_ui_2exp(generated, numerator, exponent - 5, MPFR_RNDN);
                if (row == 224 && side)
                    continue;
                if (side == 2)
                    mpfr_nextabove(generated);
                else if (side == 3)
                    mpfr_nextbelow(generated);
                number_t source = test_num_from_mpfr(generated);
                require(num_is_valid(source), "exact anchor/midpoint-neighbour source");
                check(source, 0);
                num_destroy(&source);
            }
        }
    }
    errno = 0;
    number_t invalid = num_E1((number_t){0});
    require(!num_is_valid(invalid) && errno == EINVAL, "reject invalid public source");
    num_destroy(&invalid);
    for (unsigned negative = 0; negative < 2; ++negative) {
        number_t zero = num_create_from_double(negative ? -0.0 : 0.0), snapshot = num_clone(zero);
        errno = 0;
        number_t result = num_E1(zero);
        require(num_is_valid(result) && num_is_inf(result) && !signbit(num_to_double(result)) &&
                num_get_prec_bits(result) == precision && num_eq(zero, snapshot),
                "either zero pole returns positive infinity at the original precision");
        num_destroy(&result);
        num_destroy(&snapshot);
        num_destroy(&zero);
    }
    mpfr_clear(generated);
    mpfr_free_cache();
    printf("PASS %zu real E1 assertions p=%zu\n", assertions, precision);
    return 0;
}
