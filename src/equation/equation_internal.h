/**
 * @file equation_internal.h
 * @brief Private algebraic solver construction and polynomial helpers.
 *
 * Declares equation-owned binding construction, coefficient matching and specialised solution paths. It extends
 * the controlled shared equation interface for implementation units inside the equation module.
 * Native presentation entry points also share optional semantic binding colours with the owning format adapter.
 *
 * This header is an implementation detail under src/, not an installed public API. Keep its consumers within the
 * documented module boundary and preserve any explicit internal-access guards.
 */

#ifndef EQUATION_INTERNAL_H
#define EQUATION_INTERNAL_H

#if !defined(MARS_EQUATION_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Private header requires MARS_EQUATION_INTERNAL_ACCESS."
#endif

#include <stdbool.h>
#include <stddef.h>

#include "equation-t.h"
#include "number-t.h"

#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_SHARED_EQUATION_INTERNAL_ACCESS
#include "internal/equation_internal.h"

/**
 * @brief Borrow an equation body's outer envelope and optional binding declarations.
 * @param text Borrowed source kept alive while either output view is used; never modified or retained.
 * @param[out] body Required output receiving the trimmed body, without outer braces or bindings.
 * @param[out] bindings Required output receiving a borrowed binding view, or an empty view if absent.
 * @param[out] has_bindings Required output distinguishing an explicit binding bar from an absent one.
 * @return True on success; false for invalid arguments, empty input or an invalid outer wrapper.
 * @note No ownership transfers and no expression or binding is evaluated. Outputs require no release.
 */
bool equ_input_parts(const string_t *text, string_view_t *body, string_view_t *bindings, bool *has_bindings);

equation_t *equ_new_with_owned_bindings(const expr_t *lhs, const expr_t *rhs, expr_bindings_t *bindings);

/**
 * @brief Construct a reduced problem while reserving every original binding name.
 * @param source Borrowed original problem, or NULL; no side or binding is changed.
 * @param lhs Borrowed reduced left side, retained on success.
 * @param rhs Borrowed reduced right side, retained on success.
 * @return Owned reduced equation released with equ_free(), or NULL on invalid sides or allocation failure.
 * @note Inferred live symbols take precedence; original names remain reserved even when algebra removes them.
 */
equation_t *equ_reduction_new(const equation_t *source, const expr_t *lhs, const expr_t *rhs);

/**
 * @brief Reduce rational offsets, common numerical scales and shared numerical denominators across an equality.
 * @param[in,out] lhs Required pointer to an owned left side, replaced and released only on success.
 * @param[in,out] rhs Required pointer to an independently owned right side, similarly replaced on success.
 * @return True after equivalent reduction; false for unchanged, unsupported or invalid input, or allocation
 * failure, leaving both sides untouched. One side must be rational; the other is bounded to sixty-four
 * additive terms and depth thirty-two. A two-term factored relation clears rational denominators and moves its
 * companion term across the equality, factoring integer content. Otherwise unrelated terms retain separate
 * reduced fractions and factored numerators.
 * Affine rational shifts expose constant contributions; factored dependent corrections follow principal terms.
 * Only non-zero rational factors are removed; domains and live symbols
 * are retained. The caller owns both resulting graphs and releases them with expr_free().
 */
bool equ_reduce_rational_sides(expr_t **lhs, expr_t **rhs);

struct _expr_function_temporaries_t;

/** @brief Reserve and report one solver attempt, search seed or numerical iteration in the current scope. */
bool equ_computation_step(const char *stage);

/** @brief Poll the current scope before fallback or publishing solutions; no work is reserved. */
bool equ_computation_active(void);

/**
 * @brief Render solution centres and offsets with structural symmetry and shared denominators.
 * @param plan Required borrowed temporary-binding plan.
 * @param rows Borrowed centre/offset pairs, preceded by a lone root when count is odd.
 * @param count Number of entries in rows, at most sixteen.
 * @param style Unbound expression or LaTeX output style.
 * @param rendered Zero-initialised output array; caller frees every populated string, even on failure.
 * @return True on success; false on allocation failure or invalid count.
 */
bool equ_solution_pairs_text(const struct _expr_function_temporaries_t *plan, const expr_t *const *rows,
                             size_t count, style_t style, string_t **rendered);

