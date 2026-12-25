/**
 * @file bench_beta_complex.c
 * @brief Original-source owning comparisons for complex Beta, log-Beta and their density family.
 *
 * Persistent Cartesian fixtures are either retained exactly or explicitly captured as target-budget
 * dyadics for both engines. Independent widened Gamma references qualify every result before timing.
 * The established public Beta API and a guarded public Gamma composition have separate accuracy flags;
 * neither a precision tag nor a lower-precision result establishes comparability. Complete result and
 * intermediate ownership remains inside each rotating observation. CPU and wall outliers are retained
 * and excluded independently, without changing recorded baselines.
 */
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "beta_complex_reference.h"
#include "beta_density_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source[3];
    legacy_number_t established[3];
    size_t precision;
    bool logarithmic;
    bool density;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex Beta benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static bool capture(number_t value, mpc_ptr output)
{
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool ok = test_num_snapshot_to_mpfr(real, mpc_realref(output)) &&
              test_num_snapshot_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

static number_t argument(const char *real_text, const char *imaginary_text, size_t precision, bool dyadic)
{
    number_t real = num_create_from_string(real_text), imaginary = num_create_from_string(imaginary_text);
    if (dyadic && num_is_valid(real) && num_is_valid(imaginary)) {
        mpfr_t coordinate;
        mpfr_init2(coordinate, precision);
        number_t *parts[] = {&real, &imaginary};
        for (unsigned index = 0; index < 2; ++index) {
            require(test_num_snapshot_to_mpfr(*parts[index], coordinate), "original dyadic input capture");
            num_destroy(parts[index]);
            *parts[index] = test_num_from_mpfr(coordinate);
        }
        mpfr_clear(coordinate);
    }
    number_t result = num_is_valid(real) && num_is_valid(imaginary) ?
        num_create_from_parts(real, imaginary) : (number_t){0};
    num_destroy(&real); num_destroy(&imaginary);
    return result;
}

static number_t candidate(const fixture_t *fixture)
{
    if (fixture->density)
        return fixture->logarithmic ? num_logbeta_pdf(fixture->source[0], fixture->source[1], fixture->source[2]) :
                                     num_beta_pdf(fixture->source[0], fixture->source[1], fixture->source[2]);
    return fixture->logarithmic ? num_logbeta(fixture->source[0], fixture->source[1]) :
                                 num_beta(fixture->source[0], fixture->source[1]);
}

/* Restore analytic upper/lower-bank turns when the established real API returns log-absolute-Gamma. */
static legacy_number_t logarithmic_gamma(legacy_number_t source, size_t working)
{
    legacy_number_t result = legacy_num_lgamma(source);
    if (legacy_num_is_real(source)) {
        legacy_number_t real = legacy_num_real_part(source), imaginary = legacy_num_imag_part(source);
        if (legacy_num_to_double(real) < 0) {
            legacy_number_t turns = legacy_num_floor(real), pi = legacy_num_const_prec(LEGACY_NUM_PI, working);
            legacy_number_t phase = legacy_num_mul(turns, pi);
            if (signbit(legacy_num_to_double(imaginary))) {
                legacy_number_t opposite = legacy_num_neg(phase);
                legacy_num_destroy(&phase); phase = opposite;
            }
            legacy_number_t component = legacy_num_mul(LEGACY_NUM_I, phase), combined = legacy_num_add(result, component);
            legacy_num_destroy(&result); result = combined;
            legacy_num_destroy(&turns); legacy_num_destroy(&pi); legacy_num_destroy(&phase); legacy_num_destroy(&component);
        }
        legacy_num_destroy(&real); legacy_num_destroy(&imaginary);
    }
    return result;
}

static legacy_number_t established(const fixture_t *fixture, unsigned engine)
{
    legacy_number_t result;
    if (engine == 1) {
        if (fixture->density)
            result = fixture->logarithmic ? legacy_num_logbeta_pdf(fixture->established[0], fixture->established[1],
                                                            fixture->established[2]) :
                                           legacy_num_beta_pdf(fixture->established[0], fixture->established[1],
                                                         fixture->established[2]);
        else result = fixture->logarithmic ? legacy_num_logbeta(fixture->established[0], fixture->established[1]) :
                                            legacy_num_beta(fixture->established[0], fixture->established[1]);
    } else {
        size_t working = fixture->precision + 96;
        unsigned first = fixture->density ? 1 : 0;
        bool logarithmic = fixture->logarithmic || fixture->density;
        legacy_number_t a = legacy_num_const_prec(fixture->established[first], working);
        legacy_number_t b = legacy_num_const_prec(fixture->established[first + 1], working);
        legacy_number_t sum = legacy_num_add(a, b);
        legacy_number_t ga = logarithmic ? logarithmic_gamma(a, working) : legacy_num_gamma(a);
        legacy_number_t gb = logarithmic ? logarithmic_gamma(b, working) : legacy_num_gamma(b);
        legacy_number_t gs = logarithmic ? logarithmic_gamma(sum, working) : legacy_num_gamma(sum);
        legacy_number_t numerator = logarithmic ? legacy_num_add(ga, gb) : legacy_num_mul(ga, gb);
        result = logarithmic ? legacy_num_sub(numerator, gs) : legacy_num_div(numerator, gs);
        if (fixture->density) {
            legacy_number_t x = legacy_num_const_prec(fixture->established[0], working), complement = legacy_num_sub(LEGACY_NUM_ONE, x);
            legacy_number_t alpha = legacy_num_sub(a, LEGACY_NUM_ONE), beta = legacy_num_sub(b, LEGACY_NUM_ONE);
            legacy_number_t log_x = legacy_num_log(x), log_complement = legacy_num_log(complement);
            legacy_number_t left = legacy_num_mul(alpha, log_x), right = legacy_num_mul(beta, log_complement);
            legacy_number_t combined = legacy_num_add(left, right), logarithm = legacy_num_sub(combined, result);
            legacy_num_destroy(&result);
            result = fixture->logarithmic ? legacy_num_clone(logarithm) : legacy_num_exp(logarithm);
            legacy_num_destroy(&x); legacy_num_destroy(&complement); legacy_num_destroy(&alpha); legacy_num_destroy(&beta);
            legacy_num_destroy(&log_x); legacy_num_destroy(&log_complement); legacy_num_destroy(&left); legacy_num_destroy(&right);
            legacy_num_destroy(&combined); legacy_num_destroy(&logarithm);
        }
        legacy_num_destroy(&a); legacy_num_destroy(&b); legacy_num_destroy(&sum);
        legacy_num_destroy(&ga); legacy_num_destroy(&gb); legacy_num_destroy(&gs); legacy_num_destroy(&numerator);
    }
    if (legacy_num_is_finite(result) && legacy_num_get_effective_prec_bits(result) != fixture->precision) {
        legacy_number_t rounded = legacy_num_const_prec(result, fixture->precision);
        legacy_num_destroy(&result); result = rounded;
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number_t result = candidate(fixture);
            require(num_is_valid(result), "candidate timed owner");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else {
            legacy_number_t result = established(fixture, engine);
            require(legacy_num_is_finite(result), "established timed owner");
            legacy_num_destroy(&result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 5 && argc != 6) return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .logarithmic = atoi(argv[3]) != 0,
                         .density = argc == 6 && atoi(argv[5]) != 0};
    unsigned selected = (unsigned)strtoul(argv[2], NULL, 10);
    bool dyadic = atoi(argv[4]) != 0;
    if (fixture.precision < 53 || fixture.precision > 6656 ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision)) return 2;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    const char *query = fixture.density ? "SELECT * FROM complex_density_case WHERE id=?1 AND domain=0" :
                                          "SELECT * FROM complex_beta_case WHERE id=?1 AND pole=0";
    unsigned arity = fixture.density ? 3 : 2;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, query,
                              -1, &row, NULL) == SQLITE_OK &&
            sqlite3_bind_int(row, 1, (int)selected) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW,
            "selected persistent finite fixture");
    for (unsigned index = 0; index < arity; ++index) {
        fixture.source[index] = argument((const char *)sqlite3_column_text(row, 1 + 2 * index),
                                        (const char *)sqlite3_column_text(row, 2 + 2 * index),
                                        fixture.precision, dyadic);
        require(num_is_valid(fixture.source[index]), "original finite Cartesian input");
    }
    sqlite3_finalize(row); sqlite3_close(database);
    bool source_matched = true;
    for (unsigned index = 0; index < arity && source_matched; ++index)
        source_matched = bench_number_try_from_number(fixture.source[index], fixture.precision, true,
                                                    fixture.established + index);
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, fixture.precision); mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    bool first_reference = fixture.density ?
        test_beta_density_complex_reference(fixture.source, fixture.logarithmic, 160, expected) :
        test_beta_complex_reference(fixture.source[0], fixture.source[1], fixture.logarithmic, 160, expected);
    bool second_reference = fixture.density ?
        test_beta_density_complex_reference(fixture.source, fixture.logarithmic, 256, confirmed) :
        test_beta_complex_reference(fixture.source[0], fixture.source[1], fixture.logarithmic, 256, confirmed);
    require(first_reference && second_reference && !mpc_cmp(expected, confirmed),
            "independently widened reference agreement");
    number_t result = candidate(&fixture);
    require(num_is_valid(result) && capture(result, actual) && !mpc_cmp(expected, actual),
            "candidate independently rounded coordinates");
    unsigned enabled = 1;
    const char *operation = fixture.density ? (fixture.logarithmic ? "logbeta_pdf" : "beta_pdf") :
                                              (fixture.logarithmic ? "logbeta" : "beta");
    printf("# input,%s,%zu,%u,%s\n# established_sources_equal,%u\n", operation, fixture.precision,
           selected, dyadic ? "stored-dyadic" : "original", source_matched);
    for (unsigned engine = 1; engine < 3; ++engine) {
        bool exported = false, matched = false, policy = false;
        size_t physical = 0;
        if (source_matched) {
            legacy_number_t old = established(&fixture, engine);
            exported = legacy_num_is_finite(old) && bench_number_to_mpc(old, actual);
            physical = legacy_num_is_finite(old) ? legacy_num_get_prec_bits(old) : 0;
            policy = bench_result_precision_equal(result, old, fixture.precision);
            matched = exported && policy && !mpc_cmp(expected, actual);
            legacy_num_destroy(&old);
        }
        printf("# engine,%u,%s,exported,%u,precision,%zu,policy,%u,correct,%u\n", engine,
               engine == 1 ? "Number-public-beta-family" : "Number-guarded-gamma-composition",
               exported, physical, policy, matched);
        if (matched) enabled |= 1u << engine;
        else if (exported) mpfr_printf("# engine_mismatch,%u,%Ra,%Ra\n", engine,
                                       mpc_realref(actual), mpc_imagref(actual));
    }
    num_destroy(&result);
    fflush(stdout);
    if (!getenv("NUMBER_BENCH_VALIDATE_ONLY")) {
        const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
        bench_measurements_t observations;
        require(bench_measure(run, &fixture, enabled, minimum ? strtod(minimum, NULL) * .001 : .05,
                              &observations), "complete owning observations");
        double cpu[3] = {0}, wall[3] = {0};
        for (unsigned engine = 0; engine < 3; ++engine) {
            if (!((enabled >> engine) & 1)) continue;
            unsigned cpu_flags, wall_flags;
            require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                    bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags),
                    "independent immutable CPU and wall audits");
            for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
                printf("sample,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", operation, fixture.precision,
                       engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
            printf("median,%s,%zu,%u,%.12g,%.12g,%.6f\n", operation, fixture.precision, engine,
                   cpu[engine], wall[engine], cpu[0] / cpu[engine]);
        }
    }
    for (unsigned index = 0; index < arity; ++index) {
        num_destroy(fixture.source + index); legacy_num_destroy(fixture.established + index);
    }
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    mpfr_free_cache();
    return 0;
}
