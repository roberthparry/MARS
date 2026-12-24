/**
 * @file bench_text.c
 * @brief Compare independently allocated decimal number2 text with equivalent GMP output lifetimes.
 *
 * Each timed conversion allocates and releases its C text. Numerical inputs and
 * byte-for-byte comparisons remain outside timing. Nine rotated samples retain
 * independent CPU/wall medians and scheduling counts without discarding losses.
 * GMP is a benchmark reference only, never part of the number2 conversion algorithm.
 * The optional --verify-fixtures lane checks the ordinary suite's native expectations without timing.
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
#include "integer_text_fixture.h"

static size_t checksum;
static double minimum_cpu_seconds = .003;

static void require(bool condition)
{
    if (!condition) {
        fputs("Text benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec time;
    require(clock_gettime(clock, &time) == 0);
    return time.tv_sec + time.tv_nsec * 1e-9;
}

static void run_number2(number2_t number, size_t repetitions)
{
    for (size_t i = 0; i < repetitions; ++i) {
        char *text = num2_to_c_string(number);
        require(text != NULL);
        checksum += (unsigned char)text[0];
        free(text);
    }
}

static void run_gmp(mpz_srcptr number, size_t capacity, size_t repetitions)
{
    for (size_t i = 0; i < repetitions; ++i) {
        char *text = malloc(capacity);
        require(text != NULL);
        mpz_get_str(text, 10, number);
        checksum += (unsigned char)text[0];
        free(text);
    }
}

static int compare(const void *a, const void *b)
{
    double left = *(const double *)a, right = *(const double *)b;
    return (left > right) - (left < right);
}

static void benchmark(size_t count, bool negative)
{
    uint64_t words[512], state = UINT64_C(0x167492ef328d);
    for (size_t i = 0; i < count; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        words[i] = state;
    }
    words[count - 1] |= UINT64_C(1) << 63;
    mpz_t reference;
    mpz_init(reference);
    mpz_import(reference, count, -1, sizeof(*words), 0, 0, words);
    if (negative)
        mpz_neg(reference, reference);
    size_t capacity = mpz_sizeinbase(reference, 10) + 3;
    char *expected = malloc(capacity);
    require(expected != NULL);
    mpz_get_str(expected, 10, reference);
    number2_t number = num2_new();
    require(num2_is_valid(number) && num2_set_words(&number, words, count, negative));
    char *text = num2_to_c_string(number);
    require(text && !strcmp(text, expected));
    char *native_expected = test_integer_decimal_text(words, count, negative);
    require(native_expected && !strcmp(native_expected, expected));
    free(native_expected);
    free(text);
    size_t repetitions[2] = {1, 1};
    double cpu[2][9], wall[2][9];
    for (size_t engine = 0; engine < 2; ++engine) {
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            if (!engine)
                run_number2(number, repetitions[engine]);
            else
                run_gmp(reference, capacity, repetitions[engine]);
            if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= minimum_cpu_seconds)
                break;
            repetitions[engine] *= 2;
        }
    }
    for (size_t sample = 0; sample < 9; ++sample) {
        for (size_t position = 0; position < 2; ++position) {
            size_t engine = (sample + position) % 2;
            struct rusage before, after;
            require(getrusage(RUSAGE_SELF, &before) == 0);
            double wall_start = seconds(CLOCK_MONOTONIC), cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            if (!engine)
                run_number2(number, repetitions[engine]);
            else
                run_gmp(reference, capacity, repetitions[engine]);
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start) / repetitions[engine];
            wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - wall_start) / repetitions[engine];
            require(getrusage(RUSAGE_SELF, &after) == 0);
            printf("sample\t%zu\t%d\t%zu\t%zu\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   count, negative, engine, sample, repetitions[engine], cpu[engine][sample], wall[engine][sample],
                   after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (size_t engine = 0; engine < 2; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare);
        qsort(wall[engine], 9, sizeof(double), compare);
    }
    printf("median\t%zu\t%d\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\n",
           count, negative, cpu[0][4], cpu[1][4], wall[0][4], wall[1][4],
           cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4]);
    text = num2_to_c_string(number);
    require(text && !strcmp(text, expected));
    free(text);
    free(expected);
    num2_destroy(&number);
    mpz_clear(reference);
}


/* This optional oracle lane certifies native ordinary-test expectations outside all timing. */
static void verify_fixture(const uint64_t *words, size_t count, bool negative)
{
    mpz_t integer;
    mpz_init(integer);
    mpz_import(integer, count, -1, sizeof(*words), 0, 0, words);
    if (negative)
        mpz_neg(integer, integer);
    char *expected = mpz_get_str(NULL, 10, integer);
    char *actual = test_integer_decimal_text(words, count, negative);
    require(expected && actual && !strcmp(actual, expected));
    free(expected);
    free(actual);
    mpz_clear(integer);
}

