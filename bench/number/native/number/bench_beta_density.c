/**
 * @file bench_beta_density.c
 * @brief Public real beta-density owning observations against accuracy-matched Number calls.
 *
 * The public entry point validates original components, dispatches the native density kernel,
 * publishes its result and releases the complete owning handle inside timing. Both engines receive identical stored
 * dyadics at identical effective precision. Two independent references verify answers before clocks;
 * inaccurate Number outputs remain diagnostics. Every rotating CPU/wall sample is retained.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "beta_density_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source[3];
    legacy_number_t established[3];
    size_t precision;
    bool logarithmic;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL public beta density benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static number_t candidate(const fixture_t *fixture)
{
    return fixture->logarithmic ? num_logbeta_pdf(fixture->source[0], fixture->source[1], fixture->source[2]) :
                                  num_beta_pdf(fixture->source[0], fixture->source[1], fixture->source[2]);
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t result = fixture->logarithmic ?
        legacy_num_logbeta_pdf(fixture->established[0], fixture->established[1], fixture->established[2]) :
        legacy_num_beta_pdf(fixture->established[0], fixture->established[1], fixture->established[2]);
    if (legacy_num_is_finite(result) && legacy_num_get_effective_prec_bits(result) != fixture->precision) {
        legacy_number_t rounded = legacy_num_const_prec(result, fixture->precision);
        legacy_num_destroy(&result);
        result = rounded;
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number_t result = candidate(fixture);
            require(num_is_valid(result), "candidate owning call");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else {
            legacy_number_t result = established(fixture);
            require(legacy_num_is_finite(result), "Number owning call");
            legacy_num_destroy(&result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .logarithmic = strtoul(argv[3], NULL, 10) != 0};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const long inputs[][6] = {
        {1, 8, 1, 2, 1, 2}, {17, 43, 5, 4, 11, 4}, {3, 4, 65, 4, 41, 8},
        {1, 2, 1, 8, 3, 8}, {1, 2, 2, 1, 3, 1}, {1, 2, 1, 1, 1, 1},
        {1, 8, 1, 2, 3, 2}, {1, 8, 1, 2, 3, 2}, {3, 4, 5, 4, 11, 4}, {1, 2, 1, 1, 2, 1}
    };
    if (selected >= sizeof(inputs) / sizeof(*inputs) || fixture.precision < 53 || fixture.precision > 6656 ||
        (selected == 8 && fixture.precision < 81) || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t captured[3], input, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, captured[0], captured[1], captured[2], input, expected, confirmed, actual,
                (mpfr_ptr)0);
    for (unsigned index = 0; index < 3; ++index) {
        mpfr_set_si(captured[index], inputs[selected][2 * index], MPFR_RNDN);
        mpfr_div_ui(captured[index], captured[index], inputs[selected][2 * index + 1], MPFR_RNDN);
    }
    if (selected == 6 || selected == 7)
        mpfr_set_ui_2exp(captured[0], 3, selected == 6 ? -80 : -20000, MPFR_RNDN);
    if (selected == 8 || selected == 9) {
        mpfr_set_ui_2exp(input, 3, -80, MPFR_RNDN);
        if (selected == 8)
            mpfr_ui_sub(captured[0], 1, input, MPFR_RNDN);
        else
            mpfr_add(captured[0], captured[0], input, MPFR_RNDN);
    }
    for (unsigned index = 0; index < 3; ++index) {
        fixture.source[index] = test_num_from_mpfr(captured[index]);
        fixture.established[index] = bench_number_from_mpfr(captured[index], fixture.precision);
        require(num_is_valid(fixture.source[index]) && test_num_to_mpfr(fixture.source[index], input) &&
                mpfr_equal_p(input, captured[index]) &&
                bench_number_to_mpfr(fixture.established[index], input) && mpfr_equal_p(input, captured[index]) &&
                num_get_effective_prec_bits(fixture.source[index]) == fixture.precision &&
                legacy_num_get_effective_prec_bits(fixture.established[index]) == fixture.precision,
                "identical stored input bits and precision");
    }
    require(test_beta_density_reference(fixture.source, fixture.logarithmic, 160, expected) &&
            test_beta_density_reference(fixture.source, fixture.logarithmic, 256, confirmed) &&
            mpfr_equal_p(expected, confirmed), "two independently widened references");
    number_t value = candidate(&fixture);
    require(num_is_valid(value) && test_num_to_mpfr(value, actual) && mpfr_equal_p(actual, expected) &&
            num_get_effective_prec_bits(value) == fixture.precision, "candidate accuracy and result precision");
    num_destroy(&value);
    legacy_number_t old = established(&fixture);
    bool exported = legacy_num_is_finite(old) && bench_number_to_mpfr(old, actual);
    size_t old_precision = legacy_num_is_finite(old) ? legacy_num_get_effective_prec_bits(old) : 0;
    bool matched = exported && old_precision == fixture.precision && mpfr_equal_p(actual, expected);
    legacy_num_destroy(&old);
    const char *name = fixture.logarithmic ? "logbeta_pdf" : "beta_pdf";
    printf("# input,real,%s,%zu,%u\n# established_correct,%u\n# coordinator,public\n", name,
           fixture.precision, selected, matched);
    if (!matched) {
        printf("# established_exported,%u\n# established_precision,%zu\n", exported, old_precision);
        mpfr_printf("# expected,%Ra\n", expected);
        if (exported)
            mpfr_printf("# established,%Ra\n", actual);
    }
    const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, matched ? 3 : 1, minimum ? strtod(minimum, NULL) * .001 : .05,
                           &observations), "complete owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < (matched ? 2u : 1u); ++engine)
            printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]);
    double previous = matched ? bench_measure_median(observations.cpu[1]) : 0;
    printf("median,real,%s,%zu,%.12g,%.12g,%.6f\n", name, fixture.precision, native, previous,
           matched ? native / previous : 0);
    for (unsigned index = 0; index < 3; ++index) {
        num_destroy(fixture.source + index);
        legacy_num_destroy(fixture.established + index);
    }
    mpfr_clears(captured[0], captured[1], captured[2], input, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
