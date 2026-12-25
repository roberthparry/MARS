/**
 * @file bench_zeta.c
 * @brief Rotating owning native-versus-Number inverse-zeta measurements with identical captured inputs.
 *
 * Nine sequential CPU/wall samples preserve their raw observations and outlier flags. Both engines
 * create, refine, publish and release every answer inside timing. Mathematical coefficients and zero
 * contour certificates are warm; numerical inverse answers are never cached. Independent widened Number work
 * checks the selected final rounding outside timing. There is no direct MPFR/MPC indexed inverse.
 * The --cold selector measures each engine's first inverse call in a fresh process, including release;
 * its numerical checks follow both timed calls and do not warm either inverse beforehand.
 */
#define _POSIX_C_SOURCE 200809L
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t target, index;
    legacy_number_t established_target, established_index;
} fixture_t;

static void require(bool condition, const char *label)
{
    if (!condition) { fprintf(stderr, "FAIL zeta benchmark: %s\n", label); exit(1); }
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t value = num_zetainvn(fixture->target, fixture->index);
            require(num_is_valid(value), "native owning result");
            num_destroy(&value);
        } else {
            legacy_number_t value = legacy_num_zetainvn(fixture->established_target, fixture->established_index);
            require(legacy_num_is_finite(value), "Number owning result");
            legacy_num_destroy(&value);
        }
    }
}

static bool exported(number_t source, mpc_ptr destination)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = test_num_real_to_mpfr(real, mpc_realref(destination)) &&
              test_num_real_to_mpfr(imaginary, mpc_imagref(destination));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

static fixture_t prepare(mpc_srcptr source, size_t bits, long index)
{
    number_t a = test_num_from_mpfr(mpc_realref(source)), b = test_num_from_mpfr(mpc_imagref(source));
    fixture_t fixture = {.target = num_create_from_parts(a, b), .index = num_create_from_long(index),
        .established_target = bench_number_from_mpc(source, bits), .established_index = legacy_num_create_from_long(index)};
    num_destroy(&a); num_destroy(&b);
    mpc_t captured;
    mpc_init2(captured, bits);
    require(exported(fixture.target, captured) && !mpc_cmp(source, captured) &&
            bench_number_to_mpc(fixture.established_target, captured) && !mpc_cmp(source, captured),
            "identical stored Cartesian targets");
    require(num_get_prec_bits(fixture.target) == bits && num_get_effective_prec_bits(fixture.target) == bits &&
            legacy_num_get_prec_bits(fixture.established_target) == bits &&
            legacy_num_get_effective_prec_bits(fixture.established_target) == bits, "identical physical source precision");
    mpc_clear(captured);
    return fixture;
}

static void release(fixture_t *fixture)
{
    num_destroy(&fixture->target); num_destroy(&fixture->index);
    legacy_num_destroy(&fixture->established_target); legacy_num_destroy(&fixture->established_index);
}

