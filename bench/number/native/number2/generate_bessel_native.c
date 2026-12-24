/**
 * @file generate_bessel_native.c
 * @brief Persist independent complete-bit cylinder answers for ordinary native regression tests.
 *
 * This optional benchmark utility keeps every original catalogue identity and its construction policy.
 * Separately widened reference calculations must agree before a rounded answer is recorded. It also
 * records mixed stored/default precision fixtures. Ordinary tests consume the catalogue without
 * compiling or linking the reference numerical libraries used only by this utility.
 */
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "bessel_reference.h"

static unsigned identity;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Cylinder reference generation failed at case %u\n", identity);
        exit(1);
    }
}

static void print_component(mpfr_srcptr value)
{
    mpz_t significand;
    mpz_init(significand);
    mpfr_exp_t scale = mpfr_zero_p(value) ? 0 : mpfr_get_z_2exp(significand, value);
    bool negative = mpfr_signbit(value) != 0;
    mpz_abs(significand, significand);
    char *hex = mpz_get_str(NULL, 16, significand);
    require(hex != NULL);
    printf(",'%s',%ld,%u", hex, (long)scale, negative);
    free(hex);
    mpz_clear(significand);
}

static void reference(bessel_fixture_t *fixture, mpc_ptr result)
{
    bool (*evaluate)(number2_t, number2_t, bool, size_t, mpc_ptr) = fixture->family >= 4 ?
        test_bessel_second_reference : fixture->struve ? test_struve_reference : test_bessel_reference;
    mpc_t confirmed;
    mpc_init2(confirmed, fixture->precision);
    require(evaluate(fixture->order, fixture->argument, fixture->modified, 256, result) &&
            evaluate(fixture->order, fixture->argument, fixture->modified, 512, confirmed) && !mpc_cmp(result, confirmed));
    mpc_clear(confirmed);
}

static void emit_case(unsigned id)
{
    identity = id;
    bessel_fixture_t fixture = {0};
    require(test_bessel_fixture_load(id, &fixture));
    mpc_t expected;
    mpc_init2(expected, fixture.precision);
    if (fixture.domain_error)
        mpc_set_ui(expected, 0, MPC_RNDNN);
    else
        reference(&fixture, expected);
    printf("INSERT INTO bessel_expected_case VALUES(%u", id);
    print_component(mpc_realref(expected));
    print_component(mpc_imagref(expected));
    puts(") ON CONFLICT(id) DO UPDATE SET real_significand=excluded.real_significand,"
         "real_scale=excluded.real_scale,real_negative=excluded.real_negative,"
         "imaginary_significand=excluded.imaginary_significand,imaginary_scale=excluded.imaginary_scale,"
         "imaginary_negative=excluded.imaginary_negative;");
    mpc_clear(expected);
    num2_destroy(&fixture.order);
    num2_destroy(&fixture.argument);
}

static void emit_precision(size_t stored, size_t standard, unsigned family, unsigned id)
{
    identity = id;
    size_t output = stored > standard ? stored : standard;
    require(!num2_set_default_prec_bits(stored));
    bessel_fixture_t fixture = {.family = family, .precision = output, .modified = family == 5};
    fixture.order = num2_create_from_long(1);
    fixture.argument = num2_create_from_string("0.1");
    require(num2_is_valid(fixture.argument) && !num2_set_default_prec_bits(standard));
    mpc_t expected;
    mpc_init2(expected, output);
    reference(&fixture, expected);
    printf("INSERT INTO bessel_precision_case VALUES(%u,%u,%zu,%zu", id, family, stored, standard);
    print_component(mpc_realref(expected));
    print_component(mpc_imagref(expected));
    puts(") ON CONFLICT(id) DO UPDATE SET family=excluded.family,stored=excluded.stored,"
         "standard=excluded.standard,real_significand=excluded.real_significand,real_scale=excluded.real_scale,"
         "real_negative=excluded.real_negative,imaginary_significand=excluded.imaginary_significand,"
         "imaginary_scale=excluded.imaginary_scale,imaginary_negative=excluded.imaginary_negative;");
    mpc_clear(expected);
    num2_destroy(&fixture.order);
    num2_destroy(&fixture.argument);
}

int main(void)
{
    puts("-- Every previous cylinder identity retained; two independently widened answers agree.");
    puts("CREATE TABLE IF NOT EXISTS bessel_expected_case (id INTEGER PRIMARY KEY REFERENCES bessel_case(id),"
         "real_significand TEXT NOT NULL,real_scale INTEGER NOT NULL,real_negative INTEGER NOT NULL,"
         "imaginary_significand TEXT NOT NULL,imaginary_scale INTEGER NOT NULL,imaginary_negative INTEGER NOT NULL);");
    puts("CREATE TABLE IF NOT EXISTS bessel_precision_case (id INTEGER PRIMARY KEY,family INTEGER NOT NULL,"
         "stored INTEGER NOT NULL,standard INTEGER NOT NULL,real_significand TEXT NOT NULL,"
         "real_scale INTEGER NOT NULL,real_negative INTEGER NOT NULL,imaginary_significand TEXT NOT NULL,"
         "imaginary_scale INTEGER NOT NULL,imaginary_negative INTEGER NOT NULL);");
    size_t previous = num2_get_default_prec_bits();
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id FROM bessel_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW)
        emit_case((unsigned)sqlite3_column_int64(rows, 0));
    require(status == SQLITE_DONE);
    sqlite3_finalize(rows);
    sqlite3_close(database);
    for (unsigned direction = 0; direction < 2; ++direction)
        for (unsigned family = 4; family <= 5; ++family)
            emit_precision(direction ? 128 : 53, direction ? 53 : 128, family, 1 + direction * 2 + family - 4);
    require(!num2_set_default_prec_bits(previous));
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
