/**
 * @file test_polylog_integer.c
 * @brief Ordinary persistent original-source integer polylogarithm and chi accuracy checks.
 *
 * Two independently widened reference budgets must agree before checking the native public result.
 * Fixtures retain scalar and Cartesian branch policies, exact fractions, tiny endpoint offsets and
 * invalid orders. Each valid input runs in all four host rounding modes without allocation instrumentation.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#include "polylog_integer_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL integer polylog case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

/* Reference budgets and every original operand remain separate from final candidate evaluation. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,orders,real,imaginary,chi,domain_error "
                              "FROM polylog_integer_case ORDER BY id", -1, &query, NULL) == SQLITE_OK,
            "persistent original-source fixtures");
    size_t saved = num2_get_default_prec_bits(), reference_saved = num_get_default_prec_bits();
    int row;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER2_POLYLOG_INTEGER_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        size_t bits = (size_t)sqlite3_column_int(query, 1);
        require(!num2_set_default_prec_bits(bits), "source precision");
        number2_t order = num2_create_from_string((const char *)sqlite3_column_text(query, 2));
        number2_t source = num2_create_from_string((const char *)sqlite3_column_text(query, 3));
        bool cartesian = sqlite3_column_type(query, 4) != SQLITE_NULL;
        bool chi = sqlite3_column_int(query, 5), invalid = sqlite3_column_int(query, 6);
        if (cartesian) {
            number2_t imaginary = num2_create_from_string((const char *)sqlite3_column_text(query, 4));
            number2_t joined = num2_create_from_parts(source, imaginary);
            num2_destroy(&source); num2_destroy(&imaginary); source = joined;
        }
        require(num2_is_valid(order) && num2_is_valid(source), "complete original operands");
        number2_t before = num2_clone(source), order_before = num2_clone(order);
        if (invalid) {
            number2_t result = chi ? num2_legendre_chi(order, source) : num2_polylog(order, source);
            require(!num2_is_valid(result), "finite-only order/domain rejection");
            num2_destroy(&result);
        } else {
            long index = strtol((const char *)sqlite3_column_text(query, 2), NULL, 10);
            number2_t exact_index = num2_create_from_long(index);
            require(num2_eq(order, exact_index), "exact mathematical fixture order, including floating storage");
            num2_destroy(&exact_index);
            mpfr_t expected[2], wider[2], actual;
            mpfr_inits2(bits, expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
            require(test_polylog_integer_reference(expected[0], expected[1], source, (unsigned)index, chi, cartesian, 512) &&
                    test_polylog_integer_reference(wider[0], wider[1], source, (unsigned)index, chi, cartesian, 1024) &&
                    mpfr_equal_p(expected[0], wider[0]) && mpfr_equal_p(expected[1], wider[1]),
                    "two independently widened final reference roundings");
            static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
            int initial = fegetround();
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]), "host rounding selection");
                number2_t result = chi ? num2_legendre_chi(order, source) : num2_polylog(order, source);
                require(num2_is_valid(result), "complete native owning result");
                for (unsigned c = 0; c < 2; ++c) {
                    number2_t component = c ? num2_imag_part(result) : num2_real_part(result);
                    require(test_num2_real_to_mpfr(component, actual), "complete final native component");
                    if (!mpfr_equal_p(actual, expected[c]))
                        mpfr_fprintf(stderr, "component=%u native=%.55Rg expected=%.55Rg\n", c, actual, expected[c]);
                    require(mpfr_equal_p(actual, expected[c]), "final rounding agrees with independent reference");
                    if (cartesian && mpfr_zero_p(expected[c]))
                        require(mpfr_signbit(actual) == mpfr_signbit(expected[c]), "explicit zero side retained");
                    if (!num2_is_exact(component)) require(num2_get_prec_bits(component) == bits, "physical result budget");
                    num2_destroy(&component);
                }
                require(num2_eq(source, before) && num2_eq(order, order_before) &&
                        num2_get_default_prec_bits() == bits && fegetround() == modes[mode],
                        "source/order/default/host context unchanged");
                num2_destroy(&result);
            }
            require(!fesetround(initial), "host rounding restored");
            mpfr_clears(expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
        }
        num2_destroy(&order); num2_destroy(&source); num2_destroy(&before); num2_destroy(&order_before);
        printf("PASS integer polylog case %u\n", selected); fflush(stdout);
    }
    require(row == SQLITE_DONE && !num2_set_default_prec_bits(saved) && !num_set_default_prec_bits(reference_saved),
            "complete fixtures and restore defaults");
    sqlite3_finalize(query); sqlite3_close(database); mpfr_free_cache();
    printf("PASS integer polylog: %u assertions\n", assertions);
    return 0;
}
