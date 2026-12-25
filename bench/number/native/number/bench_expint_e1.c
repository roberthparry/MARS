/**
 * @file bench_expint_e1.c
 * @brief Owning real E1 comparisons against Number and direct MPFR after independent accuracy checks.
 *
 * All engines receive identical stored source bits and final precision. Number rounding disagreements
 * remain separate records, including a spurious imaginary component or mismatched result precision.
 * Validation-only runs emit these classifications without clocks. Nine rotating CPU/wall observations
 * include complete result lifetimes;
 * numerical reference engines supply no candidate digits or coefficients.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#include "test_numeric_reference.h"

typedef struct {
    number_t input;
    legacy_number_t previous;
    size_t precision;
    mpfr_t source, opposite;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL E1 benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t value = legacy_num_E1(fixture->previous);
    if (legacy_num_get_effective_prec_bits(value) != fixture->precision) {
        if (fixture->precision == 53) {
            double rounded = legacy_num_to_double(value);
            legacy_num_destroy(&value);
            value = legacy_num_create_from_double(rounded);
        } else
            require(!legacy_num_set_prec_bits(&value, fixture->precision), "Number final precision");
    }
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t index = 0; index < repetitions; ++index) {
        if (engine == 0) {
            number_t result = num_E1(fixture->input);
            require(num_is_valid(result), "native owning result");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established(fixture);
            require(legacy_num_is_finite(result), "finite Number comparator");
            legacy_num_destroy(&result);
        } else {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            mpfr_eint(result, fixture->opposite, MPFR_RNDN);
            mpfr_neg(result, result, MPFR_RNDN);
            mpfr_clear(result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = strtoul(argv[2], NULL, 10);
    const double inputs[] = {.125, .5, 1, 2, 10, 100, 1000};
    if (selected >= sizeof(inputs) / sizeof(*inputs) + 4 ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_init2(fixture.source, fixture.precision);
    if (selected < sizeof(inputs) / sizeof(*inputs))
        mpfr_set_d(fixture.source, inputs[selected], MPFR_RNDN);
    else {
        uint64_t stream = UINT64_C(0x94d049bb133111eb) ^ selected;
        mpfr_set_zero(fixture.source, 1);
        for (size_t word = 0; word < (fixture.precision + 63) / 64; ++word) {
            stream ^= stream >> 12;
            stream ^= stream << 25;
            stream ^= stream >> 27;
            mpfr_mul_2ui(fixture.source, fixture.source, 64, MPFR_RNDN);
            mpfr_add_ui(fixture.source, fixture.source, stream * UINT64_C(0x2545f4914f6cdd1d), MPFR_RNDN);
        }
        const long exponents[] = {-2, 0, 4, 9};
        mpfr_mul_2si(fixture.source, fixture.source, exponents[selected - 7] - mpfr_get_exp(fixture.source), MPFR_RNDN);
    }
    mpfr_init2(fixture.opposite, fixture.precision);
    mpfr_neg(fixture.opposite, fixture.source, MPFR_RNDN);
    fixture.input = test_num_from_mpfr(fixture.source);
    fixture.previous = bench_number_from_mpfr(fixture.source, fixture.precision);
    mpfr_t expected, confirmed, actual, wide;
    mpfr_inits2(fixture.precision, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_init2(wide, fixture.precision + 512);
    require(num_is_valid(fixture.input) && test_num_to_mpfr(fixture.input, actual) &&
            mpfr_equal_p(actual, fixture.source) && bench_number_to_mpfr(fixture.previous, actual) &&
            mpfr_equal_p(actual, fixture.source), "identical original stored source bits");
    mpfr_eint(wide, fixture.opposite, MPFR_RNDN);
    mpfr_neg(wide, wide, MPFR_RNDN);
    mpfr_set(expected, wide, MPFR_RNDN);
    mpfr_set_prec(wide, fixture.precision + 1024);
    mpfr_eint(wide, fixture.opposite, MPFR_RNDN);
    mpfr_neg(wide, wide, MPFR_RNDN);
    mpfr_set(confirmed, wide, MPFR_RNDN);
    require(mpfr_equal_p(expected, confirmed), "two independently widened reference roundings");
    number_t result = num_E1(fixture.input);
    require(num_is_valid(result) && test_num_to_mpfr(result, actual) &&
            mpfr_equal_p(actual, expected) && num_get_prec_bits(result) == fixture.precision,
            "candidate accuracy before timing");
    num_destroy(&result);
    legacy_number_t previous = established(&fixture);
    mpc_t old;
    mpc_init2(old, fixture.precision);
    require(legacy_num_is_finite(previous) && bench_number_to_mpc(previous, old), "Number final capture");
    bool correct = legacy_num_get_effective_prec_bits(previous) == fixture.precision &&
                   mpfr_equal_p(mpc_realref(old), expected) && mpfr_zero_p(mpc_imagref(old));
    legacy_num_destroy(&previous);
    printf("# input,real,E1,%zu,%u\n# established_correct,%u\n", fixture.precision, selected, correct);
    if (getenv("NUMBER_BENCH_VALIDATE_ONLY"))
        goto finish;
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, 7, duration ? strtod(duration, NULL) * .001 : .01, &observations),
            "rotating owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 3; ++engine)
            printf("sample,real,E1,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]);
    double old_time = bench_measure_median(observations.cpu[1]);
    double direct = bench_measure_median(observations.cpu[2]);
    printf("median,real,E1,%zu,%.12g,%.12g,%.12g,%.6f,%.6f\n",
        fixture.precision, native, old_time, direct, native / old_time, native / direct);
finish:
    num_destroy(&fixture.input);
    legacy_num_destroy(&fixture.previous);
    mpfr_clears(fixture.source, fixture.opposite, expected, confirmed, actual, wide, (mpfr_ptr)0);
    mpc_clear(old);
    mpfr_free_cache();
    return 0;
}
