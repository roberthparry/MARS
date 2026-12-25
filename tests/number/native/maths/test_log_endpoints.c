/**
 * @file test_log_endpoints.c
 * @brief Check original rational distances from logarithmic zeros in scalar and Cartesian calls.
 *
 * Exact fractions approach both sides of one with power-of-two and non-dyadic denominators.
 * Independently widened MPC logarithms retain their original coordinates before component rounding.
 * All host modes, stored source snapshots, selected precision and defaults remain unchanged.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number-t.h"
#include "test_numeric_reference.h"

static size_t assertions, precision;
static unsigned selected_distance, selected_side, selected_form, selected_operation, selected_mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL log endpoint p=%zu distance=%u side=%u form=%u operation=%u mode=%u: %s errno=%d\n",
                precision, selected_distance, selected_side, selected_form, selected_operation,
                selected_mode, message, errno);
        abort();
    }
}

static bool coordinate(number_t source, mpfr_ptr output)
{
    if (num_eq(source, NUM_ZERO)) {
        mpfr_set_d(output, num_to_double(source), MPFR_RNDN);
        return true;
    }
    return test_num_to_mpfr(source, output);
}

static void capture(number_t source, mpc_ptr value)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    require(coordinate(real, mpc_realref(value)) && coordinate(imaginary, mpc_imagref(value)),
            "capture result coordinates");
    num_destroy(&real);
    num_destroy(&imaginary);
}

static void reference(mpc_ptr output, unsigned multiplier, size_t extra)
{
    size_t working = precision + selected_distance + extra;
    mpc_t argument, value;
    mpc_init2(argument, working);
    mpc_init2(value, working);
    mpfr_t denominator, logarithm;
    mpfr_inits2(working, denominator, logarithm, (mpfr_ptr)0);
    mpfr_set_ui_2exp(denominator, multiplier, selected_distance, MPFR_RNDN);
    mpfr_ui_div(mpc_realref(argument), 1, denominator, MPFR_RNDN);
    if (selected_side)
        mpfr_neg(mpc_realref(argument), mpc_realref(argument), MPFR_RNDN);
    mpfr_add_ui(mpc_realref(argument), mpc_realref(argument), 1, MPFR_RNDN);
    if (selected_form == 1 || selected_form >= 3)
        mpfr_neg(mpc_realref(argument), mpc_realref(argument), MPFR_RNDN);
    mpfr_set_zero(mpc_imagref(argument), selected_form == 4 ? -1 : 1);
    mpc_log(value, argument, MPC_RNDNN);
    if (selected_operation) {
        if (selected_operation == 1)
            mpfr_const_log2(logarithm, MPFR_RNDN);
        else {
            mpfr_set_ui(logarithm, 10, MPFR_RNDN);
            mpfr_log(logarithm, logarithm, MPFR_RNDN);
        }
        mpc_div_fr(value, value, logarithm, MPC_RNDNN);
    }
    mpc_set(output, value, MPC_RNDNN);
    mpfr_clears(denominator, logarithm, (mpfr_ptr)0);
    mpc_clear(argument);
    mpc_clear(value);
}

static void circle_reference(mpc_ptr output, unsigned quadrant, bool nearby, size_t extra)
{
    size_t working = precision + extra + 137;
    mpc_t argument, value;
    mpc_init2(argument, working);
    mpc_init2(value, working);
    mpfr_t delta, divisor;
    mpfr_inits2(working, delta, divisor, (mpfr_ptr)0);
    mpfr_set_si(mpc_realref(argument), quadrant & 1 ? -3 : 3, MPFR_RNDN);
    mpfr_div_ui(mpc_realref(argument), mpc_realref(argument), 5, MPFR_RNDN);
    mpfr_set_si(mpc_imagref(argument), quadrant & 2 ? -4 : 4, MPFR_RNDN);
    mpfr_div_ui(mpc_imagref(argument), mpc_imagref(argument), 5, MPFR_RNDN);
    if (nearby) {
        mpfr_set_ui_2exp(delta, 1, -137, MPFR_RNDN);
        mpfr_add(mpc_imagref(argument), mpc_imagref(argument), delta, MPFR_RNDN);
    }
    mpc_log(value, argument, MPC_RNDNN);
    if (!nearby)
        mpfr_set_zero(mpc_realref(value), 1); /* 3^2+4^2=5^2 proves the original rational norm exactly. */
    if (selected_operation == 1 || selected_operation == 2) {
        if (selected_operation == 1)
            mpfr_const_log2(divisor, MPFR_RNDN);
        else {
            mpfr_set_ui(divisor, 10, MPFR_RNDN);
            mpfr_log(divisor, divisor, MPFR_RNDN);
        }
        mpc_div_fr(value, value, divisor, MPC_RNDNN);
    }
    mpc_set(output, value, MPC_RNDNN);
    mpfr_clears(delta, divisor, (mpfr_ptr)0);
    mpc_clear(argument);
    mpc_clear(value);
}

