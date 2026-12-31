/**
 * @file bench_priority_queue.c
 * @brief Compare interval-priority maintenance with the former linear scan.
 *
 * Both paths repeatedly split the largest numerical error into equal children, preserving lower-index ties.
 * Measures ownership and selection work without integrand evaluation. Seven sequential samples report median
 * time and comparison counts; selection fingerprints must agree. This complements full integrator timings.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "number-t.h"
#include "priority_queue-t.h"

typedef struct {
    number_t *errors;
    size_t comparisons;
} priority_context_t;

typedef struct {
    size_t comparisons;
    uint64_t fingerprint;
} measurement_t;

static int compare_indices(const void *left, const void *right, void *argument)
{
    priority_context_t *context = argument;
    size_t a = *(const size_t *)left, b = *(const size_t *)right;
    ++context->comparisons;
    int order = num_cmp(context->errors[a], context->errors[b]);
    return order ? order : (a < b) - (a > b);
}

static bool refine(size_t limit, bool heap, measurement_t *measurement)
{
    number_t *errors = calloc(limit, sizeof(*errors));
    if (!errors)
        return false;
    priority_context_t context = {.errors = errors};
    priority_queue_t *queue = heap ? pq_new(sizeof(size_t), compare_indices, NULL, &context) : NULL;
    size_t first = 0;
    bool ok = !heap || (queue && pq_reserve(queue, limit) && pq_push(queue, &first));
    errors[0] = num_create_from_double(1.0);
    uint64_t fingerprint = 0;
    for (size_t count = 1; ok && count < limit; ++count) {
        size_t worst = 0;
        if (heap) {
            ok = pq_pop(queue, &worst);
            if (!ok)
                break;
        } else {
            for (size_t i = 1; i < count; ++i) {
                ++context.comparisons;
                if (num_gt(errors[i], errors[worst]))
                    worst = i;
            }
        }
        fingerprint = fingerprint * UINT64_C(6364136223846793005) + worst + 1;
        number_t divided = num_mul(errors[worst], NUM_HALF);
        num_destroy(&errors[worst]);
        errors[worst] = divided;
        errors[count] = num_clone(divided);
        ok = num_is_finite(divided) && (!heap || (pq_push(queue, &worst) && pq_push(queue, &count)));
    }
    *measurement = (measurement_t){context.comparisons, fingerprint};
    pq_free(queue);
    for (size_t i = 0; i < limit; ++i)
        num_destroy(&errors[i]);
    free(errors);
    return ok;
}

static double seconds(void)
{
    struct timespec stamp;
    clock_gettime(CLOCK_MONOTONIC, &stamp);
    return stamp.tv_sec + stamp.tv_nsec * 1e-9;
}

static int compare_samples(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

/* Check identical selections or report their sequential timing medians. */
int main(int argc, char **argv)
{
    bool check = argc == 2 && !strcmp(argv[1], "--check");
    if (argc > 2 || (argc == 2 && !check))
        return 2;
    const size_t sizes[] = {8, 64, 512, 4096};
    num_set_default_prec_bits(128);
    for (size_t group = 0; group < sizeof(sizes) / sizeof(*sizes); ++group) {
        measurement_t reference, queued;
        if (!refine(sizes[group], false, &reference) || !refine(sizes[group], true, &queued) ||
            reference.fingerprint != queued.fingerprint)
            return 1;
        printf("intervals=%zu scan_comparisons=%zu queue_comparisons=%zu", sizes[group],
               reference.comparisons, queued.comparisons);
        if (check) {
            putchar('\n');
            continue;
        }
        double scan_samples[7], heap_samples[7];
        for (size_t sample = 0; sample < 7; ++sample) {
            /* Alternate the order to reduce a consistent first-run or thermal bias. */
            bool heap_first = (sample & 1) != 0;
            double start = seconds();
            if (!refine(sizes[group], heap_first, heap_first ? &queued : &reference))
                return 1;
            double first = seconds() - start;
            start = seconds();
            if (!refine(sizes[group], !heap_first, heap_first ? &reference : &queued) ||
                reference.fingerprint != queued.fingerprint)
                return 1;
            double second = seconds() - start;
            scan_samples[sample] = (heap_first ? second : first) * 1e6;
            heap_samples[sample] = (heap_first ? first : second) * 1e6;
        }
        qsort(scan_samples, 7, sizeof(*scan_samples), compare_samples);
        qsort(heap_samples, 7, sizeof(*heap_samples), compare_samples);
        printf(" scan_us=%.3f queue_us=%.3f ratio=%.3fx\n", scan_samples[3], heap_samples[3],
               heap_samples[3] / scan_samples[3]);
        fflush(stdout);
    }
    return 0;
}
