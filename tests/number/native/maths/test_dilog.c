/**
 * @file test_dilog.c
 * @brief Directed-MPFR checks for the private original-source real dilogarithm germ.
 *
 * Exact rational and named sources are enclosed independently before monotone MPFR Li2 evaluation.
 * Two restarted work budgets and every host rounding mode check the native component, source
 * immutability, signed zero and explicit output precision. This stateful developer executable
 * exercises an ignored experiment without changing production test storage or publishing an API.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"

static size_t precision, selected, assertions;
static unsigned mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL real dilog p=%zu case=%zu mode=%u: %s errno=%d\n",
                precision, selected, mode, message, errno);
        abort();
    }
}

static bool reference(mpfr_ptr output, number2_t original, int kind, int sign, size_t working)
{
    mpfr_t lower, upper, other;
    mpfr_inits2(working, lower, upper, (mpfr_ptr)0);
    mpfr_init2(other, precision);
    bool valid = true;
    if (kind == 4) {
        /* An exactly representable positive witness is smaller than every non-zero source/target
         * boundary distance. The actual positive Li2 tail has the same proved property. This
         * independent MPFR addition resolves open midpoint endpoints that a closed enclosure at
         * any modest work precision cannot distinguish. Direct target Li2 must agree as well. */
        valid = test_num2_real_to_mpfr(original, lower);
        if (valid) {
            mpfr_set_ui_2exp(upper, 1, mpfr_get_exp(lower) - (mpfr_exp_t)precision - 16, MPFR_RNDN);
            mpfr_add(other, lower, upper, MPFR_RNDN);
            mpfr_set(output, other, MPFR_RNDN);
            mpfr_li2(other, lower, MPFR_RNDN);
            valid = mpfr_equal_p(output, other);
        }
        mpfr_clears(lower, upper, other, (mpfr_ptr)0);
        return valid;
    }
    if (kind == 1 || kind == 3) {
        mpq_t exact;
        mpq_init(exact);
        if (kind == 1)
            mpq_set_si(exact, sign, 3);
        else
            valid = test_num2_to_q(original, exact);
        if (valid) {
            mpfr_set_q(lower, exact, MPFR_RNDD);
            mpfr_set_q(upper, exact, MPFR_RNDU);
        }
        mpq_clear(exact);
    } else if (kind == 2) {
        mpfr_set_si(lower, -1, MPFR_RNDN);
        mpfr_exp(lower, lower, MPFR_RNDD);
        mpfr_set_si(upper, -1, MPFR_RNDN);
        mpfr_exp(upper, upper, MPFR_RNDU);
        mpfr_neg(lower, lower, MPFR_RNDU);
        mpfr_neg(upper, upper, MPFR_RNDD);
        mpfr_swap(lower, upper);
    } else {
        valid = test_num2_real_enclose_mpfr(original, lower, upper);
    }
    if (valid) {
        if (mpfr_cmp_ui(lower, 2) >= 0)
            mpfr_swap(lower, upper);
        if (mpfr_cmp_ui(lower, 2) < 0 && mpfr_cmp_ui(upper, 2) > 0) {
            mpfr_t other_endpoint;
            mpfr_init2(other_endpoint, working);
            mpfr_li2(other_endpoint, upper, MPFR_RNDD);
            mpfr_li2(lower, lower, MPFR_RNDD);
            mpfr_min(lower, lower, other_endpoint, MPFR_RNDD);
            mpfr_set_ui(upper, 2, MPFR_RNDN);
            mpfr_li2(upper, upper, MPFR_RNDU);
            mpfr_clear(other_endpoint);
        } else {
            mpfr_li2(lower, lower, MPFR_RNDD);
            mpfr_li2(upper, upper, MPFR_RNDU);
        }
        mpfr_set(output, lower, MPFR_RNDN);
        mpfr_set(other, upper, MPFR_RNDN);
        valid = mpfr_equal_p(output, other) &&
            (!mpfr_zero_p(output) || !!mpfr_signbit(output) == !!mpfr_signbit(other));
    }
    mpfr_clears(lower, upper, other, (mpfr_ptr)0);
    return valid;
}

