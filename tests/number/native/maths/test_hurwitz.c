/**
 * @file test_hurwitz.c
 * @brief Ordinary persistent accuracy checks for native Hurwitz values and exponent derivatives.
 *
 * Independent established MPFR/MPC-based evaluations at two wider budgets must agree before the candidate
 * is checked. Original exact fractions remain exact during input capture. Host rounding, defaults, stored
 * precision and owning input preservation are checked without allocation interception or memory tools.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>
#include <mpfr.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "hurwitz_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Hurwitz case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

static number_t fixture(sqlite3_stmt *query, int real, int imaginary)
{
    const char *text = (const char *)sqlite3_column_text(query, real);
    number_t value = !strcmp(text, "@pi") ? NUM_PI : num_create_from_string(text);
    if (sqlite3_column_type(query, imaginary) != SQLITE_NULL) {
        number_t ordinate = num_create_from_string((const char *)sqlite3_column_text(query, imaginary));
        number_t result = num_create_from_parts(value, ordinate);
        num_destroy(&value); num_destroy(&ordinate);
        value = result;
    }
    return value;
}

static void mixed_precision(void)
{
    selected = 1000;
    require(!num_set_default_prec_bits(53), "short stored shift precision");
    number_t shift = num_create_from_string("0.75");
    require(!num_set_default_prec_bits(128), "wider stored exponent precision");
    number_t exponent = num_create_from_string("3.25");
    require(!num_set_default_prec_bits(512), "unrelated larger process default");
    number_t exact_value = num_zetah(NUM_TWO, shift), derivative = num_zatahp(exponent, shift);
    require(num_is_valid(exact_value) && num_get_prec_bits(exact_value) == 53,
            "exact exponent does not promote a stored finite shift to the default");
    require(num_is_valid(derivative) && num_get_prec_bits(derivative) == 128,
            "greater stored operand precision wins over an unrelated larger default");
    require(num_get_default_prec_bits() == 512 && num_get_prec_bits(shift) == 53 &&
            num_get_prec_bits(exponent) == 128, "stored sources and default remain unchanged");
    num_destroy(&shift); num_destroy(&exponent); num_destroy(&exact_value); num_destroy(&derivative);
}

/* Keep all ordinary cases serial and restore the caller's process context before returning. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,s_real,s_imag,a_real,a_imag,derivative,domain_error "
                              "FROM hurwitz_case ORDER BY id", -1, &query, NULL) == SQLITE_OK,
            "persistent original-source fixtures");
    size_t saved = num_get_default_prec_bits(), reference_saved = legacy_num_get_default_prec_bits();
    int row;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER_HURWITZ_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        size_t bits = (size_t)sqlite3_column_int(query, 1);
        require(!num_set_default_prec_bits(bits), "source precision");
        number_t s = fixture(query, 2, 3), a = fixture(query, 4, 5);
        number_t before_s = num_clone(s), before_a = num_clone(a);
        bool derivative = sqlite3_column_int(query, 6), invalid = sqlite3_column_int(query, 7);
        require(num_is_valid(s) && num_is_valid(a), "complete original operands");
        if (invalid) {
            errno = 0;
            number_t result = derivative ? num_zatahp(s, a) : num_zetah(s, a);
            require(!num_is_valid(result) && errno == EDOM, "finite pole/domain rejection");
            num_destroy(&result);
        } else {
            mpfr_t expected[2], wider[2], actual;
            mpfr_inits2(bits, expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
            require(test_hurwitz_reference(s, a, derivative, bits + 512, expected[0], expected[1]) &&
                    test_hurwitz_reference(s, a, derivative, bits + 1024, wider[0], wider[1]) &&
                    mpfr_equal_p(expected[0], wider[0]) && mpfr_equal_p(expected[1], wider[1]),
                    "two independently widened final reference roundings");
            static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
            int initial = fegetround();
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]), "host rounding selection");
                number_t result = derivative ? num_zatahp(s, a) : num_zetah(s, a);
                require(num_is_valid(result), "complete native owning result");
                for (unsigned c = 0; c < 2; ++c) {
                    number_t component = c ? num_imag_part(result) : num_real_part(result);
                    require(test_num_real_to_mpfr(component, actual), "complete final native component");
                    if (!mpfr_equal_p(actual, expected[c]))
                        mpfr_fprintf(stderr, "component=%u native=%.60Rg expected=%.60Rg\n", c, actual, expected[c]);
                    require(mpfr_equal_p(actual, expected[c]), "final reference rounding");
                    if (!num_is_exact(component))
                        require(num_get_prec_bits(component) == bits, "physical final component precision");
                    num_destroy(&component);
                }
                require(num_eq(s, before_s) && num_eq(a, before_a) &&
                        num_get_default_prec_bits() == bits && fegetround() == modes[mode],
                        "original operands/default/host context unchanged");
                num_destroy(&result);
            }
            require(!fesetround(initial), "host rounding restored");
            mpfr_clears(expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
        }
        num_destroy(&s); num_destroy(&a); num_destroy(&before_s); num_destroy(&before_a);
        fprintf(stdout, "Passed Hurwitz case=%u\n", selected); fflush(stdout);
    }
    require(row == SQLITE_DONE, "complete persistent inventory");
    sqlite3_finalize(query); sqlite3_close(database);
    const char *only = getenv("NUMBER_HURWITZ_CASE");
    if (!only || strtoul(only, NULL, 10) == 1000) mixed_precision();
    num_set_default_prec_bits(saved); legacy_num_set_default_prec_bits(reference_saved);
    printf("Hurwitz: %u ordinary assertions passed\n", assertions);
    return 0;
}
