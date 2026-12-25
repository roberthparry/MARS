/**
 * @file bench_probability_complex.c
 * @brief Complete owning Gaussian lifetimes against same-precision Number and MPC compositions.
 *
 * Captured Cartesian coordinates are identical before timing. Two independently wider MPC
 * compositions establish each final component rounding. Cached normalisation is prepared outside
 * timing for every engine; intermediate MPC owners remain part of its composition's lifetime.
 * Reused destination measurements are separate diagnostics. Raw rotating CPU/wall observations
 * and any established-Number rounding difference remain visible rather than changing the reference.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>
#include <stdint.h>
#include <stdlib.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "test_numeric_reference.h"

typedef struct {
    number_t source;
    legacy_number_t established;
    size_t precision;
    unsigned operation;
    bool round_established;
    mpc_t input, output;
    mpfr_t normaliser;
} fixture_t;

static volatile uintptr_t sink;
static number_t (*const native_functions[])(number_t) = {
    num_normal_pdf, num_normal_logpdf, num_normal_pdfinv, num_normal_logpdfinv
};
static legacy_number_t (*const established_functions[])(legacy_number_t) = {
    legacy_num_normal_pdf, legacy_num_normal_logpdf, legacy_num_normal_pdfinv, legacy_num_normal_logpdfinv
};

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Complex Gaussian benchmark fixture failure: errno=%d\n", errno);
        abort();
    }
}

/* The real normaliser is borrowed; composition intermediates use the destination's precision. */
static void reference_evaluate(mpc_ptr output, mpc_srcptr input, mpfr_srcptr normaliser, unsigned operation)
{
    if (operation < 2) {
        mpc_sqr(output, input, MPC_RNDNN);
        mpc_neg(output, output, MPC_RNDNN);
        mpfr_sub(mpc_realref(output), mpc_realref(output), normaliser, MPFR_RNDN);
        mpc_div_2ui(output, output, 1, MPC_RNDNN);
        if (!operation)
            mpc_exp(output, output, MPC_RNDNN);
    } else {
        if (operation == 2)
            mpc_log(output, input, MPC_RNDNN);
        else
            mpc_set(output, input, MPC_RNDNN);
        mpc_mul_si(output, output, -2, MPC_RNDNN);
        mpfr_sub(mpc_realref(output), mpc_realref(output), normaliser, MPFR_RNDN);
        mpc_sqrt(output, output, MPC_RNDNN);
    }
}

static void reference_round(mpc_ptr output, mpc_srcptr input, size_t working, unsigned operation)
{
    mpc_t source, value;
    mpfr_t normaliser;
    mpc_init2(source, working);
    mpc_init2(value, working);
    mpfr_init2(normaliser, working);
    mpc_set(source, input, MPC_RNDNN);
    mpfr_const_pi(normaliser, MPFR_RNDN);
    mpfr_mul_2ui(normaliser, normaliser, 1, MPFR_RNDN);
    mpfr_log(normaliser, normaliser, MPFR_RNDN);
    reference_evaluate(value, source, normaliser, operation);
    mpc_set(output, value, MPC_RNDNN);
    mpc_clear(source);
    mpc_clear(value);
    mpfr_clear(normaliser);
}

static legacy_number_t established_evaluate(fixture_t *fixture)
{
    legacy_number_t result = established_functions[fixture->operation](fixture->established);
    if (fixture->round_established)
        require(!legacy_num_set_prec_bits(&result, fixture->precision));
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t result = native_functions[fixture->operation](fixture->source);
            require(num_is_valid(result));
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established_evaluate(fixture);
            require(legacy_num_is_finite(result));
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            mpc_t result;
            mpc_init2(result, fixture->precision);
            reference_evaluate(result, fixture->input, fixture->normaliser, fixture->operation);
            mpc_clear(result);
        } else {
            reference_evaluate(fixture->output, fixture->input, fixture->normaliser, fixture->operation);
        }
    }
}

/* Recover exact stored coordinates without decimal transport or candidate numerical evaluation. */
static bool native_to_mpc(number_t source, mpc_ptr output)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    mpq_t coordinate;
    mpq_init(coordinate);
    bool ok = test_num_to_q(real, coordinate);
    if (ok)
        mpfr_set_q(mpc_realref(output), coordinate, MPFR_RNDN);
    ok = ok && test_num_to_q(imaginary, coordinate);
    if (ok)
        mpfr_set_q(mpc_imagref(output), coordinate, MPFR_RNDN);
    mpq_clear(coordinate);
    num_destroy(&real);
    num_destroy(&imaginary);
    return ok;
}

