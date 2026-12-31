/**
 * @file bench_integrator_priority.c
 * @brief Full-lifetime adaptive integration timings and refinement fingerprints.
 *
 * Exercises smooth and non-smooth numerical integrals at bounded interval counts. A preliminary controlled run
 * records whether Gauss--Kronrod refinement was used; timed runs omit progress reporting. Seven sequential samples
 * include expression and integrator ownership. Link this source before and after queue changes for comparison.
 * MARS_BENCH_INTEGRATOR_CASE optionally selects one of the five fixed workload names.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "computation-t.h"
#include "number-t.h"
#include "expression-t.h"
#include "integrator-t.h"

typedef struct {
    const char *name, *source;
    size_t limit;
} workload_t;

static const workload_t workloads[] = {
    {"smooth", "exp(x)", 64},
    {"cusp", "abs(x-0.37123456789)", 64},
    {"oscillatory_8", "abs(sin(97*x)+cos(31*x)/3)", 8},
    {"oscillatory_64", "abs(sin(97*x)+cos(31*x)/3)", 64},
    {"oscillatory_512", "abs(sin(97*x)+cos(31*x)/3)", 512}
};

static double seconds(void)
{
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return value.tv_sec + value.tv_nsec * 1e-9;
}

static int compare_samples(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

static void progress(const computation_progress_t *event, void *argument)
{
    if (!strcmp(event->stage, "integration.gauss_kronrod"))
        ++*(size_t *)argument;
}

static bool integrate(size_t index, bool describe, int *status_out, size_t *intervals_out)
{
    const workload_t *workload = &workloads[index];
    expr_t *variable = expr_new_var(NUM_ZERO);
    const char *names[] = {"x"};
    expr_t *symbols[] = {variable};
    expr_t *expression = variable ? expr_from_expression_string(workload->source, names, symbols, 1) : NULL;
    integrator_t *integrator = intg_new();
    number_t tolerance = num_create_from_string("1e-12"), value = NUM_ZERO, error = NUM_ZERO;
    size_t reports = 0;
    computation_options_t options = {.progress = progress, .argument = &reports};
    computation_t *control = describe ? computation_new(&options) : NULL;
    int status = -1;
    if (integrator && expression && (!describe || (control && intg_set_computation(integrator, control)))) {
        intg_set_tolerance(integrator, tolerance, tolerance);
        intg_set_interval_count_max(integrator, workload->limit);
        status = intg_integral(integrator, expression, variable, NUM_ZERO, NUM_ONE, &value, &error);
    }
    size_t intervals = integrator ? intg_get_interval_count_used(integrator) : 0;
    bool ok = status >= 0 && num_is_finite(value) && num_is_finite(error) && intervals > 0;
    if (describe) {
        char *v = num_to_c_string(value), *e = num_to_c_string(error);
        printf("%s status=%d intervals=%zu gk_reports=%zu value=%s error=%s\n", workload->name, status, intervals,
               reports, v ? v : "invalid", e ? e : "invalid");
        free(v);
        free(e);
        *status_out = status;
        *intervals_out = intervals;
    } else {
        ok = ok && status == *status_out && intervals == *intervals_out;
    }
    computation_free(control);
    intg_free(integrator);
    expr_free(expression);
    expr_free(variable);
    num_destroy(&tolerance);
    num_destroy(&value);
    num_destroy(&error);
    return ok;
}

/* Validate the workloads or report sequential integration medians. */
int main(int argc, char **argv)
{
    bool check = argc == 2 && !strcmp(argv[1], "--check");
    long iterations = 1;
    if (argc == 2 && !check) {
        char *end;
        iterations = strtol(argv[1], &end, 10);
        if (!end || *end || iterations < 1 || iterations > 10000)
            return 2;
    } else if (argc > 2) {
        return 2;
    }
    const char *filter = getenv("MARS_BENCH_INTEGRATOR_CASE");
    bool matched = false;
    num_set_default_prec_bits(53);
    for (size_t workload = 0; workload < sizeof(workloads) / sizeof(*workloads); ++workload) {
        if (filter && strcmp(filter, workloads[workload].name))
            continue;
        matched = true;
        int status = -1;
        size_t intervals = 0;
        if (!integrate(workload, true, &status, &intervals))
            return 1;
        if (check)
            continue;
        double samples[7];
        for (size_t sample = 0; sample < 7; ++sample) {
            double start = seconds();
            for (long repeat = 0; repeat < iterations; ++repeat)
                if (!integrate(workload, false, &status, &intervals))
                    return 1;
            samples[sample] = (seconds() - start) * 1e6 / iterations;
        }
        qsort(samples, 7, sizeof(*samples), compare_samples);
        printf("%s median_us=%.3f min=%.3f max=%.3f\n", workloads[workload].name, samples[3], samples[0], samples[6]);
        fflush(stdout);
    }
    return matched ? 0 : 2;
}
