/**
 * @file bench_roots.c
 * @brief Owning principal real-root comparisons at identical captured input and output precision.
 *
 * The candidate and established numerical value create and destroy every result. Allocating MPFR
 * rootn and a reused destination are distinct reference engines. Exact integer orders and all input
 * captures are prepared before sequential calibration. Wider reference agreement, returned precision,
 * raw rotating CPU/wall observations and every timing flag remain available for independent review.
 * These reference libraries never supply digits to Number's implementation.
 */
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "test_numeric_reference.h"

typedef struct {
    size_t precision;
    unsigned long degree;
    bool final_binary64;
    number_t input, order;
    legacy_number_t established, established_order;
    mpfr_t source, output;
} fixture_t;

static volatile uintptr_t sink;

static legacy_number_t established_root(const fixture_t *fixture)
{
    legacy_number_t result = legacy_num_root(fixture->established, fixture->established_order);
    if (fixture->final_binary64) {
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
            number_t result = num_root(fixture->input, fixture->order);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established_root(fixture);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        } else if (engine == 2) {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            mpfr_rootn_ui(result, fixture->source, fixture->degree, MPFR_RNDN);
            mpfr_clear(result);
        } else
            mpfr_rootn_ui(fixture->output, fixture->source, fixture->degree, MPFR_RNDN);
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10);
    unsigned long degree = strtoul(argv[2], NULL, 10), selected = strtoul(argv[3], NULL, 10);
    if (degree < 2 || degree > 100 || selected > 1 || num_set_default_prec_bits(precision) ||
        legacy_num_set_default_prec_bits(precision))
        return 2;
    fixture_t fixture = {.precision = precision, .degree = degree};
    mpfr_inits2(precision, fixture.source, fixture.output, (mpfr_ptr)0);
    if (selected) {
        mpfr_set_ui(fixture.source, 17, MPFR_RNDN);
        mpfr_div_ui(fixture.source, fixture.source, 43, MPFR_RNDN);
    } else
        mpfr_set_d(fixture.source, 1.375, MPFR_RNDN);
    fixture.input = test_num_from_mpfr(fixture.source);
    fixture.order = num_create_from_long((long)degree);
    fixture.established = bench_number_from_mpfr(fixture.source, precision);
    fixture.established_order = legacy_num_create_from_long((long)degree);
    if (!num_is_valid(fixture.input) || !num_is_valid(fixture.order))
        abort();
    mpfr_rootn_ui(fixture.output, fixture.source, degree, MPFR_RNDN);
    number_t answer = num_root(fixture.input, fixture.order);
    mpfr_t actual, wide, confirm;
    mpfr_init2(actual, precision);
    mpfr_inits2(precision + 256, wide, confirm, (mpfr_ptr)0);
    mpfr_set(wide, fixture.source, MPFR_RNDN);
    mpfr_rootn_ui(wide, wide, degree, MPFR_RNDN);
    mpfr_set(confirm, wide, MPFR_RNDN);
    mpfr_prec_round(confirm, precision, MPFR_RNDN);
    if (!test_num_to_mpfr(answer, actual) || !mpfr_equal_p(actual, fixture.output) ||
        !mpfr_equal_p(confirm, fixture.output) || num_get_effective_prec_bits(answer) != precision)
        abort();
    num_destroy(&answer);
    legacy_number_t established = established_root(&fixture);
    size_t returned = legacy_num_get_effective_prec_bits(established);
    if (!legacy_num_is_finite(established) || (returned != precision && precision != 53))
        abort();
    fixture.final_binary64 = returned != precision;
    legacy_num_destroy(&established);
    established = established_root(&fixture);
    if (!bench_number_to_mpfr(established, actual) || legacy_num_get_effective_prec_bits(established) != precision)
        abort();
    bool matches = mpfr_equal_p(actual, fixture.output);
    legacy_num_destroy(&established);
    printf("# input,real,root,%zu,%lu,%lu\n", precision, degree, selected);
    printf("# reference_kind,real,root,%zu,MPFR-rootn\n", precision);
    printf("# root_order,%lu\n", degree);
    printf("# source_kind,%s\n", selected ? "full-width" : "short-dyadic");
    printf("# legacy_number_returned_precision,%zu\n", returned);
    printf("# legacy_number_rounding_matches_reference,%s\n", matches ? "yes" : "no");
    printf("# legacy_number_final_rounding,%s\n", fixture.final_binary64 ? "included-binary64-conversion" : "unnecessary");
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .02;
    bench_measurements_t observations;
    if (!bench_measure(run, &fixture, 15, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
            printf("sample,real,root,%zu,%u,%u,%zu,%.12g,%.12g\n", precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double cpu[BENCH_MEASURE_ENGINES];
    for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine)
        cpu[engine] = bench_measure_median(observations.cpu[engine]);
    printf("median,real,root,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n", precision,
           cpu[0], cpu[1], cpu[2], cpu[3], cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    mpfr_clears(actual, wide, confirm, (mpfr_ptr)0);
    mpfr_clears(fixture.source, fixture.output, (mpfr_ptr)0);
    num_destroy(&fixture.input);
    num_destroy(&fixture.order);
    legacy_num_destroy(&fixture.established);
    legacy_num_destroy(&fixture.established_order);
    mpfr_free_cache();
    return 0;
}
