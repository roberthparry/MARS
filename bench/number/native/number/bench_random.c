/**
 * @file bench_random.c
 * @brief Sequential owning construction and precision-sized random comparisons.
 *
 * Complete result lifetimes are timed at identical binary precision. Native and Number random
 * calls seed automatically; MPFR uses an explicitly initialised generator outside timing. Normal
 * sampling compares with mpfr_nrandom, with no invented Number counterpart. Raw CPU/wall samples
 * preserve these distinctions and include an additional reused-output MPFR engine.
 */
#include <math.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    size_t precision;
    unsigned operation;
    mpfr_t reused;
    gmp_randstate_t state;
} fixture_t;

static volatile uintptr_t sink;

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *fixture = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t result = fixture->operation == 2 ? num_rand_norm() :
                               fixture->operation ? num_rand() : num_new_with_prec_bits(fixture->precision);
            if (!num_is_valid(result))
                abort();
            sink ^= result.storage[0];
            num_destroy(&result);
        } else if (engine == 1) {
            legacy_number_t result = fixture->operation ? legacy_num_rand() : legacy_num_new_with_prec_bits(fixture->precision);
            if (!legacy_num_is_finite(result))
                abort();
            legacy_num_destroy(&result);
        } else {
            mpfr_t owned;
            mpfr_ptr result = fixture->reused;
            if (engine == 2) {
                mpfr_init2(owned, fixture->precision);
                result = owned;
            }
            if (fixture->operation == 2)
                mpfr_nrandom(result, fixture->state, MPFR_RNDN);
            else if (fixture->operation)
                mpfr_urandomb(result, fixture->state);
            else
                mpfr_set_zero(result, 1);
            if (!mpfr_number_p(result))
                abort();
            if (engine == 2)
                mpfr_clear(owned);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3)
        return 2;
    size_t precision = strtoul(argv[1], NULL, 10);
    unsigned operation = strtoul(argv[2], NULL, 10);
    if (operation > 2 || num_set_default_prec_bits(precision) || legacy_num_set_default_prec_bits(precision))
        return 2;
    fixture_t fixture = {.precision = precision, .operation = operation};
    mpfr_init2(fixture.reused, precision);
    gmp_randinit_mt(fixture.state);
    gmp_randseed_ui(fixture.state, 42);
    number_t native = operation == 2 ? num_rand_norm() :
                       operation ? num_rand() : num_new_with_prec_bits(precision);
    legacy_number_t established = operation == 2 ? legacy_num_new_with_prec_bits(precision) :
                           operation ? legacy_num_rand() : legacy_num_new_with_prec_bits(precision);
    if (!num_is_valid(native) || num_get_prec_bits(native) != precision ||
        !legacy_num_is_finite(established) || legacy_num_get_effective_prec_bits(established) != precision ||
        (operation != 2 && (!num_ge(native, NUM_ZERO) || !num_lt(native, NUM_ONE))))
        abort();
    if (!operation && (!num_is_zero(native) || !legacy_num_is_zero(established)))
        abort();
    num_destroy(&native);
    legacy_num_destroy(&established);
    const char *name = operation == 2 ? "rand_norm" : operation ? "rand" : "new_with_prec_bits";
    printf("# phase,warm\n");
    printf("# reference_kind,real,%s,%zu,MPFR-native\n", name, precision);
    printf("# randomness,automatic-native-xoshiro,automatic-Number-OS,manual-MPFR-MT\n");
    if (operation == 2)
        printf("# normal,Karney-integer-comparisons,Number-unavailable,owning-MPFR-nrandom,reused-MPFR-nrandom\n");
    const char *duration = getenv("NUMBER_BENCH_MIN_MS");
    double minimum = duration ? strtod(duration, NULL) * .001 : .02;
    bench_measurements_t observations;
    unsigned engines = operation == 2 ? 13 : 15;
    if (!bench_measure(run, &fixture, engines, minimum, &observations))
        abort();
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        for (unsigned engine = 0; engine < BENCH_MEASURE_ENGINES; ++engine) {
            if (!(engines & (1u << engine)))
                continue;
            printf("sample,real,%s,%zu,%u,%u,%zu,%.12g,%.12g\n", name, precision, engine, sample,
                   observations.repetitions[engine], observations.cpu[engine][sample],
                   observations.wall[engine][sample]);
        }
    double cpu[4];
    for (unsigned engine = 0; engine < 4; ++engine)
        cpu[engine] = engines & (1u << engine) ? bench_measure_median(observations.cpu[engine]) : NAN;
    printf("median,real,%s,%zu,%.12g,%.12g,%.12g,%.12g,%.6f,%.6f,%.6f\n",
           name, precision, cpu[0], cpu[1], cpu[2], cpu[3],
           cpu[0] / cpu[1], cpu[0] / cpu[2], cpu[0] / cpu[3]);
    gmp_randclear(fixture.state);
    mpfr_clear(fixture.reused);
    mpfr_free_cache();
    return 0;
}
