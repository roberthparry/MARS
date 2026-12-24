/**
 * @file generate_nonfinite_references.c
 * @brief Optional independent non-finite arithmetic, comparison and elementary-function fixtures.
 *
 * Original source identities, scalar/Cartesian dispatch and signed cut banks are evaluated from
 * their SQL inputs without invoking Number2. Two wider reference budgets must agree before complete
 * classes, signs and finite answer bits are persisted. Literal expectations retain their original
 * coordinate captures. This optional utility writes SQL only; ordinary tests never build or run it.
 */
#include <gmp.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"

static unsigned identity;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "Non-finite reference identity=%u: %s\n", identity, message);
        exit(1);
    }
}

static void reference_literal(mpfr_t result, const char *text)
{
    if (strchr(text, '/')) {
        mpq_t exact;
        mpq_init(exact);
        require(!mpq_set_str(exact, text, 10), "independent exact reference fraction");
        mpq_canonicalize(exact); mpfr_set_q(result, exact, MPFR_RNDN); mpq_clear(exact);
    } else require(!mpfr_set_str(result, text, 10, MPFR_RNDN), "independent real reference literal");
}


static int reference_add_left(mpc_ptr result, mpfr_srcptr scalar, mpc_srcptr value, mpc_rnd_t rounding)
{
    return mpc_add_fr(result, value, scalar, rounding);
}

static int reference_multiply_left(mpc_ptr result, mpfr_srcptr scalar, mpc_srcptr value, mpc_rnd_t rounding)
{
    return mpc_mul_fr(result, value, scalar, rounding);
}

static void reference_operation(mpc_t result, mpc_t a, mpc_t b, bool a_cartesian, bool b_cartesian, unsigned op)
{
    static int (*const real_ops[])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
    };
    static int (*const complex_ops[])(mpc_ptr, mpc_srcptr, mpc_srcptr, mpc_rnd_t) = {
        mpc_add, mpc_sub, mpc_mul, mpc_div
    };
    static int (*const right_ops[])(mpc_ptr, mpc_srcptr, mpfr_srcptr, mpc_rnd_t) = {
        mpc_add_fr, mpc_sub_fr, mpc_mul_fr, mpc_div_fr
    };
    static int (*const left_ops[])(mpc_ptr, mpfr_srcptr, mpc_srcptr, mpc_rnd_t) = {
        reference_add_left, mpc_fr_sub, reference_multiply_left, mpc_fr_div
    };
    if (!a_cartesian && !b_cartesian) {
        real_ops[op](mpc_realref(result), mpc_realref(a), mpc_realref(b), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(result), 1);
    } else if (!a_cartesian) left_ops[op](result, mpc_realref(a), b, MPC_RNDNN);
    else if (!b_cartesian) right_ops[op](result, a, mpc_realref(b), MPC_RNDNN);
    else complex_ops[op](result, a, b, MPC_RNDNN);
}


static bool same_reference(mpfr_srcptr a, mpfr_srcptr b)
{
    return (mpfr_nan_p(a) && mpfr_nan_p(b)) ||
        (mpfr_equal_p(a, b) && (!mpfr_zero_p(a) || !!mpfr_signbit(a) == !!mpfr_signbit(b)));
}


