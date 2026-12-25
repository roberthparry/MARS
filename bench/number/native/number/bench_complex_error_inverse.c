/**
 * @file bench_complex_error_inverse.c
 * @brief Owning principal complex inverse-error measurements with independent continuation references.
 *
 * The companion independent probe checks these exact Cartesian fixtures before timing. This
 * executable additionally compares captured input bits and final component precision. Final
 * rounding uses two independently restarted wider Newton references; Number correctness is
 * recorded separately. MPC has no inverse-error entry, so the two owning APIs are compared directly.
 * Every rotating CPU/wall sample is retained; numerical reference engines never supply candidate digits.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"

#define MARS_COMPLEX_ERROR_INVERSE_REFERENCE_ACCESS
#include "complex_error_inverse_reference.h"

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
    legacy_number_t value = fixture->complement ? legacy_num_erfcinv(fixture->reference) : legacy_num_erfinv(fixture->reference);
    if (fixture->round_reference)
        require(!legacy_num_set_prec_bits(&value, fixture->precision), "reference result precision");
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (!engine) {
            number_t value = fixture->complement ? num_erfcinv(fixture->source) : num_erfinv(fixture->source);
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
    static const double inputs[][2] = {{1, .5}, {2, 1}, {0, 2}, {10, 3}, {50, 5}, {.99, 1e-30},
                                      {.99, 0}, {2, 0}, {2, -0.0}, {-2, 0}};
    if (selected > 13 || legacy_num_set_default_prec_bits(fixture.precision) ||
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
    } else if (selected == 12) {
        mpfr_set_d(mpc_realref(input), .99, MPFR_RNDN);
        require(!mpfr_set_str(mpc_imagref(input), "1e-1000", 10, MPFR_RNDN), "parse small transverse component");
    } else if (selected == 13) {
        require(!mpfr_set_str(mpc_realref(input), "1e-1000", 10, MPFR_RNDN), "parse small transverse real component");
        mpfr_set_d(mpc_imagref(input), .5, MPFR_RNDN);
    } else {
        require(!mpfr_set_str(mpc_realref(input), selected == 10 ? "1e-30" : "1e-1000", 10, MPFR_RNDN),
                "parse tail probability");
        mpfr_set(mpc_imagref(input), mpc_realref(input), MPFR_RNDN);
        if (!fixture.complement)
            mpfr_ui_sub(mpc_realref(input), 1, mpc_realref(input), MPFR_RNDN);
    }
    if (fixture.complement && (selected < 10 || selected >= 12))
        mpfr_ui_sub(mpc_realref(input), 1, mpc_realref(input), MPFR_RNDN);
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
    bool available = legacy_num_is_finite(previous);
    fixture.round_reference = available && legacy_num_get_effective_prec_bits(previous) != fixture.precision;
    legacy_num_destroy(&previous);
    if (available) {
        previous = established(&fixture);
        available = legacy_num_is_finite(previous);
        if (available)
            require(legacy_num_get_effective_prec_bits(previous) == fixture.precision && bench_number_to_mpc(previous, actual),
                    "Number requested precision");
        legacy_num_destroy(&previous);
    }
    require(complex_inverse_reference(expected, input, fixture.complement, 512), "independent Newton continuation converged");
    require(complex_inverse_reference(verified, input, fixture.complement, 1024), "independent Newton continuation converged");
    require(mpc_cmp(expected, verified) == 0, "independent reference roundings agree");
    bool old_correct = available && mpc_cmp(actual, expected) == 0;
    number_t value = fixture.complement ? num_erfcinv(fixture.source) : num_erfinv(fixture.source);
    r = num_real_part(value);
    i = num_imag_part(value);
    require(num_is_valid(value) && test_num_to_mpfr(r, mpc_realref(actual)) &&
            test_num_to_mpfr(i, mpc_imagref(actual)) && mpc_cmp(expected, actual) == 0 &&
            num_get_effective_prec_bits(r) == fixture.precision &&
            num_get_effective_prec_bits(i) == fixture.precision, "native requested component rounding");
    num_destroy(&r);
    num_destroy(&i);
    num_destroy(&value);
    const char *name = fixture.complement ? "erfcinv" : "erfinv";
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    if (!available)
        printf("# unavailable,complex,%s,%zu,%u,Number returned non-finite for finite principal inverse\n",
               name, fixture.precision, selected);
    else {
        printf("# input,complex,%s,%zu,%u\n# established_correct,%u\n",
               name, fixture.precision, selected, old_correct);
        bench_measurements_t observations;
        require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .01, &observations),
                "owning measurements");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            for (unsigned engine = 0; engine < 2; ++engine)
                printf("sample,complex,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, fixture.precision, engine, sample,
                       observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
        double native = bench_measure_median(observations.cpu[0]), old = bench_measure_median(observations.cpu[1]);
        printf("median,complex,%s,%zu,%.12g,%.12g,%.6f\n", name, fixture.precision, native, old, native / old);
    }
    mpc_clear(input);
    mpc_clear(verified);
    mpc_clear(expected);
    mpc_clear(actual);
    num_destroy(&fixture.source);
    legacy_num_destroy(&fixture.reference);
    mpfr_free_cache();
    return 0;
}
