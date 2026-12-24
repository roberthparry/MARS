/**
 * @file bench_grid_product.c
 * @brief Sequential diagnostic throughput for the shared exact fixed-grid product kernel.
 *
 * Prepared bounded word pairs remove fixture generation from measurement. All nine raw CPU/wall
 * samples are retained. This kernel-only diagnostic complements complete owning mathematical gates;
 * it is not a substitute for those gates and does not time a reference numerical implementation.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    unsigned __int128 left[32], right[32];
    uint64_t wide_left[32][3], wide_right[32][3];
    bool wide;
} fixture_t;

static volatile uintptr_t sink;

static void measure(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    (void)engine;
    unsigned __int128 accumulator = 0;
    for (size_t index = 0; index < repetitions; ++index) {
        if (fixture->wide) {
            uint64_t result[3];
            if (!numf_grid_product_160(result, fixture->wide_left[index & 31], fixture->wide_right[index & 31]))
                abort();
            accumulator ^= ((unsigned __int128)result[2] << 64) | (result[1] ^ result[0]);
        } else
            accumulator ^= numf_grid_product_126(fixture->left[index & 31], fixture->right[index & 31]);
    }
    sink ^= (uintptr_t)accumulator;
}

int main(int argc, char **argv)
{
    fixture_t fixture = {.wide = argc == 2 && strtoul(argv[1], NULL, 10) == 160};
    if (argc > 2 || (argc == 2 && !fixture.wide))
        return 2;
    for (unsigned index = 0; index < 32; ++index) {
        uint64_t low = UINT64_C(0xd73a790e42ba931f) * (index + 1);
        uint64_t high = (UINT64_C(0xaf6b7d281459ad11) * (index + 3)) >> 2;
        fixture.left[index] = (unsigned __int128)high << 64 | low;
        fixture.right[index] = (unsigned __int128)(high ^ UINT64_C(0x1111111111111111)) << 64 | ~low;
        for (unsigned word = 0; word < 3; ++word) {
            fixture.wide_left[index][word] = low * (2 * word + 1);
            fixture.wide_right[index][word] = high * (word + 1);
        }
        fixture.wide_left[index][2] &= UINT64_C(0xffffffff);
        fixture.wide_right[index][2] &= UINT64_C(0xffffffff);
    }
    bench_measurements_t observations;
    if (!bench_measure(measure, &fixture, 1, .1, &observations))
        return 1;
    for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
        printf("sample,%u,%zu,%.12g,%.12g\n", sample, observations.repetitions[0],
                observations.cpu[0][sample], observations.wall[0][sample]);
    printf("median,%.12g\n", bench_measure_median(observations.cpu[0]));
    return 0;
}