static void check_short_radius(const numr_t *source)
{
    numf_t *owned = NULL, *work = NULL;
    const numf_t *captured = numr_float_operand(source, 160, &owned);
    require(captured, "capture original operand for short work enclosure");
    if (numf_top(captured) > 0) {
        numf_free(owned);
        return;
    }
    numf_view_t view;
    require(numf_borrow(captured, &view), "inspect bounded short work source");
    if (!view.count) {
        numf_free(owned);
        return;
    }
    __int128 exponent;
    int status = numf_dilog_short_work(captured, &work, &exponent);
    require(status >= 0, "short germ work accepts or declines normally");
    if (status > 0) {
        mpfr_t argument, actual, lower, upper, error, radius;
        mpfr_inits2(512, argument, actual, lower, upper, error, radius, (mpfr_ptr)0);
        number2_t input = num2_float_publish(numf_from_words(view.words, view.count, view.scale,
                                                            view.negative, view.precision));
        number2_t output = num2_float_publish(work);
        require(test_num2_real_to_mpfr(input, argument) && test_num2_real_to_mpfr(output, actual),
                "export complete short source and work significands");
        require(exponent >= -10000000 && exponent < 0, "bounded independent short work radius");
        mpfr_set_ui_2exp(radius, 1, (mpfr_exp_t)exponent, MPFR_RNDN);
        mpfr_li2(lower, argument, MPFR_RNDD);
        mpfr_li2(upper, argument, MPFR_RNDU);
        mpfr_sub(error, actual, lower, MPFR_RNDA);
        require(mpfr_cmpabs(error, radius) < 0, "directed lower endpoint fits short germ radius");
        mpfr_sub(error, actual, upper, MPFR_RNDA);
        require(mpfr_cmpabs(error, radius) < 0, "directed upper endpoint fits short germ radius");
        num2_destroy(&input);
        num2_destroy(&output);
        mpfr_clears(argument, actual, lower, upper, error, radius, (mpfr_ptr)0);
    }
    numf_free(owned);
}

static void check(number2_t source, int kind, int sign)
{
    const char *choice = getenv("NUMBER2_DILOG_CASE");
    if (choice && selected != strtoul(choice, NULL, 10))
        return;
    number2_t snapshot = num2_clone(source);
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    require(reference(expected, source, kind, sign, 2 * precision + 512) &&
            reference(confirmed, source, kind, sign, 2 * precision + 1024) &&
            mpfr_equal_p(expected, confirmed),
            kind == 4 ? "independent infinitesimal witness agrees with direct Li2" :
                        "two independent directed reference enclosures");
    numr_t original = num2_real_borrow(source);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host rounding mode");
        numf_t *value = getenv("NUMBER2_DILOG_REAL") ? numf_dilog_real(&original, precision) :
                                                   numf_dilog_germ(&original, precision);
        number2_t result = num2_float_publish(value);
        require(num2_is_valid(result) && num2_get_prec_bits(result) == precision,
                "private owning result at the requested precision");
        require(test_num2_real_to_mpfr(result, actual), "stored result export");
        if (!mpfr_equal_p(expected, actual))
            mpfr_fprintf(stderr, "observed=%Ra expected=%Ra\n", actual, expected);
        require(mpfr_equal_p(expected, actual), "independent nearest-even value");
        require(!mpfr_zero_p(expected) || !!mpfr_signbit(expected) == !!mpfr_signbit(actual),
                "signed-zero identity");
        require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                fegetround() == modes[mode], "source, precision default and host mode unchanged");
        num2_destroy(&result);
        if (precision <= 106)
            check_short_radius(&original);
    }
    require(!fesetround(saved), "restore host rounding mode");
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
    num2_destroy(&snapshot);
}

static void check_full_width(void)
{
    mpfr_t input, piece;
    mpfr_inits2(precision + 512, input, piece, (mpfr_ptr)0);
    uint64_t state = UINT64_C(0xd1b54a32d192ed03);
    for (unsigned index = 0; index < 12; ++index) {
        mpfr_set_ui(input, 0, MPFR_RNDN);
        for (size_t word = 0; word < (precision + 575) / 64; ++word) {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            mpfr_mul_2ui(input, input, 64, MPFR_RNDN);
            mpfr_set_ui(piece, (unsigned long)state, MPFR_RNDN);
            mpfr_add(input, input, piece, MPFR_RNDN);
        }
        mpfr_div_2si(input, input, mpfr_get_exp(input) + 1, MPFR_RNDN);
        if (index & 1)
            mpfr_neg(input, input, MPFR_RNDN);
        selected = 100 + index;
        number2_t source = test_num2_from_mpfr(input);
        check(source, 0, 0);
        num2_destroy(&source);
    }
    mpfr_clears(input, piece, (mpfr_ptr)0);
}

/* Independent high-precision Newton locates a rounding midpoint; the test inputs themselves
 * are exact neighbouring dyadic rationals and the directed references verify which side wins. */
