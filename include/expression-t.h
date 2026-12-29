/**
 * @file expression-t.h
 * @brief Lazy, vtable-driven, reference-counted differentiable value type.
 *
 * This is MARS's symbolic mathematics layer: expr_t graphs represent constants,
 * variables and compositions of mathematical operations. Facilities include text
 * parsing, bindings, simplification, numerical evaluation, differentiation and
 * supported symbolic integration, summation and transforms, with expression,
 * function and LaTeX output.
 * Selected special-function inverse nodes retain branch restrictions, implicit derivatives and inverse primitives.
 * Gamma and log gamma include indexed increasing and decreasing positive inverse branches.
 * Forward and inverse operations share operator properties; implicit differentiation reuses the forward
 * operation's existing derivative and preserves singularities where that derivative vanishes.
 *
 * Use this module when a calculation must retain its algebra or depend on symbols,
 * rather than immediately produce a number_t value. It supplies the expressions
 * used by equation, differential-equation and symbolic matrix operations. Symbolic
 * operations have mathematical domain restrictions and do not cover every possible
 * closed-form problem.
 * The separate expr_context module, exposed through the expr_context-t.h public
 * header, owns assumptions and binding snapshots for context-dependent display
 * simplification without changing this graph.
 * Scoped computation_run() controls cooperative evaluation and symbolic checkpoints.
 * On a false scope result, discard its outputs; stopped work does not publish partial
 * value or derivative caches. Individual numerical primitives remain non-interruptible.
 *
 * Ownership rules:
 *   • Constructors and derivative builders normally return owning handles, released with expr_free().
 *     Exception: expr_create_nth_deriv(0, ...) returns its borrowed input unchanged.
 *
 *   • All arithmetic and mathematical functions (expr_add, expr_mul, expr_sin, …) also
 *     return owning handles. The caller must expr_free() them.
 *
 *   • expr_get_deriv() returns a *borrowed* view. The caller must NOT free it.
 *
 * Internally, each expr_t is a node in a reference-counted DAG.
 * Primal numeric values, cached results, and derivative outputs are all
 * represented with `number_t`.
 *
 * Allocation: core node allocation aborts on exhaustion; documented NULL results do not guarantee recoverable OOM.
 *
 * Threading:
 *   • expr_t is currently a single-threaded type.
 *   • Do not read, evaluate, differentiate, or mutate the same DAG from
 *     multiple threads concurrently without external synchronisation.
 *
 * Including this header also enables FMT() selection through the module-owned fmt_arg_expression() adapter.
 */

#ifndef MARS_EXPRESSION_H
#define MARS_EXPRESSION_H

#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

#include "attributes-t.h"
#include "string-t.h"
#include "format-t.h"
#include "number-t.h"

/** @brief Opaque reference-counted expression graph node. */
typedef struct _expr_t expr_t;

/** @brief Opaque symbol bindings produced while parsing an expression. */
typedef struct _expr_bindings_t expr_bindings_t;

/**
 * @brief Canonical differentiable singleton constants.
 *
 * These are process-lifetime constant nodes. `EXPR_LN10` evaluates to the
 * current `number_t` ln(10) constant at the library default precision.
 */
extern const expr_t *const EXPR_ZERO;
extern const expr_t *const EXPR_ONE;
extern const expr_t *const EXPR_LN10;

/* ------------------------------------------------------------------------- */
/* Constructors — constants                                                  */
/* ------------------------------------------------------------------------- */

/**
 * @brief Create a constant node from a `number_t` value.
 *
 * Constants have no variable binding; their derivative is always zero.
 * Returns an owning handle; caller must call expr_free() exactly once.
 *
 * @param x Initial numerical value; cloned, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_const(number_t x);

/**
 * @brief Create a named constant node from a `number_t` value.
 *
 * Behaves like `expr_new_const()` but attaches a symbolic name used in
 * expr_to_text() output and debug printing. @p name is copied.
 * Returns an owning handle; caller must call expr_free() exactly once.
 *
 * @param x Initial numerical value; cloned, not consumed.
 * @param name Borrowed name, normalised and copied; NULL leaves the node unnamed or removes its name.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_named_const(number_t x, const char *name);

/**
 * @brief Create a named constant node from string text.
 *
 * This is the string_t-based counterpart to expr_new_named_const(). The name
 * is borrowed, normalised, and copied into the expression node.
 *
 * @param x Initial numerical value; cloned, not consumed.
 * @param name Borrowed name, normalised and copied; NULL leaves the node unnamed or removes its name.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_named_const_text(number_t x, const string_t *name);

/* ------------------------------------------------------------------------- */
/* Constructors — variables                                                  */
/* ------------------------------------------------------------------------- */

/**
 * @brief Create a variable node from a `number_t` value.
 *
 * Variables are leaf nodes whose value can be updated via `expr_set_val()`.
 * Derivative of a variable with respect to itself is 1.
 * Returns an owning handle; caller must call expr_free() exactly once.
 *
 * @param x Initial numerical value; cloned, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_var(number_t x);

/**
 * @brief Create a named variable node from a `number_t` value.
 *
 * Behaves like `expr_new_var()` but attaches a symbolic name used in
 * expr_to_text() output and debug printing. @p name is copied.
 * Returns an owning handle; caller must call expr_free() exactly once.
 *
 * @param x Initial numerical value; cloned, not consumed.
 * @param name Borrowed name, normalised and copied; NULL leaves the node unnamed or removes its name.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_named_var(number_t x, const char *name);

/**
 * @brief Create a named variable node from string text.
 *
 * This is the string_t-based counterpart to expr_new_named_var(). The name is
 * borrowed, normalised, and copied into the expression node.
 *
 * @param x Initial numerical value; cloned, not consumed.
 * @param name Borrowed name, normalised and copied; NULL leaves the node unnamed or removes its name.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_named_var_text(number_t x, const string_t *name);

/* ------------------------------------------------------------------------- */
/* Mutators                                                                  */
/* ------------------------------------------------------------------------- */

/**
 * @brief Update the value of a variable or named-constant node.
 *
 * Sets the node's value and advances the node's internal epoch counter.
 * The next call to expr_eval() on any expression that depends on @p expr will
 * automatically detect the change and recompute. Calling expr_invalidate()
 * before expr_eval() is no longer required.
 *
 * @p expr must be a variable node (created with `expr_new_var()` or
 * `expr_new_named_var()`) or a named constant node created with
 * `expr_new_named_const()`.
 *
 * @param expr Required variable or named-constant node to update; other nodes or NULL cause abort.
 * @param value Borrowed numeric value; copied where stored and never consumed.
 */
void expr_set_val(expr_t *expr, number_t value);

/**
 * @brief Attach or replace the symbolic name of a node.
 *
 * @p name is copied. Passing NULL removes any existing name.
 *
 * @param expr Node whose display name is changed; NULL is harmless.
 * @param name Borrowed name, normalised and copied; NULL leaves the node unnamed or removes its name.
 */
void expr_set_name(expr_t *expr, const char *name);

/**
 * @brief Set the display name from string text.
 *
 * This is the string_t-based counterpart to expr_set_name(). The name is
 * borrowed, normalised, and copied into the expression node.
 *
 * @param expr Node whose display name is changed; NULL is harmless.
 * @param name Borrowed name, normalised and copied; NULL leaves the node unnamed or removes its name.
 */
void expr_set_name_text(expr_t *expr, const string_t *name);

/* ------------------------------------------------------------------------- */
/* Accessors                                                                 */
/* ------------------------------------------------------------------------- */

/**
 * @brief Return the current primal value of a node as an owning `number_t`.
 *
 * This function evaluates the node if required and returns the current
 * primal value. Use `expr_eval()` when you want that intent to be explicit;
 * `expr_get_val()` is a convenient accessor that still returns an owning
 * `number_t`. The returned value does not alias internal node storage; the
 * caller owns it and must later release it with num_destroy().
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned numerical value; release with num_destroy. Undefined evaluation can yield a NaN value.
 */
number_t expr_get_val(const expr_t *expr);

/**
 * @brief Get the derivative ∂expr/∂wrt (borrowed).
 *
 * The returned pointer is owned by @p expr and must NOT be freed by the caller.
 * The result is cached keyed by @p wrt, so repeated calls are cheap.
 * @p wrt must be a variable node that appears in the DAG rooted at @p expr.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt Borrowed variable node with respect to which the operation is performed.
 * @return Borrowed cached derivative owned by expr; do not free it. May be NULL when no derivative is available.
 */
const expr_t *expr_get_deriv(const expr_t *expr, const expr_t *wrt);

/**
 * @brief Return true when @p expr is a variable node.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return True for a variable node; false otherwise, including NULL.
 */
bool expr_is_variable(const expr_t *expr);

/**
 * @brief Borrow the symbolic display name attached to @p expr, if any.
 *
 * The returned pointer is owned by @p expr and remains valid only while that
 * expression node remains alive and unchanged.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Borrowed name valid while the node remains alive and unchanged, or NULL when unnamed or given NULL.
 */
const char *expr_symbol_name(const expr_t *expr);

/* ------------------------------------------------------------------------- */
/* Evaluation                                                                */
/* ------------------------------------------------------------------------- */

/**
 * @brief Evaluate the node, updating the cached primal value.
 *
 * Traverses the DAG recursively, recomputing any nodes whose cache is
 * stale. The result is stored in the node's cache and also returned as an
 * owning `number_t` value for the caller.
 * The returned value keeps this evaluation's precision when the default later changes;
 * another evaluation can recompute the expression at the new precision.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned numerical value; release with num_destroy. Undefined evaluation can yield a NaN value.
 */
number_t expr_eval(const expr_t *expr);

/**
 * @brief Evaluate a scalar expression and compute derivatives with respect to
 *        several variables.
 *
 * This reverse-mode routine evaluates @p expr once and computes derivatives with respect to the variable nodes listed
 * in @p vars. It is useful when one scalar output depends on many input variables, because all requested derivatives
 * can be obtained in a single reverse pass over the expression DAG. It is separate from symbolic differentiation and
 * from any forward-mode directional-derivative evaluation.
 *
 * @p expr must be a scalar expression DAG. @p vars points to an array of
 * variable nodes whose derivatives are desired; entries not present in the DAG
 * receive a derivative of zero. The order of @p derivs_out matches the order of
 * @p vars.
 *
 * @param expr       Expression whose value and derivatives are required.
 * @param nvars      Number of entries in @p vars and @p derivs_out.
 * @param vars       Variable nodes with respect to which derivatives are taken.
 * @param value_out  Optional destination for the owning primal value of @p expr.
 * @param derivs_out Optional output array of length @p nvars for owning
 *                   derivative values.
 * @return           0 on success, non-zero on invalid input or allocation
 *                   failure while building the result array.
 *
 * On success, any non-NULL outputs receive owning `number_t` values that the
 * caller must later release with num_destroy().
 */
int expr_eval_derivatives(const expr_t *expr, size_t nvars, const expr_t *const *vars, number_t *value_out,
                          number_t *derivs_out);

/* ------------------------------------------------------------------------- */
/* Goal seek                                                                 */
/* ------------------------------------------------------------------------- */

/**
 * @brief Options for expr_goal_seek().
 *
 * Zero-valued fields select library defaults. @p tolerance may be left as
 * zero/invalid to derive a significant-digits tolerance of roughly
 * max(1, abs(target)) * 10^-precision_digits.
 */
typedef struct {
    size_t precision_digits; /**< Requested decimal digits; zero selects the library default. */
    size_t max_iterations; /**< Iteration limit; zero selects a limit based on the requested precision. */
    bool allow_complex; /**< Permit complex Newton iteration if a real-valued solve fails. */
    bool simplify_result; /**< Simplify the returned expression when possible. */
    number_t tolerance; /**< Borrowed residual bound; finite, non-zero values override the derived tolerance. */
} _expr_goal_seek_options_t, expr_goal_seek_options_t;

