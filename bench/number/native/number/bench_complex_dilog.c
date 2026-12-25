/**
 * @file bench_complex_dilog.c
 * @brief Complete principal dilogarithm lifetimes against the established Number family.
 *
 * Two independently widened analytic-path or reciprocal-power references verify Cartesian rounding before timing.
 * Both engines receive identical stored coordinate bits and output precision. Nine rotating CPU
 * and wall samples retain result creation and release; MPC has no direct dilogarithm counterpart.
 * Incorrect established results retain native-only diagnostic samples without a comparative ratio.
 */
#include <complex.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    numc_t *current;
    number_t public_source;
    legacy_number_t previous;
    size_t precision;
    bool round_previous;
    bool use_public;
    bool scalar;
} fixture_t;

typedef struct {
    double real, imaginary;
    long real_exponent, imaginary_exponent;
    bool scalar;
} argument_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex dilog benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t value = legacy_num_dilog(fixture->previous);
    if (fixture->round_previous) {
        legacy_number_t rounded = legacy_num_const_prec(value, fixture->precision);
        legacy_num_destroy(&value);
        value = rounded;
        require(legacy_num_is_finite(value) && legacy_num_get_effective_prec_bits(value) == fixture->precision,
                "Number component precision and exponent range");
    }
    return value;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t index = 0; index < repetitions; ++index) {
        if (!engine) {
            number_t value = fixture->use_public ? num_dilog(fixture->public_source) :
                num_complex_publish(numc_dilog(fixture->current, fixture->precision));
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
    if (argc != 3)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10),
                          .use_public = getenv("NUMBER_DILOG_PUBLIC") != NULL};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const argument_t arguments[] = {
        [0]  = {.125, .125, 0, 0, false},
        [1]  = {0, .5, 0, 0, false},
        [2]  = {.5, .5, 0, 0, false},
        [3]  = {1, 1, 0, 0, false},
        [4]  = {1, .125, 0, 0, false},
        [5]  = {2, .125, 0, 0, false},
        [6]  = {-.5, .75, 0, 0, false},
        [7]  = {-1, 1, 0, 0, false},
        [8]  = {10, 1, 0, 0, false},
        [9]  = {-16, 16, 0, 0, false},
        [10] = {.5, .875, 0, 0, false},
        [11] = {.75, .25, 0, 0, false},
        [12] = {2, -0.0, 0, 0, true},
        [13] = {1.5, -0.0, 0, 0, true},
        [14] = {10, -0.0, 0, 0, true},
        [15] = {0x1.00000001p0, -0.0, 0, 0, true},
        [16] = {1.001, -0.0, 0, 0, true},
        [17] = {16.25, .5, 0, 0, false},
        [18] = {-1000, 500, 0, 0, false},
        [19] = {1000, 1, 0, 0, false},
        [20] = {1, .5, 256, 256, false},
        [21] = {1, .5, 4096, 4096, false},
        [22] = {1, .5, 1000000, 1000000, false},
        [23] = {-1, .5, 256, 256, false},
        [24] = {-1, .5, 4096, 4096, false},
        [25] = {-1, .5, 1000000, 1000000, false},
        [26] = {-1, .5, 20000, 0, false},
        [27] = {-1, .5, 1000000, 0, false},
        [28] = {-1, .5, 512, 0, false},
        [29] = {1, .5, 20000, 0, false},
        [30] = {-1, -.5, 20000, 0, false},
        [31] = {-1, .5, 20000, -20000, false},
        [32] = {-1, .5, 1000000, -1000000, false},
        [33] = {-1, .5, 4096, 0, false},
        [34] = {-1, 1, 512, -20000, false},
        [35] = {-1, 1, 0, -20000, false},
        [36] = {-1.5, 1, 0, -20000, false},
        [37] = {-1, 1, -512, -20000, false},
        [38] = {-1, 1, -20000, -40000, false},
        [39] = {-128, 1, 0, -20000, false},
        [40] = {-1.5, 1, 0, -3500, false},
        [41] = {0, 1, 0, -20000, false},
        [42] = {0, -1, 0, -20000, false},
        [43] = {0, 3, 0, -20000, false},
        [44] = {-1, 1, -1000000, -1020000, false},
        [45] = {0, 1, 0, -1000000, false},
        [46] = {1, 1, -1000000, -1020000, false},
    };
    if (selected >= sizeof(arguments) / sizeof(*arguments) ||
        (arguments[selected].scalar && !fixture.use_public) ||
        num_set_default_prec_bits(fixture.precision) || legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_t input, actual, expected, confirmed;
    mpc_init2(input, fixture.precision);
    mpc_init2(actual, fixture.precision);
    mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision);
    mpc_set_d_d(input, arguments[selected].real, arguments[selected].imaginary, MPC_RNDNN);
    mpfr_mul_2si(mpc_realref(input), mpc_realref(input), arguments[selected].real_exponent, MPFR_RNDN);
    mpfr_mul_2si(mpc_imagref(input), mpc_imagref(input), arguments[selected].imaginary_exponent, MPFR_RNDN);
    fixture.scalar = arguments[selected].scalar;
    number_t real = test_num_from_mpfr(mpc_realref(input)), imaginary = test_num_from_mpfr(mpc_imagref(input));
    numr_t r = num_real_borrow(real), i = num_real_borrow(imaginary);
    fixture.current = numc_create(&r, &i);
    if (fixture.use_public)
        fixture.public_source = fixture.scalar ? num_clone(real) : num_complex_publish(numc_clone(fixture.current));
    bool guarded = getenv("NUMBER_DILOG_NUMBER_GUARD") != NULL;
    if (guarded) {
        mpc_t widened;
        mpc_init2(widened, fixture.precision + 64);
        mpc_set(widened, input, MPC_RNDNN);
        fixture.previous = fixture.scalar ? bench_number_from_mpfr(mpc_realref(widened), fixture.precision + 64) :
            bench_number_from_mpc(widened, fixture.precision + 64);
        mpc_clear(widened);
        require(!legacy_num_set_default_prec_bits(fixture.precision), "restore Number target default");
    } else
        fixture.previous = fixture.scalar ? bench_number_from_mpfr(mpc_realref(input), fixture.precision) :
            bench_number_from_mpc(input, fixture.precision);
    require(fixture.current && bench_number_to_mpc(fixture.previous, actual) && !mpc_cmp(input, actual),
            "identical stored coordinates");
    require(test_dilog_complex_reference(real, imaginary, fixture.precision + 192,
                                         mpc_realref(expected), mpc_imagref(expected)) &&
            test_dilog_complex_reference(real, imaginary, fixture.precision + 288,
                                         mpc_realref(confirmed), mpc_imagref(confirmed)) && !mpc_cmp(expected, confirmed),
            "two independent widened Taylor enclosures");
    number_t current = fixture.use_public ? num_dilog(fixture.public_source) :
        num_complex_publish(numc_dilog(fixture.current, fixture.precision));
    number_t parts[2] = {num_real_part(current), num_imag_part(current)};
    require(num_is_valid(current) && test_num_real_to_mpfr(parts[0], mpc_realref(actual)) &&
            test_num_real_to_mpfr(parts[1], mpc_imagref(actual)) && !mpc_cmp(expected, actual), "native rounding");
    num_destroy(parts);
    num_destroy(parts + 1);
    num_destroy(&current);
    legacy_number_t initial = legacy_num_dilog(fixture.previous);
    fixture.round_previous = legacy_num_get_effective_prec_bits(initial) != fixture.precision;
    legacy_num_destroy(&initial);
    legacy_number_t old = established(&fixture);
    require(legacy_num_get_effective_prec_bits(old) == fixture.precision, "Number final coordinate budget");
    require(bench_number_to_mpc(old, actual), "Number result capture");
    bool correct = !mpc_cmp(expected, actual);
    legacy_num_destroy(&old);
    printf("# input,complex,dilog,%zu,%u\n# established_correct,%u\n# legacy_number_work_bits,%zu\n",
            fixture.precision, selected, correct, fixture.precision + (guarded ? 64 : 0));
    printf("# public_api,%u\n# scalar_cut,%u\n", fixture.use_public, fixture.scalar);
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, correct ? 3 : 1,
                            duration ? strtod(duration, NULL) * .001 : .02, &observations),
            "rotating owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < (correct ? 2u : 1u); ++engine)
            printf("sample,complex,dilog,%zu,%u,%u,%zu,%.12g,%.12g\n", fixture.precision, engine, sample,
                    observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double native = bench_measure_median(observations.cpu[0]);
    if (correct) {
        double previous = bench_measure_median(observations.cpu[1]);
        printf("median,complex,dilog,%zu,%.12g,%.12g,%.6f\n", fixture.precision, native, previous, native / previous);
    } else
        printf("diagnostic_native_median,complex,dilog,%zu,%.12g\n", fixture.precision, native);
    numc_free(fixture.current);
    num_destroy(&fixture.public_source);
    legacy_num_destroy(&fixture.previous);
    num_destroy(&real);
    num_destroy(&imaginary);
    mpc_clear(input);
    mpc_clear(actual);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpfr_free_cache();
    return 0;
}