static void check_midpoint_at(mpfr_exp_t exponent, unsigned block)
{
    size_t working = 2 * precision + 1024;
    mpfr_t rounded, next;
    mpfr_inits2(precision, rounded, next, (mpfr_ptr)0);
    mpfr_t point, midpoint, value, slope, correction, delta;
    mpfr_inits2(working, point, midpoint, value, slope, correction, delta, (mpfr_ptr)0);
    mpq_t exact;
    mpq_init(exact);
    for (unsigned negative = 0; negative < 2; ++negative) {
        mpfr_set_si_2exp(point, negative ? -1 : 1, exponent, MPFR_RNDN);
        mpfr_li2(rounded, point, MPFR_RNDN);
        mpfr_set(next, rounded, MPFR_RNDN);
        mpfr_nextabove(next);
        mpfr_add(midpoint, rounded, next, MPFR_RNDN);
        mpfr_div_2ui(midpoint, midpoint, 1, MPFR_RNDN);
        for (unsigned iteration = 0; iteration < 16; ++iteration) {
            mpfr_li2(value, point, MPFR_RNDN);
            mpfr_sub(value, value, midpoint, MPFR_RNDN);
            mpfr_neg(slope, point, MPFR_RNDN);
            mpfr_log1p(slope, slope, MPFR_RNDN);
            mpfr_neg(slope, slope, MPFR_RNDN);
            mpfr_div(slope, slope, point, MPFR_RNDN);
            mpfr_div(correction, value, slope, MPFR_RNDN);
            mpfr_sub(point, point, correction, MPFR_RNDN);
        }
        mpfr_set_ui_2exp(delta, 1, exponent - (mpfr_exp_t)(precision + 48 > 136 ? precision + 48 : 136), MPFR_RNDN);
        for (unsigned upper = 0; upper < 2; ++upper) {
            if (upper)
                mpfr_add(value, point, delta, MPFR_RNDN);
            else
                mpfr_sub(value, point, delta, MPFR_RNDN);
            mpfr_get_q(exact, value);
            number2_t source = test_num2_from_q(exact);
            selected = 200 + 20 * block + 2 * negative + upper;
            mpfr_t expected;
            mpfr_init2(expected, precision);
            require(reference(expected, source, 3, 0, working) &&
                    mpfr_equal_p(expected, upper ? next : rounded), "exact source straddles the output midpoint");
            mpfr_clear(expected);
            check(source, 3, 0);
            num2_destroy(&source);
        }
    }
    mpq_clear(exact);
    mpfr_clears(rounded, next, point, midpoint, value, slope, correction, delta, (mpfr_ptr)0);
}

static void check_midpoints(void)
{
    if (precision > 256)
        return;
    const mpfr_exp_t exponents[] = {-3, -10, -100};
    for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index)
        check_midpoint_at(exponents[index], index);
}

static void check_cached_prefixes(void)
{
    if (precision != 256)
        return;
    size_t saved = precision;
    static const size_t budgets[] = {1024, 107, 145, 177, 256, 128};
    static const double arguments[] = {-.5, -.25, -.125, -.0625, -.015625, .015625, .0625, .125, .25, .5};
    mpfr_t input;
    mpfr_init2(input, 53);
    for (size_t budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
        precision = budgets[budget];
        require(!num2_set_default_prec_bits(precision), "change precision for immutable coefficient prefixes");
        for (size_t index = 0; index < sizeof(arguments) / sizeof(*arguments); ++index) {
            mpfr_set_d(input, arguments[index], MPFR_RNDN);
            number2_t source = test_num2_from_mpfr(input);
            selected = 300 + budget * 10 + index;
            check(source, 0, 0);
            num2_destroy(&source);
        }
        if (getenv("NUMBER2_DILOG_REAL")) {
            mpfr_set_ui(input, 1, MPFR_RNDN);
            number2_t source = test_num2_from_mpfr(input);
            selected = 900 + budget;
            check(source, 0, 0);
            num2_destroy(&source);
        }
    }
    precision = saved;
    require(!num2_set_default_prec_bits(precision), "restore precision after wider-cache reuse");
    mpfr_clear(input);
}

static void check_tiny_variant(mpfr_srcptr input, size_t label)
{
    selected = label;
    number2_t source = test_num2_from_mpfr(input);
    check(source, 4, 0);
    num2_destroy(&source);
    mpq_t exact;
    mpq_init(exact);
    mpfr_get_q(exact, input);
    source = test_num2_from_q(exact);
    selected = label + 1000;
    check(source, 4, 0);
    num2_destroy(&source);
    mpq_clear(exact);
}

