/**
 * @file bench_gamma_complex.c
 * @brief Accuracy-matched owning observations for public complex Gamma and analytic log-Gamma.
 *
 * Both engines receive identical stored Cartesian dyadics at identical precision. Independent wider
 * MPC/zeta compositions establish expected components before timing. Creation, final rounding,
 * publication and destruction remain inside each observation; inaccurate Number results are recorded
 * only as diagnostics. Every rotating CPU/wall sample is retained and cold qualification is separate.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>

#include "number-t.h"
#include "number2-t.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

typedef struct {
    number2_t source;
    number_t established;
    size_t precision;
    bool logarithmic;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL complex Gamma benchmark: %s errno=%d\n", message, errno);
        abort();
    }
}

static bool export(number2_t source, mpc_ptr result)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = test_num2_to_mpfr(real, mpc_realref(result)) &&
              test_num2_to_mpfr(imaginary, mpc_imagref(result));
    num2_destroy(&real);
    num2_destroy(&imaginary);
    return ok;
}

static number2_t candidate(const fixture_t *fixture)
{
    return fixture->logarithmic ? num2_lgamma(fixture->source) : num2_gamma(fixture->source);
}

static number_t established(const fixture_t *fixture)
{
    number_t result = fixture->logarithmic ? num_lgamma(fixture->established) : num_gamma(fixture->established);
    if (num_is_finite(result) && num_get_effective_prec_bits(result) != fixture->precision) {
        number_t rounded = num_const_prec(result, fixture->precision);
        num_destroy(&result);
        result = rounded;
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number2_t result = candidate(fixture);
            require(num2_is_valid(result), "candidate result owner");
            sink ^= result.storage[0];
            num2_destroy(&result);
        } else {
            number_t result = established(fixture);
            require(num_is_finite(result), "Number result owner");
            num_destroy(&result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10), .logarithmic = strtoul(argv[3], NULL, 10) != 0};
    unsigned selected = strtoul(argv[2], NULL, 10);
    static const long points[][4] = {
        {1, 8, 1, 8}, {1, 2, 1, 2}, {1, 1, 1, 1}, {2, 1, 3, 1},
        {-1, 2, 1, 4}, {-3, 2, 1, 8}, {-3, 1, 1, 8}, {0, 1, 1, 2},
        {1, 8, 16, 1}, {17, 43, 103, 43}, {-17, 4, 11, 4}, {-33, 2, 1, 8}
    };
    if (selected >= sizeof(points) / sizeof(*points) || fixture.precision < 53 || fixture.precision > 6656 ||
        num2_set_default_prec_bits(fixture.precision) || num_set_default_prec_bits(fixture.precision))
        return 2;
    mpc_t source, expected, confirmed, actual;
    mpc_init2(source, fixture.precision); mpc_init2(expected, fixture.precision);
    mpc_init2(confirmed, fixture.precision); mpc_init2(actual, fixture.precision);
    for (unsigned part = 0; part < 2; ++part) {
        mpfr_ptr coordinate = part ? mpc_imagref(source) : mpc_realref(source);
        mpfr_set_si(coordinate, points[selected][2 * part], MPFR_RNDN);
        mpfr_div_ui(coordinate, coordinate, points[selected][2 * part + 1], MPFR_RNDN);
    }
    number2_t real = test_num2_from_mpfr(mpc_realref(source)), imaginary = test_num2_from_mpfr(mpc_imagref(source));
    fixture.source = num2_create_from_parts(real, imaginary);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    fixture.established = bench_number_from_mpc(source, fixture.precision);
    require(num2_is_valid(fixture.source) && export(fixture.source, actual) && !mpc_cmp(source, actual) &&
            bench_number_to_mpc(fixture.established, actual) && !mpc_cmp(source, actual) &&
            num2_get_effective_prec_bits(fixture.source) == fixture.precision &&
            num_get_effective_prec_bits(fixture.established) == fixture.precision,
            "identical original stored bits and precision");
    require(test_gamma_complex_reference(fixture.source, fixture.logarithmic, 160, expected) &&
            test_gamma_complex_reference(fixture.source, fixture.logarithmic, 256, confirmed) &&
            !mpc_cmp(expected, confirmed), "independently widened reference agreement");
    number2_t value = candidate(&fixture);
    require(num2_is_valid(value) && export(value, actual) && !mpc_cmp(actual, expected) &&
            num2_get_effective_prec_bits(value) == fixture.precision, "candidate rounded components and precision");
    num2_destroy(&value);
    number_t previous = established(&fixture);
    bool exported = num_is_finite(previous) && bench_number_to_mpc(previous, actual);
    size_t old_precision = num_is_finite(previous) ? num_get_effective_prec_bits(previous) : 0;
    bool matched = exported && old_precision == fixture.precision && !mpc_cmp(actual, expected);
    num_destroy(&previous);
    const char *name = fixture.logarithmic ? "lgamma" : "gamma";
    printf("# input,complex,%s,%zu,%u\n# established_correct,%u\n# coordinator,public\n", name,
           fixture.precision, selected, matched);
    if (!matched) {
        printf("# established_exported,%u\n# established_precision,%zu\n", exported, old_precision);
        mpfr_printf("# expected_real,%Ra\n# expected_imaginary,%Ra\n", mpc_realref(expected), mpc_imagref(expected));
        if (exported)
            mpfr_printf("# established_real,%Ra\n# established_imaginary,%Ra\n", mpc_realref(actual), mpc_imagref(actual));
    }
    const char *minimum = getenv("NUMBER2_BENCH_MIN_MS");
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, matched ? 3 : 1, minimum ? strtod(minimum, NULL) * .001 : .05,
                           &observations), "complete owning observations");
    double cpu[2] = {0}, wall[2] = {0};
    for (unsigned engine = 0; engine < (matched ? 2u : 1u); ++engine) {
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "separate immutable clock audit");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,complex,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", name, fixture.precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
    }
    printf("median,complex,%s,%zu,%.12g,%.12g,%.6f\n", name, fixture.precision, cpu[0], cpu[1],
           matched ? cpu[0] / cpu[1] : 0);
    printf("median_wall,complex,%s,%zu,%.12g,%.12g,%.6f\n", name, fixture.precision, wall[0], wall[1],
           matched ? wall[0] / wall[1] : 0);
    num2_destroy(&fixture.source);
    num_destroy(&fixture.established);
    mpc_clear(source); mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    mpfr_free_cache();
    return 0;
}
