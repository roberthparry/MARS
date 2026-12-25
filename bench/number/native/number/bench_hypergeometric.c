/**
 * @file bench_hypergeometric.c
 * @brief Accuracy-matched owning hypergeometric comparisons against the established Number API.
 *
 * Persistent fixtures become identical stored source coordinates in both engines. Two independently
 * widened references precede timing. Every sample includes result creation, selected-precision
 * rounding and destruction; raw CPU/wall samples and outlier flags remain available. An inaccurate
 * established answer remains a diagnostic and is never treated as a successful speed comparison.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "hypergeometric_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    test_pfq_fixture_t source;
    legacy_number_t upper[8], lower[8], argument;
    size_t bits;
} fixture_t;

static volatile uintptr_t sink;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL pFq benchmark: %s errno=%d\n", message, errno); abort(); }
}

static bool matching_fraction(legacy_number_t established, number_t source)
{
    number_t n = {0}, d = {0};
    legacy_number_t a = {0}, b = {0};
    long numerator, denominator;
    bool ok = num_get_fraction_parts(source, &n, &d) && num_to_long(n, &numerator) &&
              num_to_long(d, &denominator) && legacy_num_is_exact(established) &&
              legacy_num_get_fraction_parts(established, &a, &b);
    if (ok) {
        legacy_number_t expected_n = legacy_num_create_from_long(numerator), expected_d = legacy_num_create_from_long(denominator);
        ok = legacy_num_eq(a, expected_n) && legacy_num_eq(b, expected_d);
        legacy_num_destroy(&expected_n); legacy_num_destroy(&expected_d);
    }
    num_destroy(&n); num_destroy(&d); legacy_num_destroy(&a); legacy_num_destroy(&b);
    return ok;
}

static legacy_number_t exact_fraction(number_t source)
{
    number_t n = {0}, d = {0};
    long numerator, denominator;
    require(num_get_fraction_parts(source, &n, &d) && num_to_long(n, &numerator) &&
            num_to_long(d, &denominator), "bounded exact fixture fraction");
    size_t requested = legacy_num_get_default_prec_bits();
    require(!legacy_num_set_default_prec_bits(requested < 256 ? 256 : requested), "exact constructor budget");
    legacy_number_t result = denominator == 1 ? legacy_num_create_from_long(numerator) :
                                        legacy_num_create_from_frac(numerator, denominator);
    require(!legacy_num_set_default_prec_bits(requested), "restore requested exact-operation budget");
    num_destroy(&n); num_destroy(&d);
    if (!matching_fraction(result, source))
        fprintf(stderr, "exact fraction import n=%ld d=%ld finite=%u exact=%u default=%zu\n",
                numerator, denominator, legacy_num_is_finite(result), legacy_num_is_exact(result), legacy_num_get_default_prec_bits());
    require(matching_fraction(result, source), "identical exact rational source");
    return result;
}

static legacy_number_t reference_operand(number_t source, size_t bits, bool stored)
{
    if (!stored) {
        number_t real = num_real_part(source), imaginary = num_imag_part(source);
        legacy_number_t re = exact_fraction(real), im = exact_fraction(imaginary), result = {0};
        if (num_is_zero(imaginary)) { result = re; re = (legacy_number_t){0}; }
        else {
            legacy_number_t product = legacy_num_mul(LEGACY_NUM_I, im);
            result = legacy_num_add(re, product);
            legacy_num_destroy(&product);
        }
        /* Exact representations can report a backend precision unrelated to the requested default.
         * Match their complete fractions and the requested budget; final output accuracy gates timing. */
        bool matches = false;
        if (num_is_zero(imaginary)) matches = matching_fraction(result, real);
        else {
            legacy_number_t a = legacy_num_real_part(result), b = legacy_num_imag_part(result);
            matches = matching_fraction(a, real) && matching_fraction(b, imaginary);
            legacy_num_destroy(&a); legacy_num_destroy(&b);
        }
        require(legacy_num_is_exact(result) && legacy_num_get_default_prec_bits() == bits && matches,
                "reference retains original exact components and requested default precision");
        legacy_num_destroy(&re); legacy_num_destroy(&im);
        num_destroy(&real); num_destroy(&imaginary);
        return result;
    }
    mpc_t value, confirmed;
    mpc_init2(value, bits); mpc_init2(confirmed, bits);
    require(test_pfq_export(source, value), "export complete stored source");
    legacy_number_t result = mpfr_zero_p(mpc_imagref(value)) ? bench_number_from_mpfr(mpc_realref(value), bits) :
                                                    bench_number_from_mpc(value, bits);
    require(legacy_num_is_finite(result) && legacy_num_get_effective_prec_bits(result) == bits &&
            bench_number_to_mpc(result, confirmed) && !mpc_cmp(value, confirmed),
            "reference receives identical stored coordinates and precision");
    mpc_clear(value); mpc_clear(confirmed);
    return result;
}

