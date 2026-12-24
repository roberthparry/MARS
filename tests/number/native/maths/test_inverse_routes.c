/**
 * @file test_inverse_routes.c
 * @brief Persistent reciprocal-inverse accuracy checks at ordinary and deeply separated endpoints.
 *
 * SQL supplies exact rational sources and optional distances from one. Independent MPFR/MPC formulas
 * evaluate those original sources at two wider budgets before rounding once. Both exact inputs and
 * independently rounded stored dyadics exercise real results and real-axis complex continuations.
 * These are ordinary numerical tests without allocation interception or memory-analysis tools.
 */
#include <errno.h>
#include <fenv.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

typedef struct {
    number2_t (*native)(number2_t);
    int (*real)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    int (*cartesian)(mpc_ptr, mpc_srcptr, mpc_rnd_t);
} operation_t;

static const operation_t operations[] = {
    [0] = {num2_asec,    mpfr_acos,  mpc_acos},
    [1] = {num2_acosec,  mpfr_asin,  mpc_asin},
    [2] = {num2_acot,    NULL,       NULL},
    [3] = {num2_asech,   mpfr_acosh, mpc_acosh},
    [4] = {num2_acosech, mpfr_asinh, mpc_asinh},
    [5] = {num2_acoth,   mpfr_atanh, mpc_atanh},
};

static unsigned selected, assertions;
static size_t selected_bits;
static bool floating_source;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL inverse route case=%u bits=%zu floating=%u assertion=%u errno=%d: %s\n",
                selected, selected_bits, floating_source, assertions, errno, message);
        exit(1);
    }
}

static void original_ratio(sqlite3_stmt *row, mpq_ptr ratio)
{
    const char *literal = (const char *)sqlite3_column_text(row, 2);
    unsigned gap = (unsigned)sqlite3_column_int(row, 3);
    int side = sqlite3_column_int(row, 4);
    if (!gap) {
        require(!mpq_set_str(ratio, literal, 10), "independent original rational literal");
        mpq_canonicalize(ratio);
        return;
    }
    require(gap <= 8192 && (side == -1 || side == 1), "bounded persistent endpoint recipe");
    mpz_set_ui(mpq_denref(ratio), 1);
    mpz_mul_2exp(mpq_denref(ratio), mpq_denref(ratio), gap);
    mpz_set(mpq_numref(ratio), mpq_denref(ratio));
    if (side < 0) mpz_sub_ui(mpq_numref(ratio), mpq_numref(ratio), 1);
    else mpz_add_ui(mpq_numref(ratio), mpq_numref(ratio), 1);
    mpq_canonicalize(ratio);
}

static void reference(mpc_ptr result, mpq_srcptr source, unsigned operation, size_t extra)
{
    size_t width = mpz_sizeinbase(mpq_numref(source), 2) + mpz_sizeinbase(mpq_denref(source), 2);
    mpfr_prec_t working = (mpfr_prec_t)(selected_bits + width + extra);
    mpfr_t x, one, answer;
    mpfr_inits2(working, x, one, answer, (mpfr_ptr)0);
    mpfr_set_q(x, source, MPFR_RNDN); mpfr_set_ui(one, 1, MPFR_RNDN);
    if (operation == 2) mpfr_atan2(answer, one, x, MPFR_RNDN);
    else {
        mpfr_ui_div(answer, 1, x, MPFR_RNDN);
        operations[operation].real(answer, answer, MPFR_RNDN);
    }
    if (mpfr_number_p(answer)) {
        mpc_set_fr(result, answer, MPC_RNDNN);
    } else {
        mpc_t value;
        mpc_init2(value, working);
        mpc_set_fr(value, x, MPC_RNDNN);
        mpc_ui_div(value, 1, value, MPC_RNDNN);
        operations[operation].cartesian(value, value, MPC_RNDNN);
        mpc_set(result, value, MPC_RNDNN);
        mpc_clear(value);
    }
    mpfr_clears(x, one, answer, (mpfr_ptr)0);
}

