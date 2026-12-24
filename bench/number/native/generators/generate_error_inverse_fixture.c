/**
 * @file generate_error_inverse_fixture.c
 * @brief Explicit developer generation of a durable independent exact-tail root fixture.
 *
 * Two restarted alternating-series MPC references must give identical8192-bit roots. Their
 * common result is stored as exact hexadecimal text in a local SQLite fixture. This executable
 * is run explicitly, never by a build, installation, application launch or ordinary test.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>

#define MARS_COMPLEX_ERROR_INVERSE_REFERENCE_ACCESS
#include "complex_error_inverse_reference.h"

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL independent tail fixture: %s\n", message);
        exit(1);
    }
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    mpc_t input, first, second;
    mpc_init2(input, 12288);
    mpc_init2(first, 8192);
    mpc_init2(second, 8192);
    require(!mpfr_set_str(mpc_realref(input), "1e-1000", 10, MPFR_RNDN), "capture decimal probability");
    mpfr_neg(mpc_imagref(input), mpc_realref(input), MPFR_RNDN);
    require(complex_inverse_reference(first, input, true, 512), "first independent restart");
    puts("completed independent tail restart512");
    fflush(stdout);
    require(complex_inverse_reference(second, input, true, 1024), "second independent restart");
    require(mpc_cmp(first, second) == 0 && mpfr_number_p(mpc_realref(first)) &&
            mpfr_number_p(mpc_imagref(first)) && mpfr_sgn(mpc_realref(first)) > 0 &&
            mpfr_sgn(mpc_imagref(first)) > 0, "finite principal roots agree at8192 bits");
    char *real = NULL, *imaginary = NULL;
    require(mpfr_asprintf(&real, "%Ra", mpc_realref(first)) > 0 &&
            mpfr_asprintf(&imaginary, "%Ra", mpc_imagref(first)) > 0, "exact hexadecimal fixture text");
    sqlite3 *database = NULL;
    require(sqlite3_open_v2(argv[1], &database, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL) == SQLITE_OK,
            "open explicitly generated local fixture");
    const char *schema = "BEGIN IMMEDIATE; CREATE TABLE tail_fixture("
                         "id INTEGER PRIMARY KEY CHECK(id=1), probability TEXT NOT NULL,"
                         "imaginary_probability TEXT NOT NULL, precision INTEGER NOT NULL,"
                         "real TEXT NOT NULL, imaginary TEXT NOT NULL,"
                         "first_extra INTEGER NOT NULL, second_extra INTEGER NOT NULL,"
                         "method TEXT NOT NULL);";
    require(sqlite3_exec(database, schema, NULL, NULL, NULL) == SQLITE_OK, "create fixture transaction");
    sqlite3_stmt *statement = NULL;
    require(sqlite3_prepare_v2(database, "INSERT INTO tail_fixture VALUES"
                                "(1,'1e-1000','-1e-1000',8192,?1,?2,512,1024,'alternating-erf-newton');",
                                -1, &statement, NULL) == SQLITE_OK, "prepare fixture row");
    require(sqlite3_bind_text(statement, 1, real, -1, SQLITE_TRANSIENT) == SQLITE_OK &&
            sqlite3_bind_text(statement, 2, imaginary, -1, SQLITE_TRANSIENT) == SQLITE_OK &&
            sqlite3_step(statement) == SQLITE_DONE, "store independent root");
    sqlite3_finalize(statement);
    require(sqlite3_exec(database, "COMMIT;", NULL, NULL, NULL) == SQLITE_OK, "commit explicit fixture generation");
    require(sqlite3_close(database) == SQLITE_OK, "close fixture");
    mpfr_free_str(real);
    mpfr_free_str(imaginary);
    mpc_clear(input);
    mpc_clear(first);
    mpc_clear(second);
    mpfr_free_cache();
    puts("PASS independent tail fixture: two matching8192-bit restarts");
    return 0;
}
