/**
 * @file number2_scope_internal.h
 * @brief Declaration-only ownership registration and inspection for numerical temporary scopes.
 *
 * Heap backends register successful allocations and unregister them before release.
 * The tracker owns no concrete layouts: stable records and an address index remain
 * private to number2_scope.c. Tests inspect counters without duplicating that storage.
 * Ordinary consumers use the num2_scope_* lifecycle in number2-t.h.
 */
#pragma once

#if !defined(MARS_NUMBER2_SCOPE_INTERNAL_ACCESS)
#error "Define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS immediately before including number2_scope_internal.h"
#endif

#include "number2-t.h"

/** @brief Calling thread's innermost scope, or NULL; only the scope implementation may change it. */
extern _Thread_local num2_scope_t *num2_scope_current;

/**
 * @brief Register a newly constructed heap-backed value with the calling thread's current scope.
 * @param value Borrowed initialised heap handle; no caller-side handle address is retained.
 * @return true on success or when no scope is active; false on allocation/size failure with no adoption.
 * A backend must release its newly constructed value on failure. Existing ownership is never duplicated.
 * Inline primitives and immortal constants bypass ownership registration. All scoped lifetime operations
 * stay on the creating thread; shared constant descriptors remain live after every scope has ended.
 */
bool num2_scope_register(number2_t value);

/**
 * @brief Return an owned result from a private scope into its enclosing caller's scope.
 * @param[in,out] scope Required innermost live scope token, consumed and cleared before returning.
 * @param value Owned result to preserve; all other temporaries in scope are released.
 * @return The same independent owner adopted by the enclosing scope, or invalid on registration failure.
 * Release with num2_destroy() outside a scope. No numerical value/default changes occur; thread-local only.
 */
number2_t num2_scope_result(num2_scope_t **scope, number2_t value);

/**
 * @brief Remove a heap payload from the address index before its backend releases it.
 * @param payload Borrowed payload address; NULL or an unregistered address is harmless.
 * @return Nothing. Uses an amortised constant-time lookup without allocation or numerical mutation.
 * Previously registered record storage is available for reuse in its owning scope.
 */
void num2_scope_forget(const void *payload);

/** @brief Read-only scope and thread-index counters, copied without borrowing implementation storage. */
typedef struct _num2_scope_view_t {
    size_t owned_values; /**< Currently registered values owned by the inspected scope. */
    size_t record_blocks; /**< Retained record blocks; reuse depends on peak simultaneous ownership. */
    size_t indexed_values; /**< Registered heap values across this thread's active scopes. */
    size_t index_capacity; /**< Retained address slots, released on leaving the outermost scope. */
} num2_scope_view_t;

/**
 * @brief Inspect an active scope on its creating thread without exposing its layout.
 * @param scope Borrowed live token, or NULL to inspect only the calling thread's address index.
 * @param[out] view Required destination for independently copied counters.
 * @return true on success, false for NULL output. Passing another thread's token is invalid.
 * Inspection allocates nothing and retains no handles; inactive freed tokens must never be inspected.
 */
bool num2_scope_inspect(const num2_scope_t *scope, num2_scope_view_t *view);
