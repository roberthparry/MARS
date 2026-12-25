/**
 * @file bench_constants.c
 * @brief Repeated CPU/wall measurements of shared clones and owned constant snapshots.
 *
 * Number and Number use their public constant interfaces. The direct floating reference copies an
 * already calculated constant into a fresh same-precision result, including allocation and destruction.
 * Shared clones have no corresponding owning MPFR operation and are reported only between public APIs.
 * Every raw sample is retained; medians do not establish the broader numerical replacement gate.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <mpfr.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "legacy_number-t.h"
#include "number-t.h"

static volatile uintptr_t sink;

static double seconds(clockid_t clock)
{
    struct timespec now;
    if (clock_gettime(clock, &now))
        exit(2);
    return (double)now.tv_sec + (double)now.tv_nsec * 1e-9;
}

static int compare(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

typedef struct {
    const char *name;
    const number_t *native;
    const legacy_number_t *number;
    int (*reference)(mpfr_ptr, mpfr_rnd_t);
} constant_case_t;

static int e_reference(mpfr_ptr value, mpfr_rnd_t rounding)
{
    mpfr_set_ui(value, 1, rounding);
    return mpfr_exp(value, value, rounding);
}

static const constant_case_t cases[] = {
    {"pi", &NUM_PI, &LEGACY_NUM_PI, mpfr_const_pi},
    {"e", &NUM_E, &LEGACY_NUM_E, e_reference},
    {"ln2", &NUM_LN2, &LEGACY_NUM_LN2, mpfr_const_log2},
    {"euler", &NUM_EULER_MASCHERONI, &LEGACY_NUM_EULER_MASCHERONI, mpfr_const_euler},
    {"catalan", &NUM_CATALAN, &LEGACY_NUM_CATALAN, mpfr_const_catalan},
};

static void run(const constant_case_t *row, unsigned mode, unsigned engine, size_t p,
                size_t repetitions, mpfr_srcptr cached)
{
    for (size_t i = 0; i < repetitions; ++i) {
        if (!engine) {
            number_t value = mode ? num_const_prec(*row->native, p) : num_clone(*row->native);
            sink ^= value.storage[0];
            num_destroy(&value);
        } else if (engine == 1) {
            legacy_number_t value = mode ? legacy_num_const_prec(*row->number, p) : legacy_num_clone(*row->number);
            uintptr_t word;
            memcpy(&word, &value, sizeof(word));
            sink ^= word;
            legacy_num_destroy(&value);
        } else {
            mpfr_t value;
            mpfr_init2(value, p);
            mpfr_set(value, cached, MPFR_RNDN);
            sink ^= (uintptr_t)value->_mpfr_d;
            mpfr_clear(value);
        }
    }
}

int main(void)
{
    const size_t precisions[] = {53, 128, 512, 2048};
    puts("# engines: 0 Number public, 1 Number public, 2 direct MPFR cached owning copy");
    puts("# samples include creation/release; shared clones have no direct MPFR owning equivalent");
    for (size_t c = 0; c < sizeof(cases) / sizeof(*cases); ++c) {
        for (size_t j = 0; j < sizeof(precisions) / sizeof(*precisions); ++j) {
            size_t p = precisions[j];
            num_set_default_prec_bits(p);
            legacy_num_set_default_prec_bits(p);
            mpfr_t cached;
            mpfr_init2(cached, p + 64);
            double reference_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            cases[c].reference(cached, MPFR_RNDN);
            double reference_first = seconds(CLOCK_PROCESS_CPUTIME_ID) - reference_start;
            double native_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            number_t warm = num_const(*cases[c].native);
            double native_first = seconds(CLOCK_PROCESS_CPUTIME_ID) - native_start;
            legacy_number_t established = legacy_num_const_prec(*cases[c].number, p);
            if (!num_is_valid(warm) || num_get_prec_bits(warm) != p || legacy_num_get_prec_bits(established) != p)
                return 3;
            printf("first-materialisation,%s,%zu,%.12g,%.12g\n",
                   cases[c].name, p, native_first, reference_first);
            num_destroy(&warm);
            legacy_num_destroy(&established);
            for (unsigned mode = 0; mode < 2; ++mode) {
                unsigned engines = mode ? 3 : 2;
                size_t repetitions = mode ? 2000 : 200000;
                double cpu[3][9], wall[3][9];
                for (unsigned sample = 0; sample < 9; ++sample) {
                    for (unsigned offset = 0; offset < engines; ++offset) {
                        unsigned engine = (sample + offset) % engines;
                        double w = seconds(CLOCK_MONOTONIC), t = seconds(CLOCK_PROCESS_CPUTIME_ID);
                        run(cases + c, mode, engine, p, repetitions, cached);
                        cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - t) / repetitions;
                        wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - w) / repetitions;
                        printf("sample,%s,%s,%zu,%u,%u,%zu,%.12g,%.12g\n",
                               mode ? "snapshot" : "clone", cases[c].name, p, engine, sample,
                               repetitions, cpu[engine][sample], wall[engine][sample]);
                    }
                }
                for (unsigned engine = 0; engine < engines; ++engine) {
                    qsort(cpu[engine], 9, sizeof(double), compare);
                    qsort(wall[engine], 9, sizeof(double), compare);
                }
                printf("median,%s,%s,%zu,%.12g,%.12g,%.12g,%.8g,%.8g\n",
                       mode ? "snapshot" : "clone", cases[c].name, p, cpu[0][4], cpu[1][4],
                       mode ? cpu[2][4] : 0, cpu[0][4] / cpu[1][4], mode ? cpu[0][4] / cpu[2][4] : 0);
                fflush(stdout);
            }
            mpfr_clear(cached);
        }
    }
    return 0;
}