int equ_set_display_TeX(equation_t *equation, const string_t *lhs, const string_t *rhs);
const string_t *equ_lhs_display_TeX(const equation_t *equation);

/**
 * @brief Borrow an equation's optional custom right-side mathematical notation.
 * @param[in] equation Borrowed equation, not changed; NULL is accepted.
 * @return Borrowed notation, or NULL when absent. Do not free it; metadata changes or equ_free() invalidate it.
 * Mutable equation access requires external synchronisation.
 */
const string_t *equ_rhs_display_TeX(const equation_t *equation);

const string_t *equ_lhs_display_unbound(const equation_t *equation);
const string_t *equ_rhs_display_unbound(const equation_t *equation);
void equ_set_power_series_domain(equation_t *equation, bool power_series);

/**
 * @brief Read the equation's exact-fraction presentation preference.
 * @param[in] equation Borrowed equation, or NULL; no ownership transfers.
 * @return True when its exact coefficients must stay fractional, or false for NULL or the default preference.
 * @note Only equation rendering and its semantic provider consume this module-private query.
 */
bool equ_fractional_coefficients(const equation_t *equation);

bool equ_match_quadratic_expr(const expr_t *expr, const expr_t *wrt, number_t *constant_out, number_t *linear_out,
                              number_t *quadratic_out);

bool equ_match_symbolic_linear_expr(const expr_t *expr, const expr_t *wrt, expr_t **constant_out, expr_t **linear_out);

bool equ_match_symbolic_cubic_expr(const expr_t *expr, const expr_t *wrt, expr_t **constant_out, expr_t **linear_out,
                                   expr_t **quadratic_out, expr_t **cubic_out);

bool equ_match_symbolic_quartic_expr(const expr_t *expr, const expr_t *wrt, expr_t **constant_out, expr_t **linear_out,
                                     expr_t **quadratic_out, expr_t **cubic_out, expr_t **quartic_out);

bool equ_match_symbolic_polynomial_alloc(const expr_t *expr, const expr_t *wrt, expr_t ***coefficients_out,
                                         size_t *degree_out);
bool equ_collect_symbolic_polynomial_alloc(const expr_t *expr, const expr_t *wrt, expr_t ***coefficients_out,
                                           size_t *degree_out);

bool equ_match_polynomial_expr(const expr_t *expr, const expr_t *wrt, size_t max_degree, number_t *coeffs_out);

/**
 * @brief Copy a polynomial root seed into bounded floating-point iteration storage.
 * @param value Borrowed real or complex seed, unchanged and never retained.
 * @return Independent real or complex floating-point value, released with num_destroy(), or an invalid
 * handle for invalid input, conversion or allocation failure. Uses the greater of the current default
 * and source precisions without changing either; exact coefficient certification remains separate.
 * Independent calls are reentrant when the process-wide default precision is stable.
 */
number_t equ_polynomial_numeric_seed(number_t value);

bool equ_polynomial_coefficients_real(const number_t *coeffs, size_t degree);

bool equ_polynomial_root_effectively_real(number_t root, number_t tolerance);

void equ_polynomial_deflate_conjugate_pair(const number_t *coeffs, size_t degree, number_t root, number_t *deflated);

int equ_append_solution_value(const expr_t *wrt, number_t value, equation_solutions_t *solutions);

int equ_append_solution_expr(const expr_t *wrt, const expr_t *rhs, equation_solutions_t *solutions);

/* Propose a rational approximation without claiming that it is an exact root or coefficient. */
number_t equ_polynomial_rational_candidate(number_t value);

/**
 * @brief Invert a principal square root, exponential or logarithm on either isolated equation side.
 * @param equation Borrowed source equation; its sides and bindings are not modified.
 * @param wrt Borrowed variable to isolate.
 * @param solutions Borrowed collection receiving reduced solutions or a proved-empty status.
 * @return Zero after a handled reduction, one when inapplicable, or minus one on allocation or computation failure.
 * @note Square-root targets must have a known principal-root range. Positive real constant bases retain their
 * principal inverse. Finite non-zero negative or complex bases produce the complete integer logarithmic family.
 */
