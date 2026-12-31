/**
 * @file test_priority_queue.c
 * @brief Priority ordering, resource ownership, growth and comparison-work regressions.
 *
 * SQL cases specify independent removal orders. Native fixtures check invalid operations, borrowed views, explicit
 * resource transfer, aligned payloads and bounded comparison work. A changing-index fixture mirrors adaptive
 * refinement against an independent bounded scan. The matching README programme executes after ordinary tests.
 */
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "json-t.h"
#include "number-t.h"
#include "priority_queue-t.h"
#include "test_harness.h"
#include "test_database.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

typedef struct {
    long priority, id;
} item_t;

typedef struct {
    bool minimum;
    size_t comparisons;
} order_t;

static int compare_items(const void *left, const void *right, void *argument)
{
    const item_t *a = left, *b = right;
    order_t *order = argument;
    ++order->comparisons;
    int priority = (a->priority > b->priority) - (a->priority < b->priority);
    if (priority)
        return order->minimum ? -priority : priority;
    return (a->id < b->id) - (a->id > b->id);
}

static long read_integer(const json_t *value)
{
    number_t number = num_new();
    long integer = 0;
    if (!json_number_value(value, &number) || !num_to_long(number, &integer))
        abort();
    num_destroy(&number);
    return integer;
}

static void ordering_case(const void *data)
{
    const test_database_case_t *row = data;
    json_t *input = json_from_text(row->input), *expected = json_from_text(row->expected);
    const string_t *mode = json_string_value(json_array_get(input, 0));
    const json_t *values = json_array_get(input, 1);
    size_t count = json_array_size(values);
    order_t order = {.minimum = !strcmp(string_c_str(mode), "min")};
    priority_queue_t *queue = pq_new(sizeof(item_t), compare_items, NULL, &order);
    bool ok = queue && count == json_array_size(expected);
    for (size_t i = 0; ok && i < count; ++i) {
        const json_t *pair = json_array_get(values, i);
        item_t item = {read_integer(json_array_get(pair, 0)), read_integer(json_array_get(pair, 1))};
        ok = pq_push(queue, &item) && pq_size(queue) == i + 1;
    }
    for (size_t i = 0; ok && i < count; ++i) {
        const item_t *view = pq_peek(queue);
        long id = read_integer(json_array_get(expected, i));
        item_t item = {0};
        ok = view && view->id == id && pq_pop(queue, &item) && item.id == id && pq_size(queue) == count - i - 1;
    }
    ok = queue && !pq_size(queue) && ok;
    pq_free(queue);
    json_free(input);
    json_free(expected);
    TEST_ASSERT_TRUE(ok, string_c_str(row->name));
}

static void test_priority_queue_ordering(void)
{
    test_run_database_cases(__FILE__, __LINE__, "priority_queue.ordering", "tests.test_priority_queue_ordering",
                            ordering_case);
}

static void test_priority_queue_invalid(void)
{
    order_t order = {0};
    bool ok = !pq_new(0, compare_items, NULL, &order) && errno == EINVAL;
    ok = !pq_new(sizeof(item_t), NULL, NULL, NULL) && errno == EINVAL && ok;
    ok = !pq_new(SIZE_MAX, compare_items, NULL, &order) && errno == EOVERFLOW && ok;
    ok = !pq_reserve(NULL, 1) && errno == EINVAL && ok;
    ok = !pq_push(NULL, NULL) && errno == EINVAL && ok;
    ok = !pq_pop(NULL, NULL) && errno == EINVAL && ok;
    ok = !pq_peek(NULL) && errno == EINVAL && ok;
    ok = !pq_size(NULL) && errno == EINVAL && ok;
    ok = !pq_capacity(NULL) && errno == EINVAL && ok;
    priority_queue_t *queue = pq_new(sizeof(item_t), compare_items, NULL, &order);
    item_t item = {17, 23}, output = {19, 29};
    ok = queue && pq_reserve(queue, 0) && !pq_size(queue) && !pq_capacity(queue) && ok;
    ok = !pq_peek(queue) && errno == ENOENT && ok;
    ok = !pq_pop(queue, &output) && errno == ENOENT && output.priority == 19 && output.id == 29 && ok;
    ok = !pq_push(queue, NULL) && errno == EINVAL && !pq_size(queue) && ok;
    ok = pq_push(queue, &item) && ok;
    const item_t *view = pq_peek(queue);
    size_t capacity = pq_capacity(queue);
    ok = !pq_reserve(queue, SIZE_MAX) && errno == EOVERFLOW && pq_capacity(queue) == capacity &&
         pq_size(queue) == 1 && pq_peek(queue) == view && ok;
    ok = !pq_push(queue, view) && errno == EINVAL && pq_size(queue) == 1 && ok;
    ok = !pq_pop(queue, (void *)view) && errno == EINVAL && pq_size(queue) == 1 && ok;
    ok = pq_pop(queue, &output) && output.priority == 17 && output.id == 23 && ok;
    pq_clear(queue);
    pq_free(queue);
    pq_clear(NULL);
    pq_free(NULL);
    TEST_ASSERT_TRUE(ok, "invalid arguments, empty operations, alias rejection and failed reservation preserve ownership");
}

