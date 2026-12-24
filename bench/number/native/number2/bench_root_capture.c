/**
 * @file bench_root_capture.c
 * @brief Optional MPFR root-capture comparisons and independent qualification of analytic fixtures.
 *
 * A persisted primary key selects one exact source for sequential CPU/wall sampling. Complete
 * floating-owner result lifetimes are compared with fresh and reused MPFR destinations at the
 * same source and output precisions. This measures floating root capture, not public input dispatch.
 * Before timing, ordinary analytic source words and neighbours are independently reconstructed with
 * GMP and checked against direct and widened MPFR roots. The --verify mode qualifies all stored
 * root and one-bit arithmetic fixtures without timing them. Reference engines are confined to this
 * optional benchmark; ordinary tests use the native-word fixture builder and analytic answers only.
 */
#include <errno.h>
#include <gmp.h>
#include <limits.h>
#include <math.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "root_capture_fixture.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    test_root_capture_fixture_t analytic;
    numf_t *source;
    mpfr_t original, output;
} fixture_t;

static volatile uintptr_t sink;

static bool matches(number2_t value, mpfr_srcptr expected, size_t precision)
{
    if (!num2_is_valid(value) || num2_get_prec_bits(value) != precision)
        return false;
    numr_t real = num2_real_borrow(value);
    numf_view_t view;
    if (!numr_borrow_float(&real, &view) || view.precision != precision)
        return false;
    mpz_t magnitude;
    mpfr_t actual;
    mpz_init(magnitude);
    mpfr_init2(actual, precision);
    mpz_import(magnitude, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    int inexact = mpfr_set_z_2exp(actual, magnitude, view.scale, MPFR_RNDN);
    if (view.negative)
        mpfr_neg(actual, actual, MPFR_RNDN);
    bool ok = !inexact && mpfr_equal_p(actual, expected) &&
              !!mpfr_signbit(actual) == !!mpfr_signbit(expected);
    mpz_clear(magnitude);
    mpfr_clear(actual);
    return ok;
}

static bool prepare(sqlite3_stmt *row, fixture_t *fixture)
{
    test_root_capture_fixture_t *analytic = &fixture->analytic;
    if (!test_root_capture_load(row, analytic))
        return false;
    size_t precision = analytic->precision;
    mpfr_set_prec(fixture->original, analytic->source_bits);
    bool kind = sqlite3_column_int(row, 2) != 0, square = sqlite3_column_int(row, 3) != 0;
    unsigned extra = (unsigned)sqlite3_column_int(row, 4);
    int delta = sqlite3_column_int(row, 5), scale = sqlite3_column_int(row, 6);
    mpz_t lower, numerator, expected_integer, imported;
    mpz_inits(lower, numerator, expected_integer, imported, NULL);
    mpz_set_ui(lower, 1);
    mpz_mul_2exp(lower, lower, kind ? precision : precision - 1);
    if (kind)
        mpz_sub_ui(lower, lower, 1);
    mpz_set(numerator, lower);
    if (!square) {
        mpz_mul_2exp(numerator, numerator, 1);
        mpz_add_ui(numerator, numerator, 1);
    }
    mpz_mul(numerator, numerator, numerator);
    mpz_mul_2exp(numerator, numerator, extra);
    if (delta < 0)
        mpz_sub_ui(numerator, numerator, 1);
    else if (delta > 0)
        mpz_add_ui(numerator, numerator, 1);
    mpz_set(expected_integer, lower);
    if (!square && (delta > 0 || (!delta && mpz_tstbit(lower, 0))))
        mpz_add_ui(expected_integer, expected_integer, 1);
    mpz_import(imported, analytic->source_count, -1, sizeof(uint64_t), 0, 0, analytic->source_words);
    bool ok = !mpz_cmp(imported, numerator) && mpz_sizeinbase(numerator, 2) == analytic->source_bits &&
              analytic->source_scale == 2 * (int64_t)scale - extra - (square ? 0 : 2);
    mpz_import(imported, analytic->expected_count, -1, sizeof(uint64_t), 0, 0, analytic->expected_words);
    ok = ok && !mpz_cmp(imported, expected_integer) && analytic->expected_scale == scale;
    mpfr_t expected, wide;
    mpfr_init2(expected, precision);
    /* A near-midpoint displacement can use all original source bits; a fixed output guard can double-round it. */
    size_t verification_bits = analytic->source_bits + 64;
    mpfr_init2(wide, verification_bits);
    ok = ok && !mpfr_set_z_2exp(fixture->original, numerator, analytic->source_scale, MPFR_RNDN) &&
         !mpfr_set_z_2exp(expected, expected_integer, scale, MPFR_RNDN);
    mpfr_sqrt(fixture->output, fixture->original, MPFR_RNDN);
    mpfr_sqrt(wide, fixture->original, MPFR_RNDN);
    mpfr_prec_round(wide, precision, MPFR_RNDN);
    bool direct_agrees = mpfr_equal_p(expected, fixture->output);
    bool widened_agrees = mpfr_equal_p(wide, expected);
    if (!direct_agrees || !widened_agrees)
        fprintf(stderr, "Reference root id=%u direct=%d widened=%d source_bits=%zu wider_bits=%zu\n",
            analytic->identity, direct_agrees, widened_agrees, analytic->source_bits, verification_bits);
    ok = ok && direct_agrees && widened_agrees;
    fixture->source = numf_from_words(analytic->source_words, analytic->source_count,
                                      analytic->source_scale, false, analytic->source_bits);
    ok = ok && fixture->source && numf_precision(fixture->source) == analytic->source_bits &&
         (size_t)mpfr_get_prec(fixture->original) == analytic->source_bits;
    number2_t answer = fixture->source ? num2_float_publish(numf_sqrt(fixture->source, precision)) : (number2_t){0};
    ok = ok && matches(answer, expected, precision);
    num2_destroy(&answer);
    mpfr_clear(expected);
    mpfr_clear(wide);
    mpz_clears(lower, numerator, expected_integer, imported, NULL);
    return ok;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number2_t value = num2_float_publish(numf_sqrt(fixture->source, fixture->analytic.precision));
            if (!num2_is_valid(value))
                abort();
            sink ^= value.storage[0];
            num2_destroy(&value);
        } else if (engine == 2) {
            mpfr_t value;
            mpfr_init2(value, fixture->analytic.precision);
            mpfr_sqrt(value, fixture->original, MPFR_RNDN);
            mpfr_clear(value);
        } else {
            mpfr_sqrt(fixture->output, fixture->original, MPFR_RNDN);
        }
    }
}

