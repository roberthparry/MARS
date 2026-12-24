/**
 * @file test_decimal_rounding.c
 * @brief Persistent exact-source decimal-place and significant-digit rounding checks.
 *
 * An independently captured floating source is exported as its complete exact dyadic rational.
 * Exact integer quotient/remainder arithmetic decides decimal halves before the sole final MPFR
 * conversion. No finite-precision decimal scaling is used as an oracle. Cartesian coordinates
 * retain independent exactness, precision, classified limits and floating zero signs. Fixtures are
 * synchronised explicitly; this executable opens the existing database read-only.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#include "test_numeric_reference.h"

static unsigned selected, assertions;
static size_t selected_bits;
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL decimal rounding case=%u bits=%zu assertion=%u errno=%d: %s\n",
                selected, selected_bits, assertions, errno, message);
        exit(1);
    }
}

static number2_t coordinate(const char *literal, int shift, bool floating, unsigned operation,
                             int64_t parameter, mpq_ptr exact, mpfr_ptr expected, num2_display_t *display)
{
    mpq_t original;
    mpq_init(original);
    mpfr_t captured;
    mpfr_init2(captured, selected_bits);
    number2_t result = {0};
    *display = floating ? NUM2_DISPLAY_FLOATING : NUM2_DISPLAY_EXACT;
    bool special = !strcmp(literal, "nan") || !strcmp(literal, "inf") || !strcmp(literal, "-inf");
    if (special) {
        require(floating && !shift && !mpfr_set_str(captured, literal, 10, MPFR_RNDN), "classified original source");
        mpfr_set(expected, captured, MPFR_RNDN);
        result = num2_create_from_string(literal);
        if (!operation)
            *display = NUM2_DISPLAY_EXACT;
    } else {
        require(!mpq_set_str(original, literal, 10), "persistent exact source");
        mpq_canonicalize(original);
        if (shift < 0) mpq_div_2exp(original, original, (unsigned)-shift);
        else mpq_mul_2exp(original, original, (unsigned)shift);
        if (floating) {
            mpfr_set_q(captured, original, MPFR_RNDN);
            if (!mpq_sgn(original) && literal[0] == '-') mpfr_set_zero(captured, -1);
            result = test_num2_from_mpfr(captured);
            mpfr_get_q(original, captured);
        } else result = test_num2_from_q(original);
        test_decimal_rounding_reference(exact, original, operation != 0, parameter);
        if (floating) {
            if (!operation)
                *display = parameter ? NUM2_DISPLAY_FLOATING : NUM2_DISPLAY_EXACT;
            else if (mpq_sgn(original) && test_decimal_rounding_order(original) == parameter - 1)
                *display = NUM2_DISPLAY_EXACT;
        }
        mpfr_set_q(expected, exact, MPFR_RNDN);
        if (!mpq_sgn(exact) && (mpq_sgn(original) < 0 || (floating && mpfr_signbit(captured))))
            mpfr_set_zero(expected, floating ? -1 : 1);
    }
    mpfr_clear(captured);
    mpq_clear(original);
    require(num2_is_valid(result), "independent original coordinate owner");
    return result;
}

static void check(sqlite3_stmt *row, size_t precision)
{
    NUM2_SCOPE(scope);
    selected = (unsigned)sqlite3_column_int(row, 0);
    selected_bits = precision;
    unsigned operation = (unsigned)sqlite3_column_int(row, 1), mask = (unsigned)sqlite3_column_int(row, 7);
    int64_t parameter = sqlite3_column_int64(row, 2);
    const char *real = (const char *)sqlite3_column_text(row, 3);
    const char *imaginary = (const char *)sqlite3_column_text(row, 4);
    require(scope && operation < 2 && (operation ? parameter > 0 && parameter <= UINT_MAX :
                                                  parameter >= INT_MIN && parameter <= INT_MAX) &&
            !num2_set_default_prec_bits(precision), "selected operation, parameter and precision");
    mpq_t exact[2], actual_q;
    mpq_inits(exact[0], exact[1], actual_q, NULL);
    mpfr_t expected[2], actual;
    num2_display_t display[2];
    mpfr_init2(expected[0], precision); mpfr_init2(expected[1], precision); mpfr_init2(actual, precision);
    number2_t r = coordinate(real, sqlite3_column_int(row, 5), mask & 1, operation, parameter,
                              exact[0], expected[0], display);
    number2_t i = coordinate(imaginary ? imaginary : "0", sqlite3_column_int(row, 6), imaginary && (mask & 2),
                              operation, parameter, exact[1], expected[1], display + 1);
    number2_t input = imaginary ? num2_create_from_parts(r, i) : num2_clone(r);
    require(num2_is_valid(input), "owning scalar or Cartesian source");
    number2_t value = operation ? num2_rounds(input, (unsigned)parameter) : num2_roundn(input, (int)parameter);
    require(num2_is_valid(value), "owning decimal-rounded result");
    number2_t components[] = {num2_real_part(value), num2_imag_part(value)};
    for (unsigned part = 0; part < 2; ++part) {
        require(num2_is_valid(components[part]), "independent rounded coordinate");
        require(num2_component_display(value, part != 0) == display[part],
                "presentation follows each original decimal order and coordinate kind");
        if (!(mask & (1u << part))) {
            require(num2_is_exact(components[part]) && test_num2_to_q(components[part], actual_q) &&
                    !mpq_cmp(actual_q, exact[part]), "exact coordinates keep all rounded rational digits");
        } else {
            require(num2_get_prec_bits(components[part]) == precision, "retained floating coordinate precision");
            if (mpfr_nan_p(expected[part])) require(num2_is_nan(components[part]), "quiet NaN coordinate");
            else if (mpfr_inf_p(expected[part]))
                require(num2_is_inf(components[part]) &&
                        !!signbit(num2_to_double(components[part])) == !!mpfr_signbit(expected[part]), "signed infinity");
            else {
                require(test_num2_real_to_mpfr(components[part], actual), "full stored rounded digits");
                if (!mpfr_equal_p(actual, expected[part]))
                    mpfr_fprintf(stderr, "component=%u actual=%.90Rg expected=%.90Rg\n", part, actual, expected[part]);
                require(mpfr_equal_p(actual, expected[part]), "one final nearest-even conversion of exact decimal answer");
                if (mpfr_zero_p(expected[part]))
                    require(!!signbit(num2_to_double(components[part])) == !!mpfr_signbit(expected[part]), "floating zero sign");
            }
        }
    }
    mpfr_clear(expected[0]); mpfr_clear(expected[1]); mpfr_clear(actual);
    mpq_clears(exact[0], exact[1], actual_q, NULL);
}

/* Directed powers enclose the exact decimal factor without creating an exponent-sized integer. */
static void compact_reference(mpfr_ptr expected, mpfr_srcptr input, int places)
{
    mpfr_prec_t precision = mpfr_get_prec(expected);
    mpfr_t low, high, a, b, power_low, power_high;
    mpfr_inits2(precision + 128, low, high, a, b, power_low, power_high, (mpfr_ptr)0);
    unsigned long magnitude = places < 0 ? 0ul - (unsigned long)places : (unsigned long)places;
    mpfr_ui_pow_ui(power_low, 10, magnitude, MPFR_RNDD);
    mpfr_ui_pow_ui(power_high, 10, magnitude, MPFR_RNDU);
    mpfr_abs(a, input, MPFR_RNDN);
    if (places < 0) {
        mpfr_div(low, a, power_high, MPFR_RNDD);
        mpfr_div(high, a, power_low, MPFR_RNDU);
    } else {
        mpfr_mul(low, a, power_low, MPFR_RNDD);
        mpfr_mul(high, a, power_high, MPFR_RNDU);
    }
    mpfr_round(low, low); mpfr_round(high, high);
    require(mpfr_equal_p(low, high), "compact oracle proves a unique decimal integer");
    if (places < 0) {
        mpfr_mul(a, low, power_low, MPFR_RNDD);
        mpfr_mul(b, high, power_high, MPFR_RNDU);
    } else {
        mpfr_div(a, low, power_high, MPFR_RNDD);
        mpfr_div(b, high, power_low, MPFR_RNDU);
    }
    mpfr_prec_round(a, precision, MPFR_RNDN); mpfr_prec_round(b, precision, MPFR_RNDN);
    require(mpfr_equal_p(a, b), "compact oracle proves the final stored precision");
    if (mpfr_signbit(input)) mpfr_neg(a, a, MPFR_RNDN);
    mpfr_set(expected, a, MPFR_RNDN);
    mpfr_clears(low, high, a, b, power_low, power_high, (mpfr_ptr)0);
}