static legacy_number_t established(const fixture_t *fixture)
{
    legacy_number_t result = legacy_num_hypergeometric_pFq(fixture->upper, fixture->source.upper_count,
                                            fixture->lower, fixture->source.lower_count, fixture->argument);
    if (legacy_num_is_finite(result) && legacy_num_get_effective_prec_bits(result) != fixture->bits) {
        legacy_number_t rounded = legacy_num_const_prec(result, fixture->bits);
        legacy_num_destroy(&result);
        result = rounded;
    }
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t result = num_hypergeometric_pFq(fixture->source.upper, fixture->source.upper_count,
                                                     fixture->source.lower, fixture->source.lower_count,
                                                     fixture->source.argument);
            require(num_is_valid(result), "candidate timed result");
            sink ^= result.storage[0];
            num_destroy(&result);
        } else {
            legacy_number_t result = established(fixture);
            require(legacy_num_is_finite(result), "established timed result");
            legacy_num_destroy(&result);
        }
    }
}

/* Validate matching sources and independently rounded answers before retaining every raw timing. */
int main(int argc, char **argv)
{
    if (argc != 3 && argc != 4) return 2;
    bool stored = argc == 3 || !strcmp(argv[3], "stored");
    if (argc == 4 && strcmp(argv[3], "stored") && strcmp(argv[3], "exact")) return 2;
    size_t bits = strtoul(argv[1], NULL, 10);
    unsigned id = (unsigned)strtoul(argv[2], NULL, 10);
    if (!bits || bits > 6656 || num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits)) return 2;
    fixture_t fixture = {.bits = bits};
    require(test_pfq_fixture_load(id, stored, bits, &fixture.source), "load persistent original fixture");
    for (size_t i = 0; i < fixture.source.upper_count; ++i)
        fixture.upper[i] = reference_operand(fixture.source.upper[i], bits, stored);
    for (size_t i = 0; i < fixture.source.lower_count; ++i)
        fixture.lower[i] = reference_operand(fixture.source.lower[i], bits, stored);
    fixture.argument = reference_operand(fixture.source.argument, bits, stored);
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, bits); mpc_init2(confirmed, bits); mpc_init2(actual, bits);
    require(test_pfq_reference(&fixture.source, 192, expected) &&
            test_pfq_reference(&fixture.source, 320, confirmed) && !mpc_cmp(expected, confirmed),
            "independent widened reference agreement");
    number_t value = num_hypergeometric_pFq(fixture.source.upper, fixture.source.upper_count,
                                            fixture.source.lower, fixture.source.lower_count, fixture.source.argument);
    require(num_is_valid(value) && test_pfq_export(value, actual) && !mpc_cmp(actual, expected) &&
            num_get_effective_prec_bits(value) == bits, "candidate correctness and precision");
    num_destroy(&value);
    legacy_number_t previous = established(&fixture);
    bool correct = legacy_num_is_finite(previous) && legacy_num_get_effective_prec_bits(previous) == bits &&
                   bench_number_to_mpc(previous, actual) && !mpc_cmp(actual, expected);
    legacy_num_destroy(&previous);
    printf("# input,hypergeometric_pFq,%zu,%u\n# stored,%u\n# established_correct,%u\n", bits, id, stored, correct);
    bench_measurements_t observations;
    const char *minimum = getenv("NUMBER_BENCH_MIN_MS");
    require(bench_measure(run, &fixture, correct ? 3 : 1, minimum ? strtod(minimum, NULL) * .001 : .05,
                           &observations), "sequential balanced samples");
    double cpu[2] = {0}, wall[2] = {0};
    unsigned cpu_flags[2] = {0}, wall_flags[2] = {0};
    for (unsigned engine = 0; engine <= correct; ++engine) {
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) &&
                bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine),
                "immutable outlier audit");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,hypergeometric_pFq,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", bits, id, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                   (cpu_flags[engine] >> sample) & 1u, (wall_flags[engine] >> sample) & 1u);
    }
    if (correct) {
        printf("comparison,hypergeometric_pFq,%zu,%u,%.12g,%.12g,%.6f\n", bits, id, cpu[0], cpu[1], cpu[0] / cpu[1]);
        printf("comparison_wall,hypergeometric_pFq,%zu,%u,%.12g,%.12g,%.6f\n", bits, id, wall[0], wall[1], wall[0] / wall[1]);
    }
    for (size_t i = 0; i < fixture.source.upper_count; ++i) legacy_num_destroy(fixture.upper + i);
    for (size_t i = 0; i < fixture.source.lower_count; ++i) legacy_num_destroy(fixture.lower + i);
    legacy_num_destroy(&fixture.argument);
    test_pfq_fixture_clear(&fixture.source);
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    mpfr_free_cache();
    return correct && cpu[0] > 1.01 * cpu[1];
}