static bool measure(fixture_t *fixture, double minimum)
{
    bench_measurements_t observations;
    if (!bench_measure(run, fixture, 13, minimum, &observations))
        return false;
    double cpu[BENCH_MEASURE_ENGINES] = {0}, wall[BENCH_MEASURE_ENGINES] = {0};
    unsigned identity = fixture->analytic.identity;
    size_t precision = fixture->analytic.precision;
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine) {
        if (engine == 1)
            continue;
        unsigned cpu_flags, wall_flags;
        if (!bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) ||
            !bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags))
            return false;
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%u,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", identity, precision, engine, sample,
                observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                !!(cpu_flags & (1u << sample)), !!(wall_flags & (1u << sample)));
    }
    printf("ratio,%u,%zu,%.9g,%.9g,%.9g,%.9g\n", identity, precision,
        cpu[0] / cpu[2], wall[0] / wall[2], cpu[0] / cpu[3], wall[0] / wall[3]);
    return true;
}

static bool verify_halfways(sqlite3 *database, size_t *inspected)
{
    static const struct {
        unsigned long left, right;
        int left_scale, right_scale;
    } inputs[4] = {
        [NUMF_ADD]      = {1, 1,  0, -1},
        [NUMF_SUBTRACT] = {2, 1,  0, -1},
        [NUMF_MULTIPLY] = {3, 1, -1,  0},
        [NUMF_DIVIDE]   = {3, 1,  0,  1},
    };
    static int (*const functions[4])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        [NUMF_ADD]      = mpfr_add,
        [NUMF_SUBTRACT] = mpfr_sub,
        [NUMF_MULTIPLY] = mpfr_mul,
        [NUMF_DIVIDE]   = mpfr_div,
    };
    sqlite3_stmt *rows = NULL;
    if (sqlite3_prepare_v2(database, "SELECT id,scale,negative,operation FROM native_round_halfway_case ORDER BY id",
                          -1, &rows, NULL) != SQLITE_OK)
        return false;
    mpfr_t a, b, expected, analytic;
    mpfr_inits2(64, a, b, NULL);
    mpfr_inits2(1, expected, analytic, NULL);
    int status;
    bool ok = true;
    while (ok && (status = sqlite3_step(rows)) == SQLITE_ROW) {
        int scale = sqlite3_column_int(rows, 1);
        bool negative = sqlite3_column_int(rows, 2) != 0;
        unsigned operation = (unsigned)sqlite3_column_int(rows, 3);
        if (operation >= 4) { ok = false; break; }
        int left_scale = scale + inputs[operation].left_scale;
        int right_scale = inputs[operation].right_scale + (operation < NUMF_MULTIPLY ? scale : 0);
        bool right_negative = negative && operation < NUMF_MULTIPLY;
        mpfr_set_ui_2exp(a, inputs[operation].left, left_scale, MPFR_RNDN);
        mpfr_set_ui_2exp(b, inputs[operation].right, right_scale, MPFR_RNDN);
        if (negative)
            mpfr_neg(a, a, MPFR_RNDN);
        if (right_negative)
            mpfr_neg(b, b, MPFR_RNDN);
        functions[operation](expected, a, b, MPFR_RNDN);
        mpfr_set_si_2exp(analytic, negative ? -1 : 1, scale + 1, MPFR_RNDN);
        uint64_t left_word = inputs[operation].left, right_word = inputs[operation].right;
        numf_t *left = numf_from_words(&left_word, 1, left_scale, negative, 64);
        numf_t *right = numf_from_words(&right_word, 1, right_scale, right_negative, 64);
        number2_t answer = left && right ? num2_float_publish(numf_binary(left, right, operation, 1)) : (number2_t){0};
        ok = mpfr_equal_p(expected, analytic) && matches(answer, expected, 1);
        if (!ok)
            fprintf(stderr, "FAIL benchmark arithmetic reference id=%d\n", sqlite3_column_int(rows, 0));
        num2_destroy(&answer);
        numf_free(left);
        numf_free(right);
        ++*inspected;
    }
    ok = ok && status == SQLITE_DONE && *inspected;
    mpfr_clears(a, b, expected, analytic, NULL);
    sqlite3_finalize(rows);
    return ok;
}

