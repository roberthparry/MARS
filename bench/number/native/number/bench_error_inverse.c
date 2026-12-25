/**
 * @file bench_error_inverse.c
 * @brief Owning inverse-error comparisons after independent bracketed-reference verification.
 *
 * Captured input bits and requested precision match across the native candidate and Number. Two
 * wider MPFR bracketed references verify native rounding before any timings. Number's correctness
 * is reported separately; no reference operation supplies candidate digits. Every rotating CPU/wall
 * sample remains available, including complete result construction and destruction.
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
#define MARS_ERROR_INVERSE_REFERENCE_ACCESS
#include "error_inverse_reference.h"

typedef struct {
    number_t input;
    legacy_number_t established;
    size_t precision;
    bool complement, round_established;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL inverse-error benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t value = fixture->complement ? legacy_num_erfcinv(fixture->established) : legacy_num_erfinv(fixture->established);
    if (fixture->round_established)
        require(!legacy_num_set_prec_bits(&value, fixture->precision), "established result precision");
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t n = 0; n < repetitions; ++n) {
        if (!engine) {
            number_t value = fixture->complement ? num_erfcinv(fixture->input) : num_erfinv(fixture->input);
            require(num_is_valid(value), "native owning result");
            sink ^= value.storage[0];
            num_destroy(&value);
        } else {
            legacy_number_t value = established(fixture);
            require(legacy_num_is_finite(value), "established finite owning result");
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
    if (selected > 6 || num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    static const char *const inputs[] = {".125", ".5", ".9", "1e-30"};
    const char *input = selected < 4 ? inputs[selected] : fixture.complement ?
        (fixture.precision <= 106 ? "1e-100" : "1e-1000") : ".9999999999999999";
    mpfr_t source, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, source, expected, confirmed, actual, (mpfr_ptr)0);
    require(!mpfr_set_str(source, input, 10, MPFR_RNDN), "parse identical source");
    if (selected >= 5) {
        mpfr_set_ui(source, selected == 5 ? 17 : 13, MPFR_RNDN);
        mpfr_div_ui(source, source, selected == 5 ? 43 : 19, MPFR_RNDN);
    }
    fixture.input = test_num_from_mpfr(source);
    fixture.established = bench_number_from_mpfr(source, fixture.precision);
    mpc_t old;
    mpc_init2(old, fixture.precision);
    require(test_num_to_mpfr(fixture.input, actual) && mpfr_equal_p(actual, source) &&
            bench_number_to_mpc(fixture.established, old) && mpfr_equal_p(mpc_realref(old), source) &&
            mpfr_zero_p(mpc_imagref(old)), "independent captured input bits");
    require(error_inverse_reference(expected, source, fixture.complement, 512) &&
            error_inverse_reference(confirmed, source, fixture.complement, 1024) && mpfr_equal_p(expected, confirmed),
            "two independent wider references");
    number_t native = fixture.complement ? num_erfcinv(fixture.input) : num_erfinv(fixture.input);
    require(num_is_valid(native) && test_num_to_mpfr(native, actual) && mpfr_equal_p(actual, expected) &&
            num_get_prec_bits(native) == fixture.precision, "native requested final rounding");
    num_destroy(&native);
    legacy_number_t previous = established(&fixture);
    fixture.round_established = legacy_num_get_effective_prec_bits(previous) != fixture.precision;
    legacy_num_destroy(&previous);
    previous = established(&fixture);
    if (getenv("NUMBER_BENCH_TRACE"))
        fprintf(stderr, "Number inverse p=%zu complement=%u input=%u finite=%u effective=%zu\n",
                fixture.precision, fixture.complement, selected, legacy_num_is_finite(previous),
                legacy_num_get_effective_prec_bits(previous));
    if (!legacy_num_is_finite(previous)) {
        printf("# unavailable,real,%s,%zu,%u,Number returned non-finite for finite inverse\n",
               fixture.complement ? "erfcinv" : "erfinv", fixture.precision, selected);
        legacy_num_destroy(&previous);
        goto cleanup;
    }
    require(legacy_num_get_effective_prec_bits(previous) == fixture.precision && bench_number_to_mpc(previous, old),
            "established requested precision");
    bool old_correct = mpfr_zero_p(mpc_imagref(old)) && mpfr_equal_p(mpc_realref(old), expected);
    legacy_num_destroy(&previous);
    const char *name = fixture.complement ? "erfcinv" : "erfinv";
    printf("# input,real,%s,%zu,%u\n# established_correct,%d\n", name, fixture.precision, selected, old_correct);
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(measure, &fixture, 3, duration ? strtod(duration, NULL) * .001 : .01, &observations),
            "owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native_time = bench_measure_median(observations.cpu[0]);
    double established_time = bench_measure_median(observations.cpu[1]);
    printf("median,real,%s,%zu,%.12g,%.12g,%.6f\n", name, fixture.precision,
           native_time, established_time, native_time / established_time);
cleanup:
    num_destroy(&fixture.input);
    legacy_num_destroy(&fixture.established);
    mpc_clear(old);
    mpfr_clears(source, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return 0;
}