static bool measure(size_t bits, long index, const char *real, const char *imaginary)
{
    require(!num_set_default_prec_bits(bits) && !legacy_num_set_default_prec_bits(bits), "precision setup");
    mpc_t source, actual, expected;
    mpc_init2(source, bits); mpc_init2(actual, bits); mpc_init2(expected, bits);
    require(!mpfr_set_str(mpc_realref(source), real, 10, MPFR_RNDN) &&
            !mpfr_set_str(mpc_imagref(source), imaginary, 10, MPFR_RNDN), "decimal source capture");
    fixture_t fixture = prepare(source, bits, index);
    number_t candidate = num_zetainvn(fixture.target, fixture.index);
    legacy_number_t baseline = legacy_num_zetainvn(fixture.established_target, fixture.established_index);
    legacy_number_t wider_source = legacy_num_const_prec(fixture.established_target, bits + 160);
    legacy_number_t wider_result = legacy_num_zetainvn(wider_source, fixture.established_index);
    legacy_number_t rounded = legacy_num_const_prec(wider_result, bits);
    size_t native_source_precision = num_get_prec_bits(fixture.target);
    size_t legacy_number_source_precision = legacy_num_get_prec_bits(fixture.established_target);
    size_t native_result_precision = num_get_prec_bits(candidate);
    size_t legacy_number_result_precision = legacy_num_get_prec_bits(baseline);
    require(native_source_precision == bits && num_get_effective_prec_bits(fixture.target) == bits &&
            legacy_number_source_precision == bits && legacy_num_get_effective_prec_bits(fixture.established_target) == bits &&
            num_is_valid(candidate) && native_result_precision == bits &&
            num_get_effective_prec_bits(candidate) == bits && exported(candidate, actual) &&
            bench_number_to_mpc(rounded, expected) && !mpc_cmp(actual, expected) &&
            bench_number_to_mpc(baseline, expected) && !mpc_cmp(actual, expected),
            "independently widened final inverse rounding");
    require(legacy_number_result_precision == bits && legacy_num_get_effective_prec_bits(baseline) == bits,
            "identical physical Number result precision");
    printf("# physical_precisions,%zu,%zu,%zu,%zu\n", native_source_precision, legacy_number_source_precision,
            native_result_precision, legacy_number_result_precision);
    num_destroy(&candidate); legacy_num_destroy(&baseline); legacy_num_destroy(&wider_source);
    legacy_num_destroy(&wider_result); legacy_num_destroy(&rounded);
    if (getenv("NUMBER_BENCH_VALIDATE_ONLY")) {
        release(&fixture);
        mpc_clear(source); mpc_clear(actual); mpc_clear(expected);
        return true;
    }
    bench_measurements_t observations;
    const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(run, &fixture, 3u, minimum ? strtod(minimum, NULL) * .001 : .01, &observations),
            "rotating CPU/wall observations");
    double cpu[2], wall[2];
    unsigned cpu_flags[2], wall_flags[2];
    for (unsigned engine = 0; engine < 2; ++engine) {
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) &&
                bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine),
                "immutable CPU/wall outlier audit");
    }
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 2; ++engine)
            printf("sample,%zu,%ld,%u,%u,%zu,%.12g,%.12g,%u,%u\n", bits, index, engine, sample,
                observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                (cpu_flags[engine] >> sample) & 1u, (wall_flags[engine] >> sample) & 1u);
    printf("summary,%zu,%ld,%.12g,%.12g,%.6f,%.12g,%.12g,%.6f\n", bits, index,
        cpu[0], cpu[1], cpu[0] / cpu[1], wall[0], wall[1], wall[0] / wall[1]);
    fflush(stdout);
    release(&fixture);
    mpc_clear(source); mpc_clear(actual); mpc_clear(expected);
    return cpu[0] <= 1.01 * cpu[1];
}

static double seconds(clockid_t clock)
{
    struct timespec time;
    require(!clock_gettime(clock, &time), "clock read");
    return time.tv_sec + time.tv_nsec * 1e-9;
}

