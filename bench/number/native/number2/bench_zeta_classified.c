/**
 * @file bench_zeta_classified.c
 * @brief Matched-precision complete-result zeta-limit timings against owning MPFR calls.
 *
 * Original classified inputs and result precision are checked before calibration. Both engines create,
 * evaluate and release each result inside their timed operation; source construction is outside it.
 * Nine rotating CPU and wall samples retain their separate outlier flags. These scalar endpoint
 * measurements do not qualify finite expansions, Cartesian limits or the complete replacement.
 */
#include <math.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number2_t source;
    size_t precision;
    mpfr_t reference;
} fixture_t;

static volatile uintptr_t sink;

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number2_t result = num2_zeta(fixture->source);
            if (!num2_is_valid(result)) abort();
            sink ^= result.storage[0];
            num2_destroy(&result);
        } else {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            mpfr_zeta(result, fixture->reference, MPFR_RNDN);
            sink ^= (uintptr_t)mpfr_signbit(result);
            mpfr_clear(result);
        }
    }
}

/* Validate the independent limit and every physical precision before measuring complete result lifetimes. */
int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    size_t precision = strtoul(argv[1], NULL, 10);
    unsigned selected = (unsigned)strtoul(argv[2], NULL, 10);
    static const char *const inputs[] = {"inf", "-inf", "nan"};
    static const char *const names[] = {"zeta_posinf", "zeta_neginf", "zeta_nan"};
    if (selected >= sizeof(inputs) / sizeof(*inputs) || num2_set_default_prec_bits(precision)) return 2;
    fixture_t fixture = {.precision = precision};
    number2_t parsed = num2_create_from_string(inputs[selected]);
    fixture.source = num2_const_prec(parsed, precision);
    num2_destroy(&parsed);
    mpfr_t expected;
    mpfr_init2(fixture.reference, precision); mpfr_init2(expected, precision);
    if (mpfr_set_str(fixture.reference, inputs[selected], 10, MPFR_RNDN)) abort();
    mpfr_zeta(expected, fixture.reference, MPFR_RNDN);
    number2_t answer = num2_zeta(fixture.source);
    bool valid = num2_is_valid(answer) && num2_get_prec_bits(fixture.source) == precision &&
        num2_get_effective_prec_bits(fixture.source) == precision && num2_get_prec_bits(answer) == precision &&
        num2_get_effective_prec_bits(answer) == precision && num2_is_nan(answer) == !!mpfr_nan_p(expected) &&
        (mpfr_nan_p(expected) || num2_eq(answer, NUM2_ONE)) &&
        num2_is_nan(fixture.source) == !!mpfr_nan_p(fixture.reference) &&
        num2_is_inf(fixture.source) == !!mpfr_inf_p(fixture.reference);
    if (!mpfr_nan_p(fixture.reference))
        valid = valid && !!signbit(num2_to_double(fixture.source)) == !!mpfr_signbit(fixture.reference);
    num2_destroy(&answer);
    if (!valid) abort();
    printf("# input,%s,%zu,scalar-classified,physical-source-and-result-matched\n", names[selected], precision);
    printf("# established_sources_equal,1\n");
    printf("# engine,0,Number2-public-zeta,exported,1,precision,%zu,policy,1,correct,1\n", precision);
    printf("# engine,1,MPFR-owning-zeta,exported,1,precision,%zu,policy,1,correct,1\n", precision);
    fflush(stdout);
    if (!getenv("NUMBER2_BENCH_VALIDATE_ONLY")) {
        const char *minimum = getenv("NUMBER2_BENCH_MIN_MS");
        bench_measurements_t observations;
        if (!bench_measure(run, &fixture, 3, minimum ? strtod(minimum, NULL) * .001 : .075, &observations))
            abort();
        double cpu[2], wall[2];
        for (unsigned engine = 0; engine < 2; ++engine) {
            unsigned cpu_flags, wall_flags;
            if (!bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) ||
                !bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags)) abort();
            for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
                printf("sample,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", names[selected], precision,
                    engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                    observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
            printf("median,%s,%zu,%u,%.12g,%.12g,%.6f\n", names[selected], precision, engine,
                    cpu[engine], wall[engine], cpu[0] / cpu[engine]);
        }
    }
    num2_destroy(&fixture.source);
    mpfr_clear(fixture.reference); mpfr_clear(expected); mpfr_free_cache();
    return 0;
}