/**
 * @brief Result returned by expr_goal_seek().
 *
 * expr_goal_seek() updates the supplied binding nodes in place. @p bindings is
 * therefore a borrowed echo of the input bindings pointer, not an owning copy.
 *
 * @p expr, @p value, and @p residual are owning outputs and must be released
 * with expr_goal_seek_result_clear().
 */
typedef struct {
    expr_t *expr; /**< Owned expression reference; released by expr_goal_seek_result_clear(). */
    expr_bindings_t *bindings; /**< Borrowed input binding table, whose variable values were updated in place. */
    number_t value; /**< Owned expression value at the solution; released by expr_goal_seek_result_clear(). */
    number_t residual; /**< Owned value minus target; released by expr_goal_seek_result_clear(). */
    size_t iterations; /**< Iterations used by the converged solve. */
    bool used_complex; /**< Whether the successful solve used complex Newton iteration. */
    bool converged; /**< Whether the residual met the requested tolerance. */
} _expr_goal_seek_result_t, expr_goal_seek_result_t;

/**
 * @brief Adjust variable bindings so @p expr evaluates to @p target.
 *
 * For one variable, the solver first attempts a real-valued bracketed solve.
 * If that cannot produce a real solution and @p options allows complex solving,
 * it falls back to Newton iteration in the complex plane using automatic
 * derivatives. For several variables, it takes least-norm real Newton steps
 * using the expression gradient.
 *
 * Variables are the non-constant entries in @p bindings. Fixed named constants
 * remain unchanged. Returns 0 on convergence and non-zero on invalid input or
 * failure to converge.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param bindings Required borrowed binding table; variable values are updated in place, including during unsuccessful
 *   attempts.
 * @param target Borrowed numeric target value; not consumed.
 * @param options Optional borrowed solver controls; NULL selects default controls.
 * @param result Required output structure, with no live owned fields; release results with
 *   expr_goal_seek_result_clear.
 * @return Zero on convergence; non-zero for invalid input, failure or lack of convergence.
 */
int expr_goal_seek(expr_t *expr, expr_bindings_t *bindings, number_t target, const expr_goal_seek_options_t *options,
                   expr_goal_seek_result_t *result);

/**
 * @brief Release owning fields in a goal-seek result.
 *
 * @param result Result whose owned fields are released and reset; NULL is harmless.
 */
void expr_goal_seek_result_clear(expr_goal_seek_result_t *result);

/* ------------------------------------------------------------------------- */
/* Derivative creation (owning)                                              */
/* ------------------------------------------------------------------------- */

/**
 * @brief Build a new DAG node representing a derivative of @p expr w.r.t. @p wrt.
 *
 * @p wrt must be a variable node (created with `expr_new_var()` or
 * `expr_new_named_var()`)
 * that appears in the expression DAG rooted at @p expr.  Only the nominated
 * variable contributes a derivative of 1; all other variable nodes contribute 0.
 *
 * Positive-order derivative builders return owning handles; release them with expr_free().
 * The zero-order expr_create_nth_deriv() case returns the borrowed input unchanged.
 * expr_get_deriv() returns a *borrowed* pointer (do NOT free it); the result is
 * cached inside @p expr keyed by @p wrt, so repeated calls are cheap.
 *
 * expr_create_2nd_deriv(expr, wrt1, wrt2) computes ∂²expr/(∂wrt1 ∂wrt2).
 * expr_create_3rd_deriv(expr, wrt1, wrt2, wrt3) computes the mixed third derivative.
 * expr_create_nth_deriv(n, expr, wrt) applies d/d(wrt) n times in succession.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt Borrowed variable node with respect to which the operation is performed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_create_deriv(const expr_t *expr, const expr_t *wrt);

/**
 * @brief Construct the mixed second derivative with respect to wrt1 and wrt2.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt1 Borrowed variable node for the first differentiation.
 * @param wrt2 Borrowed variable node for the second differentiation.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_create_2nd_deriv(const expr_t *expr, const expr_t *wrt1, const expr_t *wrt2);

/**
 * @brief Construct the mixed third derivative with respect to wrt1, wrt2 and wrt3.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt1 Borrowed variable node for the first differentiation.
 * @param wrt2 Borrowed variable node for the second differentiation.
 * @param wrt3 Borrowed variable node for the third differentiation.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_create_3rd_deriv(const expr_t *expr, const expr_t *wrt1, const expr_t *wrt2, const expr_t *wrt3);

/**
 * @brief Construct the nth successive derivative with respect to wrt.
 * @param n Number of successive differentiations; zero returns the input unchanged without retaining it.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt Borrowed variable node with respect to which the operation is performed.
 * @return Owned derivative for n > 0, or NULL on failure; for n = 0, the borrowed input pointer is returned.
 */
expr_t *expr_create_nth_deriv(unsigned int n, const expr_t *expr, const expr_t *wrt);

/* ------------------------------------------------------------------------- */
/* Symbolic integration (owning)                                             */
/* ------------------------------------------------------------------------- */

/**
 * @brief Try to build a symbolic antiderivative of @p expr with respect to @p wrt.
 *
 * Returns an owning expression @c F such that dF/d(@p wrt) equals @p expr for
 * the currently supported rule set. Additive expressions may carry unsupported
 * pieces as unevaluated integral nodes; a fully unsupported non-additive input
 * still returns NULL so callers can fall back to numerical integration.
 *
 * The first rule set intentionally covers simple, reliable cases: constants,
 * sums/differences, constant multiples, powers of the integration variable,
 * reciprocal 1/x, log(x), and affine exp/sin/cos/tan/sinh/cosh/tanh terms.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt Borrowed variable node with respect to which the operation is performed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_integrate(const expr_t *expr, const expr_t *wrt);

/**
 * @brief Build a user-facing indefinite-integral family.
 *
 * Returns the symbolic antiderivative from expr_integrate() plus an arbitrary
 * named constant. The first constant is C, with indexed names chosen if earlier
 * ones already appear in the expression. Outer domain restrictions enclose the
 * whole family, including the integration constant.
 * If no supported primitive is found, retains an unevaluated integral plus the
 * arbitrary constant. Returns NULL for invalid inputs or allocation failure.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt Borrowed variable node with respect to which the operation is performed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_integrate_family(const expr_t *expr, const expr_t *wrt);

/**
 * @brief Create an arbitrary integration constant whose name does not collide with supplied expressions.
 *
 * The returned named constant is selected from C, C_0, C_1, and subsequent indexed names after inspecting
 * @p expr, @p wrt, and @p antiderivative for existing symbols.
 *
 * @return A newly allocated named constant, or NULL on allocation failure.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param wrt Borrowed variable node with respect to which the operation is performed.
 * @param antiderivative Borrowed candidate primitive to scan for existing constant names; may be NULL.
 */
expr_t *expr_new_integration_constant(const expr_t *expr, const expr_t *wrt, const expr_t *antiderivative);

/**
 * @brief Build an unevaluated integral node representing ∫^upper f(t) dt.
 *
 * The node stores the displayed integrand with its dummy variable substituted
 * by @p wrt. Numeric evaluation computes the definite integral from 0 to
 * @p wrt, and differentiation applies the fundamental theorem of calculus
 * with the chain rule.
 *
 * @param integrand Borrowed integrand expression; retained, not consumed.
 * @param wrt Borrowed integration coordinate and upper-endpoint expression; the lower endpoint is zero.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_integral(const expr_t *integrand, const expr_t *wrt);

/**
 * @brief Return an owning copy of @p expr.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_clone(const expr_t *expr);

/**
 * @brief Substitute all references to @p needle in @p expr with @p replacement.
 *
 * Returns an owning expression. Inputs are borrowed and are not consumed.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param needle Borrowed node whose occurrences are to be replaced.
 * @param replacement Borrowed replacement expression; retained where used, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_substitute(const expr_t *expr, const expr_t *needle, const expr_t *replacement);

/**
 * @brief Restrict an expression by the outer domain conditions of another expression.
 *
 * Copies conditions from the outer, possibly nested, @c where wrappers of @p domain;
 * its algebraic body is ignored. Existing conditions on @p expr remain in force.
 * Inputs are borrowed and their binding nodes are retained, so subsequent binding
 * changes remain visible. Returns an owning, unsimplified expression, or NULL for
 * a missing input or a @p domain without an outer domain wrapper.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param domain Borrowed expression whose outer domain wrappers are copied; its algebraic body is ignored.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_with_domain_of(const expr_t *expr, const expr_t *domain);

/**
 * @brief Borrow an expression's algebraic body beneath outer domain wrappers.
 * @param expr Borrowed expression, or NULL; neither modified nor retained.
 * @return Borrowed body, the input itself when unrestricted, or NULL for NULL input. Do not free it.
 * @note The body remains valid only while the source graph is alive and unchanged. This is a presentation query:
 * callers must retain and communicate the original restrictions, and must evaluate the original guarded expression.
 */
const expr_t *expr_domain_body(const expr_t *expr);

/**
 * @brief Return an owning display-oriented simplification of @p expr.
 *
 * This helper expands simple products over sums before simplification so UI
 * clients can present friendlier algebra without walking the expression tree.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_display_simplified(const expr_t *expr);

/**
 * @brief Return an owning fully expanded display form of @p expr.
 *
 * Unlike expr_display_simplified(), this explicitly distributes products when
 * both factors are sums. It is intended for callers that request expanded
 * polynomial or algebraic output. Preserved symbolic coefficients are not
 * replaced by their approximate numerical values during distribution.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_display_expanded(const expr_t *expr);

/**
 * @brief Find a user-facing note about undefined integral bounds, if any.
 *
 * Writes a short explanation into @p out and returns true when a note was
 * found. This is intended for front-ends that display unevaluated integral
 * expressions and want to explain domain failures near their bounds.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param out Required caller-owned writable character buffer.
 * @param out_size Output buffer capacity in bytes, including the terminating NUL.
 * @return True when a note was written; false when no applicable note is found or output is invalid.
 */
bool expr_integral_value_note(const expr_t *expr, char *out, size_t out_size);

/**
 * @brief Report whether @p expr contains an integral operation.
 *
 * Front-ends can use this to distinguish an integral operation that should be
 * evaluated symbolically from an ordinary expression awaiting binding values.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return True if the expression contains an integral operation; false otherwise.
 */
bool expr_contains_integral_operation(const expr_t *expr);

/* ------------------------------------------------------------------------- */
/* Arithmetic (graph-building, owning)                                       */
/* ------------------------------------------------------------------------- */

/**
 * All arithmetic functions build a new DAG node representing the operation
 * and return an owning handle. Arguments are retained (not consumed); the
 * caller remains responsible for freeing its own handles.
 *
 * Scalar helpers whose names end in `_num` borrow a constant `number_t`
 * pointer and do not consume or modify the pointed-to value; `expr_num_sub()`
 * and `expr_num_div()` treat the scalar as the left-hand operand
 * (`value - expr` and `value / expr`).
 *
 * @brief Construct the additive inverse of an expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_neg(const expr_t *expr);

/**
 * @brief Construct expr1 + expr2.
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_add(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Construct expr1 - expr2.
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_sub(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Construct expr1 multiplied by expr2.
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_mul(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Construct expr1 divided by expr2.
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_div(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Add a constant numeric value to an expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param value Borrowed numeric value; copied where stored and never consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_add_num(const expr_t *expr, const number_t *value);

/**
 * @brief Subtract a constant numeric value from an expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param value Borrowed numeric value; copied where stored and never consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_sub_num(const expr_t *expr, const number_t *value);

/**
 * @brief Subtract an expression from a constant numeric value.
 * @param value Borrowed numeric value; copied where stored and never consumed.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_num_sub(const number_t *value, const expr_t *expr);

/**
 * @brief Multiply an expression by a constant numeric value.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param value Borrowed numeric value; copied where stored and never consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_mul_num(const expr_t *expr, const number_t *value);

/**
 * @brief Divide an expression by a constant numeric value.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param value Borrowed numeric value; copied where stored and never consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_div_num(const expr_t *expr, const number_t *value);

/**
 * @brief Divide a constant numeric value by an expression.
 * @param value Borrowed numeric value; copied where stored and never consumed.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_num_div(const number_t *value, const expr_t *expr);

/* ------------------------------------------------------------------------- */
/* Comparison                                                                */
/* ------------------------------------------------------------------------- */

