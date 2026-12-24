/**
 * @file test_clausen_integer_sum.c
 * @brief Independent ordinary error-radius checks for shared integer reciprocal-power sums.
 *
 * Persistent shifts one, one half and two have separate MPFR zeta definitions. Both reference
 * budgets must fall inside the native work radius, which is checked without rounding away a stored
 * candidate bit. Stateful failures preserve the caller's radius destination. No memory tools are used.
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>
#include <gmp.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_ZETA_INTERNAL_ACCESS
#include "number2_zeta_internal.h"
#include "test_numeric_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Clausen integer sum case=%u assertion=%u errno=%d: %s\n", selected, assertions, errno, message);
        exit(1);
    }
}

static void reference(mpfr_ptr output, unsigned power, number2_t shift)
{
    mpfr_zeta_ui(output, power, MPFR_RNDN);
    if (num2_eq(shift, NUM2_HALF)) {
        mpfr_t factor;
        mpfr_init2(factor, mpfr_get_prec(output));
        mpfr_set_ui_2exp(factor, 1, power, MPFR_RNDN);
        mpfr_sub_ui(factor, factor, 1, MPFR_RNDN);
        mpfr_mul(output, output, factor, MPFR_RNDN);
        mpfr_clear(factor);
    } else if (num2_eq(shift, NUM2_TWO)) mpfr_sub_ui(output, output, 1, MPFR_RNDN);
}

/* Capture each native working owner exactly before comparing its documented absolute error interval. */
int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,power,shift FROM clausen_integer_sum_case ORDER BY id", -1,
                               &query, NULL) == SQLITE_OK, "persistent positive-power fixtures");
    size_t saved = num2_get_default_prec_bits();
    int row;
    unsigned count = 0;
    while ((row = sqlite3_step(query)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(query, 0);
        const char *only = getenv("NUMBER2_CLAUSEN_SUM_CASE");
        if (only && selected != strtoul(only, NULL, 10)) continue;
        ++count;
        size_t bits = (size_t)sqlite3_column_int(query, 1), working = bits + 128;
        unsigned power = (unsigned)sqlite3_column_int(query, 2);
        require(!num2_set_default_prec_bits(bits), "fixture precision");
        number2_t source = num2_create_from_string((const char *)sqlite3_column_text(query, 3));
        require(num2_is_valid(source), "complete original shift");
        numr_t real = num2_real_borrow(source);
        numf_t *owned = NULL;
        const numf_t *captured = numr_float_operand(&real, working, &owned);
        require(captured != NULL, "native guarded capture");
        __int128 error = 12345;
        errno = 0;
        numf_t *value = numf_hurwitz_integer_work(captured, power, working, &error);
        bool invalid = num2_sign(source) <= 0 || power < 2;
        if (invalid) require(!value && error == 12345 && (errno == EINVAL || errno == EDOM), "transactional domain failure");
        else {
            require(value && error >= LONG_MIN && error <= LONG_MAX, "working owner and finite error exponent");
            number2_t candidate = num2_float_publish(value);
            value = NULL;
            mpfr_prec_t precision = (mpfr_prec_t)(working + power + 1024);
            mpfr_t actual, expected, wider, distance, radius, first_round, second_round;
            mpfr_inits2(precision, actual, expected, distance, radius, (mpfr_ptr)0);
            mpfr_init2(wider, precision + 512);
            mpfr_inits2((mpfr_prec_t)working + 256, first_round, second_round, (mpfr_ptr)0);
            require(test_num2_to_mpfr(candidate, actual), "capture every stored candidate bit");
            reference(expected, power, source); reference(wider, power, source);
            mpfr_set(first_round, expected, MPFR_RNDN); mpfr_set(second_round, wider, MPFR_RNDN);
            require(mpfr_equal_p(first_round, second_round), "independently widened coefficient reference agreement");
            mpfr_sub(distance, actual, expected, MPFR_RNDU); mpfr_abs(distance, distance, MPFR_RNDU);
            mpfr_set_ui_2exp(radius, 1, (long)error, MPFR_RNDN);
            if (mpfr_greater_p(distance, radius))
                mpfr_fprintf(stderr, "value=%.40Rg reference=%.40Rg distance=%.8Rg radius=2^%ld\n",
                             actual, expected, distance, (long)error);
            require(mpfr_lessequal_p(distance, radius), "first independent result lies within native radius");
            mpfr_sub(distance, actual, wider, MPFR_RNDU); mpfr_abs(distance, distance, MPFR_RNDU);
            require(mpfr_lessequal_p(distance, radius), "wider independent result lies within native radius");
            require(error < -(long)bits + 8, "work radius is useful at the requested coefficient budget");
            mpfr_clears(actual, expected, wider, distance, radius, first_round, second_round, (mpfr_ptr)0);
            num2_destroy(&candidate);
        }
        numf_free(value); numf_free(owned); num2_destroy(&source);
        printf("PASS Clausen integer sum case %u\n", selected); fflush(stdout);
    }
    require(row == SQLITE_DONE && count && !num2_set_default_prec_bits(saved), "complete fixtures and restore default");
    sqlite3_finalize(query); sqlite3_close(database); mpfr_free_cache();
    printf("PASS native integer sum: %u assertions\n", assertions);
    return 0;
}
