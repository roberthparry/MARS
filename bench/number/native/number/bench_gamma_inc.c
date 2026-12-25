/**
 * @file bench_gamma_inc.c
 * @brief Accuracy-matched owning observations for the four public incomplete-Gamma functions.
 *
 * Identical stored Cartesian components and precision precede every measurement. Independently
 * widened defining series establish expected results; direct real upper incomplete Gamma additionally
 * checks MPFR. Timed operations include creation, rounding, publication and destruction. Inaccurate
 * established results remain diagnostics. All nine rotating CPU and wall samples are preserved.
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
#include "gamma_inc_reference.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number_t source[2];
    legacy_number_t established[2];
    mpc_t captured[2];
    size_t precision;
    unsigned operation;
} fixture_t;

static number_t (*const candidate_functions[])(number_t, number_t) = {
    num_gammainc_lower, num_gammainc_upper, num_gammainc_P, num_gammainc_Q
};
static legacy_number_t (*const established_functions[])(legacy_number_t, legacy_number_t) = {
    legacy_num_gammainc_lower, legacy_num_gammainc_upper, legacy_num_gammainc_P, legacy_num_gammainc_Q
};
static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL incomplete Gamma benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static bool export(number_t source, mpc_ptr result)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = test_num_real_to_mpfr(real, mpc_realref(result)) &&
              test_num_real_to_mpfr(imaginary, mpc_imagref(result));
    num_destroy(&real);
    num_destroy(&imaginary);
    return ok;
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t result = established_functions[fixture->operation](fixture->established[0], fixture->established[1]);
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
            number_t result = candidate_functions[fixture->operation](fixture->source[0], fixture->source[1]);
            require(num_is_valid(result), "candidate owning result");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = established(fixture);
            require(legacy_num_is_finite(result), "Number owning result");
            legacy_num_destroy(&result);
        } else {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            mpfr_gamma_inc(result, mpc_realref(fixture->captured[0]), mpc_realref(fixture->captured[1]), MPFR_RNDN);
            mpfr_clear(result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .operation = strtoul(argv[3], NULL, 10)};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const long points[][8] = {
        {1, 1, 0, 1, 1, 8, 0, 1}, {1, 2, 0, 1, 1, 8, 0, 1},
        {3, 2, 0, 1, 1, 8, 0, 1}, {5, 2, 0, 1, 2, 1, 0, 1},
        {2, 1, 0, 1, 3, 1, 0, 1}, {5, 1, 0, 1, 1, 8, 0, 1},
        {17, 43, 0, 1, 5, 7, 0, 1}, {103, 43, 0, 1, 17, 8, 0, 1},
        {-1, 2, 0, 1, 1, 8, 0, 1}, {0, 1, 0, 1, 1, 8, 0, 1},
        {-3, 1, 0, 1, 1, 8, 0, 1}, {1, 3, 0, 1, 128, 1, 0, 1},
        {17, 43, 0, 1, 1000, 1, 0, 1}, {128, 1, 0, 1, 128, 1, 0, 1},
        {1, 2, 0, 1, -1, 1, 0, 1}, {1, 2, 1, 4, 1, 8, 1, 8},
        {17, 43, 103, 43, 5, 7, 11, 13}, {1, 3, 0, 1, 128, 1, 4, 1}
    };
    if (selected >= sizeof(points) / sizeof(*points) || fixture.operation >= 4 || fixture.precision < 53 ||
        fixture.precision > 6656 || num_set_default_prec_bits(fixture.precision) ||
        legacy_num_set_default_prec_bits(fixture.precision) || ((selected == 9 || selected == 10) && !fixture.operation))
        return 2;
    bool cartesian = selected >= 14;
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, fixture.precision); mpc_init2(confirmed, fixture.precision);
    mpc_init2(actual, fixture.precision);
    for (unsigned input = 0; input < 2; ++input) {
        mpc_init2(fixture.captured[input], fixture.precision);
        number_t parts[2];
        for (unsigned part = 0; part < 2; ++part) {
            unsigned offset = input * 4 + part * 2;
            mpfr_ptr coordinate = part ? mpc_imagref(fixture.captured[input]) : mpc_realref(fixture.captured[input]);
            mpfr_set_si(coordinate, points[selected][offset], MPFR_RNDN);
            mpfr_div_ui(coordinate, coordinate, points[selected][offset + 1], MPFR_RNDN);
            parts[part] = test_num_from_mpfr(coordinate);
        }
        fixture.source[input] = cartesian ? num_create_from_parts(parts[0], parts[1]) : num_clone(parts[0]);
        fixture.established[input] = cartesian ? bench_number_from_mpc(fixture.captured[input], fixture.precision) :
            bench_number_from_mpfr(mpc_realref(fixture.captured[input]), fixture.precision);
        num_destroy(parts);
        num_destroy(parts + 1);
        require(num_is_valid(fixture.source[input]) && export(fixture.source[input], actual) &&
                !mpc_cmp(actual, fixture.captured[input]) && bench_number_to_mpc(fixture.established[input], actual) &&
                !mpc_cmp(actual, fixture.captured[input]) &&
                num_get_effective_prec_bits(fixture.source[input]) == fixture.precision &&
                legacy_num_get_effective_prec_bits(fixture.established[input]) == fixture.precision,
                "identical stored source components and precision");
    }
    require(test_gamma_inc_reference(fixture.source[0], fixture.source[1], fixture.operation, 160, expected) &&
            test_gamma_inc_reference(fixture.source[0], fixture.source[1], fixture.operation, 256, confirmed) &&
            !mpc_cmp(expected, confirmed), "independently widened defining references");
    number_t value = candidate_functions[fixture.operation](fixture.source[0], fixture.source[1]);
    require(num_is_valid(value) && export(value, actual) && !mpc_cmp(actual, expected) &&
            num_get_effective_prec_bits(value) == fixture.precision, "candidate components and precision");
    num_destroy(&value);
    legacy_number_t previous = established(&fixture);
    bool legacy_number_correct = legacy_num_is_finite(previous) && bench_number_to_mpc(previous, actual) &&
        legacy_num_get_effective_prec_bits(previous) == fixture.precision && !mpc_cmp(actual, expected);
    legacy_num_destroy(&previous);
    bool direct = !cartesian && fixture.operation == 1;
    if (direct) {
        mpfr_gamma_inc(mpc_realref(actual), mpc_realref(fixture.captured[0]),
                       mpc_realref(fixture.captured[1]), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(actual), 1);
        require(!mpc_cmp(actual, expected), "direct MPFR upper reference agrees");
    }
    static const char *const names[] = {"gammainc_lower", "gammainc_upper", "gammainc_P", "gammainc_Q"};
    const char *name = names[fixture.operation], *kind = cartesian ? "complex" : "real";
    printf("# input,%s,%s,%zu,%u\n# established_correct,%u\n# direct_correct,%u\n# coordinator,public\n",
           kind, name, fixture.precision, selected, legacy_number_correct, direct);
    unsigned enabled = 1 | (legacy_number_correct ? 2 : 0) | (direct ? 4 : 0);
    const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, enabled, minimum ? strtod(minimum, NULL) * .001 : .05,
                           &observations), "rotating complete owning observations");
    double cpu[3] = {0}, wall[3] = {0};
    unsigned cpu_flags[3] = {0}, wall_flags[3] = {0};
    for (unsigned engine = 0; engine < 3; ++engine)
        if (enabled & (1u << engine))
            require(bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) &&
                    bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine),
                    "immutable CPU/wall outlier audit");
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < 3; ++engine)
            if (enabled & (1u << engine))
                printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", kind, name, fixture.precision, engine, sample,
                       observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample], (cpu_flags[engine] >> sample) & 1u,
                       (wall_flags[engine] >> sample) & 1u);
    bool passed = true;
    for (unsigned engine = 1; engine < 3; ++engine)
        if (enabled & (1u << engine)) {
            printf("comparison,%s,%s,%zu,%u,%.12g,%.12g,%.6f\n", kind, name, fixture.precision,
                   engine, cpu[0], cpu[engine], cpu[0] / cpu[engine]);
            printf("comparison_wall,%s,%s,%zu,%u,%.12g,%.12g,%.6f\n", kind, name, fixture.precision,
                   engine, wall[0], wall[engine], wall[0] / wall[engine]);
            passed = cpu[0] <= 1.01 * cpu[engine] && passed;
        }
    for (unsigned input = 0; input < 2; ++input) {
        num_destroy(fixture.source + input);
        legacy_num_destroy(fixture.established + input);
        mpc_clear(fixture.captured[input]);
    }
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    mpfr_free_cache();
    return !passed;
}
