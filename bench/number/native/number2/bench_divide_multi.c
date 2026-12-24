/**
 * @file bench_divide_multi.c
 * @brief Paired public quotient/remainder timings for general multiword divisors.
 *
 * Both engines consume identical public values and produce both results. Seven
 * legal output/input alias arrangements restore exactly the overwritten inputs
 * inside each engine's timed loop. Allocation is warmed before nine alternating
 * CPU/wall samples; all samples and scheduling counts are retained. Independent
 * GMP expectations check both answers outside the timed intervals. The default
 * grid starts with two-word operands. Explicit operand lengths select another
 * complete grid with four divisor patterns and two dividend patterns. This
 * separate driver preserves the frozen word-divisor benchmark unchanged.
 */
#include <errno.h>
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#include "bench_numz_support.h"

typedef struct {
    number2_t values[6];
    number2_t *own[6];
    mpz_t gmp[6];
    size_t a, b, q, r;
    bool restore_a, restore_b;
} fixture_t;

typedef struct {
    double cpu, wall;
    long switches;
} measurement_t;

static volatile uint64_t sink;

static void require(bool ok)
{
    if (!ok) {
        fputs("Division benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec value;
    require(clock_gettime(clock, &value) == 0);
    return value.tv_sec + value.tv_nsec * 1e-9;
}

static measurement_t measure(fixture_t *f, bool own, size_t iterations)
{
    struct rusage before, after;
    require(getrusage(RUSAGE_SELF, &before) == 0);
    double wall = seconds(CLOCK_MONOTONIC), cpu = seconds(CLOCK_THREAD_CPUTIME_ID);
    if (own) {
        for (size_t i = 0; i < iterations; ++i) {
            if (f->restore_a)
                require(num2_copy(f->own[2], f->own[0]));
            if (f->restore_b)
                require(num2_copy(f->own[3], f->own[1]));
            require(num2_divmod_into(f->own[f->a], f->own[f->b], f->own[f->q], f->own[f->r]));
        }
    } else {
        for (size_t i = 0; i < iterations; ++i) {
            if (f->restore_a)
                mpz_set(f->gmp[2], f->gmp[0]);
            if (f->restore_b)
                mpz_set(f->gmp[3], f->gmp[1]);
            mpz_tdiv_qr(f->gmp[f->q], f->gmp[f->r], f->gmp[f->a], f->gmp[f->b]);
        }
    }
    cpu = seconds(CLOCK_THREAD_CPUTIME_ID) - cpu;
    wall = seconds(CLOCK_MONOTONIC) - wall;
    require(getrusage(RUSAGE_SELF, &after) == 0);
    sink ^= own ? num2_word(f->own[f->q], 0) ^ num2_word(f->own[f->r], 0)
                : mpz_get_ui(f->gmp[f->q]) ^ mpz_get_ui(f->gmp[f->r]);
    measurement_t result = {cpu * 1e9 / iterations, wall * 1e9 / iterations,
        after.ru_nvcsw - before.ru_nvcsw + after.ru_nivcsw - before.ru_nivcsw};
    return result;
}

static void check(const number2_t *value, mpz_srcptr expected)
{
    int sign = mpz_sgn(expected);
    size_t count = sign ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
    require(num2_sign_of(value) == sign && num2_word_count(value) == count);
    for (size_t i = 0; i < count; ++i)
        require(num2_word(value, i) == mpz_getlimbn(expected, (mp_size_t)i));
}

static int compare(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static void benchmark(size_t count, size_t divisor_count, size_t signs, size_t alias, size_t pattern)
{
    static const size_t q_slots[] = {4, 2, 3, 4, 4, 2, 3};
    static const size_t r_slots[] = {5, 5, 5, 2, 3, 3, 2};
    uint64_t words[257], divisor[257], seed = UINT64_C(0x179ac355ce31bf);
    require(count >= 2 && count <= sizeof(words) / sizeof(*words) && divisor_count >= 2 && divisor_count <= count);
    fixture_t f = {.q = q_slots[alias], .r = r_slots[alias]};
    f.restore_a = f.q == 2 || f.r == 2;
    f.restore_b = f.q == 3 || f.r == 3;
    f.a = f.restore_a ? 2 : 0;
    f.b = f.restore_b ? 3 : 1;
    require(f.q != f.r);
    for (size_t i = 0; i < 6; ++i) {
        f.values[i] = bench_numz_new();
        f.own[i] = &f.values[i];
        require(num2_is_valid(f.values[i]));
        mpz_init(f.gmp[i]);
    }
    for (size_t i = 0; i < count; ++i) {
        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;
        words[i] = seed;
    }
    words[count - 1] = pattern & 1 ? 1 : words[count - 1] | (UINT64_C(1) << 63);
    for (size_t i = 0; i < divisor_count; ++i) {
        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;
        divisor[i] = seed;
    }
    size_t kind = pattern / 2;
    divisor[divisor_count - 1] = kind == 1 ? 1 : divisor[divisor_count - 1] | (UINT64_C(1) << 63);
    if (kind >= 2) {
        for (size_t i = 0; i < divisor_count; ++i)
            divisor[i] = kind == 2 ? UINT64_MAX : 0;
        if (kind == 3)
            divisor[divisor_count - 1] = 1;
    }
    require(num2_set_words(f.own[0], words, count, signs & 1));
    require(num2_set_words(f.own[1], divisor, divisor_count, signs & 2));
    mpz_import(f.gmp[0], count, -1, sizeof(*words), 0, 0, words);
    mpz_import(f.gmp[1], divisor_count, -1, sizeof(*divisor), 0, 0, divisor);
    if (signs & 1)
        mpz_neg(f.gmp[0], f.gmp[0]);
    if (signs & 2)
        mpz_neg(f.gmp[1], f.gmp[1]);
    mpz_t q, r;
    mpz_inits(q, r, NULL);
    mpz_tdiv_qr(q, r, f.gmp[0], f.gmp[1]);
    double own_warm = measure(&f, true, 1000).cpu;
    check(f.own[f.q], q);
    check(f.own[f.r], r);
    double gmp_warm = measure(&f, false, 1000).cpu;
    require(mpz_cmp(f.gmp[f.q], q) == 0 && mpz_cmp(f.gmp[f.r], r) == 0);
    double faster = own_warm < gmp_warm ? own_warm : gmp_warm;
    require(faster > 0);
    size_t iterations = (size_t)(5000000.0 / faster) + 1;
    if (iterations < 2000)
        iterations = 2000;
    if (iterations > 5000000)
        iterations = 5000000;
    double own_cpu[9], gmp_cpu[9], own_wall[9], gmp_wall[9];
    long switches = 0;
    for (size_t sample = 0; sample < 9; ++sample) {
        measurement_t own, gmp;
        if (sample & 1) {
            gmp = measure(&f, false, iterations);
            own = measure(&f, true, iterations);
        } else {
            own = measure(&f, true, iterations);
            gmp = measure(&f, false, iterations);
        }
        check(f.own[f.q], q);
        check(f.own[f.r], r);
        require(mpz_cmp(f.gmp[f.q], q) == 0 && mpz_cmp(f.gmp[f.r], r) == 0);
        own_cpu[sample] = own.cpu;
        gmp_cpu[sample] = gmp.cpu;
        own_wall[sample] = own.wall;
        gmp_wall[sample] = gmp.wall;
        switches += own.switches + gmp.switches;
        printf("#sample\tdiv_multi\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.6f\t%.6f"
               "\t%ld\t%ld\t%zu\n", count, divisor_count, signs, alias, pattern, sample,
               own.cpu, gmp.cpu, own.wall, gmp.wall, own.switches, gmp.switches, iterations);
    }
    qsort(own_cpu, 9, sizeof(*own_cpu), compare);
    qsort(gmp_cpu, 9, sizeof(*gmp_cpu), compare);
    qsort(own_wall, 9, sizeof(*own_wall), compare);
    qsort(gmp_wall, 9, sizeof(*gmp_wall), compare);
    printf("div_multi\t%zu\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.9f\t%.6f\t%.6f\t%.9f\t%ld\n",
           count, divisor_count, signs, alias, pattern,
           own_cpu[4], gmp_cpu[4], own_cpu[4] / gmp_cpu[4],
           own_wall[4], gmp_wall[4], own_wall[4] / gmp_wall[4], switches);
    mpz_clears(q, r, NULL);
    for (size_t i = 0; i < 6; ++i) {
        num2_destroy(f.own[i]);
        mpz_clear(f.gmp[i]);
    }
}

static uint64_t argument(const char *text, uint64_t maximum)
{
    char *end;
    errno = 0;
    unsigned long long value = strtoull(text, &end, 0);
    require(*text && *text != '-' && !*end && !errno && value <= maximum);
    return (uint64_t)value;
}

int main(int argc, char **argv)
{
    require(bench_numz_setup());
    size_t count = 2, divisor_count = 2;
    if (argc == 3 || argc == 6) {
        count = (size_t)argument(argv[1], 257);
        divisor_count = (size_t)argument(argv[2], 257);
        require(count >= divisor_count && divisor_count >= 2);
    } else {
        require(argc == 1);
    }
    printf("# GMP %s; 9 alternating paired CPU/wall samples; all retained; both signed division results\n", gmp_version);
    puts("operation\tleft_words\tright_words\tsigns\talias\tpattern\tours_cpu\tgmp_cpu\tcpu_ratio"
         "\tours_wall\tgmp_wall\twall_ratio\tswitches");
    if (argc == 6) {
        benchmark(count, divisor_count, (size_t)argument(argv[3], 3), (size_t)argument(argv[4], 6),
                    (size_t)argument(argv[5], 7));
        return bench_numz_finish();
    }
    for (size_t pattern = 0; pattern < 8; ++pattern)
        for (size_t signs = 0; signs < 4; ++signs)
            for (size_t alias = 0; alias < 7; ++alias)
                benchmark(count, divisor_count, signs, alias, pattern);
    return bench_numz_finish();
}
