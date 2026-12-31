/**
 * @file sampler_internal.h
 * @brief Private point ownership and subdivision state for the sampler implementation.
 *
 * Only sampler sources may inspect this state. Consumers use the sampler module;
 * construction keeps all mutable work private until the complete result exists.
 */
#ifndef MARS_SAMPLER_INTERNAL_H
#define MARS_SAMPLER_INTERNAL_H
#if !defined(MARS_SAMPLER_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_SAMPLER_INTERNAL_ACCESS."
#endif

#include "sampler-t.h"

/** @brief Constructor work and completed samples; visible only to sampler implementation sources. */
struct _sampler_t {
    sampler_point_t *points; /**< Owned records, ordered only after construction completes. */
    size_t count; /**< Number of owned records, including gaps and adaptive probes. */
    size_t capacity; /**< Allocated record capacity, bounded by max_evaluations. */
    size_t evaluations; /**< Callback calls already charged to the hard limit. */
    sampler_options_t options; /**< Copied constructor settings. */
    number_t absolute; /**< Owned absolute coordinate tolerance. */
    number_t relative; /**< Owned relative coordinate tolerance. */
    sampler_callback_t callback; /**< Borrowed construction callback, then NULL. */
    sampler_derivative_callback_t derivative_callback; /**< Optional borrowed derivative callback, then NULL. */
    void *argument; /**< Borrowed callback context during construction, then NULL. */
};

/**
 * @brief Refine an initial grid by descending estimated error and restore parameter order.
 * @param sampler Borrowed mutable constructor state owning intervals + 1 ordered initial points.
 * @return True for a complete ordered dataset; false on allocation, evaluation-limit, callback or computation
 * failure. Partial points remain owned by sampler and must be discarded with sampler_free(). Depth-limited edges
 * remain disconnected. No callback context or point view escapes construction; concurrent access is unsupported.
 */
bool sampler_refine(sampler_t *sampler);

/**
 * @brief Evaluate a temporary point under the current computation scope and hard callback limit.
 * @param sampler Borrowed mutable constructor state with a live callback and context.
 * @param parameter Borrowed numerical parameter, cloned for the output; not consumed.
 * @param point Required output record, initialised even on failure; release with sampler_point_clear().
 * @return True for a value or gap; false with E2BIG, callback errno, allocation/range or computation-stopping errors.
 * The output owns callback results. Calls are synchronous and require exclusive constructor access.
 */
bool sampler_evaluate(sampler_t *sampler, number_t parameter, sampler_point_t *point);

/**
 * @brief Append a copied point, detaching its owned values from the current numeric scope.
 * @param sampler Borrowed mutable constructor state; its record allocation may move.
 * @param point Borrowed record outside sampler's allocation; remains caller-owned and unchanged.
 * @param disconnect Force a break before the copy; invalid neighbouring points also force breaks.
 * @return True after storing an independent copy; false on size or allocation failure, preserving the input.
 * Release the complete dataset with sampler_free(); existing borrowed point views can expire on success.
 */
bool sampler_append(sampler_t *sampler, const sampler_point_t *point, bool disconnect);

/**
 * @brief Release a temporary point's owned numerical members.
 * @param point Required initialised owned record; its members become invalid after release.
 * @return Nothing. Never pass a borrowed sampler_point() record or clear a point concurrently with its use.
 */
void sampler_point_clear(sampler_point_t *point);

#endif