/* Check independent component roundings before recording any complete-lifetime measurements. */
int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10);
    unsigned selected = strtoul(argv[2], NULL, 10), operation = strtoul(argv[3], NULL, 10);
    static const double coordinates[][2] = {{.125, .25}, {1.25, -.75}, {-2.0, 1.5}};
    static const char *const names[] = {"normal_pdf", "normal_logpdf", "normal_pdfinv", "normal_logpdfinv"};
    if (selected >= sizeof(coordinates) / sizeof(*coordinates) || operation >= 4 ||
        num_set_default_prec_bits(precision) || legacy_num_set_default_prec_bits(precision))
        return 2;
    fixture_t fixture = {.precision = precision, .operation = operation};
    mpc_init2(fixture.input, precision);
    mpc_init2(fixture.output, precision);
    mpfr_init2(fixture.normaliser, precision);
    mpc_set_d_d(fixture.input, coordinates[selected][0], coordinates[selected][1], MPC_RNDNN);
    bool dense = getenv("NUMBER_BENCH_DENSE") != NULL;
    if (dense) {
        mpfr_t offset;
        mpfr_init2(offset, precision);
        mpfr_set_ui(offset, 17, MPFR_RNDN);
        mpfr_div_ui(offset, offset, 43 * 16, MPFR_RNDN);
        mpfr_add(mpc_realref(fixture.input), mpc_realref(fixture.input), offset, MPFR_RNDN);
        mpfr_sub(mpc_imagref(fixture.input), mpc_imagref(fixture.input), offset, MPFR_RNDN);
        mpfr_clear(offset);
    }
    number_t real = test_num_from_mpfr(mpc_realref(fixture.input));
    number_t imaginary = test_num_from_mpfr(mpc_imagref(fixture.input));
    fixture.source = num_create_from_parts(real, imaginary);
    num_destroy(&real);
    num_destroy(&imaginary);
    require(num_is_valid(fixture.source) && num_get_prec_bits(fixture.source) == precision);
    fixture.established = bench_number_from_mpc(fixture.input, precision);
    mpfr_const_pi(fixture.normaliser, MPFR_RNDN);
    mpfr_mul_2ui(fixture.normaliser, fixture.normaliser, 1, MPFR_RNDN);
    mpfr_log(fixture.normaliser, fixture.normaliser, MPFR_RNDN);
    mpc_t first, second, actual;
    mpc_init2(first, precision);
    mpc_init2(second, precision);
    mpc_init2(actual, precision);
    reference_round(first, fixture.input, precision + 256, operation);
    reference_round(second, fixture.input, precision + 512, operation);
    require(!mpc_cmp(first, second));
    number_t answer = native_functions[operation](fixture.source);
    require(num_is_valid(answer) && native_to_mpc(answer, actual));
    if (mpc_cmp(actual, first)) {
        fprintf(stderr, "complex %s p=%zu input=%u candidate differs from wider references\n",
                names[operation], precision, selected);
        abort();
    }
    num_destroy(&answer);
    legacy_number_t established = established_evaluate(&fixture);
    require(legacy_num_is_finite(established));
    size_t returned = legacy_num_get_effective_prec_bits(established);
    fixture.round_established = returned != precision;
    legacy_num_destroy(&established);
    established = established_evaluate(&fixture);
    require(legacy_num_is_finite(established) && legacy_num_get_effective_prec_bits(established) == precision &&
            bench_number_to_mpc(established, actual));
    bool legacy_number_matches = !mpc_cmp(actual, first);
    legacy_num_destroy(&established);
    reference_evaluate(fixture.output, fixture.input, fixture.normaliser, operation);
    bool reference_matches = !mpc_cmp(fixture.output, first);
    mpc_clear(first);
    mpc_clear(second);
    mpc_clear(actual);
    printf("# input,complex,%s,%zu,%u,%a,%a\n", names[operation], precision, selected,
           coordinates[selected][0], coordinates[selected][1]);
    printf("# reference_kind,complex,%s,%zu,MPC-composition-precomputed-normaliser\n", names[operation], precision);
    printf("# legacy_number_backend,matched-coordinate-bits-and-precision\n");
    printf("# legacy_number_returned_precision,%zu\n", returned);
    printf("# legacy_number_rounding_matches_reference,%s\n", legacy_number_matches ? "yes" : "no");
    printf("# composition_rounding_matches_wider_reference,%s\n", reference_matches ? "yes" : "no");
    printf("# legacy_number_final_rounding,%s\n", fixture.round_established ? "included-precision-assignment" : "unnecessary");
    printf("# source_kind,%s\n", dense ? "full-width" : "short-dyadic");
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .01;
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, 15, minimum, &observations));
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            printf("sample,complex,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", names[operation], precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,complex,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", names[operation], precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.established);
    mpc_clear(fixture.input);
    mpc_clear(fixture.output);
    mpfr_clear(fixture.normaliser);
    mpfr_free_cache();
    return 0;
}