static void compact_controls(void)
{
    static const int shifts[] = {-1000000000, -100000000, 100000000, 1000000000};
    static const size_t budgets[] = {53, 106, 256, 6656};
    selected = 200000;
    for (unsigned p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
        selected_bits = budgets[p];
        require(!num2_set_default_prec_bits(selected_bits), "compact source precision");
        mpfr_t input, expected, actual;
        mpfr_inits2(selected_bits, input, expected, actual, (mpfr_ptr)0);
        for (unsigned s = 0; s < sizeof(shifts) / sizeof(*shifts); ++s) {
            NUM2_SCOPE(scope);
            require(scope != NULL, "compact ordinary numerical scope");
            mpfr_set_ui(input, 3, MPFR_RNDN); mpfr_div_ui(input, input, 20, MPFR_RNDN);
            mpfr_mul_2si(input, input, shifts[s], MPFR_RNDN);
            if (s & 1) mpfr_neg(input, input, MPFR_RNDN);
            number2_t source = test_num2_from_mpfr(input);
            mpfr_exp_t decimal_exponent;
            char *digits = mpfr_get_str(NULL, &decimal_exponent, 10, 0, input, MPFR_RNDN);
            require(digits != NULL, "independent compact decimal order proposal");
            mpfr_free_str(digits);
            int places = (int)(7 - decimal_exponent);
            compact_reference(expected, input, places);
            for (unsigned operation = 0; operation < 2; ++operation) {
                number2_t answer = operation ? num2_rounds(source, 7) : num2_roundn(source, places);
                require(num2_is_valid(answer) && num2_get_prec_bits(answer) == selected_bits &&
                        test_num2_real_to_mpfr(answer, actual), "compact owning decimal result");
                if (!mpfr_equal_p(actual, expected))
                    mpfr_fprintf(stderr, "compact op=%u shift=%d actual=%.30Rg expected=%.30Rg\n",
                                 operation, shifts[s], actual, expected);
                require(mpfr_equal_p(actual, expected), "large exponent agrees with directed independent proof");
                num2_destroy(&answer);
            }
        }
        mpfr_clears(input, expected, actual, (mpfr_ptr)0);
    }
}

