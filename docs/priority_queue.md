# `priority_queue_t`

Include `priority_queue-t.h` to store fixed-size values and retrieve the one
with the highest priority. You supply the comparison and optional cleanup
callbacks. The [numerical integrator](integrator.md) uses this module to select
the interval with the largest estimated error. [Adaptive curve sampling](sampler.md)
also uses it to refine the largest normalised drawing discrepancy first across
the whole parameter range, while returning points in parameter order.

## Construction and ordering

`pq_new(element_size, compare, destroy, context)` creates an empty queue.
Release it with `pq_free()`. The queue borrows the callback context for its
entire lifetime; it never frees that context.

The comparison returns a positive value when its first argument has higher
priority, a negative value when the second has higher priority, or zero when
they are equivalent. It must define a consistent strict weak ordering.
For a minimum-first queue, reverse the priority comparison. Equal values have
no FIFO guarantee; add a secondary key when you need a particular tie order.
Callbacks must return normally, must not fail and must not re-enter their queue.

`pq_push()` inserts a value. `pq_peek()` borrows the highest-priority value
without removing it. `pq_pop()` removes it. Push and pop use logarithmic
comparison work; peek takes constant time. Capacity growth can additionally
move existing storage. Payload addresses support ordinary C alignment up to
`max_align_t`; over-aligned types are unsupported.

```c
#include <stdbool.h>
#include <stdio.h>

#include "priority_queue-t.h"

static int compare_integers(const void *left, const void *right, void *context)
{
    (void)context;
    int a = *(const int *)left, b = *(const int *)right;
    return (a > b) - (a < b);
}

int main(void)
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
    return ok ? 0 : 1;
}
```

Output:

```text
9
4
1
```

## Ownership and borrowed views

The queue copies each value's bytes and performs no implicit deep clone.
A successful `pq_push()` transfers ownership of resources referred to by that
value to the queue. A failed push leaves ownership with the caller. When
storing owning pointers, arrange exactly one owner after a successful push;
do not separately destroy the original shallow copy.

`pq_pop(queue, &value)` transfers ownership back into caller storage without
calling the destructor. Release that value's resources yourself. Existing
output contents are not destroyed, so clear any previous owning value first.
`pq_pop(queue, NULL)` discards the value and calls the destructor, if supplied.
The destructor receives the address of the stored value: release its members,
not the queue's value storage.

`pq_clear()` destroys all remaining values once and retains the reserved
storage. `pq_free()` clears and releases the queue. Both accept NULL.

The pointer returned by `pq_peek()` is read-only and borrowed. Never destroy
that value or change data that controls its ordering while it is queued.
Remove a value before changing its priority, then reinsert it. Successful
mutations can invalidate borrowed views. Neither push input nor pop output
may overlap the queue's own storage.

## Capacity, errors and threading

`pq_size()` reports the element count. `pq_capacity()` reports reserved
capacity. `pq_reserve(queue, count)` ensures room for at least count values,
without shrinking storage or changing contents. Reserve before repeated
insertion to avoid further allocations within that capacity. Pop, peek and
clear allocate nothing.

Invalid arguments set `EINVAL`. Empty peek and pop set `ENOENT`. Excessive
sizes set `EOVERFLOW`; allocation failure sets `ENOMEM`. Failed operations
preserve queue contents, caller ownership and output storage. Successful
operations do not promise to clear an earlier `errno` value.

Protect each queue's lifetime and serialise access when sharing it between
threads. The queue supplies ordering and ownership; callers control threads,
deadlines and cancellation through the corresponding MARS modules.
