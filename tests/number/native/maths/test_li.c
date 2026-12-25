/**
 * @file test_li.c
 * @brief Independent widened-reference checks for original-source real logarithmic-integral work.
 *
 * Each reference reconstructs exact fractional and named sources before its own wider logarithm.
 * Two budgets must agree after requested rounding. Near-unit exact rationals test endpoint capture
 * that cannot be recovered by first rounding the original value to the selected display precision.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"

static size_t assertions, precision, selected_case;
static unsigned selected_mode;
static size_t short_accepted, short_attempted;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Li p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected_case, selected_mode, message, errno);
        abort();
    }
}

static void reference(mpfr_ptr output, number_t source, unsigned kind, unsigned distance, size_t extra)
{
    size_t working = precision + extra + distance;
    mpfr_t argument, value;
    mpfr_inits2(working, argument, value, (mpfr_ptr)0);
    if (kind == 1) {
        mpfr_set_ui(argument, 17, MPFR_RNDN);
        mpfr_div_ui(argument, argument, 43, MPFR_RNDN);
    } else if (kind == 2)
        mpfr_const_pi(argument, MPFR_RNDN);
    else if (kind == 3 || kind == 4) {
        mpfr_set_ui_2exp(argument, 1, -(long)distance, MPFR_RNDN);
        if (kind == 4)
            mpfr_neg(argument, argument, MPFR_RNDN);
        mpfr_add_ui(argument, argument, 1, MPFR_RNDN);
    } else
        require(test_num_to_mpfr(source, argument), "original stored source");
    mpfr_log(value, argument, MPFR_RNDN);
    mpfr_eint(value, value, MPFR_RNDN);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(argument, value, (mpfr_ptr)0);
}

static void check(number_t source, unsigned kind, unsigned distance)
{
    if (num_eq(source, NUM_ONE)) {
        errno = 0;
        number_t pole = num_Li(source);
        require(num_is_valid(pole) && num_is_inf(pole) && signbit(num_to_double(pole)) &&
                num_get_prec_bits(pole) == precision, "stored unit pole returns negative infinity");
        num_destroy(&pole);
        return;
    }
    number_t snapshot = num_clone(source);
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    reference(expected, source, kind, distance, 512);
    reference(confirmed, source, kind, distance, 1024);
    require(mpfr_number_p(expected) && mpfr_equal_p(expected, confirmed), "two wider final roundings");
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (selected_mode = 0; selected_mode < 4; ++selected_mode) {
        require(!fesetround(modes[selected_mode]), "set host mode");
        number_t value = num_Li(source);
        require(num_is_valid(value) && test_num_to_mpfr(value, actual), "owning finite result");
        if (!mpfr_equal_p(actual, expected))
            mpfr_fprintf(stderr, "observed=%Ra expected=%Ra\n", actual, expected);
        require(mpfr_equal_p(actual, expected) && num_get_prec_bits(value) == precision,
                "independent rounding and final precision");
        require(num_eq(source, snapshot) && num_get_default_prec_bits() == precision &&
                fegetround() == modes[selected_mode], "source, default and host mode unchanged");
        num_destroy(&value);
    }
    require(!fesetround(saved), "restore host mode");
    if (kind < 3 && precision <= 106) {
        number_t logarithm = num_unary_math_work(source, NUMF_LOG, 128);
        numr_t a = num_real_borrow(source), b = num_real_borrow(logarithm);
        numf_t *owned[2] = {0}, *rounded = NULL;
        const numf_t *x = numr_float_operand(&a, 160, owned);
        const numf_t *t = numr_float_operand(&b, 128, owned + 1);
        require(x && t, "short-path original captures");
        int status = numf_logint_short_work(x, t, precision, &rounded);
        require(status >= 0, "short path accepts or declines normally");
        ++short_attempted;
        if (status > 0) {
            number_t captured = num_float_publish(rounded);
            require(test_num_to_mpfr(captured, actual) && mpfr_equal_p(actual, expected),
                    "accepted short path independently rounded");
            num_destroy(&captured);
            ++short_accepted;
        }
        numf_clear(owned, 2);
        num_destroy(&logarithm);
        mpfr_t argument, expected_log, actual_log;
        mpfr_init2(argument, 512);
        mpfr_inits2(128, expected_log, actual_log, (mpfr_ptr)0);
        if (kind == 1) {
            mpfr_set_ui(argument, 17, MPFR_RNDN);
            mpfr_div_ui(argument, argument, 43, MPFR_RNDN);
        } else if (kind == 2)
            mpfr_const_pi(argument, MPFR_RNDN);
        else
            require(test_num_to_mpfr(source, argument), "short logarithm original source");
        mpfr_log(expected_log, argument, MPFR_RNDN);
        for (unsigned mode = 0; mode < 4; ++mode) {
            numf_t *captured_log = NULL;
            require(!fesetround(modes[mode]), "short logarithm host mode");
            int log_status = numf_log_short_capture(&a, &captured_log);
            require(log_status >= 0, "short logarithm accepts or declines normally");
            if (log_status > 0) {
                number_t value = num_float_publish(captured_log);
                require(test_num_to_mpfr(value, actual_log) && mpfr_equal_p(actual_log, expected_log) &&
                        num_get_prec_bits(value) == 128 && fegetround() == modes[mode],
                        "independently rounded128-bit logarithm capture in every host mode");
                num_destroy(&value);
            }
            numf_t *work = NULL;
            __int128 bound = 0;
            int work_status = numf_log_short_work(&a, &work, &bound);
            require(work_status >= 0, "short logarithm work accepts or declines normally");
            numf_log_grid_t grid;
            int grid_status = numf_log_short_grid(&a, &grid);
            require(grid_status == work_status, "word and owner work use the same bounded engine");
            if (work_status > 0) {
                mpfr_t exact_work, actual_work, error, radius;
                mpfr_inits2(512, exact_work, actual_work, error, radius, (mpfr_ptr)0);
                number_t value = num_float_publish(work);
                require(bound >= -200 && bound <= -100 && test_num_to_mpfr(value, actual_work),
                        "export independently enclosed short logarithm work");
                mpfr_log(exact_work, argument, MPFR_RNDN);
                mpfr_sub(error, actual_work, exact_work, MPFR_RNDA);
                mpfr_set_ui_2exp(radius, 1, (mpfr_exp_t)bound, MPFR_RNDN);
                require(mpfr_cmpabs(error, radius) < 0 && fegetround() == modes[mode],
                        "two-word logarithm work fits its independent absolute radius");
                numf_t *copied = numf_from_words(grid.words, grid.count, grid.scale, grid.negative, 192);
                number_t record = copied ? num_float_publish(copied) : (number_t){0};
                require(num_is_valid(record) && grid.radius == bound &&
                        test_num_to_mpfr(record, error) && mpfr_equal_p(error, actual_work),
                        "copied word record owns every bit of the same enclosed logarithm work");
                num_destroy(&record);
                num_destroy(&value);
                mpfr_clears(exact_work, actual_work, error, radius, (mpfr_ptr)0);
            }
        }
        require(!fesetround(saved), "restore short logarithm host mode");
        mpfr_clears(argument, expected_log, actual_log, (mpfr_ptr)0);
    }
    num_destroy(&snapshot);
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
}

int main(void)
{
    const char *chosen = getenv("NUMBER_LI_PRECISION"), *selected = getenv("NUMBER_LI_CASE");
    precision = chosen ? strtoul(chosen, NULL, 10) : 53;
    require(!num_set_default_prec_bits(precision), "requested precision");
    const double inputs[] = {.125, .5, .75, 1.25, 1.5, 2, 3, 10, 100, 1e-100, 1e100,
                            .999, 1.001, .99999, 1.00001};
    size_t count = sizeof(inputs) / sizeof(*inputs);
    for (selected_case = 0; selected_case < count + 2; ++selected_case) {
        if (selected && selected_case != strtoul(selected, NULL, 10))
            continue;
        unsigned kind = selected_case < count ? 0 : (unsigned)(selected_case - count) + 1;
        number_t source = kind == 1 ? num_create_from_frac(17, 43) :
                           kind == 2 ? num_clone(NUM_PI) : num_create_from_double(inputs[selected_case]);
        require(num_is_valid(source), "original source");
        check(source, kind, 0);
        num_destroy(&source);
    }
    const unsigned distances[] = {5, 137, 1024};
    for (unsigned index = 0; index < sizeof(distances) / sizeof(*distances); ++index) {
        number_t base = num_create_from_long(2), denominator = num_pow_int(base, distances[index]);
        for (unsigned below = 0; below < 2; ++below) {
            selected_case = 100 + 2 * index + below;
            if (selected && selected_case != strtoul(selected, NULL, 10))
                continue;
            number_t numerator = below ? num_sub(denominator, NUM_ONE) : num_add(denominator, NUM_ONE);
            number_t source = num_div(numerator, denominator);
            require(num_is_valid(source) && num_is_exact(source), "exact near-unit fraction");
            check(source, below ? 4 : 3, distances[index]);
            num_destroy(&source);
            num_destroy(&numerator);
        }
        num_destroy(&denominator);
        num_destroy(&base);
    }
    const char *random_choice = getenv("NUMBER_LI_RANDOM");
    size_t random_count = random_choice ? strtoul(random_choice, NULL, 10) : 0;
    require(random_count <= 10000, "bounded full-width sweep");
    uint64_t stream = UINT64_C(0x94d049bb133111eb);
    mpfr_t generated;
    mpfr_init2(generated, precision);
    const long exponents[] = {-1400, -256, -16, -4, 0, 1, 4, 10, 20, 256, 1400};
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
        mpfr_mul_2si(generated, generated,
                exponents[index % (sizeof(exponents) / sizeof(*exponents))] - mpfr_get_exp(generated), MPFR_RNDN);
        number_t source = test_num_from_mpfr(generated);
        require(num_is_valid(source), "full-width original source");
        check(source, 0, 0);
        num_destroy(&source);
    }
    if (getenv("NUMBER_LI_BOUNDARIES")) {
        require(precision == 53 || precision == 106, "short boundary precision");
        mpfr_t anchor;
        mpfr_init2(anchor, precision + 256);
        for (unsigned row = 0; row < 225; ++row) {
            int exponent = (int)(row / 16) - 4;
            for (unsigned negative = 0; negative < 2; ++negative) {
                for (unsigned side = 0; side < 4; ++side) {
                    selected_case = 20000 + row * 8 + negative * 4 + side;
                    if (row == 224 && side)
                        continue;
                    mpfr_set_ui_2exp(anchor, 2 * (16 + row % 16) + (side ? 1 : 0), exponent - 5, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(anchor, anchor, MPFR_RNDN);
                    mpfr_exp(generated, anchor, MPFR_RNDN);
                    if (side == 2)
                        mpfr_nextabove(generated);
                    else if (side == 3)
                        mpfr_nextbelow(generated);
                    number_t source = test_num_from_mpfr(generated);
                    require(num_is_valid(source), "logarithmic anchor or midpoint neighbour");
                    check(source, 0, 0);
                    num_destroy(&source);
                }
            }
        }
        mpfr_clear(anchor);
    }
    mpfr_clear(generated);
    errno = 0;
    number_t pole = num_Li(NUM_ONE);
    require(num_is_valid(pole) && num_is_inf(pole) && signbit(num_to_double(pole)) &&
            num_get_prec_bits(pole) == precision, "unit pole returns negative infinity");
    num_destroy(&pole);
    number_t zero = num_Li(NUM_ZERO);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    require(num_is_valid(zero) && test_num_to_mpfr(zero, actual) && mpfr_zero_p(actual) &&
            mpfr_signbit(actual) && num_get_prec_bits(zero) == precision, "negative-zero real limit");
    num_destroy(&zero);
    mpfr_clear(actual);
    mpfr_free_cache();
    printf("PASS %zu real Li assertions p=%zu; short path %zu/%zu accepted\n",
            assertions, precision, short_accepted, short_attempted);
    return 0;
}