static void check_infinitesimal_inputs(void)
{
    mpfr_t input, neighbour, midpoint;
    mpfr_inits2(precision + 8, input, midpoint, (mpfr_ptr)0);
    mpfr_init2(neighbour, precision);
    const mpfr_exp_t exponents[] = {-(mpfr_exp_t)precision - 32, -4 * (mpfr_exp_t)precision - 128, -1000000};
    for (unsigned exponent = 0; exponent < sizeof(exponents) / sizeof(*exponents); ++exponent) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            mpfr_set_si_2exp(neighbour, negative ? -1 : 1, exponents[exponent], MPFR_RNDN);
            mpfr_set(input, neighbour, MPFR_RNDN);
            check_tiny_variant(input, 500 + 10 * exponent + 4 * negative);
            mpfr_nextabove(neighbour);
            mpfr_add(midpoint, input, neighbour, MPFR_RNDN);
            mpfr_div_2ui(midpoint, midpoint, 1, MPFR_RNDN);
            for (unsigned side = 0; side < 3; ++side) {
                mpfr_set(input, midpoint, MPFR_RNDN);
                if (!side)
                    mpfr_nextbelow(input);
                else if (side == 2)
                    mpfr_nextabove(input);
                check_tiny_variant(input, 501 + 10 * exponent + 4 * negative + side);
            }
        }
    }
    mpfr_clears(input, neighbour, midpoint, (mpfr_ptr)0);
}

static void check_small_sources(void)
{
    mpfr_t input, piece;
    mpfr_inits2(precision + 256, input, piece, (mpfr_ptr)0);
    uint64_t state = UINT64_C(0x7b14a79df809b38f);
    const mpfr_exp_t exponents[] = {-8, -127, -1024};
    for (unsigned exponent = 0; exponent < sizeof(exponents) / sizeof(*exponents); ++exponent) {
        mpfr_set_ui(input, 0, MPFR_RNDN);
        for (size_t word = 0; word < (precision + 319) / 64; ++word) {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            mpfr_mul_2ui(input, input, 64, MPFR_RNDN);
            mpfr_set_ui(piece, (unsigned long)state, MPFR_RNDN);
            mpfr_add(input, input, piece, MPFR_RNDN);
        }
        mpfr_div_2si(input, input, mpfr_get_exp(input) - exponents[exponent], MPFR_RNDN);
        for (unsigned negative = 0; negative < 2; ++negative) {
            if (negative)
                mpfr_neg(input, input, MPFR_RNDN);
            selected = 600 + 2 * exponent + negative;
            number2_t source = test_num2_from_mpfr(input);
            check(source, 0, 0);
            num2_destroy(&source);
        }
    }
    mpfr_clears(input, piece, (mpfr_ptr)0);
    const long denominators[] = {1000, 1000003, 65536};
    for (unsigned index = 0; index < sizeof(denominators) / sizeof(*denominators); ++index) {
        for (int sign = -1; sign <= 1; sign += 2) {
            selected = 610 + 2 * index + (sign > 0);
            number2_t source = num2_create_from_frac(sign, denominators[index]);
            check(source, 3, 0);
            num2_destroy(&source);
        }
    }
}

static void check_real_offsets(void)
{
    if (!getenv("NUMBER2_DILOG_REAL"))
        return;
    const mpfr_exp_t distances[] = {(mpfr_exp_t)precision + 32, 1024, 1000000};
    const long centres[] = {1, 2, -1};
    mpfr_t input, delta;
    mpfr_inits2(precision + 256, input, delta, (mpfr_ptr)0);
    mpq_t exact;
    mpq_init(exact);
    for (unsigned distance = 0; distance < sizeof(distances) / sizeof(*distances); ++distance) {
        mpfr_prec_t bits = precision + 256 > (size_t)distances[distance] + 16 ?
            precision + 256 : (size_t)distances[distance] + 16;
        mpfr_set_prec(input, bits);
        mpfr_set_prec(delta, bits);
        mpfr_set_ui_2exp(delta, 1, -distances[distance], MPFR_RNDN);
        for (unsigned centre = 0; centre < sizeof(centres) / sizeof(*centres); ++centre) {
            if (distance == 2 && centre)
                continue;
            for (unsigned upper = 0; upper < 2; ++upper) {
                mpfr_set_si(input, centres[centre], MPFR_RNDN);
                if (upper)
                    mpfr_add(input, input, delta, MPFR_RNDN);
                else
                    mpfr_sub(input, input, delta, MPFR_RNDN);
                selected = 2000 + 100 * distance + 10 * centre + 2 * upper;
                number2_t source = test_num2_from_mpfr(input);
                check(source, 0, 0);
                num2_destroy(&source);
                mpfr_get_q(exact, input);
                source = test_num2_from_q(exact);
                ++selected;
                check(source, 3, 0);
                num2_destroy(&source);
            }
        }
    }
    mpq_clear(exact);
    mpfr_clears(input, delta, (mpfr_ptr)0);
}