static void verify_fixtures(void)
{
    uint64_t words[4096] = {0}, state = UINT64_C(0x23510a129ef87);
    size_t verified = 0;
    for (size_t count = 1; count <= 128; ++count) {
        for (size_t trial = 0; trial < 12; ++trial) {
            for (size_t i = 0; i < count; ++i) {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                words[i] = state;
            }
            verify_fixture(words, count, trial & 1);
            ++verified;
        }
    }
    const size_t lengths[] = {33, 63, 64, 65, 127, 128, 129, 255, 256, 257, 511, 512, 513, 1023, 1024, 4096};
    for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i) {
        for (unsigned pattern = 0; pattern < 4; ++pattern) {
            for (size_t word = 0; word < lengths[i]; ++word)
                words[word] = pattern & 2 ? UINT64_MAX : 0;
            words[lengths[i] - 1] = pattern & 2 ? UINT64_MAX : 1;
            verify_fixture(words, lengths[i], pattern & 1);
            ++verified;
        }
    }
    memset(words, 0, sizeof(words));
    for (size_t bit = 0; bit < 256; ++bit) {
        words[bit / 64] = UINT64_C(1) << (bit % 64);
        verify_fixture(words, 8, false);
        verify_fixture(words, 8, true);
        words[bit / 64] = 0;
        verified += 2;
    }
    verify_fixture(NULL, 0, false);
    verify_fixture(NULL, 0, true);
    verify_fixture(words, 8, false);
    verify_fixture(words, 8, true);
    printf("Verified %zu native decimal fixtures against GMP; no timings collected\n", verified + 4);
}

/* Retain both signs across small primitive magnitudes and increasingly large integer output. */
int main(int argc, char **argv)
{
    require(argc <= 2);
    if (argc == 2 && !strcmp(argv[1], "--verify-fixtures")) {
        verify_fixtures();
        return 0;
    }
    const char *milliseconds = getenv("NUMBER2_BENCH_MIN_MS");
    if (milliseconds) {
        char *end;
        unsigned long duration = strtoul(milliseconds, &end, 10);
        require(*milliseconds && !*end && duration >= 1 && duration <= 1000);
        minimum_cpu_seconds = (double)duration / 1000;
    }
    printf("# GMP %s; nine alternating paired samples; calibration %.0f ms; no samples dropped\n",
           gmp_version, minimum_cpu_seconds * 1000);
    if (argc == 2) {
        char *end;
        unsigned long words = strtoul(argv[1], &end, 10);
        require(*argv[1] && !*end && words >= 1 && words <= 512);
        benchmark((size_t)words, false);
        benchmark((size_t)words, true);
        fprintf(stderr, "Consumed text checksum: %zu\n", checksum);
        return 0;
    }
    const size_t counts[] = {1, 2, 4, 16, 64, 128, 512};
    for (size_t i = 0; i < sizeof(counts) / sizeof(*counts); ++i) {
        benchmark(counts[i], false);
        benchmark(counts[i], true);
    }
    fprintf(stderr, "Consumed text checksum: %zu\n", checksum);
    return 0;
}
