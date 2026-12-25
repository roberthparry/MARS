/**
 * @file test_clausen_order.c
 * @brief Ordinary persistent independent public real Clausen checks in every host rounding mode.
 *
 * Closed zeta/eta identities cover exact named endpoints. Other values use two independently widened
 * established scalar evaluations, importing every original source bit before evaluation. This remains
 * an ordinary developer driver without allocation instrumentation.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "clausen_order_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL real Clausen case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

/* Compare a final independently owned native rounding while preserving every original source. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,orders,real FROM clausen_order_case ORDER BY id", -1,
                              &query, NULL) == SQLITE_OK, "persistent private-family fixtures");
    size_t saved = num_get_default_prec_bits(), saved_reference = legacy_num_get_default_prec_bits();
    int row;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER_CLAUSEN_ORDER_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        size_t bits = (size_t)sqlite3_column_int(query, 1);
        unsigned long order = (unsigned long)sqlite3_column_int(query, 2);
        const char *literal = (const char *)sqlite3_column_text(query, 3);
        require(!num_set_default_prec_bits(bits), "source precision");
        number_t source = {0};
        if (*literal == '@') require(num_constant_value(literal + 1, &source), "named original source");
        else source = num_create_from_string(literal);
        require(num_is_valid(source), "complete original angle");
        number_t before = num_clone(source);
        mpfr_t actual, expected, wider;
        mpfr_inits2((mpfr_prec_t)bits, actual, expected, wider, (mpfr_ptr)0);
        require(test_clausen_order_reference(expected, source, literal, order, 512) &&
                test_clausen_order_reference(wider, source, literal, order, 1024) &&
                mpfr_equal_p(expected, wider), "two independently widened reference roundings");
        static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        int initial_mode = fegetround();
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host rounding direction");
            number_t answer = num_clausen(order, source);
            require(num_is_valid(answer), "enclosed public real result");
            require(test_num_to_mpfr(answer, actual), "copy final candidate bits");
            if (!mpfr_equal_p(actual, expected))
                mpfr_fprintf(stderr, "native=%.48Rg expected=%.48Rg\n", actual, expected);
            require(mpfr_equal_p(actual, expected), "native final rounding matches independent references");
            require(num_get_prec_bits(answer) == bits && num_eq(source, before) && num_get_default_prec_bits() == bits &&
                    fegetround() == modes[mode], "stored result budget, original source and host context");
            if (mpfr_zero_p(expected)) require(mpfr_signbit(actual) == mpfr_signbit(expected), "zero side retained");
            num_destroy(&answer);
        }
        require(!fesetround(initial_mode), "restore host rounding mode");
        mpfr_clears(actual, expected, wider, (mpfr_ptr)0);
        num_destroy(&source); num_destroy(&before);
        printf("PASS public real Clausen case %u\n", selected); fflush(stdout);
    }
    require(row == SQLITE_DONE && !num_set_default_prec_bits(saved) && !legacy_num_set_default_prec_bits(saved_reference),
            "complete fixtures and restore defaults");
    sqlite3_finalize(query); sqlite3_close(database); mpfr_free_cache();
    printf("PASS public real Clausen: %u assertions\n", assertions);
    return 0;
}
