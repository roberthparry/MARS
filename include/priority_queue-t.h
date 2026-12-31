/**
 * @file priority_queue-t.h
 * @brief Generic priority queues with explicit value ownership.
 *
 * priority_queue_t stores fixed-size values and exposes the highest-priority value without sorting the entire
 * collection. Applications supply comparison and optional destruction callbacks, with a borrowed context. Typical
 * uses include selecting numerical refinement work, pending deadlines and other ordered tasks.
 *
 * Values are copied as bytes. A successful push transfers responsibility for the copied value's resources to the
 * queue; a pop into caller storage transfers it back. There is no implicit deep clone. A destruction callback releases
 * discarded values. Reserve capacity before repeated insertions to avoid further allocation within that capacity.
 *
 * Positive comparison results mean higher priority. Equal values have no FIFO guarantee; include a tie-break in the
 * comparison when a specific order is required. Keep the callback context alive and preserve the relative priorities
 * of queued values. Remove a value before changing its priority. Callbacks must return normally, must not fail and
 * must not re-enter their queue.
 *
 * Queues require external synchronisation when shared. They create no threads and impose no numerical precision or
 * cancellation policy. Borrowed views expire on successful mutation or release. Invalid arguments set EINVAL, empty
 * peek/pop set ENOENT, excessive sizes set EOVERFLOW and allocation failures set ENOMEM. Failed operations preserve
 * queue contents, caller ownership and output storage.
 */
#ifndef MARS_PRIORITY_QUEUE_H
#define MARS_PRIORITY_QUEUE_H

#include <stdbool.h>
#include <stddef.h>

/** @brief Opaque owning priority queue; release with pq_free(). */
typedef struct _priority_queue_t priority_queue_t;

/**
 * @brief Compare two borrowed stored values without changing them.
 * @param left Borrowed value, aligned for any type supported by max_align_t; valid only during this call.
 * @param right Borrowed value with the same size and lifetime as left.
 * @param context Borrowed constructor context; never released by the queue.
 * @return Positive when left has higher priority, negative when right has higher priority, or zero when equivalent.
 * The callback must define a consistent strict weak ordering, must not fail and must not re-enter the queue.
 */
typedef int (*priority_queue_compare_fn)(const void *left, const void *right, void *context);

/**
 * @brief Release resources owned by one discarded value.
 * @param value Borrowed writable value storage; release its members, not the storage itself. It expires after return.
 * @param context Borrowed constructor context, which must outlive all destruction calls.
 * @return Nothing. Return normally without failing or re-entering the queue; callbacks run without internal locks.
 */
typedef void (*priority_queue_destroy_fn)(void *value, void *context);

/**
 * @brief Create an empty queue for fixed-size values.
 * @param element_size Number of bytes copied for each value; must be positive. Over-aligned types are unsupported.
 * @param compare Required priority comparison, retained for the queue's lifetime.
 * @param destroy Optional resource destructor, called for discarded values; NULL means byte values need no cleanup.
 * @param context Borrowed context passed unchanged to both callbacks; must outlive the queue and is never freed.
 * @return Owned empty queue released with pq_free(), or NULL with EINVAL for invalid size/callback, EOVERFLOW for
 * an unrepresentable size, or ENOMEM. No element storage is allocated until reserve or the first push.
 */
priority_queue_t *pq_new(size_t element_size, priority_queue_compare_fn compare,
                         priority_queue_destroy_fn destroy, void *context);

/**
 * @brief Destroy every remaining value and release the queue.
 * @param queue Owned queue, consumed; NULL is harmless. All borrowed views expire.
 * @return Nothing. Destruction callbacks must return normally; concurrent access is unsupported.
 */
void pq_free(priority_queue_t *queue);

/**
 * @brief Ensure room for a minimum number of values without changing their priorities.
 * @param queue Borrowed mutable queue.
 * @param capacity Required minimum element capacity; zero is harmless and capacity is never reduced.
 * @return True on success; false with EINVAL, EOVERFLOW or ENOMEM, leaving contents, capacity and views unchanged.
 * Successful growth invalidates borrowed views. No destructor or comparison callback runs.
 */
bool pq_reserve(priority_queue_t *queue, size_t capacity);

/**
 * @brief Inspect the number of stored values.
 * @param queue Borrowed queue; protect its lifetime and serialise concurrent mutations.
 * @return Element count, or zero with EINVAL for NULL. An empty valid queue also has size zero.
 */
size_t pq_size(const priority_queue_t *queue);

/**
 * @brief Inspect the number of values that fit without another allocation.
 * @param queue Borrowed queue; protect its lifetime and serialise concurrent mutations.
 * @return Reserved element capacity, or zero with EINVAL for NULL.
 */
size_t pq_capacity(const priority_queue_t *queue);

/**
 * @brief Destroy all queued values while retaining reserved storage.
 * @param queue Borrowed mutable queue; NULL is harmless. Destruction order is unspecified.
 * @return Nothing. Every remaining value's destructor runs once. All borrowed views expire.
 */
void pq_clear(priority_queue_t *queue);

/**
 * @brief Insert a value and transfer its resource ownership on success.
 * @param queue Borrowed mutable queue.
 * @param value Borrowed readable element_size bytes, copied before return; must not overlap the queue's storage.
 * @return True on success; the queue then owns the copied resources, so do not destroy a second shallow copy.
 * False with EINVAL, EOVERFLOW or ENOMEM preserves caller ownership and queue contents. No destructor runs on failure.
 * Insertion performs logarithmic comparison work; capacity growth can additionally move the existing storage.
 */
bool pq_push(priority_queue_t *queue, const void *value);

/**
 * @brief Borrow the highest-priority value in constant time.
 * @param queue Borrowed queue, unchanged.
 * @return Read-only borrowed value, or NULL with ENOENT when empty or EINVAL for NULL. Never destroy the borrowed
 * value or mutate its ordering data. The view expires on successful mutation or pq_free().
 */
const void *pq_peek(const priority_queue_t *queue);

/**
 * @brief Remove the highest-priority value with logarithmic comparison work.
 * @param queue Borrowed mutable queue.
 * @param value Optional writable element_size-byte output outside the queue's storage. Existing output contents
 * are not destroyed. On success it receives ownership of the removed value; release its resources yourself.
 * NULL discards the value and invokes the queue's destructor instead.
 * @return True on success; false with ENOENT when empty or EINVAL for invalid arguments, preserving output and
 * contents. Removal allocates nothing. Destruction callbacks must return normally and must not re-enter the queue.
 */
bool pq_pop(priority_queue_t *queue, void *value);

#endif
