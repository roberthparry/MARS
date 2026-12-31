/**
 * @file priority_queue.c
 * @brief Contiguous binary heaps for caller-ordered, fixed-size values.
 *
 * Owns aligned value storage and one aligned scratch value. Sifting moves bytes without cloning resources or
 * allocating individual nodes. Comparison and destruction remain caller policies. Capacity growth is transactional;
 * pop and clear allocate nothing. Consumers use priority_queue-t.h and never depend on this representation.
 */
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "priority_queue-t.h"

struct _priority_queue_t {
    size_t element_size, stride, size, capacity;
    priority_queue_compare_fn compare;
    priority_queue_destroy_fn destroy;
    void *context;
    unsigned char *values, *scratch;
};

static size_t control_size(void)
{
    size_t alignment = _Alignof(max_align_t);
    return (sizeof(priority_queue_t) + alignment - 1) / alignment * alignment;
}

static unsigned char *entry(const priority_queue_t *queue, size_t index)
{
    return queue->values + index * queue->stride;
}

static bool overlaps(const void *storage, size_t bytes, const void *value, size_t value_size)
{
    if (!storage || !bytes)
        return false;
    uintptr_t base = (uintptr_t)storage, address = (uintptr_t)value;
    return address >= base ? address - base < bytes : base - address < value_size;
}

static bool aliases(const priority_queue_t *queue, const void *value)
{
    return overlaps(queue, control_size() + queue->stride, value, queue->element_size) ||
           overlaps(queue->values, queue->capacity * queue->stride, value, queue->element_size);
}

static bool valid(const priority_queue_t *queue)
{
    if (queue)
        return true;
    errno = EINVAL;
    return false;
}

/* Create the owning control and scratch value, retaining caller policies. */
priority_queue_t *pq_new(size_t element_size, priority_queue_compare_fn compare,
                         priority_queue_destroy_fn destroy, void *context)
{
    if (!element_size || !compare) {
        errno = EINVAL;
        return NULL;
    }
    size_t alignment = _Alignof(max_align_t);
    if (element_size > SIZE_MAX - alignment + 1) {
        errno = EOVERFLOW;
        return NULL;
    }
    size_t stride = (element_size + alignment - 1) / alignment * alignment;
    if (stride > (size_t)PTRDIFF_MAX - control_size()) {
        errno = EOVERFLOW;
        return NULL;
    }
    priority_queue_t *queue = malloc(control_size() + stride);
    if (!queue) {
        errno = ENOMEM;
        return NULL;
    }
    *queue = (priority_queue_t){.element_size = element_size, .stride = stride,
                              .compare = compare, .destroy = destroy, .context = context,
                              .scratch = (unsigned char *)queue + control_size()};
    return queue;
}

/* Release queued resources before their storage and callback context relationship ends. */
void pq_free(priority_queue_t *queue)
{
    if (!queue)
        return;
    pq_clear(queue);
    free(queue->values);
    free(queue);
}

/* Grow contiguous storage without changing the logical contents on failure. */
bool pq_reserve(priority_queue_t *queue, size_t capacity)
{
    if (!valid(queue))
        return false;
    if (capacity <= queue->capacity)
        return true;
    if (capacity > (size_t)PTRDIFF_MAX / queue->stride) {
        errno = EOVERFLOW;
        return false;
    }
    unsigned char *values = realloc(queue->values, capacity * queue->stride);
    if (!values) {
        errno = ENOMEM;
        return false;
    }
    queue->values = values;
    queue->capacity = capacity;
    return true;
}

/* Read the logical size without touching element ownership. */
size_t pq_size(const priority_queue_t *queue)
{
    return valid(queue) ? queue->size : 0;
}

/* Read the reserved capacity without triggering growth. */
size_t pq_capacity(const priority_queue_t *queue)
{
    return valid(queue) ? queue->capacity : 0;
}

/* Retire every active value exactly once and retain the reusable allocation. */
void pq_clear(priority_queue_t *queue)
{
    if (!queue)
        return;
    size_t count = queue->size;
    queue->size = 0;
    if (queue->destroy)
        for (size_t i = 0; i < count; ++i)
            queue->destroy(entry(queue, i), queue->context);
}

/* Insert through a single sift-up pass after securing capacity. */
bool pq_push(priority_queue_t *queue, const void *value)
{
    if (!valid(queue) || !value || aliases(queue, value)) {
        errno = EINVAL;
        return false;
    }
    if (queue->size == queue->capacity) {
        size_t maximum = (size_t)PTRDIFF_MAX / queue->stride;
        if (queue->size == maximum) {
            errno = EOVERFLOW;
            return false;
        }
        size_t capacity = queue->capacity > maximum / 2 ? maximum : queue->capacity * 2;
        if (!capacity)
            capacity = maximum < 16 ? maximum : 16;
        if (!pq_reserve(queue, capacity))
            return false;
    }
    memcpy(queue->scratch, value, queue->element_size);
    size_t hole = queue->size;
    while (hole) {
        size_t parent = (hole - 1) / 2;
        if (queue->compare(queue->scratch, entry(queue, parent), queue->context) <= 0)
            break;
        memcpy(entry(queue, hole), entry(queue, parent), queue->element_size);
        hole = parent;
    }
    memcpy(entry(queue, hole), queue->scratch, queue->element_size);
    ++queue->size;
    return true;
}

/* Borrow the root value without changing the heap. */
const void *pq_peek(const priority_queue_t *queue)
{
    if (!valid(queue))
        return NULL;
    if (!queue->size) {
        errno = ENOENT;
        return NULL;
    }
    return queue->values;
}

/* Remove the root, repair with the last value, then dispose of any discarded resources. */
bool pq_pop(priority_queue_t *queue, void *value)
{
    if (!valid(queue) || (value && aliases(queue, value))) {
        errno = EINVAL;
        return false;
    }
    if (!queue->size) {
        errno = ENOENT;
        return false;
    }
    if (value)
        memcpy(value, queue->values, queue->element_size);
    else if (queue->destroy)
        memcpy(queue->scratch, queue->values, queue->element_size);
    --queue->size;
    if (queue->size) {
        const unsigned char *last = entry(queue, queue->size);
        size_t hole = 0;
        while (hole < queue->size / 2) {
            size_t child = hole * 2 + 1;
            if (child + 1 < queue->size &&
                queue->compare(entry(queue, child + 1), entry(queue, child), queue->context) > 0)
                ++child;
            if (queue->compare(last, entry(queue, child), queue->context) >= 0)
                break;
            memcpy(entry(queue, hole), entry(queue, child), queue->element_size);
            hole = child;
        }
        memcpy(entry(queue, hole), last, queue->element_size);
    }
    if (!value && queue->destroy)
        queue->destroy(queue->scratch, queue->context);
    return true;
}