int equ_try_solve_unary_inverse(const equation_t *equation, const expr_t *wrt, equation_solutions_t *solutions);

/**
 * @brief Invert gamma or log gamma on both positive branches when the authored domain proves a positive argument.
 * @param source Borrowed original equation, preserving reserved binding names during reduction.
 * @param dependent Borrowed isolated function expression containing wrt.
 * @param target Borrowed independent target expression.
 * @param wrt Borrowed coordinate to solve for; no binding value is changed.
 * @param domain Borrowed accumulated where restrictions used to prove the argument is positive and real.
 * @param solutions Borrowed output receiving every branch, or a proved-empty positive-domain result.
 * @return Zero when handled, one when inapplicable or unsupported, or minus one on allocation or computation failure.
 * The caller must substitute each result into domain and retain or check its remaining restrictions.
 */
int equ_solve_positive_gamma(const equation_t *source, const expr_t *dependent, const expr_t *target,
                             const expr_t *wrt, const expr_t *domain, equation_solutions_t *solutions);

/**
 * @brief Isolate a coordinate through affine arithmetic and principal unary operations with retained domains.
 * @param equation Borrowed source equation; sides, bindings and values remain unchanged.
 * @param wrt Borrowed coordinate to isolate, occurring on exactly one side of the equation.
 * @param solutions Borrowed output receiving a guarded solution or a proved-empty status.
 * @return Zero when handled, one for an unsupported chain, or minus one on allocation or computation failure.
 * @note Principal-root and inverse-hyperbolic restrictions remain native expression conditions. No ownership transfers.
 */
int equ_try_solve_guarded_inverse(const equation_t *equation, const expr_t *wrt, equation_solutions_t *solutions);

/**
 * @brief Choose the name of a fresh integer parameter for a symbolic solution family.
 * @param[in] equation Borrowed source whose binding names must be avoided; no bindings are modified.
 * @return Borrowed static identifier valid for the process lifetime; do not free it.
 * @note Used only by equation-owned symbolic solvers. The bounded name preference list requires no allocation.
 */
const char *equ_branch_parameter_name(const equation_t *equation);

int equ_try_solve_cubic(const equation_t *equation, const expr_t *wrt, equation_solutions_t *solutions);

int equ_try_solve_quartic(const equation_t *equation, const expr_t *wrt, equation_solutions_t *solutions);

int equ_try_quartic_radicals(const number_t *coeffs, const expr_t *wrt, equation_solutions_t *solutions);

int equ_try_solve_quintic(const equation_t *equation, const expr_t *wrt, equation_solutions_t *solutions);

int equ_try_solve_general_polynomial(const equation_t *equation, const expr_t *wrt, equation_solutions_t *solutions);

int equ_solve_numeric_into(const equation_t *equation, expr_bindings_t *bindings,
                           const expr_goal_seek_options_t *options, equation_solutions_t *solutions);

expr_bindings_t *equ_bindings_borrow(const equation_t *equation);

/* Return one when inapplicable, zero after a bounded search, or minus one on allocation failure. */
int equ_try_search_zeta_roots(const equation_t *equation, equation_solutions_t *solutions);

/**
 * @brief Allocate an empty equation-owned solution collection for a native solving strategy.
 * @return Independently owned empty collection, released with equ_solutions_free(), or NULL on allocation failure.
 * No graph or numeric state is retained or changed; independent allocations may run concurrently.
 */
equation_solutions_t *equ_solutions_new(void);

/**
 * @brief Create an owned equation notation snapshot, released with TeX_context_free.
 * @param value Borrowed matrix or equation to copy into the semantic snapshot; the source remains unchanged.
 * @return Owned rendering context released with TeX_context_free, or NULL on invalid input or failure.
 */
TeX_context_t *equ_TeX_context(const equation_t *value);

/**
 * @brief Snapshot both equation sides in a borrowed builder.
 * @param build Borrowed semantic snapshot builder; it owns all nodes added by this call.
 * @param value Borrowed matrix or equation to copy into the semantic snapshot; the source remains unchanged.
 * @return Model-owned semantic node, or NULL on invalid input or allocation failure; do not free it individually.
 */
const TeX_model_node_t *notation_build_equation(notation_build_t *build, const equation_t *value);

#endif
