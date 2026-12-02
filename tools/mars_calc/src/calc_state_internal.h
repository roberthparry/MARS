/**
 * @file calc_state_internal.h
 * @brief Owning calculator values shared only by the controller and session persistence implementation.
 *
 * Operands and undo snapshots own their numeric handles. Application callers use calc_engine.h; session
 * decoding constructs a separate controller and publishes it only after the complete record validates.
 */
#if !defined(MARS_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_INTERNAL_ACCESS immediately before including calc_state_internal.h"
#endif
#ifndef MARS_CALC_STATE_INTERNAL_H
#define MARS_CALC_STATE_INTERNAL_H

#include "calc_engine.h"

/** @brief Maximum retained undo snapshots; new actions evict the oldest. */
enum { CALC_UNDO_LIMIT = 16 };

/** @brief One independently owned set of calculator operands and registers. */
typedef struct _calc_values_t {
    number_t stack[CALC_STACK_LIMIT]; /**< Owning operands in bottom-to-top order. */
    number_t result; /**< Owning answer when has_result is true. */
    number_t memory; /**< Owning memory register when has_memory is true. */
    size_t count; /**< Number of live stack operands. */
    bool has_result; /**< Whether the answer owns a live value. */
    bool has_memory; /**< Whether the memory register owns a live value. */
} calc_values_t;

/** @brief Private controller storage; confine each instance to one thread at a time. */
struct _calc_t {
    calc_values_t values; /**< Current owning values. */
    calc_values_t *undo[CALC_UNDO_LIMIT]; /**< Owning snapshots, oldest first. */
    unsigned undo_count; /**< Number of live snapshots. */
    unsigned precision; /**< Selected working precision in bits. */
    calc_mode_t mode; /**< Infix or RPN entry. */
    calc_angle_mode_t angles; /**< Circular angle convention. */
    const char *error; /**< Borrowed static diagnostic, never serialised as a calculation. */
};

#endif
