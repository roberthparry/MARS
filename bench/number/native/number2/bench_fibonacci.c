/**
 * @file bench_fibonacci.c
 * @brief Paired owning Fibonacci timings across index, parity and concrete-storage boundaries.
 *
 * Every engine constructs and releases a fresh exact result. Nine alternately
 * ordered process-CPU and monotonic-wall samples retain scheduling counters.
 * Independent reference words are checked before and after timing. Selection
 * arguments restrict developer measurements without replacing any default case.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"

static size_t checksum;

static void require(bool ok)
{
    if (!ok) {
        fputs("Fibonacci benchmark correctness/allocation failure\n", stderr);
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

static void verify(unsigned long n, mpz_srcptr expected)
{
    number2_t result = num2_fibonacci(n);
    require(num2_is_valid(result) && num2_is_exact(result) && num2_is_integer(result));
    require(num2_sign(result) == mpz_sgn(expected) && num2_word_count(&result) == mpz_size(expected));
    for (size_t i = 0; i < mpz_size(expected); ++i)
        require(num2_word(&result, i) == mpz_getlimbn(expected, (mp_size_t)i));
    num2_destroy(&result);
}

static void run(unsigned engine, unsigned long n, size_t repeats)
{
    if (!engine) {
        for (size_t i = 0; i < repeats; ++i) {
            number2_t result = num2_fibonacci(n);
            require(num2_is_valid(result));
            checksum += (size_t)num2_sign(result);
            num2_destroy(&result);
        }
    } else {
        for (size_t i = 0; i < repeats; ++i) {
            mpz_t result;
            mpz_init(result);
            mpz_fib_ui(result, n);
            checksum += (size_t)mpz_sgn(result);
            mpz_clear(result);
        }
    }
}

static void measure(unsigned long n)
{
    mpz_t expected;
    mpz_init(expected);
    mpz_fib_ui(expected, n);
    verify(n, expected);
    size_t repeats[2] = {1, 1};
    for (unsigned engine = 0; engine < 2; ++engine) {
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(engine, n, repeats[engine]);
            if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= .01)
                break;
            repeats[engine] *= 2;
        }
    }
    double cpu[2][9], wall[2][9];
    for (unsigned sample = 0; sample < 9; ++sample) {
        for (unsigned position = 0; position < 2; ++position) {
            unsigned engine = (sample + position) % 2;
            struct rusage before, after;
            require(getrusage(RUSAGE_SELF, &before) == 0);
            double wall_start = seconds(CLOCK_MONOTONIC), cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(engine, n, repeats[engine]);
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start) / repeats[engine];
            wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - wall_start) / repeats[engine];
            require(getrusage(RUSAGE_SELF, &after) == 0);
            printf("sample\tfibonacci\t%lu\t%u\t%u\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   n, engine, sample, repeats[engine], cpu[engine][sample], wall[engine][sample],
                   after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (unsigned engine = 0; engine < 2; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare);
        qsort(wall[engine], 9, sizeof(double), compare);
    }
    printf("median\tfibonacci\t%lu\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\n",
           n, cpu[0][4], cpu[1][4], wall[0][4], wall[1][4], cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4]);
    verify(n, expected);
    mpz_clear(expected);
}

/* Preserve parity neighbours and native/heap boundaries independently of the four family cases. */
int main(int argc, char **argv)
{
    static const unsigned long indices[] = {
        0, 1, 2, 46, 47, 92, 93, 94, 95, 127, 128, 129, 184, 185, 186, 187, 188,
        255, 256, 257, 370, 371, 372, 373, 511, 512, 513, 1023, 1024, 1025,
        2047, 2048, 2049, 4095, 4096, 4097, 8191, 8192, 8193,
        16383, 16384, 16385, 65535, 65536, 65537, 131071, 131072, 131073, 1000000,
    };
    if (argc == 1) {
        for (size_t i = 0; i < sizeof(indices) / sizeof(*indices); ++i)
            measure(indices[i]);
    } else {
        for (int i = 1; i < argc; ++i) {
            char *end;
            unsigned long n = strtoul(argv[i], &end, 10);
            require(*argv[i] && !*end && *argv[i] != '-');
            measure(n);
        }
    }
    fprintf(stderr, "Consumed Fibonacci checksum: %zu\n", checksum);
    return 0;
}
