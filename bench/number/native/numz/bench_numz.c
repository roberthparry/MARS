/**
 * @file bench_numz.c
 * @brief Paired, repeated GMP comparisons for each local integer implementation increment.
 *
 * Identical operands are created before timing; reusable destinations are warmed first.
 * Nine paired samples alternate execution order. Medians and sample ranges expose noise.
 * Aliased cases restore the operand inside both timed loops. No result is formatted in
 * the timed region, and every result is checked against GMP after timing.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"

typedef struct {
    const char *name;
    bool (*own)(const number2_t *, const number2_t *, number2_t *);
    void (*gmp)(mpz_ptr, mpz_srcptr, mpz_srcptr);
} operation_t;

static volatile uint64_t sink;

static void require(bool ok)
{
    if (!ok) {
        fputs("Benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static double seconds(void)
{
    struct timespec time;
    require(clock_gettime(CLOCK_MONOTONIC, &time) == 0);
    return (double)time.tv_sec + (double)time.tv_nsec * 1e-9;
}

static int compare_double(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static double time_own(const operation_t *op, number2_t *out, const number2_t *left,
                       const number2_t *right, size_t count, bool alias)
{
    double start = seconds();
    if (alias) {
        for (size_t i = 0; i < count; ++i) {
            require(num2_copy(out, left));
            require(op->own(out, right, out));
        }
    } else {
        for (size_t i = 0; i < count; ++i)
            require(op->own(left, right, out));
    }
    double elapsed = seconds() - start;
    sink ^= num2_word(out, 0);
    return elapsed * 1e9 / (double)count;
}

static double time_gmp(const operation_t *op, mpz_t out, const mpz_t left,
                       const mpz_t right, size_t count, bool alias)
{
    double start = seconds();
    if (alias) {
        for (size_t i = 0; i < count; ++i) {
            mpz_set(out, left);
            op->gmp(out, out, right);
        }
    } else {
        for (size_t i = 0; i < count; ++i)
            op->gmp(out, left, right);
    }
    double elapsed = seconds() - start;
    sink ^= mpz_get_ui(out);
    return elapsed * 1e9 / (double)count;
}

static void benchmark(const operation_t *op, size_t words, bool alias)
{
    uint64_t a[128], b[128];
    uint64_t state = 0x179ac355ce31bf;
    for (size_t i = 0; i < words; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        a[i] = state;
        b[i] = ~state ^ (state >> 11);
    }
    a[words - 1] |= (uint64_t)1 << 63;
    b[words - 1] |= (uint64_t)1 << 63;
    number2_t left_value = num2_new(), right_value = num2_new(), out_value = num2_new();
    number2_t *left = &left_value, *right = &right_value, *out = &out_value;
    require(num2_is_valid(left_value) && num2_is_valid(right_value) && num2_is_valid(out_value));
    require(left && right && out);
    require(num2_set_words(left, a, words, false));
    require(num2_set_words(right, b, words, false));
    mpz_t za, zb, zr;
    mpz_inits(za, zb, zr, NULL);
    mpz_import(za, words, -1, sizeof(*a), 0, 0, a);
    mpz_import(zb, words, -1, sizeof(*b), 0, 0, b);
    size_t count = 400000 / words + 2000;
    time_own(op, out, left, right, 100, alias);
    time_gmp(op, zr, za, zb, 100, alias);
    double own[9], gmp[9];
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
    size_t result_words = (mpz_sizeinbase(zr, 2) + 63) / 64;
    require(num2_word_count(out) == result_words);
    for (size_t i = 0; i < result_words; ++i)
        require(num2_word(out, i) == mpz_getlimbn(zr, (mp_size_t)i));
    qsort(own, 9, sizeof(*own), compare_double);
    qsort(gmp, 9, sizeof(*gmp), compare_double);
    printf("%s\t%zu\t%s\t%.6f\t%.6f\t%.9f\t%.6f\t%.6f\t%.6f\t%.6f\n",
           op->name, words * 64, alias ? "alias+copy" : "reuse", own[4], gmp[4], own[4] / gmp[4],
           own[0], own[8], gmp[0], gmp[8]);
    num2_destroy(left);
    num2_destroy(right);
    num2_destroy(out);
    mpz_clears(za, zb, zr, NULL);
}

int main(void)
{
    const operation_t operations[] = {{"add", num2_add_into, mpz_add}, {"mul", num2_mul_into, mpz_mul}};
    const size_t sizes[] = {1, 2, 4, 8, 16, 32, 64, 128};
    printf("# GMP %s; 9 paired samples; ns/op; ratio = number2 / GMP (lower is better)\n", gmp_version);
    puts("operation\tbits\tcase\tnumber2_ns\tgmp_ns\tratio\tours_min\tours_max\tgmp_min\tgmp_max");
    for (size_t op = 0; op < 2; ++op)
        for (size_t size = 0; size < sizeof(sizes) / sizeof(*sizes); ++size)
            for (size_t alias = 0; alias < 2; ++alias)
                benchmark(&operations[op], sizes[size], alias);
    return 0;
}
