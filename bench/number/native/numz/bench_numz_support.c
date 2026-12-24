/**
 * @file bench_numz_support.c
 * @brief Explicit reusable arena ownership for comparable native arithmetic benchmarks.
 *
 * Policy selection and value construction happen outside timing. Both modes
 * use the same current implementation and public calls; only the destination's
 * scratch association differs. Teardown verifies scopes and value references
 * were released, retaining capacity statistics in comment-prefixed output.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMZ_ARENA_INTERNAL_ACCESS
#include "numz_arena.h"
#include "bench_numz_support.h"

static number2_arena_t *bench_arena;

bool bench_numz_setup(void)
{
    const char *mode = getenv("NUMBER2_BENCH_ARENA");
    if (!mode || !strcmp(mode, "0")) {
        puts("# workspace=per-result");
        return true;
    }
    if (strcmp(mode, "1"))
        return false;
    bench_arena = num2_arena_new();
    puts("# workspace=shared-arena");
    return bench_arena != NULL;
}

number2_t bench_numz_new(void)
{
    return num2_new_with_arena(bench_arena);
}

int bench_numz_finish(void)
{
    bool ok = true;
    if (bench_arena) {
        numz_arena_view_t view;
        ok = numz_arena_inspect(bench_arena, &view) && !view.live_words && view.references == 1;
        if (ok)
            printf("# arena_capacity_bytes=%zu peak_live_words=%zu heap_allocations=%zu\n",
                   num2_arena_capacity(bench_arena), view.peak_words, view.allocations);
        num2_arena_free(bench_arena);
        bench_arena = NULL;
    }
    return !ok;
}
