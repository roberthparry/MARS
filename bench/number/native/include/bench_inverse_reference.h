/**
 * @file bench_inverse_reference.h
 * @brief Controlled benchmark compositions for reciprocal functions and their inverses.
 *
 * The elementary benchmark and its reference-validation test share this declaration-only interface.
 * MPFR/MPC inputs, temporaries, callback selection and expected values remain private. These reference
 * routines never enter the independent numerical archive. Public numerical callers use number2-t.h.
 */
#pragma once
#if !defined(MARS_NUMBER2_BENCH_REFERENCE_INTERNAL_ACCESS)
#error "Define MARS_NUMBER2_BENCH_REFERENCE_INTERNAL_ACCESS immediately before this header"
#endif

#include <stdbool.h>
#include <stddef.h>

/** @brief Reciprocal and inverse composition identities, distinct from numerical implementation dispatch. */
typedef enum _bench_inverse_kind_t {
    BENCH_INVERSE_NONE,    /**< No composition reference. */
    BENCH_INVERSE_ASEC,    /**< acos(1/z). */
    BENCH_INVERSE_ACOSEC,  /**< asin(1/z). */
    BENCH_INVERSE_ACOT,    /**< Real atan2(1,x), or the matching complex logarithmic branch. */
    BENCH_INVERSE_ASECH,   /**< acosh(1/z). */
    BENCH_INVERSE_ACOSECH, /**< asinh(1/z). */
    BENCH_INVERSE_ACOTH,   /**< atanh(1/z). */
    BENCH_INVERSE_SEC,     /**< 1/cos(z). */
    BENCH_INVERSE_COSEC,   /**< 1/sin(z). */
    BENCH_INVERSE_COT,     /**< 1/tan(z). */
    BENCH_INVERSE_SECH,    /**< 1/cosh(z). */
    BENCH_INVERSE_COSECH,  /**< 1/sinh(z). */
    BENCH_INVERSE_COTH,    /**< 1/tanh(z). */
    BENCH_INVERSE_COUNT    /**< Exclusive identity bound. */
} bench_inverse_kind_t;

/** @brief Opaque fixture owning reference inputs, outputs, constants and reusable work storage. */
typedef struct _bench_inverse_t bench_inverse_t;

/**
 * @brief Build a matching-precision reference and verify its guard budget outside timed intervals.
 * @param kind Valid composition identity, excluding NONE.
 * @param bits Required result and captured-input precision, at least two bits.
 * @param real Native binary64 real component, captured before reference evaluation.
 * @param imaginary Native binary64 imaginary component, ignored for a real input.
 * @param complex_input True for explicit complex input; real-domain failures otherwise promote to MPC.
 * @return Owned fixture released with bench_inverse_free(), or NULL for invalid/non-finite input/result.
 * Independent high-precision evaluations must agree. The least budget in 0,4,8,16,... that reproduces
 * that rounded answer is retained. This favours a fast reference on the measured fixture, without
 * claiming a universal correct-rounding proof for the composition. No Number2 result guides selection.
 * Independent fixtures are reentrant; one fixture must not be evaluated concurrently.
 */
bench_inverse_t *bench_inverse_new(bench_inverse_kind_t kind, size_t bits, double real, double imaginary,
                                  bool complex_input);

/**
 * @brief Release all reference storage.
 * @param reference Owned fixture or NULL; borrowed query results expire after this call.
 * @return Nothing. Double release is invalid; separate fixtures may be released concurrently.
 */
void bench_inverse_free(bench_inverse_t *reference);

/**
 * @brief Query whether this reference uses MPC, including promotion from a real input.
 * @param reference Borrowed live fixture, unchanged and never retained.
 * @return True for MPC, false for MPFR or NULL; no allocation occurs.
 */
bool bench_inverse_complex(const bench_inverse_t *reference);

/**
 * @brief Query the verified extra precision used by the timed composition.
 * @param reference Borrowed live fixture, unchanged and never retained.
 * @return Extra bits beyond the result budget, or zero for NULL; no allocation occurs.
 */
size_t bench_inverse_guard(const bench_inverse_t *reference);

/**
 * @brief Execute one composition with a complete owned-result lifetime or reusable outputs.
 * @param reference Borrowed mutable fixture; its captured inputs and expected answer remain unchanged.
 * @param owning True to create and release both result and guarded workspace during this call;
 * false to reuse both. Mathematical constants are cached in either case, as in Number2.
 * @return Nothing. The fixture must have been validated successfully. This function performs no text
 * conversion or accuracy check inside its timed work and must not run concurrently on one fixture.
 */
void bench_inverse_run(bench_inverse_t *reference, bool owning);

/**
 * @brief Check decimal component text against the independent rounded reference outside timing.
 * @param reference Borrowed fixture, whose reusable result storage is overwritten.
 * @param real Borrowed decimal real-component text, never retained.
 * @param imaginary Borrowed decimal imaginary-component text; required only for an MPC reference.
 * @return True when both the supplied value and the timed composition agree with the expected answer,
 * including signed zeros; false for invalid arguments, text or a numerical discrepancy.
 */
bool bench_inverse_matches(bench_inverse_t *reference, const char *real, const char *imaginary);