static int cold(size_t bits, long index, const char *real, const char *imaginary, unsigned sample)
{
    require(bits && bits <= 8192 && index && index >= -512 && index <= 512 && sample < 9,
            "cold arguments");
    require(!num_set_default_prec_bits(bits) && !legacy_num_set_default_prec_bits(bits), "cold precision setup");
    mpc_t source, captured[2], expected;
    mpc_init2(source, bits); mpc_init2(captured[0], bits); mpc_init2(captured[1], bits); mpc_init2(expected, bits);
    require(!mpfr_set_str(mpc_realref(source), real, 10, MPFR_RNDN) &&
            !mpfr_set_str(mpc_imagref(source), imaginary, 10, MPFR_RNDN), "cold source capture");
    fixture_t fixture = prepare(source, bits, index);
    double cpu_create[2], wall_create[2], cpu_release[2], wall_release[2];
    unsigned first = sample % 2;
    for (unsigned turn = 0; turn < 2; ++turn) {
        unsigned engine = first ^ turn;
        number_t result = {0};
        legacy_number_t previous = {0};
        double cpu = seconds(CLOCK_PROCESS_CPUTIME_ID), wall = seconds(CLOCK_MONOTONIC);
        if (!engine) result = num_zetainvn(fixture.target, fixture.index);
        else previous = legacy_num_zetainvn(fixture.established_target, fixture.established_index);
        cpu_create[engine] = seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu;
        wall_create[engine] = seconds(CLOCK_MONOTONIC) - wall;
        if (!engine)
            require(num_is_valid(result) && num_get_prec_bits(result) == bits &&
                    num_get_effective_prec_bits(result) == bits && exported(result, captured[engine]),
                    "cold native physical result precision");
        else
            require(legacy_num_is_finite(previous) && legacy_num_get_prec_bits(previous) == bits &&
                    legacy_num_get_effective_prec_bits(previous) == bits && bench_number_to_mpc(previous, captured[engine]),
                    "cold Number physical result precision");
        cpu = seconds(CLOCK_PROCESS_CPUTIME_ID); wall = seconds(CLOCK_MONOTONIC);
        if (!engine) num_destroy(&result);
        else legacy_num_destroy(&previous);
        cpu_release[engine] = seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu;
        wall_release[engine] = seconds(CLOCK_MONOTONIC) - wall;
    }
    legacy_number_t wider_source = legacy_num_const_prec(fixture.established_target, bits + 160);
    legacy_number_t wider = legacy_num_zetainvn(wider_source, fixture.established_index);
    legacy_number_t rounded = legacy_num_const_prec(wider, bits);
    require(bench_number_to_mpc(rounded, expected) && !mpc_cmp(captured[0], expected) &&
            !mpc_cmp(captured[1], expected), "cold independently widened final rounding");
    for (unsigned engine = 0; engine < 2; ++engine)
        printf("cold,zetainvn,%zu,%u,%u,%u,%u,%.17g,%.17g,%.17g,%.17g\n", bits,
                (unsigned)(index + 512), sample, first, engine, cpu_create[engine], cpu_release[engine],
                wall_create[engine], wall_release[engine]);
    legacy_num_destroy(&wider_source); legacy_num_destroy(&wider); legacy_num_destroy(&rounded);
    release(&fixture);
    mpc_clear(source); mpc_clear(captured[0]); mpc_clear(captured[1]); mpc_clear(expected);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 7 && !strcmp(argv[1], "--cold"))
        return cold(strtoul(argv[2], NULL, 10), strtol(argv[3], NULL, 10), argv[4], argv[5],
                (unsigned)strtoul(argv[6], NULL, 10));
    static const size_t precisions[] = {53, 106, 256, 512, 1024};
    size_t selected = argc > 1 ? strtoul(argv[1], NULL, 10) : 0;
    long index = argc > 2 ? strtol(argv[2], NULL, 10) : 1;
    const char *real = argc > 3 ? argv[3] : "0", *imaginary = argc > 4 ? argv[4] : "0";
    if (argc > 5 || (argc > 1 && (!selected || selected > 8192)) || !index || index < -512 || index > 512) return 2;
    printf("# target,%s,%s\n# sample,bits,index,engine,sample,repetitions,cpu_seconds,wall_seconds,cpu_flag,wall_flag\n",
        real, imaginary);
    puts("# summary,bits,index,native_cpu,legacy_number_cpu,cpu_ratio,native_wall,legacy_number_wall,wall_ratio");
    bool passed = true;
    for (size_t i = 0; i < (selected ? 1 : sizeof precisions / sizeof *precisions); ++i)
        passed = measure(selected ? selected : precisions[i], index, real, imaginary) && passed;
    return !passed;
}
