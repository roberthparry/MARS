/**
 * @file bench_geometry.c
 * @brief Owning Cartesian-angle and complex-argument comparisons at identical source/result precision.
 *
 * Inputs are captured outside timing. Number and Number create and release every result; MPFR/MPC
 * references separately measure allocating and reused real outputs. The same sequential calibration,
 * rotating CPU/wall sampling and immutable raw observations are shared with the elementary benchmarks.
 * Each candidate answer is checked against the directly rounded reference before any timings begin.
 * These developer comparisons use external numerical libraries only as independent reference engines.
 */
#include <stdio.h>
#include <gmp.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#include "test_numeric_reference.h"

static number_t argument_current(number_t point, number_t unused)
{
    (void)unused;
    return num_arg(point);
}

static legacy_number_t argument_established(legacy_number_t point, legacy_number_t unused)
{
    (void)unused;
    return legacy_num_arg(point);
}

static number_t absolute_current(number_t point, number_t unused)
{
    (void)unused;
    return num_abs(point);
}

static legacy_number_t absolute_established(legacy_number_t point, legacy_number_t unused)
{
    (void)unused;
    return legacy_num_abs(point);
}

typedef struct {
    const char *name;
    bool complex;
    number_t (*current)(number_t, number_t);
    legacy_number_t (*established)(legacy_number_t, legacy_number_t);
} operation_t;

static const operation_t operations[] = {
    {"atan2", false, num_atan2,       legacy_num_atan2},
    {"arg",   true,  argument_current, argument_established},
    {"hypot", false, num_hypot,       legacy_num_hypot},
    {"abs",   true,  absolute_current, absolute_established},
};

typedef struct {
    size_t bits;
    unsigned operation;
    number_t ordinate, abscissa, point;
    legacy_number_t established_y, established_x, established_point;
    mpfr_t y, x, output;
    mpc_t z;
} fixture_t;

static volatile uintptr_t sink;

static void reference(mpfr_ptr output, const fixture_t *fixture)
{
    if (fixture->operation == 1)
        mpc_arg(output, fixture->z, MPFR_RNDN);
    else if (!fixture->operation)
        mpfr_atan2(output, fixture->y, fixture->x, MPFR_RNDN);
    else if (fixture->operation == 2)
        mpfr_hypot(output, fixture->y, fixture->x, MPFR_RNDN);
    else
        mpc_abs(output, fixture->z, MPFR_RNDN);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *f = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t result = operations[f->operation].current(
                operations[f->operation].complex ? f->point : f->ordinate, f->abscissa);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = operations[f->operation].established(
                operations[f->operation].complex ? f->established_point : f->established_y, f->established_x);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            mpfr_t output;
            mpfr_init2(output, f->bits);
            reference(output, f);
            mpfr_clear(output);
        } else
            reference(f->output, f);
    }
}

static legacy_number_t established(mpfr_srcptr real, mpfr_srcptr imag, size_t bits)
{
    char *literal = NULL;
    int digits = (int)(bits * .3010299956639812) + 8;
    int written = imag ? mpfr_asprintf(&literal, "%.*Rg%+.*Rgi", digits, real, digits, imag) :
                         mpfr_asprintf(&literal, "%.*Rg", digits, real);
    if (written < 0)
        abort();
    legacy_number_t result = legacy_num_create_from_string(literal);
    mpfr_free_str(literal);
    if (legacy_num_set_prec_bits(&result, bits))
        abort();
    return result;
}

/* Export an independent widened clone so the diagnostic string retains every source bit. */
static bool established_equal(legacy_number_t input, mpfr_srcptr expected, bool imaginary)
{
    legacy_number_t part = imaginary ? legacy_num_imag_part(input) : legacy_num_real_part(input);
    legacy_number_t copy = legacy_num_clone(part);
    mpfr_t actual;
    mpfr_init2(actual, mpfr_get_prec(expected));
    bool ok = !legacy_num_set_prec_bits(&copy, mpfr_get_prec(expected) + 32);
    string_t *text = ok ? legacy_num_to_string(copy) : NULL;
    ok = text && !mpfr_set_str(actual, string_c_str(text), 10, MPFR_RNDN) && mpfr_equal_p(actual, expected);
    string_free(text);
    legacy_num_destroy(&copy);
    legacy_num_destroy(&part);
    mpfr_clear(actual);
    return ok;
}

