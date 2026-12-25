/**
 * @file bench_clausen.c
 * @brief Complete owning real Clausen lifetimes against the established Number implementation.
 *
 * Identical dyadic input bits and final precision feed both engines. Independently widened reference
 * enclosures verify numerical accuracy before calibration. Incorrect established results remain
 * diagnostics without competitive ratios. Nine rotating CPU/wall samples retain all raw observations;
 * no timing baseline, threshold or source state is changed. Direct reference libraries have no Cl2 API.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_CLAUSEN_REFERENCE_ACCESS
#include "clausen_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t native;
    legacy_number_t previous;
    size_t precision;
    bool complex;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL owning Clausen: %s errno=%d\n", message, errno);
        abort();
    }
}

static number_t current(const fixture_t *fixture)
{
    return num_clausen2(fixture->native);
}

static legacy_number_t previous(const fixture_t *fixture)
{
    legacy_number_t result = legacy_num_clausen2(fixture->previous);
    if (legacy_num_get_effective_prec_bits(result) != fixture->precision) {
        legacy_number_t rounded = legacy_num_const_prec(result, fixture->precision);
        legacy_num_destroy(&result);
        result = rounded;
    }
    return result;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t index = 0; index < repetitions; ++index) {
        if (!engine) {
            number_t result = current(fixture);
            require(num_is_valid(result), "native complete owner");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else {
            legacy_number_t result = previous(fixture);
            require(legacy_num_is_finite(result), "Number complete owner");
            legacy_num_destroy(&result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    fixture.complex = getenv("NUMBER_CLAUSEN_COMPLEX") != NULL;
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const struct { double value; long shift; } arguments[] = {
        {.125, 0}, {1, 0}, {2, 0}, {3, 0}, {10, 0}, {3, -512}, {3, -20000}, {3, 80}, {3, 300}
    };
    static const double points[][2] = {{.125,.25},{1,.25},{2,.25},{3,.25},{1,1},{1,2},{1,10},{1,1000},
                                      {-.125,.25},{.125,-.25},{10,2},{.125,.000001}};
    size_t count = fixture.complex ? sizeof(points) / sizeof(*points) : sizeof(arguments) / sizeof(*arguments);
    if (selected >= count || num_set_default_prec_bits(fixture.precision))
        return 2;
    mpfr_t source, expected, confirmed, actual;
    mpfr_inits2(fixture.precision, source, expected, confirmed, actual, (mpfr_ptr)0);
    mpc_t input, expected_pair, confirmed_pair, actual_pair;
    mpc_init2(input, fixture.precision);
    mpc_init2(expected_pair, fixture.precision);
    mpc_init2(confirmed_pair, fixture.precision);
    mpc_init2(actual_pair, fixture.precision);
    mpfr_set_d(source, fixture.complex ? points[selected][0] : arguments[selected].value, MPFR_RNDN);
    if (!fixture.complex)
        mpfr_mul_2si(source, source, arguments[selected].shift, MPFR_RNDN);
    fixture.native = test_num_from_mpfr(source);
    mpfr_set(mpc_realref(input), source, MPFR_RNDN);
    mpfr_set_d(mpc_imagref(input), fixture.complex ? points[selected][1] : 0, MPFR_RNDN);
    number_t ordinate = test_num_from_mpfr(mpc_imagref(input));
    if (fixture.complex) {
        number_t pair = num_create_from_parts(fixture.native, ordinate);
        num_destroy(&fixture.native);
        fixture.native = pair;
    }
    fixture.previous = fixture.complex ? bench_number_from_mpc(input, fixture.precision) :
                                       bench_number_from_mpfr(source, fixture.precision);
    require(num_is_valid(fixture.native) && legacy_num_is_finite(fixture.previous), "identical source fixtures");
    number_t captured[2] = {num_real_part(fixture.native), num_imag_part(fixture.native)};
    require(test_num_real_to_mpfr(captured[0], mpc_realref(actual_pair)) &&
            test_num_real_to_mpfr(captured[1], mpc_imagref(actual_pair)) && !mpc_cmp(input, actual_pair) &&
            num_get_effective_prec_bits(fixture.native) == fixture.precision, "native source bits and precision");
    num_destroy(captured);
    num_destroy(captured + 1);
    require(bench_number_to_mpc(fixture.previous, actual_pair) && !mpc_cmp(input, actual_pair), "Number source bits");
    if (fixture.complex) {
        number_t real = num_real_part(fixture.native);
        require(test_clausen2_complex_reference(real, ordinate, 192,
                                                mpc_realref(expected_pair), mpc_imagref(expected_pair)) &&
                test_clausen2_complex_reference(real, ordinate, 256,
                                                mpc_realref(confirmed_pair), mpc_imagref(confirmed_pair)) &&
                !mpc_cmp(expected_pair, confirmed_pair), "two independent complex reference budgets");
        num_destroy(&real);
    } else {
        require(test_clausen2_reference(fixture.native, 192, expected) &&
                test_clausen2_reference(fixture.native, 256, confirmed) && mpfr_equal_p(expected, confirmed),
                "two independent real reference budgets");
        mpfr_set(mpc_realref(expected_pair), expected, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(expected_pair), 1);
    }
    number_t result = current(&fixture);
    number_t parts[2] = {num_real_part(result), num_imag_part(result)};
    require(num_is_valid(result) && test_num_real_to_mpfr(parts[0], mpc_realref(actual_pair)) &&
            test_num_real_to_mpfr(parts[1], mpc_imagref(actual_pair)) && !mpc_cmp(actual_pair, expected_pair) &&
            num_get_effective_prec_bits(result) == fixture.precision, "native accuracy and final precision");
    num_destroy(parts);
    num_destroy(parts + 1);
    num_destroy(&result);
    legacy_number_t established = previous(&fixture);
    bool correct = legacy_num_is_finite(established) && bench_number_to_mpc(established, actual_pair) &&
                   !mpc_cmp(actual_pair, expected_pair) && legacy_num_get_effective_prec_bits(established) == fixture.precision;
    legacy_num_destroy(&established);
    const char *kind = fixture.complex ? "complex" : "real";
    printf("# input,%s,clausen2,%zu,%u\n# established_correct,%u\n", kind, fixture.precision, selected, correct);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, correct ? 3 : 1,
                          duration ? strtod(duration, NULL) * .001 : .1, &observations), "owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < (correct ? 2u : 1u); ++engine)
            printf("sample,%s,clausen2,%zu,%u,%u,%zu,%.12g,%.12g\n", kind, fixture.precision, engine, sample,
                    observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]);
    double established_time = correct ? bench_measure_median(observations.cpu[1]) : 0;
    printf("median,%s,clausen2,%zu,%.12g,%.12g,%.6f\n", kind, fixture.precision, native, established_time,
            correct ? native / established_time : 0);
    num_destroy(&fixture.native);
    num_destroy(&ordinate);
    legacy_num_destroy(&fixture.previous);
    mpfr_clears(source, expected, confirmed, actual, (mpfr_ptr)0);
    mpc_clear(input);
    mpc_clear(expected_pair);
    mpc_clear(confirmed_pair);
    mpc_clear(actual_pair);
    mpfr_free_cache();
    return 0;
}
