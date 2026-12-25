/**
 * @file bench_probability.c
 * @brief Owning Gaussian-family timings against captured Number and allocating MPFR compositions.
 *
 * Two wider closed forms verify each real output before timing. The direct reference precomputes
 * its normalisation logarithm, giving it the benefit of the candidate's warmed constant cache.
 * Complete result lifetimes and nine rotating CPU/wall samples are retained; reused output is a
 * separate diagnostic. These real comparisons do not establish complex or cold-call performance.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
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
    size_t precision;
    unsigned operation;
    bool convert_reference;
    legacy_number_t established;
    mpfr_t reference_input, output, normaliser;
} fixture_t;

static volatile uintptr_t sink;

static number_t (*const native_functions[4])(number_t) = {
    num_normal_pdf, num_normal_logpdf, num_normal_pdfinv, num_normal_logpdfinv
};
static legacy_number_t (*const established_functions[4])(legacy_number_t) = {
    legacy_num_normal_pdf, legacy_num_normal_logpdf, legacy_num_normal_pdfinv, legacy_num_normal_logpdfinv
};

static void reference_evaluate(mpfr_ptr output, mpfr_srcptr input, mpfr_srcptr normaliser, unsigned operation)
{
    mpfr_set(output, input, MPFR_RNDN);
    if (operation < 2) {
        mpfr_sqr(output, output, MPFR_RNDN);
        mpfr_neg(output, output, MPFR_RNDN);
        mpfr_sub(output, output, normaliser, MPFR_RNDN);
        mpfr_div_2ui(output, output, 1, MPFR_RNDN);
        if (!operation)
            mpfr_exp(output, output, MPFR_RNDN);
    } else {
        if (operation == 2)
            mpfr_log(output, output, MPFR_RNDN);
        mpfr_mul_2ui(output, output, 1, MPFR_RNDN);
        mpfr_neg(output, output, MPFR_RNDN);
        mpfr_sub(output, output, normaliser, MPFR_RNDN);
        mpfr_sqrt(output, output, MPFR_RNDN);
    }
}

static void reference_round(mpfr_ptr output, mpfr_srcptr input, size_t working, unsigned operation)
{
    mpfr_t captured, normaliser, value;
    mpfr_inits2(working, captured, normaliser, value, (mpfr_ptr)0);
    mpfr_set(captured, input, MPFR_RNDN);
    mpfr_const_pi(normaliser, MPFR_RNDN);
    mpfr_mul_2ui(normaliser, normaliser, 1, MPFR_RNDN);
    mpfr_log(normaliser, normaliser, MPFR_RNDN);
    reference_evaluate(value, captured, normaliser, operation);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(captured, normaliser, value, (mpfr_ptr)0);
}

static legacy_number_t established_evaluate(fixture_t *fixture)
{
    legacy_number_t result = established_functions[fixture->operation](fixture->established);
    if (fixture->convert_reference) {
        double rounded = legacy_num_to_double(result);
        legacy_num_destroy(&result);
        result = legacy_num_create_from_double(rounded);
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine == 0) {
            number_t result = native_functions[fixture->operation](fixture->source);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established_evaluate(fixture);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            reference_evaluate(result, fixture->reference_input, fixture->normaliser, fixture->operation);
            mpfr_clear(result);
        } else
            reference_evaluate(fixture->output, fixture->reference_input, fixture->normaliser, fixture->operation);
    }
}

int main(int argc, char **argv)
{
    if (argc < 2 || argc > 4)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10), selected = argc >= 3 ? strtoul(argv[2], NULL, 10) : 0;
    const double inputs[] = {.125, .25, 1.25, 4.0};
    unsigned operation = argc == 4 ? strtoul(argv[3], NULL, 10) : 1;
    static const char *const names[4] = {
        "normal_pdf", "normal_logpdf", "normal_pdfinv", "normal_logpdfinv"
    };
    if (operation >= 4 || selected >= sizeof(inputs) / sizeof(*inputs) ||
        (operation == 2 && selected > 1) || (operation == 3 && selected < 2) ||
        num_set_default_prec_bits(precision) || legacy_num_set_default_prec_bits(precision))
        return 2;
    const char *name = names[operation];
    fixture_t fixture = {.precision = precision, .operation = operation};
    mpfr_inits2(precision, fixture.reference_input, fixture.output, fixture.normaliser, (mpfr_ptr)0);
    mpfr_const_pi(fixture.normaliser, MPFR_RNDN);
    mpfr_mul_2ui(fixture.normaliser, fixture.normaliser, 1, MPFR_RNDN);
    mpfr_log(fixture.normaliser, fixture.normaliser, MPFR_RNDN);
    mpfr_set_d(fixture.reference_input, operation == 3 ? -inputs[selected] : inputs[selected], MPFR_RNDN);
    bool dense = getenv("NUMBER_BENCH_DENSE") != NULL;
    if (dense) {
        mpfr_t offset;
        mpfr_init2(offset, precision);
        mpfr_set_ui(offset, 17, MPFR_RNDN);
        mpfr_div_ui(offset, offset, 43 * 16, MPFR_RNDN);
        mpfr_add(fixture.reference_input, fixture.reference_input, offset, MPFR_RNDN);
        mpfr_clear(offset);
    }
    fixture.source = test_num_from_mpfr(fixture.reference_input);
    fixture.established = bench_number_from_mpfr(fixture.reference_input, precision);
    if (!num_is_valid(fixture.source) || num_get_prec_bits(fixture.source) != precision) {
        fprintf(stderr, "native source precision mismatch\n");
        abort();
    }
    number_t answer = native_functions[operation](fixture.source);
    mpq_t exact;
    mpq_init(exact);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    if (!num_is_valid(answer) || !test_num_to_q(answer, exact)) {
        fprintf(stderr, "native result conversion failed: errno=%d\n", errno);
        abort();
    }
    mpfr_set_q(actual, exact, MPFR_RNDN);
    mpfr_t confirm;
    mpfr_init2(confirm, precision);
    reference_round(fixture.output, fixture.reference_input, precision + 256, operation);
    reference_round(confirm, fixture.reference_input, precision + 512, operation);
    if (!mpfr_equal_p(confirm, fixture.output)) {
        fprintf(stderr, "wider references disagree\n");
        abort();
    }
    mpfr_clear(confirm);
    if (!mpfr_equal_p(actual, fixture.output)) {
        mpfr_fprintf(stderr, "%s p=%zu input=%Ra actual=%Ra expected=%Ra\n", name, precision,
                     fixture.reference_input, actual, fixture.output);
        abort();
    }
    num_destroy(&answer);
    mpq_clear(exact);
    mpfr_clear(actual);
    legacy_number_t established_result = established_evaluate(&fixture);
    size_t returned = legacy_num_get_effective_prec_bits(established_result);
    if (!legacy_num_is_finite(established_result) || (returned != precision && precision != 53)) {
        fprintf(stderr, "%s Number precision=%zu requested=%zu finite=%u\n", name, returned, precision,
                legacy_num_is_finite(established_result));
        abort();
    }
    fixture.convert_reference = returned != precision;
    legacy_num_destroy(&established_result);
    established_result = established_evaluate(&fixture);
    if (!legacy_num_is_finite(established_result) || legacy_num_get_effective_prec_bits(established_result) != precision ||
        !num_is_valid(fixture.source)) {
        fprintf(stderr, "Number final precision mismatch\n");
        abort();
    }
    mpfr_t diagnostic_value;
    mpfr_init2(diagnostic_value, precision);
    if (!bench_number_to_mpfr(established_result, diagnostic_value)) {
        fprintf(stderr, "Number result conversion failed\n");
        abort();
    }
    bool legacy_number_matches = mpfr_equal_p(diagnostic_value, fixture.output);
    reference_evaluate(diagnostic_value, fixture.reference_input, fixture.normaliser, operation);
    bool reference_matches = mpfr_equal_p(diagnostic_value, fixture.output);
    mpfr_clear(diagnostic_value);
    legacy_num_destroy(&established_result);
    printf("# input,real,%s,%zu,%zu,%a\n", name, precision, selected,
           operation == 3 ? -inputs[selected] : inputs[selected]);
    printf("# reference_kind,real,%s,%zu,%s\n", name, precision,
           "MPFR-composition-precomputed-normaliser");
    printf("# legacy_number_backend,%s\n", "matched-source-precision");
    printf("# legacy_number_returned_precision,%zu\n", returned);
    printf("# legacy_number_rounding_matches_reference,%s\n", legacy_number_matches ? "yes" : "no");
    printf("# composition_rounding_matches_wider_reference,%s\n", reference_matches ? "yes" : "no");
    printf("# legacy_number_final_rounding,%s\n", fixture.convert_reference ? "included-binary64-conversion" : "unnecessary");
    printf("# source_kind,%s\n", dense ? "full-width" : "short-dyadic");
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .01;
    bench_measurements_t observations;
    unsigned engines = 15;
    if (!bench_measure(run, &fixture, engines, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            if (engines & (1u << engine))
                printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, precision, engine, sample,
                       observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = engines & (1u << engine) ? bench_measure_median(observations.cpu[engine]) : NAN;
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", name, precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.established);
    mpfr_clears(fixture.reference_input, fixture.output, fixture.normaliser, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