/**
 * @brief Compare the primal values of two nodes.
 *
 * Forces evaluation of both nodes, then compares their primal values
 * lexicographically: real part first, then imaginary part.
 * Returns -1 if expr1 < expr2, 0 if equal, +1 if expr1 > expr2.
 *
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Negative, zero or positive according to the lexicographic numerical ordering.
 */
int expr_cmp(const expr_t *expr1, const expr_t *expr2);

/* ------------------------------------------------------------------------- */
/* Elementary functions (owning)                                             */
/* ------------------------------------------------------------------------- */

/**
 * @brief Apply a registered unary expression function by name.
 *
 * The name is resolved by the expression parser's perfect hash, including all
 * accepted aliases. @p argument is borrowed. The returned expression is an
 * owning handle and must be released with expr_free(). When requested,
 * @p canonical_name_out receives a borrowed process-lifetime canonical name.
 *
 * @param name Function name or accepted alias.
 * @param argument Expression supplied as the function argument.
 * @param canonical_name_out Optional destination for the canonical name.
 * @return A newly allocated expression, or NULL if the name is not a registered unary function.
 */
expr_t *expr_apply_unary_function(const char *name, const expr_t *argument, const char **canonical_name_out);

/**
 * All elementary functions build a new DAG node and return an owning handle.
 * Arguments are retained (not consumed).
 *
 * `expr_pow(expr, exponent)` computes expr^exponent for a constant numeric
 * exponent supplied as a borrowed `number_t`.
 * `expr_pow_xp(base, exponent)` computes base^exponent where both operands
 * are differentiable expressions.
 *
 * @brief Construct a sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_sin(const expr_t *expr);

/**
 * @brief Construct a cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_cos(const expr_t *expr);

/**
 * @brief Construct a tangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_tan(const expr_t *expr);

/**
 * @brief Construct a secant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_sec(const expr_t *expr);

/**
 * @brief Construct a cosecant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_cosec(const expr_t *expr);

/**
 * @brief Construct a cotangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_cot(const expr_t *expr);

/**
 * @brief Construct a versed sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_versin(const expr_t *expr);

/**
 * @brief Construct a versed cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_vercos(const expr_t *expr);

/**
 * @brief Construct a coversed sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_coversin(const expr_t *expr);

/**
 * @brief Construct a coversed cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_covercos(const expr_t *expr);

/**
 * @brief Construct a haversine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_haversin(const expr_t *expr);

/**
 * @brief Construct a havercosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_havercos(const expr_t *expr);

/**
 * @brief Construct a hacoversine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_hacoversin(const expr_t *expr);

/**
 * @brief Construct a hacovercosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_hacovercos(const expr_t *expr);

/**
 * @brief Construct a hyperbolic sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_sinh(const expr_t *expr);

/**
 * @brief Construct a hyperbolic cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_cosh(const expr_t *expr);

/**
 * @brief Construct a hyperbolic tangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_tanh(const expr_t *expr);

/**
 * @brief Construct a hyperbolic secant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_sech(const expr_t *expr);

/**
 * @brief Construct a hyperbolic cosecant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_cosech(const expr_t *expr);

/**
 * @brief Construct a hyperbolic cotangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_coth(const expr_t *expr);

/**
 * @brief Construct an inverse sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_asin(const expr_t *expr);

/**
 * @brief Construct an inverse cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_acos(const expr_t *expr);

/**
 * @brief Construct an inverse tangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_atan(const expr_t *expr);

/**
 * @brief Construct an inverse secant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_asec(const expr_t *expr);

/**
 * @brief Construct an inverse cosecant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_acosec(const expr_t *expr);

/**
 * @brief Construct an inverse cotangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_acot(const expr_t *expr);

/**
 * @brief Construct an inverse versed sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_arcversin(const expr_t *expr);

/**
 * @brief Construct an inverse versed cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_arcvercos(const expr_t *expr);

/**
 * @brief Construct an inverse coversed sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_arccoversin(const expr_t *expr);

/**
 * @brief Construct an inverse coversed cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_arccovercos(const expr_t *expr);

/**
 * @brief Construct an inverse haversine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_archaversin(const expr_t *expr);

/**
 * @brief Construct an inverse havercosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_archavercos(const expr_t *expr);

/**
 * @brief Construct an inverse hacoversine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_archacoversin(const expr_t *expr);

/**
 * @brief Construct an inverse hacovercosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_archacovercos(const expr_t *expr);

/**
 * @brief Construct the two-argument arctangent atan2(expr1, expr2).
 * @param expr1 Borrowed vertical coordinate (y); retained, not consumed.
 * @param expr2 Borrowed horizontal coordinate (x); retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_atan2(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Construct an inverse hyperbolic sine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_asinh(const expr_t *expr);

/**
 * @brief Construct an inverse hyperbolic cosine expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_acosh(const expr_t *expr);

/**
 * @brief Construct an inverse hyperbolic tangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_atanh(const expr_t *expr);

/**
 * @brief Construct an inverse hyperbolic secant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_asech(const expr_t *expr);

/**
 * @brief Construct an inverse hyperbolic cosecant expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_acosech(const expr_t *expr);

/**
 * @brief Construct an inverse hyperbolic cotangent expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_acoth(const expr_t *expr);

/**
 * @brief Construct an exponential expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_exp(const expr_t *expr);

/**
 * @brief Construct a natural logarithm expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_log(const expr_t *expr);

/**
 * @brief Construct a natural-logarithm expression.
 *
 * This is a shorthand for expr_log() and constructs the same symbolic operation.
 *
 * @param expr Operand expression; it is retained.
 * @return A newly allocated natural-logarithm expression, or NULL on error.
 */
expr_t *expr_ln(const expr_t *expr);

/**
 * @brief Construct a base-10 logarithm expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_log10(const expr_t *expr);

/**
 * @brief Construct a common-logarithm expression.
 *
 * This is a shorthand for expr_log10() and constructs the same symbolic operation.
 *
 * @param expr Operand expression; it is retained.
 * @return A newly allocated common-logarithm expression, or NULL on error.
 */
expr_t *expr_lg(const expr_t *expr);

/**
 * @brief Construct the single-valued principal square root of an expression.
 *
 * For a complex value z, this is exp(Log(z) / 2), where the principal argument
 * lies in (-pi, pi]. Equivalently, the result has non-negative real part; on
 * the negative real axis it has positive imaginary part.
 *
 * @param expr Expression whose principal square root is required; it is retained.
 * @return A newly allocated principal-square-root expression, or NULL on error.
 */
expr_t *expr_sqrt(const expr_t *expr);

/**
 * @brief Construct the single-valued principal cube root of an expression.
 *
 * @param expr Radicand expression; it is retained.
 * @return A newly allocated principal-cube-root expression, or NULL on error.
 */
expr_t *expr_cubrt(const expr_t *expr);

/**
 * @brief Construct the single-valued principal root of an expression.
 *
 * The order may evaluate to any finite, non-zero real or complex value. For a
 * non-zero radicand the principal value is exp(Log(expr)/order).
 *
 * @param expr Radicand expression; it is retained.
 * @param order Root-order expression; it is retained.
 * @return A newly allocated principal-root expression, or NULL on error.
 */
expr_t *expr_root(const expr_t *expr, const expr_t *order);

/**
 * @brief Construct a floor expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_floor(const expr_t *expr);

/**
 * @brief Construct nearest-integer rounding, with exact halves away from zero and component-wise complex rounding.
 * @param expr Borrowed argument; retained, not consumed.
 * @return Owned expression, or NULL for a missing argument; release with expr_free().
 */
expr_t *expr_round(const expr_t *expr);

/** Construct decimal-place rounding; n must evaluate to a finite integer representable by int. */
expr_t *expr_roundn(const expr_t *expr, const expr_t *n);

/** Construct significant-digit rounding; n must evaluate to a positive integer representable by unsigned int. */
expr_t *expr_rounds(const expr_t *expr, const expr_t *n);

/**
 * @brief Construct signum: zero at zero, otherwise the real sign or finite complex direction z/abs(z).
 *
 * @param argument Expression whose sign is required; it is retained.
 * @return A newly allocated signum expression released with expr_free(), or NULL for a missing argument
 * or allocation failure. The complex extension is not holomorphic; distributional calculus rules apply
 * to real arguments only. NaN and non-real infinite numerical arguments evaluate to NaN.
 */
expr_t *expr_sgn(const expr_t *argument);

/**
 * @brief Unit step, with value one half at zero; non-real inputs are undefined.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_step(const expr_t *argument);

/**
 * @brief Unit-width rectangular pulse, with half-height endpoints.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_rect(const expr_t *argument);

/**
 * @brief Unit-height triangular pulse supported on the interval [-1, 1].
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_tri(const expr_t *argument);

/**
 * @brief Even unit-radius aperture profile, with half-height endpoints.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_circ(const expr_t *argument);

/**
 * @brief Normalised sinc sin(pi*x)/(pi*x), continued by one at zero.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_sinc(const expr_t *argument);

/**
 * @brief Evaluate the selected inverse of sinc: 0 <= y <= 1; returns x in [0, 1] for sin(pi*x)/(pi*x).
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_invsinc(const expr_t *y);

/**
 * @brief Construct a Dirac distribution, evaluating to zero off its support and NAN on it.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_delta(const expr_t *argument);

/**
 * @brief Construct an analytic evaluation functional, not a real Dirac distribution.
 *
 * With argument w-z, its action on an entire test function phi is phi(z).
 * The Fourier rules require a monic affine argument. Numerical evaluation is always NAN:
 * this functional has no pointwise values, even away from its complex evaluation point.
 * The argument is retained; the caller owns the returned expression.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_analytic_delta(const expr_t *argument);

/**
 * @brief Mark a Cauchy principal-value distribution, evaluating its regular part away from singularities.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_principal_value(const expr_t *argument);

/**
 * @brief Mark a singular expression as a Hadamard finite-part distribution, with unit cutoff.
 *
 * For 1/abs(x), subtract the test function's value at zero inside abs(x) < 1.
 * Numerical evaluation returns the regular part away from singularities and NAN at singularities.
 * The argument and its distributional interpretation are retained in symbolic operations.
 *
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_finite_part(const expr_t *argument);

/**
 * @brief Construct a ceiling expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_ceil(const expr_t *expr);

/**
 * @brief Construct a power with a constant numeric exponent.
 *
 * An explicit reciprocal-integer exponent is retained so a result consumer can
 * enumerate the complete root family. Numeric evaluation still selects the
 * principal member; use expr_sqrt() when a single-valued square root is meant.
 *
 * @param expr Base expression; it is retained.
 * @param exponent Constant exponent; it is borrowed.
 * @return A newly allocated power expression, or NULL on error.
 */
expr_t *expr_pow(const expr_t *expr, const number_t *exponent);

