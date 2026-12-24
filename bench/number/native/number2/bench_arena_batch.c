/**
 * @file bench_arena_batch.c
 * @brief Three-way paired timings for many live multiplication results sharing scratch.
 *
 * Ordinary number2 results, arena-backed results and GMP results use identical
 * inputs and output counts. Values are warmed before calibration and timing.
 * Nine samples rotate all three methods through each timing position, checking
 * every result independently against GMP afterwards. All CPU/wall samples and
 * scheduling counts are retained. This measures working-set reuse separately
 * from the existing single-result and alias grids; it does not replace them.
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
#define MARS_NUMZ_ARENA_INTERNAL_ACCESS
#include "numz_arena.h"

typedef struct {
    number2_t a, b;
    number2_t *ordinary, *shared;
    mpz_t za, zb, expected;
    mpz_t *gmp;
    number2_arena_t *arena;
    size_t count;
} fixture_t;

typedef struct {
    double cpu, wall;
    long switches;
} measurement_t;

static volatile uint64_t sink;

static void require(bool ok)
{
    if (!ok) {
        fputs("Arena batch correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec value;
    require(clock_gettime(clock, &value) == 0);
    return value.tv_sec + value.tv_nsec * 1e-9;
}

static measurement_t measure(fixture_t *f, size_t method, size_t passes)
{
    struct rusage before, after;
    require(getrusage(RUSAGE_SELF, &before) == 0);
    double wall = seconds(CLOCK_MONOTONIC), cpu = seconds(CLOCK_THREAD_CPUTIME_ID);
    if (method == 2) {
        for (size_t pass = 0; pass < passes; ++pass)
            for (size_t i = 0; i < f->count; ++i)
                mpz_mul(f->gmp[i], f->za, f->zb);
    } else {
        number2_t *out = method ? f->shared : f->ordinary;
        for (size_t pass = 0; pass < passes; ++pass)
            for (size_t i = 0; i < f->count; ++i)
                require(num2_mul_into(&f->a, &f->b, &out[i]));
    }
    cpu = seconds(CLOCK_THREAD_CPUTIME_ID) - cpu;
    wall = seconds(CLOCK_MONOTONIC) - wall;
    require(getrusage(RUSAGE_SELF, &after) == 0);
    sink ^= method == 2 ? mpz_get_ui(f->gmp[f->count - 1])
                       : num2_word(method ? &f->shared[f->count - 1] : &f->ordinary[f->count - 1], 0);
    double operations = (double)passes * f->count;
    return (measurement_t){cpu * 1e9 / operations, wall * 1e9 / operations,
        after.ru_nvcsw - before.ru_nvcsw + after.ru_nivcsw - before.ru_nivcsw};
}

static void check_number(const number2_t *value, mpz_srcptr expected)
{
    int sign = mpz_sgn(expected);
    size_t count = sign ? (mpz_sizeinbase(expected, 2) + 63) / 64 : 0;
    require(num2_sign_of(value) == sign && num2_word_count(value) == count);
    for (size_t i = 0; i < count; ++i)
        require(num2_word(value, i) == mpz_getlimbn(expected, (mp_size_t)i));
}

static void check_results(const fixture_t *f)
{
    for (size_t i = 0; i < f->count; ++i) {
        check_number(&f->ordinary[i], f->expected);
        check_number(&f->shared[i], f->expected);
        require(mpz_cmp(f->gmp[i], f->expected) == 0);
    }
}

static int compare(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static void benchmark(size_t n, size_t m, size_t count)
{
    require(n && n <= 129 && m && m <= n && count && count <= 4096);
    fixture_t f = {.count = count};
    f.a = num2_new();
    f.b = num2_new();
    f.arena = num2_arena_new();
    f.ordinary = calloc(count, sizeof(*f.ordinary));
    f.shared = calloc(count, sizeof(*f.shared));
    f.gmp = calloc(count, sizeof(*f.gmp));
    require(num2_is_valid(f.a) && num2_is_valid(f.b) && f.arena && f.ordinary && f.shared && f.gmp);
    uint64_t a[129], b[129], state = UINT64_C(0x179ac355ce31bf);
    for (size_t i = 0; i < n; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        a[i] = state;
        b[i] = ~state ^ (state >> 11);
    }
    a[n - 1] |= UINT64_C(1) << 63;
    b[m - 1] |= UINT64_C(1) << 63;
    require(num2_set_words(&f.a, a, n, false) && num2_set_words(&f.b, b, m, true));
    mpz_inits(f.za, f.zb, f.expected, NULL);
    mpz_import(f.za, n, -1, sizeof(*a), 0, 0, a);
    mpz_import(f.zb, m, -1, sizeof(*b), 0, 0, b);
    mpz_neg(f.zb, f.zb);
    mpz_mul(f.expected, f.za, f.zb);
    for (size_t i = 0; i < count; ++i) {
        f.ordinary[i] = num2_new();
        f.shared[i] = num2_new_with_arena(f.arena);
        mpz_init(f.gmp[i]);
        require(num2_is_valid(f.ordinary[i]) && num2_is_valid(f.shared[i]));
    }
    for (size_t method = 0; method < 3; ++method)
        (void)measure(&f, method, 1);
    check_results(&f);
    double faster = 0;
    for (size_t method = 0; method < 3; ++method) {
        double cpu = measure(&f, method, 1).cpu;
        require(cpu > 0);
        if (!method || cpu < faster)
            faster = cpu;
    }
    size_t passes = (size_t)(5000000.0 / (faster * count)) + 1;
    if (passes > 10000)
        passes = 10000;
    double cpu[3][9], wall[3][9];
    long switches = 0;
    for (size_t sample = 0; sample < 9; ++sample) {
        measurement_t samples[3];
        for (size_t position = 0; position < 3; ++position) {
            size_t order = ((sample / 3) & 1) ? 2 - position : position;
            size_t method = (sample + order) % 3;
            samples[method] = measure(&f, method, passes);
            cpu[method][sample] = samples[method].cpu;
            wall[method][sample] = samples[method].wall;
            switches += samples[method].switches;
        }
        check_results(&f);
        printf("#sample\tarena_batch\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f\t%.6f"
               "\t%ld\t%ld\t%ld\t%zu\n", n, m, count, sample,
               samples[0].cpu, samples[1].cpu, samples[2].cpu,
               samples[0].wall, samples[1].wall, samples[2].wall,
               samples[0].switches, samples[1].switches, samples[2].switches, passes);
    }
    for (size_t method = 0; method < 3; ++method) {
        qsort(cpu[method], 9, sizeof(cpu[method][0]), compare);
        qsort(wall[method], 9, sizeof(wall[method][0]), compare);
    }
    size_t ordinary_words = 0, shared_words = 0;
    for (size_t i = 0; i < count; ++i) {
        ordinary_words += numz_value_capacity_words(&f.ordinary[i]);
        shared_words += numz_value_capacity_words(&f.shared[i]);
    }
    printf("# storage\t%zu\t%zu\t%zu\tordinary=%zu\tarena_values=%zu\tarena_scratch=%zu\n",
           n, m, count, ordinary_words * sizeof(uint64_t), shared_words * sizeof(uint64_t),
           num2_arena_capacity(f.arena));
    printf("arena_batch\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.6f\t%.9f\t%.9f\t%.9f\t%.6f\t%.6f\t%.6f"
           "\t%.9f\t%.9f\t%.9f\t%ld\n", n, m, count,
           cpu[0][4], cpu[1][4], cpu[2][4], cpu[1][4] / cpu[0][4], cpu[1][4] / cpu[2][4], cpu[0][4] / cpu[2][4],
           wall[0][4], wall[1][4], wall[2][4], wall[1][4] / wall[0][4], wall[1][4] / wall[2][4],
           wall[0][4] / wall[2][4], switches);
    for (size_t i = 0; i < count; ++i) {
        num2_destroy(&f.ordinary[i]);
        num2_destroy(&f.shared[i]);
        mpz_clear(f.gmp[i]);
    }
    numz_arena_view_t view;
    require(numz_arena_inspect(f.arena, &view) && !view.live_words && view.references == 1);
    num2_arena_free(f.arena);
    num2_destroy(&f.a);
    num2_destroy(&f.b);
    free(f.ordinary);
    free(f.shared);
    free(f.gmp);
    mpz_clears(f.za, f.zb, f.expected, NULL);
}

static size_t argument(const char *text, size_t maximum)
{
    char *end;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);
    require(*text && *text != '-' && !*end && !errno && value && value <= maximum);
    return (size_t)value;
}

/* Compare identical persistent-result batches with three balanced timing orders. */
int main(int argc, char **argv)
{
    require(argc == 1 || argc == 4);
    printf("# GMP %s; nine rotating three-way paired samples; all CPU/wall data retained\n", gmp_version);
    puts("operation\tleft_words\tright_words\tresults\tordinary_cpu\tarena_cpu\tgmp_cpu\tarena/ordinary"
         "\tarena/gmp\tordinary/gmp\tordinary_wall\tarena_wall\tgmp_wall\tarena/ordinary_wall"
         "\tarena/gmp_wall\tordinary/gmp_wall\tswitches");
    if (argc == 4) {
        benchmark(argument(argv[1], 129), argument(argv[2], 129), argument(argv[3], 4096));
    } else {
        const size_t shapes[][3] = {
            { 16,  16,   32},
            { 32,  32,  256},
            { 64,  32,   32},
            { 64,  32,  256},
            { 64,  32, 1024},
            { 64,  32, 4096},
            {129,  64, 1024},
            {128, 128, 1024}
        };
        for (size_t i = 0; i < sizeof(shapes) / sizeof(*shapes); ++i)
            benchmark(shapes[i][0], shapes[i][1], shapes[i][2]);
    }
    return 0;
}
