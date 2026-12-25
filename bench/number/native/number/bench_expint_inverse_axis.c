/**
 * @file bench_expint_inverse_axis.c
 * @brief Prepared owning real-axis Cartesian inverse comparisons with independent precision admission.
 *
 * Both APIs receive independently verified identical stored coordinates. Two widened MPFR roots
 * qualify every native output before timing. Raw public Number results and explicitly guarded
 * compositions have separate accuracy and physical-precision admission. Nine rotating complete
 * owning samples retain independent CPU/wall outlier flags, including rejected observations.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_INVEXPINT_REFERENCE_ACCESS
#include "invexpint_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source;
    legacy_number_t established;
    size_t precision;
    unsigned family;
} fixture_t;

static number_t (*const functions[])(number_t) = {num_invEi, num_invE1, num_invLi};
static legacy_number_t (*const established_functions[])(legacy_number_t) = {legacy_num_invEi, legacy_num_invE1, legacy_num_invLi};
static const char *const names[] = {"invEi_axis", "invE1_axis", "invLi_axis"};

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL inverse-axis benchmark errno=%d: %s\n", errno, message);
        abort();
    }
}

static bool capture(number_t value, mpc_ptr output)
{
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool ok = test_num_to_mpfr(real, mpc_realref(output)) &&
              test_num_real_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

static legacy_number_t established(const fixture_t *fixture, unsigned engine)
{
    if (engine == 1) return established_functions[fixture->family](fixture->established);
    legacy_number_t source = legacy_num_const_prec(fixture->established, fixture->precision + 96);
    legacy_number_t work = established_functions[fixture->family](source);
    legacy_number_t result = legacy_num_is_finite(work) ? legacy_num_const_prec(work, fixture->precision) : (legacy_number_t){0};
    legacy_num_destroy(&source); legacy_num_destroy(&work);
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number_t result = functions[fixture->family](fixture->source);
            require(num_is_valid(result), "candidate timed inverse owner");
            num_destroy(&result);
        } else {
            legacy_number_t result = established(fixture, engine);
            require(legacy_num_is_finite(result), "established timed inverse owner");
            legacy_num_destroy(&result);
        }
    }
}

static void reference(mpfr_ptr output, mpfr_srcptr target, unsigned family, size_t working)
{
    mpfr_t root;
    mpfr_init2(root, working);
    require(invexpint_reference(root, target, family == 1, working), "independent root convergence");
    if (family == 2) mpfr_exp(root, root, MPFR_RNDN);
    mpfr_set(output, root, MPFR_RNDN);
    mpfr_clear(root);
}

/* Set up and admit engines before any sequential calibrated observation is taken. */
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
            sqlite3_prepare_v2(database, "SELECT * FROM inverse_axis_case WHERE id=?1 AND domain=0",
                              -1, &row, NULL) == SQLITE_OK &&
            sqlite3_bind_int(row, 1, (int)selected) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW,
            "persistent finite original target");
    fixture.family = (unsigned)sqlite3_column_int(row, 1);
    unsigned kind = (unsigned)sqlite3_column_int(row, 2);
    require(fixture.family < 3 && kind < 3, "finite family and input policy");
    mpfr_t target, expected, confirmed;
    mpfr_inits2(fixture.precision, target, expected, confirmed, (mpfr_ptr)0);
    if (kind == 1) mpfr_const_pi(target, MPFR_RNDN);
    else if (kind == 2) mpfr_const_euler(target, MPFR_RNDN);
    else {
        number_t parsed = num_create_from_string((const char *)sqlite3_column_text(row, 3));
        require(num_is_valid(parsed) && test_num_snapshot_to_mpfr(parsed, target), "stored target capture");
        num_destroy(&parsed);
    }
    sqlite3_finalize(row); sqlite3_close(database);
    number_t real = test_num_from_mpfr(target), imaginary = num_create_from_double(0.0);
    fixture.source = num_create_from_parts(real, imaginary);
    num_destroy(&real); num_destroy(&imaginary);
    require(num_is_valid(fixture.source), "complete Cartesian source owner");
    bool source_matched = bench_number_try_from_number(fixture.source, fixture.precision, true,
                                                    &fixture.established);
    reference(expected, target, fixture.family, 2 * fixture.precision + 512);
    reference(confirmed, target, fixture.family, 2 * fixture.precision + 1024);
    require(mpfr_equal_p(expected, confirmed), "two independently widened inverse roundings");
    mpc_t actual, wanted;
    mpc_init2(actual, fixture.precision); mpc_init2(wanted, fixture.precision);
    mpfr_set(mpc_realref(wanted), expected, MPFR_RNDN); mpfr_set_zero(mpc_imagref(wanted), 1);
    number_t result = functions[fixture.family](fixture.source);
    require(num_is_valid(result) && capture(result, actual) && !mpc_cmp(actual, wanted) &&
            num_get_prec_bits(result) == fixture.precision, "independent candidate precision and coordinates");
    printf("# input,%s,%zu,%u,stored-dyadic\n# established_sources_equal,%u\n",
           names[fixture.family], fixture.precision, selected, source_matched);
    unsigned enabled = 1;
    for (unsigned engine = 1; engine < 3; ++engine) {
        bool exported = false, policy = false, matched = false;
        size_t physical = 0;
        if (source_matched) {
            legacy_number_t previous = established(&fixture, engine);
            exported = legacy_num_is_finite(previous) && bench_number_to_mpc(previous, actual);
            physical = legacy_num_is_finite(previous) ? legacy_num_get_prec_bits(previous) : 0;
            policy = bench_result_precision_equal(result, previous, fixture.precision);
            matched = exported && policy && !mpc_cmp(actual, wanted);
            legacy_num_destroy(&previous);
        }
        printf("# engine,%u,%s,exported,%u,precision,%zu,policy,%u,correct,%u\n", engine,
               engine == 1 ? "Number-public-inverse" : "Number-guarded-inverse",
               exported, physical, policy, matched);
        if (matched) enabled |= 1u << engine;
    }
    num_destroy(&result);
    fflush(stdout);
    if (!getenv("NUMBER_BENCH_VALIDATE_ONLY")) {
        const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
        bench_measurements_t observations;
        require(bench_measure(run, &fixture, enabled, minimum ? strtod(minimum, NULL) * .001 : .03,
                              &observations), "complete sequential owning observations");
        double cpu[3] = {0}, wall[3] = {0};
        for (unsigned engine = 0; engine < 3; ++engine) {
            if (!((enabled >> engine) & 1)) continue;
            unsigned cpu_flags, wall_flags;
            require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                    bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags),
                    "immutable per-clock outlier audit");
            for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
                printf("sample,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", names[fixture.family], fixture.precision,
                       engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
            printf("median,%s,%zu,%u,%.12g,%.12g,%.6f\n", names[fixture.family], fixture.precision, engine,
                   cpu[engine], wall[engine], cpu[0] / cpu[engine]);
        }
    }
    num_destroy(&fixture.source); legacy_num_destroy(&fixture.established);
    mpfr_clears(target, expected, confirmed, (mpfr_ptr)0);
    mpc_clear(actual); mpc_clear(wanted); mpfr_free_cache();
    return 0;
}
