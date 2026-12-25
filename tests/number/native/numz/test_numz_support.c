/**
 * @file test_numz_support.c
 * @brief Optional shared scratch ownership for the prototype's stateful arithmetic tests.
 *
 * Test processes select ordinary or arena-backed values before any fixtures
 * are constructed. Teardown checks reference and live-scope counters without
 * inspecting private representations or changing the numerical test sequence.
 */
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_CORE_INTERNAL_ACCESS
#include "number_core_internal.h"
#define MARS_NUMZ_ARENA_INTERNAL_ACCESS
#include "numz_arena.h"
#include "test_numz_support.h"

static number_arena_t *test_arena;

bool test_numz_setup(void)
{
    const char *mode = getenv("NUMBER_TEST_ARENA");
    if (!mode || !strcmp(mode, "0"))
        return true;
    if (strcmp(mode, "1"))
        return false;
    test_arena = num_arena_new();
    return test_arena != NULL;
}

number_t test_numz_new(void)
{
    return num_new_with_arena(test_arena);
}

bool test_numz_finish(void)
{
    bool ok = true;
    if (test_arena) {
        numz_arena_view_t view;
        ok = numz_arena_inspect(test_arena, &view) && view.live_words == 0 && view.references == 1;
        num_arena_free(test_arena);
        test_arena = NULL;
    }
    return ok;
}
