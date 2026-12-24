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

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#include "beta_complex_reference.h"
#include "beta_density_reference.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER2_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number2_t source[3];
    number_t established[3];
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

static bool capture(number2_t value, mpc_ptr output)
{
    number2_t real = num2_real_part(value), imaginary = num2_imag_part(value);
    bool ok = test_num2_snapshot_to_mpfr(real, mpc_realref(output)) &&
              test_num2_snapshot_to_mpfr(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

static number2_t argument(const char *real_text, const char *imaginary_text, size_t precision, bool dyadic)
{
    number2_t real = num2_create_from_string(real_text), imaginary = num2_create_from_string(imaginary_text);
    if (dyadic && num2_is_valid(real) && num2_is_valid(imaginary)) {
        mpfr_t coordinate;
        mpfr_init2(coordinate, precision);
        number2_t *parts[] = {&real, &imaginary};
        for (unsigned index = 0; index < 2; ++index) {
            require(test_num2_snapshot_to_mpfr(*parts[index], coordinate), "original dyadic input capture");
            num2_destroy(parts[index]);
            *parts[index] = test_num2_from_mpfr(coordinate);
        }
        mpfr_clear(coordinate);
    }
    number2_t result = num2_is_valid(real) && num2_is_valid(imaginary) ?
        num2_create_from_parts(real, imaginary) : (number2_t){0};
    num2_destroy(&real); num2_destroy(&imaginary);
    return result;
}

static number2_t candidate(const fixture_t *fixture)
{
    if (fixture->density)
        return fixture->logarithmic ? num2_logbeta_pdf(fixture->source[0], fixture->source[1], fixture->source[2]) :
                                     num2_beta_pdf(fixture->source[0], fixture->source[1], fixture->source[2]);
    return fixture->logarithmic ? num2_logbeta(fixture->source[0], fixture->source[1]) :
                                 num2_beta(fixture->source[0], fixture->source[1]);
}

/* Restore analytic upper/lower-bank turns when the established real API returns log-absolute-Gamma. */
static number_t logarithmic_gamma(number_t source, size_t working)
{
    number_t result = num_lgamma(source);
    if (num_is_real(source)) {
        number_t real = num_real_part(source), imaginary = num_imag_part(source);
        if (num_to_double(real) < 0) {
            number_t turns = num_floor(real), pi = num_const_prec(NUM_PI, working);
            number_t phase = num_mul(turns, pi);
            if (signbit(num_to_double(imaginary))) {
                number_t opposite = num_neg(phase);
                num_destroy(&phase); phase = opposite;
            }
            number_t component = num_mul(NUM_I, phase), combined = num_add(result, component);
            num_destroy(&result); result = combined;
            num_destroy(&turns); num_destroy(&pi); num_destroy(&phase); num_destroy(&component);
        }
        num_destroy(&real); num_destroy(&imaginary);
    }
    return result;
}

static number_t established(const fixture_t *fixture, unsigned engine)
{
    number_t result;
    if (engine == 1) {
        if (fixture->density)
            result = fixture->logarithmic ? num_logbeta_pdf(fixture->established[0], fixture->established[1],
                                                            fixture->established[2]) :
                                           num_beta_pdf(fixture->established[0], fixture->established[1],
                                                         fixture->established[2]);
        else result = fixture->logarithmic ? num_logbeta(fixture->established[0], fixture->established[1]) :
                                            num_beta(fixture->established[0], fixture->established[1]);
    } else {
        size_t working = fixture->precision + 96;
        unsigned first = fixture->density ? 1 : 0;
        bool logarithmic = fixture->logarithmic || fixture->density;
        number_t a = num_const_prec(fixture->established[first], working);
        number_t b = num_const_prec(fixture->established[first + 1], working);
        number_t sum = num_add(a, b);
        number_t ga = logarithmic ? logarithmic_gamma(a, working) : num_gamma(a);
        number_t gb = logarithmic ? logarithmic_gamma(b, working) : num_gamma(b);
        number_t gs = logarithmic ? logarithmic_gamma(sum, working) : num_gamma(sum);
        number_t numerator = logarithmic ? num_add(ga, gb) : num_mul(ga, gb);
        result = logarithmic ? num_sub(numerator, gs) : num_div(numerator, gs);
        if (fixture->density) {
            number_t x = num_const_prec(fixture->established[0], working), complement = num_sub(NUM_ONE, x);
            number_t alpha = num_sub(a, NUM_ONE), beta = num_sub(b, NUM_ONE);
            number_t log_x = num_log(x), log_complement = num_log(complement);
            number_t left = num_mul(alpha, log_x), right = num_mul(beta, log_complement);
            number_t combined = num_add(left, right), logarithm = num_sub(combined, result);
            num_destroy(&result);
            result = fixture->logarithmic ? num_clone(logarithm) : num_exp(logarithm);
            num_destroy(&x); num_destroy(&complement); num_destroy(&alpha); num_destroy(&beta);
            num_destroy(&log_x); num_destroy(&log_complement); num_destroy(&left); num_destroy(&right);
            num_destroy(&combined); num_destroy(&logarithm);
        }
        num_destroy(&a); num_destroy(&b); num_destroy(&sum);
        num_destroy(&ga); num_destroy(&gb); num_destroy(&gs); num_destroy(&numerator);
    }
    if (num_is_finite(result) && num_get_effective_prec_bits(result) != fixture->precision) {
        number_t rounded = num_const_prec(result, fixture->precision);
        num_destroy(&result); result = rounded;
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number2_t result = candidate(fixture);
            require(num2_is_valid(result), "candidate timed owner");
            sink ^= result.storage[0];
            num2_destroy(&result);
        } else {
            number_t result = established(fixture, engine);
            require(num_is_finite(result), "established timed owner");
            num_destroy(&result);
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
        num2_set_default_prec_bits(fixture.precision) || num_set_default_prec_bits(fixture.precision)) return 2;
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
        require(num2_is_valid(fixture.source[index]), "original finite Cartesian input");
    }
    sqlite3_finalize(row); sqlite3_close(database);
    bool source_matched = true;
    for (unsigned index = 0; index < arity && source_matched; ++index)
        source_matched = bench_number_try_from_num2(fixture.source[index], fixture.precision, true,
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
    number2_t result = candidate(&fixture);
    require(num2_is_valid(result) && capture(result, actual) && !mpc_cmp(expected, actual),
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
            number_t old = established(&fixture, engine);
            exported = num_is_finite(old) && bench_number_to_mpc(old, actual);
            physical = num_is_finite(old) ? num_get_prec_bits(old) : 0;
            policy = bench_result_precision_equal(result, old, fixture.precision);
            matched = exported && policy && !mpc_cmp(expected, actual);
            num_destroy(&old);
        }
        printf("# engine,%u,%s,exported,%u,precision,%zu,policy,%u,correct,%u\n", engine,
               engine == 1 ? "Number-public-beta-family" : "Number-guarded-gamma-composition",
               exported, physical, policy, matched);
        if (matched) enabled |= 1u << engine;
        else if (exported) mpfr_printf("# engine_mismatch,%u,%Ra,%Ra\n", engine,
                                       mpc_realref(actual), mpc_imagref(actual));
    }
    num2_destroy(&result);
    fflush(stdout);
    if (!getenv("NUMBER2_BENCH_VALIDATE_ONLY")) {
        const char *minimum = getenv("NUMBER2_BENCH_MIN_MS");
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
        num2_destroy(fixture.source + index); num_destroy(fixture.established + index);
    }
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    mpfr_free_cache();
    return 0;
}
