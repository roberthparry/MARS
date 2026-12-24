/**
 * @file observation_fixtures.c
 * @brief Read-only SQL observation cases shared by tests and query benchmarks.
 *
 * Literal operands and expected native observations remain in the persistent catalogue, synchronised
 * explicitly from its maintained SQL. Builds never create or update the database. Construction uses
 * the recorded precision only temporarily, and every SQLite resource expires before an owner returns.
 */
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "observation_fixtures.h"

static bool prepare(const char *sql, sqlite3 **database, sqlite3_stmt **statement)
{
    bool ok = sqlite3_open_v2("tests/tests.db", database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
              sqlite3_prepare_v2(*database, sql, -1, statement, NULL) == SQLITE_OK;
    if (!ok) errno = EINVAL;
    return ok;
}

/* Catalogue iteration retains identities and gaps without manufacturing fixture rows. */
bool test_observation_fixture_next(unsigned after, unsigned *id)
{
    if (!id) { errno = EINVAL; return false; }
    sqlite3 *database = NULL;
    sqlite3_stmt *statement = NULL;
    bool ok = prepare("SELECT id FROM observation_case WHERE id>?1 ORDER BY id LIMIT 1", &database, &statement);
    unsigned next = 0;
    if (ok) ok = sqlite3_bind_int64(statement, 1, after) == SQLITE_OK;
    if (ok) {
        int status = sqlite3_step(statement);
        if (status == SQLITE_ROW) {
            sqlite3_int64 value = sqlite3_column_int64(statement, 0);
            ok = value > 0 && value <= UINT_MAX;
            if (ok) next = (unsigned)value;
        } else ok = status == SQLITE_DONE;
    }
    sqlite3_finalize(statement); sqlite3_close(database);
    if (ok) *id = next;
    else errno = EINVAL;
    return ok;
}

/* Public constructors capture every literal before the query's borrowed SQLite text expires. */
bool test_observation_fixture_load(unsigned id, test_observation_fixture_t *fixture)
{
    if (!id || !fixture) { errno = EINVAL; return false; }
    sqlite3 *database = NULL;
    sqlite3_stmt *statement = NULL;
    test_observation_fixture_t candidate = {.id = id};
    number2_t real = {0}, imaginary = {0};
    size_t original_precision = num2_get_default_prec_bits();
    bool ok = prepare("SELECT name,precision,real,imaginary,exponent,sign,mantissa_bits,mantissa "
                      "FROM observation_case WHERE id=?1", &database, &statement);
    if (ok) ok = sqlite3_bind_int64(statement, 1, id) == SQLITE_OK && sqlite3_step(statement) == SQLITE_ROW;
    if (ok) {
        const char *name = (const char *)sqlite3_column_text(statement, 0);
        const char *real_text = (const char *)sqlite3_column_text(statement, 2);
        const char *imaginary_text = (const char *)sqlite3_column_text(statement, 3);
        candidate.cartesian = imaginary_text != NULL;
        sqlite3_int64 precision = sqlite3_column_int64(statement, 1);
        sqlite3_int64 exponent = sqlite3_column_int64(statement, 4);
        sqlite3_int64 sign = sqlite3_column_int64(statement, 5);
        sqlite3_int64 bits = sqlite3_column_int64(statement, 6);
        ok = name && strlen(name) < sizeof(candidate.name) && real_text && precision > 0 && bits >= 0 &&
             exponent >= LONG_MIN && exponent <= LONG_MAX && sign >= -1 && sign <= 1;
        if (ok) {
            candidate.precision = (size_t)precision; candidate.exponent = (long)exponent;
            candidate.sign = (short)sign; candidate.bits = (size_t)bits;
            memcpy(candidate.name, name, strlen(name) + 1);
            ok = !num2_set_default_prec_bits(candidate.precision);
        }
        if (ok) {
            real = num2_create_from_string(real_text);
            if (imaginary_text) imaginary = num2_create_from_string(imaginary_text);
            ok = num2_is_valid(real) && (!imaginary_text || num2_is_valid(imaginary));
            if (ok && imaginary_text) candidate.value = num2_create_from_parts(real, imaginary);
            else if (ok) { candidate.value = real; real = (number2_t){0}; }
            ok = ok && num2_is_valid(candidate.value);
        }
        if (ok && sqlite3_column_type(statement, 7) != SQLITE_NULL) {
            const char *text = (const char *)sqlite3_column_text(statement, 7);
            char *end = NULL;
            errno = 0;
            unsigned long long value = text ? strtoull(text, &end, 10) : 0;
            ok = text && *text && end && !*end && !errno && value <= UINT64_MAX;
            if (ok) { candidate.mantissa = (uint64_t)value; candidate.has_mantissa = true; }
        }
    }
    int error = errno;
    if (num2_set_default_prec_bits(original_precision)) ok = false;
    num2_destroy(&real); num2_destroy(&imaginary);
    sqlite3_finalize(statement); sqlite3_close(database);
    if (ok) *fixture = candidate;
    else { test_observation_fixture_clear(&candidate); errno = error ? error : EINVAL; }
    return ok;
}

/* Explicit fixture release follows the numerical operand's ordinary scope policy. */
void test_observation_fixture_clear(test_observation_fixture_t *fixture)
{
    if (!fixture) return;
    num2_destroy(&fixture->value);
    *fixture = (test_observation_fixture_t){0};
}
