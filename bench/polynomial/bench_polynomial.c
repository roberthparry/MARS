/**
 * @file bench_polynomial.c
 * @brief End-to-end polynomial consumer timings.
 *
 * Measures equation solving and exact series recognition, including construction and destruction. Seven sequential
 * samples report their median and range. The same executable can be linked before and after kernel migrations.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "number-t.h"
#include "expression-t.h"
#include "equation-t.h"

static double seconds(void)
{
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return value.tv_sec + value.tv_nsec * 1e-9;
}

static int compare(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static bool run(size_t workload, long iterations)
{
    const char *sources[] = {"x^4+x+1=0", "x^6+x+1=0", "1+4+9+...+100", "1+3+8+...+63"};
    for (long i = 0; i < iterations; ++i) {
        if (workload < 2) {
            equation_t *equation = equ_from_string(sources[workload]);
            equation_solutions_t *solutions = equation ? equ_derive_solutions(equation) : NULL;
            bool ok = solutions && equ_solutions_count(solutions) > 0;
            equ_solutions_free(solutions);
            equ_free(equation);
            if (!ok)
                return false;
        } else {
            expr_t *expression = expr_from_string(sources[workload], NULL);
            number_t value = expression ? expr_eval(expression) : NUM_NAN;
            bool ok = num_is_finite(value);
            num_destroy(&value);
            expr_free(expression);
            if (!ok)
                return false;
        }
    }
    return true;
}

int main(int argc, char **argv)
{
    bool check = argc == 2 && !strcmp(argv[1], "--check");
    long iterations = 10;
    if (argc == 2 && !check) {
        char *end = NULL;
        iterations = strtol(argv[1], &end, 10);
        if (!end || *end || iterations < 1 || iterations > 100000)
            return 2;
    } else if (argc > 2) {
        return 2;
    }
    const char *names[] = {"quartic", "degree_six", "square_series", "interpolated_series"};
    num_set_default_prec_bits(128);
    for (size_t workload = 0; workload < 4; ++workload) {
        if (!run(workload, 1)) {
            fprintf(stderr, "Invalid benchmark workload: %s\n", names[workload]);
            return 1;
        }
        if (check)
            continue;
        double samples[7];
        for (size_t sample = 0; sample < 7; ++sample) {
            double start = seconds();
            if (!run(workload, iterations))
                return 1;
            samples[sample] = (seconds() - start) * 1e6 / iterations;
        }
        qsort(samples, 7, sizeof(*samples), compare);
        printf("%s median_us=%.3f min=%.3f max=%.3f\n", names[workload], samples[3], samples[0], samples[6]);
        fflush(stdout);
    }
    return 0;
}
