/**
 * @file bench_qfloat.c
 * @brief Identical-input public native-pair conversion timings against established Number.
 *
 * Persistent independently generated component encodings qualify each candidate before timing.
 * Original exact/floating inputs and component budgets are verified in the shared fixture bridge.
 * Differing established outputs remain diagnostics; all rotating CPU/wall samples and flags survive.
 */
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpfr.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t value;
    legacy_number_t reference;
    size_t precision;
    unsigned id;
    bool cartesian;
    uint64_t high;
    uint64_t low;
    mpfr_t original;
    mpfr_t residual;
    bool mpfr_eligible;
} fixture_t;

static volatile uint64_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL qfloat benchmark: %s\n", message); abort(); }
}

static uint64_t encoding(double value)
{
    uint64_t bits = UINT64_C(0x7ff8000000000000);
    if (!isnan(value)) memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static bool expected(const fixture_t *fixture, qfloat_t value)
{
    return encoding(value.hi) == fixture->high && encoding(value.lo) == fixture->low;
}

static void load(fixture_t *fixture, unsigned id)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT precision,real,imaginary,shift,expected_hi,expected_lo "
                             "FROM qfloat_case WHERE id=?1", -1, &row, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(row, 1, id) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW, "indexed persistent case");
    fixture->id = id; fixture->precision = (size_t)sqlite3_column_int64(row, 0);
    const char *real = (const char *)sqlite3_column_text(row, 1);
    const char *imaginary = (const char *)sqlite3_column_text(row, 2);
    const char *high = (const char *)sqlite3_column_text(row, 4);
    const char *low = (const char *)sqlite3_column_text(row, 5);
    require(real && high && low && !num_set_default_prec_bits(fixture->precision), "original budget and expected pair");
    fixture->high = strtoull(high, NULL, 16); fixture->low = strtoull(low, NULL, 16);
    number_t original = num_create_from_string(real);
    int shift = sqlite3_column_int(row, 3);
    fixture->value = shift ? num_ldexp(original, shift) : num_clone(original);
    fixture->cartesian = imaginary != NULL;
    if (imaginary) {
        number_t part = num_create_from_string(imaginary), combined = num_create_from_parts(fixture->value, part);
        num_destroy(&part); num_destroy(&fixture->value); fixture->value = combined;
    }
    num_destroy(&original);
    sqlite3_finalize(row); sqlite3_close(database);
    require(num_is_valid(fixture->value), "complete original value");
    fixture->reference = bench_number_from_number(fixture->value, fixture->precision, fixture->cartesian);
    number_t scalar = num_real_part(fixture->value);
    fixture->mpfr_eligible = !num_is_exact(scalar) && num_is_real(fixture->value);
    if (fixture->mpfr_eligible) {
        mpfr_init2(fixture->original, fixture->precision);
        mpfr_init2(fixture->residual, fixture->precision);
        require(test_num_real_to_mpfr(scalar, fixture->original), "complete independent MPFR input");
    }
    num_destroy(&scalar);
}

static qfloat_t mpfr_pair(const fixture_t *fixture, mpfr_ptr residual)
{
    double high = mpfr_get_d(fixture->original, MPFR_RNDN);
    if (!isfinite(high)) return (qfloat_t){high, 0};
    mpfr_sub_d(residual, fixture->original, high, MPFR_RNDN);
    return (qfloat_t){high, mpfr_get_d(residual, MPFR_RNDN)};
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    if (!engine) {
        for (size_t i = 0; i < repetitions; ++i) {
            qfloat_t result = num_to_qfloat(fixture->value);
            sink ^= encoding(result.hi) + encoding(result.lo);
        }
    } else if (engine == 1) {
        for (size_t i = 0; i < repetitions; ++i) {
            qfloat_t result = legacy_num_to_qfloat(fixture->reference);
            sink ^= encoding(result.hi) + encoding(result.lo);
        }
    } else {
        for (size_t i = 0; i < repetitions; ++i) {
            qfloat_t result;
            if (engine == 2) result = mpfr_pair(fixture, fixture->residual);
            else {
                mpfr_t residual;
                mpfr_init2(residual, fixture->precision);
                result = mpfr_pair(fixture, residual);
                mpfr_clear(residual);
            }
            sink ^= encoding(result.hi) + encoding(result.lo);
        }
    }
}

/* Qualify full input identity and independent expected native components before each measured cohort. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_qfloat CASE_ID");
    fixture_t fixture = {0};
    load(&fixture, (unsigned)strtoul(argv[1], NULL, 10));
    require(expected(&fixture, num_to_qfloat(fixture.value)), "independently recorded candidate components");
    bool compatible = expected(&fixture, legacy_num_to_qfloat(fixture.reference));
    if (fixture.mpfr_eligible)
        require(expected(&fixture, mpfr_pair(&fixture, fixture.residual)), "independent MPFR pair before timing");
    printf("# input,to_qfloat,%zu,%u\n# reference_equivalent,%u\n", fixture.precision, fixture.id, compatible);
    bench_measurements_t observations;
    unsigned enabled = 1u | (compatible ? 2u : 0u) | (fixture.mpfr_eligible ? 12u : 0u);
    require(bench_measure(run, &fixture, enabled, .05, &observations), "sequential native pair timings");
    double cpu[4] = {0}, wall[4] = {0};
    for (unsigned engine = 0; engine < 4; ++engine) {
        if (!(enabled & (1u << engine))) continue;
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "immutable sample audit");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,to_qfloat,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", fixture.precision, fixture.id,
                   engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                   observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
    }
    if (compatible) {
        printf("comparison,to_qfloat,%zu,%u,%.12g,%.12g,%.6f\n", fixture.precision, fixture.id,
               cpu[0], cpu[1], cpu[0]/cpu[1]);
        printf("comparison_wall,to_qfloat,%zu,%u,%.12g,%.12g,%.6f\n", fixture.precision, fixture.id,
               wall[0], wall[1], wall[0]/wall[1]);
    }
    bool failed = compatible && cpu[0] > 1.01 * cpu[1];
    if (fixture.mpfr_eligible) {
        static const char *labels[] = {"comparison_mpfr_reused", "comparison_mpfr_owning"};
        for (unsigned engine = 2; engine < 4; ++engine) {
            printf("%s,to_qfloat,%zu,%u,%.12g,%.12g,%.6f\n", labels[engine - 2], fixture.precision,
                   fixture.id, cpu[0], cpu[engine], cpu[0] / cpu[engine]);
            printf("%s_wall,to_qfloat,%zu,%u,%.12g,%.12g,%.6f\n", labels[engine - 2], fixture.precision,
                   fixture.id, wall[0], wall[engine], wall[0] / wall[engine]);
            failed |= cpu[0] > 1.01 * cpu[engine];
        }
        mpfr_clear(fixture.original); mpfr_clear(fixture.residual);
    }
    num_destroy(&fixture.value); legacy_num_destroy(&fixture.reference);
    mpfr_free_cache();
    return failed;
}