static void check(sqlite3_stmt *row, size_t bits, bool floating)
{
    NUM2_SCOPE(scope);
    selected = (unsigned)sqlite3_column_int(row, 0); selected_bits = bits; floating_source = floating;
    unsigned operation = (unsigned)sqlite3_column_int(row, 1);
    require(scope && operation < sizeof(operations) / sizeof(*operations), "registered ordinary inverse fixture");
    require(!num2_set_default_prec_bits(bits), "selected native result precision");
    mpq_t ratio;
    mpq_init(ratio); original_ratio(row, ratio);
    number2_t source;
    if (floating) {
        mpfr_t captured;
        mpfr_init2(captured, bits); mpfr_set_q(captured, ratio, MPFR_RNDN);
        source = test_num2_from_mpfr(captured);
        mpfr_get_q(ratio, captured); mpfr_clear(captured);
    } else {
        char *literal = mpq_get_str(NULL, 10, ratio);
        require(literal != NULL, "independent exact source text");
        source = num2_create_from_string(literal); free(literal);
    }
    require(num2_is_valid(source), "original native source owner");
    mpc_t expected, wider;
    mpc_init2(expected, bits); mpc_init2(wider, bits);
    reference(expected, ratio, operation, 256); reference(wider, ratio, operation, 512);
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(wider)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(wider)), "two independently wider reference budgets agree");
    number2_t value = operations[operation].native(source);
    require(num2_is_valid(value), "native inverse result");
    number2_t parts[2] = {num2_real_part(value), num2_imag_part(value)};
    mpfr_t actual;
    mpfr_init2(actual, bits);
    for (unsigned component = 0; component < 2; ++component) {
        mpfr_srcptr original = component ? mpc_imagref(expected) : mpc_realref(expected);
        bool imported;
        if (num2_constant_name(parts[component])) {
            char *text = num2_to_c_string(parts[component]);
            imported = text && !mpfr_set_str(actual, text, 10, MPFR_RNDN);
            free(text);
        } else {
            imported = test_num2_real_to_mpfr(parts[component], actual);
        }
        if (!imported) {
            char *text = num2_to_c_string(parts[component]);
            fprintf(stderr, "coordinate=%u stored_bits=%zu finite=%u text=%s\n", component,
                    num2_get_prec_bits(parts[component]), num2_is_finite(parts[component]), text ? text : "(invalid)");
            free(text);
        }
        require(imported, "complete native coordinate import");
        if (!mpfr_equal_p(actual, original)) {
            mpfr_fprintf(stderr, "coordinate=%u actual=%.80Rg expected=%.80Rg\n", component, actual, original);
            require(false, "independent original-source coordinate agreement");
        }
        ++assertions;
    }
    const char *known = (const char *)sqlite3_column_text(row, 5);
    if (known) {
        number2_t literal = num2_create_from_string(known);
        require(num2_eq(value, literal), "persistent exact endpoint expectation");
    }
    mpfr_clear(actual); mpc_clear(expected); mpc_clear(wider); mpq_clear(ratio);
}

int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    const char *filter = getenv("NUMBER2_INVERSE_ROUTE_CASE");
    const char *precision_filter = getenv("NUMBER2_INVERSE_ROUTE_BITS");
    size_t original = num2_get_default_prec_bits();
    int original_mode = fegetround();
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open existing persistent source fixtures read-only");
    require(sqlite3_prepare_v2(database, "SELECT * FROM inverse_route_case WHERE (?1=0 OR id=?1) ORDER BY id",
                             -1, &rows, NULL) == SQLITE_OK, "prepare original-source inverse fixtures");
    sqlite3_bind_int(rows, 1, filter ? atoi(filter) : 0);
    static const size_t budgets[] = {53, 106, 128, 256, 512, 1024, 6656};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    unsigned count = 0;
    while (sqlite3_step(rows) == SQLITE_ROW) {
        ++count;
        for (unsigned p = 0; p < (precision_filter ? 1 : sizeof(budgets) / sizeof(*budgets)); ++p) {
            size_t bits = precision_filter ? (size_t)strtoull(precision_filter, NULL, 10) : budgets[p];
            for (unsigned mode = 0; mode < 4; ++mode) {
                require(!fesetround(modes[mode]), "selected host mode");
                check(rows, bits, false); check(rows, bits, true);
                require(fegetround() == modes[mode], "inverse work preserves host mode");
            }
        }
    }
    require(count != 0, "selected inverse fixtures exist");
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!num2_set_default_prec_bits(original) && !fesetround(original_mode), "restore default precision and host mode");
    printf("PASS reciprocal inverse routes: %u fixtures, %u assertions\n", count, assertions);
    return 0;
}
