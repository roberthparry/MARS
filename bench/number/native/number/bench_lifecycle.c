/**
 * @file bench_lifecycle.c
 * @brief Compare a fresh result's complete lifetime with GMP and the existing number API.
 *
 * This complements the reusable-destination benchmark: every timed operation creates
 * and releases its result, as legacy_num_add()/legacy_num_mul() do. Input conversion and correctness
 * checks remain outside the timer. The reference stores its control object on the caller's
 * stack; Number returns its owning handle by value, retaining primitive storage inline
 * and allocating wide results independently. Both result construction and destruction are timed.
 * Optional operation/bit-width arguments isolate allocator boundaries. NUMBER_BENCH_REPEAT_SCALE
 * lengthens the original batches without changing inputs, engine order or the nine raw observations.
 */
#include <errno.h>
#include <gmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core_internal.h"

typedef struct {
    const char *name;
    number_t (*own)(const number_t, const number_t);
    void (*gmp)(mpz_ptr, mpz_srcptr, mpz_srcptr);
    legacy_number_t (*mars)(legacy_number_t, legacy_number_t);
} operation_t;

static size_t repeat_scale = 1;

static void require(bool ok)
{
    if (!ok) {
        fputs("Lifecycle benchmark failed its correctness/allocation check\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec time;
    require(clock_gettime(clock, &time) == 0);
    return (double)time.tv_sec + (double)time.tv_nsec * 1e-9;
}

static int compare_double(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static void benchmark(const operation_t *op, size_t words)
{
    uint64_t a[128], b[128];
    uint64_t state = 0x1916bc73e29da4;
    for (size_t i = 0; i < words; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        a[i] = state;
        b[i] = state ^ (state >> 11);
    }
    a[words - 1] |= (uint64_t)1 << 63;
    b[words - 1] |= (uint64_t)1 << 63;
    mpz_t za, zb, zr;
    mpz_inits(za, zb, zr, NULL);
    mpz_import(za, words, -1, sizeof(*a), 0, 0, a);
    mpz_import(zb, words, -1, sizeof(*b), 0, 0, b);
    op->gmp(zr, za, zb);
    char *left_text = mpz_get_str(NULL, 10, za);
    char *right_text = mpz_get_str(NULL, 10, zb);
    char *expected_text = mpz_get_str(NULL, 10, zr);
    legacy_number_t ma = legacy_num_create_from_string(left_text);
    legacy_number_t mb = legacy_num_create_from_string(right_text);
    legacy_number_t want = legacy_num_create_from_string(expected_text);
    free(left_text);
    free(right_text);
    free(expected_text);
    legacy_number_t actual = op->mars(ma, mb);
    require(legacy_num_is_exact(actual) && legacy_num_cmp(actual, want) == 0);
    legacy_num_destroy(&actual);
    number_t left_value = num_new(), right_value = num_new();
    number_t check_value = {0};
    number_t *left = &left_value, *right = &right_value, *check = &check_value;
    require(num_is_valid(left_value) && num_is_valid(right_value));
    require(left && right && check);
    require(num_set_words(left, a, words, false));
    require(num_set_words(right, b, words, false));
    check_value = op->own(*left, *right);
    require(num_is_valid(check_value));
    require(num_sign(check_value) == mpz_sgn(zr));
    require(num_word_count(check) == (mpz_sizeinbase(zr, 2) + 63) / 64);
    for (size_t i = 0; i < num_word_count(check); ++i)
        require(num_word(check, i) == mpz_getlimbn(zr, (mp_size_t)i));
    double timings[3][9], cpu[3][9];
    long voluntary[3][9], involuntary[3][9];
    size_t count = 100000 / words + 1000;
    require(count <= SIZE_MAX / repeat_scale);
    count *= repeat_scale;
    for (size_t sample = 0; sample < 9; ++sample) {
        for (size_t phase = 0; phase < 3; ++phase) {
            size_t engine = (phase + sample) % 3;
            struct rusage before, after;
            require(getrusage(RUSAGE_SELF, &before) == 0);
            double cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            double start = seconds(CLOCK_MONOTONIC);
            if (engine == 0) {
                for (size_t i = 0; i < count; ++i) {
                    number_t result = op->own(*left, *right);
                    require(num_is_valid(result));
                    num_destroy(&result);
                }
            } else if (engine == 1) {
                for (size_t i = 0; i < count; ++i) {
                    mpz_t result;
                    mpz_init(result);
                    op->gmp(result, za, zb);
                    mpz_clear(result);
                }
            } else {
                for (size_t i = 0; i < count; ++i) {
                    legacy_number_t result = op->mars(ma, mb);
                    legacy_num_destroy(&result);
                }
            }
            timings[engine][sample] = (seconds(CLOCK_MONOTONIC) - start) * 1e9 / (double)count;
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start) * 1e9 / (double)count;
            require(getrusage(RUSAGE_SELF, &after) == 0);
            voluntary[engine][sample] = after.ru_nvcsw - before.ru_nvcsw;
            involuntary[engine][sample] = after.ru_nivcsw - before.ru_nivcsw;
        }
    }
    for (size_t sample = 0; sample < 9; ++sample)
        for (size_t engine = 0; engine < 3; ++engine)
            printf("#lifecycle_sample\t%s\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%ld\t%ld\n",
                   op->name, words * 64, sample, engine, count, cpu[engine][sample], timings[engine][sample],
                   voluntary[engine][sample], involuntary[engine][sample]);
    for (size_t engine = 0; engine < 3; ++engine) {
        qsort(timings[engine], 9, sizeof(double), compare_double);
        qsort(cpu[engine], 9, sizeof(double), compare_double);
    }
    printf("%s\t%zu\t%.6f\t%.6f\t%.6f\t%.9f\t%.9f\t%.6f\t%.6f\t%.6f\t%.9f\t%.9f\n",
           op->name, words * 64, cpu[0][4], cpu[1][4], cpu[2][4], cpu[0][4] / cpu[1][4], cpu[0][4] / cpu[2][4],
           timings[0][4], timings[1][4], timings[2][4],
           timings[0][4] / timings[1][4], timings[0][4] / timings[2][4]);
    num_destroy(left);
    num_destroy(right);
    num_destroy(check);
    legacy_num_destroy(&ma);
    legacy_num_destroy(&mb);
    legacy_num_destroy(&want);
    mpz_clears(za, zb, zr, NULL);
}

/* Retain the original grid and allow longer, explicitly selected boundary confirmations. */
int main(int argc, char **argv)
{
    if (argc > 3)
        return 2;
    size_t chosen_words = 0;
    if (argc == 3) {
        char *end;
        errno = 0;
        unsigned long bits = strtoul(argv[2], &end, 10);
        if (errno || !*argv[2] || *end || bits < 64 || bits > 8192 || bits % 64)
            return 2;
        chosen_words = bits / 64;
    }
    const char *scale = getenv("NUMBER_BENCH_REPEAT_SCALE");
    if (scale) {
        char *end;
        errno = 0;
        unsigned long multiplier = strtoul(scale, &end, 10);
        if (errno || !*scale || *end || !multiplier || multiplier > 1024)
            return 2;
        repeat_scale = multiplier;
    }
    require(legacy_num_set_default_prec_bits(32768) == 0);
    const operation_t operations[] = {
        {"add", num_add, mpz_add, legacy_num_add},
        {"sub", num_sub, mpz_sub, legacy_num_sub},
        {"mul", num_mul, mpz_mul, legacy_num_mul},
        {"gcd", num_gcd, mpz_gcd, legacy_num_gcd}
    };
    const size_t sizes[] = {1, 2, 4, 8, 16, 32, 64, 128};
    printf("# Fresh result including creation/destruction; GMP %s; nine rotated samples\n", gmp_version);
    puts("# Raw engines: 0=number public API, 1=GMP, 2=production number; creation and destruction included");
    puts("operation\tbits\tnumber_cpu\tgmp_cpu\tnumber_cpu\tcpu2/gmp\tcpu2/number"
         "\tnumber_wall\tgmp_wall\tnumber_wall\twall2/gmp\twall2/number");
    bool selected = false;
    for (size_t op = 0; op < sizeof(operations) / sizeof(*operations); ++op) {
        if (argc > 1 && strcmp(argv[1], operations[op].name))
            continue;
        selected = true;
        if (chosen_words)
            benchmark(&operations[op], chosen_words);
        else
            for (size_t size = 0; size < sizeof(sizes) / sizeof(*sizes); ++size)
                benchmark(&operations[op], sizes[size]);
    }
    return selected ? 0 : 2;
}