typedef struct {
    size_t destroyed;
} owned_context_t;

static int compare_owned(const void *left, const void *right, void *argument)
{
    (void)argument;
    const string_t *const *a = left, *const *b = right;
    return strcmp(string_c_str(*a), string_c_str(*b));
}

static void destroy_owned(void *value, void *argument)
{
    owned_context_t *context = argument;
    string_t **text = value;
    string_free(*text);
    ++context->destroyed;
}

static void test_priority_queue_ownership(void)
{
    owned_context_t context = {0};
    priority_queue_t *queue = pq_new(sizeof(string_t *), compare_owned, destroy_owned, &context);
    const char *sources[] = {"alpha", "gamma", "beta", "delta"};
    bool ok = queue && pq_reserve(queue, 4);
    for (size_t i = 0; ok && i < 4; ++i) {
        string_t *value = string_new_with(sources[i]);
        ok = value && pq_push(queue, &value);
        if (!ok)
            string_free(value);
    }
    string_t *transferred = NULL;
    ok = pq_pop(queue, &transferred) && transferred && !strcmp(string_c_str(transferred), "gamma") &&
         !context.destroyed && ok;
    string_free(transferred);
    ok = pq_pop(queue, NULL) && context.destroyed == 1 && ok;
    pq_clear(queue);
    ok = pq_size(queue) == 0 && pq_capacity(queue) >= 4 && context.destroyed == 3 && ok;
    string_t *last = string_new_with("last");
    if (!last || !pq_push(queue, &last)) {
        string_free(last);
        ok = false;
    }
    pq_free(queue);
    ok = context.destroyed == 4 && ok;
    TEST_ASSERT_TRUE(ok, "pop transfers resources; discard, clear and free destroy each remaining resource once");
}

static int reference_order(const void *left, const void *right)
{
    const item_t *a = left, *b = right;
    if (a->priority != b->priority)
        return (a->priority < b->priority) - (a->priority > b->priority);
    return (a->id > b->id) - (a->id < b->id);
}

static void test_priority_queue_growth(void)
{
    enum { COUNT = 4096 };
    item_t *reference = malloc(COUNT * sizeof(*reference));
    order_t order = {0};
    priority_queue_t *queue = pq_new(sizeof(item_t), compare_items, NULL, &order);
    bool ok = reference && queue && pq_reserve(queue, COUNT);
    size_t capacity = pq_capacity(queue);
    for (size_t i = 0; ok && i < COUNT; ++i) {
        reference[i] = (item_t){(long)((i * 37u) % 127u) - 63, (long)i};
        ok = pq_push(queue, &reference[i]) && pq_capacity(queue) == capacity;
    }
    if (ok)
        qsort(reference, COUNT, sizeof(*reference), reference_order);
    for (size_t i = 0; ok && i < COUNT; ++i) {
        item_t value;
        ok = pq_pop(queue, &value) && value.priority == reference[i].priority && value.id == reference[i].id;
    }
    ok = ok && order.comparisons < (size_t)COUNT * 64 && !pq_size(queue);
    pq_free(queue);
    free(reference);
    queue = pq_new(sizeof(item_t), compare_items, NULL, &order);
    for (long i = 0; ok && i < COUNT; ++i) {
        item_t value = {i, i};
        ok = pq_push(queue, &value);
    }
    for (long i = COUNT; ok && i-- > 0;) {
        item_t value;
        ok = pq_pop(queue, &value) && value.priority == i;
    }
    pq_free(queue);
    TEST_ASSERT_TRUE(ok, "reserved and automatic growth preserve all values with logarithmic comparison work");
}

