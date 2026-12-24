/**
 * @file test_complex_root.c
 * @brief Persistent Cartesian square-root precision, exponent-boundary and host-rounding checks.
 *
 * Original binary64 coordinates are captured at each fixture's selected precision. Two independently
 * widened MPC evaluations then check both complete output significands. The database grid straddles
 * the native short-root precision and exponent boundaries, including widely separated coordinates
 * in every quadrant. Ordinary owners are released without allocation interception or memory tools.
 */
#include <errno.h>
#include <gmp.h>
#include <fenv.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static unsigned selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex root case=%u assertion=%u errno=%d: %s\n",
                selected, assertions, errno, message);
        exit(1);
    }
}

static void check(sqlite3_stmt *row)
{
    NUM2_SCOPE(scope);
    size_t precision = (size_t)sqlite3_column_int(row, 1);
    double real = ldexp(sqlite3_column_double(row, 2), sqlite3_column_int(row, 3));
    double imaginary = ldexp(sqlite3_column_double(row, 4), sqlite3_column_int(row, 5));
    unsigned signs = (unsigned)sqlite3_column_int(row, 6);
    if (signs & 1) real = -real;
    if (signs & 2) imaginary = -imaginary;
    require(scope && !num2_set_default_prec_bits(precision), "selected ordinary precision and scope");
    number2_t source = num2_create_from_cdouble(__builtin_complex(real, imaginary));
    require(num2_is_valid(source), "original captured source");
    mpc_t captured, work, value, expected, wider;
    mpc_init2(captured, precision); mpc_init2(work, precision + 512); mpc_init2(value, precision + 512);
    mpc_init2(expected, precision); mpc_init2(wider, precision);
    mpc_set_d_d(captured, real, imaginary, MPC_RNDNN);
    for (unsigned trial = 0; trial < 2; ++trial) {
        mpc_set_prec(work, precision + (trial ? 512 : 256));
        mpc_set_prec(value, precision + (trial ? 512 : 256));
        mpc_set(work, captured, MPC_RNDNN);
        mpc_sqrt(value, work, MPC_RNDNN);
        mpc_set(trial ? wider : expected, value, MPC_RNDNN);
    }
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(wider)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(wider)), "independent wider reference agreement");
    int original_mode = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    mpfr_t observed;
    mpfr_init2(observed, precision);
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "host rounding selection");
        number2_t answer = num2_sqrt(source);
        require(num2_is_valid(answer) && num2_is_finite(answer), "finite owning square root");
        for (unsigned part = 0; part < 2; ++part) {
            number2_t coordinate = part ? num2_imag_part(answer) : num2_real_part(answer);
            mpfr_srcptr target = part ? mpc_imagref(expected) : mpc_realref(expected);
            require(num2_get_prec_bits(coordinate) == precision, "physical coordinate precision");
            require(test_num2_real_to_mpfr(coordinate, observed) && mpfr_equal_p(observed, target),
                    "complete coordinate significand");
            require(!!signbit(num2_to_double(coordinate)) == !!mpfr_signbit(target), "coordinate sign");
            num2_destroy(&coordinate);
        }
        num2_destroy(&answer);
        require(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                "host mode and precision default unchanged");
    }
    require(!fesetround(original_mode), "restore host rounding direction");
    mpfr_clear(observed); mpc_clear(captured); mpc_clear(work); mpc_clear(value);
    mpc_clear(expected); mpc_clear(wider);
}

/* Read stable fixture identities without changing the database or any stored test selection. */
int main(void)
{
    const char *filter = getenv("NUMBER2_COMPLEX_ROOT_CASE");
    unsigned wanted = filter ? (unsigned)strtoul(filter, NULL, 10) : 0, inspected = 0;
    size_t saved = num2_get_default_prec_bits();
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,real_mantissa,real_exponent,imaginary_mantissa,"
                              "imaginary_exponent,signs FROM complex_root_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
            "persistent complex-root catalogue");
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(rows, 0);
        if (filter && selected != wanted) continue;
        check(rows); ++inspected;
    }
    require(status == SQLITE_DONE && inspected, "complete selected complex-root cursor");
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!num2_set_default_prec_bits(saved), "restore original precision default");
    printf("Complex square roots: %u fixtures; %u ordinary assertions passed\n", inspected, assertions);
    return 0;
}
