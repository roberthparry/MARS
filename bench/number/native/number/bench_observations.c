/**
 * @file bench_observations.c
 * @brief Matched public numerical-query timings against the established Number API.
 *
 * Persistent original values are verified before timing. Query results are native scalars, so timing
 * includes the complete public call without numerical-result allocation. Reference storage and precision
 * remain deliberate: low-precision constructors retain their normal binary64/double-double policies.
 * Representation-dependent query differences remain diagnostics and never count as speed successes.
 * Every rotating CPU/wall sample and outlier flag is retained unchanged.
 */
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "observation_fixtures.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct { uint64_t value; bool available; } result_t;
typedef struct {
    const char *name;
    result_t (*candidate)(number_t);
    result_t (*established)(legacy_number_t);
} query_t;

typedef struct {
    test_observation_fixture_t source;
    legacy_number_t reference;
    unsigned query;
} fixture_t;

static volatile uint64_t sink;
static const uint64_t canary = UINT64_C(0xdecafbad01234567);

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL observation benchmark errno=%d: %s\n", errno, message); abort(); }
}

static result_t sign_candidate(number_t value)
{
    return (result_t){(uint64_t)(int64_t)num_get_sign(value), true};
}

static result_t sign_established(legacy_number_t value)
{
    return (result_t){(uint64_t)(int64_t)legacy_num_get_sign(value), true};
}

static result_t exponent_candidate(number_t value)
{
    return (result_t){(uint64_t)(int64_t)num_get_exponent2(value), true};
}

static result_t exponent_established(legacy_number_t value)
{
    return (result_t){(uint64_t)(int64_t)legacy_num_get_exponent2(value), true};
}

static result_t bits_candidate(number_t value)
{
    return (result_t){num_get_mantissa_bits(value), true};
}

static result_t bits_established(legacy_number_t value)
{
    return (result_t){legacy_num_get_mantissa_bits(value), true};
}

static result_t mantissa_candidate(number_t value)
{
    result_t result = {.value = canary};
    result.available = num_get_mantissa_u64(value, &result.value);
    return result;
}

static result_t mantissa_established(legacy_number_t value)
{
    result_t result = {.value = canary};
    result.available = legacy_num_get_mantissa_u64(value, &result.value);
    return result;
}

static result_t double_encoding(double value)
{
    uint64_t bits = UINT64_C(0x7ff8000000000000);
    if (!isnan(value)) memcpy(&bits, &value, sizeof(bits));
    return (result_t){bits, true};
}

static result_t double_candidate(number_t value)
{
    return double_encoding(num_to_double(value));
}

static result_t double_established(legacy_number_t value)
{
    return double_encoding(legacy_num_to_double(value));
}

static const query_t queries[] = {
    [0] = {"get_sign",          sign_candidate,     sign_established},
    [1] = {"get_exponent2",     exponent_candidate, exponent_established},
    [2] = {"get_mantissa_bits", bits_candidate,     bits_established},
    [3] = {"get_mantissa_u64",  mantissa_candidate, mantissa_established},
    [4] = {"to_double",         double_candidate,   double_established},
};

static bool same(result_t left, result_t right)
{
    return left.value == right.value && left.available == right.available;
}

static result_t independent_double(number_t source, size_t precision)
{
    if (!num_is_real(source)) return double_encoding(NAN);
    number_t real = num_real_part(source);
    if (precision < 256) precision = 256;
    result_t result = {0};
    for (;;) {
        mpfr_t lower, upper;
        mpfr_init2(lower, precision); mpfr_init2(upper, precision);
        require(test_num_real_enclose_mpfr(real, lower, upper), "independently enclose complete conversion source");
        result = double_encoding(mpfr_get_d(lower, MPFR_RNDN));
        bool resolved = same(result, double_encoding(mpfr_get_d(upper, MPFR_RNDN)));
        mpfr_clear(lower); mpfr_clear(upper);
        if (resolved) break;
        require(precision < 32768, "independent binary64 boundary resolves within the fixture budget");
        precision *= 2;
    }
    num_destroy(&real);
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    const query_t *query = queries + fixture->query;
    if (!engine) {
        for (size_t i = 0; i < repetitions; ++i) {
            result_t result = query->candidate(fixture->source.value);
            sink ^= result.value + result.available;
        }
    } else {
        for (size_t i = 0; i < repetitions; ++i) {
            result_t result = query->established(fixture->reference);
            sink ^= result.value + result.available;
        }
    }
}

/* Validate original sources and observable results before collecting immutable timing samples. */
int main(int argc, char **argv)
{
    require(argc == 3, "usage: bench_observations CASE_ID QUERY_INDEX");
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10), query_index = (unsigned)strtoul(argv[2], NULL, 10);
    require(query_index < sizeof(queries) / sizeof(*queries), "valid query index");
    fixture_t fixture = {.query = query_index};
    require(test_observation_fixture_load(id, &fixture.source), "load persistent original source");
    require(!num_set_default_prec_bits(fixture.source.precision), "select candidate query budget");
    result_t expected[] = {
        [0] = {(uint64_t)(int64_t)fixture.source.sign,     true},
        [1] = {(uint64_t)(int64_t)fixture.source.exponent, true},
        [2] = {fixture.source.bits,                      true},
        [3] = {fixture.source.has_mantissa ? fixture.source.mantissa : canary, fixture.source.has_mantissa},
        [4] = {0, true},
    };
    if (query_index == 4) expected[4] = independent_double(fixture.source.value, fixture.source.precision);
    const query_t *query = queries + query_index;
    result_t actual = query->candidate(fixture.source.value);
    require(same(actual, expected[query_index]), "candidate independently recorded observation");
    bool compatible = fixture.source.precision >= MPFR_PREC_MIN;
    if (compatible) {
        fixture.reference = bench_number_from_number(fixture.source.value, fixture.source.precision,
                                                   fixture.source.cartesian);
        require(legacy_num_is_finite(fixture.reference), "valid reference source");
        compatible = same(query->established(fixture.reference), actual);
    }
    printf("# input,%s,%zu,%u\n# reference_equivalent,%u\n", query->name, fixture.source.precision, id, compatible);
    bench_measurements_t observations;
    require(bench_measure(run, &fixture, compatible ? 3 : 1, .05, &observations), "sequential query samples");
    double cpu[2] = {0}, wall[2] = {0};
    for (unsigned engine = 0; engine <= compatible; ++engine) {
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "immutable timing audit");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%s,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", query->name, fixture.source.precision,
                   id, engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                   observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
    }
    if (compatible) {
        printf("comparison,%s,%zu,%u,%.12g,%.12g,%.6f\n", query->name, fixture.source.precision, id,
               cpu[0], cpu[1], cpu[0] / cpu[1]);
        printf("comparison_wall,%s,%zu,%u,%.12g,%.12g,%.6f\n", query->name, fixture.source.precision, id,
               wall[0], wall[1], wall[0] / wall[1]);
    }
    bool failed = compatible && cpu[0] > 1.01 * cpu[1];
    test_observation_fixture_clear(&fixture.source); legacy_num_destroy(&fixture.reference);
    mpfr_free_cache();
    return failed;
}
