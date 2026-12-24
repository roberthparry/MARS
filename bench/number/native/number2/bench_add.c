/**
 * @file bench_add.c
 * @brief Broader paired GMP addition comparisons across signs, lengths and aliases.
 *
 * Identical operands are created before timing; reusable destinations are warmed first.
 * Nine paired samples alternate execution order, with batches calibrated towards at
 * least five milliseconds in the faster engine. Medians and ranges expose noise.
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
                       const number2_t *right, size_t count, size_t alias)
{
    double start = seconds();
    if (alias) {
        for (size_t i = 0; i < count; ++i) {
            require(num2_copy(out, alias == 1 ? left : right));
            require(op->own(alias == 1 ? out : left, alias == 1 ? right : out, out));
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
                       const mpz_t right, size_t count, size_t alias)
{
    double start = seconds();
    if (alias) {
        for (size_t i = 0; i < count; ++i) {
            mpz_set(out, alias == 1 ? left : right);
            op->gmp(out, alias == 1 ? out : left, alias == 1 ? right : out);
        }
    } else {
        for (size_t i = 0; i < count; ++i)
            op->gmp(out, left, right);
    }
    double elapsed = seconds() - start;
    sink ^= mpz_get_ui(out);
    return elapsed * 1e9 / (double)count;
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
    number2_t left_value = num2_new(), right_value = num2_new(), out_value = num2_new();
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
    double own_warm = time_own(op, out, left, right, 1000, alias);
    double gmp_warm = time_gmp(op, zr, za, zb, 1000, alias);
    double faster = own_warm < gmp_warm ? own_warm : gmp_warm;
    require(faster > 0);
    size_t count = (size_t)(5000000.0 / faster) + 1;
    if (count < 2000)
        count = 2000;
    if (count > 5000000)
        count = 5000000;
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
    size_t result_words = order ? (mpz_sizeinbase(zr, 2) + 63) / 64 : 0;
    require(num2_word_count(out) == result_words);
    for (size_t i = 0; i < result_words; ++i)
        require(num2_word(out, i) == mpz_getlimbn(zr, (mp_size_t)i));
    for (size_t sample = 0; sample < 9; ++sample)
        printf("#sample\t%zu\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.9f\t%zu\n",
               words * 64, right_words * 64, signs, alias, sample, own[sample], gmp[sample],
               own[sample] / gmp[sample], count);
    qsort(own, 9, sizeof(*own), compare_double);
    qsort(gmp, 9, sizeof(*gmp), compare_double);
    printf("%s\t%zu\t%zu\t%zu\t%zu\t%.6f\t%.6f\t%.9f\t%.6f\t%.6f\t%.6f\t%.6f\n",
           op->name, words * 64, right_words * 64, signs, alias, own[4], gmp[4], own[4] / gmp[4],
           own[0], own[8], gmp[0], gmp[8]);
    num2_destroy(left);
    num2_destroy(right);
    num2_destroy(out);
    mpz_clears(za, zb, zr, NULL);
}

int main(void)
{
    const operation_t operation = {"add", num2_add_into, mpz_add};
    const size_t sizes[] = {1, 2, 4, 8, 16, 32, 64, 128};
    printf("# GMP %s; 9 paired samples; target >=5 ms per faster-engine sample; ratio = number2 / GMP\n", gmp_version);
    puts("operation\tleft_bits\tright_bits\tsigns\talias\tnumber2_ns\tgmp_ns\tratio\tours_min\tours_max\tgmp_min\tgmp_max");
    for (size_t size = 0; size < sizeof(sizes) / sizeof(*sizes); ++size) {
        size_t lengths[] = {sizes[size], sizes[size] > 1 ? sizes[size] / 2 : 1, 1};
        for (size_t shape = 0; shape < 3; ++shape) {
            if ((shape == 1 && lengths[1] == lengths[0]) || (shape == 2 && lengths[2] == lengths[1]))
                continue;
            for (size_t signs = 0; signs < 4; ++signs) {
                for (size_t alias = 0; alias < 3; ++alias) {
                    benchmark(&operation, sizes[size], lengths[shape], signs, alias);
                    if (sizes[size] != lengths[shape])
                        benchmark(&operation, lengths[shape], sizes[size], signs, alias);
                }
            }
        }
    }
    return 0;
}