static int compare_bytes(const void *left, const void *right, void *argument)
{
    bool *aligned = argument;
    *aligned = *aligned && !((uintptr_t)left % _Alignof(max_align_t)) &&
               !((uintptr_t)right % _Alignof(max_align_t));
    return memcmp(left, right, 3);
}

static void test_priority_queue_alignment(void)
{
    bool aligned = true;
    priority_queue_t *queue = pq_new(3, compare_bytes, NULL, &aligned);
    bool ok = queue != NULL;
    for (unsigned i = 0; ok && i < 100; ++i) {
        unsigned char value[] = {(unsigned char)i, 0x5a, 0xa5};
        ok = pq_push(queue, value);
    }
    for (unsigned i = 100; ok && i-- > 0;) {
        unsigned char value[3];
        const void *view = pq_peek(queue);
        ok = view && !((uintptr_t)view % _Alignof(max_align_t)) && pq_pop(queue, value) &&
             value[0] == i && value[1] == 0x5a && value[2] == 0xa5;
    }
    pq_free(queue);
    TEST_ASSERT_TRUE(ok && aligned, "odd-size payloads retain their bytes and maximum ordinary C alignment");
}

static int compare_indices(const void *left, const void *right, void *argument)
{
    const long *priorities = argument;
    size_t a = *(const size_t *)left, b = *(const size_t *)right;
    int order = (priorities[a] > priorities[b]) - (priorities[a] < priorities[b]);
    return order ? order : (a < b) - (a > b);
}

static void test_priority_queue_refinement(void)
{
    enum { LIMIT = 128 };
    long priorities[LIMIT];
    priority_queue_t *queue = pq_new(sizeof(size_t), compare_indices, NULL, priorities);
    bool ok = queue && pq_reserve(queue, LIMIT);
    size_t count = 1;
    priorities[0] = 100;
    size_t first = 0;
    ok = pq_push(queue, &first) && ok;
    for (size_t iteration = 0; ok && iteration < LIMIT - 1; ++iteration) {
        /* A bounded independent scan checks the former integrator's interval-index tie rule. */
        size_t expected = 0;
        for (size_t i = 1; i < count; ++i)
            if (priorities[i] > priorities[expected])
                expected = i;
        size_t chosen;
        ok = pq_pop(queue, &chosen) && chosen == expected;
        if (!ok)
            break;
        priorities[chosen] /= 2;
        priorities[count] = priorities[chosen] + (long)(iteration % 3);
        ok = pq_push(queue, &chosen) && pq_push(queue, &count) && pq_size(queue) == count + 1;
        ++count;
    }
    pq_free(queue);
    TEST_ASSERT_TRUE(ok, "remove before changing external priorities, then reinsert with deterministic index ties");
}

static int compare_integers(const void *left, const void *right, void *context)
{
    (void)context;
    int a = *(const int *)left, b = *(const int *)right;
    return (a > b) - (a < b);
}

/* README example: docs/priority_queue.md, highest value first. */
static void example_priority_queue(void)
{
    priority_queue_t *queue = pq_new(sizeof(int), compare_integers, NULL, NULL);
    int values[] = {4, 9, 1};
    bool ok = queue && pq_reserve(queue, 3);
    for (size_t i = 0; ok && i < 3; ++i)
        ok = pq_push(queue, &values[i]);
    int value;
    while (ok && pq_size(queue)) {
        ok = pq_pop(queue, &value);
        if (ok)
            printf("%d\n", value);
    }
    pq_free(queue);
    TEST_ASSERT_TRUE(ok, "README priority order is 9, 4, 1");
}

/* Execute ordinary ownership and ordering cases before the documented example. */
int tests_main(void)
{
    TEST_RUN_IN_GROUP(test_priority_queue_ordering, tests, NULL);
    TEST_RUN_IN_GROUP(test_priority_queue_invalid, tests, NULL);
    TEST_RUN_IN_GROUP(test_priority_queue_ownership, tests, NULL);
    TEST_RUN_IN_GROUP(test_priority_queue_growth, tests, NULL);
    TEST_RUN_IN_GROUP(test_priority_queue_alignment, tests, NULL);
    TEST_RUN_IN_GROUP(test_priority_queue_refinement, tests, NULL);
    TEST_RUN_OUTPUT_IN_GROUP(example_priority_queue, readme_examples);
    return 0;
}
