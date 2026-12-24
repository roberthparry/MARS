/**
 * @file test_integral_rounding.c
 * @brief Persistent exact, floating and Cartesian integer-rounding contract checks.
 *
 * Decimal and hexadecimal rational fixtures use independent exact quotient and remainder arithmetic. Floating
 * fixtures first capture their complete dyadic source at the selected precision, then use native
 * MPFR floor, ceiling or halves-away rounding. Complex coordinates retain independent source types;
 * signed zeros and non-finite classes are checked explicitly. No memory-analysis tool is used.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#include "test_numeric_reference.h"

static number2_t (*const functions[])(number2_t) = {num2_floor, num2_ceil, num2_round};
static int (*const references[])(mpfr_ptr, mpfr_srcptr) = {mpfr_floor, mpfr_ceil, mpfr_round};
static unsigned selected, assertions;
static size_t selected_bits;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL integral rounding case=%u bits=%zu assertion=%u errno=%d: %s\n",
                selected, selected_bits, assertions, errno, message);
        exit(1);
    }
}

static void exact_reference(mpz_ptr answer, mpq_srcptr value, unsigned operation)
{
    if (!operation) mpz_fdiv_q(answer, mpq_numref(value), mpq_denref(value));
    else if (operation == 1) mpz_cdiv_q(answer, mpq_numref(value), mpq_denref(value));
    else {
        mpz_t remainder;
        mpz_init(remainder);
        mpz_tdiv_qr(answer, remainder, mpq_numref(value), mpq_denref(value));
        mpz_abs(remainder, remainder);
        mpz_mul_2exp(remainder, remainder, 1);
        if (mpz_cmp(remainder, mpq_denref(value)) >= 0) {
            if (mpq_sgn(value) < 0) mpz_sub_ui(answer, answer, 1);
            else mpz_add_ui(answer, answer, 1);
        }
        mpz_clear(remainder);
    }
}

static number2_t coordinate(const char *literal, int shift, bool floating, unsigned operation,
                             mpfr_ptr expected)
{
    mpq_t original;
    mpq_init(original);
    mpfr_t captured;
    mpfr_init2(captured, selected_bits);
    number2_t result = {0};
    bool special = !strcmp(literal, "nan") || !strcmp(literal, "inf") || !strcmp(literal, "-inf");
    if (special) {
        require(floating && !shift && !mpfr_set_str(captured, literal, 10, MPFR_RNDN), "typed non-finite source");
        result = num2_create_from_string(literal);
    } else {
        require(!mpq_set_str(original, literal, 0), "persistent original rational");
        mpq_canonicalize(original);
        if (shift < 0) mpq_div_2exp(original, original, (unsigned)-shift);
        else mpq_mul_2exp(original, original, (unsigned)shift);
        if (floating) {
            mpfr_set_q(captured, original, MPFR_RNDN);
            if (!mpq_sgn(original) && literal[0] == '-') mpfr_neg(captured, captured, MPFR_RNDN);
            result = test_num2_from_mpfr(captured);
        } else {
            result = test_num2_from_q(original);
        }
    }
    if (floating) {
        mpfr_set_prec(expected, selected_bits);
        references[operation](expected, captured);
    } else {
        mpz_t integer;
        mpz_init(integer);
        exact_reference(integer, original, operation);
        size_t width = mpz_sizeinbase(integer, 2);
        mpfr_set_prec(expected, width > selected_bits ? width : selected_bits);
        mpfr_set_z(expected, integer, MPFR_RNDN);
        mpz_clear(integer);
    }
    mpfr_clear(captured);
    mpq_clear(original);
    require(num2_is_valid(result), "independent original source owner");
    return result;
}

static void check(sqlite3_stmt *row, size_t precision)
{
    NUM2_SCOPE(scope);
    selected = (unsigned)sqlite3_column_int(row, 0);
    selected_bits = precision;
    unsigned operation = (unsigned)sqlite3_column_int(row, 1), mask = (unsigned)sqlite3_column_int(row, 6);
    const char *real = (const char *)sqlite3_column_text(row, 2);
    const char *imaginary = (const char *)sqlite3_column_text(row, 3);
    require(scope && operation < 3 && !num2_set_default_prec_bits(precision), "selected operation and precision");
    mpfr_t expected[2], actual;
    mpfr_init2(expected[0], precision); mpfr_init2(expected[1], precision); mpfr_init2(actual, precision);
    number2_t r = coordinate(real, sqlite3_column_int(row, 4), mask & 1, operation, expected[0]);
    number2_t i = coordinate(imaginary ? imaginary : "0", sqlite3_column_int(row, 5), imaginary && (mask & 2),
                              operation, expected[1]);
    number2_t input = imaginary ? num2_create_from_parts(r, i) : num2_clone(r);
    require(num2_is_valid(input), "independent scalar or Cartesian input");
    number2_t value = functions[operation](input);
    if (!num2_is_valid(value)) {
        const number2_backend_t *backend = num2_backend_of(&input);
        char *text = num2_to_c_string(input);
        fprintf(stderr, "kind=%u source_bits=%zu finite=%u text=%s\n", backend ? backend->kind : 0,
                num2_get_prec_bits(input), num2_is_finite(input), text ? text : "(invalid)");
        free(text);
    }
    require(num2_is_valid(value), "owning rounded result");
    number2_t components[] = {num2_real_part(value), num2_imag_part(value)};
    for (unsigned part = 0; part < 2; ++part) {
        number2_t component = components[part];
        require(num2_is_valid(component), "rounded coordinate");
        if (mask & (1u << part))
            require(num2_get_prec_bits(component) == precision, "floating coordinate retains source precision");
        else
            require(num2_is_exact(component), "exact coordinate stays exact");
        require(num2_component_display(value, part != 0) == NUM2_DISPLAY_EXACT, "integer presentation policy");
        if (mpfr_nan_p(expected[part])) require(num2_is_nan(component), "quiet NaN survives integer rounding");
        else if (mpfr_inf_p(expected[part])) {
            require(num2_is_inf(component), "infinity survives integer rounding");
            require(!!signbit(num2_to_double(component)) == !!mpfr_signbit(expected[part]), "infinity sign");
        } else {
            mpfr_set_prec(actual, mpfr_get_prec(expected[part]));
            require(test_num2_real_to_mpfr(component, actual), "complete rounded coordinate import");
            if (!mpfr_equal_p(actual, expected[part])) {
                mpfr_fprintf(stderr, "coordinate=%u actual=%.80Rg expected=%.80Rg\n", part, actual, expected[part]);
                require(false, "independent exact or MPFR rounding");
            }
            ++assertions;
            if (mpfr_zero_p(expected[part])) {
                double observed = num2_to_double(component);
                bool same = !!signbit(observed) == !!mpfr_signbit(expected[part]);
                if (!same) {
                    char *text = num2_to_c_string(component);
                    fprintf(stderr, "coordinate=%u double=%a expected_negative=%d stored_negative=%d mode=%d text=%s\n",
                            part, observed, !!mpfr_signbit(expected[part]), !!mpfr_signbit(actual),
                            fegetround(), text ? text : "(invalid)");
                    free(text);
                }
                require(same, "signed rounded zero");
            }
        }
    }
    mpfr_clear(expected[0]); mpfr_clear(expected[1]); mpfr_clear(actual);
}

/* These fixtures deliberately change process-local policy between capture and use. */
static void ownership_controls(void)
{
    NUM2_SCOPE(scope);
    selected = 0;
    selected_bits = 53;
    require(scope && !num2_set_default_prec_bits(53), "mixed-precision source policy");
    number2_t real = num2_create_from_double(1.75);
    require(!num2_set_default_prec_bits(256), "independent imaginary source policy");
    number2_t imaginary = num2_create_from_double(-0.25);
    number2_t source = num2_create_from_parts(real, imaginary);
    require(!num2_set_default_prec_bits(106), "different current policy");
    number2_t answer = num2_floor(source);
    num2_destroy(&source);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    real = num2_real_part(answer);
    imaginary = num2_imag_part(answer);
    require(num2_is_valid(real) && num2_is_valid(imaginary) && num2_get_prec_bits(real) == 53 &&
            num2_get_prec_bits(imaginary) == 256, "rounded coordinates retain distinct original precisions");
    require(num2_to_double(real) == 1 && num2_to_double(imaginary) == -1,
            "rounded parent outlives all original component owners");
    number2_t integer = num2_with_display(num2_create_from_long(7), NUM2_DISPLAY_FLOATING);
    number2_t exact_imaginary = num2_create_from_long(-3);
    number2_t exact_pair = num2_with_display(num2_create_from_parts(integer, exact_imaginary), NUM2_DISPLAY_FLOATING);
    for (unsigned operation = 0; operation < 3; ++operation) {
        number2_t scalar = functions[operation](integer), pair = functions[operation](exact_pair);
        require(num2_is_valid(scalar) && num2_eq(scalar, integer) && num2_display_kind(scalar) == NUM2_DISPLAY_EXACT,
                "integer rounding removes an inherited floating presentation override");
        require(num2_is_valid(pair) && num2_eq(pair, exact_pair) &&
                num2_component_display(pair, false) == NUM2_DISPLAY_EXACT &&
                num2_component_display(pair, true) == NUM2_DISPLAY_EXACT,
                "exact Cartesian rounding replaces whole-value and component presentation overrides");
        num2_destroy(&scalar); num2_destroy(&pair);
    }
    static const size_t budgets[] = {1, 2, 53, 106, 256, 6656};
    for (unsigned p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
        selected_bits = budgets[p];
        require(!num2_set_default_prec_bits(selected_bits), "named rounding policy");
        mpfr_t pi, expected, actual;
        mpfr_init2(pi, selected_bits); mpfr_init2(expected, selected_bits); mpfr_init2(actual, selected_bits);
        mpfr_const_pi(pi, MPFR_RNDN);
        for (unsigned operation = 0; operation < 3; ++operation) {
            number2_t rounded = functions[operation](NUM2_PI);
            references[operation](expected, pi);
            require(num2_is_valid(rounded) && num2_get_prec_bits(rounded) == selected_bits &&
                    test_num2_real_to_mpfr(rounded, actual) && mpfr_equal_p(expected, actual),
                    "named generation follows the current precision and native MPFR rounding");
            require(!num2_set_prec_bits(&rounded, selected_bits + 37), "rounded named value is an ordinary owner");
            mpfr_set_prec(actual, selected_bits + 37);
            bool preserved = test_num2_real_to_mpfr(rounded, actual) && mpfr_equal_p(actual, expected);
            if (!preserved)
                mpfr_fprintf(stderr, "named operation=%u captured=%.40Rg expected=%.40Rg widened=%.40Rg\n",
                             operation, pi, expected, actual);
            require(preserved, "increasing rounded precision cannot regenerate the original named constant");
            mpfr_set_prec(actual, selected_bits);
            num2_destroy(&rounded);
            number2_t special = functions[operation](NUM2_NEG_INF);
            require(num2_is_inf(special) && signbit(num2_to_double(special)) &&
                    num2_get_prec_bits(special) == selected_bits, "immortal classified input acquires owned precision");
            num2_destroy(&special);
        }
        mpfr_clear(pi); mpfr_clear(expected); mpfr_clear(actual);
    }
}

