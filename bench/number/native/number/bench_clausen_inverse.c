/**
 * @file bench_clausen_inverse.c
 * @brief Owning public real and Cartesian inverse Clausen timings against accuracy-matched Number.
 *
 * Identical stored dyadics and output precision feed both paths. Two independent rounding-cell
 * or inverse-disk references verify answers before calibration. Incorrect Number answers remain diagnostics.
 * Candidate timings include public dispatch, publication and complete result destruction.
 * Nine rotating CPU/wall samples and every outlier observation are retained without baseline changes.
 * NUMBER_BENCH_COLD_ENGINE selects one first-call engine in a fresh process. Independent references
 * run afterwards; result export lies between separately measured creation and destruction intervals.
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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
    number_t input;
    legacy_number_t previous;
    size_t precision;
    bool complex;
} fixture_t;

static volatile uintptr_t sink;

typedef struct {
    double cpu_create;
    double wall_create;
    double cpu_destroy;
    double wall_destroy;
    size_t precision;
    bool exported;
} cold_observation_t;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL public inverse Clausen benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static number_t candidate(const fixture_t *fixture)
{
    return num_clausen2inv(fixture->input);
}

static bool export_current(number_t value, bool complex, mpc_ptr output)
{
    if (!complex) {
        mpfr_set_zero(mpc_imagref(output), 1);
        return test_num_real_to_mpfr(value, mpc_realref(output));
    }
    number_t parts[2] = {num_real_part(value), num_imag_part(value)};
    bool ok = test_num_real_to_mpfr(parts[0], mpc_realref(output)) &&
              test_num_real_to_mpfr(parts[1], mpc_imagref(output));
    num_destroy(parts);
    num_destroy(parts + 1);
    return ok;
}

static legacy_number_t previous(const fixture_t *fixture)
{
    legacy_number_t result = legacy_num_clausen2inv(fixture->previous);
    if (legacy_num_is_finite(result) && legacy_num_get_effective_prec_bits(result) != fixture->precision) {
        legacy_number_t rounded = legacy_num_const_prec(result, fixture->precision);
        legacy_num_destroy(&result);
        result = rounded;
    }
    return result;
}

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number_t result = candidate(fixture);
            require(num_is_valid(result), "candidate result owner");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else {
            legacy_number_t result = previous(fixture);
            require(legacy_num_is_finite(result), "Number result owner");
            legacy_num_destroy(&result);
        }
    }
}

static double seconds(clockid_t clock)
{
    struct timespec value;
    require(!clock_gettime(clock, &value), "first-call clock");
    return value.tv_sec + value.tv_nsec * 1e-9;
}

/* Export is deliberately outside both owning intervals, without priming either inverse implementation. */
static cold_observation_t cold_measure(const fixture_t *fixture, unsigned engine, mpc_ptr captured)
{
    cold_observation_t observation = {0};
    number_t native = {0};
    legacy_number_t established = {0};
    double cpu = seconds(CLOCK_PROCESS_CPUTIME_ID), wall = seconds(CLOCK_MONOTONIC);
    if (!engine)
        native = candidate(fixture);
    else
        established = previous(fixture);
    observation.cpu_create = seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu;
    observation.wall_create = seconds(CLOCK_MONOTONIC) - wall;
    if (!engine) {
        observation.exported = num_is_valid(native) && export_current(native, fixture->complex, captured);
        observation.precision = num_get_effective_prec_bits(native);
    } else {
        observation.exported = legacy_num_is_finite(established) && bench_number_to_mpc(established, captured);
        observation.precision = legacy_num_get_effective_prec_bits(established);
    }
    cpu = seconds(CLOCK_PROCESS_CPUTIME_ID);
    wall = seconds(CLOCK_MONOTONIC);
    if (!engine)
        num_destroy(&native);
    else
        legacy_num_destroy(&established);
    observation.cpu_destroy = seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu;
    observation.wall_destroy = seconds(CLOCK_MONOTONIC) - wall;
    return observation;
}

