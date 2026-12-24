/**
 * @file test_lambert_sum_public.c
 * @brief Persistent public Lambert-sum checks with independent ascending MPFR/MPC references.
 *
 * Exact SQL literals verify whole rational results. Other fixtures use independently widened Cartesian
 * powers and ascending polylogarithm sums, or the elementary order-one identity. Reference arithmetic
 * never reuses native coefficients or candidate answers. Source ownership, unchanged defaults, host
 * rounding, selector precision and separately retained result components are ordinary assertions.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "lambert_sum_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL public Lambert case=%u assertion=%u errno=%d: %s\n",
                selected, assertions, errno, message);
        exit(1);
    }
}

static number2_t component(const char *literal, size_t bits, bool floating)
{
    number2_t exact = num2_create_from_string(literal);
    if (!floating || !num2_is_finite(exact)) return exact;
    mpfr_t reference;
    mpfr_init2(reference, bits);
    require(test_num2_real_to_mpfr(exact, reference), "independent selected-precision source import");
    number2_t result = test_num2_from_mpfr(reference);
    num2_destroy(&exact); mpfr_clear(reference);
    return result;
}

static number2_t operand(const char *real, const char *imaginary, size_t bits, bool floating)
{
    number2_t r = component(real, bits, floating);
    if (!imaginary) return r;
    number2_t i = component(imaginary, bits, floating);
    number2_t result = num2_create_from_parts(r, i);
    num2_destroy(&r); num2_destroy(&i);
    return result;
}

static void check(sqlite3_stmt *row, size_t bits, bool floating)
{
    NUM2_SCOPE(scope);
    require(scope != NULL, "ordinary public Lambert fixture scope");
    require(!num2_set_default_prec_bits(bits), "fixture precision");
    number2_t inputs[3], held[3];
    bool cartesian = false;
    for (unsigned k = 0; k < 3; ++k) {
        const char *real = (const char *)sqlite3_column_text(row, 1 + 2 * k);
        const char *imaginary = (const char *)sqlite3_column_text(row, 2 + 2 * k);
        cartesian = cartesian || imaginary;
        inputs[k] = operand(real, imaginary, bits, floating); held[k] = num2_clone(inputs[k]);
        require(num2_is_valid(inputs[k]) && num2_is_valid(held[k]), "original source and independent clone");
    }
    unsigned weight = (unsigned)sqlite3_column_int(row, 7);
    int order = sqlite3_column_int(row, 8);
    const char *count_text = (const char *)sqlite3_column_text(row, 9);
    size_t count = !strcmp(count_text, "inf") ? SIZE_MAX : (size_t)strtoull(count_text, NULL, 10);
    number2_t selectors[3] = {num2_create_from_long((long)weight), num2_create_from_long(order),
                               num2_create_from_string(count_text)};
    bool valid = sqlite3_column_int(row, 10);
    const char *exact_real = (const char *)sqlite3_column_text(row, 11);
    const char *exact_imaginary = (const char *)sqlite3_column_text(row, 12);
    mpfr_t expected[2], wider[2], actual;
    for (unsigned c = 0; c < 2; ++c) { mpfr_init2(expected[c], bits); mpfr_init2(wider[c], bits); }
    mpfr_init2(actual, bits);
    bool literal = valid && exact_real && (!floating || selected <= 5 || (selected >= 50 && selected <= 58));
    if (literal) {
        mpq_t q;
        mpq_init(q);
        for (unsigned c = 0; c < 2; ++c) {
            const char *literal_text = c ? exact_imaginary ? exact_imaginary : "0" : exact_real;
            require(!mpq_set_str(q, literal_text, 10), "independent exact SQL expectation");
            mpq_canonicalize(q); mpfr_set_q(expected[c], q, MPFR_RNDN);
        }
        mpq_clear(q);
    } else if (valid) {
        require(test_lambert_sum_reference(inputs, weight, order, count, cartesian, 512, expected[0], expected[1]),
                "first independently widened reference");
        require(test_lambert_sum_reference(inputs, weight, order, count, cartesian, 768, wider[0], wider[1]),
                "second independently widened reference");
        for (unsigned c = 0; c < 2; ++c)
            require(mpfr_equal_p(expected[c], wider[c]), "independent reference final roundings agree");
    }
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned selector_style = 0; selector_style < 2; ++selector_style) {
        if (selector_style) {
            for (unsigned k = 0; k < 3; ++k) {
                const char *literal = (const char *)sqlite3_column_text(row, 7 + (int)k);
                number2_t wide = component(literal, bits + 512, true);
                if (num2_is_inf(wide)) {
                    number2_t snapshot = num2_const_prec(wide, bits + 512);
                    num2_destroy(&wide); wide = snapshot;
                }
                require(num2_is_valid(wide) && num2_get_prec_bits(wide) == bits + 512,
                        "selector has a separately wider physical precision");
                num2_destroy(selectors + k); selectors[k] = wide;
            }
        }
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "selected host rounding"); errno = 0;
            number2_t answer = num2_lambert_S(inputs[0], inputs[1], inputs[2], selectors[0], selectors[1], selectors[2]);
            require(num2_is_valid(answer) == valid, "public domain admission");
            if (valid) {
                number2_t copy = num2_clone(answer);
                require(num2_is_valid(copy), "independent public result clone");
                num2_destroy(&answer);
                number2_t coordinates[2] = {num2_real_part(copy), num2_imag_part(copy)};
                num2_destroy(&copy);
                for (unsigned c = 0; c < 2; ++c) {
                    require(test_num2_real_to_mpfr(coordinates[c], actual), "independent complete result coordinate");
                    if (!mpfr_equal_p(actual, expected[c])) {
                        mpfr_fprintf(stderr, "bits=%zu floating=%d coordinate=%u actual=%.60Rg expected=%.60Rg\n",
                                     bits, floating, c, actual, expected[c]);
                        require(false, "complete final coordinate matches the independent reference");
                    }
                    if (num2_get_prec_bits(coordinates[c]))
                        require(num2_get_prec_bits(coordinates[c]) == bits, "actual stored precision matches result budget");
                    num2_destroy(coordinates + c);
                }
                if (!floating && literal) require(num2_is_exact(inputs[0]), "original exact operand remains exact");
            } else require(errno == EDOM || errno == ERANGE, "domain or bounded-convergence failure errno");
            num2_destroy(&answer);
            for (unsigned k = 0; k < 3; ++k)
                require(num2_is_nan(inputs[k]) || num2_eq(inputs[k], held[k]), "original sources unchanged");
            require(fegetround() == modes[mode] && num2_get_default_prec_bits() == bits,
                    "host mode and default precision unchanged");
        }
    }
    require(!fesetround(original_mode), "restore original host rounding");
    for (unsigned c = 0; c < 2; ++c) { mpfr_clear(expected[c]); mpfr_clear(wider[c]); }
    mpfr_clear(actual);
}

int main(void)
{
    size_t saved = num2_get_default_prec_bits();
    const char *only = getenv("NUMBER2_LAMBERT_SUM_CASE");
    const char *budget = getenv("NUMBER2_LAMBERT_SUM_BITS");
    size_t selected_bits = budget ? (size_t)strtoull(budget, NULL, 10) : 0;
    require(!budget || (selected_bits > 0 && selected_bits <= 8192), "selected result budget");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "persistent public Lambert database");
    const char *query = only ? "SELECT * FROM lambert_sum_case WHERE id=?1" : "SELECT * FROM lambert_sum_case ORDER BY id";
    require(sqlite3_prepare_v2(database, query, -1, &rows, NULL) == SQLITE_OK, "public fixture query");
    if (only) require(sqlite3_bind_int64(rows, 1, (sqlite3_int64)strtoull(only, NULL, 10)) == SQLITE_OK,
                      "isolated persistent identity");
    unsigned inspected = 0;
    int status;
    static const size_t budgets[] = {53, 128, 256};
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(rows, 0);
        for (unsigned b = 0; b < (budget ? 1 : sizeof(budgets) / sizeof(*budgets)); ++b)
            for (unsigned floating = 0; floating < 2; ++floating)
                check(rows, budget ? selected_bits : budgets[b], floating);
        printf("public Lambert case=%u passed\n", selected); fflush(stdout); ++inspected;
    }
    require(status == SQLITE_DONE && inspected, "complete selected public fixture inventory");
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!num2_set_default_prec_bits(saved), "restore original precision default");
    printf("Public Lambert: %u fixtures; %u ordinary assertions passed\n", inspected, assertions);
    return 0;
}