static void presentation_controls(void)
{
    static const char *const literals[][2] = {
        {"1.25", "0.125"}, {"0.0", "-0.0"}, {"inf", "nan"}, {"-0.0", "-inf"}
    };
    NUM2_SCOPE(scope);
    require(scope && !num2_set_default_prec_bits(53), "presentation fixture precision");
    for (unsigned row = 0; row < sizeof(literals) / sizeof(*literals); ++row) {
        number2_t real = num2_create_from_string(literals[row][0]);
        number2_t imaginary = num2_create_from_string(literals[row][1]);
        number2_t source = num2_create_from_parts(real, imaginary);
        require(num2_is_valid(source), "presentation fixture owns both coordinates");
        for (unsigned policy = NUM2_DISPLAY_EXACT; policy <= NUM2_DISPLAY_FLOATING; ++policy) {
            number2_t borrowed = num2_with_display(source, (num2_display_t)policy);
            for (unsigned significant = 0; significant < 2; ++significant) {
                number2_t answer = significant ? num2_rounds(borrowed, 1) : num2_roundn(borrowed, 1);
                require(num2_is_valid(answer), "presentation output is independently owned");
                for (unsigned part = 0; part < 2; ++part) {
                    number2_t component = part ? imaginary : real;
                    num2_display_t expected = significant ? (num2_display_t)policy :
                        num2_is_finite(component) ? NUM2_DISPLAY_FLOATING : NUM2_DISPLAY_EXACT;
                    if (row == 0)
                        expected = significant && !part ? NUM2_DISPLAY_EXACT : NUM2_DISPLAY_FLOATING;
                    require(num2_component_display(answer, part != 0) == expected,
                            "only zero and classified significant results inherit a whole-value preference");
                }
                num2_destroy(&answer);
            }
        }
    }
}

