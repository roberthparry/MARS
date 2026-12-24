/**
 * @file bench_integer_dual.c
 * @brief Retained original arithmetic grid with the current inputs-first number2 API.
 *
 * Identical operands are created before timing; reusable destinations are warmed first.
 * Nine paired samples alternate execution order, with batches calibrated towards at
 * least five milliseconds in the faster engine. Medians and ranges expose noise.
 * Aliased cases restore the operand inside both timed loops. No result is formatted in
 * the timed region, and every result is checked against GMP after timing. CPU-time
 * and wall-time medians are both reported without dropping interrupted samples.
 * Scheduling counts identify batches affected by descheduling. Regular and odd
 * grids retain the earlier inputs, signs, destination aliases and iteration limits.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#include "bench_numz_support.h"

typedef struct {
    const char *name;
    bool (*own)(const number2_t *, const number2_t *, number2_t *);
    void (*gmp)(mpz_ptr, mpz_srcptr, mpz_srcptr);
} operation_t;

typedef struct {
    double cpu_ns;
    double wall_ns;
    long voluntary;
    long involuntary;
} measurement_t;

typedef struct {
    double wall;
    double cpu;
    struct rusage usage;
} start_t;

static volatile uint64_t sink;

static void require(bool ok)
{
    if (!ok) {
        fputs("Benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec time;
    require(clock_gettime(clock, &time) == 0);
    return (double)time.tv_sec + (double)time.tv_nsec * 1e-9;
}

static start_t start_measurement(void)
{
    start_t start;
    require(getrusage(RUSAGE_SELF, &start.usage) == 0);
    start.wall = seconds(CLOCK_MONOTONIC);
    start.cpu = seconds(CLOCK_THREAD_CPUTIME_ID);
    return start;
}

static measurement_t finish_measurement(start_t start, size_t count)
{
    double cpu = seconds(CLOCK_THREAD_CPUTIME_ID);
    double wall = seconds(CLOCK_MONOTONIC);
    struct rusage usage;
    require(getrusage(RUSAGE_SELF, &usage) == 0);
    measurement_t result = {
        .cpu_ns = (cpu - start.cpu) * 1e9 / (double)count,
        .wall_ns = (wall - start.wall) * 1e9 / (double)count,
        .voluntary = usage.ru_nvcsw - start.usage.ru_nvcsw,
        .involuntary = usage.ru_nivcsw - start.usage.ru_nivcsw,
    };
    return result;
}

static int compare_double(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static measurement_t time_own(const operation_t *op, number2_t *out, const number2_t *left,
                       const number2_t *right, size_t count, size_t alias)
{
    start_t start = start_measurement();
    if (alias) {
        for (size_t i = 0; i < count; ++i) {
            require(num2_copy(out, alias == 1 ? left : right));
            require(op->own(alias == 1 ? out : left, alias == 1 ? right : out, out));
        }
    } else {
        for (size_t i = 0; i < count; ++i)
            require(op->own(left, right, out));
    }
    measurement_t elapsed = finish_measurement(start, count);
    sink ^= num2_word(out, 0);
    return elapsed;
}

static measurement_t time_gmp(const operation_t *op, mpz_t out, const mpz_t left,
                       const mpz_t right, size_t count, size_t alias)
{
    start_t start = start_measurement();
    if (alias) {
        for (size_t i = 0; i < count; ++i) {
            mpz_set(out, alias == 1 ? left : right);
            op->gmp(out, alias == 1 ? out : left, alias == 1 ? right : out);
        }
    } else {
        for (size_t i = 0; i < count; ++i)
            op->gmp(out, left, right);
    }
    measurement_t elapsed = finish_measurement(start, count);
    sink ^= mpz_get_ui(out);
    return elapsed;
}

static void benchmark(const operation_t *op, size_t words, size_t right_words, size_t signs, size_t alias)
{
    uint64_t a[128], b[128];
    uint64_t state = 0x179ac355ce31bf;
    size_t larger = words > right_words ? words : right_words;
    for (size_t i = 0; i < larger; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        a[i] = state;
        b[i] = ~state ^ (state >> 11);
    }
    a[words - 1] |= (uint64_t)1 << 63;
    b[right_words - 1] |= (uint64_t)1 << 63;
    number2_t left_value = bench_numz_new(), right_value = bench_numz_new(), out_value = bench_numz_new();
    number2_t *left = &left_value, *right = &right_value, *out = &out_value;
    require(num2_is_valid(left_value) && num2_is_valid(right_value) && num2_is_valid(out_value));
    require(left && right && out);
    require(num2_set_words(left, a, words, signs & 1));
    require(num2_set_words(right, b, right_words, signs & 2));
    mpz_t za, zb, zr;
    mpz_inits(za, zb, zr, NULL);
    mpz_import(za, words, -1, sizeof(*a), 0, 0, a);
    mpz_import(zb, right_words, -1, sizeof(*b), 0, 0, b);
    if (signs & 1)
        mpz_neg(za, za);
    if (signs & 2)
        mpz_neg(zb, zb);
    double own_warm = time_own(op, out, left, right, 1000, alias).cpu_ns;
    double gmp_warm = time_gmp(op, zr, za, zb, 1000, alias).cpu_ns;
    double faster = own_warm < gmp_warm ? own_warm : gmp_warm;
    require(faster > 0);
    size_t count = (size_t)(5000000.0 / faster) + 1;
    if (count < 2000)
        count = 2000;
    if (count > 5000000)
        count = 5000000;
    measurement_t own[9], gmp[9];
    for (size_t sample = 0; sample < 9; ++sample) {
        if (sample & 1) {
            gmp[sample] = time_gmp(op, zr, za, zb, count, alias);
            own[sample] = time_own(op, out, left, right, count, alias);
        } else {
            own[sample] = time_own(op, out, left, right, count, alias);
            gmp[sample] = time_gmp(op, zr, za, zb, count, alias);
        }
    }
    int order = mpz_cmp_d(zr, 0.0);
    require(num2_sign_of(out) == (order > 0) - (order < 0));
    size_t result_words = order ? (mpz_sizeinbase(zr, 2) + 63) / 64 : 0;
    require(num2_word_count(out) == result_words);
    for (size_t i = 0; i < result_words; ++i)
        require(num2_word(out, i) == mpz_getlimbn(zr, (mp_size_t)i));
    double own_cpu[9], gmp_cpu[9], own_wall[9], gmp_wall[9];
    long switches = 0;
    for (size_t sample = 0; sample < 9; ++sample) {
        own_cpu[sample] = own[sample].cpu_ns;
        gmp_cpu[sample] = gmp[sample].cpu_ns;
        own_wall[sample] = own[sample].wall_ns;
        gmp_wall[sample] = gmp[sample].wall_ns;
        switches += own[sample].voluntary + own[sample].involuntary;
        switches += gmp[sample].voluntary + gmp[sample].involuntary;
        printf("#sample\t%s\t%zu\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.6f\t%.6f\t%ld\t%ld\t%ld\t%ld\t%zu\n",
               op->name, words * 64, right_words * 64, signs, alias, sample,
               own_cpu[sample], gmp_cpu[sample], own_wall[sample], gmp_wall[sample],
               own[sample].voluntary, own[sample].involuntary, gmp[sample].voluntary,
               gmp[sample].involuntary, count);
    }
    qsort(own_cpu, 9, sizeof(*own_cpu), compare_double);
    qsort(gmp_cpu, 9, sizeof(*gmp_cpu), compare_double);
    qsort(own_wall, 9, sizeof(*own_wall), compare_double);
    qsort(gmp_wall, 9, sizeof(*gmp_wall), compare_double);
    printf("%s\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.9f\t%.6f\t%.6f\t%.9f\t%ld\n",
           op->name, words * 64, right_words * 64, signs, alias, own_cpu[4], gmp_cpu[4],
           own_cpu[4] / gmp_cpu[4], own_wall[4], gmp_wall[4], own_wall[4] / gmp_wall[4], switches);
    num2_destroy(left);
    num2_destroy(right);
    num2_destroy(out);
    mpz_clears(za, zb, zr, NULL);
}

static void benchmark_grid(const operation_t *operation, const size_t *sizes, size_t size_count)
{
    for (size_t size = 0; size < size_count; ++size) {
        size_t lengths[] = {sizes[size], sizes[size] > 1 ? sizes[size] / 2 : 1, 1};
        for (size_t shape = 0; shape < 3; ++shape) {
            if ((shape == 1 && lengths[1] == lengths[0]) || (shape == 2 && lengths[2] == lengths[1]))
                continue;
            for (size_t signs = 0; signs < 4; ++signs) {
                for (size_t alias = 0; alias < 3; ++alias) {
                    benchmark(operation, sizes[size], lengths[shape], signs, alias);
                    if (sizes[size] != lengths[shape])
                        benchmark(operation, lengths[shape], sizes[size], signs, alias);
                }
            }
        }
    }
}

int main(int argc, char **argv)
{
    require(bench_numz_setup());
    const operation_t operations[] = {
        {"add", num2_add_into, mpz_add},
        {"sub", num2_sub_into, mpz_sub},
        {"mul", num2_mul_into, mpz_mul},
    };
    size_t operation = 0;
    if (argc > 1) {
        for (; operation < sizeof(operations) / sizeof(*operations); ++operation)
            if (!strcmp(argv[1], operations[operation].name))
                break;
    }
    if (argc > 2 || operation == sizeof(operations) / sizeof(*operations)) {
        fputs("Usage: bench_integer [add|sub|mul]\n", stderr);
        return 1;
    }
    const size_t regular[] = {1, 2, 4, 8, 16, 32, 64, 128};
    const size_t odd[] = {3, 5, 7, 15, 17, 31, 33, 127};
    printf("# GMP %s; nine alternating paired samples; CPU and wall time retained; no samples dropped\n", gmp_version);
    puts("operation\tleft_bits\tright_bits\tsigns\talias\tours_cpu_ns\tgmp_cpu_ns\tcpu_ratio"
         "\tours_wall_ns\tgmp_wall_ns\twall_ratio\tswitches");
    benchmark_grid(&operations[operation], regular, sizeof(regular) / sizeof(*regular));
    benchmark_grid(&operations[operation], odd, sizeof(odd) / sizeof(*odd));
    return bench_numz_finish();
}