/* Validate every fixture, or time one independently checked floating-root capture workload. */
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    bool verify = !strcmp(argv[1], "--verify");
    char *end = NULL;
    errno = 0;
    unsigned long identity = verify ? 0 : strtoul(argv[1], &end, 10);
    if (!verify && (errno || !*argv[1] || *end || !identity || identity > INT_MAX))
        return 2;
    double minimum = .1;
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
    if (duration) {
        double milliseconds = strtod(duration, &end);
        if (!*duration || *end || !isfinite(milliseconds) || milliseconds < 1 || milliseconds > 1000)
            return 2;
        minimum = milliseconds / 1000;
    }
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    if (sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(database, "SELECT id,bits,kind,position,extra,delta,scale FROM numf_root_capture_case "
            "WHERE ?1=0 OR id=?1 ORDER BY id", -1, &rows, NULL) != SQLITE_OK ||
        sqlite3_bind_int(rows, 1, (int)identity) != SQLITE_OK) {
        sqlite3_finalize(rows);
        sqlite3_close(database);
        return 1;
    }
    size_t inspected = 0, arithmetic = 0;
    int status;
    bool ok = true;
    while (ok && (status = sqlite3_step(rows)) == SQLITE_ROW) {
        fixture_t fixture = {0};
        size_t precision = (size_t)sqlite3_column_int64(rows, 1);
        mpfr_init2(fixture.original, 2 * precision + 133);
        mpfr_init2(fixture.output, precision);
        ok = prepare(rows, &fixture);
        if (ok && !verify) {
            printf("# matched,%u,sqrt_capture,%zu,source_bits=%zu,reference=MPFR,matched=1\n",
                fixture.analytic.identity, precision, fixture.analytic.source_bits);
            ok = measure(&fixture, minimum);
        }
        if (!ok)
            fprintf(stderr, "FAIL benchmark root reference id=%d\n", sqlite3_column_int(rows, 0));
        numf_free(fixture.source);
        test_root_capture_clear(&fixture.analytic);
        mpfr_clear(fixture.original);
        mpfr_clear(fixture.output);
        ++inspected;
    }
    ok = ok && status == SQLITE_DONE && inspected;
    sqlite3_finalize(rows);
    if (ok && verify)
        ok = verify_halfways(database, &arithmetic);
    sqlite3_close(database);
    if (verify)
        printf("Benchmark reference qualification: %zu roots, %zu arithmetic cases, %s\n",
            inspected, arithmetic, ok ? "PASS" : "FAIL");
    mpfr_free_cache();
    return !ok;
}