static void ownership_controls(void)
{
    NUM2_SCOPE(scope);
    selected = 0;
    selected_bits = 53;
    require(scope && !num2_set_default_prec_bits(53), "real component policy");
    number2_t real = num2_create_from_string("0.15");
    require(!num2_set_default_prec_bits(256), "imaginary component policy");
    number2_t imaginary = num2_create_from_string("-0.25");
    number2_t source = num2_create_from_parts(real, imaginary);
    require(!num2_set_default_prec_bits(106), "new ambient policy");
    for (unsigned operation = 0; operation < 2; ++operation) {
        number2_t answer = operation ? num2_rounds(source, 1) : num2_roundn(source, 1);
        number2_t r = num2_real_part(answer), i = num2_imag_part(answer);
        require(num2_is_valid(r) && num2_is_valid(i) && num2_get_prec_bits(r) == 53 &&
                num2_get_prec_bits(i) == 256 && num2_to_double(r) == .1 && num2_to_double(i) == -.3,
                "decimal coordinates preserve independent source precision after default changes");
        num2_destroy(&r); num2_destroy(&i); num2_destroy(&answer);
    }
    number2_t integer = num2_with_display(num2_create_from_long(1250), NUM2_DISPLAY_FLOATING);
    number2_t same_integer = num2_roundn(integer, INT_MAX), rounded_integer = num2_rounds(integer, 2);
    require(num2_is_valid(same_integer) && num2_display_kind(same_integer) == NUM2_DISPLAY_EXACT &&
            num2_eq(integer, same_integer) && num2_display_kind(rounded_integer) == NUM2_DISPLAY_EXACT &&
            num2_to_double(rounded_integer) == 1300, "exact decimal rounding clears inherited floating presentation");
    static const size_t budgets[] = {1, 2, 16, 53, 106, 256, 6656};
    for (unsigned p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
        selected_bits = budgets[p];
        require(!num2_set_default_prec_bits(selected_bits), "named decimal source policy");
        mpfr_t pi, expected, actual;
        mpfr_inits2(selected_bits, pi, expected, actual, (mpfr_ptr)0);
        mpq_t input, result;
        mpq_inits(input, result, NULL);
        mpfr_const_pi(pi, MPFR_RNDN); mpfr_get_q(input, pi);
        for (unsigned operation = 0; operation < 2; ++operation) {
            test_decimal_rounding_reference(result, input, operation != 0, operation ? 2 : 1);
            mpfr_set_q(expected, result, MPFR_RNDN);
            number2_t answer = operation ? num2_rounds(NUM2_PI, 2) : num2_roundn(NUM2_PI, 1);
            require(num2_is_valid(answer) && num2_get_prec_bits(answer) == selected_bits &&
                    test_num2_real_to_mpfr(answer, actual) && mpfr_equal_p(expected, actual),
                    "named source captures public precision before decimal decisions");
            require(!num2_set_prec_bits(&answer, selected_bits + 37), "ordinary decimal result precision growth");
            mpfr_set_prec(actual, selected_bits + 37);
            require(test_num2_real_to_mpfr(answer, actual) && mpfr_equal_p(expected, actual),
                    "widening a decimal answer cannot regenerate a named constant");
            mpfr_set_prec(actual, selected_bits);
            num2_destroy(&answer);
        }
        mpq_clears(input, result, NULL);
        mpfr_clears(pi, expected, actual, (mpfr_ptr)0);
    }
    require(!num2_is_valid(num2_rounds(source, 0)) && errno == EDOM, "zero significant count rejected");
    presentation_controls();
    compact_controls();
}

int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    const char *filter = getenv("NUMBER2_DECIMAL_ROUNDING_CASE"), *bits = getenv("NUMBER2_DECIMAL_ROUNDING_BITS");
    size_t previous = num2_get_default_prec_bits();
    int previous_mode = fegetround();
    if (getenv("NUMBER2_DECIMAL_ROUNDING_CONTROL")) {
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "isolated control host direction");
            ownership_controls();
            require(fegetround() == modes[mode], "isolated controls preserve host direction");
        }
        require(!num2_set_default_prec_bits(previous) && !fesetround(previous_mode), "restore isolated controls");
        printf("PASS decimal rounding controls: %u assertions\n", assertions);
        return 0;
    }
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM decimal_rounding_case WHERE (?1=0 OR id=?1) ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK, "read synchronised decimal fixtures");
    sqlite3_bind_int(rows, 1, filter ? atoi(filter) : 0);
    static const size_t budgets[] = {16, 53, 106, 128, 256, 6656};
    unsigned count = 0;
    while (sqlite3_step(rows) == SQLITE_ROW) {
        ++count;
        for (unsigned p = 0; p < (bits ? 1 : sizeof(budgets) / sizeof(*budgets)); ++p) {
            size_t precision = bits ? (size_t)strtoull(bits, NULL, 10) : budgets[p];
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]), "selected host direction");
                check(rows, precision);
                require(fegetround() == modes[mode], "host direction unchanged");
            }
        }
    }
    require(count != 0, "selected decimal cases exist");
    sqlite3_finalize(rows); sqlite3_close(database);
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "control host direction");
        ownership_controls();
        require(fegetround() == modes[mode], "controls preserve host direction");
    }
    require(!num2_set_default_prec_bits(previous) && !fesetround(previous_mode), "restore process-local defaults");
    printf("PASS decimal rounding: %u fixtures, %u assertions\n", count, assertions);
    return 0;
}
