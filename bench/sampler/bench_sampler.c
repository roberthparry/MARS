/**
 * @file bench_sampler.c
 * @brief Full-lifetime curve sampling and geometry fingerprints.
 *
 * Times callback and expression curves at fixed settings with seven sequential samples. Point/evaluation counts
 * and an order-sensitive numerical fingerprint allow comparisons with the former traversal. Every pass releases
 * its complete dataset; --check validates workloads without collecting timings.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "number-t.h"
#include "expression-t.h"
#include "sampler-t.h"

static sampler_status_t polynomial(number_t t, number_t *x, number_t *y, void *argument)
{
    *x = num_clone(t);
    *y = argument ? num_mul(t, t) : num_clone(t);
    return SAMPLER_VALUE;
}

static bool sample(size_t workload, bool describe)
{
    const char *sources[] = {"cos(30*x)", "100/(1+10000*(x-0.371)^2)"};
    sampler_options_t options = sampler_options_default();
    options.intervals = 8;
    options.max_depth = 12;
    expr_bindings_t *bindings = NULL;
    expr_t *expression = workload >= 2 ? expr_from_string(sources[workload - 2], &bindings) : NULL;
    sampler_t *samples = workload < 2 ? sampler_new(polynomial, workload ? &options : NULL,
                                                    NUM_ZERO, NUM_ONE, &options) :
        expression ? sampler_expression(expression, expr_bindings_get(bindings, "x"), NULL,
                                         NUM_ZERO, NUM_ONE, &options) : NULL;
    bool ok = samples != NULL;
    uint64_t fingerprint = 0;
    for (size_t i = 0; ok && i < sampler_count(samples); ++i) {
        const sampler_point_t *point = sampler_point(samples, i);
        double coordinates[] = {num_to_double(point->parameter), num_to_double(point->x), num_to_double(point->y)};
        for (size_t field = 0; field < 3; ++field) {
            uint64_t bits;
            memcpy(&bits, &coordinates[field], sizeof(bits));
            fingerprint = fingerprint * UINT64_C(6364136223846793005) + bits;
        }
        fingerprint = fingerprint * 33 + point->valid + 2 * point->break_before + 4 * point->stationary;
        if (i)
            ok = num_lt(sampler_point(samples, i - 1)->parameter, point->parameter);
    }
    if (describe && samples)
        printf("points=%zu evaluations=%zu fingerprint=%llu\n", sampler_count(samples), sampler_evaluations(samples),
               (unsigned long long)fingerprint);
    sampler_free(samples);
    expr_free(expression);
    expr_bindings_free(bindings);
    return ok;
}

static double seconds(void)
{
    struct timespec stamp;
    clock_gettime(CLOCK_MONOTONIC, &stamp);
    return stamp.tv_sec + stamp.tv_nsec * 1e-9;
}

static int compare(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

/* Validate curve ownership/order or report sequential construction medians. */
int main(int argc, char **argv)
{
    bool check = argc == 2 && !strcmp(argv[1], "--check");
    if (argc > 2 || (argc == 2 && !check))
        return 2;
    num_set_default_prec_bits(128);
    const char *names[] = {"linear", "quadratic", "oscillatory", "narrow_peak"};
    for (size_t workload = 0; workload < 4; ++workload) {
        printf("%s ", names[workload]);
        if (!sample(workload, true))
            return 1;
        if (check)
            continue;
        double samples[7];
        for (size_t i = 0; i < 7; ++i) {
            double start = seconds();
            if (!sample(workload, false))
                return 1;
            samples[i] = (seconds() - start) * 1e6;
        }
        qsort(samples, 7, sizeof(*samples), compare);
        printf("%s median_us=%.3f min=%.3f max=%.3f\n", names[workload], samples[3], samples[0], samples[6]);
        fflush(stdout);
    }
    return 0;
}