int main(void)
{
    const char *choice = getenv("NUMBER_LOG_ENDPOINT_PRECISION");
    precision = choice ? strtoul(choice, NULL, 10) : 53;
    require(!num_set_default_prec_bits(precision), "requested precision");
    number_t (*const operations[])(number_t) = {num_log, num_log2, num_log10, num_log1p};
    const unsigned distances[] = {5, 137, 1024, 4096};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    for (unsigned multiplier = 1; multiplier <= 3; multiplier += 2) {
        for (unsigned index = 0; index < sizeof(distances) / sizeof(*distances); ++index) {
            selected_distance = distances[index];
            number_t two = num_create_from_long(2), factor = num_create_from_long(multiplier);
            number_t power = num_pow_int(two, selected_distance), denominator = num_mul(power, factor);
            require(num_is_valid(denominator), "exact denominator");
            for (selected_side = 0; selected_side < 2; ++selected_side) {
                number_t numerator = selected_side ? num_sub(denominator, NUM_ONE) :
                                                     num_add(denominator, NUM_ONE);
                number_t positive = num_div(numerator, denominator);
                require(num_is_valid(positive) && num_is_exact(positive), "exact original fraction");
                for (selected_form = 0; selected_form < 5; ++selected_form) {
                    number_t real = selected_form == 1 || selected_form >= 3 ? num_neg(positive) : num_clone(positive);
                    number_t zero = num_create_from_double(selected_form == 4 ? -0.0 : 0.0);
                    number_t source = selected_form < 2 ? num_clone(real) : num_create_from_parts(real, zero);
                    number_t snapshot = num_clone(source);
                    require(num_is_valid(source), "immutable original scalar/Cartesian source");
                    for (selected_operation = 0; selected_operation < 3; ++selected_operation) {
                        reference(expected, multiplier, 512);
                        reference(confirmed, multiplier, 1024);
                        require(!mpc_cmp(expected, confirmed), "two widened final reference roundings");
                        for (selected_mode = 0; selected_mode < 4; ++selected_mode) {
                            require(!fesetround(modes[selected_mode]), "set host mode");
                            number_t result = operations[selected_operation](source);
                            require(num_is_valid(result), "owning logarithm result");
                            capture(result, actual);
                            require(!mpc_cmp(actual, expected) &&
                                    num_get_effective_prec_bits(result) == precision, "component rounding and precision");
                            require(num_eq(source, snapshot) && num_get_default_prec_bits() == precision &&
                                    fegetround() == modes[selected_mode], "unchanged source, default and mode");
                            num_destroy(&result);
                        }
                        require(!fesetround(saved), "restore host mode");
                    }
                    num_destroy(&snapshot);
                    num_destroy(&source);
                    num_destroy(&zero);
                    num_destroy(&real);
                }
                num_destroy(&positive);
                num_destroy(&numerator);
            }
            num_destroy(&denominator);
            num_destroy(&power);
            num_destroy(&factor);
            num_destroy(&two);
        }
    }
    for (unsigned nearby = 0; nearby < 2; ++nearby) {
        for (unsigned quadrant = 0; quadrant < 4; ++quadrant) {
            selected_distance = nearby ? 137 : 0;
            selected_side = quadrant;
            selected_form = 5 + nearby;
            number_t r = num_create_from_frac(quadrant & 1 ? -3 : 3, 5);
            number_t i = num_create_from_frac(quadrant & 2 ? -4 : 4, 5);
            if (nearby) {
                number_t two = num_create_from_long(2), denominator = num_pow_int(two, 137);
                number_t delta = num_div(NUM_ONE, denominator), shifted = num_add(i, delta);
                num_destroy(&i);
                i = shifted;
                num_destroy(&delta);
                num_destroy(&denominator);
                num_destroy(&two);
            }
            for (selected_operation = 0; selected_operation < 4; ++selected_operation) {
                number_t real = selected_operation == 3 ? num_sub(r, NUM_ONE) : num_clone(r);
                number_t source = num_create_from_parts(real, i), snapshot = num_clone(source);
                require(num_is_valid(source), "exact unit-circle/nearby original");
                circle_reference(expected, quadrant, nearby != 0, 512);
                circle_reference(confirmed, quadrant, nearby != 0, 1024);
                require(!mpc_cmp(expected, confirmed), "two widened original-circle references");
                for (selected_mode = 0; selected_mode < 4; ++selected_mode) {
                    require(!fesetround(modes[selected_mode]), "circle host mode");
                    number_t result = operations[selected_operation](source);
                    require(num_is_valid(result), "owning exact-circle logarithm");
                    capture(result, actual);
                    require(!mpc_cmp(actual, expected) && num_get_effective_prec_bits(result) == precision,
                            "circle component rounding and precision");
                    require(num_eq(source, snapshot) && num_get_default_prec_bits() == precision &&
                            fegetround() == modes[selected_mode], "circle source, default and host mode unchanged");
                    num_destroy(&result);
                }
                require(!fesetround(saved), "restore circle host mode");
                num_destroy(&snapshot);
                num_destroy(&source);
                num_destroy(&real);
            }
            num_destroy(&i);
            num_destroy(&r);
        }
    }
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpfr_free_cache();
    printf("PASS %zu logarithm endpoint assertions p=%zu\n", assertions, precision);
    return 0;
}
