/**
 * @file bench_integer.c
 * @brief Paired integer timings retaining CPU time, wall time and scheduling evidence.
 *
 * Identical operands are created before timing; reusable destinations are warmed first.
 * Nine paired samples alternate execution order, with default batches calibrated towards at
 * least five milliseconds in the faster engine. Medians and ranges expose noise.
 * Aliased cases restore the operand inside both timed loops. No result is formatted in
 * the timed region, and every result is checked against GMP after timing. CPU-time
 * and wall-time medians are both reported without dropping interrupted samples.
 * Scheduling counts identify batches affected by descheduling. Regular and odd
 * grids retain the earlier inputs, signs, destination aliases and iteration limits.
 * Optional normalisation and narrow-operand grids add low top words and every
 * two-word-multiplier length from two through seventeen without replacing cases.
 * The separate narrow-long grid checks every length from eighteen through thirty-three
 * and larger loop/copy boundaries, retaining both operand orders and top-word patterns.
 * Transition cases include the 129-word boundary with an explicit fixture-capacity
 * check. Squaring passes the same object twice, including exact output/input aliasing;
 * it is measured separately from products of distinct operands.
 * A focused shape screen retains both operand orders, signs, aliases and top-word
 * patterns for a specified size pair; it supplements rather than replaces the grids.
 * A single-case selector and NUMBER2_BENCH_MIN_MS permit longer outlier controls
 * without altering the original grids, nine samples or iteration limits.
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

enum { OP_ADD, OP_SUB, OP_MUL, OP_GCD, OP_SQUARE, OP_DOUBLE, OP_CANCEL, OP_COUNT };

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
static bool low_top;
static double minimum_cpu_ns = 5000000.0;

static bool square_own(const number2_t *left, const number2_t *right, number2_t *output)
{
    (void)right;
    return num2_mul_into(left, left, output);
}

static void square_gmp(mpz_ptr output, mpz_srcptr left, mpz_srcptr right)
{
    (void)right;
    mpz_mul(output, left, left);
}

static bool double_own(const number2_t *left, const number2_t *right, number2_t *output)
{
    (void)right;
    return num2_add_into(left, left, output);
}

static void double_gmp(mpz_ptr output, mpz_srcptr left, mpz_srcptr right)
{
    (void)right;
    mpz_add(output, left, left);
}

static bool cancel_own(const number2_t *left, const number2_t *right, number2_t *output)
{
    (void)right;
    return num2_sub_into(left, left, output);
}

static void cancel_gmp(mpz_ptr output, mpz_srcptr left, mpz_srcptr right)
{
    (void)right;
    mpz_sub(output, left, left);
}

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
    uint64_t a[129], b[129];
    uint64_t state = 0x179ac355ce31bf;
    size_t larger = words > right_words ? words : right_words;
    require(larger <= sizeof(a) / sizeof(*a));
    for (size_t i = 0; i < larger; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        a[i] = state;
        b[i] = ~state ^ (state >> 11);
    }
    a[words - 1] |= (uint64_t)1 << 63;
    b[right_words - 1] |= (uint64_t)1 << 63;
    if (low_top)
        a[words - 1] = b[right_words - 1] = 1;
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
    size_t count = (size_t)(minimum_cpu_ns / faster) + 1;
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

static unsigned long argument_in_range(const char *text, unsigned long minimum, unsigned long maximum)
{
    char *end;
    unsigned long value = strtoul(text, &end, 10);
    require(*text && !*end && value >= minimum && value <= maximum);
    return value;
}

/* Preserve every default grid and offer explicit, independently checked controls for timing outliers. */
int main(int argc, char **argv)
{
    require(bench_numz_setup());
    const char *milliseconds = getenv("NUMBER2_BENCH_MIN_MS");
    if (milliseconds)
        minimum_cpu_ns = (double)argument_in_range(milliseconds, 1, 1000) * 1000000.0;
    const operation_t operations[OP_COUNT] = {
        [OP_ADD]    = {"add",    num2_add_into, mpz_add},
        [OP_SUB]    = {"sub",    num2_sub_into, mpz_sub},
        [OP_MUL]    = {"mul",    num2_mul_into, mpz_mul},
        [OP_GCD]    = {"gcd",    num2_gcd_into, mpz_gcd},
        [OP_SQUARE] = {"square", square_own,  square_gmp},
        [OP_DOUBLE] = {"double", double_own,  double_gmp},
        [OP_CANCEL] = {"cancel", cancel_own,  cancel_gmp},
    };
    size_t operation = 0;
    if (argc > 1) {
        for (; operation < sizeof(operations) / sizeof(*operations); ++operation)
            if (!strcmp(argv[1], operations[operation].name))
                break;
    }
    bool normalisation = argc == 3 && !strcmp(argv[2], "normalisation");
    bool narrow = argc == 3 && !strcmp(argv[2], "narrow");
    bool narrow_long = argc == 3 && !strcmp(argv[2], "narrow-long");
    bool transitions = argc == 3 && !strcmp(argv[2], "transitions");
    bool self = operation == OP_SQUARE || operation == OP_DOUBLE || operation == OP_CANCEL;
    bool square_short = argc == 3 && self && !strcmp(argv[2], "short");
    bool shape = argc == 5 && !strcmp(argv[2], "shape");
    bool single = argc == 8 && !strcmp(argv[2], "case");
    if ((argc > 3 && !shape && !single) || (argc == 3 && self && !square_short) ||
        (argc == 3 && !normalisation && !narrow && !narrow_long && !transitions && !square_short) ||
        operation == sizeof(operations) / sizeof(*operations)) {
        fputs("Usage: bench_integer [add|sub|mul|gcd] [normalisation|narrow|narrow-long|transitions], "
              "or square|double|cancel [short], or OP shape LEFT_WORDS RIGHT_WORDS, "
              "or OP case LEFT_WORDS RIGHT_WORDS SIGNS ALIAS LOW_TOP\n", stderr);
        return 1;
    }
    const size_t regular[] = {1, 2, 4, 8, 16, 32, 64, 128};
    const size_t odd[] = {3, 5, 7, 15, 17, 31, 33, 127};
    printf("# GMP %s; nine alternating paired samples; CPU and wall time retained; no samples dropped\n", gmp_version);
    puts("operation\tleft_bits\tright_bits\tsigns\talias\tours_cpu_ns\tgmp_cpu_ns\tcpu_ratio"
         "\tours_wall_ns\tgmp_wall_ns\twall_ratio\tswitches");
    if (single) {
        size_t left = argument_in_range(argv[3], 1, 129), right = argument_in_range(argv[4], 1, 129);
        size_t signs = argument_in_range(argv[5], 0, self ? 1 : 3);
        size_t alias = argument_in_range(argv[6], 0, self ? 1 : 2);
        low_top = argument_in_range(argv[7], 0, 1) != 0;
        require(!self || left == right);
        printf("# normalisation-pattern=%s; target-cpu-ms=%.0f\n",
               low_top ? "low-top" : "dense-top", minimum_cpu_ns / 1000000.0);
        benchmark(&operations[operation], left, right, signs, alias);
        return bench_numz_finish();
    }
    if (shape) {
        char *left_end, *right_end;
        unsigned long left = strtoul(argv[3], &left_end, 10);
        unsigned long right = strtoul(argv[4], &right_end, 10);
        require(*argv[3] && !*left_end && left && left <= 129);
        require(*argv[4] && !*right_end && right && right <= 129);
        require(!self || left == right);
        for (size_t pattern = 0; pattern < 2; ++pattern) {
            low_top = pattern != 0;
            printf("# normalisation-pattern=%s\n", low_top ? "low-top" : "dense-top");
            for (size_t signs = 0; signs < (self ? 2 : 4); ++signs)
                for (size_t alias = 0; alias < (self ? 2 : 3); ++alias) {
                    benchmark(&operations[operation], left, right, signs, alias);
                    if (left != right)
                        benchmark(&operations[operation], right, left, signs, alias);
                }
        }
        return bench_numz_finish();
    }
    if (self) {
        const size_t lengths[] = {1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 23, 24,
                                   25, 31, 32, 33, 63, 64, 65, 95, 96, 97, 127, 128, 129};
        for (size_t pattern = 0; pattern < 2; ++pattern) {
            low_top = pattern != 0;
            printf("# normalisation-pattern=%s\n", low_top ? "low-top" : "dense-top");
            size_t cases = square_short ? 33 : sizeof(lengths) / sizeof(*lengths);
            for (size_t i = 0; i < cases; ++i)
                for (size_t sign = 0; sign < 2; ++sign)
                    for (size_t alias = 0; alias < 2; ++alias)
                        benchmark(&operations[operation], square_short ? i + 1 : lengths[i],
                                    square_short ? i + 1 : lengths[i], sign, alias);
        }
        return bench_numz_finish();
    }
    if (normalisation || narrow || narrow_long || transitions) {
        const size_t shapes[][2] = {
            {1, 1}, {2, 1}, {1, 2}, {2, 2}, {3, 3}, {2, 4}, {4, 2}, {4, 1},
            {1, 4}, {3, 1}, {1, 3}, {5, 2}, {2, 5}, {7, 3}, {3, 7}
        };
        for (size_t pattern = 0; pattern < 2; ++pattern) {
            low_top = pattern != 0;
            printf("# normalisation-pattern=%s\n", low_top ? "low-top" : "dense-top");
            if (transitions) {
                const size_t boundaries[][2] = {
                    {5, 5}, {7, 4}, {8, 4}, {9, 4}, {8, 8}, {9, 9},
                    {95, 47}, {96, 48}, {97, 48}, {127, 63}, {128, 64}, {129, 64}
                };
                for (size_t shape = 0; shape < sizeof(boundaries) / sizeof(*boundaries); ++shape)
                    for (size_t signs = 0; signs < 4; ++signs)
                        for (size_t alias = 0; alias < 3; ++alias) {
                            size_t left = boundaries[shape][0], right = boundaries[shape][1];
                            benchmark(&operations[operation], left, right, signs, alias);
                            if (left != right)
                                benchmark(&operations[operation], right, left, signs, alias);
                        }
                continue;
            }
            if (narrow_long) {
                const size_t lengths[] = {18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33,
                                           47, 48, 49, 63, 64, 65, 127, 128};
                for (size_t i = 0; i < sizeof(lengths) / sizeof(*lengths); ++i)
                    for (size_t signs = 0; signs < 4; ++signs)
                        for (size_t alias = 0; alias < 3; ++alias) {
                            benchmark(&operations[operation], lengths[i], 2, signs, alias);
                            benchmark(&operations[operation], 2, lengths[i], signs, alias);
                        }
                continue;
            }
            if (narrow) {
                for (size_t words = 2; words <= 17; ++words)
                    for (size_t signs = 0; signs < 4; ++signs)
                        for (size_t alias = 0; alias < 3; ++alias) {
                            benchmark(&operations[operation], words, 2, signs, alias);
                            if (words != 2)
                                benchmark(&operations[operation], 2, words, signs, alias);
                        }
                continue;
            }
            for (size_t shape = 0; shape < sizeof(shapes) / sizeof(*shapes); ++shape)
                for (size_t signs = 0; signs < 4; ++signs)
                    for (size_t alias = 0; alias < 3; ++alias)
                        benchmark(&operations[operation], shapes[shape][0], shapes[shape][1], signs, alias);
        }
        return bench_numz_finish();
    }
    benchmark_grid(&operations[operation], regular, sizeof(regular) / sizeof(*regular));
    benchmark_grid(&operations[operation], odd, sizeof(odd) / sizeof(*odd));
    return bench_numz_finish();
}
