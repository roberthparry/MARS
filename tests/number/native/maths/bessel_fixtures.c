/**
 * @file bessel_fixtures.c
 * @brief Read-only indexed original Bessel inputs shared by local tests and timings.
 *
 * Exact fractions and decimal dyadics keep their ordinary public construction policy. Explicit
 * Cartesian containers preserve separately captured coordinates and zero signs. Loading never
 * creates, synchronises or changes the persistent fixture catalogue.
 */
#include <sqlite3.h>
#include <stdlib.h>

#include "number2-t.h"
#include "bessel_fixture.h"

static number2_t operand(const char *real_text, const char *imaginary_text)
{
    number2_t real = num2_create_from_string(real_text);
    if (!imaginary_text) return real;
    number2_t imaginary = num2_create_from_string(imaginary_text);
    number2_t result = num2_is_valid(real) && num2_is_valid(imaginary) ?
                       num2_create_from_parts(real, imaginary) : (number2_t){0};
    num2_destroy(&real);
    num2_destroy(&imaginary);
    return result;
}

/* Preserve complete original input policy outside every timed mathematical call. */
bool test_bessel_fixture_load(unsigned id, bessel_fixture_t *fixture)
{
    if (!id || !fixture) return false;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    const char *path = getenv("NUMBER2_BESSEL_NATIVE_FIXTURE");
    if (!path)
        path = "tests/tests.db";
    bool ok = sqlite3_open_v2(path, &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
              sqlite3_prepare_v2(database, "SELECT family,precision,order_real,order_imaginary,"
                                "argument_real,argument_imaginary,domain_error FROM bessel_case WHERE id=?1",
                                -1, &row, NULL) == SQLITE_OK && sqlite3_bind_int64(row, 1, id) == SQLITE_OK &&
              sqlite3_step(row) == SQLITE_ROW;
    if (ok) {
        fixture->id = id;
        int family = sqlite3_column_int(row, 0);
        if (family < 0 || family > 5) { sqlite3_finalize(row); sqlite3_close(database); return false; }
        fixture->family = (unsigned)family;
        fixture->modified = (family & 1) != 0;
        fixture->struve = family >= 2 && family < 4;
        fixture->precision = (size_t)sqlite3_column_int64(row, 1);
        fixture->order_cartesian = sqlite3_column_type(row, 3) != SQLITE_NULL;
        fixture->argument_cartesian = sqlite3_column_type(row, 5) != SQLITE_NULL;
        fixture->cartesian = fixture->order_cartesian || fixture->argument_cartesian;
        fixture->domain_error = sqlite3_column_int(row, 6) != 0;
        ok = !num2_set_default_prec_bits(fixture->precision);
        if (ok) {
            fixture->order = operand((const char *)sqlite3_column_text(row, 2),
                                     (const char *)sqlite3_column_text(row, 3));
            fixture->argument = operand((const char *)sqlite3_column_text(row, 4),
                                        (const char *)sqlite3_column_text(row, 5));
            ok = num2_is_valid(fixture->order) && num2_is_valid(fixture->argument);
        }
    }
    sqlite3_finalize(row);
    sqlite3_close(database);
    if (!ok) { num2_destroy(&fixture->order); num2_destroy(&fixture->argument); }
    return ok;
}
