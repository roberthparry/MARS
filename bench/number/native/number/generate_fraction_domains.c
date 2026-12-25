/**
 * @file generate_fraction_domains.c
 * @brief Optional established-Number expectations for exact-integer eligibility from fraction inputs.
 *
 * All four original signed integral and non-integral fractions exercise the same thirteen domain
 * operations. Stored values retain the established result and eligibility; modulo records only
 * eligibility because the numerical modules document different residue sign conventions. No Number
 * operation is called. This utility writes SQL and never runs during ordinary tests or builds.
 */
#include <sqlite3.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "string-t.h"
#include "legacy_number-t.h"

static unsigned identity;

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Fraction domain reference failed at input identity %u\n", identity);
        exit(1);
    }
}

static void emit_owner(unsigned operation, legacy_number_t value)
{
    bool valid = !legacy_num_is_nan(value);
    string_t *text = valid && operation != 7 ? legacy_num_to_string(value) : NULL;
    require(!valid || operation == 7 || text);
    char *quoted = text ? sqlite3_mprintf("%Q", string_c_str(text)) : NULL;
    require(!text || quoted);
    printf("INSERT INTO fraction_integer_domain_expected VALUES(%u,%u,%u,%s);\n",
            identity, operation, valid, quoted ? quoted : "NULL");
    sqlite3_free(quoted);
    string_free(text);
    legacy_num_destroy(&value);
}

/* Persist the exact original domain comparisons without evaluating the candidate implementation. */
int main(void)
{
    static legacy_number_t (*const unary[])(legacy_number_t) = {legacy_num_partition, legacy_num_next_prime, legacy_num_prev_prime, legacy_num_isqrt};
    static legacy_number_t (*const binary[])(legacy_number_t, legacy_number_t) = {legacy_num_gcd, legacy_num_lcm, legacy_num_modinv};
    puts("-- Original established-Number eligibility and exact integer results for signed fraction inputs.");
    puts("CREATE TABLE IF NOT EXISTS fraction_integer_domain_expected ("
         "id INTEGER NOT NULL REFERENCES fraction_integer_domain_case(id),operation INTEGER NOT NULL,"
         "valid INTEGER NOT NULL,integer_value TEXT,PRIMARY KEY(id,operation));");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,input FROM fraction_integer_domain_case ORDER BY id",
                    -1, &rows, NULL) == SQLITE_OK);
    legacy_number_t modulus = legacy_num_create_from_long(3);
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        legacy_number_t input = legacy_num_create_from_string((const char *)sqlite3_column_text(rows, 1));
        require(!legacy_num_is_nan(input));
        for (unsigned operation = 0; operation < sizeof(unary) / sizeof(*unary); ++operation)
            emit_owner(operation, unary[operation](input));
        for (unsigned operation = 0; operation < sizeof(binary) / sizeof(*binary); ++operation)
            emit_owner(operation + 4, binary[operation](input, modulus));
        emit_owner(7, legacy_num_mod(input, modulus));
        emit_owner(8, legacy_num_powmod(input, modulus, modulus));
        emit_owner(9, legacy_num_powmod(modulus, input, modulus));
        emit_owner(10, legacy_num_powmod(modulus, modulus, input));
        printf("INSERT INTO fraction_integer_domain_expected VALUES(%u,11,1,'%d');\n", identity, legacy_num_is_prime(input));
        printf("INSERT INTO fraction_integer_domain_expected VALUES(%u,12,1,'%d');\n", identity, (int)legacy_num_prove_prime(input));
        legacy_num_destroy(&input);
        ++count;
    }
    legacy_num_destroy(&modulus);
    require(status == SQLITE_DONE && count == 4 && sqlite3_finalize(rows) == SQLITE_OK &&
            sqlite3_close(database) == SQLITE_OK);
    return fflush(stdout) == EOF || ferror(stdout);
}