/**
 * @brief Construct expr1 raised to an expression-valued exponent expr2.
 * @param expr1 Borrowed base expression; retained, not consumed.
 * @param expr2 Borrowed exponent expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_pow_xp(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Build a formal finite summation with explicit inclusive bounds.
 *
 * The returned expression represents @c sum(index,lower,upper,term) without
 * evaluating it. All inputs are borrowed; the caller owns the returned node.
 *
 * @param term Borrowed term expression in the local index; retained, not consumed.
 * @param index Borrowed local summation or product index node; retained, not consumed.
 * @param lower Borrowed inclusive lower-bound expression; retained, not consumed.
 * @param upper Borrowed inclusive upper-bound expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_finite_summation_range(const expr_t *term, const expr_t *index, const expr_t *lower,
                                        const expr_t *upper);

/**
 * @brief Build a formal finite product with explicit inclusive bounds.
 *
 * The returned expression represents @c product(term,index,lower,upper) without
 * evaluating it. All inputs are borrowed; the caller owns the returned node.
 *
 * @param term Borrowed term expression in the local index; retained, not consumed.
 * @param index Borrowed local summation or product index node; retained, not consumed.
 * @param lower Borrowed inclusive lower-bound expression; retained, not consumed.
 * @param upper Borrowed inclusive upper-bound expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_new_finite_product_range(const expr_t *term, const expr_t *index, const expr_t *lower,
                                     const expr_t *upper);

/* ------------------------------------------------------------------------- */
/* Special functions (owning)                                                */
/* ------------------------------------------------------------------------- */

/**
 * All special functions build a new DAG node and return an owning handle.
 * Arguments are retained (not consumed).
 *
 * Error functions:   expr_erf, expr_erfc, expr_erfinv, expr_erfcinv
 * Gamma family:      expr_gamma (Γ), expr_lgamma (ln Γ), expr_digamma (ψ⁽⁰⁾),
 *                    expr_qdigamma (q-digamma ψ_q), expr_trigamma (ψ⁽¹⁾), expr_polygamma (ψ⁽ⁿ⁾),
 *                    expr_gammainv (Γ⁻¹), expr_gammainc_lower,
 *                    expr_gammainc_upper, expr_gammainc_P, expr_gammainc_Q
 * Polylogarithms:    expr_dilog (Li₂), expr_polylog (Liₙ), expr_harmonic_poly (Hₙ),
 *                    expr_lerch_phi (Lerch Φ),
 *                    expr_legendre_chi (χₙ), expr_appell_F1 (F₁)
 * Bessel functions:  expr_bessel_J (Jᵥ), expr_bessel_Y (Yᵥ)
 * Lommel function:    expr_lommel_S (s_(μ,ν))
 * Lambert W:         expr_lambert_W0 (principal branch), expr_lambert_Wm1 (k=-1),
 *                    expr_lambert_Wn (integer branch n)
 * Beta/binomial:     expr_beta (B), expr_logbeta (log B), expr_beta_pdf,
 *                    expr_logbeta_pdf, expr_binomial
 * Normal dist.:      expr_normal_pdf, expr_normal_cdf, expr_normal_logpdf
 * Exponential int.:  expr_Ei (Ei), expr_E1 (E₁)
 *
 * Exact/discrete helpers such as expr_partition and expr_gcd are value functions:
 * they evaluate normally, but they are not differentiable.
 *
 * @brief Construct an absolute value expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_abs(const expr_t *expr);

/**
 * @brief Construct the complex conjugate of an expression.
 *
 * @param expr Expression to conjugate; it is retained rather than consumed.
 * @return     Newly allocated conjugate expression, or NULL on error.
 */
expr_t *expr_conj(const expr_t *expr);

/**
 * @brief Construct the hypotenuse function of two expression operands.
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_hypot(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Construct an error function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_erf(const expr_t *expr);

/**
 * @brief Construct a complementary error function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_erfc(const expr_t *expr);

/**
 * @brief Construct an inverse error function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_erfinv(const expr_t *expr);

/**
 * @brief Construct an inverse complementary error function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_erfcinv(const expr_t *expr);

/**
 * @brief Construct a gamma function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_gamma(const expr_t *expr);

/**
 * @brief Construct a log-gamma function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lgamma(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of lgamma: y >= log Gamma(x_min); returns x >= x_min, where digamma(x_min) = 0.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_lgammainv(const expr_t *y);

/**
 * @brief Invert log gamma on its decreasing positive branch, returning 0 < x <= x_min.
 * @param y Borrowed target expression; real y must be at least log Gamma(x_min).
 * @return Owned result; release with expr_free(). NULL denotes allocation failure;
 * unsupported values retain their domain restrictions.
 * Supports native evaluation, differentiation, integration, summation and all output styles.
 */
expr_t *expr_lgammainv_m1(const expr_t *y);

/**
 * @brief Construct a digamma function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_digamma(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of digamma: all finite real y; returns x > 0.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_digammainv(const expr_t *y);

/**
 * @brief Construct a q-digamma expression @f$\psi_q(z)@f$.
 *
 * @param q Base expression; it is retained.
 * @param z Argument expression; it is retained.
 * @return A newly allocated q-digamma expression, or NULL on error.
 */
expr_t *expr_qdigamma(const expr_t *q, const expr_t *z);

/**
 * @brief Construct MARS's defined Lambert sum, sum (n+z)^weight Li_order(a q^(n+z)), starting at n=0.
 * @param a Borrowed polylogarithm multiplier.
 * @param q Borrowed base, using principal powers.
 * @param z Borrowed initial coordinate.
 * @param weight Borrowed non-negative integer polynomial weight.
 * @param order Borrowed integer polylogarithm order.
 * @param count Borrowed non-negative integer term count, or positive infinity.
 * @return Owned retained-argument expression, released with expr_free(), or NULL for invalid pointers
 * or allocation failure. Numerical limits follow num_lambert_S(). Chain rules cover the three continuous
 * arguments; weight, order and count are discrete. Native TeX output always includes the definition of
 * this MARS convention; it is not presented as a universally standard named special function.
 */
expr_t *expr_lambert_S(const expr_t *a, const expr_t *q, const expr_t *z, const expr_t *weight,
                       const expr_t *order, const expr_t *count);

/**
 * @brief Construct a trigamma function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_trigamma(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of trigamma: y > 0; returns x > 0.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_trigammainv(const expr_t *y);

/**
 * @brief Construct the tetragamma function, the second derivative of digamma.
 * @param[in] expr Borrowed argument; retained by the result and never consumed.
 * @return Owned expression, released with expr_free(), or NULL on a missing argument or allocation failure.
 * Evaluation uses the native real or complex tetragamma kernel and preserves its pole restrictions.
 */
