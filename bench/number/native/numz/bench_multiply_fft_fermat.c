/**
 * @file bench_multiply_fft_fermat.c
 * @brief Paired exact-transform, recursive and reference timings with independent complete-product checks.
 *
 * Reused disjoint buffers isolate the multiplication kernels. Nine rotating
 * CPU/wall samples retain context-switch counts for the candidate, installed reference and retained recursive path.
 * The transform is forced only in this developer benchmark; ordinary dispatch remains independently timed.
 * Imported independent integers check all three engines before and after timing. These timings do not replace the
 * fresh-result public API benchmarks or change their performance requirements.
 */
#include <errno.h>
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#define MARS_NUMZ_MULTIPLY_INTERNAL_ACCESS
#include "numz_multiply.h"

#define MARS_NUMZ_MULTIPLY_FFT_FERMAT_INTERNAL_ACCESS
#include "numz_multiply_fft_fermat.h"

static size_t checksum;
static uint64_t *left_words, *right_words, *product_words, *workspace;
static bool square;
static unsigned split_log2;

static void require(bool ok)
{
    if (!ok) {
        fputs("Product benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec time;
    require(clock_gettime(clock, &time) == 0);
    return time.tv_sec + time.tv_nsec * 1e-9;
}

static int compare(const void *first, const void *second)
{
    double a = *(const double *)first, b = *(const double *)second;
    return (a > b) - (a < b);
}

static void run(unsigned engine, unsigned long n, size_t repeats)
{
    for (size_t i = 0; i < repeats; ++i) {
        if (engine == 2) {
            if (square)
                numz_multiply_square(product_words, left_words, n, workspace);
            else
                numz_multiply_words(product_words, left_words, n, right_words, n, workspace);
        } else if (engine == 1) {
            if (square)
                mpn_sqr(product_words, left_words, n);
            else
                mpn_mul_n(product_words, left_words, right_words, n);
        } else {
            require(numz_multiply_fft_fermat_split(product_words, left_words, n, square ? left_words : right_words,
                                                   n, split_log2, workspace) != SIZE_MAX);
        }
        checksum ^= product_words[n];
    }
}

static void verify(unsigned long n, mpz_srcptr expected)
{
    for (unsigned engine = 0; engine < 3; ++engine) {
        run(engine, n, 1);
        for (size_t i = 0; i < 2 * n; ++i)
            require(product_words[i] == mpz_getlimbn(expected, i));
    }
}

static void measure(unsigned long n)
{
    require(n && n <= SIZE_MAX / 64);
    size_t scratch = numz_multiply_workspace_words(n, n), square_scratch = numz_square_workspace_words(n);
    if (square_scratch > scratch)
        scratch = square_scratch;
    size_t fft_scratch = numz_multiply_fft_fermat_split_workspace_words(n, n, split_log2);
    require(fft_scratch != SIZE_MAX);
    if (fft_scratch > scratch)
        scratch = fft_scratch;
    require(scratch != SIZE_MAX && scratch < SIZE_MAX / sizeof(uint64_t) - 4 * n);
    uint64_t *storage = calloc(4 * n + scratch + 1, sizeof(*storage));
    require(storage != NULL);
    left_words = storage;
    right_words = storage + n;
    product_words = storage + 2 * n;
    workspace = storage + 4 * n;
    uint64_t state = UINT64_C(0x7e194d536a809fb3);
    for (size_t i = 0; i < 2 * n; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        storage[i] = state;
    }
    left_words[n - 1] |= 1;
    right_words[n - 1] |= 1;
    mpz_t left, right, expected;
    mpz_inits(left, right, expected, NULL);
    mpz_import(left, n, -1, sizeof(uint64_t), 0, 0, left_words);
    mpz_import(right, n, -1, sizeof(uint64_t), 0, 0, right_words);
    mpz_mul(expected, left, square ? left : right);
    verify(n, expected);
    size_t repeats[3] = {1, 1, 1};
    for (unsigned engine = 0; engine < 3; ++engine) {
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(engine, n, repeats[engine]);
            if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= .01)
                break;
            repeats[engine] *= 2;
        }
    }
    double cpu[3][9], wall[3][9];
    for (unsigned sample = 0; sample < 9; ++sample) {
        for (unsigned position = 0; position < 3; ++position) {
            unsigned engine = (sample + position) % 3;
            struct rusage before, after;
            require(getrusage(RUSAGE_SELF, &before) == 0);
            double wall_start = seconds(CLOCK_MONOTONIC), cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(engine, n, repeats[engine]);
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start) / repeats[engine];
            wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - wall_start) / repeats[engine];
            require(getrusage(RUSAGE_SELF, &after) == 0);
            printf("sample\t%s\t%lu\t%u\t%u\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   square ? "square" : "multiply", n, engine, sample, repeats[engine], cpu[engine][sample], wall[engine][sample],
                   after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (unsigned engine = 0; engine < 3; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare);
        qsort(wall[engine], 9, sizeof(double), compare);
    }
    printf("median\t%s\t%lu\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\n",
           square ? "square" : "multiply", n, cpu[0][4], cpu[1][4], wall[0][4], wall[1][4],
           cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4]);
    printf("comparison\t%s\t%lu\t%.12g\t%.12g\t%.9g\t%.9g\t%.9g\t%.9g\n",
           square ? "square" : "multiply", n, cpu[0][4], cpu[2][4],
           cpu[0][4] / cpu[2][4], wall[0][4] / wall[2][4],
           cpu[0][4] / cpu[1][4], cpu[2][4] / cpu[1][4]);
    verify(n, expected);
    mpz_clears(left, right, expected, NULL);
    free(storage);
}

/* Preserve complete default boundaries while allowing focused developer selections. */
int main(int argc, char **argv)
{
    int first = 1;
    if (argc > 2 && strcmp(argv[1], "--split") == 0) {
        char *end;
        errno = 0;
        unsigned long requested = strtoul(argv[2], &end, 10);
        require(!errno && *argv[2] && !*end && requested >= 2 && requested <= 12);
        split_log2 = (unsigned)requested;
        first = 3;
    }
    static const unsigned long indices[] = {8, 15, 16, 32, 64, 128, 256, 384, 512, 768, 1024, 2048, 4096, 8192};
    if (argc == first) {
        for (size_t i = 0; i < sizeof(indices) / sizeof(*indices); ++i)
            for (unsigned operation = 0; operation < 2; ++operation) {
                square = operation != 0;
                measure(indices[i]);
            }
    } else {
        for (int i = first; i < argc; ++i) {
            char *end;
            unsigned long n = strtoul(argv[i], &end, 10);
            require(*argv[i] && !*end && *argv[i] != '-');
            for (unsigned operation = 0; operation < 2; ++operation) {
                square = operation != 0;
                measure(n);
            }
        }
    }
    fprintf(stderr, "Consumed product checksum: %zu\n", checksum);
    return 0;
}