int main(int argc, char **argv)
{
    if (argc != 3 && (argc != 4 || strcmp(argv[3], "complex")))
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .complex = argc == 4};
    unsigned selected = strtoul(argv[2], NULL, 10);
    const char *cold = getenv("NUMBER_BENCH_COLD_ENGINE");
    if (cold && strcmp(cold, "0") && strcmp(cold, "1"))
        return 2;
    unsigned cold_engine = cold && cold[0] == '1';
    static const double inputs[] = {.000001, .125, .5, .9, 1, 1.0149};
    static const double points[][2] = {{.000001,.000001}, {.125,.125}, {.5,.25}, {.9,.125},
                                      {1,.125}, {1.01,.125}, {1.5,.25}, {2,.25}, {3,.25},
                                      {.5,-.25}, {.000001,-.0000005}, {1.0149,.000001}};
    if (selected > (fixture.complex ? 15 : 8) || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision))
        return 2;
    /* Stationary fixtures compute a reference source using named pi before measurement. */
    if (cold && selected == (fixture.complex ? 15u : 8u))
        return 2;
    mpc_t source, expected, confirmed, actual;
    mpc_init2(source, fixture.precision);
    mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    if (fixture.complex && selected < 12)
        mpc_set_d_d(source, points[selected][0], points[selected][1], MPC_RNDNN);
    else if (fixture.complex && selected < 15) {
        mpfr_set_d(mpc_realref(source), .5, MPFR_RNDN);
        static const long transverse[] = {-512, -20000, -80};
        mpfr_set_ui_2exp(mpc_imagref(source), 3, transverse[selected - 12], MPFR_RNDN);
    } else if (fixture.complex) {
        require(test_clausen2_reference(NUM_PI_3, 256, mpc_realref(source)), "stationary complex source");
        mpfr_nextbelow(mpc_realref(source));
        mpfr_set_ui_2exp(mpc_imagref(source), 3, -20000, MPFR_RNDN);
    }
    else if (selected < 6)
        mpc_set_d(source, inputs[selected], MPC_RNDNN);
    else if (selected < 8) {
        mpfr_set_ui_2exp(mpc_realref(source), 3, selected == 6 ? -512 : -20000, MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(source), 1);
    } else {
        require(test_clausen2_reference(NUM_PI_3, 256, mpc_realref(source)), "independent maximum snapshot");
        mpfr_nextbelow(mpc_realref(source));
        mpfr_set_zero(mpc_imagref(source), 1);
    }
    number_t parts[2] = {test_num_from_mpfr(mpc_realref(source)), test_num_from_mpfr(mpc_imagref(source))};
    fixture.input = fixture.complex ? num_create_from_parts(parts[0], parts[1]) : num_clone(parts[0]);
    fixture.previous = fixture.complex ? bench_number_from_mpc(source, fixture.precision) :
                       bench_number_from_mpfr(mpc_realref(source), fixture.precision);
    mpc_t captured;
    mpc_init2(captured, fixture.precision);
    require(num_is_valid(fixture.input) && export_current(fixture.input, fixture.complex, actual) &&
            !mpc_cmp(source, actual) && num_get_effective_prec_bits(fixture.input) == fixture.precision &&
            bench_number_to_mpc(fixture.previous, captured) && !mpc_cmp(source, captured) &&
            legacy_num_get_effective_prec_bits(fixture.previous) == fixture.precision, "identical source bits and precision");
    cold_observation_t first = {0};
    if (cold) {
        first = cold_measure(&fixture, cold_engine, captured);
        printf("# cold_provisional,%zu,%u,%.12g,%.12g\n", fixture.precision, cold_engine,
               first.cpu_create + first.cpu_destroy, first.wall_create + first.wall_destroy);
        fflush(stdout);
    }
    if (fixture.complex)
        require(test_clausen2_complex_inverse_reference(parts[0], parts[1], 160,
                                                        mpc_realref(expected), mpc_imagref(expected)) &&
                test_clausen2_complex_inverse_reference(parts[0], parts[1], 256,
                                                        mpc_realref(confirmed), mpc_imagref(confirmed)) &&
                !mpc_cmp(expected, confirmed), "two independently widened complex inverse disks");
    else {
        mpfr_set_zero(mpc_imagref(expected), 1);
        require(test_clausen2_inverse_reference(fixture.input, 160, mpc_realref(expected)) &&
                test_clausen2_inverse_reference(fixture.input, 256, mpc_realref(confirmed)) &&
                mpfr_equal_p(mpc_realref(expected), mpc_realref(confirmed)),
                "two independently widened inverse output cells");
    }
    num_destroy(parts);
    num_destroy(parts + 1);
    if (cold) {
        bool correct = first.exported && !mpc_cmp(captured, expected) && first.precision == fixture.precision;
        printf("# input,%s,clausen2inv,%zu,%u\n# cold_engine,%u\n# cold_correct,%u\n",
               fixture.complex ? "complex" : "real", fixture.precision, selected, cold_engine, correct);
        printf("cold,%zu,%u,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g\n", fixture.precision, cold_engine,
               first.cpu_create, first.wall_create, first.cpu_destroy, first.wall_destroy,
               first.cpu_create + first.cpu_destroy, first.wall_create + first.wall_destroy);
        require(cold_engine || correct, "first-call candidate answer and precision");
        goto finish;
    }
    number_t native = candidate(&fixture);
    require(num_is_valid(native) && export_current(native, fixture.complex, actual) && !mpc_cmp(actual, expected) &&
            num_get_effective_prec_bits(native) == fixture.precision, "candidate accuracy and result precision");
    num_destroy(&native);
    legacy_number_t old = previous(&fixture);
    bool exported = legacy_num_is_finite(old) && bench_number_to_mpc(old, captured);
    size_t old_precision = legacy_num_is_finite(old) ? legacy_num_get_effective_prec_bits(old) : 0;
    bool correct = exported && !mpc_cmp(captured, expected) && old_precision == fixture.precision;
    legacy_num_destroy(&old);
    const char *kind = fixture.complex ? "complex" : "real";
    printf("# input,%s,clausen2inv,%zu,%u\n# established_correct,%u\n", kind, fixture.precision, selected, correct);
    if (!correct) {
        printf("# established_exported,%u\n# established_precision,%zu\n", exported, old_precision);
        mpfr_printf("# expected,(%Ra,%Ra)\n", mpc_realref(expected), mpc_imagref(expected));
        if (exported) {
            mpfr_printf("# established,(%Ra,%Ra)\n", mpc_realref(captured), mpc_imagref(captured));
            mpfr_t error;
            mpfr_init2(error, fixture.precision + 64);
            for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
                mpfr_srcptr wanted = coordinate ? mpc_imagref(expected) : mpc_realref(expected);
                mpfr_srcptr got = coordinate ? mpc_imagref(captured) : mpc_realref(captured);
                mpfr_sub(error, got, wanted, MPFR_RNDN);
                mpfr_abs(error, error, MPFR_RNDN);
                if (!mpfr_zero_p(wanted)) {
                    mpfr_mul_2si(error, error, (long)fixture.precision - mpfr_get_exp(wanted), MPFR_RNDN);
                    mpfr_printf("# established_component_ulp_error,%u,%.12RNe\n", coordinate, error);
                }
            }
            mpfr_clear(error);
        }
    }
    bench_measurements_t observations;
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(measure, &fixture, correct ? 3 : 1,
                          duration ? strtod(duration, NULL) * .001 : .05, &observations), "owning observations");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < (correct ? 2u : 1u); ++engine)
            printf("sample,%s,clausen2inv,%zu,%u,%u,%zu,%.12g,%.12g\n", kind, fixture.precision, engine, sample,
                    observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample]);
    double current = bench_measure_median(observations.cpu[0]);
    double established = correct ? bench_measure_median(observations.cpu[1]) : 0;
    printf("median,%s,clausen2inv,%zu,%.12g,%.12g,%.6f\n", kind, fixture.precision, current,
            established, correct ? current / established : 0);
finish:
    num_destroy(&fixture.input);
    legacy_num_destroy(&fixture.previous);
    mpc_clear(source);
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpc_clear(captured);
    mpfr_free_cache();
    return 0;
}