static void reference_elementary(mpfr_ptr result, mpfr_srcptr value, unsigned operation)
{
    static int (*const direct[NUMF_MATH_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
        [NUMF_EXP] = mpfr_exp,
        [NUMF_EXPM1] = mpfr_expm1,
        [NUMF_EXP2] = mpfr_exp2,
        [NUMF_EXP10] = mpfr_exp10,
        [NUMF_LOG] = mpfr_log,
        [NUMF_LOG1P] = mpfr_log1p,
        [NUMF_LOG2] = mpfr_log2,
        [NUMF_LOG10] = mpfr_log10,
        [NUMF_SIN] = mpfr_sin,
        [NUMF_COS] = mpfr_cos,
        [NUMF_TAN] = mpfr_tan,
        [NUMF_ASIN] = mpfr_asin,
        [NUMF_ACOS] = mpfr_acos,
        [NUMF_ATAN] = mpfr_atan,
        [NUMF_SEC] = mpfr_sec,
        [NUMF_COSEC] = mpfr_csc,
        [NUMF_COT] = mpfr_cot,
        [NUMF_SINH] = mpfr_sinh,
        [NUMF_COSH] = mpfr_cosh,
        [NUMF_TANH] = mpfr_tanh,
        [NUMF_ASINH] = mpfr_asinh,
        [NUMF_ACOSH] = mpfr_acosh,
        [NUMF_ATANH] = mpfr_atanh,
        [NUMF_SECH] = mpfr_sech,
        [NUMF_COSECH] = mpfr_csch,
        [NUMF_COTH] = mpfr_coth,
        [NUMF_MATH_SQRT] = mpfr_sqrt,
        [NUMF_CUBRT] = mpfr_cbrt,
    };
    if (direct[operation]) {
        direct[operation](result, value, MPFR_RNDN);
        return;
    }
    if (operation == NUMF_ACOT) {
        mpfr_set_ui(result, 1, MPFR_RNDN);
        mpfr_atan2(result, result, value, MPFR_RNDN);
        return;
    }
    static const unsigned char inverse[] = {NUMF_ACOS, NUMF_ASIN, NUMF_ATAN, NUMF_ACOSH, NUMF_ASINH, NUMF_ATANH};
    mpfr_ui_div(result, 1, value, MPFR_RNDN);
    direct[inverse[operation - NUMF_ASEC]](result, result, MPFR_RNDN);
}

static void reference_complex_elementary(mpc_ptr result, mpc_srcptr value, unsigned operation)
{
    static int (*const direct[NUMF_MATH_COUNT])(mpc_ptr, mpc_srcptr, mpc_rnd_t) = {
        [NUMF_EXP] = mpc_exp,
        [NUMF_LOG] = mpc_log,
        [NUMF_LOG10] = mpc_log10,
        [NUMF_SIN] = mpc_sin,
        [NUMF_COS] = mpc_cos,
        [NUMF_TAN] = mpc_tan,
        [NUMF_ASIN] = mpc_asin,
        [NUMF_ACOS] = mpc_acos,
        [NUMF_ATAN] = mpc_atan,
        [NUMF_SINH] = mpc_sinh,
        [NUMF_COSH] = mpc_cosh,
        [NUMF_TANH] = mpc_tanh,
        [NUMF_ASINH] = mpc_asinh,
        [NUMF_ACOSH] = mpc_acosh,
        [NUMF_ATANH] = mpc_atanh,
        [NUMF_MATH_SQRT] = mpc_sqrt,
    };
    if (direct[operation]) {
        direct[operation](result, value, MPC_RNDNN);
        return;
    }
    if (operation == NUMF_CUBRT) {
        if (mpfr_nan_p(mpc_realref(value))) {
            mpfr_set_nan(mpc_realref(result)); mpfr_set_nan(mpc_imagref(result));
        } else {
            mpfr_set_inf(mpc_realref(result), 1);
            if (mpfr_signbit(mpc_realref(value)))
                mpfr_set_inf(mpc_imagref(result), mpfr_signbit(mpc_imagref(value)) ? -1 : 1);
            else mpfr_set(mpc_imagref(result), mpc_imagref(value), MPFR_RNDN);
        }
        return;
    }
    if (operation == NUMF_ACOT) {
        reference_elementary(mpc_realref(result), mpc_realref(value), operation);
        mpfr_set_zero(mpc_imagref(result), 1);
        return;
    }
    mpc_t work;
    mpfr_t base;
    mpc_init2(work, mpfr_get_prec(mpc_realref(result)));
    mpfr_init2(base, mpfr_get_prec(mpc_realref(result)));
    static const unsigned char reciprocal_result[NUMF_MATH_COUNT] = {
        [NUMF_SEC] = NUMF_COS + 1,
        [NUMF_COSEC] = NUMF_SIN + 1,
        [NUMF_COT] = NUMF_TAN + 1,
        [NUMF_SECH] = NUMF_COSH + 1,
        [NUMF_COSECH] = NUMF_SINH + 1,
        [NUMF_COTH] = NUMF_TANH + 1,
    };
    if (reciprocal_result[operation]) {
        direct[reciprocal_result[operation] - 1](work, value, MPC_RNDNN);
        mpc_ui_div(result, 1, work, MPC_RNDNN);
    } else if (operation >= NUMF_ASEC) {
        static const unsigned char inverse[] = {NUMF_ACOS, NUMF_ASIN, NUMF_ATAN, NUMF_ACOSH, NUMF_ASINH, NUMF_ATANH};
        mpc_ui_div(work, 1, value, MPC_RNDNN);
        direct[inverse[operation - NUMF_ASEC]](result, work, MPC_RNDNN);
    } else if (operation == NUMF_LOG1P) {
        mpc_add_ui(work, value, 1, MPC_RNDNN);
        mpc_log(result, work, MPC_RNDNN);
    } else if (operation == NUMF_EXPM1) {
        mpc_exp(work, value, MPC_RNDNN);
        mpc_sub_ui(result, work, 1, MPC_RNDNN);
    } else {
        mpfr_set_ui(base, operation == NUMF_EXP10 ? 10 : 2, MPFR_RNDN);
        mpfr_log(base, base, MPFR_RNDN);
        if (operation == NUMF_LOG2) {
            mpc_log(work, value, MPC_RNDNN);
            mpc_div_fr(result, work, base, MPC_RNDNN);
        } else {
            mpc_mul_fr(work, value, base, MPC_RNDNN);
            mpc_exp(result, work, MPC_RNDNN);
        }
    }
    mpc_clear(work); mpfr_clear(base);
}


static void source_value(sqlite3 *database, unsigned id, mpc_ptr value, bool *cartesian)
{
    sqlite3_stmt *row = NULL;
    require(sqlite3_prepare_v2(database, "SELECT construction,real,imaginary FROM nonfinite_value_case WHERE id=?1",
            -1, &row, NULL) == SQLITE_OK && sqlite3_bind_int64(row, 1, id) == SQLITE_OK &&
            sqlite3_step(row) == SQLITE_ROW, "one original source identity");
    unsigned construction = (unsigned)sqlite3_column_int(row, 0);
    require(construction == 1 || construction == 5, "original independently representable source family");
    reference_literal(mpc_realref(value), (const char *)sqlite3_column_text(row, 1));
    *cartesian = construction == 5;
    if (*cartesian)
        reference_literal(mpc_imagref(value), (const char *)sqlite3_column_text(row, 2));
    else
        mpfr_set_zero(mpc_imagref(value), 1);
    require(sqlite3_step(row) == SQLITE_DONE && sqlite3_finalize(row) == SQLITE_OK, "complete source selection");
}

static void emit(unsigned family, unsigned shape, size_t precision, unsigned component, mpfr_srcptr value)
{
    unsigned kind = mpfr_nan_p(value) ? 2 : mpfr_inf_p(value) ? 1 : 0;
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_exp_t scale = !kind && !mpfr_zero_p(value) ? mpfr_get_z_2exp(magnitude, value) : 0;
    mpz_abs(magnitude, magnitude);
    char *hex = mpz_get_str(NULL, 16, magnitude);
    require(hex != NULL, "complete coordinate significand");
    printf("INSERT INTO nonfinite_reference_coordinate VALUES(%u,%u,%u,%zu,%u,%u,'%s',%ld,%u);\n",
            family, identity, shape, precision, component, kind, hex, (long)scale, kind == 2 ? 0 : !!mpfr_signbit(value));
    free(hex);
    mpz_clear(magnitude);
}

static void emit_pair(unsigned family, unsigned shape, size_t precision, mpc_srcptr first, mpc_srcptr second)
{
    require(same_reference(mpc_realref(first), mpc_realref(second)) &&
            same_reference(mpc_imagref(first), mpc_imagref(second)), "two wider independent coordinate agreements");
    emit(family, shape, precision, 0, mpc_realref(first));
    emit(family, shape, precision, 1, mpc_imagref(first));
}

static void binary(sqlite3 *database)
{
    sqlite3_stmt *rows = NULL;
    require(sqlite3_prepare_v2(database, "SELECT id,left_id,right_id,operation,bits FROM nonfinite_binary_case ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK, "original binary catalogue");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t precision = (size_t)sqlite3_column_int64(rows, 4);
        mpc_t target[2];
        mpc_init2(target[0], precision);
        mpc_init2(target[1], precision);
        for (unsigned trial = 0; trial < 2; ++trial) {
            size_t working = precision + (trial ? 1024 : 512);
            mpc_t a, b, result;
            mpc_init2(a, working);
            mpc_init2(b, working);
            mpc_init2(result, working);
            bool a_cartesian, b_cartesian;
            source_value(database, (unsigned)sqlite3_column_int(rows, 1), a, &a_cartesian);
            source_value(database, (unsigned)sqlite3_column_int(rows, 2), b, &b_cartesian);
            unsigned operation = (unsigned)sqlite3_column_int(rows, 3);
            require(operation < 4, "binary operation bounds");
            reference_operation(result, a, b, a_cartesian, b_cartesian, operation);
            mpc_set(target[trial], result, MPC_RNDNN);
            mpc_clear(a);
            mpc_clear(b);
            mpc_clear(result);
        }
        emit_pair(0, 0, precision, target[0], target[1]);
        mpc_clear(target[0]);
        mpc_clear(target[1]);
        ++count;
    }
    require(status == SQLITE_DONE && count == 1323 && sqlite3_finalize(rows) == SQLITE_OK, "complete binary inventory");
}

static void comparisons(sqlite3 *database)
{
    sqlite3_stmt *rows = NULL;
    require(sqlite3_prepare_v2(database, "SELECT id,left_id,right_id,bits FROM nonfinite_comparison_case ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK, "original comparison catalogue");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        size_t precision = (size_t)sqlite3_column_int64(rows, 3);
        bool equal[2], ordered[2];
        int order[2];
        for (unsigned trial = 0; trial < 2; ++trial) {
            mpc_t a, b;
            mpc_init2(a, precision + (trial ? 1024 : 512));
            mpc_init2(b, precision + (trial ? 1024 : 512));
            bool a_cartesian, b_cartesian;
            source_value(database, (unsigned)sqlite3_column_int(rows, 1), a, &a_cartesian);
            source_value(database, (unsigned)sqlite3_column_int(rows, 2), b, &b_cartesian);
            equal[trial] = mpfr_equal_p(mpc_realref(a), mpc_realref(b)) &&
                mpfr_equal_p(mpc_imagref(a), mpc_imagref(b));
            ordered[trial] = mpfr_zero_p(mpc_imagref(a)) && mpfr_zero_p(mpc_imagref(b)) &&
                !mpfr_nan_p(mpc_realref(a)) && !mpfr_nan_p(mpc_realref(b));
            int compared = ordered[trial] ? mpfr_cmp(mpc_realref(a), mpc_realref(b)) : 0;
            order[trial] = (compared > 0) - (compared < 0);
            mpc_clear(a);
            mpc_clear(b);
        }
        require(equal[0] == equal[1] && ordered[0] == ordered[1] && order[0] == order[1],
                "independently widened comparison agreement");
        printf("INSERT INTO nonfinite_reference_comparison VALUES(%u,%zu,%u,%u,%d);\n",
                identity, precision, equal[0], ordered[0], order[0]);
        ++count;
    }
    require(status == SQLITE_DONE && count == 432 && sqlite3_finalize(rows) == SQLITE_OK, "complete comparison inventory");
}

static void elementary(sqlite3 *database)
{
    const double inputs[] = {0, NAN, INFINITY, -INFINITY};
    sqlite3_stmt *rows = NULL;
    require(sqlite3_prepare_v2(database, "SELECT id,source_id,operation,bits,real_domain "
            "FROM nonfinite_elementary_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK, "original elementary catalogue");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        unsigned source_id = (unsigned)sqlite3_column_int(rows, 1), operation = (unsigned)sqlite3_column_int(rows, 2);
        size_t precision = (size_t)sqlite3_column_int64(rows, 3);
        bool domain = sqlite3_column_int(rows, 4);
        require(source_id >= 1 && source_id <= 3 && operation < NUMF_MATH_COUNT, "elementary source and operation bounds");
        mpfr_t scalar[2];
        mpc_t target[2];
        for (unsigned trial = 0; trial < 2; ++trial) {
            mpfr_init2(scalar[trial], precision);
            mpc_init2(target[trial], precision);
            mpfr_t source, result;
            mpfr_init2(source, precision + (trial ? 1024 : 512));
            mpfr_init2(result, precision + (trial ? 1024 : 512));
            mpfr_set_d(source, inputs[source_id], MPFR_RNDN);
            reference_elementary(result, source, operation);
            mpfr_set(scalar[trial], result, MPFR_RNDN);
            mpfr_clear(source);
            mpfr_clear(result);
        }
        require(same_reference(scalar[0], scalar[1]), "independent real elementary agreement");
        emit(1, 0, precision, 0, scalar[0]);
        for (unsigned shape = 0; shape < 3; ++shape) {
            for (unsigned trial = 0; trial < 2; ++trial) {
                size_t working = precision + (trial ? 1024 : 512);
                mpc_t source, result;
                mpc_init2(source, working);
                mpc_init2(result, working);
                mpfr_set_d(mpc_realref(source), inputs[source_id], MPFR_RNDN);
                mpfr_set_zero(mpc_imagref(source), shape == 2 ? -1 : 1);
                if (!shape && domain && !(operation == NUMF_CUBRT && inputs[source_id] < 0)) {
                    reference_elementary(mpc_realref(result), mpc_realref(source), operation);
                    mpfr_set_zero(mpc_imagref(result), 1);
                } else
                    reference_complex_elementary(result, source, operation);
                mpc_set(target[trial], result, MPC_RNDNN);
                mpc_clear(source);
                mpc_clear(result);
            }
            emit_pair(2, shape, precision, target[0], target[1]);
        }
        for (unsigned trial = 0; trial < 2; ++trial) {
            mpfr_clear(scalar[trial]);
            mpc_clear(target[trial]);
        }
        ++count;
    }
    require(status == SQLITE_DONE && count == 306 && sqlite3_finalize(rows) == SQLITE_OK, "complete elementary inventory");
}

static void literals(sqlite3 *database)
{
    sqlite3_stmt *rows = NULL;
    require(sqlite3_prepare_v2(database, "SELECT id,real,imaginary FROM nonfinite_input_case WHERE valid=1 ORDER BY id",
            -1, &rows, NULL) == SQLITE_OK, "original valid literal coordinate catalogue");
    const size_t budgets[] = {53, 128, 512};
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        identity = (unsigned)sqlite3_column_int(rows, 0);
        for (unsigned budget = 0; budget < sizeof(budgets) / sizeof(*budgets); ++budget) {
            mpfr_t value;
            mpfr_init2(value, budgets[budget]);
            for (unsigned part = 0; part < 2; ++part) {
                reference_literal(value, (const char *)sqlite3_column_text(rows, 1 + part));
                emit(3, 0, budgets[budget], part, value);
            }
            mpfr_clear(value);
        }
        ++count;
    }
    require(status == SQLITE_DONE && count && sqlite3_finalize(rows) == SQLITE_OK, "complete valid literal inventory");
}

/* Emit independent reference fixtures while opening every original source catalogue read-only. */
int main(void)
{
    puts("-- Original non-finite classes, signs and finite coordinates independently evaluated without Number2.");
    puts("CREATE TABLE IF NOT EXISTS nonfinite_reference_coordinate (family INTEGER NOT NULL,id INTEGER NOT NULL,"
         "shape INTEGER NOT NULL,bits INTEGER NOT NULL,component INTEGER NOT NULL,kind INTEGER NOT NULL,"
         "significand TEXT NOT NULL,scale INTEGER NOT NULL,negative INTEGER NOT NULL,"
         "PRIMARY KEY(family,id,shape,bits,component));");
    puts("CREATE TABLE IF NOT EXISTS nonfinite_reference_comparison (id INTEGER PRIMARY KEY,bits INTEGER NOT NULL,"
         "equal_value INTEGER NOT NULL,ordered INTEGER NOT NULL,comparison INTEGER NOT NULL);");
    sqlite3 *database = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "read-only persistent source catalogue");
    binary(database);
    comparisons(database);
    elementary(database);
    literals(database);
    require(sqlite3_close(database) == SQLITE_OK, "close original catalogue");
    mpfr_free_cache();
    return fflush(stdout) == EOF || ferror(stdout);
}
