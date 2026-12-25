/**
 * @file bench_complex_error.c
 * @brief Owning complex error-function measurements after independent alternating-series validation.
 *
 * The companion independent probe checks these exact Cartesian fixtures before timing. This
 * executable additionally compares captured input bits, final component precision and final
 * rounding against Number. MPC has no erf/erfc entry, so the two owning APIs are compared directly.
 * Every rotating CPU/wall sample is retained; numerical reference engines never supply candidate digits.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source;
    legacy_number_t reference;
    size_t precision;
    bool complement, round_reference;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex error benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t value = fixture->complement ? legacy_num_erfc(fixture->reference) : legacy_num_erf(fixture->reference);
    if (fixture->round_reference)
        require(!legacy_num_set_prec_bits(&value, fixture->precision), "reference result precision");
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (!engine) {
            number_t value = (fixture->complement ? num_erfc(fixture->source) : num_erf(fixture->source));
            require(num_is_valid(value), "native owning result");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = established(fixture);
            require(legacy_num_is_finite(value), "Number owning result");
            legacy_num_destroy(&value);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .complement = atoi(argv[2]) != 0};
    unsigned selected = strtoul(argv[3], NULL, 10);
    static const double inputs[][2] = {{.375, .25}, {2, 3}, {8, .125}, {.125, 8}};
    if (selected > 5 || legacy_num_set_default_prec_bits(fixture.precision) ||
        num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_t input, verified, expected, actual;
    mpc_init2(input, fixture.precision);
    mpc_init2(verified, fixture.precision);
    mpc_init2(expected, fixture.precision);
    mpc_init2(actual, fixture.precision);
    if (selected < sizeof(inputs) / sizeof(*inputs)) {
        mpfr_set_d(mpc_realref(input), inputs[selected][0], MPFR_RNDN);
        mpfr_set_d(mpc_imagref(input), inputs[selected][1], MPFR_RNDN);
    } else {
        mpfr_set_ui(mpc_realref(input), 17, MPFR_RNDN);
        mpfr_div_ui(mpc_realref(input), mpc_realref(input), selected == 4 ? 43 : 5, MPFR_RNDN);
        mpfr_set_si(mpc_imagref(input), selected == 4 ? -5 : 19, MPFR_RNDN);
        mpfr_div_ui(mpc_imagref(input), mpc_imagref(input), selected == 4 ? 19 : 7, MPFR_RNDN);
    }
    number_t r = test_num_from_mpfr(mpc_realref(input)), i = test_num_from_mpfr(mpc_imagref(input));
    fixture.source = num_create_from_parts(r, i);
    fixture.reference = bench_number_from_mpc(input, fixture.precision);
    require(num_is_valid(fixture.source) && test_num_to_mpfr(r, mpc_realref(verified)) &&
            test_num_to_mpfr(i, mpc_imagref(verified)) && mpc_cmp(input, verified) == 0 &&
            bench_number_to_mpc(fixture.reference, verified) && mpc_cmp(input, verified) == 0,
            "identical stored input bits");
    num_destroy(&r);
    num_destroy(&i);
    legacy_number_t previous = established(&fixture);
    fixture.round_reference = legacy_num_get_effective_prec_bits(previous) != fixture.precision;
    legacy_num_destroy(&previous);
    previous = established(&fixture);
    require(legacy_num_get_effective_prec_bits(previous) == fixture.precision && bench_number_to_mpc(previous, expected),
            "Number requested precision");
    legacy_num_destroy(&previous);
    number_t value = (fixture.complement ? num_erfc(fixture.source) : num_erf(fixture.source));
    r = num_real_part(value);
    i = num_imag_part(value);
    require(num_is_valid(value) && test_num_to_mpfr(r, mpc_realref(actual)) &&
            test_num_to_mpfr(i, mpc_imagref(actual)) && mpc_cmp(expected, actual) == 0 &&
            num_get_effective_prec_bits(r) == fixture.precision &&
            num_get_effective_prec_bits(i) == fixture.precision, "native requested component rounding");
    num_destroy(&r);
    num_destroy(&i);
    num_destroy(&value);
    const char *name = fixture.complement ? "erfc" : "erf";
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    printf("# input,complex,%s,%zu,%u\n", name, fixture.precision, selected);
    bench_measurements_t observations;
    require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .01, &observations),
            "owning measurements");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,complex,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]), old = bench_measure_median(observations.cpu[1]);
    printf("median,complex,%s,%zu,%.12g,%.12g,%.6f\n", name, fixture.precision, native, old, native / old);
    mpc_clear(input);
    mpc_clear(verified);
    mpc_clear(expected);
    mpc_clear(actual);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.reference);
    mpfr_free_cache();
    return 0;
}