static void measure(unsigned operation, size_t bits, unsigned input_case, double minimum)
{
    static const double coordinates[][2] = {{.125, .375}, {-.375, .8125}, {.8125, -1.375},
                                             {.3141592653589793, -1.3141592653589793}};
    if (num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits))
        abort();
    double y = coordinates[input_case][0], x = coordinates[input_case][1];
    fixture_t f = {.bits = bits, .operation = operation};
    mpfr_inits2(bits, f.y, f.x, f.output, (mpfr_ptr)0);
    mpfr_set_d(f.y, y, MPFR_RNDN);
    mpfr_set_d(f.x, x, MPFR_RNDN);
    bool dense = getenv("NUMBER_BENCH_DENSE") != NULL;
    if (dense) {
        mpfr_set_si(f.y, input_case & 1 ? -17 : 17, MPFR_RNDN);
        mpfr_div_ui(f.y, f.y, 43, MPFR_RNDN);
        mpfr_set_si(f.x, input_case & 2 ? -23 : 23, MPFR_RNDN);
        mpfr_div_ui(f.x, f.x, 47, MPFR_RNDN);
    }
    f.ordinate = test_num_from_mpfr(f.y);
    f.abscissa = test_num_from_mpfr(f.x);
    f.point = num_create_from_parts(f.abscissa, f.ordinate);
    f.established_y = established(f.y, NULL, bits);
    f.established_x = established(f.x, NULL, bits);
    f.established_point = established(f.x, f.y, bits);
    mpq_t captured, expected_source;
    mpq_inits(captured, expected_source, (mpq_ptr)0);
    mpfr_get_q(expected_source, f.y);
    if (!test_num_to_q(f.ordinate, captured) || !mpq_equal(captured, expected_source) ||
        !established_equal(f.established_y, f.y, false) || !established_equal(f.established_point, f.y, true))
        abort();
    mpfr_get_q(expected_source, f.x);
    if (!test_num_to_q(f.abscissa, captured) || !mpq_equal(captured, expected_source) ||
        !established_equal(f.established_x, f.x, false) || !established_equal(f.established_point, f.x, false))
        abort();
    mpq_clears(captured, expected_source, (mpq_ptr)0);
    mpc_init2(f.z, bits);
    mpc_set_fr_fr(f.z, f.x, f.y, MPC_RNDNN);
    number_t answer = operations[operation].current(operations[operation].complex ? f.point : f.ordinate,
                                                     f.abscissa);
    char *text = num_to_c_string(answer);
    mpfr_t actual;
    mpfr_init2(actual, bits);
    reference(f.output, &f);
    if (!text || mpfr_set_str(actual, text, 10, MPFR_RNDN) || !mpfr_equal_p(actual, f.output) ||
        mpfr_signbit(actual) != mpfr_signbit(f.output)) {
        fprintf(stderr, "Geometry reference mismatch: %s bits=%zu case=%u actual=%s\n",
                operations[operation].name, bits, input_case, text ? text : "invalid");
        abort();
    }
    free(text);
    num_destroy(&answer);
    mpfr_clear(actual);
    const char *domain = operations[operation].complex ? "complex" : "real", *name = operations[operation].name;
    printf("# input,%s,%s,%zu,%u,%a,%a\n", domain, name, bits, input_case, y, x);
    printf("# dense_input,%u\n", dense);
    printf("# reference_kind,%s,%s,%zu,%s-native\n", domain, name, bits,
           operations[operation].complex ? "MPC" : "MPFR");
    bench_measurements_t observations;
    if (!bench_measure(run, &f, 15, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample) {
        for (unsigned index = 0; index < BENCH_MEASURE_ENGINES; ++index) {
            unsigned engine = (sample + index) % BENCH_MEASURE_ENGINES;
            printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", domain, name, bits, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample],
                   observations.wall[engine][sample]);
        }
    }
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,%s,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", domain, name, bits,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    fflush(stdout);
    num_destroy(&f.ordinate);
    num_destroy(&f.abscissa);
    num_destroy(&f.point);
    legacy_num_destroy(&f.established_y);
    legacy_num_destroy(&f.established_x);
    legacy_num_destroy(&f.established_point);
    mpfr_clears(f.y, f.x, f.output, (mpfr_ptr)0);
    mpc_clear(f.z);
}

int main(int argc, char **argv)
{
    if (argc > 4)
        return 2;
    size_t operation = 2, bits = 0, input_case = 3;
    size_t *arguments[] = {&operation, &bits, &input_case};
    for (int i = 1; i < argc; ++i) {
        char *end;
        unsigned long value = strtoul(argv[i], &end, 10);
        if (!*argv[i] || *end)
            return 2;
        *arguments[i - 1] = value;
    }
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .005;
    if (operation > 5 || input_case >= 4 || minimum <= 0 || minimum > 1 ||
        (bits && num_set_default_prec_bits(bits)))
        return 2;
    const size_t precisions[] = {53, 106, 256};
    for (size_t p = 0; p < (bits ? 1 : sizeof(precisions) / sizeof(*precisions)); ++p) {
        size_t precision = bits ? bits : precisions[p];
        for (unsigned op = 0; op < 4; ++op)
            if ((operation < 2 && operation == op) || (operation == 2 && op < 2) ||
                (operation == 3 && op == 2) || (operation == 4 && op == 3) || (operation == 5 && op >= 2))
                measure(op, precision, input_case, minimum);
    }
    mpfr_free_cache();
    return 0;
}
