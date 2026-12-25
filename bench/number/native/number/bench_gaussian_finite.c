/**
 * @file bench_gaussian_finite.c
 * @brief Original-input owning Gaussian comparisons with raw and guarded Number precision admission.
 *
 * Persistent finite fixtures are independently captured at each requested budget. Two widened MPFR
 * closed forms qualify native roundings. Raw Number results stay unchanged; an explicitly guarded
 * source/math/final-rounding composition has a separate engine. Every timed sample includes complete
 * result lifetimes. Outlier flags and inadmissible reference diagnostics are retained without weakening
 * the requested physical precision or the1.01 threshold. No allocation instrumentation is used.
 */
#include <errno.h>
#include <limits.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "special_limits_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

static number_t (*const candidates[])(number_t) = {
    num_normal_cdf, num_normal_pdf, num_normal_logpdf, num_normal_pdfinv, num_normal_logpdfinv
};
static legacy_number_t (*const established[])(legacy_number_t) = {
    legacy_num_normal_cdf, legacy_num_normal_pdf, legacy_num_normal_logpdf, legacy_num_normal_pdfinv, legacy_num_normal_logpdfinv
};
static const char *const names[] = {"normal_cdf", "normal_pdf", "normal_logpdf", "normal_pdfinv", "normal_logpdfinv"};

typedef struct {
    size_t precision;
    unsigned family;
    number_t source;
    legacy_number_t previous;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL finite Gaussian benchmark errno=%d: %s\n", errno, message);
        exit(1);
    }
}

static legacy_number_t reference_call(const fixture_t *fixture, unsigned engine)
{
    if (engine == 1) return established[fixture->family](fixture->previous);
    legacy_number_t expanded = legacy_num_const_prec(fixture->previous, fixture->precision + 96);
    legacy_number_t work = established[fixture->family](expanded);
    legacy_number_t result = legacy_num_is_finite(work) ? legacy_num_const_prec(work, fixture->precision) : (legacy_number_t){0};
    legacy_num_destroy(&expanded); legacy_num_destroy(&work);
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t result = candidates[fixture->family](fixture->source);
            require(num_is_valid(result), "timed native owner");
            num_destroy(&result);
        } else {
            legacy_number_t result = reference_call(fixture, engine);
            require(legacy_num_is_finite(result), "timed reference owner");
            legacy_num_destroy(&result);
        }
    }
}

static void independent(mpfr_ptr output, mpfr_srcptr source, unsigned family, size_t guard)
{
    mpfr_t work;
    mpfr_init2(work, 2 * mpfr_get_prec(output) + guard);
    test_special_limit_fn operation = test_special_limit_operation(family + 7);
    require(operation && operation(work, source, MPFR_RNDN) != INT_MIN && mpfr_number_p(work),
            "independent finite closed form");
    mpfr_set(output, work, MPFR_RNDN);
    mpfr_clear(work);
}

/* Prepare exact stored coordinates and qualify each unchanged output before sequential observations. */
int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = (unsigned)strtoul(argv[2], NULL, 10);
    if (fixture.precision < 53 || fixture.precision > 6656 ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision)) return 2;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM gaussian_finite_case WHERE id=?1", -1, &row, NULL) == SQLITE_OK &&
            sqlite3_bind_int(row, 1, (int)selected) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW,
            "persistent finite fixture");
    fixture.family = (unsigned)sqlite3_column_int(row, 1) - 7;
    unsigned kind = (unsigned)sqlite3_column_int(row, 2);
    const char *text = (const char *)sqlite3_column_text(row, 3);
    require(fixture.family < 5 && (kind == 0 || kind == 3), "independent source policy");
    mpfr_t input, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, input, expected, confirmed, actual, (mpfr_ptr)0);
    if (strchr(text, '/')) {
        mpq_t ratio;
        mpq_init(ratio);
        require(!mpq_set_str(ratio, text, 10), "independent original fraction");
        mpq_canonicalize(ratio); mpfr_set_q(input, ratio, MPFR_RNDN); mpq_clear(ratio);
    } else require(!mpfr_set_str(input, text, 10, MPFR_RNDN), "independent original decimal");
    if (kind == 3) {
        mpfr_t offset;
        mpfr_init2(offset, fixture.precision);
        mpfr_set_ui(offset, 17, MPFR_RNDN); mpfr_div_ui(offset, offset, 688, MPFR_RNDN);
        mpfr_add(input, input, offset, MPFR_RNDN); mpfr_clear(offset);
    }
    sqlite3_finalize(row); sqlite3_close(database);
    fixture.source = test_num_from_mpfr(input);
    fixture.previous = bench_number_from_mpfr(input, fixture.precision);
    bool source_equal = num_get_prec_bits(fixture.source) == fixture.precision &&
        legacy_num_get_prec_bits(fixture.previous) == fixture.precision &&
        test_num_real_to_mpfr(fixture.source, actual) && mpfr_equal_p(actual, input) &&
        bench_number_to_mpfr(fixture.previous, actual) && mpfr_equal_p(actual, input);
    require(source_equal, "complete original source equality and precision");
    independent(expected, input, fixture.family, 512);
    independent(confirmed, input, fixture.family, 1024);
    require(mpfr_equal_p(expected, confirmed), "two independently widened nearest-even references");
    number_t candidate = candidates[fixture.family](fixture.source);
    require(num_is_valid(candidate) && num_get_prec_bits(candidate) == fixture.precision &&
            test_num_real_to_mpfr(candidate, actual) && mpfr_equal_p(actual, expected),
            "native accuracy and physical precision");
    num_destroy(&candidate);
    unsigned enabled = 1;
    printf("# input,%s,%zu,%u,stored-dyadic\n# established_sources_equal,1\n",
           names[fixture.family], fixture.precision, selected);
    for (unsigned engine = 1; engine < 3; ++engine) {
        legacy_number_t result = reference_call(&fixture, engine);
        size_t physical = legacy_num_get_prec_bits(result);
        bool exported = legacy_num_is_finite(result) && bench_number_to_mpfr(result, actual);
        bool policy = physical == fixture.precision;
        bool matched = exported && policy && mpfr_equal_p(actual, expected);
        printf("# engine,%u,%s,exported,%u,precision,%zu,policy,%u,correct,%u\n", engine,
               engine == 1 ? "Number-public" : "Number-guarded-composition", exported, physical, policy, matched);
        if (matched) enabled |= 1u << engine;
        legacy_num_destroy(&result);
    }
    fflush(stdout);
    if (!getenv("NUMBER_BENCH_VALIDATE_ONLY")) {
        const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
        bench_measurements_t observations;
        require(bench_measure(run, &fixture, enabled, minimum ? strtod(minimum, NULL) * .001 : .03,
                              &observations), "sequential complete owning observations");
        double cpu[3] = {0}, wall[3] = {0};
        for (unsigned engine = 0; engine < 3; ++engine) {
            if (!((enabled >> engine) & 1)) continue;
            unsigned cpu_flags, wall_flags;
            require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                    bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "per-clock timing audit");
            for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
                printf("sample,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", names[fixture.family], fixture.precision,
                       engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
            printf("median,%s,%zu,%u,%.12g,%.12g,%.6f\n", names[fixture.family], fixture.precision,
                   engine, cpu[engine], wall[engine], cpu[0] / cpu[engine]);
        }
    }
    num_destroy(&fixture.source); legacy_num_destroy(&fixture.previous);
    mpfr_clears(input, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
}
