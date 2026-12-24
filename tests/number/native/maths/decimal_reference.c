/**
 * @file decimal_reference.c
 * @brief Read-only decimal-scaling fixtures and independent wide-exponent MPFR power products.
 *
 * Original exact ratios and captured dyadics remain distinct from growing named constants. Repeated
 * reference calculations use independent guard budgets and restore the reference exponent window.
 * This ordinary developer support is linked only into tests and benchmarks.
 */
#include <limits.h>
#include <math.h>
#include <sqlite3.h>
#include <string.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "decimal_reference.h"

static number2_t operand(const char *text)
{
    number2_t value = {0};
    if (*text == '@') num2_constant_value(text + 1, &value);
    else value = num2_create_from_string(text);
    return value;
}

/* Catalogue reads preserve the original literal's exact, finite or named storage policy. */
bool test_decimal_fixture_load(unsigned id, test_decimal_fixture_t *fixture)
{
    if (!id || !fixture) return false;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT precision,source_real,source_imaginary,exponent "
                          "FROM decimal_scale_case WHERE id=?1", -1, &row, NULL) == SQLITE_OK &&
        sqlite3_bind_int64(row, 1, id) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW;
    test_decimal_fixture_t result = {.id = id};
    if (ok) {
        sqlite3_int64 exponent = sqlite3_column_int64(row, 3);
        result.precision = (size_t)sqlite3_column_int64(row, 0);
        result.cartesian = sqlite3_column_type(row, 2) != SQLITE_NULL;
        ok = exponent >= INT_MIN && exponent <= INT_MAX && !num2_set_default_prec_bits(result.precision);
        if (ok) {
            result.exponent = (int)exponent;
            number2_t real = operand((const char *)sqlite3_column_text(row, 1));
            if (result.cartesian) {
                number2_t imaginary = operand((const char *)sqlite3_column_text(row, 2));
                if (num2_is_valid(real) && num2_is_valid(imaginary))
                    result.source = num2_create_from_parts(real, imaginary);
                num2_destroy(&real); num2_destroy(&imaginary);
            } else result.source = real;
            ok = num2_is_valid(result.source);
        }
    }
    sqlite3_finalize(row); sqlite3_close(database);
    if (!ok) num2_destroy(&result.source);
    else *fixture = result;
    return ok;
}

static bool coordinate(number2_t source, mpfr_ptr result)
{
    if (num2_is_nan(source)) { mpfr_set_nan(result); return true; }
    if (num2_is_inf(source)) {
        mpfr_set_inf(result, signbit(num2_to_double(source)) ? -1 : 1);
        return true;
    }
    const char *name = num2_constant_name(source);
    if (name && !strcmp(name, "π")) { mpfr_const_pi(result, MPFR_RNDN); return true; }
    if (name && !strcmp(name, "e")) {
        mpfr_set_ui(result, 1, MPFR_RNDN); mpfr_exp(result, result, MPFR_RNDN); return true;
    }
    return test_num2_real_to_mpfr(source, result);
}

/* Compact coordinate imports retain classes, signed zero and wide separate exponents. */
bool test_decimal_capture(number2_t source, mpc_ptr output)
{
    if (!output) return false;
    mpfr_exp_t minimum = mpfr_get_emin(), maximum = mpfr_get_emax();
    mpfr_set_emin(MPFR_EMIN_MIN); mpfr_set_emax(MPFR_EMAX_MAX);
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = coordinate(real, mpc_realref(output)) && coordinate(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    mpfr_set_emin(minimum); mpfr_set_emax(maximum);
    return ok;
}

/* Independent MPFR powers use their own guards rather than the candidate's accumulated-error bounds. */
bool test_decimal_reference(number2_t source, int exponent, size_t guard, mpc_ptr output)
{
    if (!output || !guard || guard > 32768) return false;
    size_t precision = (size_t)mpfr_get_prec(mpc_realref(output));
    if (precision > 131000 - guard) return false;
    size_t working = precision + guard + 64;
    mpfr_exp_t minimum = mpfr_get_emin(), maximum = mpfr_get_emax();
    mpfr_set_emin(MPFR_EMIN_MIN); mpfr_set_emax(MPFR_EMAX_MAX);
    mpc_t captured;
    mpc_init2(captured, working);
    mpfr_t factor, scaled;
    mpfr_init2(factor, working); mpfr_init2(scaled, working);
    bool ok = test_decimal_capture(source, captured);
    unsigned magnitude = exponent < 0 ? 0u - (unsigned)exponent : (unsigned)exponent;
    if (ok) {
        mpfr_ui_pow_ui(factor, 5, (unsigned long)magnitude, MPFR_RNDN);
        for (unsigned i = 0; i < 2 && ok; ++i) {
            mpfr_ptr input = i ? mpc_imagref(captured) : mpc_realref(captured);
            mpfr_ptr target = i ? mpc_imagref(output) : mpc_realref(output);
            if (exponent < 0) mpfr_div(scaled, input, factor, MPFR_RNDN);
            else mpfr_mul(scaled, input, factor, MPFR_RNDN);
            mpfr_mul_2si(scaled, scaled, (long)exponent, MPFR_RNDN);
            ok = mpfr_nan_p(input) ? mpfr_nan_p(scaled) : mpfr_inf_p(input) ? mpfr_inf_p(scaled) :
                                                                          mpfr_number_p(scaled);
            if (ok) mpfr_set(target, scaled, MPFR_RNDN);
        }
    }
    mpc_clear(captured); mpfr_clear(factor); mpfr_clear(scaled);
    mpfr_set_emin(minimum); mpfr_set_emax(maximum);
    return ok;
}

/* MPC comparison alone cannot compare NaNs or distinguish the two finite zero signs. */
bool test_decimal_match(mpc_srcptr actual, mpc_srcptr expected)
{
    if (!actual || !expected) return false;
    for (unsigned part = 0; part < 2; ++part) {
        mpfr_srcptr a = part ? mpc_imagref(actual) : mpc_realref(actual);
        mpfr_srcptr b = part ? mpc_imagref(expected) : mpc_realref(expected);
        if (mpfr_nan_p(b)) {
            if (!mpfr_nan_p(a)) return false;
        } else if (!mpfr_equal_p(a, b) || ((mpfr_zero_p(b) || mpfr_inf_p(b)) &&
                                         !!mpfr_signbit(a) != !!mpfr_signbit(b))) return false;
    }
    return true;
}