expr_t *expr_tetragamma(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of tetragamma: y < 0; returns x > 0.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_tetragammainv(const expr_t *y);

/**
 * @brief Construct the polygamma function of a fixed non-negative integer order.
 * @param order Fixed non-negative integer order.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_polygamma(unsigned int order, const expr_t *expr);

/**
 * @brief Construct a Riemann zeta function expression.
 *
 * @param expr Argument expression; it is retained.
 * @return A newly allocated ζ(expr) expression, or NULL on error.
 */
expr_t *expr_zeta(const expr_t *expr);

/**
 * @brief Construct inverse zeta, with its real branch and first-upper non-real fallback.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_zetainv(const expr_t *y);

/**
 * @brief Construct a height-indexed non-real inverse-zeta expression.
 * @param y Borrowed target expression, retained and never consumed.
 * @param n Borrowed non-zero integral ordinal expression, retained and never consumed.
 * @return Owned node, released with expr_free(), or NULL for missing operands/allocation failure.
 * Numerical evaluation follows num_zetainvn(). Calculus requires a locally constant ordinal and a
 * simple preimage on an interval without an ordering change; unsupported numerical cases produce NaN.
 * Independent graphs may be used concurrently; mutations of shared bindings require synchronisation.
 */
expr_t *expr_zetainvn(const expr_t *y, const expr_t *n);

/**
 * @brief Construct a Hurwitz zeta function expression.
 *
 * @param s Exponent expression; it is retained.
 * @param a Shift expression; it is retained.
 * @return A newly allocated ζ(s, a) expression, or NULL on error.
 */
expr_t *expr_zetah(const expr_t *s, const expr_t *a);

/**
 * @brief Recover the positive shift a in Hurwitz zeta on its positive real monotone branch.
 * @param y Borrowed target, never consumed.
 * @param s Fixed real exponent greater than 1; borrowed and unchanged.
 * @return Owned result, released with expr_free(), or NULL on allocation or missing operand failure.
 * Invalid scalar branches or convergence failures evaluate to NaN.
 */
expr_t *expr_invzetah_a(const expr_t *y, const expr_t *s);

/**
 * @brief Recover the exponent s > 1 in Hurwitz zeta on its positive real monotone branch.
 * @param y Borrowed target, never consumed.
 * @param a Fixed real shift at least 1; borrowed and unchanged.
 * @return Owned result, released with expr_free(), or NULL on allocation or missing operand failure.
 * Invalid scalar branches or convergence failures evaluate to NaN.
 */
expr_t *expr_invzetah_s(const expr_t *y, const expr_t *a);

/**
 * @brief Construct a first Hurwitz zeta derivative expression.
 *
 * @param s Exponent expression; it is retained.
 * @param a Shift expression; it is retained.
 * @return A newly allocated ∂ζ(s, a)/∂s expression, or NULL on error.
 */
expr_t *expr_zatahp(const expr_t *s, const expr_t *a);

/**
 * @brief Construct a first Riemann zeta derivative expression.
 *
 * @param expr Argument expression; it is retained.
 * @return A newly allocated ζ′(expr) expression, or NULL on error.
 */
expr_t *expr_zetap(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of zetap: y < 0; returns x > 1.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_zetapinv(const expr_t *y);

/**
 * @brief Construct a dilogarithm expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_dilog(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of dilog: y <= pi^2/6; returns x <= 1.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_diloginv(const expr_t *y);

/**
 * @brief Construct the Clausen integral Cl₂ of an angle in radians.
 *
 * For real arguments this is the real, odd, 2π-periodic sine series
 * @f$\sum_{k=1}^{\infty}\sin(k\theta)/k^2@f$.
 * Equivalent to expr_clausen(2, argument). The expression parser accepts both
 * clausen(x) and clausen2(x) for this order, and Cl(n,x) for an explicit order.
 * @param argument Angle expression in radians; retained without consuming the caller's reference.
 * @return An owning Clausen expression; release with expr_free(). NULL on error.
 */
expr_t *expr_clausen2(const expr_t *argument);

/**
 * @brief Evaluate the selected inverse of clausen2: 0 <= y <= Cl2(pi/3); returns x in [0, pi/3].
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_clausen2inv(const expr_t *y);

/**
 * @brief Construct an integer-order Clausen function.
 *
 * Even orders use the sine Fourier series and odd orders use the cosine
 * Fourier series, with denominator k raised to the given order. Order one
 * is -ln|2 sin(θ/2)| for real angles away from multiples of 2π.
 * The C API requires an explicit order; order two is equivalent to expr_clausen2(argument).
 * In expression input, use Cl(n,x) for this family; clausen(x) always selects order two.
 * @param order Positive integer order.
 * @param argument Angle expression in radians; retained without consuming the caller's reference.
 * @return An owning Clausen expression; release with expr_free(). NULL for order zero or on error.
 */
expr_t *expr_clausen(unsigned long order, const expr_t *argument);

/**
 * @brief Construct the order-one polylogarithm @f$\operatorname{Li}_1(z)@f$.
 *
 * @param expr Argument expression; it is retained.
 * @return A newly allocated order-one polylogarithm expression, or NULL on error.
 */
expr_t *expr_polylog1(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of polylog1: all finite real y; returns x < 1.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_polylog1inv(const expr_t *y);

/**
 * @brief Construct the polylogarithm of a fixed non-negative integer order.
 * @param order Fixed non-negative integer order.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_polylog(unsigned int order, const expr_t *expr);

/**
 * @brief Construct the harmonic polynomial @f$H_n(z)=\sum_{k=1}^{n}z^k/k@f$.
 *
 * @param degree Non-negative integer degree expression; it is retained.
 * @param argument Argument expression; it is retained.
 * @return A newly allocated harmonic-polynomial expression, or NULL on error.
 */
expr_t *expr_harmonic_poly(const expr_t *degree, const expr_t *argument);

/**
 * @brief Construct the first-kind Chebyshev polynomial of non-negative integral degree.
 *
 * @param degree Borrowed polynomial degree expression; must evaluate to a non-negative integer.
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_chebyshev_Tn(const expr_t *degree, const expr_t *argument);

/**
 * @brief Construct the second-kind Chebyshev polynomial of non-negative integral degree.
 *
 * @param degree Borrowed polynomial degree expression; must evaluate to a non-negative integer.
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_chebyshev_Un(const expr_t *degree, const expr_t *argument);

/**
 * @brief Construct the physicists' Hermite polynomial of non-negative integral degree.
 *
 * @param degree Borrowed polynomial degree expression; must evaluate to a non-negative integer.
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_hermite_Hn(const expr_t *degree, const expr_t *argument);

/**
 * @brief Construct the whole-line convolution of two expressions in a common coordinate.
 * @param left First function of coordinate.
 * @param right Second function of coordinate.
 * @param coordinate Free output coordinate; integration uses a separate bound dummy.
 * @return Newly allocated expression, or NULL for an invalid coordinate.
 */
expr_t *expr_convolve(const expr_t *left, const expr_t *right, const expr_t *coordinate);

/**
 * @brief Construct the causal convolution, integrating from zero to the output coordinate.
 * @return Newly allocated expression, or NULL for an invalid coordinate.
 *
 * @param left Borrowed first function of coordinate; not consumed.
 * @param right Borrowed second function of coordinate; not consumed.
 * @param coordinate Borrowed output coordinate node; integration uses a separate local dummy.
 */
expr_t *expr_causal_convolve(const expr_t *left, const expr_t *right, const expr_t *coordinate);

/**
 * @brief Construct the Lerch transcendent @f$\Phi(z,s,a)@f$.
 *
 * @param z Argument expression; it is retained.
 * @param s Exponent expression; it is retained.
 * @param a Shift expression; it is retained.
 * @return A newly allocated Lerch-transcendent expression, or NULL on error.
 */
expr_t *expr_lerch_phi(const expr_t *z, const expr_t *s, const expr_t *a);

/**
 * @brief Construct the Legendre chi function of a fixed non-negative integer order.
 * @param order Fixed non-negative integer order.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_legendre_chi(unsigned int order, const expr_t *expr);

/**
 * @brief Construct the Bessel function of the first kind J_order(argument).
 * @param order Borrowed order expression; retained, not consumed.
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_bessel_J(const expr_t *order, const expr_t *argument);

/**
 * @brief Construct the principal modified Bessel function I_order(argument).
 *
 * Negative integral orders use I_-n = I_n. Fixed-order argument derivatives and reverse-mode argument
 * derivatives are supported; derivatives involving the order remain formal (NAN in reverse mode).
 * Affine antiderivatives require a finite numerical order and a known non-zero numerical slope.
 * Non-integral powers retain the principal branch; primitives apply on a domain avoiding its cut and poles.
 * @param order Order expression; it is retained.
 * @param argument Argument expression; it is retained.
 * @return A newly allocated expression, or NULL for a missing operand.
 */
expr_t *expr_bessel_I(const expr_t *order, const expr_t *argument);

/**
 * @brief Construct the principal modified Bessel function K_order(argument).
 *
 * @param order Borrowed order expression; retained, not consumed.
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_bessel_K(const expr_t *order, const expr_t *argument);

/**
 * @brief Construct the principal modified Struve function L_order(argument).
 *
 * Fixed-order argument derivatives are supported; derivatives involving the order remain formal.
 * Specialise symbolic orders before differentiating at zero; their unspecialised recurrence contains a quotient.
 * Reverse-mode argument derivatives are supported; the unavailable order derivative is NAN.
 * Affine antiderivatives require a finite numerical order and a known non-zero numerical slope.
 * Negative even integral orders, whose primitives require logarithmic terms, remain formal.
 * Non-integral powers retain the principal branch; primitives apply on a domain avoiding its cut and poles.
 * @param order Order expression; it is retained.
 * @param argument Argument expression; it is retained.
 * @return A newly allocated expression, or NULL for a missing operand or allocation failure.
 */
expr_t *expr_struve_L(const expr_t *order, const expr_t *argument);

/**
 * @brief Construct the principal ordinary Struve function H_order(argument).
 *
 * Fixed-order argument derivatives and reverse-mode argument derivatives are supported; derivatives involving
 * the order remain formal (NAN in reverse mode). Specialise symbolic orders before differentiating at zero.
 * Affine primitives require a finite numerical order and a known non-zero numerical slope. Negative even integral
 * orders, whose primitives require logarithmic terms, remain formal. Negative half-integral orders use the
 * shifted Bessel J series with its parity sign. Non-integral powers retain the principal branch; primitives
 * apply on a domain avoiding the branch cut and poles.
 * @param order Order expression; it is retained.
 * @param argument Argument expression; it is retained.
 * @return A newly allocated expression, or NULL for a missing operand.
 */
expr_t *expr_struve_H(const expr_t *order, const expr_t *argument);

/**
 * @brief Construct the principal Bessel function of the second kind Y_order(argument).
 *
 * Fixed-order argument derivatives and reverse-mode derivatives use adjacent native Y orders, including
 * negative half-integral orders, and inherit the numeric backend's origin convention. Order derivatives
 * remain formal (NAN in reverse mode). Numerical affine slopes and integral orders of magnitude at most 64 have
 * native Struve H primitives; other supported numerical orders and monomial arguments use guarded Lommel
 * primitives. All primitives are local to a domain avoiding the principal branch cut and singularities.
 * @param order Order expression; it is retained.
 * @param argument Argument expression; it is retained.
 * @return A newly allocated expression, or NULL for a missing operand.
 */
expr_t *expr_bessel_Y(const expr_t *order, const expr_t *argument);

/**
 * @brief Construct the Lommel function s_(mu,nu)(argument).
 * @param mu Borrowed first Lommel order expression; retained, not consumed.
 * @param nu Borrowed second Lommel order expression; retained, not consumed.
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lommel_S(const expr_t *mu, const expr_t *nu, const expr_t *argument);

/**
 * @brief Construct the Appell hypergeometric function F1(a; b1, b2; c; x, y).
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b1 Borrowed first upper shape parameter; retained, not consumed.
 * @param b2 Borrowed second upper shape parameter; retained, not consumed.
 * @param c Borrowed lower parameter expression; retained, not consumed.
 * @param x Borrowed argument expression; retained, not consumed.
 * @param y Borrowed second coordinate expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_appell_F1(const expr_t *a, const expr_t *b1, const expr_t *b2, const expr_t *c, const expr_t *x,
                       const expr_t *y);

/**
 * @brief Construct Appell F₂(a; b1, b2; c1, c2; x, y) without consuming its arguments.
 * @param[in] a Borrowed parameter expression; retained by the result.
 * @param[in] b1 Borrowed parameter expression; retained by the result.
 * @param[in] b2 Borrowed parameter expression; retained by the result.
 * @param[in] c1 Borrowed parameter expression; retained by the result.
 * @param[in] c2 Borrowed parameter expression; retained by the result.
 * @param[in] x Borrowed argument expression; retained by the result.
 * @param[in] y Borrowed argument expression; retained by the result.
 * @return Owned expression, released with expr_free(), or NULL for an invalid argument.
 * Supports native numerical evaluation, argument derivatives and non-resonant affine primitives.
 * Parameter derivatives remain formal; numerical continuation follows the scalar API's documented limits.
 */
expr_t *expr_appell_F2(const expr_t *a, const expr_t *b1, const expr_t *b2, const expr_t *c1, const expr_t *c2,
    const expr_t *x, const expr_t *y);

/**
 * @brief Construct Appell F₃(a1, a2; b1, b2; c; x, y) without consuming its arguments.
 * @param[in] a1 Borrowed parameter expression; retained by the result.
 * @param[in] a2 Borrowed parameter expression; retained by the result.
 * @param[in] b1 Borrowed parameter expression; retained by the result.
 * @param[in] b2 Borrowed parameter expression; retained by the result.
 * @param[in] c Borrowed parameter expression; retained by the result.
 * @param[in] x Borrowed argument expression; retained by the result.
 * @param[in] y Borrowed argument expression; retained by the result.
 * @return Owned expression, released with expr_free(), or NULL for an invalid argument.
 * Supports native numerical evaluation, argument derivatives and non-resonant affine primitives.
 * Parameter derivatives remain formal; numerical continuation follows the scalar API's documented limits.
 */
expr_t *expr_appell_F3(const expr_t *a1, const expr_t *a2, const expr_t *b1, const expr_t *b2, const expr_t *c,
    const expr_t *x, const expr_t *y);

/**
 * @brief Construct Appell F₄(a, b; c1, c2; x, y) without consuming its arguments.
 * @param[in] a Borrowed parameter expression; retained by the result.
 * @param[in] b Borrowed parameter expression; retained by the result.
 * @param[in] c1 Borrowed parameter expression; retained by the result.
 * @param[in] c2 Borrowed parameter expression; retained by the result.
 * @param[in] x Borrowed argument expression; retained by the result.
 * @param[in] y Borrowed argument expression; retained by the result.
 * @return Owned expression, released with expr_free(), or NULL for an invalid argument.
 * Supports native numerical evaluation, argument derivatives and non-resonant affine primitives.
 * Parameter derivatives remain formal; numerical continuation follows the scalar API's documented limits.
 */
expr_t *expr_appell_F4(const expr_t *a, const expr_t *b, const expr_t *c1, const expr_t *c2,
    const expr_t *x, const expr_t *y);

/**
 * @brief Construct the Lauricella multivariate hypergeometric function with paired b and x arrays.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param variable_count Number of entries in both b and x.
 * @param b Borrowed array of variable_count upper parameters; may be NULL for zero count. Nodes are retained.
 * @param c Borrowed lower parameter expression; retained, not consumed.
 * @param x Borrowed array of variable_count arguments; may be NULL for zero count. Nodes are retained.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lauricella_F(const expr_t *a, size_t variable_count, const expr_t *const *b, const expr_t *c,
                          const expr_t *const *x);

/**
 * @brief Construct the generalised hypergeometric function with upper and lower parameter arrays.
 * @param upper_count Number of upper parameter expressions in upper.
 * @param upper Borrowed array of upper_count non-NULL parameter nodes; may be NULL for zero count. Nodes are retained.
 * @param lower_count Number of lower parameter expressions in lower.
 * @param lower Borrowed array of lower_count non-NULL parameter nodes; may be NULL for zero count. Nodes are retained.
 * @param argument Borrowed function argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_hypergeometric_pFq(size_t upper_count, const expr_t *const *upper, size_t lower_count,
                                const expr_t *const *lower, const expr_t *argument);

/**
 * @brief Construct the increasing positive inverse gamma expression Γ₀⁻¹, with gammainv(1) = 2.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_gammainv(const expr_t *expr);

/**
 * @brief Invert gamma on its decreasing positive branch, returning 0 < x <= x_min.
 * @param y Borrowed target expression; real y must be at least Gamma(x_min).
 * @return Owned result; release with expr_free(). NULL denotes allocation failure;
 * unsupported values retain their domain restrictions.
 * Supports native evaluation, differentiation, integration, summation and all output styles.
 */
expr_t *expr_gammainv_m1(const expr_t *y);

/**
 * @brief Construct the lower incomplete gamma function gamma(s, x).
 * @param s Borrowed shape or exponent expression; retained, not consumed.
 * @param x Borrowed argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_gammainc_lower(const expr_t *s, const expr_t *x);

/**
 * @brief Construct the upper incomplete gamma function Gamma(s, x).
 * @param s Borrowed shape or exponent expression; retained, not consumed.
 * @param x Borrowed argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_gammainc_upper(const expr_t *s, const expr_t *x);

/**
 * @brief Construct the regularised lower incomplete gamma function P(s, x).
 * @param s Borrowed shape or exponent expression; retained, not consumed.
 * @param x Borrowed argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_gammainc_P(const expr_t *s, const expr_t *x);

/**
 * @brief Construct the regularised upper incomplete gamma function Q(s, x).
 * @param s Borrowed shape or exponent expression; retained, not consumed.
 * @param x Borrowed argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_gammainc_Q(const expr_t *s, const expr_t *x);

/**
 * @brief Construct a Lambert W function expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lambert_w(const expr_t *expr);

/**
 * @brief Construct the integer-indexed Lambert W branch.
 * @param branch Borrowed branch-index expression; must evaluate to an integer for branch evaluation.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lambert_Wn(const expr_t *branch, const expr_t *expr);

/**
 * @brief Construct a principal Lambert W branch expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lambert_W0(const expr_t *expr);

/**
 * @brief Construct a Lambert W branch -1 expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lambert_Wm1(const expr_t *expr);

/**
 * @brief Construct the beta function B(expr1, expr2).
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_beta(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Construct the logarithm of the beta function B(expr1, expr2).
 * @param expr1 Borrowed first operand; retained by graph-building operations, not consumed.
 * @param expr2 Borrowed second operand; retained by graph-building operations, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_logbeta(const expr_t *expr1, const expr_t *expr2);

/**
 * @brief Construct the beta-distribution probability density at x with shapes a and b.
 * @param x Borrowed argument expression; retained, not consumed.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_beta_pdf(const expr_t *x, const expr_t *a, const expr_t *b);

/**
 * @brief Construct the beta-distribution log-density at x with shapes a and b.
 * @param x Borrowed argument expression; retained, not consumed.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_logbeta_pdf(const expr_t *x, const expr_t *a, const expr_t *b);

/**
 * @brief Construct the binomial coefficient with upper argument n and lower argument k.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @param k Borrowed lower binomial argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_binomial(const expr_t *n, const expr_t *k);

/**
 * @brief Construct the factorial value function.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_factorial(const expr_t *n);

/**
 * @brief Evaluate the selected inverse of factorial: y >= Gamma(x_min); returns x >= x_min - 1.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_factorialinv(const expr_t *y);

/**
 * @brief Construct the Fibonacci value function.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_fibonacci(const expr_t *n);

/**
 * @brief Construct the integer partition-count value function.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_partition(const expr_t *n);

/**
 * @brief Construct the integer square-root value function.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_isqrt(const expr_t *n);

/**
 * @brief Construct the greatest common divisor of two integer expressions.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_gcd(const expr_t *a, const expr_t *b);

/**
 * @brief Construct the least common multiple of two integer expressions.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_lcm(const expr_t *a, const expr_t *b);

/**
 * @brief Construct the remainder of a modulo b.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_mod(const expr_t *a, const expr_t *b);

/**
 * @brief Construct the modular inverse of a modulo b.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_modinv(const expr_t *a, const expr_t *b);

/**
 * @brief Construct exact modular exponentiation without constructing the unreduced power.
 * Base, non-negative exponent and positive modulus must evaluate to exact integers.
 * @param[in] base Borrowed base expression; retained, not consumed. NULL is invalid.
 * @param[in] exponent Borrowed exponent expression; retained, not consumed. NULL is invalid.
 * @param[in] modulus Borrowed modulus expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_powmod(const expr_t *base, const expr_t *exponent, const expr_t *modulus);

/**
 * @brief Construct the bit length of an exact integer.
 * Uses the absolute integer magnitude; zero has bit length zero.
 * @param[in] value Borrowed value expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_bit_length(const expr_t *value);

/**
 * @brief Set a zero-based bit in an exact integer.
 * The bit index must evaluate to an exact non-negative integer representable by size_t.
 * @param[in] value Borrowed value expression; retained, not consumed. NULL is invalid.
 * @param[in] index Borrowed index expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_set_bit(const expr_t *value, const expr_t *index);

/**
 * @brief Clear a zero-based bit in an exact integer.
 * The bit index must evaluate to an exact non-negative integer representable by size_t.
 * @param[in] value Borrowed value expression; retained, not consumed. NULL is invalid.
 * @param[in] index Borrowed index expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_clear_bit(const expr_t *value, const expr_t *index);

/**
 * @brief Test a zero-based bit in an exact integer, returning zero or one.
 * The bit index must evaluate to an exact non-negative integer representable by size_t.
 * @param[in] value Borrowed value expression; retained, not consumed. NULL is invalid.
 * @param[in] index Borrowed index expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_test_bit(const expr_t *value, const expr_t *index);

/**
 * @brief Construct the exact integer primality-proof value function.
 * Evaluation returns one for proven prime, zero for composite, and minus one when no proof is established.
 * @param[in] value Borrowed value expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_prove_prime(const expr_t *value);

/**
 * @brief Select one result of truncated exact integer division.
 * Component zero selects the quotient and one selects the remainder. The divisor must be non-zero.
 * @param[in] value Borrowed value expression; retained, not consumed. NULL is invalid.
 * @param[in] divisor Borrowed divisor expression; retained, not consumed. NULL is invalid.
 * @param[in] component Borrowed component expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_divmod(const expr_t *value, const expr_t *divisor, const expr_t *component);

/**
 * @brief Select one result of the extended Euclidean algorithm.
 * Components zero, one and two select g, s and t, where a*s+b*t=g and g is non-negative.
 * @param[in] a Borrowed a expression; retained, not consumed. NULL is invalid.
 * @param[in] b Borrowed b expression; retained, not consumed. NULL is invalid.
 * @param[in] component Borrowed component expression; retained, not consumed. NULL is invalid.
 * @return Owned expression released with expr_free(), or NULL for a missing operand.
 * Invalid numerical arguments evaluate to NAN. These discrete operations have no continuous derivative.
 */
expr_t *expr_gcdext(const expr_t *a, const expr_t *b, const expr_t *component);

/**
 * @brief Construct an integer primality-test value expression.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_is_prime(const expr_t *n);

/**
 * @brief Construct the next-prime value function.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_next_prime(const expr_t *n);

/**
 * @brief Construct the previous-prime value function.
 * @param n Borrowed integer argument expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_prev_prime(const expr_t *n);

/**
 * @brief Construct the integer bitwise AND of a and b.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_bit_and(const expr_t *a, const expr_t *b);

/**
 * @brief Construct the integer bitwise OR of a and b.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_bit_or(const expr_t *a, const expr_t *b);

/**
 * @brief Construct the integer bitwise XOR of a and b.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param b Borrowed second parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_bit_xor(const expr_t *a, const expr_t *b);

/**
 * @brief Construct the integer bitwise complement of a.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_bit_not(const expr_t *a);

/**
 * @brief Construct an integer left shift.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param bits Borrowed shift-count expression; must evaluate to an appropriate integer.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_shl(const expr_t *a, const expr_t *bits);

/**
 * @brief Construct an integer right shift.
 * @param a Borrowed first parameter expression; retained, not consumed.
 * @param bits Borrowed shift-count expression; must evaluate to an appropriate integer.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_shr(const expr_t *a, const expr_t *bits);

/**
 * @brief Construct a prime-factor product, evaluating a known argument when possible.
 * @param[in] n Borrowed argument expression; not consumed. A formal call may retain it.
 * @return Owned prime-factor product with independently owned constant bindings when the argument is a known
 * positive integer, or a formal factors call when factorisation is unavailable. Release with expr_free().
 * Returns NULL for a null argument. No fixed operand bit-length cutoff is imposed; runtime depends on the
 * argument's factor structure and the number module's factorisation algorithm.
 */
expr_t *expr_factors(const expr_t *n);

/**
 * @brief Construct a standard normal probability density expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_normal_pdf(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of normal_pdf: 0 < y <= 1/sqrt(2*pi); returns the non-negative x.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_normal_pdfinv(const expr_t *y);

/**
 * @brief Construct a standard normal cumulative distribution expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_normal_cdf(const expr_t *expr);

/**
 * @brief Construct a standard normal log-density expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_normal_logpdf(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of normal_logpdf: y <= -log(2*pi)/2; returns the non-negative x.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_normal_logpdfinv(const expr_t *y);

/**
 * @brief Construct a standard normal probability density (alias of expr_normal_pdf) expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_pdf(const expr_t *expr);

/**
 * @brief Construct a standard normal cumulative distribution (alias of expr_normal_cdf) expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_cdf(const expr_t *expr);

/**
 * @brief Construct a standard normal log-density (alias of expr_normal_logpdf) expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_logpdf(const expr_t *expr);

/**
 * @brief Construct an exponential integral Ei expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_Ei(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of Ei: all finite real y; returns x > 0.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_invEi(const expr_t *y);

/**
 * @brief Construct the logarithmic integral Li(expr).
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_Li(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of Li: all finite real y; returns x > 1.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_invLi(const expr_t *y);

/**
 * @brief Construct an exponential integral E1 expression.
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_E1(const expr_t *expr);

/**
 * @brief Evaluate the selected inverse of E1: y > 0; returns x > 0.
 * @param[in] y Borrowed target expression; retained by the result, never consumed.
 * @return Owned expr_t, released with expr_free(), or NULL on allocation or missing operand failure.
 * Scalar domain or convergence failures evaluate to NaN. No caller-owned input is changed.
 */
expr_t *expr_invE1(const expr_t *y);

/**
 * @brief Report native calculus support, allowing fixed value-only subexpressions.
 *
 * This is intended for front-ends such as MARS Lab, so they can hide
 * derivative controls for value-only functions such as gcd(), partition(),
 * factorial(), and primality helpers.
 * Internal argument lists are traversed as operand storage, so supported
 * multi-argument functions retain their calculus controls. Value-only operations
 * nested inside those arguments make the complete expression unsupported when
 * they depend on a variable. Fixed value-only subexpressions, such as factorial(1000)
 * in x*factorial(1000), do not disable the surrounding calculus. Numerically bound
 * variables remain variables; this structural check does not evaluate their values.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return True for a supported outer operation whose variable-dependent arguments support differentiation;
 * false for NULL or unsupported operations. Fixed value-only operands do not require their own calculus rule.
 */
bool expr_is_differentiable(const expr_t *expr);

/* ------------------------------------------------------------------------- */
/* Debug / lifetime                                                          */
/* ------------------------------------------------------------------------- */

/**
 * @brief Increment the reference count for a borrowed handle.
 *
 * Use this when an API returns a borrowed `expr_t *` and the caller needs to
 * keep an owning handle beyond the borrowed lifetime. Pair the retained handle
 * with one later call to expr_free().
 *
 * @param expr Expression whose reference count is increased; NULL is harmless. Pair with expr_free.
 */
void expr_retain(const expr_t *expr);

/**
 * @brief Decrement the reference count and free if it reaches zero.
 *
 * Must be called exactly once for every owning handle returned by:
 *   - expr_new_*
 *   - expr_create_*
 *   - expr_add, expr_mul, expr_sin, etc.
 *
 * @param expr Owned expression reference to release; NULL is harmless.
 */
void expr_free(expr_t *expr);

/**
 * @brief Return a simplified owning handle for @p expr.
 *
 * The input handle is not consumed. The caller owns the returned handle and
 * must call expr_free() on it.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_simplify(const expr_t *expr);

/**
 * @brief Return an algebraically equivalent expression arranged for readable presentation.
 *
 * Ordinary simplification is completed first. The subsequent pass preserves the expression's value while preferring
 * symmetric radicals, common factors and balanced forms. The input is not consumed; the caller owns the result.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_beautify(const expr_t *expr);

/* ------------------------------------------------------------------------- */
/* String conversion                                                         */
/* ------------------------------------------------------------------------- */

/**
 * @brief Output style for expr_to_text().
 *
 * style_FUNCTION    — MARS function notation, including @c array parameters and @c array @c const parameters for
 *                     array-valued bindings, e.g. "expression expr(array x) { return sin(x). }"; a full stop followed
 *                     by whitespace or end of input terminates a statement, while an internal full stop multiplies;
 *                     paired backticks delimit comments and two opening backticks introduce a line comment
 * style_EXPRESSION  — round-trip infix notation, including array bindings such as
 *                     "{ sin(x₀) | x₀ = [1, 2, 3] }"; @c [] and @c [?] both denote an unspecified array
 * style_LATEX         — TeX mathematical notation, e.g. "\left\{ x_{0} \;\middle|\; x_{0} = 1.0 \right\}"
 * style_UNBOUND     — infix expression body without the { ... | bindings }
 *                     wrapper, e.g. "sin(x₀)"
 */
typedef enum { style_FUNCTION, style_EXPRESSION, style_LATEX, style_UNBOUND } style_t;

/**
 * @brief Serialise @p expr to newly allocated text.
 *
 * The format is controlled by @p style (see style_t).
 * The expression style produces output that can be round-tripped through
 * expr_from_string(). The returned string is owned by the caller and must be
 * released with string_free().
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param style Rendering style selected from style_t.
 * @return Owned formatted text; release with string_free. NULL on formatting failure.
 */
string_t *expr_to_text(const expr_t *expr, style_t style);

/**
 * @brief Serialise @p expr to a newly allocated C string.
 *
 * This is the plain C-string counterpart to expr_to_text(). The format is
 * controlled by @p style (see style_t). The returned string is allocated with
 * malloc() and must be released with free().
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param style Rendering style selected from style_t.
 * @return Owned NUL-terminated text; release with free. NULL on formatting failure.
 */
char *expr_to_string(const expr_t *expr, style_t style);

/**
 * @brief Serialise an expression body using MARS function notation.
 *
 * Unlike @c expr_to_text(..., style_FUNCTION), this returns only the expression
 * used after a function's @c return keyword. It is intended for native
 * containers, such as matrices, that provide their own function wrapper.
 * The caller owns the returned string and must release it with
 * @c string_free().
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned formatted text; release with string_free. NULL on formatting failure.
 */
string_t *expr_to_function_body_text(const expr_t *expr);

/**
 * @brief Serialise an expression body to a C string using MARS function notation.
 *
 * This is the plain C-string counterpart to expr_to_function_body_text(). The
 * caller owns the returned buffer and must release it with free().
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned NUL-terminated text; release with free. NULL on formatting failure.
 */
char *expr_to_function_body(const expr_t *expr);

/**
 * @brief Render an integral-transform request as an executable Function programme.
 *
 * Preserves Laplace, Fourier and inverse-transform calls, including nested
 * operations, instead of replacing them with their results. The source coordinate remains local to the
 * transform; free variables and constants receive parameters and bindings.
 * Returns NULL for a non-transform input or allocation failure. Release the
 * returned text with string_free(). The input is borrowed and unchanged.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned formatted text; release with string_free. NULL on formatting failure.
 */
string_t *expr_to_transform_function_text(const expr_t *expr);

/**
 * @brief Render a calculus or integral-transform request as an executable Function programme.
 *
 * Keeps calculus calls in @p request and includes bindings from @p result,
 * including generated integration constants. Both expressions are borrowed.
 * Returns NULL when the request contains no calculus operation. Release returned text
 * with string_free(). Only two-argument indefinite calls generate an arbitrary
 * constant; explicit upper-only and definite calls do not.
 *
 * @param request Borrowed original calculus request; retained ownership stays with the caller.
 * @param result Borrowed simplified calculus result to render.
 * @return Owned formatted text; release with string_free. NULL on formatting failure.
 */
string_t *expr_to_calculus_function_text(const expr_t *request, const expr_t *result);

/**
 * @brief Return the TeX expression body without binding wrappers.
 *
 * The returned C string is allocated with malloc() and must be released with
 * free(). Returns NULL on invalid input or allocation failure.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @return Owned NUL-terminated text; release with free. NULL on formatting failure.
 */
char *expr_to_TeX_body(const expr_t *expr);

/**
 * @brief Render an authored operation tree without evaluating nested integral transforms.
 *
 * Preserves operator notation and source ordering in the supplied expression tree.
 * Already evaluated operations cannot be recovered; presentation adapters retain their operation nodes internally.
 * @param expr Borrowed expression; not consumed.
 * @return Owned NUL-terminated TeX body; release with free(). NULL on invalid input or formatting failure.
 */
char *expr_to_TeX_operation_body(const expr_t *expr);

/**
 * @brief Return a display-oriented TeX expression body with line breaks.
 *
 * This keeps the ordinary expr_to_TeX_body() spelling available for exact
 * serialisation, but may wrap long additive expressions in an amsmath
 * aligned environment for display. @p line_limit is a soft character budget;
 * pass 0 for the default. Outer domain and branch restrictions appear on separate
 * rows below their formula, even when the formula is short. Conditions on nested
 * operands retain their local scope; no restriction is added, removed or moved
 * onto an enclosing expression.
 * Lengthy repeated coordinates in a small domain may use up to two explicit local
 * definitions. Names avoid existing bindings; the expression and its ordinary
 * serialisation remain unchanged.
 *
 * The returned C string is allocated with malloc() and must be released with
 * free(). Returns NULL on invalid input or allocation failure.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param line_limit Soft TeX source-line budget; zero selects the default. Not a hard output-size limit.
 * @return Owned NUL-terminated text; release with free. NULL on formatting failure.
 */
char *expr_to_TeX_body_wrapped(const expr_t *expr, size_t line_limit);

/**
 * @brief Format expression-aware text into a new string_t from a va_list.
 *
 * Supports ordinary string formatting plus expression conversions:
 * `%n` expression style, `%nu` unbound style, `%nt` TeX style, and
 * `%nf` function style.
 *
 * `%N` selects scientific numeric formatting for embedded number_t values
 * while keeping the same expression style selection rules.
 *
 * @param fmt Borrowed NUL-terminated format string; expression conversions consume expr_t pointers.
 * @param ap Initialised argument list matching fmt; copied internally. The caller remains responsible for va_end.
 * @return Owned formatted text; release with string_free. NULL on formatting failure.
 */
string_t *expr_vsprintf_text(const char *fmt, va_list ap);

/**
 * @brief Format expression-aware text into a new string_t.
 *
 * The caller owns the returned string and must release it with string_free().
 *
 * @param fmt Borrowed NUL-terminated format string; expression conversions consume expr_t pointers.
 * @param ... Arguments matching fmt; expression arguments are borrowed, not consumed.
 * @return Owned formatted text; release with string_free. NULL on formatting failure.
 */
string_t *expr_sprintf_text(const char *fmt, ...);

/**
 * @brief Format expression-aware text into a caller-provided buffer.
 *
 * The current implementation limits copied bytes using string_length(), which counts characters rather than
 * UTF-8 bytes. Multibyte output can therefore be truncated even in a large buffer; use expr_sprintf_text() for it.
 * A non-NULL buffer with positive capacity is NUL-terminated after successful formatting.
 *
 * @param out Optional caller-owned buffer; NULL or zero out_size disables copying.
 * @param out_size Output buffer capacity in bytes, including the terminating NUL.
 * @param fmt Borrowed NUL-terminated format string; expression conversions consume expr_t pointers.
 * @param ... Arguments matching fmt; expression arguments are borrowed, not consumed.
 * @return Full formatted string_length before truncation; -1 on formatting failure or length exceeding INT_MAX.
 */
int expr_sprintf(char *out, size_t out_size, const char *fmt, ...);

/**
 * @brief Print expression-aware formatted text to stdout.
 *
 * Supports `%n` expression style, `%nu` unbound style, `%nt` TeX style, and
 * `%nf` function style.
 *
 * `%N` selects scientific numeric formatting for embedded number_t values
 * while keeping the same expression style selection rules.
 *
 * @param fmt Borrowed NUL-terminated format string; expression conversions consume expr_t pointers.
 * @param ... Arguments matching fmt; expression arguments are borrowed, not consumed.
 * @return Result of string_printf for the formatted text; -1 if formatting fails.
 * @deprecated Use fmt_print() with FMT() bindings; retained for compatibility.
 */
int expr_printf(const char *fmt, ...) MARS_DEPRECATED("Use fmt_print() with FMT() bindings instead.");

/**
 * @brief Print the expression-style string representation of @p expr to stdout.
 *
 * Equivalent to calling expr_to_text(expr, style_EXPRESSION) and printing
 * the result, followed by a newline.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 */
void expr_print(const expr_t *expr);

/* ------------------------------------------------------------------------- */
/* Parsing                                                                   */
/* ------------------------------------------------------------------------- */

/**
 * @brief Construct an expr_t from an expression-style string.
 *
 * Accepts strings in the format produced by expr_to_text(f, style_EXPRESSION):
 *
 *   { expr }
 *   { expr | x₀ = val, ...; [name] = val, ... }
 *
 * The parser also accepts a legacy pure named constant form:
 *
 *   { name = val }
 *
 * Variables appear before the ';' in the binding section; named constants
 * appear after it.
 *
 * The following ASCII alternatives are accepted in addition to the canonical
 * Unicode forms:
 *
 *   @p _N       subscript digit (x_0 ≡ x₀); interchangeable with U+2080–U+2089
 *               within the same string
 *   @p *        explicit multiplication (c * sin(x) ≡ c·sin(x)); spaces around
 *               @p * are permitted
 *   @p ^N       integer exponent on a function name (sin^2 ≡ sin²) or on a
 *               sub-expression ((x+1)^2 ≡ (x+1)²)
 *
 * Bracketed names (@p [my var], @p [2pi], …) are supported for identifiers
 * that do not fit the single-letter-plus-subscript rule. The input-only
 * @p $[name] alias is accepted and canonicalised to @p [name].
 *
 * If there is no binding section and the expression still contains symbolic
 * names, bare inference uses these defaults:
 *   @p e, @p pi, @p π, @p @pi, @p @phi, and @p @gamma become named constants
 *   with built-in values
 *   @p a, @p b, @p c, @p d and their indexed forms become named constant
 *   placeholders initialised to NaN
 *   everything else, including @p τ and @p @tau, becomes a named variable
 *   initialised to NaN
 *
 * The @p @S integral operator is completed during parsing. Without an upper
 * substitution, @c @S f(x) dx returns the indefinite family @c F(x)+C_0.
 * With an upper substitution, @c @S^u f(x) dx returns the single
 * antiderivative @c F(u). Literal @c ∫ syntax constructs an integral node
 * instead.
 *
 * Finite sums and products use @c @Z_k=1^n term and @c @P_k=1^n term.
 * Omitting @c ^n creates a formal infinite sum or product. The index is local
 * to the operator and is not returned as a binding.
 *
 * If @p bnd_out is non-NULL and the parsed expression is symbolic, the
 * function also returns an opaque bindings object that can be queried with
 * expr_bindings_get() and later released with expr_bindings_free(). If bindings are not needed,
 * pass NULL.
 *
 * Apart from operators such as @p @S that explicitly request evaluation,
 * parsing is source-preserving: it canonicalises notation such as @p pi to
 * @p π and @p e to @p e, but it does not run a whole-expression algebraic
 * simplification pass. Call expr_simplify() explicitly when the simplified
 * equivalent is wanted.
 *
 * The outer expression braces are optional on input. Bare shorthand such as
 * @c x+y is equivalent to @c {x+y}; MARS infers and returns its bindings.
 *
 * Returns an owning handle on success, or NULL on error (details written to
 * stderr). The caller must call expr_free() on the returned pointer exactly
 * once.
 *
 * @param s Borrowed NUL-terminated expression source.
 * @param bnd_out Optional output pointer receiving owned bindings; release with expr_bindings_free.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_string(const char *s, expr_bindings_t **bnd_out);

/**
 * @brief Parse an expression and return its native series derivation in TeX when applicable.
 *
 * This accepts the same grammar and ownership rules as expr_from_string(). When the source contains a recognised
 * finite series ellipsis, @p derivation_TeX_out receives an owning aligned TeX rendering containing the inferred
 * sigma formula followed by the simplified result. Otherwise it receives @c NULL. Release it with string_free().
 *
 * @param s Borrowed NUL-terminated expression source.
 * @param bnd_out Optional output pointer receiving owned bindings; release with expr_bindings_free.
 * @param derivation_TeX_out Optional output pointer receiving owned derivation text, or NULL if absent; release with
 *   string_free.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_string_with_derivation_TeX(const char *s, expr_bindings_t **bnd_out,
                                             string_t **derivation_TeX_out);

/**
 * @brief Construct an expr_t from text stored in a string.
 *
 * This accepts the same grammar as expr_from_string(), but takes a @c string_t
 * so callers can enter the expression parser without exposing the parser to
 * raw C-string ownership or lifetime details.
 *
 * Returns an owning handle on success, or NULL on error (details written to
 * stderr). The caller must call expr_free() on the returned pointer exactly
 * once.
 *
 * @param text Borrowed input text; not modified or consumed.
 * @param bnd_out Optional output pointer receiving owned bindings; release with expr_bindings_free.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_text(const string_t *text, expr_bindings_t **bnd_out);

/**
 * @brief Parse a MARS Function-style expression body from text.
 *
 * Identifiers are read maximally and whitespace before call parentheses is insignificant, so @c w and @c w(x) are
 * respectively a value and a call. Multiplication must be explicit with @c . or @c *. Registered calls are resolved
 * through the built-in function table; other call names construct arbitrary symbolic functions. This parses only an
 * expression body, not the declaration and statements emitted by @c expr_to_text(..., style_FUNCTION).
 *
 * If @p bnd_out is non-NULL, it receives inferred value bindings and must be released with expr_bindings_free(). The
 * function name in a call is not returned as a value binding. The caller owns the returned expression.
 *
 * @param text Borrowed input text; not modified or consumed.
 * @param bnd_out Optional output pointer receiving owned bindings; release with expr_bindings_free.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_function_body_text(const string_t *text, expr_bindings_t **bnd_out);

/**
 * @brief Parse a MARS Function-style expression body from a C string.
 *
 * This is the plain C-string counterpart to expr_from_function_body_text(). The caller owns the returned expression
 * and must release it with expr_free().
 *
 * @param source Borrowed Function-style expression-body source; not modified or consumed.
 * @param bnd_out Optional output pointer receiving owned bindings; release with expr_bindings_free.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_function_body(const char *source, expr_bindings_t **bnd_out);

/**
 * @brief Parse a Function-style expression body using caller-supplied symbols.
 *
 * Names and symbols are borrowed during parsing. Symbols are resolved before calculus operations, so intermediate
 * expressions retain their algebraic dependencies. Names must be unique and every referenced variable must be
 * supplied. Returns an owning expression, released with expr_free(), or NULL on a parse error.
 *
 * @param source Borrowed Function-style expression-body source; not modified or consumed.
 * @param names Borrowed array of unique symbol names, paired by index with symbols.
 * @param symbols Borrowed array of expression nodes corresponding to names; retained where used.
 * @param count Number of entries in each of names and symbols.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_function_body_with_symbols(const char *source, const char *const *names,
                                            expr_t *const *symbols, size_t count);

/**
 * @brief Parse Function-style body text using borrowed names and symbols.
 *
 * This is the string_t counterpart of expr_from_function_body_with_symbols(). The returned expression is owned
 * by the caller; the source, names and symbol handles remain owned by their caller.
 *
 * @param source Borrowed Function-style expression-body source; not modified or consumed.
 * @param names Borrowed array of unique symbol names, paired by index with symbols.
 * @param symbols Borrowed array of expression nodes corresponding to names; retained where used.
 * @param count Number of entries in each of names and symbols.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_function_body_text_with_symbols(const string_t *source, const string_t *const *names,
                                                 expr_t *const *symbols, size_t count);

/**
 * @brief Serialise an expression into a SQLite-ready payload.
 *
 * The payload uses the round-trippable @c style_EXPRESSION text format. On
 * success, the caller owns @p out_type, @p out_encoding, and @p out_data and
 * must release them with @c string_free() and @c free().
 *
 * @param expr Expression to serialise.
 * @param out_type Receives a newly allocated type label.
 * @param out_encoding Receives a newly allocated encoding label.
 * @param out_data Receives a newly allocated payload buffer.
 * @param out_len Receives the payload length in bytes.
 * @return @c true on success, otherwise @c false.
 */
bool expr_serialize(const expr_t *expr, string_t **out_type, string_t **out_encoding, void **out_data, size_t *out_len);

/**
 * @brief Reconstruct an expression from a serialised payload.
 *
 * Parsed bindings, if any, are created internally and owned by the returned
 * expression in the usual way.
 *
 * @param data Serialised payload bytes.
 * @param len Payload length in bytes.
 * @param type Stored type label.
 * @param encoding Stored encoding label.
 * @return Newly allocated expression on success, otherwise @c NULL.
 */
expr_t *expr_deserialise(const void *data, size_t len, const string_t *type, const string_t *encoding);

/**
 * @brief Look up a parsed binding by name.
 *
 * The lookup accepts normalised binding names. Bracketed names may be queried
 * either as @p [radius] or @p radius. Greek-style aliases are normalised too,
 * so a parsed binding may be queried using its plain ASCII, at-prefixed ASCII,
 * or Unicode spelling, for example @p theta, @p @theta, or @p θ.
 *
 * Returns the borrowed `expr_t *` leaf for that binding, or NULL if no such
 * binding exists.
 *
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @param name Borrowed symbolic name; copied or normalised when stored.
 * @return Borrowed binding node, or NULL when unavailable; retain it explicitly to extend its lifetime.
 */
expr_t *expr_bindings_get(expr_bindings_t *bnd, const char *name);

/**
 * @brief Look up a parsed binding by string name.
 *
 * This is the string_t-based counterpart to expr_bindings_get(). The lookup
 * name is borrowed and may be queried with the same aliases accepted by the
 * raw-string convenience wrapper.
 *
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @param name Borrowed symbolic name; copied or normalised when stored.
 * @return Borrowed binding node, or NULL when unavailable; retain it explicitly to extend its lifetime.
 */
expr_t *expr_bindings_get_text(expr_bindings_t *bnd, const string_t *name);

/**
 * @brief Borrow the number of entries in @p bnd.
 *
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @return Number of bindings, or zero for a NULL table.
 */
size_t expr_bindings_count(const expr_bindings_t *bnd);

/**
 * @brief Borrow binding metadata by index.
 *
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @param index Zero-based binding index; must be less than expr_bindings_count for a valid entry.
 * @return Borrowed name, or NULL for a NULL table or out-of-range index; valid while the table owns it.
 */
const char *expr_bindings_name_at(const expr_bindings_t *bnd, size_t index);

/**
 * @brief Borrow the normalised binding name at a zero-based index.
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @param index Zero-based binding index; must be less than expr_bindings_count for a valid entry.
 * @return Borrowed name string, or NULL for a NULL table or out-of-range index; do not free it.
 */
const string_t *expr_bindings_name_text_at(const expr_bindings_t *bnd, size_t index);

/**
 * @brief Borrow the expression node stored at a zero-based binding index.
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @param index Zero-based binding index; must be less than expr_bindings_count for a valid entry.
 * @return Borrowed binding node, or NULL for a NULL table or out-of-range index; do not free it.
 */
expr_t *expr_bindings_expr_at(expr_bindings_t *bnd, size_t index);

/**
 * @brief Report whether a binding at a zero-based index is a named constant.
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @param index Zero-based binding index; must be less than expr_bindings_count for a valid entry.
 * @return True for a constant entry; false for a variable, NULL table or out-of-range index.
 */
bool expr_bindings_is_constant_at(const expr_bindings_t *bnd, size_t index);

/**
 * @brief Report whether parsing applied explicit derivative syntax.
 *
 * This distinguishes an input such as @c Dxx(f(x)) from the ordinary
 * expression tree produced after that derivative has been evaluated.
 *
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @return True if explicit derivative syntax was applied; false otherwise, including NULL.
 */
bool expr_bindings_has_symbolic_derivative(const expr_bindings_t *bnd);

/**
 * @brief Report whether parsing applied symbolic integral syntax.
 *
 * This records an @c @S operation even when expr_from_string() completed it
 * into an antiderivative expression containing no integral node.
 *
 * @param bnd Borrowed binding table to inspect; not consumed.
 * @return True if symbolic integral syntax was applied; false otherwise, including NULL.
 */
bool expr_bindings_has_symbolic_integral(const expr_bindings_t *bnd);

/**
 * @brief Apply one binding value edit and return a canonical expression.
 *
 * Binding lookup, value parsing, constant removal, and expression
 * simplification are all performed by the expression library. An empty value
 * removes a constant binding from the expression and leaves a variable
 * unresolved. On success, @p bindings_out receives bindings for the returned
 * expression.
 *
 * @param expr Borrowed input expression; not consumed. Its evaluation caches may be updated.
 * @param bindings Borrowed binding table; ownership remains with the caller.
 * @param name Borrowed symbolic name; copied or normalised when stored.
 * @param value_text Borrowed value text; an empty value removes a constant or leaves a variable unresolved.
 * @param bindings_out Optional output pointer receiving owned bindings; release with expr_bindings_free. Set to NULL
 *   on failure.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_edit_binding(const expr_t *expr, const expr_bindings_t *bindings, const char *name, const char *value_text,
                          expr_bindings_t **bindings_out);

/**
 * @brief Destroy an opaque bindings object returned by expr_from_string().
 *
 * @param bnd Owned binding table to destroy; NULL is harmless.
 */
void expr_bindings_free(expr_bindings_t *bnd);

/**
 * @brief Construct an expr_t from a bare expression string using supplied symbols.
 *
 * This parser accepts the same expression grammar as expr_from_string(), but
 * without the outer braces or binding section. Symbol resolution is performed
 * against the supplied @p names / @p symbols table.
 *
 * Each entry in @p names is matched to the corresponding entry in @p symbols.
 * The parser borrows those symbols during parsing and returns a new owning
 * handle for the parsed expression.
 *
 * Returns an owning handle on success, or NULL on error (details written to
 * stderr). The caller must call expr_free() on the returned pointer exactly once.
 *
 * @param expr Borrowed expression source text; not modified or consumed.
 * @param names Borrowed array of unique symbol names, paired by index with symbols.
 * @param symbols Borrowed array of expression nodes corresponding to names; retained where used.
 * @param nsymbols Number of entries in each of names and symbols.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_expression_string(const char *expr, const char *const *names, expr_t *const *symbols,
                                    size_t nsymbols);

/**
 * @brief Construct an expression from bare expression text using supplied symbols.
 *
 * This is the string_t-based counterpart to expr_from_expression_string(). The
 * input text is borrowed and is not modified.
 *
 * @param expr Borrowed expression source text; not modified or consumed.
 * @param names Borrowed array of unique symbol names, paired by index with symbols.
 * @param symbols Borrowed array of expression nodes corresponding to names; retained where used.
 * @param nsymbols Number of entries in each of names and symbols.
 * @return Owned expression; release with expr_free. NULL when the operation reports failure.
 */
expr_t *expr_from_expression_text(const string_t *expr, const string_t *const *names, expr_t *const *symbols,
                                  size_t nsymbols);

/**
 * @brief Borrow an expression for typed native presentation.
 * @param value Borrowed expression, never evaluated, modified or released; NULL fails when rendered.
 * @return Allocation-free descriptor, valid while the expression remains alive and unchanged.
 * @note Including this header enables FMT() selection. Capturing cannot fail
 * or change formatting diagnostics. Native presentations and their validation are owned by this module.
 */
fmt_arg_t fmt_arg_expression(const expr_t *value);

#undef MARS_FMT_SELECT_EXPR_
/** @brief Enable this module's constructor in FMT() without changing other type associations. */
#define MARS_FMT_SELECT_EXPR_(value, next) \
    _Generic((value), expr_t *: fmt_arg_expression, const expr_t *: fmt_arg_expression, default: next)

#endif /* MARS_EXPRESSION_H */