static void check_real_wide(void)
{
    if (!getenv("NUMBER2_DILOG_REAL"))
        return;
    const mpfr_exp_t exponents[] = {80, 1024, 1000000};
    mpfr_t input;
    mpfr_init2(input, precision + 256);
    mpq_t exact;
    mpq_init(exact);
    for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            mpfr_set_si_2exp(input, negative ? -1 : 1, exponents[index], MPFR_RNDN);
            selected = 2400 + 10 * index + 2 * negative;
            number2_t source = test_num2_from_mpfr(input);
            check(source, 0, 0);
            num2_destroy(&source);
            if (index < 2) {
                mpfr_get_q(exact, input);
                source = test_num2_from_q(exact);
                ++selected;
                check(source, 3, 0);
                num2_destroy(&source);
            }
        }
    }
    mpq_clear(exact);
    mpfr_clear(input);
}

static void check_real_zero(void)
{
    if (!getenv("NUMBER2_DILOG_REAL") || (precision > 256 && !getenv("NUMBER2_DILOG_ZERO_HIGH")))
        return;
    mpfr_t point, value, slope, correction, input;
    mpfr_inits2(2 * precision + 1024, point, value, slope, correction, (mpfr_ptr)0);
    mpfr_init2(input, precision + 128);
    mpfr_set_ui(point, 13, MPFR_RNDN);
    for (unsigned iteration = 0; iteration < 16; ++iteration) {
        mpfr_li2(value, point, MPFR_RNDN);
        mpfr_sub_ui(slope, point, 1, MPFR_RNDN);
        mpfr_log(slope, slope, MPFR_RNDN);
        mpfr_neg(slope, slope, MPFR_RNDN);
        mpfr_div(slope, slope, point, MPFR_RNDN);
        mpfr_div(correction, value, slope, MPFR_RNDN);
        mpfr_sub(point, point, correction, MPFR_RNDN);
    }
    mpq_t exact;
    mpq_init(exact);
    for (unsigned upper = 0; upper < 2; ++upper) {
        mpfr_set(input, point, MPFR_RNDN);
        if (upper)
            mpfr_nextabove(input);
        else
            mpfr_nextbelow(input);
        selected = 2500 + 2 * upper;
        number2_t source = test_num2_from_mpfr(input);
        check(source, 0, 0);
        num2_destroy(&source);
        mpfr_get_q(exact, input);
        source = test_num2_from_q(exact);
        ++selected;
        check(source, 3, 0);
        num2_destroy(&source);
    }
    mpq_clear(exact);
    mpfr_clears(point, value, slope, correction, input, (mpfr_ptr)0);
}

/* Run precision-dependent, exact-source and host-mode fixtures sequentially. */
int main(void)
{
    NUM2_SCOPE(scope);
    const char *budget = getenv("NUMBER2_DILOG_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(scope && !num2_set_default_prec_bits(precision), "scope and precision");
    static const double arguments[] = {-.5, -.375, -.125, -.015625, .015625, .03125, .125, .375, .5, 0, -0.0,
                                       -.0078125, .0078125, -.01, .01, -.0012345678901234567, .0012345678901234567,
                                       -1e-30, 1e-30, -.75, -1, .75, .999, 1, 1.001, 1.5, 2,
                                       -2, -10, -1000, 10, 1000};
    mpfr_t original;
    mpfr_init2(original, precision < 53 ? 53 : precision);
    for (selected = 0; selected < sizeof(arguments) / sizeof(*arguments); ++selected) {
        if (selected >= 21 && !getenv("NUMBER2_DILOG_REAL"))
            continue;
        mpfr_set_d(original, arguments[selected], MPFR_RNDN);
        number2_t source = test_num2_from_mpfr(original);
        check(source, 0, 0);
        num2_destroy(&source);
    }
    for (int sign = -1; sign <= 1; sign += 2) {
        selected = sign < 0 ? 80 : 81;
        number2_t source = num2_create_from_frac(sign, 3);
        check(source, 1, sign);
        num2_destroy(&source);
    }
    selected = 90;
    check(NUM2_NEG_INV_E, 2, -1);
    check_full_width();
    check_midpoints();
    check_cached_prefixes();
    check_infinitesimal_inputs();
    check_small_sources();
    check_real_offsets();
    check_real_wide();
    check_real_zero();
    mpfr_clear(original);
    printf("PASS %zu private real dilogarithm assertions p=%zu\n", assertions, precision);
    return 0;
}