int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    const char *filter = getenv("NUMBER2_INTEGRAL_ROUNDING_CASE");
    const char *precision_filter = getenv("NUMBER2_INTEGRAL_ROUNDING_BITS");
    size_t original = num2_get_default_prec_bits();
    int original_mode = fegetround();
    if (getenv("NUMBER2_INTEGRAL_ROUNDING_CONTROL")) {
        ownership_controls();
        require(!num2_set_default_prec_bits(original), "restore precision after isolated controls");
        printf("PASS integral rounding ownership controls: %u assertions\n", assertions);
        return 0;
    }
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM integral_rounding_case WHERE (?1=0 OR id=?1) ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK, "read existing persistent rounding fixtures");
    sqlite3_bind_int(rows, 1, filter ? atoi(filter) : 0);
    static const size_t budgets[] = {1, 2, 3, 16, 31, 52, 53, 54, 63, 64, 65, 95, 106, 127, 128, 129, 256, 6656};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    unsigned count = 0;
    while (sqlite3_step(rows) == SQLITE_ROW) {
        ++count;
        for (unsigned p = 0; p < (precision_filter ? 1 : sizeof(budgets) / sizeof(*budgets)); ++p) {
            size_t bits = precision_filter ? (size_t)strtoull(precision_filter, NULL, 10) : budgets[p];
            for (unsigned mode = 0; mode < 4; ++mode) {
                require(!fesetround(modes[mode]), "host rounding mode");
                check(rows, bits);
                require(fegetround() == modes[mode], "rounding leaves the host mode unchanged");
            }
        }
    }
    require(count != 0, "selected integral fixtures exist");
    sqlite3_finalize(rows); sqlite3_close(database);
    if (!filter && !precision_filter)
        ownership_controls();
    require(!num2_set_default_prec_bits(original) && !fesetround(original_mode), "restore precision and host mode");
    printf("PASS integral rounding: %u fixtures, %u assertions\n", count, assertions);
    return 0;
}
