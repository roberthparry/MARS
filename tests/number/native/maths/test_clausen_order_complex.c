/**
 * @file test_clausen_order_complex.c
 * @brief Ordinary persistent accuracy checks for public principal Clausen-order continuation.
 *
 * Both original source coordinates survive evaluation. Two independently widened established
 * evaluations determine each final rounding, while structural named symmetry defines exact zeros.
 * These checks use ordinary owners and no memory instrumentation or allocation-failure wrappers.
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
#include "clausen_order_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex Clausen case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

static number2_t literal(const char *text)
{
    number2_t value = {0};
    if (*text == '@') require(num2_constant_value(text + 1, &value), "named original component");
    else value = num2_create_from_string(text);
    require(num2_is_valid(value), "original component owner");
    return value;
}

/* Preserve component precision and original-source lifetime through independent Cartesian roundings. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,orders,real,imaginary,domain_error "
                              "FROM clausen_order_complex_case ORDER BY id", -1, &query, NULL) == SQLITE_OK,
            "persistent holomorphic fixtures");
    size_t saved = num2_get_default_prec_bits(), saved_reference = num_get_default_prec_bits();
    int row;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER2_CLAUSEN_ORDER_COMPLEX_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        size_t bits = (size_t)sqlite3_column_int(query, 1);
        unsigned long order = (unsigned long)sqlite3_column_int(query, 2);
        const char *real_literal = (const char *)sqlite3_column_text(query, 3);
        require(!num2_set_default_prec_bits(bits), "source/default precision");
        number2_t real = literal(real_literal), imaginary = literal((const char *)sqlite3_column_text(query, 4));
        number2_t source = num2_create_from_parts(real, imaginary), before = num2_clone(source);
        mpfr_t expected[2], wider[2], actual;
        mpfr_inits2((mpfr_prec_t)bits, expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
        bool domain_error = sqlite3_column_int(query, 5) != 0;
        if (!domain_error) {
            require(test_clausen_order_complex_reference(expected[0], expected[1], source, real_literal, order, 512) &&
                    test_clausen_order_complex_reference(wider[0], wider[1], source, real_literal, order, 1024),
                    "two independent reference budgets");
        }
        static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        int initial_mode = fegetround();
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host direction");
            errno = 0;
            number2_t result = num2_clausen(order, source);
            if (domain_error) require(!num2_is_valid(result) && (errno == EDOM || errno == EINVAL), "finite domain failure");
            else {
                require(num2_is_valid(result), "principal public result");
                number2_t parts[2] = {num2_real_part(result), num2_imag_part(result)};
                for (unsigned c = 0; c < 2; ++c) {
                    require(mpfr_equal_p(expected[c], wider[c]), "independent final reference agreement");
                    require(test_num2_to_mpfr(parts[c], actual), "every final stored component bit");
                    if (!mpfr_equal_p(actual, expected[c]))
                        mpfr_fprintf(stderr, "component=%u native=%.48Rg reference=%.48Rg\n", c, actual, expected[c]);
                    require(mpfr_equal_p(actual, expected[c]) && num2_get_prec_bits(parts[c]) == bits,
                            "native component rounding and stored precision");
                }
                num2_destroy(parts); num2_destroy(parts + 1);
            }
            require(fegetround() == modes[mode], "host direction unchanged");
            num2_destroy(&result);
        }
        require(!fesetround(initial_mode), "restore host mode");
        mpfr_clears(expected[0], expected[1], wider[0], wider[1], actual, (mpfr_ptr)0);
        require(num2_eq(source, before) && num2_get_default_prec_bits() == bits, "source and context unchanged");
        num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&source); num2_destroy(&before);
        printf("PASS public complex Clausen case %u\n", selected); fflush(stdout);
    }
    require(row == SQLITE_DONE && !num2_set_default_prec_bits(saved) && !num_set_default_prec_bits(saved_reference),
            "complete fixtures and restore defaults");
    sqlite3_finalize(query); sqlite3_close(database); mpfr_free_cache();
    printf("PASS public complex Clausen: %u assertions\n", assertions);
    return 0;
}
