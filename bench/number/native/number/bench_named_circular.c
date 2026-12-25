/**
 * @file bench_named_circular.c
 * @brief Owning named-angle circular benchmarks against Number and MPFR's exact unit-angle functions.
 *
 * Both public implementations receive the same named mathematical angle. MPFR receives an integer
 * numerator and an exact integer period through sinu/cosu/tanu, avoiding a rounded approximation of
 * pi. Two wider references verify the candidate before timing. Every result's construction and release
 * belong to its owning measurement; setup, cache warming and reference validation remain outside it.
 * Reciprocal functions use an independently checked guarded composition because MPFR has no cotu,
 * secu or cscu entry. All nine rotating CPU/wall observations remain available for outlier review.
 */
#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#include "test_numeric_reference.h"

typedef struct {
    const char *name;
    number_t (*current)(number_t);
    legacy_number_t (*established)(legacy_number_t);
    int (*reference)(mpfr_ptr, mpfr_srcptr, unsigned long, mpfr_rnd_t);
} operation_t;

static const operation_t operations[] = {
    {"sin",   num_sin,   legacy_num_sin,   mpfr_sinu},
    {"cos",   num_cos,   legacy_num_cos,   mpfr_cosu},
    {"tan",   num_tan,   legacy_num_tan,   mpfr_tanu},
    {"cot",   num_cot,   legacy_num_cot,   NULL},
    {"sec",   num_sec,   legacy_num_sec,   NULL},
    {"cosec", num_cosec, legacy_num_cosec, NULL},
};

typedef struct {
    number_t source;
    legacy_number_t established;
    mpfr_t numerator, output;
    size_t precision, work;
    unsigned operation;
    unsigned long period;
} fixture_t;

static volatile uintptr_t sink;

static void reference(fixture_t *fixture, mpfr_ptr output, size_t work)
{
    const operation_t *operation = operations + fixture->operation;
    if (operation->reference) {
        operation->reference(output, fixture->numerator, fixture->period, MPFR_RNDN);
        return;
    }
    mpfr_t sine, cosine;
    mpfr_inits2(work, sine, cosine, (mpfr_ptr)0);
    if (fixture->operation != 4)
        mpfr_sinu(sine, fixture->numerator, fixture->period, MPFR_RNDN);
    if (fixture->operation != 5)
        mpfr_cosu(cosine, fixture->numerator, fixture->period, MPFR_RNDN);
    if (fixture->operation == 3)
        mpfr_div(output, cosine, sine, MPFR_RNDN);
    else
        mpfr_ui_div(output, 1, fixture->operation == 4 ? cosine : sine, MPFR_RNDN);
    mpfr_clears(sine, cosine, (mpfr_ptr)0);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t result = operations[fixture->operation].current(fixture->source);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = operations[fixture->operation].established(fixture->established);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            reference(fixture, result, fixture->work);
            mpfr_clear(result);
        } else
            reference(fixture, fixture->output, fixture->work);
    }
}

int main(int argc, char **argv)
{
    if (argc < 4 || argc > 5)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10);
    unsigned angle = strtoul(argv[2], NULL, 10), operation = strtoul(argv[3], NULL, 10);
    bool snapshot = argc == 5 && strtoul(argv[4], NULL, 10);
    const number_t angles[] = {
        NUM_PI, NUM_2PI, NUM_PI_2, NUM_NEG_PI_2, NUM_PI_4, NUM_3PI_4, NUM_PI_6, NUM_PI_3
    };
    const legacy_number_t established[] = {
        LEGACY_NUM_PI, LEGACY_NUM_2PI, LEGACY_NUM_PI_2, LEGACY_NUM_NEG_PI_2, LEGACY_NUM_PI_4, LEGACY_NUM_3PI_4, LEGACY_NUM_PI_6, LEGACY_NUM_PI_3
    };
    const long numerators[] = {1, 2, 1, -1, 1, 3, 1, 1};
    const unsigned long periods[] = {2, 2, 4, 4, 8, 8, 12, 6};
    if (angle >= sizeof(angles) / sizeof(*angles) || operation >= sizeof(operations) / sizeof(*operations) ||
        !precision || precision > 16384 || num_set_default_prec_bits(precision) || legacy_num_set_default_prec_bits(precision))
        return 2;
    fixture_t fixture = {.precision = precision, .work = precision + 32, .operation = operation,
                          .period = periods[angle], .established = established[angle]};
    fixture.source = snapshot ? num_const_prec(angles[angle], precision) : angles[angle];
    if (snapshot)
        fixture.established = legacy_num_const_prec(fixture.established, precision);
    mpfr_init2(fixture.numerator, 16);
    mpfr_init2(fixture.output, precision);
    mpfr_set_si(fixture.numerator, numerators[angle], MPFR_RNDN);
    mpfr_t expected, confirm, actual;
    mpfr_inits2(precision + 256, expected, confirm, actual, (mpfr_ptr)0);
    reference(&fixture, expected, precision + 256);
    mpfr_set_prec(confirm, precision + 512);
    reference(&fixture, confirm, precision + 512);
    mpfr_prec_round(expected, precision, MPFR_RNDN);
    mpfr_prec_round(confirm, precision, MPFR_RNDN);
    mpq_t value;
    mpq_init(value);
    int status = 0;
    number_t result = operations[operation].current(fixture.source);
    if (!mpfr_number_p(expected)) {
        bool valid_pole = !num_is_valid(result) && errno == EDOM;
        printf("# pole,%zu,%u,%u,%s\n", precision, angle, operation, valid_pole ? "verified" : "FAIL");
        status = valid_pole ? 0 : 1;
        goto finish;
    }
    mpfr_set_prec(actual, precision);
    if (!mpfr_equal_p(expected, confirm) || !num_is_valid(result) || !test_num_to_q(result, value))
        abort();
    mpfr_set_q(actual, value, MPFR_RNDN);
    if (!mpfr_equal_p(actual, expected))
        abort();
    reference(&fixture, actual, fixture.work);
    while (!mpfr_equal_p(actual, expected)) {
        fixture.work += 32;
        if (fixture.work > precision + 256)
            abort();
        reference(&fixture, actual, fixture.work);
    }
    num_destroy(&result);
    char name[48];
    snprintf(name, sizeof(name), "%s_named%u_%s", operations[operation].name, angle, snapshot ? "snapshot" : "shared");
    printf("# input,real,%s,%zu,%u\n", name, precision, angle);
    printf("# reference_kind,MPFR-exact-unit-angle,period=%lu,work=%zu\n", fixture.period, fixture.work);
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .01;
    bench_measurements_t observations;
    if (!bench_measure(run, &fixture, 15, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", name, precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
finish:
    num_destroy(&result);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.established);
    mpq_clear(value);
    mpfr_clears(expected, confirm, actual, fixture.numerator, fixture.output, (mpfr_ptr)0);
    mpfr_free_cache();
    return status;
}
