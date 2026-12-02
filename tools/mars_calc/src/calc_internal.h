/**
 * @file calc_internal.h
 * @brief Private operation dispatch and numeric parser boundary for the calculator controller.
 *
 * Only calculator implementation files consume this interface. Application callers use calc_engine.h.
 * Operations return owned number_t handles; parsing borrows both input and the previous result.
 */
#if !defined(MARS_CALC_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_CALC_INTERNAL_ACCESS immediately before including calc_internal.h"
#endif
#ifndef MARS_CALC_INTERNAL_H
#define MARS_CALC_INTERNAL_H

#include "calc_engine.h"
#include "calc_functions.h"

/** @brief Angular treatment recorded once in the generated catalogue. */
typedef enum {
    CALC_ANGLE_NONE, /**< Dimensionless or otherwise unaffected by the angular convention. */
    CALC_ANGLE_INPUT_0, /**< The first argument is a circular angle. */
    CALC_ANGLE_INPUT_1, /**< The second argument is a circular angle, as in general Clausen. */
    CALC_ANGLE_OUTPUT, /**< The native result is a radian angle. */
    CALC_ANGLE_DMS, /**< The native result is decimal degrees constructed from DMS input. */
    CALC_ANGLE_SIN, /**< First-argument circular sin; exact degree quadrants have a direct table value. */
    CALC_ANGLE_COS, /**< First-argument circular cos; exact degree quadrants have a direct table value. */
    CALC_ANGLE_TAN, /**< First-argument circular tan; exact degree quadrants have a direct table value. */
    CALC_ANGLE_SEC, /**< First-argument circular sec; exact degree quadrants have a direct table value. */
    CALC_ANGLE_COSEC, /**< First-argument circular cosec; exact degree quadrants have a direct table value. */
    CALC_ANGLE_COT, /**< First-argument circular cot; exact degree quadrants have a direct table value. */
    CALC_ANGLE_VERSIN, /**< First-argument circular versin; exact degree quadrants have a direct table value. */
    CALC_ANGLE_VERCOS, /**< First-argument circular vercos; exact degree quadrants have a direct table value. */
    CALC_ANGLE_COVERSIN, /**< First-argument circular coversin; exact degree quadrants have a direct table value. */
    CALC_ANGLE_COVERCOS, /**< First-argument circular covercos; exact degree quadrants have a direct table value. */
    CALC_ANGLE_HAVERSIN, /**< First-argument circular haversin; exact degree quadrants have a direct table value. */
    CALC_ANGLE_HAVERCOS, /**< First-argument circular havercos; exact degree quadrants have a direct table value. */
    CALC_ANGLE_HACOVERSIN, /**< First-argument circular hacoversin; exact degree quadrants have a direct table value. */
    CALC_ANGLE_HACOVERCOS /**< First-argument circular hacovercos; exact degree quadrants have a direct table value. */
} calc_angle_role_t;

/** @brief Typed numerical operation; the compact perfect-hash table is private to generated calc_catalog.c. */
typedef struct {
    calc_function_t info; /**< Immutable public discovery metadata. */
    unsigned dispatch; /**< Typed callback selector, 0–7 for fixed arity or 8 for variable arity. */
    calc_angle_role_t angle; /**< Input or output conversion policy; native mathematics always uses radians. */
    union {
        number_t (*f0)(void); /**< Zero-argument constructor. */
        number_t (*f1)(number_t); /**< One-argument function. */
        number_t (*f2)(number_t, number_t); /**< Two-argument function. */
        number_t (*f3)(number_t, number_t, number_t); /**< Three-argument function. */
        number_t (*f4)(number_t, number_t, number_t, number_t); /**< Four-argument function. */
        number_t (*f5)(number_t, number_t, number_t, number_t, number_t); /**< Five-argument function. */
        number_t (*f6)(number_t, number_t, number_t, number_t, number_t, number_t); /**< Six-argument function. */
        number_t (*f7)(number_t, number_t, number_t, number_t, number_t, number_t, number_t); /**< Seven arguments. */
        number_t (*fv)(const number_t *, unsigned); /**< Bounded variable-argument function. */
    } call; /**< Active callback selected by dispatch; numerical inputs are borrowed. */
} calc_operation_t;

/**
 * @brief Look up a case-sensitive operation with a compact perfect hash and a final name check.
 * @param name Borrowed NUL-terminated name.
 * @return Process-lifetime descriptor, or NULL for an unknown name; no allocation occurs.
 */
const calc_operation_t *calc_operation_find(const char *name);

/**
 * @brief Execute a validated operation without consuming its arguments.
 * Approximate arguments use temporary copies at the caller's current working precision; exact values are retained.
 * @param operation Borrowed descriptor. @param arguments Borrowed count-element array, or NULL for zero arguments.
 * @param count Actual argument count, validated against the descriptor.
 * @param angles Selected angular convention, applied only to catalogue-marked circular arguments/results.
 * @return Owned result released with num_destroy(), or NUM_NAN on invalid input, excessive powers or failure.
 */
number_t calc_operation_run(const calc_operation_t *operation, const number_t *arguments, unsigned count,
                            calc_angle_mode_t angles);

/**
 * @brief Borrow a generated operation by alphabetical catalogue position.
 * @param index Zero-based position.
 * @return Process-lifetime operation, or NULL outside the catalogue; no allocation occurs.
 */
const calc_operation_t *calc_operation_at(size_t index);

/**
 * @brief Parse and evaluate bounded numeric infix input at the caller-selected precision.
 * @param input Borrowed text, at most CALC_INPUT_LIMIT bytes. @param previous Borrowed previous result for ans.
 * @param error Required output for a borrowed static diagnostic; NULL text on success.
 * @param angles Angular convention shared by every nested function call.
 * @return Owned number released with num_destroy(), or NUM_NAN on failure; no calculator state is changed.
 */
number_t calc_parse(const char *input, number_t previous, const char **error, calc_angle_mode_t angles);

/**
 * @brief Borrow the stored answer for module-owned formatting without cloning its payload.
 * @param calculator Borrowed state, accessed exclusively during the call and subsequent formatting.
 * @return Shallow borrowed value valid until the next mutation; NUM_NAN without an answer. Never destroy this handle.
 */
number_t calc_borrow_result(const calc_t *calculator);

#endif
