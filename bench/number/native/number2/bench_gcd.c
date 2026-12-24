/**
 * @file bench_gcd.c
 * @brief Paired owning GCD timings across recursive boundaries and difficult quotient sequences.
 *
 * Both engines create and release fresh results. Deterministic random pairs,
 * neighbouring Fibonacci values, shared factors and unequal lengths supplement
 * the existing reusable-destination benchmark. Nine alternating samples preserve
 * CPU time, wall time and scheduling counters, with independent exact checks.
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
static uint64_t state;

static void require(bool ok)
{
    if (!ok) {
        fputs("GCD benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static uint64_t random_word(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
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

static void verify(number2_t left, number2_t right, mpz_srcptr expected)
{
    number2_t result = num2_gcd(left, right);
    require(num2_is_valid(result) && num2_sign(result) == mpz_sgn(expected));
    require(num2_word_count(&result) == mpz_size(expected));
    for (size_t i = 0; i < mpz_size(expected); ++i)
        require(num2_word(&result, i) == mpz_getlimbn(expected, (mp_size_t)i));
    num2_destroy(&result);
}

static void run(unsigned engine, number2_t left, number2_t right, mpz_srcptr a, mpz_srcptr b, size_t repeats)
{
    if (!engine) {
        for (size_t i = 0; i < repeats; ++i) {
            number2_t result = num2_gcd(left, right);
            require(num2_is_valid(result));
            checksum += (size_t)num2_sign(result);
            num2_destroy(&result);
        }
    } else {
        for (size_t i = 0; i < repeats; ++i) {
            mpz_t result;
            mpz_init(result);
            mpz_gcd(result, a, b);
            checksum += (size_t)mpz_sgn(result);
            mpz_clear(result);
        }
    }
}

static void measure(size_t words, unsigned shape)
{
    state = UINT64_C(0xbe214709cf681da3) + words;
    uint64_t *buffer = malloc(2 * words * sizeof(*buffer));
    require(buffer != NULL);
    for (size_t i = 0; i < 2 * words; ++i)
        buffer[i] = random_word();
    buffer[words - 1] |= UINT64_C(1) << 63;
    buffer[2 * words - 1] |= UINT64_C(1) << 63;
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    mpz_import(a, words, -1, sizeof(*buffer), 0, 0, buffer);
    mpz_import(b, words, -1, sizeof(*buffer), 0, 0, buffer + words);
    if (shape == 1)
        mpz_fib2_ui(a, b, (unsigned long)(words * 92));
    if (shape == 2) {
        mpz_mul_2exp(a, a, (mp_bitcnt_t)(words * 8));
        mpz_mul_2exp(b, b, (mp_bitcnt_t)(words * 8));
        mpz_mul_ui(a, a, 65537);
        mpz_mul_ui(b, b, 65537);
    }
    if (shape == 3)
        mpz_fdiv_q_2exp(b, b, (mp_bitcnt_t)(words * 32));
    free(buffer);
    size_t capacity = (mpz_size(a) > mpz_size(b) ? mpz_size(a) : mpz_size(b)) + 1;
    buffer = malloc(capacity * sizeof(*buffer));
    require(buffer != NULL);
    number2_t left = num2_new(), right = num2_new();
    size_t count;
    mpz_export(buffer, &count, -1, sizeof(*buffer), 0, 0, a);
    require(num2_set_words(&left, buffer, count, false));
    mpz_export(buffer, &count, -1, sizeof(*buffer), 0, 0, b);
    require(num2_set_words(&right, buffer, count, false));
    free(buffer);
    mpz_gcd(expected, a, b);
    verify(left, right, expected);
    size_t repeats[2] = {1, 1};
    for (unsigned engine = 0; engine < 2; ++engine) {
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            run(engine, left, right, a, b, repeats[engine]);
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
            run(engine, left, right, a, b, repeats[engine]);
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start) / repeats[engine];
            wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - wall_start) / repeats[engine];
            require(getrusage(RUSAGE_SELF, &after) == 0);
            printf("sample\tgcd%u\t%zu\t%u\t%u\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   shape, words, engine, sample, repeats[engine], cpu[engine][sample], wall[engine][sample],
                   after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (unsigned engine = 0; engine < 2; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare);
        qsort(wall[engine], 9, sizeof(double), compare);
    }
    printf("median\tgcd%u\t%zu\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\n",
           shape, words, cpu[0][4], cpu[1][4], wall[0][4], wall[1][4], cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4]);
    verify(left, right, expected);
    num2_destroy(&left);
    num2_destroy(&right);
    mpz_clears(a, b, expected, NULL);
}

/* Shapes: random, neighbouring Fibonacci, shared factor, and half-length divisor. */
int main(int argc, char **argv)
{
    const size_t widths[] = {1, 2, 4, 8, 32, 64, 128, 255, 256, 257, 512, 1024, 2048, 4096};
    for (unsigned shape = 0; shape < 4; ++shape) {
        if (argc == 1) {
            for (size_t i = 0; i < sizeof(widths) / sizeof(*widths); ++i)
                measure(widths[i], shape);
        } else {
            for (int i = 1; i < argc; ++i) {
                char *end;
                unsigned long n = strtoul(argv[i], &end, 10);
                require(*argv[i] && !*end && *argv[i] != '-' && n >= 1 && n <= 16384);
                measure(n, shape);
            }
        }
    }
    fprintf(stderr, "Consumed GCD checksum: %zu\n", checksum);
    return 0;
}
