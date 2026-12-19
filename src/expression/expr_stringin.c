/**
 * @file expr_stringin.c
 * @brief Expression and function-body parsing.
 *
 * Parses native mathematical notation, bindings and generated function bodies into expression graphs. Shared
 * scanner and symbol-table helpers keep Unicode aliases and variable identity consistent.
 * Numeric literals share the binding reader so finite real decimals retain exact symbolic coefficients.
 *
 * This is part of the expr_t implementation. Preserve expression ownership, symbol identity and mathematical
 * domain restrictions when extending these operations.
 */

/* expr_stringin.c - construct a expr_t from an expression-style string
 *
 * Accepts bare expression shorthand or strings in the format produced by
 * expr_to_text(f, style_EXPRESSION):
 *
 *   expr
 *   { expr }
 *   { expr | x₀ = val, ...; [name] = val, ... }
 *
 * The parser also accepts a legacy pure named constant form:
 *
 *   { name = val }
 *
 * Variables appear before the ';' in the binding section; named constants
 * appear after it. If there is no ';', all bindings are treated as variables.
 * If the binding section begins with ';', all bindings are treated as named
 * constants. If there is no binding section and the expression still contains
 * symbolic names, the parser infers variables and named constants from common
 * mathematical conventions and initialises every discovered symbol to NaN.
 * The parser also accepts the following ASCII alternatives for convenience:
 *
 *   N or _N     trailing subscript digit N (0–9), normalised to U+2080+N
 *               internally so x0, x_0 and x₀ are interchangeable within the
 *               same string
 *
 *   *           explicit multiplication in place of middle-dot (·) or
 *               implicit juxtaposition; spaces around '*' are permitted
 *
 *   ^N          integer exponent on a function name (sin^2, cos^3, …) or
 *               on a sub-expression, in place of Unicode superscripts
 *               (², ³, …)
 *
 *   @S ... dt or @S^x ... dt
 *               integral sign stand-in for an unevaluated integral
 *
 *   integral(f_expr, t, x)
 *               ASCII function-style form for an unevaluated integral with
 *               upper variable x, displayed integrand f_expr, and dummy
 *               integration variable t
 *
 * Bracketed names ([my var], [2pi], …) are supported for identifiers that
 * do not fit the single-letter-plus-subscript rule. The input-only $[name]
 * alias is accepted and canonicalised to [name].
 *
 * Returns an owning expr_t* on success, NULL on parse error (details written
 * to stderr).  The caller must call expr_free() on the returned pointer exactly
 * once.
 */

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string-t.h"
#include "qfloat-t.h"
#include "expression-t.h"

#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "internal/number_internal.h"

#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_bindings.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_binding_simplify.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_maths.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_stringin_scan.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_internal.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_series_notation.h"
#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_notation_internal.h"

/* Restore detached bound-Expression qualifications before parsing the body. */

bool expr_distribution_restore(string_t **body, string_t **conditions);

/* ------------------------------------------------------------------ */
/* Parser state                                                         */
/* ------------------------------------------------------------------ */

typedef enum {
    EXPR_PARSE_EXPRESSION_SYNTAX,
    EXPR_PARSE_FUNCTION_SYNTAX,
    EXPR_PARSE_DIFFERENTIAL_SYNTAX,
} expr_parse_syntax_t;

/* Scoped to source-programme parsing; ordinary @S parsing still evaluates symbolically. */
static _Thread_local bool preserve_calculus_operations;
/* Explicit operator-notation input must retain operand order instead of using commutative simplification. */
static _Thread_local bool preserve_notation_operations;
/* Optional enclosing binding parse observes draws, including those in nested native calls. */
static _Thread_local bool *sampling_observer;

typedef struct {
    number_t *values;
    size_t count;
    size_t capacity;
    size_t position;
} expr_sampling_frame_t;

/* A construction owns this short-lived dense sequence; speculative passes replay it by occurrence index. */
static _Thread_local expr_sampling_frame_t *sampling_frame;

static void sampling_frame_clear(expr_sampling_frame_t *frame)
{
    for (size_t i = 0; i < frame->count; ++i)
        num_destroy(frame->values + i);
    free(frame->values);
}

typedef struct {
    symtab_t functions;
    expr_t *argument;
} expr_prime_shorthand_t;

typedef struct {
    string_cursor_t *cursor;
    symtab_t *syms;
    expr_parse_syntax_t syntax;
    int error;
    string_t *errmsg;
    bool has_symbolic_derivative;
    bool has_symbolic_integral;
    bool preserve_formal_derivatives;
    bool absolute_value_body;
    unsigned transform_depth;
    expr_prime_shorthand_t *prime_shorthand;
    symtab_t symbolic_integral_variables;
    symtab_t symbolic_functions;
    bool report_errors;
} expr_parse_state_t;

static void set_error(expr_parse_state_t *p, const char *msg)
{
    if (!p->error) {
        p->error = 1;
        if (p->errmsg)
            string_append_cstr(p->errmsg, msg ? msg : "");
    }
}

static string_t *expr_node_name_as_text(const expr_t *node, const string_t *fallback)
{
    if (node && node->name && *node->name)
        return string_new_with(node->name);
    return fallback ? string_clone(fallback) : NULL;
}

static int expr_parse_state_init(expr_parse_state_t *p, string_view_t text, symtab_t *syms, expr_parse_syntax_t syntax)
{
    if (!p)
        return -1;

    p->cursor = string_cursor_new_view(text);
    if (!p->cursor)
        return -1;
    p->syms = syms;
    p->syntax = syntax;
    p->error = 0;
    p->errmsg = string_new();
    p->has_symbolic_derivative = false;
    p->has_symbolic_integral = false;
    p->transform_depth = 0u;
    p->prime_shorthand = NULL;
    p->preserve_formal_derivatives = false;
    p->absolute_value_body = false;
    symtab_init(&p->symbolic_integral_variables);
    symtab_init(&p->symbolic_functions);
    p->report_errors = true;

    if (!p->errmsg) {
        string_cursor_free(p->cursor);
        p->cursor = NULL;
        return -1;
    }
    return 0;
}

static void expr_parse_state_dispose(expr_parse_state_t *p)
{
    if (!p)
        return;

    string_cursor_free(p->cursor);
    p->cursor = NULL;
    string_free(p->errmsg);
    p->errmsg = NULL;
    symtab_free(&p->symbolic_integral_variables);
    symtab_free(&p->symbolic_functions);
}

static size_t expr_parse_pos(const expr_parse_state_t *p)
{
    return string_cursor_position(p->cursor);
}

static int expr_parse_at_end(const expr_parse_state_t *p)
{
    return string_cursor_done(p->cursor);
}

static int expr_parse_peek_ascii(const expr_parse_state_t *p, unsigned char *out)
{
    return string_cursor_peek_ascii(p->cursor, out);
}

static int expr_parse_peek_value(const expr_parse_state_t *p, uint32_t *out, size_t *width_out)
{
    return expr_parse_cursor_peek_value(p ? p->cursor : NULL, out, width_out);
}

static int expr_parse_skip(expr_parse_state_t *p, size_t count)
{
    return string_cursor_skip(p->cursor, count);
}

static int expr_parse_set_pos(expr_parse_state_t *p, size_t pos)
{
    return string_cursor_seek(p->cursor, pos) == 0;
}

static int expr_parse_consume_char(expr_parse_state_t *p, unsigned char ch)
{
    return expr_parse_cursor_consume_char(p->cursor, (char)ch);
}

static void expr_parse_skip_spaces(expr_parse_state_t *p)
{
    string_cursor_skip_spaces(p->cursor);
}

static string_view_t expr_parse_text(const expr_parse_state_t *p)
{
    return string_cursor_view_between(0u, string_cursor_end_position(p->cursor), p->cursor);
}

/* ------------------------------------------------------------------ */
/* Forward declarations                                                 */
/* ------------------------------------------------------------------ */

static expr_t *parse_addexpr(expr_parse_state_t *p);
static expr_t *parse_mulexpr(expr_parse_state_t *p);
static expr_t *parse_signed_power(expr_parse_state_t *p);
static expr_t *parse_enclosed_addexpr(expr_parse_state_t *p, char closing, const char *errmsg);
static expr_t *parse_atom(expr_parse_state_t *p, bool allow_ascii_rational_literal);

static expr_t *build_ascii_integral_expr(const expr_t *upper, const expr_t *display_integrand, const expr_t *dummy);
static expr_t *build_ascii_bounded_integral_expr(const expr_t *lower, const expr_t *upper,
                                                 const expr_t *display_integrand, const expr_t *dummy);
static expr_t *expr_finite_sum_from_args(size_t argument_count, expr_t *const *arguments);
static expr_t *expr_finite_product_from_args(size_t argument_count, expr_t *const *arguments);
static expr_t *expr_zeta_from_args(size_t argument_count, expr_t *const *arguments);
static expr_t *expr_zetap_from_args(size_t argument_count, expr_t *const *arguments);
static expr_t *build_sine_integral_expr(const expr_t *argument);
static expr_t *build_cosine_integral_expr(const expr_t *argument);
static expr_t *parse_signed_power_operand_mode(expr_parse_state_t *p, bool allow_ascii_rational_literal);
static expr_t *parse_signed_power_operand(expr_parse_state_t *p);
static int parse_required_char(expr_parse_state_t *p, char expected, const char *errmsg);
static size_t scan_unicode_fraction_len_view(string_view_t view, size_t pos);
static size_t scan_special_number_literal_len_view(string_view_t view, size_t pos);
static size_t scan_number_atom_len_view(string_view_t view, size_t pos);
static expr_t *parse_expression_view(string_view_t text, symtab_t *syms, const char *context_label, int report_errors);
static expr_t *parse_expression_view_with_metadata(string_view_t text, symtab_t *syms, const char *context_label,
                                                   int report_errors, expr_parse_syntax_t syntax,
                                                   bool preserve_formal_derivatives,
                                                   bool *has_symbolic_derivative_out, bool *has_symbolic_integral_out,
                                                   expr_bindings_t **symbolic_integral_bindings_out);
static void symtab_discard_storage(symtab_t *t);

static int symtab_clone_borrowed_except_text(symtab_t *dst, const symtab_t *src, const string_t *except_name);

#define INTEGRAL_SIGN_CODEPOINT 0x222Bu

/* True if we're at the middle dot · (U+00B7, UTF-8: 0xC2 0xB7). */
static int at_middle_dot(const expr_parse_state_t *p)
{
    uint32_t cp = 0u;

    return expr_parse_cursor_peek_value_at(p->cursor, expr_parse_pos(p), &cp, NULL) && cp == 0x00B7u;
}

/* True if the current position can start a new multiplication factor.
 * The caller decides whether whitespace should be skipped before this probe. */
static int can_start_factor(const expr_parse_state_t *p)
{
    size_t pos = expr_parse_pos(p);
    string_view_t text = expr_parse_text(p);
    unsigned char c = 0u;
    uint32_t uc = 0u;
    size_t len = 0u;

    if (at_middle_dot(p))
        return 1;
    if (scan_unicode_fraction_len_view(text, pos) > 0u)
        return 1;
    if (scan_special_number_literal_len_view(text, pos) > 0u)
        return 1;
    if (expr_parse_peek_value(p, &uc, &len) &&
        (fs_is_letter(uc) || uc == 0x230A || uc == 0x2308 || uc == 0x221A || uc == INTEGRAL_SIGN_CODEPOINT))
        return 1;
    if (!expr_parse_peek_ascii(p, &c))
        return 0;
    if (c == '|')
        return !p->absolute_value_body;
    if (c == ')' || c == '}' || c == ',' || c == ';')
        return 0;
    if (c == ' ')
        return 0;
    if (c == '[' || c == '(' || c == '{' || c == '@')
        return 1;
    if (isdigit(c) || c == '.')
        return 1;
    return 0;
}

typedef expr_t *(*unary_fn)(const expr_t *);
typedef expr_t *(*binary_fn)(const expr_t *, const expr_t *);
typedef expr_t *(*ternary_fn)(const expr_t *, const expr_t *, const expr_t *);
typedef expr_t *(*senary_fn)(const expr_t *, const expr_t *, const expr_t *, const expr_t *, const expr_t *,
                             const expr_t *);
typedef expr_t *(*variadic_fn)(size_t, expr_t *const *);

/* ------------------------------------------------------------------ */
/* Function dispatch                                                   */
/* ------------------------------------------------------------------ */

/* Function keyword table.
 *
 * Fixed aliases live here too, so the parser has one source of truth for
 * supported spellings.  The only function-like spelling handled separately is
 * ψ⁽ⁿ⁾(...), whose order is encoded in the token itself. */
#define FUNC_TABLE_SIZE 417
#define FUNC_HASH_BUCKETS 512
#define FUNC_KEYWORD_MAX_BYTES 18u

typedef struct {
    const char *kw;
    unsigned arity;
    const expr_ops_t *ops;
    unary_fn ufn;
    binary_fn bfn;
    ternary_fn tfn;
    senary_fn sfn;
    variadic_fn vfn;
} func_entry_t;

static expr_t *parse_rand_from_args(size_t count, expr_t *const *arguments)
{
    (void)arguments;
    if (count != 0)
        return NULL;
    number_t value;
    bool frame_owns_value = false;
    if (sampling_frame && sampling_frame->position < sampling_frame->count) {
        value = sampling_frame->values[sampling_frame->position++];
        frame_owns_value = true;
    } else {
        value = num_rand();
        if (sampling_frame && num_is_finite(value)) {
            if (sampling_frame->count == sampling_frame->capacity) {
                size_t capacity = sampling_frame->capacity ? sampling_frame->capacity * 2 : 4;
                if (capacity < sampling_frame->capacity || capacity > SIZE_MAX / sizeof(number_t)) {
                    num_destroy(&value);
                    return NULL;
                }
                number_t *values = realloc(sampling_frame->values, capacity * sizeof *values);
                if (!values) {
                    num_destroy(&value);
                    return NULL;
                }
                sampling_frame->values = values;
                sampling_frame->capacity = capacity;
            }
            sampling_frame->values[sampling_frame->count++] = num_scope_detach(value);
            ++sampling_frame->position;
            frame_owns_value = true;
        }
    }
    expr_t *result = num_is_finite(value) ? expr_new_const(value) : NULL;
    if (result)
        result->binding_expr = expr_binding_expr_new_sampled_call("rand()", value);
    if (!frame_owns_value)
        num_destroy(&value);
    if (result && sampling_observer)
        *sampling_observer = true;
    return result;
}

static expr_t *parse_bessel_I_zero(const expr_t *argument)
{
    expr_t *order = expr_const_zero();
    expr_t *result = expr_bessel_I(order, argument);
    expr_free(order);
    return result;
}

static expr_t *parse_struve_H_zero(const expr_t *argument)
{
    expr_t *order = expr_const_zero();
    expr_t *result = expr_struve_H(order, argument);
    expr_free(order);
    return result;
}

static expr_t *parse_struve_L_zero(const expr_t *argument)
{
    expr_t *order = expr_const_zero();
    expr_t *result = expr_struve_L(order, argument);
    expr_free(order);
    return result;
}

static expr_t *parse_bessel_K_zero(const expr_t *argument)
{
    expr_t *order = expr_const_zero();
    expr_t *result = expr_bessel_K(order, argument);
    expr_free(order);
    return result;
}

static expr_t *parse_bessel_Y_zero(const expr_t *argument)
{
    expr_t *order = expr_const_zero();
    expr_t *result = expr_bessel_Y(order, argument);
    expr_free(order);
    return result;
}

static expr_t *parse_bessel_J_zero(const expr_t *argument)
{
    expr_t *order = expr_const_zero();
    expr_t *result = expr_bessel_J(order, argument);
    expr_free(order);
    return result;
}

/* The explicit-coordinate overload serialises formal derivatives without inventing callable names.
 * Keep the existing two-argument, symbolic-order form unchanged. */
static expr_t *parse_derivative_function(size_t count, expr_t *const *args)
{
    if (count == 2u)
        return expr_new_ordered_derivative(args[0], args[1]);
    if (count != 3u || expr_is_unnamed_const(args[1]))
        return NULL;
    number_t value = NUM_NAN;
    long numerator = 0, denominator = 0;
    bool valid = expr_match_const_value(args[2], &value) &&
                 num_get_small_rational(value, &numerator, &denominator) && denominator == 1 && numerator >= 0;
    num_destroy(&value);
    if (!valid)
        return NULL;
    if (numerator == 0)
        return expr_clone(args[0]);
    size_t previous = expr_formal_derivative_order(args[0]);
    size_t repeat = (size_t)numerator;
    if (repeat > SIZE_MAX - previous || previous + repeat > SIZE_MAX / sizeof(expr_t *))
        return NULL;
    size_t order = previous + repeat;
    expr_t **wrts = calloc(order, sizeof(*wrts));
    if (!wrts)
        return NULL;
    for (size_t i = 0u; i < previous; ++i)
        wrts[i] = (expr_t *)expr_formal_derivative_wrt_at(args[0], i);
    for (size_t i = previous; i < order; ++i)
        wrts[i] = args[1];
    const expr_t *operand = previous ? expr_formal_derivative_dependent(args[0]) : args[0];
    expr_t *out = expr_new_formal_derivative(operand, order, wrts);
    free(wrts);
    return out;
}

static const unsigned char s_func_displacements[FUNC_HASH_BUCKETS] = {
    0, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 4, 0, 0, 0, 0,
    0, 0, 4, 0, 0, 0, 3, 1, 0, 4, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 1, 0, 0, 2, 1, 0, 0, 7, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0, 3, 0, 0, 2, 0, 0, 0, 1,
    2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 3, 9, 1, 1, 0, 0, 0, 5, 0, 3, 3, 0, 0, 11, 1,
    0, 0, 7, 0, 0, 0, 0, 0, 0, 3, 0, 6, 4, 2, 0, 0,
    0, 0, 3, 4, 2, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0,
    0, 0, 0, 0, 2, 0, 1, 0, 8, 2, 0, 0, 0, 0, 0, 13,
    0, 0, 1, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 2, 0, 0, 0, 1, 2, 9, 0, 4, 2, 0, 1, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 1, 0, 0, 0,
    0, 2, 1, 3, 0, 0, 8, 0, 0, 17, 2, 0, 0, 19, 0, 2,
    0, 0, 0, 0, 6, 0, 0, 6, 0, 0, 2, 0, 0, 0, 1, 0,
    4, 0, 0, 4, 2, 2, 0, 0, 0, 0, 0, 1, 0, 2, 10, 1,
    4, 1, 0, 5, 0, 1, 11, 0, 12, 0, 0, 0, 0, 5, 0, 0,
    0, 0, 1, 1, 1, 2, 4, 2, 2, 0, 8, 0, 0, 0, 0, 26,
    0, 28, 0, 0, 0, 0, 12, 0, 0, 1, 0, 31, 0, 13, 0, 0,
    0, 0, 0, 0, 9, 0, 0, 7, 1, 10, 0, 0, 0, 6, 0, 0,
    0, 0, 7, 0, 6, 0, 0, 5, 2, 0, 19, 3, 0, 0, 0, 0,
    0, 3, 0, 3, 0, 0, 6, 37, 0, 0, 0, 0, 0, 0, 20, 4,
    2, 0, 2, 0, 1, 0, 0, 2, 8, 0, 25, 0, 0, 2, 76, 0,
    3, 0, 5, 6, 7, 4, 7, 6, 6, 0, 13, 6, 1, 0, 23, 0,
    0, 0, 0, 0, 4, 0, 12, 9, 0, 1, 20, 0, 0, 17, 18, 4,
    0, 3, 0, 14, 0, 3, 0, 5, 3, 58, 7, 6, 0, 0, 0, 3,
    48, 0, 80, 0, 0, 0, 0, 4, 0, 89, 0, 0, 1, 0, 0, 0,
    17, 0, 100, 16, 33, 15, 0, 0, 9, 4, 21, 0, 109, 76, 0, 3,
    76, 0, 0, 114, 0, 4, 14, 0, 0, 0, 7, 10, 2, 0, 10, 117,
    0, 0, 0, 0, 0, 1, 6, 13, 0, 0, 0, 4, 0, 4, 0, 0,
    28, 17, 0, 0, 0, 0, 1, 0, 68, 0, 98, 9, 0, 165, 146, 1,
    13, 0, 166, 0, 119, 19, 21, 0, 0, 0, 0, 40, 170, 175, 82, 0,
};

// clang-format off
static const func_entry_t s_funcs[FUNC_TABLE_SIZE] = {
    [  0] = { .kw = "and",                .arity = 2u,       .bfn = expr_bit_and,          .ops = &ops_bit_and },
    [  1] = { .kw = "W0",                 .arity = 1u,       .ufn = expr_lambert_W0,       .ops = &ops_lambert_W0 },
    [  2] = { .kw = "binomial",           .arity = 2u,       .bfn = expr_binomial,         .ops = NULL },
    [  3] = { .kw = "acot",               .arity = 1u,       .ufn = expr_acot,             .ops = &ops_acot },
    [  4] = { .kw = "archaversin",        .arity = 1u,       .ufn = expr_archaversin,      .ops = &ops_archaversin },
    [  5] = { .kw = "rect",               .arity = 1u,       .ufn = expr_rect,             .ops = &ops_rect },
    [  6] = { .kw = "ψq",                 .arity = 2u,       .bfn = expr_qdigamma,         .ops = &ops_qdigamma },
    [  7] = { .kw = "SHR",                .arity = 2u,       .bfn = expr_shr,              .ops = &ops_shr },
    [  8] = { .kw = "dilog",              .arity = 1u,       .ufn = expr_dilog,            .ops = &ops_dilog },
    [  9] = { .kw = "F₂",                 .arity = UINT_MAX, .vfn = expr_appell_F2_args },
    [ 10] = { .kw = "derivative",         .arity = UINT_MAX, .vfn = parse_derivative_function },
    [ 11] = { .kw = "normal_cdf",         .arity = 1u,       .ufn = expr_normal_cdf,       .ops = &ops_normal_cdf },
    [ 12] = { .kw = "lommel_S",           .arity = 3u,       .tfn = expr_lommel_S,         .ops = &ops_lommel_S },
    [ 13] = { .kw = "rounds",             .arity = 2u,       .bfn = expr_rounds,           .ops = &ops_rounds },
    [ 14] = { .kw = "F₃",                 .arity = UINT_MAX, .vfn = expr_appell_F3_args },
    [ 15] = { .kw = "Clausen2",           .arity = 1u,       .ufn = expr_clausen2,         .ops = &ops_clausen2 },
    [ 16] = { .kw = "bessel_J",           .arity = 2u,       .bfn = expr_bessel_J,         .ops = &ops_bessel_J },
    [ 17] = { .kw = "wn",                 .arity = 2u,       .bfn = expr_lambert_Wn_xp,    .ops = &ops_lambert_Wn },
    [ 18] = { .kw = "bit_length",         .arity = 1u,       .ufn = expr_bit_length,       .ops = &ops_bit_length },
    [ 19] = { .kw = "asech",              .arity = 1u,       .ufn = expr_asech,            .ops = &ops_asech },
    [ 20] = { .kw = "gamma",              .arity = 1u,       .ufn = expr_gamma,            .ops = &ops_gamma },
    [ 21] = { .kw = "@Finv",              .arity = UINT_MAX, .vfn = expr_inverse_fourier_from_args },
    [ 22] = { .kw = "arcsec",             .arity = 1u,       .ufn = expr_asec,             .ops = &ops_asec },
    [ 23] = { .kw = "Li1",                .arity = 1u,       .ufn = expr_polylog1,         .ops = &ops_polylog1 },
    [ 24] = { .kw = "δℂ",                 .arity = 1u,       .ufn = expr_analytic_delta,   .ops = &ops_analytic_delta },
    [ 25] = { .kw = "F₁",                 .arity = 6u,       .sfn = expr_appell_F1 },
    [ 26] = { .kw = "prove_prime",        .arity = 1u,       .ufn = expr_prove_prime,      .ops = &ops_prove_prime },
    [ 27] = { .kw = "atan2",              .arity = 2u,       .bfn = expr_atan2,            .ops = &ops_atan2 },
    [ 28] = { .kw = "acosec",             .arity = 1u,       .ufn = expr_acosec,           .ops = &ops_acosec },
    [ 29] = { .kw = "Li₂⁻¹",              .arity = 1u,       .ufn = expr_diloginv,         .ops = &ops_diloginv },
    [ 30] = { .kw = "appellf3",           .arity = UINT_MAX, .vfn = expr_appell_F3_args },
    [ 31] = { .kw = "ψ⁽⁰⁾",               .arity = 1u,       .ufn = expr_digamma,          .ops = &ops_digamma },
    [ 32] = { .kw = "zetainvn",           .arity = 2u,       .bfn = expr_zetainvn,         .ops = &ops_zetainvn },
    [ 33] = { .kw = "tetragammainv",      .arity = 1u,       .ufn = expr_tetragammainv,    .ops = &ops_tetragammainv },
    [ 34] = { .kw = "cl₂",                .arity = 1u,       .ufn = expr_clausen2,         .ops = &ops_clausen2 },
    [ 35] = { .kw = "f3",                 .arity = UINT_MAX, .vfn = expr_appell_F3_args },
    [ 36] = { .kw = "arsech",             .arity = 1u,       .ufn = expr_asech,            .ops = &ops_asech },
    [ 37] = { .kw = "appell_F2",          .arity = UINT_MAX, .vfn = expr_appell_F2_args },
    [ 38] = { .kw = "LambertS",           .arity = UINT_MAX, .vfn = expr_lambert_args,     .ops = &ops_lambert_S },
    [ 39] = { .kw = "ℱ⁻¹",                .arity = UINT_MAX, .vfn = expr_inverse_fourier_from_args },
    [ 40] = { .kw = "besselj",            .arity = 2u,       .bfn = expr_bessel_J,         .ops = &ops_bessel_J },
    [ 41] = { .kw = "e1",                 .arity = 1u,       .ufn = expr_E1,               .ops = &ops_E1 },
    [ 42] = { .kw = "F_3",                .arity = UINT_MAX, .vfn = expr_appell_F3_args },
    [ 43] = { .kw = "L0",                 .arity = 1u,       .ufn = parse_struve_L_zero },
    [ 44] = { .kw = "coth",               .arity = 1u,       .ufn = expr_coth,             .ops = &ops_coth },
    [ 45] = { .kw = "K₀",                 .arity = 1u,       .ufn = parse_bessel_K_zero },
    [ 46] = { .kw = "clausen_2",          .arity = 1u,       .ufn = expr_clausen2,         .ops = &ops_clausen2 },
    [ 47] = { .kw = "polylog1inv",        .arity = 1u,       .ufn = expr_polylog1inv,      .ops = &ops_polylog1inv },
    [ 48] = { .kw = "rand",               .arity = UINT_MAX, .vfn = parse_rand_from_args },
    [ 49] = { .kw = "acosh",              .arity = 1u,       .ufn = expr_acosh,            .ops = &ops_acosh },
    [ 50] = { .kw = "ℒ",                  .arity = UINT_MAX, .vfn = expr_laplace_from_args },
    [ 51] = { .kw = "finite_part",        .arity = 1u,       .ufn = expr_finite_part,      .ops = &ops_finite_part },
    [ 52] = { .kw = "roundn",             .arity = 2u,       .bfn = expr_roundn,           .ops = &ops_roundn },
    [ 53] = { .kw = "acos",               .arity = 1u,       .ufn = expr_acos,             .ops = &ops_acos },
    [ 54] = { .kw = "bit_or",             .arity = 2u,       .bfn = expr_bit_or,           .ops = &ops_bit_or },
    [ 55] = { .kw = "signum",             .arity = 1u,       .ufn = expr_sgn,              .ops = &ops_sgn },
    [ 56] = { .kw = "appellf2",           .arity = UINT_MAX, .vfn = expr_appell_F2_args },
    [ 57] = { .kw = "normallogpdf",       .arity = 1u,       .ufn = expr_normal_logpdf,    .ops = &ops_normal_logpdf },
    [ 58] = { .kw = "pow_int",            .arity = 2u,       .bfn = expr_pow_xp,           .ops = &ops_pow },
    [ 59] = { .kw = "beta_pdf",           .arity = 3u,       .tfn = expr_beta_pdf },
    [ 60] = { .kw = "hacovercos",         .arity = 1u,       .ufn = expr_hacovercos,       .ops = &ops_hacovercos },
    [ 61] = { .kw = "bessely",            .arity = 2u,       .bfn = expr_bessel_Y,         .ops = &ops_bessel_Y },
    [ 62] = { .kw = "cdf",                .arity = 1u,       .ufn = expr_cdf,              .ops = &ops_cdf },
    [ 63] = { .kw = "sub",                .arity = 2u,       .bfn = expr_sub,              .ops = &ops_sub },
    [ 64] = { .kw = "LauricellaF",        .arity = UINT_MAX, .vfn = expr_lauricella_F_from_args },
    [ 65] = { .kw = "lg",                 .arity = 1u,       .ufn = expr_lg,               .ops = &ops_log10 },
    [ 66] = { .kw = "ln",                 .arity = 1u,       .ufn = expr_ln,               .ops = &ops_log },
    [ 67] = { .kw = "Li₂",                .arity = 1u,       .ufn = expr_dilog,            .ops = &ops_dilog },
    [ 68] = { .kw = "W_n",                .arity = 2u,       .bfn = expr_lambert_Wn_xp,    .ops = &ops_lambert_Wn },
    [ 69] = { .kw = "appellf1",           .arity = 6u,       .sfn = expr_appell_F1 },
    [ 70] = { .kw = "DiracDelta",         .arity = 1u,       .ufn = expr_delta,            .ops = &ops_delta },
    [ 71] = { .kw = "ChebyshevU",         .arity = 2u,       .bfn = expr_chebyshev_Un,     .ops = &ops_chebyshev_Un },
    [ 72] = { .kw = "logbeta_pdf",        .arity = 3u,       .tfn = expr_logbeta_pdf },
    [ 73] = { .kw = "lgammainv",          .arity = 1u,       .ufn = expr_lgammainv,        .ops = &ops_lgammainv },
    [ 74] = { .kw = "log",                .arity = 1u,       .ufn = expr_log10,            .ops = &ops_log10 },
    [ 75] = { .kw = "sec",                .arity = 1u,       .ufn = expr_sec,              .ops = &ops_sec },
    [ 76] = { .kw = "atanh",              .arity = 1u,       .ufn = expr_atanh,            .ops = &ops_atanh },
    [ 77] = { .kw = "LerchPhi",           .arity = 3u,       .tfn = expr_lerch_phi,        .ops = &ops_lerch_phi },
    [ 78] = { .kw = "arccosec",           .arity = 1u,       .ufn = expr_acosec,           .ops = &ops_acosec },
    [ 79] = { .kw = "tetragamma",         .arity = 1u,       .ufn = expr_tetragamma,       .ops = &ops_tetragamma },
    [ 80] = { .kw = "bit_xor",            .arity = 2u,       .bfn = expr_bit_xor,          .ops = &ops_bit_xor },
    [ 81] = { .kw = "delta",              .arity = 1u,       .ufn = expr_delta,            .ops = &ops_delta },
    [ 82] = { .kw = "normal_pdf",         .arity = 1u,       .ufn = expr_normal_pdf,       .ops = &ops_normal_pdf },
    [ 83] = { .kw = "invsinc",            .arity = 1u,       .ufn = expr_invsinc,          .ops = &ops_invsinc },
    [ 84] = { .kw = "zetainv_n",          .arity = 2u,       .bfn = expr_zetainvn,         .ops = &ops_zetainvn },
    [ 85] = { .kw = "Cl2",                .arity = 1u,       .ufn = expr_clausen2,         .ops = &ops_clausen2 },
    [ 86] = { .kw = "H₀",                 .arity = 1u,       .ufn = parse_struve_H_zero },
    [ 87] = { .kw = "zetapinv",           .arity = 1u,       .ufn = expr_zetapinv,         .ops = &ops_zetapinv },
    [ 88] = { .kw = "ψ⁽¹⁾⁻¹",             .arity = 1u,       .ufn = expr_trigammainv,      .ops = &ops_trigammainv },
    [ 89] = { .kw = "struve_H",           .arity = 2u,       .bfn = expr_struve_H,         .ops = &ops_struve_H },
    [ 90] = { .kw = "sqr",                .arity = 1u,       .ufn = expr_alias_square },
    [ 91] = { .kw = "imag_part",          .arity = 1u,       .ufn = expr_imag_coordinate,  .ops = &ops_imag_coordinate },
    [ 92] = { .kw = "li",                 .arity = 1u,       .ufn = expr_Li,               .ops = &ops_Li },
    [ 93] = { .kw = "digamma",            .arity = 1u,       .ufn = expr_digamma,          .ops = &ops_digamma },
    [ 94] = { .kw = "Cl₂⁻¹",              .arity = 1u,       .ufn = expr_clausen2inv,      .ops = &ops_clausen2inv },
    [ 95] = { .kw = "arcoth",             .arity = 1u,       .ufn = expr_acoth,            .ops = &ops_acoth },
    [ 96] = { .kw = "legendre_chi",       .arity = 2u,       .bfn = expr_legendre_chi_xp,  .ops = &ops_legendre_chi },
    [ 97] = { .kw = "E1",                 .arity = 1u,       .ufn = expr_E1,               .ops = &ops_E1 },
    [ 98] = { .kw = "legendrechi",        .arity = 2u,       .bfn = expr_legendre_chi_xp,  .ops = &ops_legendre_chi },
    [ 99] = { .kw = "pow10",              .arity = 1u,       .ufn = expr_alias_pow10 },
    [100] = { .kw = "XOR",                .arity = 2u,       .bfn = expr_bit_xor,          .ops = &ops_bit_xor },
    [101] = { .kw = "add",                .arity = 2u,       .bfn = expr_add,              .ops = &ops_add },
    [102] = { .kw = "F_1",                .arity = 6u,       .sfn = expr_appell_F1 },
    [103] = { .kw = "SHL",                .arity = 2u,       .bfn = expr_shl,              .ops = &ops_shl },
    [104] = { .kw = "erfinv",             .arity = 1u,       .ufn = expr_erfinv,           .ops = &ops_erfinv },
    [105] = { .kw = "@F",                 .arity = UINT_MAX, .vfn = expr_fourier_from_args },
    [106] = { .kw = "I_0",                .arity = 1u,       .ufn = parse_bessel_I_zero },
    [107] = { .kw = "atan",               .arity = 1u,       .ufn = expr_atan,             .ops = &ops_atan },
    [108] = { .kw = "B",                  .arity = 2u,       .bfn = expr_beta,             .ops = &ops_beta },
    [109] = { .kw = "besselk",            .arity = 2u,       .bfn = expr_bessel_K,         .ops = &ops_bessel_K },
    [110] = { .kw = "diloginv",           .arity = 1u,       .ufn = expr_diloginv,         .ops = &ops_diloginv },
    [111] = { .kw = "acosech",            .arity = 1u,       .ufn = expr_acosech,          .ops = &ops_acosech },
    [112] = { .kw = "invEi",              .arity = 1u,       .ufn = expr_invEi,            .ops = &ops_invEi },
    [113] = { .kw = "lgammainv_m1",       .arity = 1u,       .ufn = expr_lgammainv_m1,     .ops = &ops_lgammainv_m1 },
    [114] = { .kw = "bit_and",            .arity = 2u,       .bfn = expr_bit_and,          .ops = &ops_bit_and },
    [115] = { .kw = "real_part",          .arity = 1u,       .ufn = expr_real_coordinate,  .ops = &ops_real_bound },
    [116] = { .kw = "asin",               .arity = 1u,       .ufn = expr_asin,             .ops = &ops_asin },
    [117] = { .kw = "Li2",                .arity = 1u,       .ufn = expr_dilog,            .ops = &ops_dilog },
    [118] = { .kw = "archacoversin",      .arity = 1u,       .ufn = expr_archacoversin,    .ops = &ops_archacoversin },
    [119] = { .kw = "BesselI",            .arity = 2u,       .bfn = expr_bessel_I,         .ops = &ops_bessel_I },
    [120] = { .kw = "coversin",           .arity = 1u,       .ufn = expr_coversin,         .ops = &ops_coversin },
    [121] = { .kw = "Β",                  .arity = 2u,       .bfn = expr_beta,             .ops = &ops_beta },
    [122] = { .kw = "J0",                 .arity = 1u,       .ufn = parse_bessel_J_zero },
    [123] = { .kw = "Y₀",                 .arity = 1u,       .ufn = parse_bessel_Y_zero },
    [124] = { .kw = "covercos",           .arity = 1u,       .ufn = expr_covercos,         .ops = &ops_covercos },
    [125] = { .kw = "ψ⁽²⁾⁻¹",             .arity = 1u,       .ufn = expr_tetragammainv,    .ops = &ops_tetragammainv },
    [126] = { .kw = "J_0",                .arity = 1u,       .ufn = parse_bessel_J_zero },
    [127] = { .kw = "round",              .arity = 1u,       .ufn = expr_round,            .ops = &ops_round },
    [128] = { .kw = "floor",              .arity = 1u,       .ufn = expr_floor,            .ops = &ops_floor },
    [129] = { .kw = "Γ₋₁⁻¹",              .arity = 1u,       .ufn = expr_gammainv_m1,      .ops = &ops_gammainv_m1 },
    [130] = { .kw = "f4",                 .arity = UINT_MAX, .vfn = expr_appell_F4_args },
    [131] = { .kw = "Wn",                 .arity = 2u,       .bfn = expr_lambert_Wn_xp,    .ops = &ops_lambert_Wn },
    [132] = { .kw = "abs",                .arity = 1u,       .ufn = expr_abs,              .ops = &ops_abs },
    [133] = { .kw = "sinc",               .arity = 1u,       .ufn = expr_sinc,             .ops = &ops_sinc },
    [134] = { .kw = "L₀",                 .arity = 1u,       .ufn = parse_struve_L_zero },
    [135] = { .kw = "Laplace",            .arity = UINT_MAX, .vfn = expr_laplace_from_args },
    [136] = { .kw = "LommelS",            .arity = 3u,       .tfn = expr_lommel_S,         .ops = &ops_lommel_S },
    [137] = { .kw = "isprime",            .arity = 1u,       .ufn = expr_is_prime,         .ops = &ops_is_prime },
    [138] = { .kw = "ψ⁻¹",                .arity = 1u,       .ufn = expr_digammainv,       .ops = &ops_digammainv },
    [139] = { .kw = "clausen2inv",        .arity = 1u,       .ufn = expr_clausen2inv,      .ops = &ops_clausen2inv },
    [140] = { .kw = "lambertS",           .arity = UINT_MAX, .vfn = expr_lambert_args,     .ops = &ops_lambert_S },
    [141] = { .kw = "ChebyshevT",         .arity = 2u,       .bfn = expr_chebyshev_Tn,     .ops = &ops_chebyshev_Tn },
    [142] = { .kw = "lambert_W0",         .arity = 1u,       .ufn = expr_lambert_W0,       .ops = &ops_lambert_W0 },
    [143] = { .kw = "clear_bit",          .arity = 2u,       .bfn = expr_clear_bit,        .ops = &ops_clear_bit },
    [144] = { .kw = "W-1",                .arity = 1u,       .ufn = expr_lambert_Wm1,      .ops = &ops_lambert_Wm1 },
    [145] = { .kw = "fourier",            .arity = UINT_MAX, .vfn = expr_fourier_from_args },
    [146] = { .kw = "HypergeometricpFq",  .arity = UINT_MAX, .vfn = expr_hypergeometric_pFq_from_args },
    [147] = { .kw = "tanh",               .arity = 1u,       .ufn = expr_tanh,             .ops = &ops_tanh },
    [148] = { .kw = "trigamma",           .arity = 1u,       .ufn = expr_trigamma,         .ops = &ops_trigamma },
    [149] = { .kw = "not",                .arity = 1u,       .ufn = expr_bit_not,          .ops = &ops_bit_not },
    [150] = { .kw = "appell_F3",          .arity = UINT_MAX, .vfn = expr_appell_F3_args },
    [151] = { .kw = "lambertw0",          .arity = 1u,       .ufn = expr_lambert_W0,       .ops = &ops_lambert_W0 },
    [152] = { .kw = "F1",                 .arity = 6u,       .sfn = expr_appell_F1 },
    [153] = { .kw = "mul_pow10",          .arity = 2u,       .bfn = expr_alias_mul_pow10 },
    [154] = { .kw = "betapdf",            .arity = 3u,       .tfn = expr_beta_pdf },
    [155] = { .kw = "arcversin",          .arity = 1u,       .ufn = expr_arcversin,        .ops = &ops_arcversin },
    [156] = { .kw = "ψ⁽¹⁾",               .arity = 1u,       .ufn = expr_trigamma,         .ops = &ops_trigamma },
    [157] = { .kw = "normal_pdfinv",      .arity = 1u,       .ufn = expr_normal_pdfinv,    .ops = &ops_normal_pdfinv },
    [158] = { .kw = "H_0",                .arity = 1u,       .ufn = parse_struve_H_zero },
    [159] = { .kw = "gammainclower",      .arity = 2u,       .bfn = expr_gammainc_lower,   .ops = &ops_gammainc_lower },
    [160] = { .kw = "exp",                .arity = 1u,       .ufn = expr_exp,              .ops = &ops_exp },
    [161] = { .kw = "imagpart",           .arity = 1u,       .ufn = expr_imag_coordinate,  .ops = &ops_imag_coordinate },
    [162] = { .kw = "ℑ",                  .arity = 1u,       .ufn = expr_imag_coordinate,  .ops = &ops_imag_coordinate },
    [163] = { .kw = "ζ",                  .arity = UINT_MAX, .ufn = expr_zeta,             .ops = &ops_zeta,  .vfn = expr_zeta_from_args },
    [164] = { .kw = "inversefourier",     .arity = UINT_MAX, .vfn = expr_inverse_fourier_from_args },
    [165] = { .kw = "lauricella_F",       .arity = UINT_MAX, .vfn = expr_lauricella_F_from_args },
    [166] = { .kw = "δ",                  .arity = 1u,       .ufn = expr_delta,            .ops = &ops_delta },
    [167] = { .kw = "F3",                 .arity = UINT_MAX, .vfn = expr_appell_F3_args },
    [168] = { .kw = "StruveL",            .arity = 2u,       .bfn = expr_struve_L,         .ops = &ops_struve_L },
    [169] = { .kw = "sin",                .arity = 1u,       .ufn = expr_sin,              .ops = &ops_sin },
    [170] = { .kw = "ℋ",                  .arity = 2u,       .bfn = expr_hermite_Hn,       .ops = &ops_hermite_Hn },
    [171] = { .kw = "Fourier",            .arity = UINT_MAX, .vfn = expr_fourier_from_args },
    [172] = { .kw = "arcosech",           .arity = 1u,       .ufn = expr_acosech,          .ops = &ops_acosech },
    [173] = { .kw = "add_long",           .arity = 2u,       .bfn = expr_add,              .ops = &ops_add },
    [174] = { .kw = "shr",                .arity = 2u,       .bfn = expr_shr,              .ops = &ops_shr },
    [175] = { .kw = "mod",                .arity = 2u,       .bfn = expr_mod,              .ops = &ops_mod },
    [176] = { .kw = "gammainc_Q",         .arity = 2u,       .bfn = expr_gammainc_Q,       .ops = &ops_gammainc_Q },
    [177] = { .kw = "csc",                .arity = 1u,       .ufn = expr_cosec,            .ops = &ops_cosec },
    [178] = { .kw = "@L",                 .arity = UINT_MAX, .vfn = expr_laplace_from_args },
    [179] = { .kw = "AnalyticDelta",      .arity = 1u,       .ufn = expr_analytic_delta,   .ops = &ops_analytic_delta },
    [180] = { .kw = "Wₙ",                 .arity = 2u,       .bfn = expr_lambert_Wn_xp,    .ops = &ops_lambert_Wn },
    [181] = { .kw = "arcvercos",          .arity = 1u,       .ufn = expr_arcvercos,        .ops = &ops_arcvercos },
    [182] = { .kw = "gcd",                .arity = 2u,       .bfn = expr_gcd,              .ops = &ops_gcd },
    [183] = { .kw = "InverseLaplace",     .arity = UINT_MAX, .vfn = expr_inverse_laplace_from_args },
    [184] = { .kw = "nextprime",          .arity = 1u,       .ufn = expr_next_prime,       .ops = &ops_next_prime },
    [185] = { .kw = "cos",                .arity = 1u,       .ufn = expr_cos,              .ops = &ops_cos },
    [186] = { .kw = "ζ'",                 .arity = UINT_MAX, .ufn = expr_zetap,            .ops = &ops_zetap, .vfn = expr_zetap_from_args },
    [187] = { .kw = "archacovercos",      .arity = 1u,       .ufn = expr_archacovercos,    .ops = &ops_archacovercos },
    [188] = { .kw = "K_0",                .arity = 1u,       .ufn = parse_bessel_K_zero },
    [189] = { .kw = "wm1",                .arity = 1u,       .ufn = expr_lambert_Wm1,      .ops = &ops_lambert_Wm1 },
    [190] = { .kw = "isqrt",              .arity = 1u,       .ufn = expr_isqrt,            .ops = &ops_isqrt },
    [191] = { .kw = "HermiteH",           .arity = 2u,       .bfn = expr_hermite_Hn,       .ops = &ops_hermite_Hn },
    [192] = { .kw = "f2",                 .arity = UINT_MAX, .vfn = expr_appell_F2_args },
    [193] = { .kw = "zetah",              .arity = 2u,       .bfn = expr_zetah,            .ops = &ops_zetah },
    [194] = { .kw = "lambert_Wn",         .arity = 2u,       .bfn = expr_lambert_Wn_xp,    .ops = &ops_lambert_Wn },
    [195] = { .kw = "convolve",           .arity = UINT_MAX, .vfn = expr_convolution_from_args },
    [196] = { .kw = "causal_convolve",    .arity = UINT_MAX, .vfn = expr_causal_convolution_from_args },
    [197] = { .kw = "OR",                 .arity = 2u,       .bfn = expr_bit_or,           .ops = &ops_bit_or },
    [198] = { .kw = "lnΓ",                .arity = 1u,       .ufn = expr_lgamma,           .ops = &ops_lgamma },
    [199] = { .kw = "modinv",             .arity = 2u,       .bfn = expr_modinv,           .ops = &ops_modinv },
    [200] = { .kw = "productlog",         .arity = 1u,       .ufn = expr_lambert_w,        .ops = &ops_lambert_w },
    [201] = { .kw = "principal_value",    .arity = 1u,       .ufn = expr_principal_value,  .ops = &ops_principal_value },
    [202] = { .kw = "struveh",            .arity = 2u,       .bfn = expr_struve_H,         .ops = &ops_struve_H },
    [203] = { .kw = "BesselJ",            .arity = 2u,       .bfn = expr_bessel_J,         .ops = &ops_bessel_J },
    [204] = { .kw = "𝐇",                  .arity = 2u,       .bfn = expr_struve_H,         .ops = &ops_struve_H },
    [205] = { .kw = "Ei",                 .arity = 1u,       .ufn = expr_Ei,               .ops = &ops_Ei },
    [206] = { .kw = "InverseFourier",     .arity = UINT_MAX, .vfn = expr_inverse_fourier_from_args },
    [207] = { .kw = "cot",                .arity = 1u,       .ufn = expr_cot,              .ops = &ops_cot },
    [208] = { .kw = "asec",               .arity = 1u,       .ufn = expr_asec,             .ops = &ops_asec },
    [209] = { .kw = "gammainc_P",         .arity = 2u,       .bfn = expr_gammainc_P,       .ops = &ops_gammainc_P },
    [210] = { .kw = "normalpdf",          .arity = 1u,       .ufn = expr_normal_pdf,       .ops = &ops_normal_pdf },
    [211] = { .kw = "havercos",           .arity = 1u,       .ufn = expr_havercos,         .ops = &ops_havercos },
    [212] = { .kw = "W_0",                .arity = 1u,       .ufn = expr_lambert_W0,       .ops = &ops_lambert_W0 },
    [213] = { .kw = "clausen2",           .arity = 1u,       .ufn = expr_clausen2,         .ops = &ops_clausen2 },
    [214] = { .kw = "Cl₂",                .arity = 1u,       .ufn = expr_clausen2,         .ops = &ops_clausen2 },
    [215] = { .kw = "neg",                .arity = 1u,       .ufn = expr_neg,              .ops = &ops_neg },
    [216] = { .kw = "pfq",                .arity = UINT_MAX, .vfn = expr_hypergeometric_pFq_from_args },
    [217] = { .kw = "K0",                 .arity = 1u,       .ufn = parse_bessel_K_zero },
    [218] = { .kw = "tri",                .arity = 1u,       .ufn = expr_tri,              .ops = &ops_tri },
    [219] = { .kw = "sech",               .arity = 1u,       .ufn = expr_sech,             .ops = &ops_sech },
    [220] = { .kw = "Derivative",         .arity = UINT_MAX, .vfn = parse_derivative_function },
    [221] = { .kw = "cosec",              .arity = 1u,       .ufn = expr_cosec,            .ops = &ops_cosec },
    [222] = { .kw = "sinh",               .arity = 1u,       .ufn = expr_sinh,             .ops = &ops_sinh },
    [223] = { .kw = "partition",          .arity = 1u,       .ufn = expr_partition,        .ops = &ops_partition },
    [224] = { .kw = "@Linv",              .arity = UINT_MAX, .vfn = expr_inverse_laplace_from_args },
    [225] = { .kw = "factors",            .arity = 1u,       .ufn = expr_factors,          .ops = &ops_factors },
    [226] = { .kw = "acsch",              .arity = 1u,       .ufn = expr_acosech,          .ops = &ops_acosech },
    [227] = { .kw = "Im",                 .arity = 1u,       .ufn = expr_imag_coordinate,  .ops = &ops_imag_coordinate },
    [228] = { .kw = "BesselY",            .arity = 2u,       .bfn = expr_bessel_Y,         .ops = &ops_bessel_Y },
    [229] = { .kw = "gammaincq",          .arity = 2u,       .bfn = expr_gammainc_Q,       .ops = &ops_gammainc_Q },
    [230] = { .kw = "Π",                  .arity = 1u,       .ufn = expr_rect,             .ops = &ops_rect },
    [231] = { .kw = "gammainc_lower",     .arity = 2u,       .bfn = expr_gammainc_lower,   .ops = &ops_gammainc_lower },
    [232] = { .kw = "invE1",              .arity = 1u,       .ufn = expr_invE1,            .ops = &ops_invE1 },
    [233] = { .kw = "log10",              .arity = 1u,       .ufn = expr_log10,            .ops = &ops_log10 },
    [234] = { .kw = "Un",                 .arity = 2u,       .bfn = expr_chebyshev_Un,     .ops = &ops_chebyshev_Un },
    [235] = { .kw = "hypot",              .arity = 2u,       .bfn = expr_hypot,            .ops = &ops_hypot },
    [236] = { .kw = "W",                  .arity = 1u,       .ufn = expr_lambert_w,        .ops = &ops_lambert_w },
    [237] = { .kw = "polygamma",          .arity = 2u,       .bfn = expr_polygamma_xp,     .ops = &ops_polygamma },
    [238] = { .kw = "struve_L",           .arity = 2u,       .bfn = expr_struve_L,         .ops = &ops_struve_L },
    [239] = { .kw = "lambertwm1",         .arity = 1u,       .ufn = expr_lambert_Wm1,      .ops = &ops_lambert_Wm1 },
    [240] = { .kw = "conjugate",          .arity = 1u,       .ufn = expr_conj,             .ops = &ops_conj },
    [241] = { .kw = "zeta",               .arity = UINT_MAX, .ufn = expr_zeta,             .ops = &ops_zeta,  .vfn = expr_zeta_from_args },
    [242] = { .kw = "pFq",                .arity = UINT_MAX, .vfn = expr_hypergeometric_pFq_from_args },
    [243] = { .kw = "sign",               .arity = 1u,       .ufn = expr_sgn,              .ops = &ops_sgn },
    [244] = { .kw = "zeta2p",             .arity = 2u,       .bfn = expr_zatahp,           .ops = &ops_zatahp },
    [245] = { .kw = "gammainv_m1",        .arity = 1u,       .ufn = expr_gammainv_m1,      .ops = &ops_gammainv_m1 },
    [246] = { .kw = "normalcdf",          .arity = 1u,       .ufn = expr_normal_cdf,       .ops = &ops_normal_cdf },
    [247] = { .kw = "li1",                .arity = 1u,       .ufn = expr_polylog1,         .ops = &ops_polylog1 },
    [248] = { .kw = "divmod",             .arity = 3u,       .tfn = expr_divmod,           .ops = &ops_divmod },
    [249] = { .kw = "invLi",              .arity = 1u,       .ufn = expr_invLi,            .ops = &ops_invLi },
    [250] = { .kw = "lambert_Wm1",        .arity = 1u,       .ufn = expr_lambert_Wm1,      .ops = &ops_lambert_Wm1 },
    [251] = { .kw = "polylog1",           .arity = 1u,       .ufn = expr_polylog1,         .ops = &ops_polylog1 },
    [252] = { .kw = "𝐋₀",                 .arity = 1u,       .ufn = parse_struve_L_zero },
    [253] = { .kw = "mul_long",           .arity = 2u,       .bfn = expr_mul,              .ops = &ops_mul },
    [254] = { .kw = "mul",                .arity = 2u,       .bfn = expr_mul,              .ops = &ops_mul },
    [255] = { .kw = "asinh",              .arity = 1u,       .ufn = expr_asinh,            .ops = &ops_asinh },
    [256] = { .kw = "ei",                 .arity = 1u,       .ufn = expr_Ei,               .ops = &ops_Ei },
    [257] = { .kw = "Re",                 .arity = 1u,       .ufn = expr_real_coordinate,  .ops = &ops_real_bound },
    [258] = { .kw = "besseli",            .arity = 2u,       .bfn = expr_bessel_I,         .ops = &ops_bessel_I },
    [259] = { .kw = "hypergeometric_pFq", .arity = UINT_MAX, .vfn = expr_hypergeometric_pFq_from_args },
    [260] = { .kw = "factorialinv",       .arity = 1u,       .ufn = expr_factorialinv,     .ops = &ops_factorialinv },
    [261] = { .kw = "sinhcosh",           .arity = 2u,       .bfn = expr_alias_sinhcosh },
    [262] = { .kw = "AND",                .arity = 2u,       .bfn = expr_bit_and,          .ops = &ops_bit_and },
    [263] = { .kw = "L_0",                .arity = 1u,       .ufn = parse_struve_L_zero },
    [264] = { .kw = "sqrt",               .arity = 1u,       .ufn = expr_sqrt,             .ops = &ops_sqrt },
    [265] = { .kw = "erf",                .arity = 1u,       .ufn = expr_erf,              .ops = &ops_erf },
    [266] = { .kw = "step",               .arity = 1u,       .ufn = expr_step,             .ops = &ops_step },
    [267] = { .kw = "xor",                .arity = 2u,       .bfn = expr_bit_xor,          .ops = &ops_bit_xor },
    [268] = { .kw = "factorial",          .arity = 1u,       .ufn = expr_factorial,        .ops = &ops_factorial },
    [269] = { .kw = "clausen",            .arity = UINT_MAX, .vfn = expr_clausen_args },
    [270] = { .kw = "pdf",                .arity = 1u,       .ufn = expr_pdf,              .ops = &ops_pdf },
    [271] = { .kw = "gammaincupper",      .arity = 2u,       .bfn = expr_gammainc_upper,   .ops = &ops_gammainc_upper },
    [272] = { .kw = "sincos",             .arity = 2u,       .bfn = expr_alias_sincos },
    [273] = { .kw = "chebyshev_Tn",       .arity = 2u,       .bfn = expr_chebyshev_Tn,     .ops = &ops_chebyshev_Tn },
    [274] = { .kw = "appell_F1",          .arity = 6u,       .sfn = expr_appell_F1 },
    [275] = { .kw = "cl",                 .arity = 2u,       .bfn = expr_clausen_xp,       .ops = &ops_clausen },
    [276] = { .kw = "Hn",                 .arity = 2u,       .bfn = expr_harmonic_poly,    .ops = &ops_harmonic_poly },
    [277] = { .kw = "bit_not",            .arity = 1u,       .ufn = expr_bit_not,          .ops = &ops_bit_not },
    [278] = { .kw = "or",                 .arity = 2u,       .bfn = expr_bit_or,           .ops = &ops_bit_or },
    [279] = { .kw = "Li₁",                .arity = 1u,       .ufn = expr_polylog1,         .ops = &ops_polylog1 },
    [280] = { .kw = "cosh",               .arity = 1u,       .ufn = expr_cosh,             .ops = &ops_cosh },
    [281] = { .kw = "Cl",                 .arity = 2u,       .bfn = expr_clausen_xp,       .ops = &ops_clausen },
    [282] = { .kw = "Γ⁻¹",                .arity = 1u,       .ufn = expr_gammainv,         .ops = &ops_gammainv },
    [283] = { .kw = "zatahp",             .arity = 2u,       .bfn = expr_zatahp,           .ops = &ops_zatahp },
    [284] = { .kw = "F_2",                .arity = UINT_MAX, .vfn = expr_appell_F2_args },
    [285] = { .kw = "Heaviside",          .arity = 1u,       .ufn = expr_step,             .ops = &ops_step },
    [286] = { .kw = "polylog",            .arity = 2u,       .bfn = expr_polylog_xp,       .ops = &ops_polylog },
    [287] = { .kw = "arg",                .arity = 1u,       .ufn = expr_alias_arg },
    [288] = { .kw = "cosech",             .arity = 1u,       .ufn = expr_cosech,           .ops = &ops_cosech },
    [289] = { .kw = "lcm",                .arity = 2u,       .bfn = expr_lcm,              .ops = &ops_lcm },
    [290] = { .kw = "beta",               .arity = 2u,       .bfn = expr_beta,             .ops = &ops_beta },
    [291] = { .kw = "I0",                 .arity = 1u,       .ufn = parse_bessel_I_zero },
    [292] = { .kw = "hypergeometricpfq",  .arity = UINT_MAX, .vfn = expr_hypergeometric_pFq_from_args },
    [293] = { .kw = "H0",                 .arity = 1u,       .ufn = parse_struve_H_zero },
    [294] = { .kw = "ordered_derivative", .arity = UINT_MAX, .vfn = parse_derivative_function },
    [295] = { .kw = "I₀",                 .arity = 1u,       .ufn = parse_bessel_I_zero },
    [296] = { .kw = "gammaincp",          .arity = 2u,       .bfn = expr_gammainc_P,       .ops = &ops_gammainc_P },
    [297] = { .kw = "hermite_Hn",         .arity = 2u,       .bfn = expr_hermite_Hn,       .ops = &ops_hermite_Hn },
    [298] = { .kw = "random",             .arity = UINT_MAX, .vfn = parse_rand_from_args },
    [299] = { .kw = "BesselK",            .arity = 2u,       .bfn = expr_bessel_K,         .ops = &ops_bessel_K },
    [300] = { .kw = "erfc",               .arity = 1u,       .ufn = expr_erfc,             .ops = &ops_erfc },
    [301] = { .kw = "lnB",                .arity = 2u,       .bfn = expr_logbeta,          .ops = &ops_logbeta },
    [302] = { .kw = "conj",               .arity = 1u,       .ufn = expr_conj,             .ops = &ops_conj },
    [303] = { .kw = "acsc",               .arity = 1u,       .ufn = expr_acosec,           .ops = &ops_acosec },
    [304] = { .kw = "analytic_delta",     .arity = 1u,       .ufn = expr_analytic_delta,   .ops = &ops_analytic_delta },
    [305] = { .kw = "arccovercos",        .arity = 1u,       .ufn = expr_arccovercos,      .ops = &ops_arccovercos },
    [306] = { .kw = "𝐋",                  .arity = 2u,       .bfn = expr_struve_L,         .ops = &ops_struve_L },
    [307] = { .kw = "Λ",                  .arity = UINT_MAX, .vfn = expr_lambda_args },
    [308] = { .kw = "haversin",           .arity = 1u,       .ufn = expr_haversin,         .ops = &ops_haversin },
    [309] = { .kw = "test_bit",           .arity = 2u,       .bfn = expr_test_bit,         .ops = &ops_test_bit },
    [310] = { .kw = "lambert_S",          .arity = UINT_MAX, .vfn = expr_lambert_args,     .ops = &ops_lambert_S },
    [311] = { .kw = "next_prime",         .arity = 1u,       .ufn = expr_next_prime,       .ops = &ops_next_prime },
    [312] = { .kw = "inv",                .arity = 1u,       .ufn = expr_alias_inverse },
    [313] = { .kw = "lauricellaf",        .arity = UINT_MAX, .vfn = expr_lauricella_F_from_args },
    [314] = { .kw = "StruveH",            .arity = 2u,       .bfn = expr_struve_H,         .ops = &ops_struve_H },
    [315] = { .kw = "digammainv",         .arity = 1u,       .ufn = expr_digammainv,       .ops = &ops_digammainv },
    [316] = { .kw = "W₋₁",                .arity = 1u,       .ufn = expr_lambert_Wm1,      .ops = &ops_lambert_Wm1 },
    [317] = { .kw = "bessel_Y",           .arity = 2u,       .bfn = expr_bessel_Y,         .ops = &ops_bessel_Y },
    [318] = { .kw = "logbeta",            .arity = 2u,       .bfn = expr_logbeta,          .ops = &ops_logbeta },
    [319] = { .kw = "arcsch",             .arity = 1u,       .ufn = expr_acosech,          .ops = &ops_acosech },
    [320] = { .kw = "root",               .arity = 2u,       .bfn = expr_root,             .ops = &ops_root },
    [321] = { .kw = "PV",                 .arity = 1u,       .ufn = expr_principal_value,  .ops = &ops_principal_value },
    [322] = { .kw = "bessel_K",           .arity = 2u,       .bfn = expr_bessel_K,         .ops = &ops_bessel_K },
    [323] = { .kw = "Y0",                 .arity = 1u,       .ufn = parse_bessel_Y_zero },
    [324] = { .kw = "F2",                 .arity = UINT_MAX, .vfn = expr_appell_F2_args },
    [325] = { .kw = "li2",                .arity = 1u,       .ufn = expr_dilog,            .ops = &ops_dilog },
    [326] = { .kw = "lnΓ₀⁻¹",             .arity = 1u,       .ufn = expr_lgammainv,        .ops = &ops_lgammainv },
    [327] = { .kw = "arccot",             .arity = 1u,       .ufn = expr_acot,             .ops = &ops_acot },
    [328] = { .kw = "shl",                .arity = 2u,       .bfn = expr_shl,              .ops = &ops_shl },
    [329] = { .kw = "@delta",             .arity = 1u,       .ufn = expr_delta,            .ops = &ops_delta },
    [330] = { .kw = "pow",                .arity = 2u,       .bfn = expr_pow_xp,           .ops = &ops_pow },
    [331] = { .kw = "appell_F4",          .arity = UINT_MAX, .vfn = expr_appell_F4_args },
    [332] = { .kw = "Fp",                 .arity = 1u,       .ufn = expr_finite_part,      .ops = &ops_finite_part },
    [333] = { .kw = "ψ",                  .arity = 2u,       .bfn = expr_polygamma_xp,     .ops = &ops_polygamma },
    [334] = { .kw = "Y_0",                .arity = 1u,       .ufn = parse_bessel_Y_zero },
    [335] = { .kw = "qdigamma",           .arity = 2u,       .bfn = expr_qdigamma,         .ops = &ops_qdigamma },
    [336] = { .kw = "heaviside",          .arity = 1u,       .ufn = expr_step,             .ops = &ops_step },
    [337] = { .kw = "versin",             .arity = 1u,       .ufn = expr_versin,           .ops = &ops_versin },
    [338] = { .kw = "F4",                 .arity = UINT_MAX, .vfn = expr_appell_F4_args },
    [339] = { .kw = "archavercos",        .arity = 1u,       .ufn = expr_archavercos,      .ops = &ops_archavercos },
    [340] = { .kw = "ζₙ⁻¹",               .arity = 2u,       .bfn = expr_zetainvn,         .ops = &ops_zetainvn },
    [341] = { .kw = "arccoversin",        .arity = 1u,       .ufn = expr_arccoversin,      .ops = &ops_arccoversin },
    [342] = { .kw = "sgn",                .arity = 1u,       .ufn = expr_sgn,              .ops = &ops_sgn },
    [343] = { .kw = "zeta2",              .arity = 2u,       .bfn = expr_zetah,            .ops = &ops_zetah },
    [344] = { .kw = "circ",               .arity = 1u,       .ufn = expr_circ,             .ops = &ops_circ },
    [345] = { .kw = "lnΓ₋₁⁻¹",            .arity = 1u,       .ufn = expr_lgammainv_m1,     .ops = &ops_lgammainv_m1 },
    [346] = { .kw = "gammainc_upper",     .arity = 2u,       .bfn = expr_gammainc_upper,   .ops = &ops_gammainc_upper },
    [347] = { .kw = "hacoversin",         .arity = 1u,       .ufn = expr_hacoversin,       .ops = &ops_hacoversin },
    [348] = { .kw = "lerchphi",           .arity = 3u,       .tfn = expr_lerch_phi,        .ops = &ops_lerch_phi },
    [349] = { .kw = "struvel",            .arity = 2u,       .bfn = expr_struve_L,         .ops = &ops_struve_L },
    [350] = { .kw = "NOT",                .arity = 1u,       .ufn = expr_bit_not,          .ops = &ops_bit_not },
    [351] = { .kw = "lambertwn",          .arity = 2u,       .bfn = expr_lambert_Wn_xp,    .ops = &ops_lambert_Wn },
    [352] = { .kw = "𝐇₀",                 .arity = 1u,       .ufn = parse_struve_H_zero },
    [353] = { .kw = "ldexp",              .arity = 2u,       .bfn = expr_alias_ldexp },
    [354] = { .kw = "J₀",                 .arity = 1u,       .ufn = parse_bessel_J_zero },
    [355] = { .kw = "ceil",               .arity = 1u,       .ufn = expr_ceil,             .ops = &ops_ceil },
    [356] = { .kw = "laplace",            .arity = UINT_MAX, .vfn = expr_laplace_from_args },
    [357] = { .kw = "prevprime",          .arity = 1u,       .ufn = expr_prev_prime,       .ops = &ops_prev_prime },
    [358] = { .kw = "div",                .arity = 2u,       .bfn = expr_div,              .ops = &ops_div },
    [359] = { .kw = "zetainv",            .arity = 1u,       .ufn = expr_zetainv,          .ops = &ops_zetainv },
    [360] = { .kw = "f1",                 .arity = 6u,       .sfn = expr_appell_F1 },
    [361] = { .kw = "bessel_I",           .arity = 2u,       .bfn = expr_bessel_I,         .ops = &ops_bessel_I },
    [362] = { .kw = "lgamma",             .arity = 1u,       .ufn = expr_lgamma,           .ops = &ops_lgamma },
    [363] = { .kw = "Li",                 .arity = 1u,       .ufn = expr_Li,               .ops = &ops_Li },
    [364] = { .kw = "powmod",             .arity = 3u,       .tfn = expr_powmod,           .ops = &ops_powmod },
    [365] = { .kw = "is_prime",           .arity = 1u,       .ufn = expr_is_prime,         .ops = &ops_is_prime },
    [366] = { .kw = "F_4",                .arity = UINT_MAX, .vfn = expr_appell_F4_args },
    [367] = { .kw = "tan",                .arity = 1u,       .ufn = expr_tan,              .ops = &ops_tan },
    [368] = { .kw = "Γ₀⁻¹",               .arity = 1u,       .ufn = expr_gammainv,         .ops = &ops_gammainv },
    [369] = { .kw = "lommels",            .arity = 3u,       .tfn = expr_lommel_S,         .ops = &ops_lommel_S },
    [370] = { .kw = "Clausen",            .arity = UINT_MAX, .vfn = expr_clausen_args },
    [371] = { .kw = "ψ⁽²⁾",               .arity = 1u,       .ufn = expr_tetragamma,       .ops = &ops_tetragamma },
    [372] = { .kw = "Φ",                  .arity = 3u,       .tfn = expr_lerch_phi,        .ops = &ops_lerch_phi },
    [373] = { .kw = "Tn",                 .arity = 2u,       .bfn = expr_chebyshev_Tn,     .ops = &ops_chebyshev_Tn },
    [374] = { .kw = "csch",               .arity = 1u,       .ufn = expr_cosech,           .ops = &ops_cosech },
    [375] = { .kw = "ζ⁻¹",                .arity = 1u,       .ufn = expr_zetainv,          .ops = &ops_zetainv },
    [376] = { .kw = "harmonicpoly",       .arity = 2u,       .bfn = expr_harmonic_poly,    .ops = &ops_harmonic_poly },
    [377] = { .kw = "trigammainv",        .arity = 1u,       .ufn = expr_trigammainv,      .ops = &ops_trigammainv },
    [378] = { .kw = "normal_logpdfinv",   .arity = 1u,       .ufn = expr_normal_logpdfinv, .ops = &ops_normal_logpdfinv },
    [379] = { .kw = "zetap",              .arity = UINT_MAX, .ufn = expr_zetap,            .ops = &ops_zetap, .vfn = expr_zetap_from_args },
    [380] = { .kw = "set_bit",            .arity = 2u,       .bfn = expr_set_bit,          .ops = &ops_set_bit },
    [381] = { .kw = "normal_logpdf",      .arity = 1u,       .ufn = expr_normal_logpdf,    .ops = &ops_normal_logpdf },
    [382] = { .kw = "W₀",                 .arity = 1u,       .ufn = expr_lambert_W0,       .ops = &ops_lambert_W0 },
    [383] = { .kw = "realpart",           .arity = 1u,       .ufn = expr_real_coordinate,  .ops = &ops_real_bound },
    [384] = { .kw = "vercos",             .arity = 1u,       .ufn = expr_vercos,           .ops = &ops_vercos },
    [385] = { .kw = "prev_prime",         .arity = 1u,       .ufn = expr_prev_prime,       .ops = &ops_prev_prime },
    [386] = { .kw = "invzetah_a",         .arity = 2u,       .bfn = expr_invzetah_a,       .ops = &ops_invzetah_a },
    [387] = { .kw = "causal_convolution", .arity = UINT_MAX, .vfn = expr_causal_convolution_from_args },
    [388] = { .kw = "convolution",        .arity = UINT_MAX, .vfn = expr_convolution_from_args },
    [389] = { .kw = "hn",                 .arity = 2u,       .bfn = expr_harmonic_poly,    .ops = &ops_harmonic_poly },
    [390] = { .kw = "chi",                .arity = 2u,       .bfn = expr_legendre_chi_xp,  .ops = &ops_legendre_chi },
    [391] = { .kw = "invzetah_s",         .arity = 2u,       .bfn = expr_invzetah_s,       .ops = &ops_invzetah_s },
    [392] = { .kw = "cl2",                .arity = 1u,       .ufn = expr_clausen2,         .ops = &ops_clausen2 },
    [393] = { .kw = "cubrt",              .arity = 1u,       .ufn = expr_cubrt,            .ops = &ops_cubrt },
    [394] = { .kw = "Γ",                  .arity = 1u,       .ufn = expr_gamma,            .ops = &ops_gamma },
    [395] = { .kw = "gcdext",             .arity = 3u,       .tfn = expr_gcdext,           .ops = &ops_gcdext },
    [396] = { .kw = "arccsc",             .arity = 1u,       .ufn = expr_acosec,           .ops = &ops_acosec },
    [397] = { .kw = "gammainv",           .arity = 1u,       .ufn = expr_gammainv,         .ops = &ops_gammainv },
    [398] = { .kw = "inverselaplace",     .arity = UINT_MAX, .vfn = expr_inverse_laplace_from_args },
    [399] = { .kw = "w0",                 .arity = 1u,       .ufn = expr_lambert_W0,       .ops = &ops_lambert_W0 },
    [400] = { .kw = "harmonic_poly",      .arity = 2u,       .bfn = expr_harmonic_poly,    .ops = &ops_harmonic_poly },
    [401] = { .kw = "W_-1",               .arity = 1u,       .ufn = expr_lambert_Wm1,      .ops = &ops_lambert_Wm1 },
    [402] = { .kw = "w",                  .arity = 1u,       .ufn = expr_lambert_w,        .ops = &ops_lambert_w },
    [403] = { .kw = "lerch_phi",          .arity = 3u,       .tfn = expr_lerch_phi,        .ops = &ops_lerch_phi },
    [404] = { .kw = "F₄",                 .arity = UINT_MAX, .vfn = expr_appell_F4_args },
    [405] = { .kw = "chebyshev_Un",       .arity = 2u,       .bfn = expr_chebyshev_Un,     .ops = &ops_chebyshev_Un },
    [406] = { .kw = "ℱ",                  .arity = UINT_MAX, .vfn = expr_fourier_from_args },
    [407] = { .kw = "logbetapdf",         .arity = 3u,       .tfn = expr_logbeta_pdf },
    [408] = { .kw = "erfcinv",            .arity = 1u,       .ufn = expr_erfcinv,          .ops = &ops_erfcinv },
    [409] = { .kw = "fibonacci",          .arity = 1u,       .ufn = expr_fibonacci,        .ops = &ops_fibonacci },
    [410] = { .kw = "acoth",              .arity = 1u,       .ufn = expr_acoth,            .ops = &ops_acoth },
    [411] = { .kw = "appellf4",           .arity = UINT_MAX, .vfn = expr_appell_F4_args },
    [412] = { .kw = "ℜ",                  .arity = 1u,       .ufn = expr_real_coordinate,  .ops = &ops_real_bound },
    [413] = { .kw = "θ",                  .arity = 1u,       .ufn = expr_step,             .ops = &ops_step },
    [414] = { .kw = "sum",                .arity = UINT_MAX, .vfn = expr_finite_sum_from_args },
    [415] = { .kw = "ℒ⁻¹",                .arity = UINT_MAX, .vfn = expr_inverse_laplace_from_args },
    [416] = { .kw = "logpdf",             .arity = 1u,       .ufn = expr_logpdf,           .ops = &ops_logpdf },
};
// clang-format on


/* Sample eight fixed byte positions, decoding at most one rune at each. Continuation
 * bytes contribute zero. No keyword traversal is needed; length is already known. */
static uint32_t func_hash_sample(string_view_t kw, size_t length, size_t position)
{
    uint32_t value = 0u;
    size_t width = 0u;
    if (position >= length || !expr_parse_view_peek_value(kw, position, &value, &width))
        return 0u;
    return width == 1u && value >= 0x80u && value <= 0xBFu ? 0u : value;
}

static void func_hashes(string_view_t kw, unsigned *bucket_out, unsigned *slot_out)
{
    const size_t length = string_view_length(kw);
    const size_t positions[] = {0u, length - 1u, length - 2u, length - 3u, 1u, 3u, 2u, 5u};
    unsigned hash = (4052439858u ^ (unsigned)length) * 16777619u;

    for (size_t i = 0u; i < sizeof(positions) / sizeof(positions[0]); ++i)
        hash = (hash ^ func_hash_sample(kw, length, positions[i])) * 16777619u;
    *bucket_out = (hash >> 16) % FUNC_HASH_BUCKETS;
    *slot_out = hash % FUNC_TABLE_SIZE;
}

static bool func_entry_matches(const func_entry_t *entry, string_view_t kw)
{
    return entry->kw && string_view_equals_literal(kw, entry->kw);
}

static size_t func_entry_kw_len(const func_entry_t *entry)
{
    return strlen(entry->kw);
}

static const func_entry_t *lookup_func(string_view_t kw)
{
    const func_entry_t *entry;
    unsigned bucket;
    unsigned slot;

    if (string_view_is_empty(kw) || string_view_length(kw) > FUNC_KEYWORD_MAX_BYTES)
        return NULL;
    func_hashes(kw, &bucket, &slot);
    slot = (slot + s_func_displacements[bucket]) % FUNC_TABLE_SIZE;
    entry = &s_funcs[slot];

    if (func_entry_matches(entry, kw))
        return entry;

    return NULL;
}

bool expr_stringin_has_function(string_view_t name)
{
    return lookup_func(name) != NULL;
}

/* Apply a registered unary function resolved through the expression parser's perfect hash. */
expr_t *expr_apply_unary_function(const char *name, const expr_t *argument, const char **canonical_name_out)
{
    const func_entry_t *entry;
    string_t *name_string;

    if (canonical_name_out)
        *canonical_name_out = NULL;
    if (!name || !argument)
        return NULL;

    name_string = string_new_with(name);
    if (!name_string)
        return NULL;
    entry = lookup_func(string_view_all(name_string));
    string_free(name_string);
    if (!entry || (entry->arity != 1u && entry->arity != UINT_MAX) || (!entry->ufn && !entry->vfn))
        return NULL;

    if (canonical_name_out)
        *canonical_name_out = entry->ops ? expr_ops_function_name(entry->ops) : entry->kw;
    if (entry->ufn)
        return entry->ufn(argument);
    expr_t *arguments[] = {(expr_t *)argument};
    return entry->vfn(1u, arguments);
}

bool expr_stringin_function_hash_is_valid(void)
{
    bool bucket_used[FUNC_HASH_BUCKETS] = {false};

    for (size_t slot = 0u; slot < FUNC_TABLE_SIZE; ++slot) {
        const func_entry_t *entry = &s_funcs[slot];
        string_t *keyword_string;
        string_view_t keyword;
        unsigned bucket;
        unsigned base_slot;

        if (!entry->kw)
            return false;
        if (strlen(entry->kw) > FUNC_KEYWORD_MAX_BYTES)
            return false;
        keyword_string = string_new_with(entry->kw);
        if (!keyword_string)
            return false;
        keyword = string_view_all(keyword_string);

        func_hashes(keyword, &bucket, &base_slot);
        bucket_used[bucket] = true;
        if (lookup_func(keyword) != entry) {
            string_free(keyword_string);
            return false;
        }
        string_free(keyword_string);
    }

    for (size_t bucket = 0u; bucket < FUNC_HASH_BUCKETS; ++bucket) {
        if (!bucket_used[bucket] && s_func_displacements[bucket] != 0u)
            return false;
    }

    return true;
}

/* ------------------------------------------------------------------ */
/* Binary function argument parser helper                             */
/* ------------------------------------------------------------------ */

static int parse_two_args(expr_parse_state_t *p, expr_t **a_out, expr_t **b_out)
{
    expr_t *a = parse_addexpr(p);
    if (!a)
        return 0;

    if (!expr_parse_consume_char(p, ',')) {
        expr_free(a);
        set_error(p, "expected ',' in binary function");
        return 0;
    }
    expr_parse_skip_spaces(p);

    expr_t *b = parse_addexpr(p);
    if (!b) {
        expr_free(a);
        return 0;
    }

    *a_out = a;
    *b_out = b;
    return 1;
}

static int parse_three_args(expr_parse_state_t *p, expr_t **a_out, expr_t **b_out, expr_t **c_out)
{
    expr_t *a = parse_addexpr(p);
    expr_t *b;
    expr_t *c;

    if (!a)
        return 0;
    if (!expr_parse_consume_char(p, ',')) {
        expr_free(a);
        set_error(p, "expected ',' in ternary function");
        return 0;
    }
    expr_parse_skip_spaces(p);

    b = parse_addexpr(p);
    if (!b) {
        expr_free(a);
        return 0;
    }
    if (!expr_parse_consume_char(p, ',')) {
        expr_free(b);
        expr_free(a);
        set_error(p, "expected ',' in ternary function");
        return 0;
    }
    expr_parse_skip_spaces(p);

    c = parse_addexpr(p);
    if (!c) {
        expr_free(b);
        expr_free(a);
        return 0;
    }

    *a_out = a;
    *b_out = b;
    *c_out = c;
    return 1;
}

static int parse_six_args(expr_parse_state_t *p, expr_t **a_out, expr_t **b_out, expr_t **c_out, expr_t **d_out,
                          expr_t **e_out, expr_t **f_out)
{
    expr_t *args[6] = {NULL, NULL, NULL, NULL, NULL, NULL};

    for (size_t i = 0u; i < 6u; ++i) {
        args[i] = parse_addexpr(p);
        if (!args[i])
            goto fail;
        if (i == 5u)
            break;
        if (!expr_parse_consume_char(p, ',')) {
            set_error(p, "expected ',' in six-argument function");
            goto fail;
        }
        expr_parse_skip_spaces(p);
    }

    *a_out = args[0];
    *b_out = args[1];
    *c_out = args[2];
    *d_out = args[3];
    *e_out = args[4];
    *f_out = args[5];
    return 1;

fail:
    for (size_t i = 0u; i < 6u; ++i)
        expr_free(args[i]);
    return 0;
}

static int parse_variadic_args(expr_parse_state_t *p, expr_t ***arguments_out, size_t *argument_count_out)
{
    expr_t **arguments = NULL;
    size_t count = 0u;
    unsigned char next = 0u;

    if (!arguments_out || !argument_count_out)
        return 0;
    expr_parse_skip_spaces(p);
    if (expr_parse_peek_ascii(p, &next) && next == ')') {
        *arguments_out = NULL;
        *argument_count_out = 0u;
        return 1;
    }

    for (;;) {
        expr_t *argument = parse_addexpr(p);
        expr_t **resized;

        if (!argument)
            goto fail;
        resized = realloc(arguments, (count + 1u) * sizeof(*arguments));
        if (!resized) {
            expr_free(argument);
            set_error(p, "out of memory while parsing function arguments");
            goto fail;
        }
        arguments = resized;
        arguments[count++] = argument;
        expr_parse_skip_spaces(p);
        if (!expr_parse_consume_char(p, ',') && !expr_parse_consume_char(p, ';'))
            break;
        expr_parse_skip_spaces(p);
    }

    *arguments_out = arguments;
    *argument_count_out = count;
    return 1;

fail:
    for (size_t i = 0u; i < count; ++i)
        expr_free(arguments[i]);
    free(arguments);
    return 0;
}

static int parse_integral_call_args(expr_parse_state_t *p, expr_t **lower_out, expr_t **upper_out,
                                    expr_t **integrand_out, expr_t **dummy_out, bool *indefinite_out)
{
    expr_t *a = parse_addexpr(p);
    expr_t *b = NULL;
    expr_t *c = NULL;
    expr_t *d = NULL;
    unsigned char next = 0u;

    *indefinite_out = false;
    if (!a)
        return 0;
    if (!expr_parse_consume_char(p, ',')) {
        expr_free(a);
        set_error(p, "expected ',' in integral(...)");
        return 0;
    }
    expr_parse_skip_spaces(p);

    b = parse_addexpr(p);
    if (!b) {
        expr_free(a);
        return 0;
    }
    if (!expr_is_var(b)) {
        expr_free(b);
        expr_free(a);
        set_error(p, "integral second argument must be an integration variable");
        return 0;
    }
    if (expr_parse_peek_ascii(p, &next) && next == ')') {
        *indefinite_out = true;
        *lower_out = NULL;
        *upper_out = b;
        *integrand_out = a;
        *dummy_out = b;
        expr_retain(b);
        return 1;
    }
    if (!expr_parse_consume_char(p, ',')) {
        expr_free(b);
        expr_free(a);
        set_error(p, "expected ',' in integral(...)");
        return 0;
    }
    expr_parse_skip_spaces(p);

    c = parse_addexpr(p);
    if (!c) {
        expr_free(b);
        expr_free(a);
        return 0;
    }

    if (!expr_parse_peek_ascii(p, &next) || next == ')') {
        /* An explicit endpoint remains distinct from the local integration coordinate, even
         * when both are written with the same name. Preserve the three-argument rendering. */
        if (expr_struct_eq(b, c)) {
            expr_t *dummy = expr_new_named_var(NUM_NAN, expr_symbol_name(b));
            expr_t *integrand = dummy ? expr_substitute(a, b, dummy) : NULL;

            if (!integrand) {
                expr_free(dummy);
                expr_free(c);
                expr_free(b);
                expr_free(a);
                return 0;
            }
            expr_free(a);
            expr_free(b);
            a = integrand;
            b = dummy;
        }
        *lower_out = NULL;
        *upper_out = c;
        *integrand_out = a;
        *dummy_out = b;
        return 1;
    }

    if (!expr_parse_consume_char(p, ',')) {
        expr_free(c);
        expr_free(b);
        expr_free(a);
        set_error(p, "expected ',' in integral(...)");
        return 0;
    }
    expr_parse_skip_spaces(p);

    d = parse_addexpr(p);
    if (!d) {
        expr_free(c);
        expr_free(b);
        expr_free(a);
        return 0;
    }

    *lower_out = c;
    *upper_out = d;
    *integrand_out = a;
    *dummy_out = b;
    return 1;
}

static size_t scan_unicode_fraction_len_view(string_view_t view, size_t pos)
{
    return expr_parse_scan_unicode_fraction_len(view, pos);
}

static size_t scan_special_number_literal_len_view(string_view_t view, size_t pos)
{
    return expr_parse_scan_special_number_len(view, pos, true, true);
}

static size_t scan_number_atom_len_view(string_view_t view, size_t pos)
{
    return expr_parse_scan_number_atom_len(view, pos, false);
}

static int parse_number_view(string_view_t text, number_t *out)
{
    size_t len;
    size_t atom_len;
    string_t *roundtrip;
    string_t *literal;

    text = string_view_trim(text);

    if (string_view_is_empty(text))
        return 0;

    len = string_view_length(text);
    atom_len = scan_number_atom_len_view(text, 0u);
    if (atom_len == 0u)
        atom_len = scan_special_number_literal_len_view(text, 0u);
    if (atom_len != len)
        return 0;

    if (expr_parse_view_starts_with_text(text, "@inf", true)) {
        *out = num_clone(NUM_INF);
        return 1;
    }

    literal = string_from_view(&text);
    if (!literal)
        return 0;

    *out = expr_number_from_literal_text(literal);
    string_free(literal);

    roundtrip = num_to_string(*out);
    if (!roundtrip) {
        num_destroy(out);
        return 0;
    }

    string_free(roundtrip);
    return 1;
}

static string_t *read_any_name_cursor(string_cursor_t *cursor)
{
    return expr_parse_read_name(cursor, false);
}

static string_t *read_name_for_syntax_cursor(string_cursor_t *cursor, expr_parse_syntax_t syntax)
{
    if (preserve_notation_operations) {
        string_t *function = expr_notation_read_quantum_function(cursor);
        if (function)
            return function;
    }
    string_t *name = expr_parse_read_name(cursor, syntax == EXPR_PARSE_FUNCTION_SYNTAX);
    string_pos_t position = string_cursor_position(cursor);
    if (name && preserve_notation_operations && string_cursor_match_at(cursor, position, "_op") &&
        expr_parse_cursor_at_identifier_boundary(cursor, position + 3u)) {
        if (string_append_cstr(name, "_op")) {
            string_free(name);
            return NULL;
        }
        string_cursor_skip(cursor, 3u);
    }
    return name;
}

static expr_t *parse_unregistered_function_call(expr_parse_state_t *p)
{
    string_cursor_t *scan;
    string_t *name;
    expr_t **arguments = NULL;
    size_t argument_count = 0u;
    expr_t *result = NULL;

    if (!p)
        return NULL;
    bool ordinary_calls = p->transform_depth || p->syntax == EXPR_PARSE_FUNCTION_SYNTAX ||
                          p->syntax == EXPR_PARSE_DIFFERENTIAL_SYNTAX;
    size_t original_position = string_cursor_position(p->cursor);

    scan = string_cursor_clone(p->cursor);
    if (!scan)
        return NULL;
    name = read_name_for_syntax_cursor(scan, p->syntax);
    if (!name) {
        string_cursor_free(scan);
        return NULL;
    }
    ordinary_calls = ordinary_calls || symtab_has_text(&p->symbolic_functions, name);
    ordinary_calls = ordinary_calls || (preserve_notation_operations &&
        expr_notation_quantum_function(string_c_str(name), NULL) != TeX_NODE_COUNT);
    /* A declared scalar remains a multiplier; only otherwise undeclared calls denote symbolic functions. */
    if (p->syntax == EXPR_PARSE_DIFFERENTIAL_SYNTAX && symtab_has_text(p->syms, name)) {
        string_free(name);
        string_cursor_free(scan);
        return NULL;
    }
    string_cursor_skip_spaces(scan);
    size_t primes = 0u;
    while (expr_parse_cursor_consume_char(scan, '\''))
        ++primes;
    bool ordered = !primes && expr_parse_cursor_consume_char(scan, '^');
    expr_t *order = NULL;
    if (!ordinary_calls && !primes && !ordered) {
        string_free(name);
        string_cursor_free(scan);
        return NULL;
    }
    if (ordered) {
        if (!expr_parse_cursor_consume_char(scan, '(')) {
            string_free(name);
            string_cursor_free(scan);
            return NULL;
        }
        string_cursor_seek(p->cursor, string_cursor_position(scan));
        order = parse_enclosed_addexpr(p, ')', "expected ')' after derivative order");
        string_cursor_seek(scan, string_cursor_position(p->cursor));
        string_cursor_skip_spaces(scan);
        if (!order) {
            string_free(name);
            string_cursor_free(scan);
            return NULL;
        }
    } else if (primes) {
        order = expr_const_long((long)primes);
        string_cursor_skip_spaces(scan);
    }
    if (!expr_parse_cursor_consume_char(scan, '(')) {
        if (primes && p->prime_shorthand) {
            /* The transform resolves this private argument after reading its optional source variable. */
            expr_t *function = symtab_lookup_text(&p->prime_shorthand->functions, name);

            if (!function) {
                function = expr_new_arbitrary_function(string_c_str(name), p->prime_shorthand->argument);
                if (function)
                    symtab_add_text(&p->prime_shorthand->functions, name, function);
            }
            if (function && !symtab_has_text(&p->symbolic_functions, name))
                symtab_add_text(&p->symbolic_functions, name, expr_clone(function));
            result = function ? expr_new_ordered_derivative(function, order) : NULL;
            string_cursor_seek(p->cursor, string_cursor_position(scan));
            expr_free(order);
            string_free(name);
            string_cursor_free(scan);
            if (!result)
                set_error(p, "could not construct shorthand derivative");
            return result;
        }
        string_cursor_seek(p->cursor, original_position);
        expr_free(order);
        string_free(name);
        string_cursor_free(scan);
        return NULL;
    }

    string_cursor_seek(p->cursor, string_cursor_position(scan));
    string_cursor_free(scan);
    if (!parse_variadic_args(p, &arguments, &argument_count))
        goto done;
    if (!parse_required_char(p, ')', "expected ')' after function arguments"))
        goto done;
    if (argument_count == 0u) {
        set_error(p, "a function call requires at least one argument");
        goto done;
    }

    result = expr_new_arbitrary_function_n(string_c_str(name), argument_count, arguments);
    if (result && order && argument_count == 1u && expr_is_var(arguments[0]) && p->prime_shorthand &&
        !symtab_has_text(&p->prime_shorthand->functions, name))
        symtab_add_text(&p->prime_shorthand->functions, name, expr_clone(result));
    if (result && !symtab_has_text(&p->symbolic_functions, name))
        symtab_add_text(&p->symbolic_functions, name, expr_clone(result));
    if (result && order) {
        expr_t *derivative = expr_new_ordered_derivative(result, order);
        expr_free(result);
        result = derivative;
    }
    if (!result)
        set_error(p, "could not construct function call");

done:
    expr_free(order);
    for (size_t index = 0u; index < argument_count; ++index)
        expr_free(arguments[index]);
    free(arguments);
    string_free(name);
    return result;
}

/* Resolve all bare occurrences, including terms preceding the prime, within this transform operand only. */
static bool resolve_transform_prime_shorthand(expr_parse_state_t *p, const expr_prime_shorthand_t *shorthand,
                                              expr_t **arguments, size_t argument_count)
{
    if (shorthand->functions.count == 0 || argument_count == 0u)
        return true;

    string_t *time_name = string_new_with("t");
    expr_t *time = time_name ? symtab_lookup_text(p->syms, time_name) : NULL;
    expr_t *source = argument_count > 1u ? expr_clone(arguments[1])
                                       : time ? expr_clone(time) : expr_new_named_var(NUM_NAN, "t");
    expr_t *body = expr_clone(arguments[0]);

    string_free(time_name);

    /* Each entry is a distinct function established by a prime in this operand, not a global scalar binding. */
    for (int i = 0; body && i < shorthand->functions.count; ++i) {
        const string_t *name = shorthand->functions.entries[i].name;
        expr_t *scalar = symtab_lookup_text(p->syms, name);

        if (scalar) {
            expr_t *updated = expr_substitute(body, scalar, shorthand->functions.entries[i].node);

            expr_free(body);
            body = updated;
        }
    }
    expr_t *resolved = body && source ? expr_substitute(body, shorthand->argument, source) : NULL;

    expr_free(body);
    expr_free(source);
    if (!resolved) {
        set_error(p, "could not resolve shorthand derivatives in transform");
        return false;
    }
    expr_free(arguments[0]);
    arguments[0] = resolved;
    return true;
}

/* A fresh name survives cloning; distinct depth prefixes keep nested transform arguments separate. */
static expr_t *new_transform_prime_argument(const expr_parse_state_t *p)
{
    for (size_t suffix = 0u;; ++suffix) {
        string_t *name = string_sprintf("_laplace_prime_%u_%zu", p->transform_depth, suffix);

        if (!name)
            return NULL;
        if (!symtab_has_text(p->syms, name)) {
            expr_t *argument = expr_new_named_var_text(NUM_NAN, name);

            string_free(name);
            return argument;
        }
        string_free(name);
    }
}

static expr_t *lookup_symbol_text_normalised(const symtab_t *syms, const string_t *name)
{
    expr_t *sym;

    if (!syms || !name)
        return NULL;

    sym = symtab_lookup_text(syms, name);
    if (!sym) {
        string_t *canonical = expr_default_constant_canonical_name_text(name);
        string_t *normalised = expr_normalise_name_text(canonical);

        if (normalised)
            sym = symtab_lookup_text(syms, normalised);
        string_free(normalised);
        string_free(canonical);
    }

    return sym;
}

static int symtab_clone_borrowed_except_text(symtab_t *dst, const symtab_t *src, const string_t *except_name)
{
    if (!dst)
        return -1;

    symtab_init(dst);
    if (!src)
        return 0;

    for (int i = 0; i < src->count; ++i) {
        if (except_name && string_compare(src->entries[i].name, except_name) == 0)
            continue;
        if (symtab_add_borrowed_text(dst, src->entries[i].name, src->entries[i].node) != 0) {
            symtab_free(dst);
            return -1;
        }
    }

    return 0;
}

static string_view_t scan_binding_value(string_cursor_t *cursor)
{
    size_t start_pos = string_cursor_position(cursor);
    int depth = 0;
    unsigned char c;

    while (!string_cursor_done(cursor)) {
        if (string_cursor_peek_ascii(cursor, &c)) {
            if (c == '(' || c == '[') {
                depth++;
                string_cursor_skip(cursor, 1u);
                continue;
            }
            if ((c == ')' || c == ']') && depth > 0) {
                depth--;
                string_cursor_skip(cursor, 1u);
                continue;
            }
            if (depth == 0 && (c == ',' || c == ';'))
                break;
            string_cursor_skip(cursor, 1u);
            continue;
        }

        if (string_cursor_next(cursor) != 0)
            break;
    }

    return string_cursor_view_extract(start_pos, cursor);
}

static int read_superscript_cursor(string_cursor_t *cursor)
{
    return expr_parse_read_superscript_int(cursor);
}

static int read_optional_display_exponent(expr_parse_state_t *p)
{
    string_cursor_t *scan = string_cursor_clone(p->cursor);
    int exponent;
    unsigned char c;

    if (!scan)
        return -1;

    exponent = read_superscript_cursor(scan);
    if (exponent >= 0) {
        string_cursor_seek(p->cursor, string_cursor_position(scan));
        string_cursor_free(scan);
        return exponent;
    }

    if (expr_parse_cursor_consume_char(scan, '^') && string_cursor_peek_ascii(scan, &c) && isdigit(c)) {
        exponent = 0;
        while (string_cursor_peek_ascii(scan, &c) && isdigit(c)) {
            exponent = exponent * 10 + (int)(c - '0');
            string_cursor_skip(scan, 1u);
        }
        string_cursor_seek(p->cursor, string_cursor_position(scan));
    }

    string_cursor_free(scan);
    return exponent;
}

static size_t scan_function_power_marker_pos_view(string_view_t text, size_t pos)
{
    size_t after = pos;
    uint32_t c = 0;
    size_t len = 0u;
    unsigned char b0;
    unsigned char b1;
    unsigned char b2;

    while (expr_parse_view_peek_value(text, after, &c, &len) && expr_parse_is_superscript_digit(c))
        after += len;

    if (expr_parse_view_peek_value(text, after, &c, &len) && c == 0x207B) {
        uint32_t next = 0;
        size_t next_len = 0u;

        if (expr_parse_view_peek_value(text, after + len, &next, &next_len) && next == 0x00B9)
            return after + len + next_len;
    }

    if (expr_parse_view_peek_ascii(text, after, &b0) && expr_parse_view_peek_ascii(text, after + 1u, &b1) &&
        b0 == '^' && isdigit(b1)) {
        after++;
        while (expr_parse_view_peek_ascii(text, after, &b0) && isdigit(b0))
            after++;
        return after;
    }

    if (expr_parse_view_peek_ascii(text, after, &b0) && expr_parse_view_peek_ascii(text, after + 1u, &b1) &&
        expr_parse_view_peek_ascii(text, after + 2u, &b2) && b0 == '^' && b1 == '-' && b2 == '1')
        return after + 3u;

    if (expr_parse_view_peek_ascii(text, after, &b0) && b0 == '^') {
        string_cursor_t *cursor = string_cursor_new_view(text);
        string_t *name;
        size_t end_pos;

        if (!cursor)
            return SIZE_MAX;
        if (string_cursor_seek(cursor, after + 1u) != 0) {
            string_cursor_free(cursor);
            return SIZE_MAX;
        }
        name = read_any_name_cursor(cursor);
        if (!name) {
            string_cursor_free(cursor);
            return SIZE_MAX;
        }
        string_free(name);
        end_pos = string_cursor_position(cursor);
        string_cursor_free(cursor);
        return end_pos;
    }

    return after;
}

static size_t skip_function_call_space_view(string_view_t text, size_t pos)
{
    string_cursor_t *cursor = string_cursor_new_view(text);
    size_t after = pos;

    if (!cursor)
        return pos;
    if (string_cursor_seek(cursor, pos) == 0) {
        string_cursor_skip_spaces(cursor);
        after = string_cursor_position(cursor);
    }
    string_cursor_free(cursor);
    return after;
}

static int func_call_start_view(string_view_t text, size_t pos, const func_entry_t *entry,
                                expr_parse_syntax_t syntax, size_t *paren_pos_out)
{
    size_t klen;
    size_t after;
    unsigned char c;

    if (!entry || !entry->kw)
        return 0;

    klen = func_entry_kw_len(entry);

    after = scan_function_power_marker_pos_view(text, pos + klen);
    if (after == SIZE_MAX)
        return 0;
    if (syntax == EXPR_PARSE_FUNCTION_SYNTAX)
        after = skip_function_call_space_view(text, after);
    const bool transform = entry->vfn == expr_laplace_from_args || entry->vfn == expr_inverse_laplace_from_args ||
                           entry->vfn == expr_fourier_from_args || entry->vfn == expr_inverse_fourier_from_args;
    const bool absolute_argument = entry->arity == 1u && syntax == EXPR_PARSE_EXPRESSION_SYNTAX;
    if (!expr_parse_view_peek_ascii(text, after, &c) ||
        (c != '(' && !(transform && c == '{') && !(absolute_argument && c == '|')))
        return 0;

    if (paren_pos_out)
        *paren_pos_out = after;
    return 1;
}

static size_t scan_ascii_identifier_len_view(string_view_t text, size_t pos)
{
    size_t end = pos;
    unsigned char c;

    while (expr_parse_view_peek_ascii(text, end, &c) && (isalpha(c) || isdigit(c) || c == '_'))
        end++;

    return end - pos;
}

static bool integral_ascii_standin_starts_view(string_view_t text, size_t pos)
{
    unsigned char first = 0u;
    unsigned char second = 0u;
    unsigned char next = 0u;

    if (!expr_parse_view_peek_ascii(text, pos, &first) || first != '@' ||
        !expr_parse_view_peek_ascii(text, pos + 1u, &second) || (second != 'S' && second != 's') ||
        !expr_parse_view_peek_ascii(text, pos + 2u, &next))
        return false;

    return next == '^' || next == '_' || next == '(' || isspace(next);
}

static bool finite_operator_ascii_standin_starts_view(string_view_t text, size_t pos, unsigned char *operator_out)
{
    unsigned char at = 0u;
    unsigned char operator_name = 0u;
    unsigned char marker = 0u;

    if (!expr_parse_view_peek_ascii(text, pos, &at) || at != '@' ||
        !expr_parse_view_peek_ascii(text, pos + 1u, &operator_name) ||
        (operator_name != 'Z' && operator_name != 'z' && operator_name != 'P' && operator_name != 'p') ||
        !expr_parse_view_peek_ascii(text, pos + 2u, &marker) || marker != '_')
        return false;
    if (operator_out)
        *operator_out = operator_name;
    return true;
}

static const func_entry_t *lookup_special_func_call_view(string_view_t text, size_t pos, size_t id_len,
                                                         expr_parse_syntax_t syntax, size_t *paren_pos_out)
{
    static const func_entry_t s_integral_entry = {.kw = "integral", .arity = 3u, .tfn = build_ascii_integral_expr};
    static const func_entry_t s_product_entry = {
        .kw = "product", .arity = UINT_MAX, .vfn = expr_finite_product_from_args};
    static const func_entry_t s_sine_integral_entry = {
        .kw = "Si", .arity = 1u, .ops = &ops_arbitrary_function, .ufn = build_sine_integral_expr};
    static const func_entry_t s_cosine_integral_entry = {
        .kw = "Ci", .arity = 1u, .ops = &ops_arbitrary_function, .ufn = build_cosine_integral_expr};
    /* The four call-only initials have distinct slots; unknown initials still require equality. */
    static const func_entry_t *const entries[8] = {
        [0] = &s_integral_entry,
        [1] = &s_cosine_integral_entry,
        [3] = &s_sine_integral_entry,
        [6] = &s_product_entry,
    };
    unsigned char first;
    if (paren_pos_out)
        *paren_pos_out = SIZE_MAX;
    if (id_len == 0u || !expr_parse_view_peek_ascii(text, pos, &first))
        return NULL;
    const func_entry_t *entry = entries[(3u * first + (first >> 3)) & 7u];
    if (!entry || !string_view_equals_literal(string_view_slice(text, pos, id_len), entry->kw))
        return NULL;
    return func_call_start_view(text, pos, entry, syntax, paren_pos_out) ? entry : NULL;
}

static const func_entry_t *lookup_fixed_func_call_view(string_view_t text, size_t pos, expr_parse_syntax_t syntax,
                                                       size_t *paren_pos_out)
{
    size_t id_len = scan_ascii_identifier_len_view(text, pos);

    {
        const func_entry_t *special = lookup_special_func_call_view(text, pos, id_len, syntax, paren_pos_out);

        if (special)
            return special;
    }

    if (paren_pos_out)
        *paren_pos_out = SIZE_MAX;

    if (id_len > 0u) {
        const func_entry_t *entry = lookup_func(string_view_slice(text, pos, id_len));

        if (entry) {
            size_t paren_pos = SIZE_MAX;

            /* A perfect-hash hit is not enough: short aliases such as w, w0, wm1 and wn remain ordinary symbols
             * unless call parentheses follow the registered spelling under the active grammar. */
            if (func_call_start_view(text, pos, entry, syntax, &paren_pos)) {
                if (paren_pos_out)
                    *paren_pos_out = paren_pos;
                return entry;
            }
        }
    }

    /* Prefer the longest registered Unicode or punctuation alias over a shorter alias with a power marker.
     * Use bounded token prefixes, never a scan of the registry. */
    const func_entry_t *matched_entry = NULL;
    for (size_t length = 0u; length < FUNC_KEYWORD_MAX_BYTES;) {
        const func_entry_t *entry;
        uint32_t codepoint;
        size_t width;
        size_t paren_pos = SIZE_MAX;

        if (!expr_parse_view_peek_value(text, pos + length, &codepoint, &width) || width == 0u ||
            length + width > FUNC_KEYWORD_MAX_BYTES)
            break;
        length += width;
        /* Only a call delimiter or power marker can end a keyword. Ordinary name
         * characters require no lookup, and the complete ASCII identifier was checked above. */
        uint32_t following = 0u;
        size_t following_width = 0u;
        if (!expr_parse_view_peek_value(text, pos + length, &following, &following_width))
            break;
        bool delimiter = following == '(' || following == '{' || following == '|';
        bool power = following == '^' || following == 0x207Bu || expr_parse_is_superscript_digit(following);
        bool space = syntax == EXPR_PARSE_FUNCTION_SYNTAX &&
                     (following == 0x20u || (following >= 0x09u && following <= 0x0Du) ||
                      following == 0x85u || following == 0xA0u || following == 0x1680u ||
                      (following >= 0x2000u && following <= 0x200Au) || following == 0x2028u ||
                      following == 0x2029u || following == 0x202Fu || following == 0x205Fu || following == 0x3000u);
        if (length == id_len || (!delimiter && !power && !space)) {
            if (delimiter || space || following == '^')
                break;
            continue;
        }
        entry = lookup_func(string_view_slice(text, pos, length));
        if (!entry) {
            if (delimiter || space || following == '^')
                break;
            continue;
        }
        if (!func_call_start_view(text, pos, entry, syntax, &paren_pos))
            continue;

        if (paren_pos_out)
            *paren_pos_out = paren_pos;
        matched_entry = entry;
        if (delimiter || space || following == '^')
            break;
    }

    return matched_entry;
}

static int scan_derivative_call_view(string_view_t text, size_t pos, size_t *suffix_start_out, size_t *suffix_end_out,
                                     size_t *paren_pos_out)
{
    size_t p = pos;
    int bracketed = 0;
    int have_variable = 0;
    bool leibniz = false;
    unsigned long requested_order = 1ul, actual_order = 0ul;
    uint32_t cp = 0u;
    size_t len = 0u;
    unsigned char c = 0u;

    if (suffix_start_out)
        *suffix_start_out = SIZE_MAX;
    if (suffix_end_out)
        *suffix_end_out = SIZE_MAX;
    if (paren_pos_out)
        *paren_pos_out = SIZE_MAX;

    if (!expr_parse_view_peek_ascii(text, p, &c) || (c != 'D' && c != 'd'))
        return 0;
    leibniz = c == 'd';
    p++;

    if (leibniz) {
        if (expr_parse_view_peek_ascii(text, p, &c) && c == '^') {
            requested_order = 0ul;
            p++;
            while (expr_parse_view_peek_ascii(text, p, &c) && isdigit(c)) {
                unsigned digit = (unsigned)(c - '0');
                if (requested_order > (ULONG_MAX - digit) / 10ul)
                    return -1;
                requested_order = requested_order * 10ul + digit;
                p++;
            }
        }
        if (!expr_parse_view_peek_ascii(text, p, &c) || c != '/' ||
            !expr_parse_view_peek_ascii(text, p + 1u, &c) || c != 'd')
            return 0;
        if (!requested_order)
            return -1;
        p += 2u;
    }

    if (expr_parse_view_peek_ascii(text, p, &c) && c == '[') {
        bracketed = 1;
        p++;
    }

    if (suffix_start_out)
        *suffix_start_out = p;

    while (expr_parse_view_peek_value(text, p, &cp, &len) && len > 0u && fs_is_letter(cp)) {
        unsigned long repeat = 0ul;
        int repeat_digits = 0;

        have_variable = 1;
        p += len;

        if ((bracketed || leibniz) && expr_parse_view_peek_ascii(text, p, &c) && c == '^') {
            p++;
            while (expr_parse_view_peek_ascii(text, p, &c) && isdigit(c)) {
                unsigned int digit = (unsigned int)(c - '0');

                if (repeat > (ULONG_MAX - digit) / 10ul)
                    return leibniz ? -1 : 0;
                repeat = repeat * 10ul + digit;
                repeat_digits = 1;
                p++;
            }
            if (!repeat_digits || repeat == 0ul)
                return leibniz ? -1 : 0;
        } else {
            while (expr_parse_view_peek_value(text, p, &cp, &len) && expr_parse_is_superscript_digit(cp)) {
                int digit = expr_parse_superscript_digit_value(cp);

                if (digit < 0 || repeat > (ULONG_MAX - (unsigned long)digit) / 10ul)
                    return 0;
                repeat = repeat * 10ul + (unsigned long)digit;
                repeat_digits = 1;
                p += len;
            }
            if (repeat_digits && repeat == 0ul)
                return 0;
        }
        unsigned long contribution = repeat_digits ? repeat : 1ul;
        if (actual_order > ULONG_MAX - contribution)
            return leibniz ? -1 : 0;
        actual_order += contribution;
    }

    if (!have_variable)
        return 0;

    if (bracketed) {
        if (!expr_parse_view_peek_ascii(text, p, &c) || c != ']')
            return 0;
        if (suffix_end_out)
            *suffix_end_out = p;
        p++;
    } else if (suffix_end_out) {
        *suffix_end_out = p;
    }

    while (expr_parse_view_peek_ascii(text, p, &c) && isspace(c))
        p++;
    if (!expr_parse_view_peek_ascii(text, p, &c) || c != '(')
        return 0;
    if (leibniz && actual_order != requested_order)
        return -1;

    if (paren_pos_out)
        *paren_pos_out = p;
    return 1;
}

static expr_t *lookup_or_create_derivative_wrt(expr_parse_state_t *p, string_view_t name_view)
{
    string_t *name = string_from_view(&name_view);
    expr_t *sym;
    expr_t *var;
    string_t *key;

    if (!name)
        return NULL;

    sym = lookup_symbol_text_normalised(p->syms, name);
    if (sym) {
        expr_retain(sym);
        string_free(name);
        return sym;
    }

    var = expr_new_named_var_text(NUM_NAN, name);
    if (!var) {
        string_free(name);
        return NULL;
    }

    if (p->syms) {
        key = expr_node_name_as_text(var, name);
        if (!key || symtab_add_borrowed_text(p->syms, key, var) != 0) {
            string_free(key);
            expr_free(var);
            string_free(name);
            return NULL;
        }
        string_free(key);
    }

    string_free(name);
    return var;
}

static expr_t *parse_derivative_atom(expr_parse_state_t *p, size_t suffix_start, size_t suffix_end, size_t paren_pos)
{
    string_view_t text = expr_parse_text(p);
    expr_t **wrts = NULL;
    size_t wrt_count = 0u;
    size_t wrt_cap = 0u;
    size_t pos = suffix_start;
    expr_t *arg = NULL;
    expr_t *cur = NULL;

    while (pos < suffix_end) {
        uint32_t cp = 0u;
        size_t len = 0u;
        unsigned long repeat = 1ul;
        expr_t *wrt;

        if (!expr_parse_view_peek_value(text, pos, &cp, &len) || len == 0u || !fs_is_letter(cp)) {
            set_error(p, "invalid derivative variable");
            goto fail;
        }

        wrt = lookup_or_create_derivative_wrt(p, string_view_slice(text, pos, len));
        if (!wrt) {
            set_error(p, "could not construct derivative variable");
            goto fail;
        }
        pos += len;

        {
            unsigned long parsed_repeat = 0ul;
            int repeat_digits = 0;
            unsigned char c = 0u;

            if (expr_parse_view_peek_ascii(text, pos, &c) && c == '^') {
                pos++;
                while (pos < suffix_end && expr_parse_view_peek_ascii(text, pos, &c) && isdigit(c)) {
                    unsigned int digit = (unsigned int)(c - '0');

                    if (parsed_repeat > (ULONG_MAX - digit) / 10ul) {
                        expr_free(wrt);
                        set_error(p, "derivative order is too large");
                        goto fail;
                    }
                    parsed_repeat = parsed_repeat * 10ul + digit;
                    repeat_digits = 1;
                    pos++;
                }
                if (!repeat_digits || parsed_repeat == 0ul) {
                    expr_free(wrt);
                    set_error(p, "derivative order must be positive");
                    goto fail;
                }
            } else {
                while (pos < suffix_end && expr_parse_view_peek_value(text, pos, &cp, &len) &&
                       expr_parse_is_superscript_digit(cp)) {
                    int digit = expr_parse_superscript_digit_value(cp);

                    if (digit < 0 || parsed_repeat > (ULONG_MAX - (unsigned long)digit) / 10ul) {
                        expr_free(wrt);
                        set_error(p, "derivative order is too large");
                        goto fail;
                    }
                    parsed_repeat = parsed_repeat * 10ul + (unsigned long)digit;
                    repeat_digits = 1;
                    pos += len;
                }
                if (repeat_digits && parsed_repeat == 0ul) {
                    expr_free(wrt);
                    set_error(p, "derivative order must be positive");
                    goto fail;
                }
            }

            if (repeat_digits)
                repeat = parsed_repeat;
        }

        if (repeat > SIZE_MAX - wrt_count || wrt_count + (size_t)repeat > SIZE_MAX / sizeof(*wrts)) {
            expr_free(wrt);
            set_error(p, "derivative order is too large");
            goto fail;
        }

        if (wrt_count + (size_t)repeat > wrt_cap) {
            size_t required = wrt_count + (size_t)repeat;
            size_t new_cap = wrt_cap ? wrt_cap : 4u;
            expr_t **new_wrts;

            while (new_cap < required) {
                if (new_cap > SIZE_MAX / 2u) {
                    new_cap = required;
                    break;
                }
                new_cap *= 2u;
            }
            new_wrts = realloc(wrts, new_cap * sizeof(*wrts));
            if (!new_wrts) {
                expr_free(wrt);
                set_error(p, "out of memory");
                goto fail;
            }
            wrts = new_wrts;
            wrt_cap = new_cap;
        }

        for (unsigned long i = 0ul; i < repeat; ++i) {
            if (i + 1ul < repeat)
                expr_retain(wrt);
            wrts[wrt_count++] = wrt;
        }
    }

    expr_parse_set_pos(p, paren_pos + 1u);
    arg = parse_enclosed_addexpr(p, ')', "expected ')' after derivative argument");
    if (!arg)
        goto fail;

    cur = arg;
    arg = NULL;
    if (preserve_calculus_operations) {
        expr_t *formal = expr_new_formal_derivative(cur, wrt_count, wrts);

        expr_free(cur);
        cur = formal;
    }
    for (size_t i = 0u; !preserve_calculus_operations && i < wrt_count; ++i) {
        expr_t *next;

        if (p->preserve_formal_derivatives &&
            (expr_is_formal_derivative(cur) || (expr_is_var(cur) && !expr_struct_eq(cur, wrts[i])))) {
            if (expr_is_formal_derivative(cur)) {
                size_t order = expr_formal_derivative_order(cur);
                expr_t **formal_wrts = calloc(order + 1u, sizeof(*formal_wrts));

                if (!formal_wrts) {
                    set_error(p, "out of memory");
                    goto fail;
                }
                for (size_t j = 0u; j < order; ++j)
                    formal_wrts[j] = (expr_t *)expr_formal_derivative_wrt_at(cur, j);
                formal_wrts[order] = wrts[i];
                next = expr_new_formal_derivative(expr_formal_derivative_dependent(cur), order + 1u, formal_wrts);
                free(formal_wrts);
            } else {
                expr_t *formal_wrts[1] = {wrts[i]};

                next = expr_new_formal_derivative(cur, 1u, formal_wrts);
            }
        } else {
            next = expr_create_deriv(cur, wrts[i]);
        }

        expr_free(cur);
        cur = next;
        if (!cur) {
            set_error(p, "could not construct derivative");
            goto fail;
        }
    }

    for (size_t i = 0u; i < wrt_count; ++i)
        expr_free(wrts[i]);
    free(wrts);
    p->has_symbolic_derivative = true;
    return cur;

fail:
    expr_free(cur);
    expr_free(arg);
    for (size_t i = 0u; i < wrt_count; ++i)
        expr_free(wrts[i]);
    free(wrts);
    return NULL;
}

static int scan_polygamma_symbol_call_view(string_view_t text, size_t pos, unsigned int *order_out,
                                           size_t *paren_pos_out)
{
    size_t p = pos;
    uint32_t c = 0;
    size_t len = 0u;
    unsigned long order = 0ul;
    int digits = 0;
    unsigned char b = 0u;

    if (order_out)
        *order_out = 0u;
    if (paren_pos_out)
        *paren_pos_out = SIZE_MAX;

    if (!expr_parse_view_peek_value(text, p, &c, &len) || c != 0x03C8)
        return 0;
    p += len;

    if (!expr_parse_view_peek_value(text, p, &c, &len) || c != 0x207D)
        return 0;
    p += len;

    while (expr_parse_view_peek_value(text, p, &c, &len) && expr_parse_is_superscript_digit(c)) {
        int digit = expr_parse_superscript_digit_value(c);

        if (digit < 0)
            return 0;
        if (order > (ULONG_MAX - (unsigned long)digit) / 10ul)
            return 0;
        order = order * 10ul + (unsigned long)digit;
        p += len;
        ++digits;
    }
    if (digits == 0 || order > UINT_MAX)
        return 0;

    if (!expr_parse_view_peek_value(text, p, &c, &len) || c != 0x207E)
        return 0;
    p += len;

    if (!expr_parse_view_peek_ascii(text, p, &b) || b != '(')
        return 0;

    if (order_out)
        *order_out = (unsigned int)order;
    if (paren_pos_out)
        *paren_pos_out = p;
    return 1;
}

static int scan_legendre_chi_symbol_call_view(string_view_t text, size_t pos, unsigned int *order_out,
                                              size_t *paren_pos_out)
{
    size_t p = pos;
    uint32_t c = 0;
    size_t len = 0u;
    unsigned long order = 0ul;
    int digits = 0;
    unsigned char b = 0u;

    if (order_out)
        *order_out = 0u;
    if (paren_pos_out)
        *paren_pos_out = SIZE_MAX;

    if (!expr_parse_view_peek_value(text, p, &c, &len) || c != 0x03C7)
        return 0;
    p += len;

    while (expr_parse_view_peek_value(text, p, &c, &len) && expr_parse_is_subscript_digit(c)) {
        int digit = expr_parse_subscript_digit_value(c);

        if (digit < 0)
            return 0;
        if (order > (ULONG_MAX - (unsigned long)digit) / 10ul)
            return 0;
        order = order * 10ul + (unsigned long)digit;
        p += len;
        ++digits;
    }
    if (digits == 0 || order > UINT_MAX)
        return 0;

    if (!expr_parse_view_peek_ascii(text, p, &b) || b != '(')
        return 0;

    if (order_out)
        *order_out = (unsigned int)order;
    if (paren_pos_out)
        *paren_pos_out = p;
    return 1;
}

static bool function_power_marker_is_inverse(string_view_t marker)
{
    uint32_t c = 0;
    size_t len = 0u;
    uint32_t one = 0;
    size_t one_len = 0u;
    unsigned char b0;
    unsigned char b1;
    unsigned char b2;

    if (string_view_is_empty(marker))
        return false;
    if (string_view_length(marker) == 3u && expr_parse_view_peek_ascii(marker, 0u, &b0) &&
        expr_parse_view_peek_ascii(marker, 1u, &b1) && expr_parse_view_peek_ascii(marker, 2u, &b2) && b0 == '^' &&
        b1 == '-' && b2 == '1')
        return true;

    if (!expr_parse_view_peek_value(marker, 0u, &c, &len))
        return false;
    if (len > 0 && c == 0x207B) {
        if (expr_parse_view_peek_value(marker, len, &one, &one_len) && one == 0x00B9 &&
            len + one_len == string_view_length(marker))
            return true;
    }

    return false;
}

static bool function_supports_inverse_power_notation(const func_entry_t *fe)
{
    return fe && fe->ops && fe->ops->direct_inverse && fe->ops->inverse_unary && !fe->ops->inverse_of;
}

static int parse_required_char(expr_parse_state_t *p, char expected, const char *errmsg)
{
    if (!expr_parse_consume_char(p, (unsigned char)expected)) {
        set_error(p, errmsg);
        return 0;
    }
    return 1;
}

/* Preserve calls whose multi-argument constructors folded sampled operands into a numerical leaf. */
static bool preserve_sampled_call(expr_t *result, const func_entry_t *function, expr_t *const *arguments, size_t count)
{
    if (!expr_is_const(result) || !num_is_finite(result->c))
        return true;
    bool sampled = false;
    for (size_t i = 0; i < count; ++i)
        sampled = sampled || (arguments[i] && arguments[i]->binding_expr && arguments[i]->binding_expr->has_samples);
    if (!sampled)
        return true;
    string_t *source = string_new_with(function->kw);
    bool ok = source && !string_append_char(source, '(');
    for (size_t i = 0; ok && i < count; ++i) {
        string_t *body = expr_to_function_body_text(arguments[i]);
        ok = body && (!i || !string_append_cstr(source, ", ")) && !string_append_string(source, body);
        string_free(body);
    }
    ok = ok && !string_append_char(source, ')');
    if (ok) {
        expr_binding_expr_free(result->binding_expr);
        result->binding_expr = expr_binding_expr_new_sampled_call(string_c_str(source), result->c);
    }
    string_free(source);
    return ok;
}

static int node_has_preserved_constexpr(const expr_t *node)
{
    number_t value;
    int is_builtin_const;
    int value_matches_builtin = 0;

    if (!expr_is_const(node) || !node->binding_expr)
        return 0;
    if (!node->name || !*node->name)
        return 1;

    is_builtin_const = expr_get_default_constant_num(node->name, &value);
    if (is_builtin_const) {
        value_matches_builtin = num_eq(node->c, value);
        num_destroy(&value);
    }

    return expr_is_const(node) && node->binding_expr && is_builtin_const && value_matches_builtin;
}

static expr_binding_expr_t *binding_expr_number_from_value_local(number_t value)
{
    string_t *text = num_to_string(value);
    expr_binding_expr_t *expr = expr_binding_expr_new_number_text(text ? string_c_str(text) : "NAN");
    if (expr && num_is_exact(value)) {
        expr->cached_value = num_scope_detach(num_clone(value));
        expr->cached_value_valid = true;
        expr->cached_precision_bits = SIZE_MAX;
    }

    string_free(text);
    return expr;
}

static expr_t *const_node_from_binding_expr(expr_binding_expr_t *expr)
{
    expr_binding_expr_t *original_expr;
    number_t value;
    expr_t *node;

    if (!expr)
        return expr_new_const(NUM_NAN);

    original_expr = expr_binding_expr_clone(expr);
    expr = expr_binding_expr_simplify(expr);
    value = expr_binding_expr_eval(expr);
    if (!num_is_finite(value)) {
        expr_binding_expr_free(expr);
        node = expr_binding_expr_eval_expr(original_expr);
        if (node) {
            expr_binding_expr_free(node->binding_expr);
            node->binding_expr = original_expr;
        } else {
            expr_binding_expr_free(original_expr);
        }
        num_destroy(&value);
        return node ? node : expr_new_const(NUM_NAN);
    }
    expr_binding_expr_free(original_expr);
    node = expr_new_const(value);
    if (expr->kind != EXPR_BINDING_EXPR_NUMBER && expr_binding_expr_is_numeric_literal(expr) && num_is_real(value)) {
        expr_binding_expr_free(expr);
        expr = binding_expr_number_from_value_local(value);
    }
    num_destroy(&value);
    node->binding_expr = expr;
    return node;
}

static expr_t *apply_unary_preserving_constexpr(const expr_ops_t *ops, expr_t *arg, expr_t *(*fallback)(const expr_t *))
{
    if (preserve_notation_operations && ops)
        return arg ? expr_new_unary_internal(ops, arg) : NULL;
    if (ops && ops != &ops_principal_value && ops != &ops_finite_part && node_has_preserved_constexpr(arg)) {
        expr_binding_expr_t *child = expr_binding_expr_clone(arg->binding_expr);
        expr_binding_expr_t *expr =
            (ops == &ops_neg) ? expr_binding_expr_new_neg(child) : expr_binding_expr_new_unary_op(ops, child);
        expr_t *node = const_node_from_binding_expr(expr);

        expr_free(arg);
        return node;
    }

    {
        expr_t *node = fallback(arg);
        expr_free(arg);
        return node;
    }
}

static expr_binding_expr_t *binding_expr_from_const_node(const expr_t *node)
{
    const char *canonical_name;
    string_t *text;
    expr_binding_expr_t *binding;

    if (!node || !expr_is_const(node))
        return NULL;
    if (node->binding_expr && node_has_preserved_constexpr(node))
        return expr_binding_expr_clone(node->binding_expr);
    if (node->binding_expr)
        return NULL;

    canonical_name = node->name ? expr_default_constant_canonical_name(node->name) : NULL;
    if (canonical_name) {
        if (strcmp(canonical_name, "e") == 0)
            return expr_binding_expr_new_const(EXPR_BINDING_CONST_E);
        if (strcmp(canonical_name, "i") == 0)
            return expr_binding_expr_new_const(EXPR_BINDING_CONST_I);
        if (strcmp(canonical_name, "@pi") == 0)
            return expr_binding_expr_new_const(EXPR_BINDING_CONST_PI);
        if (strcmp(canonical_name, "@phi") == 0)
            return expr_binding_expr_new_const(EXPR_BINDING_CONST_PHI);
        if (strcmp(canonical_name, "@gamma") == 0)
            return expr_binding_expr_new_const(EXPR_BINDING_CONST_GAMMA);
        return NULL;
    }
    if (node->name && *node->name)
        return NULL;

    text = num_to_string(node->c);
    binding = expr_binding_expr_new_number_text(text ? string_c_str(text) : "NAN");
    string_free(text);
    return binding;
}

static expr_t *apply_binary_preserving_constexpr(const expr_ops_t *ops, expr_t *left, expr_t *right,
                                                 expr_t *(*fallback)(const expr_t *, const expr_t *))
{
    if (preserve_notation_operations) {
        if (left && right)
            return expr_new_binary_internal(ops, left, right);
        expr_free(left);
        expr_free(right);
        return NULL;
    }
    expr_binding_expr_t *left_binding = binding_expr_from_const_node(left);
    expr_binding_expr_t *right_binding = binding_expr_from_const_node(right);

    if (left_binding && right_binding) {
        expr_binding_expr_t *expr;
        expr_t *node;

        if (ops == &ops_add)
            expr = expr_binding_expr_new_add(left_binding, right_binding);
        else if (ops == &ops_sub)
            expr = expr_binding_expr_new_sub(left_binding, right_binding);
        else if (ops == &ops_mul)
            expr = expr_binding_expr_new_mul(left_binding, right_binding);
        else if (ops == &ops_div)
            expr = expr_binding_expr_new_div(left_binding, right_binding);
        else
            expr = expr_binding_expr_new_binary_op(ops, left_binding, right_binding);
        node = const_node_from_binding_expr(expr);

        expr_free(left);
        expr_free(right);
        return node;
    }

    expr_binding_expr_free(right_binding);
    expr_binding_expr_free(left_binding);

    {
        expr_t *node = fallback(left, right);
        expr_free(left);
        expr_free(right);
        return node;
    }
}

static expr_t *apply_pow_const_preserving_constexpr(expr_t *base, const number_t *exponent)
{
    if (preserve_notation_operations) {
        expr_t *power = expr_new_const(*exponent);
        return apply_binary_preserving_constexpr(&ops_pow, base, power, expr_pow_xp);
    }
    if (node_has_preserved_constexpr(base)) {
        string_t *text = num_to_string(*exponent);
        expr_binding_expr_t *rhs = expr_binding_expr_new_number_text(text ? string_c_str(text) : "NAN");
        expr_binding_expr_t *expr =
            expr_binding_expr_new_binary_op(&ops_pow, expr_binding_expr_clone(base->binding_expr), rhs);
        expr_t *node;

        string_free(text);
        node = const_node_from_binding_expr(expr);
        expr_free(base);
        return node;
    }

    {
        expr_t *node = expr_pow(base, exponent);
        expr_free(base);
        return node;
    }
}

static expr_t *apply_integer_power_if_present(expr_t *value, int exponent)
{
    NUM_SCOPE(scope);
    if (exponent < 0)
        return value;

    number_t exponent_num = num_create_from_long(exponent);
    expr_t *powered = apply_pow_const_preserving_constexpr(value, &exponent_num);
    return powered;
}

static expr_t *apply_factorial_postfix(expr_t *value)
{
    if (expr_is_const(value) && num_is_real(value->c) && num_is_integer(value->c) && num_is_finite(value->c))
        return apply_unary_preserving_constexpr(&ops_factorial, value, expr_factorial);
    expr_t *one = expr_new_const(NUM_ONE);
    expr_t *incremented;

    if (!one) {
        expr_free(value);
        return NULL;
    }

    one->binding_expr = expr_binding_expr_new_number_text("1");
    incremented = apply_binary_preserving_constexpr(&ops_add, value, one, expr_add);
    if (!incremented)
        return NULL;
    return apply_unary_preserving_constexpr(&ops_gamma, incremented, expr_gamma);
}

/* A qualification belongs to this syntactic occurrence, before any enclosing algebra is constructed. */
static const expr_ops_t *parse_distribution_qualification(string_cursor_t *cursor)
{
    string_cursor_t *scan = string_cursor_clone(cursor);
    if (!scan)
        return NULL;
    string_cursor_skip_spaces(scan);
    const expr_ops_t *ops = NULL;
    if (expr_parse_cursor_consume_char(scan, ':')) {
        string_cursor_skip_spaces(scan);
        const char *words[] = {"principal value", "finite part"};
        const expr_ops_t *operators[] = {&ops_principal_value, &ops_finite_part};
        size_t start = string_cursor_position(scan);
        /* Two fixed grammatical alternatives, not a search over expression occurrences. */
        for (size_t i = 0u; i < 2u; ++i) {
            string_cursor_seek(scan, start);
            bool matches = true;
            for (const char *c = words[i]; *c && matches; ++c)
                matches = expr_parse_cursor_consume_char(scan, *c);
            string_cursor_skip_spaces(scan);
            unsigned char closing = 0u;
            if (matches && string_cursor_peek_ascii(scan, &closing) && closing == ')') {
                ops = operators[i];
                string_cursor_seek(cursor, string_cursor_position(scan));
                break;
            }
        }
    }
    string_cursor_free(scan);
    return ops;
}

static expr_t *parse_enclosed_addexpr(expr_parse_state_t *p, char closing, const char *errmsg)
{
    expr_t *inner;

    expr_parse_skip_spaces(p);
    bool outer_absolute_value_body = p->absolute_value_body;
    p->absolute_value_body = closing == '|';
    inner = parse_addexpr(p);
    p->absolute_value_body = outer_absolute_value_body;

    if (!inner)
        return NULL;
    const expr_ops_t *qualification = closing == ')' ? parse_distribution_qualification(p->cursor) : NULL;
    if (qualification)
        inner = apply_unary_preserving_constexpr(qualification, inner,
                                                qualification == &ops_principal_value ? expr_principal_value
                                                                                     : expr_finite_part);
    if (!inner)
        return NULL;
    expr_parse_skip_spaces(p);
    if (!parse_required_char(p, closing, errmsg)) {
        expr_free(inner);
        return NULL;
    }
    return inner;
}

static int parse_integral_is_space(uint32_t cp)
{
    return (cp >= 0x09u && cp <= 0x0du) || cp == 0x20u || cp == 0x85u || cp == 0xa0u || cp == 0x1680u ||
           (cp >= 0x2000u && cp <= 0x200au) || cp == 0x2028u || cp == 0x2029u || cp == 0x202fu || cp == 0x205fu ||
           cp == 0x3000u;
}

static int parse_integral_after_differential_boundary(string_view_t text, size_t pos)
{
    string_cursor_t *cursor = string_cursor_new_view(text);
    unsigned char c = 0u;
    uint32_t cp = 0u;
    size_t cp_len = 0u;
    int ok = 0;

    if (!cursor)
        return 0;
    if (string_cursor_seek(cursor, pos) != 0) {
        string_cursor_free(cursor);
        return 0;
    }

    string_cursor_skip_spaces(cursor);
    pos = string_cursor_position(cursor);
    if (string_cursor_done(cursor)) {
        string_cursor_free(cursor);
        return 1;
    }

    if (expr_parse_view_peek_ascii(text, pos, &c)) {
        ok = (c == ')' || c == '}' || c == ']' || c == ',' || c == ';' || c == '|' || c == '+' || c == '-' ||
              c == '*' || c == '/');
    } else if (expr_parse_view_peek_value(text, pos, &cp, &cp_len)) {
        (void)cp_len;
        ok = (cp == 0x00B7u);
    }

    string_cursor_free(cursor);
    return ok;
}

static int parse_integral_try_differential_at(string_view_t text, size_t start, size_t diff_pos, size_t integrand_end,
                                              size_t *integrand_end_out, size_t *after_diff_out,
                                              string_t **dummy_name_out)
{
    string_cursor_t *marker = string_cursor_new_view(text);
    size_t marker_pos;

    if (!marker)
        return 0;
    if (string_cursor_seek(marker, diff_pos) != 0) {
        string_cursor_free(marker);
        return 0;
    }

    string_cursor_skip_spaces(marker);
    marker_pos = string_cursor_position(marker);
    if (marker_pos <= start ||
        (!expr_parse_cursor_consume_char(marker, 'd') && !expr_parse_cursor_consume_char(marker, 'D'))) {
        string_cursor_free(marker);
        return 0;
    }

    {
        string_t *name = read_any_name_cursor(marker);

        if (name) {
            size_t after = string_cursor_position(marker);

            if (strcmp(string_c_str(name), "i") != 0 && parse_integral_after_differential_boundary(text, after)) {
                if (integrand_end_out)
                    *integrand_end_out = integrand_end;
                if (after_diff_out)
                    *after_diff_out = after;
                if (dummy_name_out)
                    *dummy_name_out = name;
                else
                    string_free(name);
                string_cursor_free(marker);
                return 1;
            }
            string_free(name);
        }
    }

    string_cursor_free(marker);
    return 0;
}

static int parse_integral_find_differential(expr_parse_state_t *p, size_t start, size_t *integrand_end_out,
                                            size_t *after_diff_out, string_t **dummy_name_out)
{
    string_view_t text = expr_parse_text(p);
    size_t len = string_view_length(text);
    size_t pos = start;
    int depth = 0;

    if (integrand_end_out)
        *integrand_end_out = SIZE_MAX;
    if (after_diff_out)
        *after_diff_out = SIZE_MAX;
    if (dummy_name_out)
        *dummy_name_out = NULL;

    while (pos < len) {
        uint32_t cp = 0u;
        size_t cp_len = 0u;
        unsigned char c = 0u;

        if (!expr_parse_view_peek_value(text, pos, &cp, &cp_len) || cp_len == 0u)
            break;

        if (expr_parse_view_peek_ascii(text, pos, &c)) {
            if (c == '(' || c == '[') {
                depth++;
                pos += cp_len;
                continue;
            }
            if (c == ')' || c == ']') {
                if (depth == 0)
                    break;
                depth--;
                pos += cp_len;
                continue;
            }
            if (depth == 0 &&
                ((parse_integral_is_space(cp) &&
                  parse_integral_try_differential_at(text, start, pos, pos, integrand_end_out, after_diff_out,
                                                     dummy_name_out)) ||
                 ((c == '*' || c == '.') &&
                  parse_integral_try_differential_at(text, start, pos + cp_len, pos, integrand_end_out, after_diff_out,
                                                     dummy_name_out)) ||
                 ((c == 'd' || c == 'D') && parse_integral_try_differential_at(text, start, pos, pos, integrand_end_out,
                                                                               after_diff_out, dummy_name_out)))) {
                return 1;
            }
            pos += cp_len;
            continue;
        }

        if (depth == 0 && cp == 0x00B7u &&
            parse_integral_try_differential_at(text, start, pos + cp_len, pos, integrand_end_out, after_diff_out,
                                               dummy_name_out)) {
            return 1;
        }

        if (cp == 0x230Au || cp == 0x2308u)
            depth++;
        else if (cp == 0x230Bu || cp == 0x2309u) {
            if (depth == 0)
                break;
            depth--;
        }
        pos += cp_len;
    }

    return 0;
}

static expr_t *build_ascii_integral_expr(const expr_t *upper, const expr_t *display_integrand, const expr_t *dummy)
{
    return build_ascii_bounded_integral_expr(NULL, upper, display_integrand, dummy);
}

static expr_t *build_sine_integral_expr(const expr_t *argument)
{
    return expr_new_arbitrary_function("Si", argument);
}

static expr_t *build_cosine_integral_expr(const expr_t *argument)
{
    return expr_new_arbitrary_function("Ci", argument);
}

static expr_t *build_ascii_bounded_integral_expr(const expr_t *lower, const expr_t *upper,
                                                 const expr_t *display_integrand, const expr_t *dummy)
{
    if (!upper || !display_integrand || !expr_is_var(dummy))
        return NULL;

    return lower ? expr_integral_with_bounds_internal(display_integrand, lower, upper, dummy)
                 : expr_integral_with_dummy_internal(display_integrand, upper, dummy);
}

static expr_t *evaluate_function_integral(expr_parse_state_t *p, expr_t *integral, bool indefinite)
{
    const expr_t *dummy = expr_integral_dummy_expr(integral);
    const expr_t *upper = expr_integral_upper_bound_expr(integral);
    const expr_t *lower = expr_integral_lower_bound_expr(integral);
    expr_t *anti = expr_integrate(integral->a, dummy);
    expr_t *value = anti ? expr_substitute(anti, dummy, upper) : NULL;
    expr_t *result = NULL;

    if (lower) {
        expr_t *start = anti ? expr_substitute(anti, dummy, lower) : NULL;
        result = value && start ? expr_sub(value, start) : NULL;
        expr_free(start);
    } else if (indefinite) {
        expr_t *constant = expr_new_integration_constant(value ? value : integral, NULL, value);
        string_t *name = constant ? string_new_with(expr_symbol_name(constant)) : NULL;
        expr_t *bound = name ? lookup_symbol_text_normalised(p->syms, name) : NULL;

        result = constant ? expr_add_integration_constant(value ? value : integral, bound ? bound : constant) : NULL;
        string_free(name);
        expr_free(constant);
    } else if (value) {
        result = value;
        expr_retain(result);
    }
    expr_free(value);
    expr_free(anti);
    if (!result)
        return integral;
    expr_free(integral);
    return result;
}

static expr_t *expr_finite_sum_from_args(size_t argument_count, expr_t *const *arguments)
{
    expr_t *index;
    expr_t *term;
    expr_t *sum;

    if (argument_count != 4u || !arguments ||
        (!expr_is_var(arguments[0]) && !expr_is_named_const(arguments[0])))
        return NULL;
    if (expr_is_var(arguments[0]))
        return expr_new_finite_summation_range(arguments[3], arguments[0], arguments[1], arguments[2]);

    index = expr_new_named_var(NUM_NAN, arguments[0]->name);
    term = index ? expr_substitute(arguments[3], arguments[0], index) : NULL;
    sum = term ? expr_new_finite_summation_range(term, index, arguments[1], arguments[2]) : NULL;
    expr_free(term);
    expr_free(index);
    return sum;
}

static expr_t *expr_finite_product_from_args(size_t argument_count, expr_t *const *arguments)
{
    expr_t *index;
    expr_t *factor;
    expr_t *product;

    if (argument_count != 4u || !arguments ||
        (!expr_is_var(arguments[0]) && !expr_is_named_const(arguments[0])))
        return NULL;
    if (expr_is_var(arguments[0]))
        return expr_new_finite_product_range(arguments[3], arguments[0], arguments[1], arguments[2]);

    index = expr_new_named_var(NUM_NAN, arguments[0]->name);
    factor = index ? expr_substitute(arguments[3], arguments[0], index) : NULL;
    product = factor ? expr_new_finite_product_range(factor, index, arguments[1], arguments[2]) : NULL;
    expr_free(factor);
    expr_free(index);
    return product;
}

static expr_t *expr_zeta_from_args(size_t argument_count, expr_t *const *arguments)
{
    if (!arguments)
        return NULL;
    if (argument_count == 1u)
        return expr_zeta(arguments[0]);
    if (argument_count == 2u)
        return expr_zetah(arguments[0], arguments[1]);
    return NULL;
}

static expr_t *expr_zetap_from_args(size_t argument_count, expr_t *const *arguments)
{
    if (!arguments)
        return NULL;
    if (argument_count == 1u)
        return expr_zetap(arguments[0]);
    if (argument_count == 2u)
        return expr_zatahp(arguments[0], arguments[1]);
    return NULL;
}

static expr_t *parse_integral_bound_var_slice(symtab_t *syms, string_view_t text)
{
    string_cursor_t *cursor = string_cursor_new_view(text);
    string_t *name;
    expr_t *existing;
    expr_t *var;
    string_t *key;

    if (!cursor)
        return NULL;
    name = expr_parse_read_name(cursor, true);
    string_cursor_free(cursor);
    if (!name)
        return NULL;

    existing = lookup_symbol_text_normalised(syms, name);
    if (existing) {
        expr_retain(existing);
        string_free(name);
        return existing;
    }

    var = expr_new_named_var_text(NUM_NAN, name);
    if (!var) {
        string_free(name);
        return NULL;
    }

    key = expr_node_name_as_text(var, name);
    if (!key || symtab_add_borrowed_text(syms, key, var) != 0) {
        string_free(key);
        expr_free(var);
        string_free(name);
        return NULL;
    }

    string_free(key);
    string_free(name);
    return var;
}

static expr_t *parse_integral_bound_until_separator(expr_parse_state_t *p, unsigned char separator)
{
    string_view_t text = expr_parse_text(p);
    size_t start = expr_parse_pos(p);
    size_t len = string_view_length(text);
    size_t pos = start;
    int depth = 0;

    while (pos < len) {
        uint32_t cp = 0u;
        size_t cp_len = 0u;
        unsigned char c = 0u;

        if (!expr_parse_view_peek_value(text, pos, &cp, &cp_len) || cp_len == 0u)
            break;

        if (expr_parse_view_peek_ascii(text, pos, &c)) {
            if (c == '(' || c == '[') {
                depth++;
                pos += cp_len;
                continue;
            }
            if (c == ')' || c == ']') {
                if (depth == 0)
                    break;
                depth--;
                pos += cp_len;
                continue;
            }
            if (depth == 0 && c == separator)
                break;
            pos += cp_len;
            continue;
        }

        if (cp == 0x230Au || cp == 0x2308u)
            depth++;
        else if (cp == 0x230Bu || cp == 0x2309u) {
            if (depth == 0)
                break;
            depth--;
        }
        pos += cp_len;
    }

    if (pos == start) {
        set_error(p, "expected expression");
        return NULL;
    }

    {
        expr_t *bound = parse_expression_view(string_view_slice(text, start, pos - start), p->syms, "expr_from_string",
                                              p->report_errors);

        if (!bound)
            return NULL;
        expr_parse_set_pos(p, pos);
        return bound;
    }
}

static expr_t *parse_integral_upper_bound_then_optional_lower(expr_parse_state_t *p)
{
    string_view_t text = expr_parse_text(p);
    size_t start = expr_parse_pos(p);
    unsigned char marker = 0u;
    uint32_t cp = 0u;
    size_t cp_len = 0u;
    size_t end = start;

    if (expr_parse_peek_ascii(p, &marker) && marker == '@') {
        size_t ident_len = scan_ascii_identifier_len_view(text, start + 1u);

        if (ident_len > 0u && expr_parse_view_peek_ascii(text, start + 1u + ident_len, &marker) && marker == '_') {
            expr_t *upper = parse_integral_bound_var_slice(p->syms, string_view_slice(text, start, ident_len + 1u));

            if (!upper)
                return NULL;
            expr_parse_set_pos(p, start + ident_len + 1u);
            return upper;
        }
    }

    if (expr_parse_peek_value(p, &cp, &cp_len) && fs_is_letter(cp)) {
        end = start + cp_len;
        if (expr_parse_view_peek_ascii(text, end, &marker) && marker == '_') {
            expr_t *upper = parse_integral_bound_var_slice(p->syms, string_view_slice(text, start, cp_len));

            if (!upper)
                return NULL;
            expr_parse_set_pos(p, end);
            return upper;
        }
    }

    return parse_signed_power_operand(p);
}

static expr_t *parse_integral_atom(expr_parse_state_t *p)
{
    string_view_t text = expr_parse_text(p);
    uint32_t cp = 0u;
    size_t cp_len = 0u;
    size_t integrand_start;
    size_t integrand_end = SIZE_MAX;
    size_t after_diff = SIZE_MAX;
    string_t *dummy_name = NULL;
    expr_t *lower = NULL;
    expr_t *upper = NULL;
    expr_t *display_integrand = NULL;
    expr_t *dummy = NULL;
    string_t *dummy_key = NULL;
    expr_t *result = NULL;
    unsigned char marker = 0u;
    symtab_t local_syms;
    symtab_t *integrand_syms = p->syms;
    bool local_syms_ready = false;
    bool evaluate_symbolically;

    if (expr_parse_peek_value(p, &cp, &cp_len) && cp == INTEGRAL_SIGN_CODEPOINT) {
        evaluate_symbolically = false;
        expr_parse_skip(p, cp_len);
    } else if (integral_ascii_standin_starts_view(text, expr_parse_pos(p))) {
        evaluate_symbolically = true;
        expr_parse_skip(p, 2u);
    } else {
        set_error(p, "expected integral");
        return NULL;
    }

    expr_parse_skip_spaces(p);
    if (expr_parse_peek_ascii(p, &marker) && marker == '^') {
        expr_parse_skip(p, 1u);
        expr_parse_skip_spaces(p);
        upper = parse_integral_upper_bound_then_optional_lower(p);
        if (!upper)
            return NULL;
        expr_parse_skip_spaces(p);
        if (expr_parse_peek_ascii(p, &marker) && marker == '_') {
            expr_parse_skip(p, 1u);
            expr_parse_skip_spaces(p);
            lower = parse_signed_power_operand(p);
            if (!lower) {
                expr_free(upper);
                return NULL;
            }
        }
    } else if (expr_parse_peek_ascii(p, &marker) && marker == '_') {
        expr_parse_skip(p, 1u);
        expr_parse_skip_spaces(p);
        lower = parse_integral_bound_until_separator(p, '^');
        if (!lower)
            return NULL;
        expr_parse_skip_spaces(p);
        if (!parse_required_char(p, '^', "expected '^' after integral lower bound")) {
            expr_free(lower);
            return NULL;
        }
        expr_parse_skip_spaces(p);
        upper = parse_signed_power_operand(p);
        if (!upper) {
            expr_free(lower);
            return NULL;
        }
    }

    expr_parse_skip_spaces(p);
    integrand_start = expr_parse_pos(p);
    if (!parse_integral_find_differential(p, integrand_start, &integrand_end, &after_diff, &dummy_name)) {
        expr_free(lower);
        expr_free(upper);
        set_error(p, "expected differential after integral integrand");
        return NULL;
    }

    dummy = expr_new_named_var_text(NUM_ZERO, dummy_name);
    if (!dummy) {
        expr_free(lower);
        expr_free(upper);
        string_free(dummy_name);
        set_error(p, "could not create integral dummy variable");
        return NULL;
    }
    if (!upper) {
        expr_retain(dummy);
        upper = dummy;
    }

    dummy_key = expr_node_name_as_text(dummy, dummy_name);
    if (!dummy_key || symtab_clone_borrowed_except_text(&local_syms, p->syms, dummy_key) != 0 ||
        symtab_add_borrowed_text(&local_syms, dummy_key, dummy) != 0) {
        expr_free(dummy);
        string_free(dummy_key);
        expr_free(lower);
        expr_free(upper);
        string_free(dummy_name);
        set_error(p, "could not create integral parser scope");
        return NULL;
    }
    local_syms_ready = true;
    integrand_syms = &local_syms;

    /* Keep the enclosing function/transform context while giving the integrand its own lexical scope. */
    string_cursor_t *outer_cursor = p->cursor;
    symtab_t *outer_syms = p->syms;
    p->cursor = string_cursor_new_view(string_view_slice(text, integrand_start, integrand_end - integrand_start));
    p->syms = integrand_syms;
    if (p->cursor) {
        display_integrand = parse_addexpr(p);
        expr_parse_skip_spaces(p);
        if (display_integrand && !expr_parse_at_end(p)) {
            expr_free(display_integrand);
            display_integrand = NULL;
            set_error(p, "trailing input in integral integrand");
        }
        string_cursor_free(p->cursor);
    }
    p->cursor = outer_cursor;
    p->syms = outer_syms;
    if (!display_integrand) {
        symtab_free(&local_syms);
        expr_free(dummy);
        string_free(dummy_key);
        expr_free(lower);
        expr_free(upper);
        string_free(dummy_name);
        return NULL;
    }

    result = build_ascii_bounded_integral_expr(lower, upper, display_integrand, dummy);
    if (result && evaluate_symbolically)
        p->has_symbolic_integral = true;
    if (result && evaluate_symbolically && !preserve_calculus_operations) {
        expr_t *completed = expr_display_simplified(result);

        if (completed) {
            expr_free(result);
            result = completed;
        }
    }
    expr_free(dummy);
    expr_free(display_integrand);
    expr_free(lower);
    expr_free(upper);
    if (local_syms_ready)
        symtab_free(&local_syms);
    string_free(dummy_key);
    string_free(dummy_name);

    if (!result) {
        set_error(p, "could not construct integral expression");
        return NULL;
    }

    expr_parse_set_pos(p, after_diff);
    return result;
}

/* A bound index is a declaration, not a lookup in the caller's free-symbol table. */
static expr_t *parse_finite_index(expr_parse_state_t *p, symtab_t *local_syms)
{
    string_t *name;
    string_t *key;
    expr_t *index;

    expr_parse_skip_spaces(p);
    name = read_name_for_syntax_cursor(p->cursor, p->syntax);
    index = name ? expr_new_named_var_text(NUM_NAN, name) : NULL;
    key = index ? expr_node_name_as_text(index, name) : NULL;
    symtab_init(local_syms);
    if (!key || symtab_clone_borrowed_except_text(local_syms, p->syms, key) != 0 ||
        symtab_add_borrowed_text(local_syms, key, index) != 0) {
        symtab_free(local_syms);
        expr_free(index);
        index = NULL;
        set_error(p, "could not declare summation or product index");
    }
    string_free(key);
    string_free(name);
    return index;
}

/* Parse sum/product arguments with bounds in the outer scope and the term in the index's scope. */
static int parse_finite_operator_args(expr_parse_state_t *p, expr_t ***arguments_out, size_t *count_out)
{
    expr_t **arguments = calloc(4u, sizeof(*arguments));
    symtab_t local_syms;
    symtab_t *outer_syms = p->syms;
    bool local_ready = false;

    if (!arguments)
        return 0;
    arguments[0] = parse_finite_index(p, &local_syms);
    if (!arguments[0])
        goto cleanup;
    local_ready = true;
    for (size_t i = 1u; i < 4u; ++i) {
        expr_parse_skip_spaces(p);
        if (!parse_required_char(p, ',', "expected ',' in sum or product"))
            goto cleanup;
        expr_parse_skip_spaces(p);
        if (i == 3u)
            p->syms = &local_syms;
        arguments[i] = parse_addexpr(p);
        p->syms = outer_syms;
        if (!arguments[i])
            goto cleanup;
    }
    symtab_free(&local_syms);
    *arguments_out = arguments;
    *count_out = 4u;
    return 1;

cleanup:
    p->syms = outer_syms;
    if (local_ready)
        symtab_free(&local_syms);
    for (size_t i = 0u; i < 4u; ++i)
        expr_free(arguments[i]);
    free(arguments);
    return 0;
}

static expr_t *parse_finite_operator_atom(expr_parse_state_t *p, bool mathematical_notation)
{
    string_view_t text = expr_parse_text(p);
    unsigned char operator_name = 0u;
    bool parenthesised_lower_bound = mathematical_notation;
    expr_t *index = NULL;
    expr_t *lower = NULL;
    expr_t *upper = NULL;
    expr_t *term = NULL;
    expr_t *result = NULL;
    symtab_t local_syms;
    symtab_t *outer_syms = p->syms;

    if (!mathematical_notation &&
        !finite_operator_ascii_standin_starts_view(text, expr_parse_pos(p), &operator_name)) {
        set_error(p, "expected summation or product");
        return NULL;
    }
    if (mathematical_notation) {
        uint32_t operator_symbol = 0u;
        size_t operator_length = 0u;

        if (!expr_parse_peek_value(p, &operator_symbol, &operator_length) ||
            (operator_symbol != 0x03A3u && operator_symbol != 0x03A0u)) {
            set_error(p, "expected summation or product symbol");
            return NULL;
        }
        operator_name = operator_symbol == 0x03A3u ? 'Z' : 'P';
        expr_parse_skip(p, operator_length);
        if (!parse_required_char(p, '_', "expected '_' after summation or product symbol") ||
            !parse_required_char(p, '(', "expected '(' after summation or product subscript"))
            return NULL;
    } else {
        expr_parse_skip(p, 3u);
        expr_parse_skip_spaces(p);
        parenthesised_lower_bound = expr_parse_consume_char(p, '(');
    }
    expr_parse_skip_spaces(p);
    index = parse_finite_index(p, &local_syms);
    if (!index)
        return NULL;
    expr_parse_skip_spaces(p);
    if (!parse_required_char(p, '=', "expected '=' after summation or product index"))
        goto cleanup;
    expr_parse_skip_spaces(p);
    lower = parse_signed_power_operand(p);
    if (!lower)
        goto cleanup;
    expr_parse_skip_spaces(p);
    if (parenthesised_lower_bound &&
        !parse_required_char(p, ')', "expected ')' after summation or product lower bound"))
        goto cleanup;
    expr_parse_skip_spaces(p);
    if (expr_parse_consume_char(p, '^')) {
        expr_parse_skip_spaces(p);
        upper = parse_signed_power_operand(p);
        if (!upper)
            goto cleanup;
    } else {
        upper = expr_new_const(NUM_INF);
        if (!upper)
            goto cleanup;
    }
    expr_parse_skip_spaces(p);
    p->syms = &local_syms;
    term = parse_mulexpr(p);
    p->syms = outer_syms;
    if (!term)
        goto cleanup;
    result = operator_name == 'Z' || operator_name == 'z'
                 ? expr_new_finite_summation_range(term, index, lower, upper)
                 : expr_new_finite_product_range(term, index, lower, upper);
    if (!result)
        set_error(p, "could not construct summation or product");

cleanup:
    symtab_free(&local_syms);
    expr_free(term);
    expr_free(upper);
    expr_free(lower);
    expr_free(index);
    return result;
}

/* ------------------------------------------------------------------ */
/* Atom parser                                                          */
/* ------------------------------------------------------------------ */

typedef struct {
    const expr_ops_t *ops;
    binary_fn construct;
    string_view_t order;
    long numeric_order;
    size_t paren;
} indexed_bessel_call_t;

/* Scan indexed calls without changing scalar names or consuming a non-call subscript. */
static bool scan_indexed_bessel_call(string_view_t text, size_t pos, expr_parse_syntax_t syntax,
                                    indexed_bessel_call_t *call)
{
    static const struct { const expr_ops_t *ops; binary_fn construct; } families[128] = {
        ['J'] = { &ops_bessel_J, expr_bessel_J },
        ['Y'] = { &ops_bessel_Y, expr_bessel_Y },
        ['K'] = { &ops_bessel_K, expr_bessel_K },
        ['I'] = { &ops_bessel_I, expr_bessel_I },
        ['L'] = { &ops_struve_L, expr_struve_L },
        ['H'] = { &ops_struve_H, expr_struve_H },
        ['T'] = { &ops_chebyshev_Tn, expr_chebyshev_Tn },
        ['U'] = { &ops_chebyshev_Un, expr_chebyshev_Un },
    };
    uint32_t initial = 0;
    size_t width = 0u;
    if (!expr_parse_view_peek_value(text, pos, &initial, &width))
        return false;
    if (initial == 0x1d40bu)
        initial = 'L';
    if (initial == 0x1d407u)
        initial = 'H';
    if (initial != 0x210bu && (initial >= 128 || !families[initial].ops))
        return false;
    string_cursor_t *scan = string_cursor_new_view(text);
    if (!scan)
        return false;
    string_cursor_seek(scan, pos + width);
    *call = (indexed_bessel_call_t){.ops = initial == 0x210bu ? &ops_hermite_Hn : families[initial].ops,
                                  .construct = initial == 0x210bu ? expr_hermite_Hn : families[initial].construct,
                                  .order = string_view_empty()};
    if (expr_parse_cursor_consume_char(scan, '_')) {
        size_t start = string_cursor_position(scan);
        if (expr_parse_cursor_consume_char(scan, '{')) {
            start = string_cursor_position(scan);
            unsigned depth = 1u;
            while (!string_cursor_done(scan) && depth) {
                uint32_t rune = rune_value(string_cursor_peek(scan));
                if (rune == '{')
                    ++depth;
                if (rune == '}' && --depth == 0u)
                    break;
                string_cursor_next(scan);
            }
            if (depth)
                goto not_call;
            call->order = string_view_slice(text, start, string_cursor_position(scan) - start);
            string_cursor_next(scan);
        } else {
            uint32_t rune = rune_value(string_cursor_peek(scan));
            if (rune == '-' || rune == '+' || (rune >= '0' && rune <= '9')) {
                if (rune == '-' || rune == '+')
                    string_cursor_next(scan);
                while ((rune = rune_value(string_cursor_peek(scan))) >= '0' && rune <= '9')
                    string_cursor_next(scan);
            } else {
                string_t *name = read_name_for_syntax_cursor(scan, syntax);
                if (!name)
                    goto not_call;
                string_free(name);
            }
            call->order = string_view_slice(text, start, string_cursor_position(scan) - start);
        }
        if (string_view_is_empty(call->order))
            goto not_call;
    } else {
        bool negative = rune_value(string_cursor_peek(scan)) == 0x208bu;
        if (negative)
            string_cursor_next(scan);
        size_t digits = 0u;
        uint32_t rune;
        while (expr_parse_is_subscript_digit(rune = rune_value(string_cursor_peek(scan))) ||
               (rune >= '0' && rune <= '9')) {
            int digit = rune >= '0' && rune <= '9' ? (int)(rune - '0') : expr_parse_subscript_digit_value(rune);
            if (call->numeric_order > (LONG_MAX - digit) / 10L)
                goto not_call;
            call->numeric_order = 10L * call->numeric_order + digit;
            ++digits;
            string_cursor_next(scan);
        }
        if (!digits)
            goto not_call;
        if (negative)
            call->numeric_order = -call->numeric_order;
    }
    string_cursor_skip_spaces(scan);
    call->paren = string_cursor_position(scan);
    if (!expr_parse_cursor_consume_char(scan, '('))
        goto not_call;
    string_cursor_free(scan);
    return true;
not_call:
    string_cursor_free(scan);
    return false;
}

/* A copied binding envelope is an atom, including its distribution qualifications. */
static bool scan_bound_expression(string_cursor_t *cursor, string_view_t *body)
{
    string_cursor_t *scan = string_cursor_clone(cursor);
    if (!scan)
        return false;
    size_t start = string_cursor_position(scan);
    unsigned braces = 0u;
    unsigned brackets = 0u;
    unsigned char c = 0u;
    if (!string_cursor_peek_ascii(scan, &c) || c != '{') {
        string_cursor_free(scan);
        return false;
    }
    while (!string_cursor_done(scan)) {
        if (string_cursor_peek_ascii(scan, &c)) {
            if (c == '[')
                ++brackets;
            else if (c == ']' && brackets)
                --brackets;
            else if (!brackets && c == '{')
                ++braces;
            else if (!brackets && c == '}' && --braces == 0u) {
                string_cursor_next(scan);
                *body = string_cursor_view_between(start, string_cursor_position(scan), cursor);
                string_cursor_seek(cursor, string_cursor_position(scan));
                string_cursor_free(scan);
                return true;
            }
        }
        string_cursor_next(scan);
    }
    string_cursor_free(scan);
    return false;
}

static expr_t *parse_bound_expression(expr_parse_state_t *p)
{
    string_view_t view;
    if (!scan_bound_expression(p->cursor, &view)) {
        set_error(p, "expected complete bound expression");
        return NULL;
    }
    string_t *text = string_from_view(&view);
    expr_bindings_t *bindings = NULL;
    expr_t *result = text ? expr_from_text(text, &bindings) : NULL;
    string_free(text);
    if (bindings) {
        p->has_symbolic_derivative |= bindings->has_symbolic_derivative;
        p->has_symbolic_integral |= bindings->has_symbolic_integral;
        for (size_t i = 0u; result && p->syms && i < bindings->count; ++i) {
            expr_binding_entry_t *entry = &bindings->entries[i];
            expr_t *outer = lookup_symbol_text_normalised(p->syms, entry->name);
            if (!outer) {
                if (symtab_add_borrowed_text(p->syms, entry->name, entry->expr) != 0) {
                    expr_free(result);
                    result = NULL;
                }
            } else if (outer->ops == entry->expr->ops && num_is_nan(entry->expr->c)) {
                /* Unset copied symbols refer to the enclosing symbol; supplied inner values retain their scope. */
                expr_t *updated = expr_substitute(result, entry->expr, outer);
                expr_free(result);
                result = updated;
            }
        }
    }
    expr_bindings_free(bindings);
    if (!result)
        set_error(p, "invalid bound expression");
    return result;
}

static expr_t *parse_atom_body(expr_parse_state_t *p, bool allow_ascii_rational_literal)
{
    NUM_SCOPE(scope);
    size_t pos = expr_parse_pos(p);
    string_view_t text = expr_parse_text(p);
    uint32_t cp = 0;
    size_t cp_len = 0u;
    unsigned char b = 0u;

    if (p->error || expr_parse_at_end(p)) {
        set_error(p, "unexpected end of expression");
        return NULL;
    }
    expr_parse_peek_ascii(p, &b);
    expr_parse_peek_value(p, &cp, &cp_len);

    if (b == '{' && p->syntax == EXPR_PARSE_EXPRESSION_SYNTAX)
        return parse_bound_expression(p);

    int root_index = expr_parse_read_root_index(p->cursor);
    if (root_index >= 2) {
        expr_t *argument = expr_parse_consume_char(p, '(')
            ? parse_enclosed_addexpr(p, ')', "expected ')' after indexed radical")
            : parse_atom(p, false);
        if (!argument)
            return NULL;
        if (root_index == 2)
            return apply_unary_preserving_constexpr(&ops_sqrt, argument, expr_sqrt);
        if (root_index == 3)
            return apply_unary_preserving_constexpr(&ops_cubrt, argument, expr_cubrt);
        return apply_binary_preserving_constexpr(&ops_root, argument, expr_const_long(root_index), expr_root);
    }

    indexed_bessel_call_t bessel;
    if (scan_indexed_bessel_call(text, pos, p->syntax, &bessel)) {
        expr_t *order = string_view_is_empty(bessel.order) ? expr_const_long(bessel.numeric_order)
                         : parse_expression_view(bessel.order, p->syms, "Bessel order", p->report_errors);
        if (!order)
            return NULL;
        expr_parse_set_pos(p, bessel.paren + 1u);
        expr_t *argument = parse_enclosed_addexpr(p, ')', "expected ')' after Bessel argument");
        if (!argument) {
            expr_free(order);
            return NULL;
        }
        return apply_binary_preserving_constexpr(bessel.ops, order, argument, bessel.construct);
    }

    /* Parenthesised sub-expression */
    if (expr_parse_consume_char(p, '(')) {
        return parse_enclosed_addexpr(p, ')', "expected ')'");
    }

    /* Absolute-value bars: |expr| */
    if (expr_parse_consume_char(p, '|')) {
        expr_t *inner = parse_enclosed_addexpr(p, '|', "expected '|'");
        if (!inner)
            return NULL;
        return apply_unary_preserving_constexpr(&ops_abs, inner, expr_abs);
    }

    /* Mathematical floor/ceiling brackets: ⌊expr⌋ and ⌈expr⌉ */
    if (cp_len > 0 && (cp == 0x230A || cp == 0x2308)) {
        const uint32_t closing = (cp == 0x230A) ? 0x230B : 0x2309;
        const char *errmsg = (cp == 0x230A) ? "expected '⌋'" : "expected '⌉'";
        expr_t *inner;
        expr_t *result;
        uint32_t close_cp = 0;
        size_t close_len = 0u;

        expr_parse_skip(p, cp_len);
        inner = parse_addexpr(p);
        if (!inner)
            return NULL;
        expr_parse_skip_spaces(p);

        if (!expr_parse_peek_value(p, &close_cp, &close_len) || close_cp != closing) {
            expr_free(inner);
            set_error(p, errmsg);
            return NULL;
        }
        expr_parse_skip(p, close_len);

        result = (cp == 0x230A) ? apply_unary_preserving_constexpr(&ops_floor, inner, expr_floor)
                                : apply_unary_preserving_constexpr(&ops_ceil, inner, expr_ceil);
        return result;
    }

    if ((cp_len > 0 && cp == INTEGRAL_SIGN_CODEPOINT) || integral_ascii_standin_starts_view(text, pos)) {
        return parse_integral_atom(p);
    }
    if ((cp_len > 0u && cp == 0x03A3u) ||
        (cp_len > 0u && cp == 0x03A0u && expr_parse_view_peek_ascii(text, pos + cp_len, &b) && b == '_') ||
        finite_operator_ascii_standin_starts_view(text, pos, NULL))
        return parse_finite_operator_atom(p, cp_len > 0u && (cp == 0x03A3u || cp == 0x03A0u));

    /* Numeric atom (integer/decimal/rational, optionally with trailing i) */
    if (isdigit(b) || b == '.' || scan_unicode_fraction_len_view(text, pos) > 0u ||
        scan_special_number_literal_len_view(text, pos) > 0u) {
        size_t len = scan_number_atom_len_view(text, pos);
        size_t special_len = scan_special_number_literal_len_view(text, pos);
        size_t decimal_len = expr_parse_scan_decimal_len(text, pos);
        string_view_t literal_view;
        number_t value;
        expr_t *node;
        char *literal_text;

        if (len == 0u)
            len = special_len;
        /* In Function syntax, the dot before a named/grouped factor is multiplication,
         * not a decimal point belonging to the preceding coefficient or power. */
        unsigned char last = 0u, next = 0u;
        if (p->syntax == EXPR_PARSE_FUNCTION_SYNTAX && decimal_len > 1u && len >= decimal_len &&
            expr_parse_view_peek_ascii(text, pos + decimal_len - 1u, &last) && last == '.' &&
            expr_parse_view_peek_ascii(text, pos + decimal_len, &next) &&
            (isalpha(next) || next == '_' || next == '@' || next == '(')) {
            len = --decimal_len;
        }
        if (!allow_ascii_rational_literal && decimal_len > 0u && len > decimal_len &&
            expr_parse_view_peek_ascii(text, pos + decimal_len, &b) && b == '/')
            len = decimal_len;
        literal_view = string_view_slice(text, pos, len);
        if (len == 0 || !parse_number_view(literal_view, &value)) {
            set_error(p, "expected numeric literal");
            return NULL;
        }
        expr_parse_skip(p, len);
        node = expr_new_const(value);
        if (special_len > 0u &&
            expr_parse_view_starts_with_text(string_view_slice(text, pos, special_len), "nan", true)) {
            literal_text = (char *)fs_xmalloc(4u);
            memcpy(literal_text, "NAN", 4u);
        } else if (decimal_len > 0u &&
                   (len == decimal_len ||
                    (len == decimal_len + 1u && expr_parse_view_peek_ascii(text, pos + decimal_len, &b) &&
                     (b == 'i' || b == 'I')))) {
            string_t *literal = string_from_view(&literal_view);

            literal_text = literal ? strdup(string_c_str(literal)) : NULL;
            string_free(literal);
            if (!literal_text) {
                expr_free(node);
                num_destroy(&value);
                set_error(p, "could not preserve numeric literal");
                return NULL;
            }
        } else if (num_is_exact(value)) {
            string_t *exact_text = num_to_string(value);

            literal_text = exact_text ? strdup(string_c_str(exact_text)) : NULL;
            string_free(exact_text);
            if (!literal_text) {
                literal_text = (char *)fs_xmalloc(4u);
                memcpy(literal_text, "NAN", 4u);
            }
        } else {
            string_t *literal = string_from_view(&literal_view);

            if (!literal) {
                expr_free(node);
                num_destroy(&value);
                set_error(p, "could not preserve numeric literal");
                return NULL;
            }
            literal_text = strdup(string_c_str(literal));
            string_free(literal);
            if (!literal_text) {
                expr_free(node);
                num_destroy(&value);
                set_error(p, "out of memory");
                return NULL;
            }
        }
        node->binding_expr = expr_binding_expr_new_number_text(literal_text);
        free(literal_text);
        return node;
    }

    if (cp_len > 0 && cp == 0x221A) {
        int sup;
        expr_t *arg;
        expr_t *result;

        expr_parse_skip(p, cp_len);
        sup = read_optional_display_exponent(p);

        if (expr_parse_consume_char(p, '('))
            arg = parse_enclosed_addexpr(p, ')', "expected ')' after √ argument");
        else
            arg = parse_atom(p, false);
        if (!arg)
            return NULL;
        result = apply_unary_preserving_constexpr(&ops_sqrt, arg, expr_sqrt);
        return apply_integer_power_if_present(result, sup);
    }

    {
        size_t suffix_start = SIZE_MAX;
        size_t suffix_end = SIZE_MAX;
        size_t paren_pos = SIZE_MAX;
        const func_entry_t *fe = lookup_fixed_func_call_view(text, pos, p->syntax, &paren_pos);
        if (!fe) {
            int derivative = scan_derivative_call_view(text, pos, &suffix_start, &suffix_end, &paren_pos);
            if (derivative < 0) {
                set_error(p, "invalid derivative: use matching positive orders and a parenthesised operand");
                return NULL;
            }
            if (derivative)
                return parse_derivative_atom(p, suffix_start, suffix_end, paren_pos);
        }

        if (fe && paren_pos != SIZE_MAX) {
            size_t after_kw_pos = pos + func_entry_kw_len(fe);
            expr_parse_state_t marker = *p;
            string_view_t symbolic_exp_text = string_view_empty();
            bool inverse_power = false;
            int sup;
            expr_t *symbolic_exponent = NULL;
            unsigned char marker_byte = 0u;

            expr_parse_set_pos(&marker, after_kw_pos);
            sup = read_optional_display_exponent(&marker);
            after_kw_pos = expr_parse_pos(&marker);

            if (sup < 0 && after_kw_pos < paren_pos) {
                if (function_power_marker_is_inverse(string_view_slice(text, after_kw_pos, paren_pos - after_kw_pos))) {
                    inverse_power = true;
                } else if (expr_parse_view_peek_ascii(text, after_kw_pos, &marker_byte) && marker_byte == '^') {
                    symbolic_exp_text = string_view_slice(text, after_kw_pos + 1u, paren_pos - after_kw_pos - 1u);
                }
            }

            expr_parse_set_pos(p, paren_pos + 1u);
            if (fe->kw && strcmp(fe->kw, "integral") == 0 && fe->tfn == build_ascii_integral_expr) {
                expr_t *lower = NULL;
                expr_t *upper = NULL;
                expr_t *display_integrand = NULL;
                expr_t *dummy = NULL;
                expr_t *result;
                number_t minus_one;
                bool indefinite;

                if (!parse_integral_call_args(p, &lower, &upper, &display_integrand, &dummy, &indefinite))
                    return NULL;
                if (!parse_required_char(p, ')', "expected ')' after integral(...)")) {
                    expr_free(dummy);
                    expr_free(display_integrand);
                    expr_free(upper);
                    expr_free(lower);
                    return NULL;
                }
                result = build_ascii_bounded_integral_expr(lower, upper, display_integrand, dummy);
                expr_free(dummy);
                expr_free(display_integrand);
                expr_free(upper);
                expr_free(lower);
                if (!result) {
                    set_error(p, "could not construct integral(...)");
                    return NULL;
                }
                if (p->syntax == EXPR_PARSE_FUNCTION_SYNTAX && !preserve_calculus_operations) {
                    result = evaluate_function_integral(p, result, indefinite);
                    p->has_symbolic_integral = true;
                }
                if (!string_view_is_empty(symbolic_exp_text)) {
                    symbolic_exponent =
                        parse_expression_view(symbolic_exp_text, p->syms, "expr_from_string", p->report_errors);
                    if (!symbolic_exponent) {
                        expr_free(result);
                        return NULL;
                    }
                    return apply_binary_preserving_constexpr(&ops_pow, result, symbolic_exponent, expr_pow_xp);
                }
                if (inverse_power) {
                    minus_one = num_create_from_long(-1);
                    return apply_pow_const_preserving_constexpr(result, &minus_one);
                }
                return apply_integer_power_if_present(result, sup);
            } else if (fe->arity == UINT_MAX && fe->vfn) {
                expr_t **arguments = NULL;
                size_t argument_count = 0u;
                expr_t *result;
                number_t minus_one;
                bool inverse_applied = false;

                const bool binds_index = fe->vfn == expr_finite_sum_from_args || fe->vfn == expr_finite_product_from_args;
                const bool inverse_laplace = fe->vfn == expr_inverse_laplace_from_args;
                const bool fourier_transform = fe->vfn == expr_fourier_from_args || fe->vfn == expr_inverse_fourier_from_args;
                const bool inverse_transform = inverse_laplace || fe->vfn == expr_inverse_fourier_from_args;
                const bool convolution = fe->vfn == expr_convolution_from_args ||
                                         fe->vfn == expr_causal_convolution_from_args;
                const bool integral_transform = fe->vfn == expr_laplace_from_args || inverse_laplace || fourier_transform;
                unsigned char opening = '(';
                expr_parse_view_peek_ascii(text, paren_pos, &opening);
                const char closing = integral_transform && opening == '{' ? '}' : ')';
                expr_prime_shorthand_t shorthand;
                expr_prime_shorthand_t *outer_shorthand = p->prime_shorthand;

                symtab_init(&shorthand.functions);
                shorthand.argument = integral_transform && !inverse_transform
                                         ? new_transform_prime_argument(p) : NULL;
                if (integral_transform || convolution) {
                    ++p->transform_depth;
                    p->prime_shorthand = inverse_transform ? NULL : &shorthand;
                }
                bool parsed = binds_index ? parse_finite_operator_args(p, &arguments, &argument_count)
                                          : parse_variadic_args(p, &arguments, &argument_count);
                if (integral_transform || convolution) {
                    --p->transform_depth;
                    p->prime_shorthand = outer_shorthand;
                    if (parsed && !resolve_transform_prime_shorthand(p, &shorthand, arguments, argument_count)) {
                        for (size_t i = 0u; i < argument_count; ++i)
                            expr_free(arguments[i]);
                        free(arguments);
                        parsed = false;
                    }
                }
                expr_free(shorthand.argument);
                symtab_free(&shorthand.functions);
                if (!parsed)
                    return NULL;
                if (!parse_required_char(p, closing, closing == '}' ? "expected '}' after transform"
                                                                    : "expected ')' after variadic function")) {
                    for (size_t i = 0u; i < argument_count; ++i)
                        expr_free(arguments[i]);
                    free(arguments);
                    return NULL;
                }
                if (inverse_power && function_supports_inverse_power_notation(fe)) {
                    if (argument_count != 1) {
                        for (size_t i = 0; i < argument_count; ++i) expr_free(arguments[i]);
                        free(arguments);
                        set_error(p, "specify which argument the inverse recovers");
                        return NULL;
                    }
                    expr_retain(arguments[0]);
                    result = apply_unary_preserving_constexpr(fe->ops->direct_inverse, arguments[0],
                                                               fe->ops->inverse_unary);
                    inverse_applied = true;
                } else result = fe->vfn(argument_count, arguments);
                if (!inverse_applied && !preserve_sampled_call(result, fe, arguments, argument_count)) {
                    expr_free(result);
                    result = NULL;
                }
                if (result && fe->vfn == parse_derivative_function && argument_count == 3u &&
                    p->syntax == EXPR_PARSE_FUNCTION_SYNTAX && !preserve_calculus_operations &&
                    expr_is_var(arguments[1]) &&
                    !(expr_is_formal_derivative(result) && expr_is_arbitrary_function(result->a)) &&
                    !expr_is_one_sided_log(arguments[0]) &&
                    !(expr_is_var(arguments[0]) && !expr_struct_eq(arguments[0], arguments[1]))) {
                    expr_t *value = expr_clone(expr_is_formal_derivative(result) ? result->a : result);

                    for (size_t i = 0u; value && i < expr_formal_derivative_order(result); ++i) {
                        expr_t *next = expr_create_deriv(value, expr_formal_derivative_wrt_at(result, i));

                        expr_free(value);
                        value = next;
                    }
                    expr_free(result);
                    result = value;
                }
                if (result && fe->vfn == parse_derivative_function)
                    p->has_symbolic_derivative = true;
                if (integral_transform) {
                    p->has_symbolic_integral = true;
                    if (result && result->b->b->a->name) {
                        string_t *name = string_new_with(result->b->b->a->name);
                        expr_t *bound = name ? lookup_symbol_text_normalised(p->syms, name) : NULL;
                        if (bound && expr_is_var(bound)) {
                            /* Inferred targets must share the surrounding derivative's free symbol identity. */
                            expr_free(result->b->b->a);
                            result->b->b->a = expr_clone(bound);
                        } else if (bound) {
                            number_t value = expr_eval(bound);
                            expr_set_val(result->b->b->a, value);
                            num_destroy(&value);
                        } else if (name) {
                            symtab_add_borrowed_text(p->syms, name, result->b->b->a);
                        }
                        string_free(name);
                    }
                }
                for (size_t i = 0u; i < argument_count; ++i)
                    expr_free(arguments[i]);
                free(arguments);
                if (!result) {
                    const char *message = "invalid generalised hypergeometric parameters";

                    if (fe->vfn == expr_finite_sum_from_args)
                        message = "invalid finite summation";
                    else if (fe->vfn == parse_derivative_function)
                        message = "Derivative requires (function, order) or "
                                  "(expression, coordinate, non-negative integer order)";
                    else if (fourier_transform)
                        message = "Fourier requires one unambiguous source variable and a distinct target "
                                  "that does not capture an operand parameter";
                    else if (inverse_laplace)
                        message = "InverseLaplace requires one source variable (or an explicit source), and a distinct target";
                    else if (integral_transform)
                        message = "Laplace requires one source variable (or an explicit source), and a distinct target";
                    else if (fe->vfn == expr_finite_product_from_args)
                        message = "invalid finite product";
                    else if (fe->vfn == expr_clausen_args)
                        message = "clausen accepts (angle) or (order, angle)";
                    else if (fe->vfn == expr_zeta_from_args || fe->vfn == expr_zetap_from_args)
                        message = "zeta accepts one or two arguments";
                    set_error(p, message);
                    return NULL;
                }
                if (!string_view_is_empty(symbolic_exp_text)) {
                    symbolic_exponent =
                        parse_expression_view(symbolic_exp_text, p->syms, "expr_from_string", p->report_errors);
                    if (!symbolic_exponent) {
                        expr_free(result);
                        return NULL;
                    }
                    return apply_binary_preserving_constexpr(&ops_pow, result, symbolic_exponent, expr_pow_xp);
                }
                if (inverse_power && !inverse_applied) {
                    minus_one = num_create_from_long(-1);
                    return apply_pow_const_preserving_constexpr(result, &minus_one);
                }
                return apply_integer_power_if_present(result, sup);
            } else if (fe->arity == 2u) {
                expr_t *a = NULL;
                expr_t *b = NULL;
                expr_t *result;
                number_t minus_one;

                if (!parse_two_args(p, &a, &b))
                    return NULL;
                if (!parse_required_char(p, ')', "expected ')' after binary function")) {
                    expr_free(a);
                    expr_free(b);
                    return NULL;
                }
                if (inverse_power && fe->ops && (fe->ops->inverse_binary[0] || fe->ops->inverse_binary[1])) {
                    expr_free(a); expr_free(b);
                    set_error(p, "specify which argument the inverse recovers");
                    return NULL;
                }
                result = fe->ops ? apply_binary_preserving_constexpr(fe->ops, a, b, fe->bfn) : fe->bfn(a, b);
                if (!fe->ops) {
                    expr_free(a);
                    expr_free(b);
                }
                if (!string_view_is_empty(symbolic_exp_text)) {
                    symbolic_exponent =
                        parse_expression_view(symbolic_exp_text, p->syms, "expr_from_string", p->report_errors);
                    if (!symbolic_exponent) {
                        expr_free(result);
                        return NULL;
                    }
                    return apply_binary_preserving_constexpr(&ops_pow, result, symbolic_exponent, expr_pow_xp);
                }
                if (inverse_power) {
                    minus_one = num_create_from_long(-1);
                    return apply_pow_const_preserving_constexpr(result, &minus_one);
                }
                return apply_integer_power_if_present(result, sup);
            } else if (fe->arity == 3u) {
                expr_t *a = NULL;
                expr_t *b = NULL;
                expr_t *c = NULL;
                expr_t *result;
                number_t minus_one;

                if (!parse_three_args(p, &a, &b, &c))
                    return NULL;
                if (!parse_required_char(p, ')', "expected ')' after ternary function")) {
                    expr_free(a);
                    expr_free(b);
                    expr_free(c);
                    return NULL;
                }
                result = fe->tfn(a, b, c);
                expr_t *arguments[] = {a, b, c};
                if (!preserve_sampled_call(result, fe, arguments, 3)) {
                    expr_free(result);
                    result = NULL;
                }
                expr_free(a);
                expr_free(b);
                expr_free(c);
                if (!result) {
                    set_error(p, "could not construct ternary function");
                    return NULL;
                }
                if (!string_view_is_empty(symbolic_exp_text)) {
                    symbolic_exponent =
                        parse_expression_view(symbolic_exp_text, p->syms, "expr_from_string", p->report_errors);
                    if (!symbolic_exponent) {
                        expr_free(result);
                        return NULL;
                    }
                    return apply_binary_preserving_constexpr(&ops_pow, result, symbolic_exponent, expr_pow_xp);
                }
                if (inverse_power) {
                    minus_one = num_create_from_long(-1);
                    return apply_pow_const_preserving_constexpr(result, &minus_one);
                }
                return apply_integer_power_if_present(result, sup);
            } else if (fe->arity == 6u) {
                expr_t *a = NULL;
                expr_t *b = NULL;
                expr_t *c = NULL;
                expr_t *d = NULL;
                expr_t *e = NULL;
                expr_t *f = NULL;
                expr_t *result;
                number_t minus_one;

                if (!parse_six_args(p, &a, &b, &c, &d, &e, &f))
                    return NULL;
                if (!parse_required_char(p, ')', "expected ')' after six-argument function")) {
                    expr_free(f);
                    expr_free(e);
                    expr_free(d);
                    expr_free(c);
                    expr_free(b);
                    expr_free(a);
                    return NULL;
                }
                result = fe->sfn(a, b, c, d, e, f);
                expr_t *arguments[] = {a, b, c, d, e, f};
                if (!preserve_sampled_call(result, fe, arguments, 6)) {
                    expr_free(result);
                    result = NULL;
                }
                expr_free(f);
                expr_free(e);
                expr_free(d);
                expr_free(c);
                expr_free(b);
                expr_free(a);
                if (!result) {
                    set_error(p, "could not construct six-argument function");
                    return NULL;
                }
                if (!string_view_is_empty(symbolic_exp_text)) {
                    symbolic_exponent =
                        parse_expression_view(symbolic_exp_text, p->syms, "expr_from_string", p->report_errors);
                    if (!symbolic_exponent) {
                        expr_free(result);
                        return NULL;
                    }
                    return apply_binary_preserving_constexpr(&ops_pow, result, symbolic_exponent, expr_pow_xp);
                }
                if (inverse_power) {
                    minus_one = num_create_from_long(-1);
                    return apply_pow_const_preserving_constexpr(result, &minus_one);
                }
                return apply_integer_power_if_present(result, sup);
            } else {
                unsigned char delimiter = 0u;
                expr_parse_view_peek_ascii(text, paren_pos, &delimiter);
                bool absolute_argument = delimiter == '|';
                expr_t *arg = parse_enclosed_addexpr(p, absolute_argument ? '|' : ')',
                                                    absolute_argument ? "expected '|' after function argument"
                                                                      : "expected ')' after function argument");
                expr_t *result;
                bool inverse_applied = false;
                number_t minus_one;

                if (!arg)
                    return NULL;
                if (absolute_argument)
                    arg = apply_unary_preserving_constexpr(&ops_abs, arg, expr_abs);
                if (inverse_power && !function_supports_inverse_power_notation(fe)) {
                    expr_free(arg);
                    set_error(p, "unsupported inverse-function notation");
                    return NULL;
                }
                if (inverse_power && function_supports_inverse_power_notation(fe) && fe->ops &&
                    fe->ops->inverse_unary) {
                    result = apply_unary_preserving_constexpr(fe->ops->direct_inverse, arg, fe->ops->inverse_unary);
                    inverse_applied = true;
                } else if ((fe->ops == &ops_factors && !preserve_notation_operations) ||
                           fe->ops == &ops_arbitrary_function) {
                    result = fe->ufn(arg);
                    expr_t *arguments[] = {arg};
                    if (!preserve_sampled_call(result, fe, arguments, 1)) {
                        expr_free(result);
                        result = NULL;
                    }
                    expr_free(arg);
                } else {
                    result = apply_unary_preserving_constexpr(fe->ops, arg, fe->ufn);
                }
                if (!string_view_is_empty(symbolic_exp_text)) {
                    symbolic_exponent =
                        parse_expression_view(symbolic_exp_text, p->syms, "expr_from_string", p->report_errors);
                    if (!symbolic_exponent) {
                        expr_free(result);
                        return NULL;
                    }
                    return apply_binary_preserving_constexpr(&ops_pow, result, symbolic_exponent, expr_pow_xp);
                }
                if (inverse_power && !inverse_applied) {
                    minus_one = num_create_from_long(-1);
                    return apply_pow_const_preserving_constexpr(result, &minus_one);
                }
                return apply_integer_power_if_present(result, sup);
            }
        }
    }

    {
        unsigned int order = 0u;
        size_t paren_pos = SIZE_MAX;

        if (scan_polygamma_symbol_call_view(text, pos, &order, &paren_pos)) {
            expr_t *arg;
            expr_t *result;

            expr_parse_set_pos(p, paren_pos + 1u);
            arg = parse_enclosed_addexpr(p, ')', "expected ')' after polygamma argument");
            if (!arg)
                return NULL;
            result = expr_polygamma(order, arg);
            expr_free(arg);
            return result;
        }

        if (scan_legendre_chi_symbol_call_view(text, pos, &order, &paren_pos)) {
            expr_t *arg;
            expr_t *result;

            expr_parse_set_pos(p, paren_pos + 1u);
            arg = parse_enclosed_addexpr(p, ')', "expected ')' after Legendre chi argument");
            if (!arg)
                return NULL;
            result = expr_legendre_chi(order, arg);
            expr_free(arg);
            return result;
        }
    }

    {
        expr_t *function_call = parse_unregistered_function_call(p);

        if (function_call || p->error)
            return function_call;
    }

    /* Simple name (single Unicode letter + subscript digits) or [bracketed name] */
    string_t *name = read_name_for_syntax_cursor(p->cursor, p->syntax);
    if (!name) {
        set_error(p, "expected expression");
        return NULL;
    }

    expr_t *sym = lookup_symbol_text_normalised(p->syms, name);
    if (!sym) {
        number_t value;

        if (expr_get_default_constant_num_text(name, &value)) {
            string_t *canonical = expr_default_constant_canonical_name_text(name);
            expr_t *constant = expr_new_named_const_text(value, canonical ? canonical : name);

            num_destroy(&value);
            string_free(canonical);
            string_free(name);
            return constant;
        }
        if (!p->error) {
            p->error = 1;
            if (p->errmsg)
                string_append_format(p->errmsg, "unknown symbol '%S'", name);
        }
        string_free(name);
        return NULL;
    }
    expr_retain(sym); /* give caller an owning reference */
    string_free(name);
    return sym;
}

/* ------------------------------------------------------------------ */
/* Power parser                                                         */
/* ------------------------------------------------------------------ */

/* A nested atom's delimiters belong to that atom, not to an enclosing modulus. */
static expr_t *parse_atom(expr_parse_state_t *p, bool allow_ascii_rational_literal)
{
    bool outer_absolute_value_body = p->absolute_value_body;
    p->absolute_value_body = false;
    expr_t *atom = parse_atom_body(p, allow_ascii_rational_literal);
    p->absolute_value_body = outer_absolute_value_body;
    return atom;
}

static expr_t *parse_power_operand_mode(expr_parse_state_t *p, bool allow_ascii_rational_literal)
{
    expr_t *base = parse_atom(p, allow_ascii_rational_literal);
    if (!base)
        return NULL;

    /* Symbolic indices are native expression nodes, not typesetting fragments. */
    if (expr_symbol_name(base) && expr_parse_consume_char(p, '_')) {
        const char *name = expr_symbol_name(base);
        expr_t *index = expr_parse_consume_char(p, '(')
                            ? parse_enclosed_addexpr(p, ')', "expected ')' after symbolic index")
                            : parse_atom(p, false);
        expr_t *indexed = name && index ? expr_new_indexed_symbol(name, index) : NULL;
        expr_free(index);
        expr_free(base);
        base = indexed;
        if (!base) {
            set_error(p, "symbolic index requires a named symbol and an index");
            return NULL;
        }
    }

    unsigned char postfix_next = 0u;
    while (!(expr_parse_view_peek_ascii(expr_parse_text(p), expr_parse_pos(p) + 1u, &postfix_next) &&
             postfix_next == '=') && expr_parse_consume_char(p, '!')) {
        base = apply_factorial_postfix(base);
        if (!base)
            return NULL;
    }

    return base;
}

static expr_t *parse_power_operand(expr_parse_state_t *p)
{
    return parse_power_operand_mode(p, true);
}

/* Recognise the common unparenthesised root shorthand ^1/n without changing the meaning of general a^m/n. */
static bool power_exponent_starts_with_unit_fraction(const expr_parse_state_t *p)
{
    string_view_t text = expr_parse_text(p);
    size_t pos = expr_parse_pos(p);
    unsigned char c = 0u;

    if (expr_parse_view_peek_ascii(text, pos, &c) && (c == '+' || c == '-'))
        ++pos;
    if (!expr_parse_view_peek_ascii(text, pos, &c) || c != '1')
        return false;
    if (!expr_parse_view_peek_ascii(text, pos + 1u, &c) || c != '/')
        return false;
    return expr_parse_view_peek_ascii(text, pos + 2u, &c) && isdigit(c);
}

static expr_t *parse_power(expr_parse_state_t *p)
{
    NUM_SCOPE(scope);
    if (p->error)
        return NULL;

    expr_t *base = parse_power_operand(p);
    if (!base)
        return NULL;

    for (;;) {
        expr_t *result = NULL;

        /* Unicode superscript exponent: x² */
        int sup = read_superscript_cursor(p->cursor);
        if (sup >= 0) {
            base = apply_integer_power_if_present(base, sup);
            if (!base)
                return NULL;
            continue;
        }

        /* Caret exponent: chained powers are left-associative in expr syntax:
         * a^x^2 means (a^x)^2. Use explicit parentheses for powers inside
         * the exponent: a^(x^2). */
        if (!expr_parse_consume_char(p, '^'))
            break;

        expr_t *exponent = NULL;

        expr_parse_skip_spaces(p);

        if (expr_parse_consume_char(p, '*')) {
            base = apply_unary_preserving_constexpr(&ops_conj, base, expr_conj);
            if (!base)
                return NULL;
            continue;
        }

        if (expr_parse_consume_char(p, '(')) {
            exponent = parse_enclosed_addexpr(p, ')', "expected ')' after exponent");
        } else {
            exponent = parse_signed_power_operand_mode(p, power_exponent_starts_with_unit_fraction(p));
        }

        if (!exponent) {
            expr_free(base);
            set_error(p, "expected exponent after '^'");
            return NULL;
        }

        if (expr_is_unnamed_const(exponent) && !expr_has_sampled_call(exponent) && num_is_real(exponent->c) &&
            (!exponent->binding_expr || !node_has_preserved_constexpr(base))) {
            result = apply_pow_const_preserving_constexpr(base, &exponent->c);
            expr_free(exponent);
        } else {
            result = apply_binary_preserving_constexpr(&ops_pow, base, exponent, expr_pow_xp);
        }
        if (!result)
            return result;
        base = result;
    }

    return base;
}

/* ------------------------------------------------------------------ */
/* Signed factor (unary minus)                                         */
/* ------------------------------------------------------------------ */

static expr_t *parse_signed_power(expr_parse_state_t *p)
{
    int negate = 0;
    expr_t *inner;

    if (p->error)
        return NULL;

    for (;;) {
        unsigned char c = 0u;

        if (!expr_parse_peek_ascii(p, &c) || (c != '-' && c != '+'))
            break;
        if (c == '-')
            negate = !negate;
        expr_parse_skip(p, 1u);
        expr_parse_skip_spaces(p);
    }

    inner = parse_power(p);
    if (!inner)
        return NULL;
    return negate ? apply_unary_preserving_constexpr(&ops_neg, inner, expr_neg) : inner;
}

static expr_t *parse_signed_power_operand_mode(expr_parse_state_t *p, bool allow_ascii_rational_literal)
{
    int negate = 0;
    expr_t *inner;

    if (p->error)
        return NULL;

    for (;;) {
        unsigned char c = 0u;

        if (!expr_parse_peek_ascii(p, &c) || (c != '-' && c != '+'))
            break;
        if (c == '-')
            negate = !negate;
        expr_parse_skip(p, 1u);
        expr_parse_skip_spaces(p);
    }

    inner = parse_power_operand_mode(p, allow_ascii_rational_literal);
    if (!inner)
        return NULL;
    return negate ? apply_unary_preserving_constexpr(&ops_neg, inner, expr_neg) : inner;
}

static expr_t *parse_signed_power_operand(expr_parse_state_t *p)
{
    return parse_signed_power_operand_mode(p, true);
}

/* ------------------------------------------------------------------ */
/* Multiplication / division (implicit, '*', '.', '·', '/')            */
/* ------------------------------------------------------------------ */

/* Recognise the complete condition introducer, not ordinary names containing "where". */
static bool parse_where_start(expr_parse_state_t *p, bool consume)
{
    string_cursor_t *scan = string_cursor_clone(p->cursor);
    if (!scan)
        return false;
    string_cursor_skip_spaces(scan);
    const char *word = "where";
    bool found = true;
    for (size_t i = 0u; word[i]; ++i)
        found = found && expr_parse_cursor_consume_char(scan, word[i]);
    string_cursor_skip_spaces(scan);
    found = found && expr_parse_cursor_consume_char(scan, '(');
    if (found && consume)
        string_cursor_seek(p->cursor, string_cursor_position(scan));
    string_cursor_free(scan);
    return found;
}

static bool parse_condition_char(expr_parse_state_t *p, char expected, const char *message)
{
    expr_parse_skip_spaces(p);
    return parse_required_char(p, expected, message);
}

static bool condition_prefix(expr_parse_state_t *p, const char *prefix)
{
    string_cursor_t *scan = string_cursor_clone(p->cursor);
    if (!scan)
        return false;
    bool found = true;
    for (const char *c = prefix; *c && found; ++c)
        found = expr_parse_cursor_consume_char(scan, *c);
    string_cursor_free(scan);
    return found;
}

static bool condition_rune(expr_parse_state_t *p, uint32_t expected)
{
    expr_parse_skip_spaces(p);
    uint32_t cp = 0u;
    size_t width = 0u;
    if (!expr_parse_peek_value(p, &cp, &width) || cp != expected)
        return false;
    expr_parse_skip(p, width);
    return true;
}

static bool condition_ordering(expr_parse_state_t *p, bool *reverse, bool *inclusive)
{
    expr_parse_skip_spaces(p);
    uint32_t cp = 0u;
    size_t width = 0u;
    if (!expr_parse_peek_value(p, &cp, &width) ||
        (cp != '<' && cp != '>' && cp != 0x2264u && cp != 0x2265u))
        return false;
    expr_parse_skip(p, width);
    *reverse = cp == '<' || cp == 0x2264u;
    *inclusive = cp == 0x2264u || cp == 0x2265u;
    if (!*inclusive)
        *inclusive = expr_parse_cursor_consume_char(p->cursor, '=');
    return true;
}

static expr_t *parse_where_clause(expr_parse_state_t *p, expr_t *body)
{
    if (!parse_where_start(p, true))
        return body;
    expr_t *out = expr_alloc(&ops_real_domain);
    out->a = body;
    expr_t **tail = &out->b;
    for (;;) {
        expr_parse_skip_spaces(p);
        bool integer_condition = condition_prefix(p, "nonnegative_integer(");
        bool real_condition = condition_prefix(p, "real_parameter(");
        bool membership = !integer_condition && !real_condition && !condition_prefix(p, "Re(");
        const char *prefix = integer_condition ? "nonnegative_integer(" : real_condition ? "real_parameter(" : "Re(";
        bool prefix_ok = true;
        for (const char *c = prefix; !membership && *c && prefix_ok; ++c)
            prefix_ok = parse_condition_char(p, *c, "expected Re(...), nonnegative_integer(...) or real_parameter(...)");
        if (!prefix_ok)
            break;
        expr_parse_skip_spaces(p);
        expr_t *value = parse_addexpr(p);
        expr_t *limit = NULL;
        if (!value || (!membership && !parse_condition_char(p, ')', "expected ')' after condition argument"))) {
            expr_free(value);
            break;
        }
        expr_parse_skip_spaces(p);
        bool nonzero = membership && (condition_rune(p, 0x2260u) ||
                                     (condition_prefix(p, "!=") && condition_rune(p, '!') && condition_rune(p, '=')));
        bool reverse = false, inclusive = false;
        bool ordered = membership && !nonzero && condition_ordering(p, &reverse, &inclusive);
        if (ordered) {
            expr_parse_skip_spaces(p);
            expr_t *right = parse_addexpr(p);
            expr_t *comparison = right ? expr_real_comparison(reverse ? right : value, reverse ? value : right,
                                                              inclusive) : NULL;
            expr_free(right);
            expr_free(value);
            value = comparison;
            limit = comparison ? expr_const_zero() : NULL;
        } else if (nonzero) {
            expr_parse_skip_spaces(p);
            expr_t *right = parse_addexpr(p);
            if (!right) {
                expr_free(value);
                break;
            }
            expr_t *difference;
            if (expr_const_is_zero(right)) {
                difference = value;
                expr_retain(difference);
            } else {
                difference = expr_sub(value, right);
            }
            expr_free(value);
            expr_free(right);
            value = expr_abs(difference);
            expr_free(difference);
            limit = expr_const_zero();
        } else if (membership) {
            bool valid = condition_rune(p, 0x2208u); /* ∈ */
            real_condition = valid && condition_rune(p, 0x211du); /* ℝ */
            integer_condition = valid && !real_condition && condition_rune(p, 0x2124u) &&
                                condition_rune(p, 0x2265u) && condition_rune(p, '0'); /* ℤ≥0 */
            if (!real_condition && !integer_condition) {
                expr_free(value);
                set_error(p, "expected membership in ℝ or ℤ≥0");
                break;
            }
        }
        if (integer_condition || real_condition) {
            expr_t *predicate = expr_alloc(real_condition ? &ops_real_parameter : &ops_nonnegative_integer);
            predicate->a = value;
            value = predicate;
            limit = expr_const_zero();
        } else if (!nonzero && !ordered && parse_condition_char(p, '>', "expected '>' in condition")) {
            expr_parse_skip_spaces(p);
            string_cursor_t *scan = string_cursor_clone(p->cursor);
            bool projection = scan && expr_parse_cursor_consume_char(scan, 'R') &&
                              expr_parse_cursor_consume_char(scan, 'e');
            if (projection) {
                string_cursor_skip_spaces(scan);
                projection = expr_parse_cursor_consume_char(scan, '(');
            }
            if (projection)
                string_cursor_seek(p->cursor, string_cursor_position(scan));
            string_cursor_free(scan);
            expr_parse_skip_spaces(p);
            limit = parse_addexpr(p);
            if (projection && limit) {
                if (parse_condition_char(p, ')', "expected ')' after real bound"))
                    limit = expr_new_unary_internal(&ops_real_bound, limit);
                else {
                    expr_free(limit);
                    limit = NULL;
                }
            }
        }
        if (!limit) {
            expr_free(value);
            break;
        }
        *tail = expr_alloc(&ops_argument_list);
        (*tail)->a = value;
        (*tail)->b = expr_alloc(&ops_argument_list);
        (*tail)->b->a = limit;
        tail = &(*tail)->b->b;
        expr_parse_skip_spaces(p);
        if (expr_parse_cursor_consume_char(p->cursor, ';'))
            continue;
        if (parse_condition_char(p, ')', "expected ')' after conditions"))
            return out;
        break;
    }
    expr_free(out);
    return NULL;
}

static expr_t *parse_mulexpr(expr_parse_state_t *p)
{
    if (p->error)
        return NULL;
    expr_t *lhs = parse_signed_power(p);
    if (!lhs)
        return NULL;

    for (;;) {
        if (expr_parse_at_end(p) || parse_where_start(p, false))
            break;

        /* Explicit middle dot '·' */
        if (at_middle_dot(p)) {
            expr_parse_skip(p, 2u);
            expr_t *rhs = parse_signed_power(p);
            if (!rhs) {
                expr_free(lhs);
                return NULL;
            }
            lhs = apply_binary_preserving_constexpr(&ops_mul, lhs, rhs, expr_mul);
            continue;
        }

        /* Explicit '*', '.', or '/' accepted with or without surrounding
         * spaces, e.g. "x*y", "x.y", "x / y", and "x/y". Peek past spaces
         * before committing so a failed probe leaves the cursor untouched. */
        {
            string_cursor_t *scan = string_cursor_clone(p->cursor);
            expr_parse_state_t probe;
            unsigned char op = 0u;

            if (!scan) {
                expr_free(lhs);
                return NULL;
            }
            string_cursor_skip_spaces(scan);
            probe = *p;
            probe.cursor = scan;
            if (at_middle_dot(&probe)) {
                string_cursor_seek(p->cursor, string_cursor_position(scan));
                string_cursor_free(scan);
                expr_parse_skip(p, 2u);
                expr_parse_skip_spaces(p);
                expr_t *rhs = parse_signed_power(p);
                if (!rhs) {
                    expr_free(lhs);
                    return NULL;
                }
                lhs = apply_binary_preserving_constexpr(&ops_mul, lhs, rhs, expr_mul);
                continue;
            }
            if (string_cursor_peek_ascii(scan, &op) && (op == '*' || op == '.' || op == '/')) {
                string_cursor_seek(p->cursor, string_cursor_position(scan));
                string_cursor_free(scan);
                expr_parse_skip(p, 1u);
                expr_parse_skip_spaces(p);
                expr_t *rhs = parse_signed_power(p);
                if (!rhs) {
                    expr_free(lhs);
                    return NULL;
                }
                lhs = (op == '/') ? apply_binary_preserving_constexpr(&ops_div, lhs, rhs, expr_div)
                                  : apply_binary_preserving_constexpr(&ops_mul, lhs, rhs, expr_mul);
                continue;
            }
            string_cursor_free(scan);
        }

        /* Function syntax reserves juxtaposition for calls and requires an explicit multiplication operator. */
        if (p->syntax == EXPR_PARSE_FUNCTION_SYNTAX)
            break;

        /* Expression-syntax implicit multiplication: whitespace may separate adjacent factors. */
        {
            string_cursor_t *scan = string_cursor_clone(p->cursor);
            expr_parse_state_t probe;

            if (!scan) {
                expr_free(lhs);
                return NULL;
            }
            string_cursor_skip_spaces(scan);
            probe = *p;
            probe.cursor = scan;
            if (can_start_factor(&probe)) {
                string_cursor_seek(p->cursor, string_cursor_position(scan));
                string_cursor_free(scan);
                expr_t *rhs = parse_signed_power(p);
                if (!rhs) {
                    expr_free(lhs);
                    return NULL;
                }
                lhs = apply_binary_preserving_constexpr(&ops_mul, lhs, rhs, expr_mul);
                continue;
            }
            string_cursor_free(scan);
        }

        break;
    }
    return lhs;
}

/* ------------------------------------------------------------------ */
/* Addition / subtraction                                              */
/* ------------------------------------------------------------------ */

static expr_t *parse_addexpr(expr_parse_state_t *p)
{
    if (p->error)
        return NULL;
    expr_t *lhs = parse_mulexpr(p);
    if (!lhs)
        return NULL;

    for (;;) {
        string_cursor_t *scan = string_cursor_clone(p->cursor);
        unsigned char op = 0u;

        if (!scan) {
            expr_free(lhs);
            return NULL;
        }
        string_cursor_skip_spaces(scan);

        if (string_cursor_peek_ascii(scan, &op) && (op == '+' || op == '-')) {
            string_cursor_seek(p->cursor, string_cursor_position(scan));
            string_cursor_free(scan);
            expr_parse_skip(p, 1u);
            expr_parse_skip_spaces(p);
            expr_t *rhs = parse_mulexpr(p);
            if (!rhs) {
                expr_free(lhs);
                return NULL;
            }
            lhs = (op == '+') ? apply_binary_preserving_constexpr(&ops_add, lhs, rhs, expr_add)
                              : apply_binary_preserving_constexpr(&ops_sub, lhs, rhs, expr_sub);
            continue;
        }

        string_cursor_free(scan);
        break;
    }
    return parse_where_clause(p, lhs);
}

/* ------------------------------------------------------------------ */
/* Binding section parser                                               */
/* ------------------------------------------------------------------ */

static void binding_parse_error(string_t *errmsg, const string_t *name, string_view_t value)
{
    const size_t max_value = 160u;
    size_t value_len;
    const char *suffix;
    string_t *display;

    if (!errmsg)
        return;

    string_clear(errmsg);
    value = string_view_trim(value);

    value_len = string_view_length(value);
    suffix = value_len > max_value ? "..." : "";
    if (value_len > max_value)
        value = string_view_slice(value, 0u, max_value);

    display = string_from_view(&value);

    string_append_format(errmsg, "incorrect syntax for %S: %S%s", name, display, suffix);
    string_free(display);
}

/* Parse comma/semicolon-separated "name = value" pairs from [s, end).
 * is_var: 1 → create expr_new_named_var(); 0 → create expr_new_named_const().
 * On success returns 0; on failure writes to errmsg and returns -1. */
static int parse_bindings(string_view_t text, int is_var, symtab_t *syms, string_t *errmsg, expr_parse_syntax_t syntax)
{
    NUM_SCOPE(scope);
    string_cursor_t *cursor;

    if (string_view_is_empty(text))
        return 0;

    cursor = string_cursor_new_view(text);
    if (!cursor) {
        if (errmsg) {
            string_clear(errmsg);
            string_append_cstr(errmsg, "out of memory");
        }
        return -1;
    }

    while (!string_cursor_done(cursor)) {
        /* Skip whitespace and separators between entries. */
        for (;;) {
            string_cursor_skip_spaces(cursor);
            if (expr_parse_cursor_consume_char(cursor, ',') || expr_parse_cursor_consume_char(cursor, ';'))
                continue;
            break;
        }
        if (string_cursor_done(cursor))
            break;

        string_t *name = read_name_for_syntax_cursor(cursor, syntax);
        if (!name) {
            if (errmsg) {
                string_clear(errmsg);
                string_append_cstr(errmsg, "expected name in binding section");
            }
            string_cursor_free(cursor);
            return -1;
        }

        string_cursor_skip_spaces(cursor);
        if (!expr_parse_cursor_consume_char(cursor, '=')) {
            string_free(name);
            if (errmsg) {
                string_clear(errmsg);
                string_append_cstr(errmsg, "expected '=' after name in binding");
            }
            string_cursor_free(cursor);
            return -1;
        }
        string_cursor_skip_spaces(cursor);

        string_view_t value = scan_binding_value(cursor);
        expr_binding_expr_t *binding_expr;
        number_t val;
        expr_t *node;

        {
            string_cursor_t *value_cursor = string_cursor_new_view(value);
            bool is_array = false;

            if (value_cursor) {
                unsigned char first;

                string_cursor_skip_spaces(value_cursor);
                is_array = string_cursor_peek_ascii(value_cursor, &first) && first == '[';
                string_cursor_free(value_cursor);
            }
            binding_expr = is_array ? expr_binding_expr_parse_array_view(value, errmsg)
                                    : expr_binding_expr_parse_view(value, errmsg);
        }
        if (!binding_expr) {
            binding_parse_error(errmsg, name, value);
            string_free(name);
            string_cursor_free(cursor);
            return -1;
        }
        binding_expr = expr_binding_expr_simplify(binding_expr);
        val = expr_binding_expr_eval(binding_expr);

        node = is_var ? expr_new_named_var_text(val, name) : expr_new_named_const_text(val, name);
        num_destroy(&val);
        if (!node) {
            expr_binding_expr_free(binding_expr);
            string_free(name);
            string_cursor_free(cursor);
            return -1;
        }
        node->binding_expr = binding_expr;

        /* expr_new_named_* calls expr_normalise_name, which may transform the name
         * (e.g. "@pi" → "π").  Use the normalised form as the lookup key so it
         * matches what the expression text will contain after its own read_any_name. */
        string_t *key = expr_node_name_as_text(node, name);

        /* Detect name clashes — same name used twice, or once as a variable
         * and once as a named constant. */
        if (!key || symtab_has_text(syms, key)) {
            if (errmsg) {
                string_clear(errmsg);
                string_append_format(errmsg, "duplicate name '%S' in binding section", key);
            }
            expr_free(node);
            string_free(key);
            string_free(name);
            string_cursor_free(cursor);
            return -1;
        }

        symtab_add_text(syms, key, node);
        string_free(key);
        string_free(name);
    }
    string_cursor_free(cursor);
    return 0;
}

static bool expr_series_lookup_binding(void *context, const char *name, number_t *value_out)
{
    const symtab_t *symbols = context;
    string_t *key;
    expr_t *symbol;

    if (!symbols || !name || !value_out)
        return false;
    key = string_new_with(name);
    if (!key)
        return false;
    symbol = symtab_lookup_text(symbols, key);
    string_free(key);
    if (!symbol)
        return false;
    *value_out = expr_eval(symbol);
    return true;
}

/* ------------------------------------------------------------------ */
/* Pure-constant format: { name = val }                                 */
/* ------------------------------------------------------------------ */

static expr_t *parse_pure_const(string_view_t text, string_t *errmsg, expr_parse_syntax_t syntax)
{
    NUM_SCOPE(scope);
    string_cursor_t *cursor;

    if (string_view_is_empty(text))
        return NULL;

    cursor = string_cursor_new_view(text);
    if (!cursor)
        return NULL;

    string_cursor_skip_spaces(cursor);

    string_t *name = read_name_for_syntax_cursor(cursor, syntax);

    string_cursor_skip_spaces(cursor);
    if (!expr_parse_cursor_consume_char(cursor, '=')) {
        string_free(name);
        string_cursor_free(cursor);
        if (errmsg) {
            string_clear(errmsg);
            string_append_cstr(errmsg, "expected '=' in constant format");
        }
        return NULL;
    }
    string_cursor_skip_spaces(cursor);

    expr_binding_expr_t *binding_expr = expr_binding_expr_parse_view(
        string_cursor_view_between(string_cursor_position(cursor), string_cursor_end_position(cursor), cursor), errmsg);
    if (!binding_expr) {
        string_free(name);
        string_cursor_free(cursor);
        return NULL;
    }
    binding_expr = expr_binding_expr_simplify(binding_expr);
    number_t val = expr_binding_expr_eval(binding_expr);

    if (!name) {
        expr_binding_expr_free(binding_expr);
        string_cursor_free(cursor);
        if (errmsg) {
            string_clear(errmsg);
            string_append_cstr(errmsg, "constant name is required in pure-constant format");
        }
        return NULL;
    }
    expr_t *result = expr_new_named_const_text(val, name);
    num_destroy(&val);
    result->binding_expr = binding_expr;
    string_free(name);
    string_cursor_free(cursor);
    return result;
}

static int has_top_level_equals(string_view_t text)
{
    int depth = 0;
    bool finite_operator_index = false;
    string_cursor_t *cursor;
    unsigned char c;

    if (string_view_is_empty(text))
        return 0;

    cursor = string_cursor_new_view(text);
    if (!cursor)
        return 0;

    while (!string_cursor_done(cursor)) {
        size_t pos = string_cursor_position(cursor);

        if (depth == 0 && finite_operator_ascii_standin_starts_view(text, pos, NULL)) {
            finite_operator_index = true;
            string_cursor_skip(cursor, 3u);
            continue;
        }
        if (string_cursor_peek_ascii(cursor, &c)) {
            if (c == '(' || c == '[') {
                depth++;
                string_cursor_skip(cursor, 1u);
                continue;
            }
            if (c == ')' || c == ']') {
                depth--;
                string_cursor_skip(cursor, 1u);
                continue;
            }
            if (depth == 0 && c == '=') {
                if (finite_operator_index) {
                    finite_operator_index = false;
                    string_cursor_skip(cursor, 1u);
                    continue;
                }
                string_cursor_free(cursor);
                return 1;
            }
            string_cursor_skip(cursor, 1u);
            continue;
        }

        if (string_cursor_next(cursor) != 0)
            break;
    }

    string_cursor_free(cursor);
    return 0;
}

static int collect_implicit_symbols(string_view_t text, symtab_t *syms, expr_parse_syntax_t syntax)
{
    NUM_SCOPE(scope);
    string_cursor_t *cursor;

    if (string_view_is_empty(text))
        return 0;

    cursor = string_cursor_new_view(text);
    if (!cursor)
        return -1;

    while (!string_cursor_done(cursor)) {
        size_t pos = string_cursor_position(cursor);
        size_t special_len = scan_special_number_literal_len_view(text, pos);

        if (parse_distribution_qualification(cursor))
            continue;
        string_view_t bound;
        if (syntax == EXPR_PARSE_EXPRESSION_SYNTAX && scan_bound_expression(cursor, &bound)) {
            /* Transform shorthand also uses braces; its free symbols still belong to this scope. */
            if (has_top_level_equals(string_view_slice(bound, 1u, string_view_length(bound) - 2u)))
                continue;
            string_cursor_seek(cursor, pos);
        }

        indexed_bessel_call_t bessel;
        if (scan_indexed_bessel_call(text, pos, syntax, &bessel)) {
            if (!string_view_is_empty(bessel.order) && collect_implicit_symbols(bessel.order, syms, syntax) < 0) {
                string_cursor_free(cursor);
                return -1;
            }
            string_cursor_seek(cursor, bessel.paren + 1u);
            continue;
        }

        if (special_len > 0u) {
            string_cursor_skip(cursor, special_len);
            continue;
        }

        {
            size_t function_paren_pos = SIZE_MAX;
            size_t derivative_paren_pos = SIZE_MAX;
            size_t legendre_paren_pos = SIZE_MAX;
            size_t suffix_start = SIZE_MAX;
            size_t suffix_end = SIZE_MAX;
            const func_entry_t *fe = lookup_fixed_func_call_view(text, pos, syntax, &function_paren_pos);
            unsigned int order = 0u;

            if (scan_derivative_call_view(text, pos, &suffix_start, &suffix_end, &derivative_paren_pos) &&
                derivative_paren_pos != SIZE_MAX) {
                string_cursor_skip(cursor, derivative_paren_pos - pos);
                continue;
            }
            if (fe && function_paren_pos != SIZE_MAX) {
                string_cursor_skip(cursor, func_entry_kw_len(fe));
                continue;
            }
            if (scan_legendre_chi_symbol_call_view(text, pos, &order, &legendre_paren_pos) &&
                legendre_paren_pos != SIZE_MAX) {
                string_cursor_skip(cursor, legendre_paren_pos - pos + 1u);
                continue;
            }
        }

        if (syntax == EXPR_PARSE_FUNCTION_SYNTAX || syntax == EXPR_PARSE_DIFFERENTIAL_SYNTAX ||
            preserve_notation_operations) {
            string_cursor_t *scan = string_cursor_clone(cursor);
            string_t *function_name = scan ? read_name_for_syntax_cursor(scan, syntax) : NULL;

            if (function_name) {
                size_t after_name = string_cursor_position(scan);

                string_cursor_skip_spaces(scan);
                if (expr_parse_cursor_consume_char(scan, '(') &&
                    (syntax == EXPR_PARSE_FUNCTION_SYNTAX ||
                     (preserve_notation_operations &&
                      expr_notation_quantum_function(string_c_str(function_name), NULL) != TeX_NODE_COUNT) ||
                     (syntax == EXPR_PARSE_DIFFERENTIAL_SYNTAX && !symtab_has_text(syms, function_name)))) {
                    string_cursor_seek(cursor, after_name);
                    string_free(function_name);
                    string_cursor_free(scan);
                    continue;
                }
            }
            string_free(function_name);
            string_cursor_free(scan);
        }

        string_t *name = read_name_for_syntax_cursor(cursor, syntax);
        expr_t *node;
        int is_const;
        number_t value;
        string_t *canonical_text = NULL;
        string_t *key = NULL;

        if (!name) {
            if (string_cursor_next(cursor) != 0)
                string_cursor_skip(cursor, 1u);
            continue;
        }

        is_const = expr_is_default_constant_name_text(name);
        if (expr_get_default_constant_num_text(name, &value)) {
            canonical_text = expr_default_constant_canonical_name_text(name);
            node = expr_new_named_const_text(value, canonical_text);
            node->binding_expr = expr_binding_expr_parse_view(string_view_all(name), NULL);
        } else {
            node = is_const ? expr_new_named_const_text(NUM_NAN, name) : expr_new_named_var_text(NUM_NAN, name);
            canonical_text = string_clone(name);
        }

        key = expr_normalise_name_text(canonical_text);
        if (!key)
            key = string_clone(canonical_text);
        if (!key) {
            string_free(canonical_text);
            expr_free(node);
            string_free(name);
            string_cursor_free(cursor);
            return -1;
        }

        if (symtab_has_text(syms, key)) {
            string_free(key);
            string_free(canonical_text);
            expr_free(node);
            string_free(name);
            continue;
        }

        symtab_add_text(syms, key, node);
        string_free(key);
        string_free(canonical_text);
        string_free(name);
    }

    string_cursor_free(cursor);
    return 0;
}

static void symtab_discard_storage(symtab_t *t)
{
    symtab_free(t);
}

static expr_bindings_t *merge_symbolic_integral_bindings(expr_bindings_t *bindings,
                                                         expr_bindings_t *symbolic_integral_bindings)
{
    expr_bindings_t *merged;

    if (!symbolic_integral_bindings)
        return bindings;

    merged = expr_bindings_merge_internal(bindings, symbolic_integral_bindings);
    expr_bindings_free(symbolic_integral_bindings);
    expr_bindings_free(bindings);
    return merged;
}

static expr_t *restore_calculus_bindings(expr_t *result, const symtab_t *symbols)
{
    expr_bindings_t *bindings = symbols ? expr_bindings_from_expr_internal(result) : NULL;

    /* Integration introduces fresh free coordinates and constants. Reattach their authored values,
     * leaving local dummy variables untouched and retaining the generated constant's declaration. */
    for (size_t i = 0u; i < expr_bindings_count(bindings); ++i) {
        expr_t *symbol = expr_bindings_expr_at(bindings, i);
        const string_t *name = expr_bindings_name_text_at(bindings, i);
        expr_t *source = lookup_symbol_text_normalised(symbols, name);
        expr_t *replacement;
        expr_t *needle;
        expr_t *updated;
        number_t value;

        if (!source || source == symbol)
            continue;
        replacement = expr_clone(symbol);
        if (!replacement)
            continue;
        value = expr_get_val(source);
        expr_set_val(replacement, value);
        num_destroy(&value);
        expr_binding_expr_free(replacement->binding_expr);
        replacement->binding_expr = expr_binding_expr_clone(source->binding_expr);
        /* Earlier substitutions may have cloned named constants, so match by name, not node address. */
        needle = expr_new_named_var(NUM_NAN, expr_symbol_name(symbol));
        updated = needle ? expr_substitute(result, needle, replacement) : NULL;
        expr_free(needle);
        expr_free(replacement);
        if (updated) {
            expr_free(result);
            result = updated;
        }
    }
    expr_bindings_free(bindings);
    return result;
}

static expr_t *parse_expression_view_with_metadata(string_view_t text, symtab_t *syms, const char *context_label,
                                                   int report_errors, expr_parse_syntax_t syntax,
                                                   bool preserve_formal_derivatives,
                                                   bool *has_symbolic_derivative_out, bool *has_symbolic_integral_out,
                                                   expr_bindings_t **symbolic_integral_bindings_out)
{
    expr_parse_state_t ps;
    expr_t *result;
    expr_t *out = NULL;

    if (has_symbolic_derivative_out)
        *has_symbolic_derivative_out = false;
    if (has_symbolic_integral_out)
        *has_symbolic_integral_out = false;
    if (symbolic_integral_bindings_out)
        *symbolic_integral_bindings_out = NULL;
    text = string_view_trim(text);
    if (string_view_is_empty(text))
        return NULL;

    if (expr_parse_state_init(&ps, text, syms, syntax) != 0)
        return NULL;
    ps.report_errors = report_errors != 0;
    ps.preserve_formal_derivatives = preserve_formal_derivatives;

    expr_sampling_frame_t local_samples = {0};
    bool own_samples = sampling_frame == NULL;
    if (own_samples)
        sampling_frame = &local_samples;
    size_t sampling_start = sampling_frame->position;

    result = parse_addexpr(&ps);
    if (result && !ps.error && syntax == EXPR_PARSE_EXPRESSION_SYNTAX && ps.symbolic_functions.count > 0) {
        /* One bounded second pass resolves forward references such as
         * f(0) - s*Laplace(f(t),t,s), without redefining ordinary a(t+1)
         * juxtaposition when no symbolic function has been declared by syntax. */
        expr_free(result);
        string_cursor_seek(ps.cursor, 0u);
        ps.has_symbolic_derivative = false;
        ps.has_symbolic_integral = false;
        symtab_free(&ps.symbolic_integral_variables);
        symtab_init(&ps.symbolic_integral_variables);
        sampling_frame->position = sampling_start;
        result = parse_addexpr(&ps);
    }
    if (result && !ps.error) {
        expr_parse_skip_spaces(&ps);
        if (expr_parse_at_end(&ps)) {
            out = result;
            result = NULL;
            goto done;
        }
        expr_free(result);
        result = NULL;
        set_error(&ps, "trailing input");
    } else if (result) {
        expr_free(result);
        result = NULL;
    }

    (void)context_label;
    if (ps.error && report_errors)
        fprintf(stderr, "parse error: %s\n", string_c_str(ps.errmsg));

done:
    if (out && ps.has_symbolic_integral)
        out = restore_calculus_bindings(out, syms);
    if (out && has_symbolic_derivative_out)
        *has_symbolic_derivative_out = ps.has_symbolic_derivative;
    if (out && has_symbolic_integral_out)
        *has_symbolic_integral_out = ps.has_symbolic_integral;
    if (out && symbolic_integral_bindings_out)
        *symbolic_integral_bindings_out = symtab_build_bindings(&ps.symbolic_integral_variables);
    expr_parse_state_dispose(&ps);
    if (own_samples) {
        sampling_frame = NULL;
        sampling_frame_clear(&local_samples);
    }
    return out;
}

static expr_t *parse_expression_view(string_view_t text, symtab_t *syms, const char *context_label, int report_errors)
{
    return parse_expression_view_with_metadata(text, syms, context_label, report_errors, EXPR_PARSE_EXPRESSION_SYNTAX,
                                               false, NULL, NULL, NULL);
}

/* ------------------------------------------------------------------ */
/* Public entry point                                                   */
/* ------------------------------------------------------------------ */

static expr_t *simplify_parsed_result(expr_t *result)
{
    expr_t *simplified;

    if (!result)
        return NULL;

    simplified = expr_simplify(result);
    if (!simplified)
        return result;

    expr_free(result);
    return simplified;
}

static string_view_t view_rtrim_ascii(string_view_t text)
{
    size_t len = string_view_length(text);
    unsigned char c;

    while (len > 0u && expr_parse_view_peek_ascii(text, len - 1u, &c) && isspace(c))
        len--;

    return string_view_slice(text, 0u, len);
}

static void print_syntax_error_view(string_view_t text)
{
    string_view_t body = string_view_trim(text);
    size_t len = string_view_length(body);
    string_t *display;

    if (len > 0u) {
        unsigned char c;
        if (expr_parse_view_peek_ascii(body, len - 1u, &c) && c == '}')
            body = view_rtrim_ascii(string_view_slice(body, 0u, len - 1u));
    }

    display = string_from_view(&body);
    fprintf(stderr, "syntax error: %s\n", display ? string_c_str(display) : "");
    string_free(display);
}

static size_t find_binding_semicolon(string_view_t text)
{
    string_cursor_t *cursor = string_cursor_new_view(text);
    unsigned char c;

    if (!cursor)
        return SIZE_MAX;

    while (!string_cursor_done(cursor)) {
        if (string_cursor_peek_ascii(cursor, &c)) {
            if (c == ';') {
                size_t pos = string_cursor_position(cursor);
                string_cursor_free(cursor);
                return pos;
            }
            string_cursor_skip(cursor, 1u);
            continue;
        }

        if (string_cursor_next(cursor) != 0)
            break;
    }

    string_cursor_free(cursor);
    return SIZE_MAX;
}

/* Conditions follow bindings at the top level; semicolons within values are not separators. */
static bool starts_membership_condition(string_view_t text)
{
    int depth = 0;
    for (size_t pos = 0u; pos < string_view_length(text);) {
        uint32_t cp = 0u;
        size_t width = 0u;
        if (!expr_parse_view_peek_value(text, pos, &cp, &width) || !width)
            return false;
        if (!depth && (cp == '=' || cp == ';'))
            return false;
        if (!depth && (cp == 0x2208u || cp == 0x2260u || cp == '!' || cp == ':' ||
                       cp == '<' || cp == '>' || cp == 0x2264u || cp == 0x2265u))
            return true;
        if (cp == '(' || cp == '[')
            ++depth;
        else if (cp == ')' || cp == ']')
            --depth;
        pos += width;
    }
    return false;
}

static size_t find_binding_conditions(string_view_t text, size_t *bindings_end)
{
    string_cursor_t *cursor = string_cursor_new_view(text);
    size_t separator = 0u;
    int depth = 0;
    bool candidate = true;
    size_t found = SIZE_MAX;
    if (!cursor)
        return found;
    while (!string_cursor_done(cursor)) {
        if (candidate) {
            string_cursor_skip_spaces(cursor);
            size_t pos = string_cursor_position(cursor);
            string_view_t rest = string_view_slice(text, pos, string_view_length(text) - pos);
            if (expr_parse_view_starts_with_text(rest, "Re(", false) ||
                expr_parse_view_starts_with_text(rest, "nonnegative_integer(", false) ||
                expr_parse_view_starts_with_text(rest, "real_parameter(", false) ||
                starts_membership_condition(rest)) {
                found = pos;
                *bindings_end = separator;
                break;
            }
            candidate = false;
        }
        unsigned char c = 0u;
        if (string_cursor_peek_ascii(cursor, &c)) {
            if (c == '(' || c == '[')
                ++depth;
            else if (c == ')' || c == ']')
                --depth;
            else if (c == ';' && depth == 0) {
                separator = string_cursor_position(cursor);
                candidate = true;
            }
        }
        string_cursor_next(cursor);
    }
    string_cursor_free(cursor);
    return found;
}

static expr_t *expr_from_string_view_impl(string_view_t source, expr_bindings_t **bindings_out,
                                          string_t **series_TeX_out, bool *domain_specialised_out,
                                          expr_parse_syntax_t syntax)
{
    expr_bindings_t *bindings = NULL;
    string_view_t text;
    string_cursor_t *cursor;
    string_cursor_t *scan_cursor;
    size_t body_start;
    size_t pipe_pos = SIZE_MAX;
    size_t close_pos = SIZE_MAX;
    int depth = 0;
    int brace_depth = 0;
    bool binding_started = false;
    unsigned char c;
    bool has_symbolic_derivative = false;
    bool has_symbolic_integral = false;
    expr_bindings_t *symbolic_integral_bindings = NULL;

    if (bindings_out)
        *bindings_out = NULL;
    if (domain_specialised_out)
        *domain_specialised_out = false;
    if (string_view_is_empty(source))
        return NULL;

    text = string_view_trim(source);
    cursor = string_cursor_new_view(text);
    if (!cursor)
        return NULL;
    string_cursor_skip_spaces(cursor);

    if (!expr_parse_cursor_consume_char(cursor, '{')) {
        fprintf(stderr, "expected '{'\n");
        string_cursor_free(cursor);
        return NULL;
    }

    string_cursor_skip_spaces(cursor);
    body_start = string_cursor_position(cursor);

    /* Track nested names, parentheses and transform braces when finding the outer binding envelope. */
    scan_cursor = string_cursor_clone(cursor);
    if (!scan_cursor) {
        string_cursor_free(cursor);
        return NULL;
    }
    while (!string_cursor_done(scan_cursor)) {
        if (string_cursor_peek_ascii(scan_cursor, &c)) {
            if (pipe_pos != SIZE_MAX && brace_depth == 0 && c == '}') {
                close_pos = string_cursor_position(scan_cursor);
                break;
            }
            if (c == '(' || c == '[' || c == '{') {
                depth++;
                if (c == '{')
                    ++brace_depth;
                string_cursor_skip(scan_cursor, 1u);
                continue;
            }
            if (c == ')' || c == ']' || (c == '}' && depth > 0)) {
                depth--;
                if (c == '}')
                    --brace_depth;
                string_cursor_skip(scan_cursor, 1u);
                continue;
            }
            if (depth == 0) {
                if (c == '|' && !binding_started) {
                    pipe_pos = string_cursor_position(scan_cursor);
                    string_cursor_skip(scan_cursor, 1u);
                    /* Once an assignment starts, absolute-value bars in its values or conditions
                     * cannot replace the envelope separator. Earlier bars may belong to the body. */
                    string_cursor_t *assignment = string_cursor_clone(scan_cursor);
                    if (assignment) {
                        string_cursor_skip_spaces(assignment);
                        binding_started = expr_parse_cursor_consume_char(assignment, ';');
                        if (!binding_started) {
                            string_t *name = read_name_for_syntax_cursor(assignment, syntax);
                            string_cursor_skip_spaces(assignment);
                            binding_started = name && expr_parse_cursor_consume_char(assignment, '=');
                            string_free(name);
                        }
                        string_cursor_free(assignment);
                    }
                    continue;
                }
                if (c == '}') {
                    close_pos = string_cursor_position(scan_cursor);
                    break;
                }
            }
            string_cursor_skip(scan_cursor, 1u);
            continue;
        }

        if (string_cursor_next(scan_cursor) != 0)
            break;
    }

    if (close_pos == SIZE_MAX) {
        if (depth != 0) {
            print_syntax_error_view(
                string_cursor_view_between(body_start, string_cursor_position(scan_cursor), scan_cursor));
            string_cursor_free(scan_cursor);
            string_cursor_free(cursor);
            return NULL;
        }
        fprintf(stderr, "expected '}'\n");
        string_cursor_free(scan_cursor);
        string_cursor_free(cursor);
        return NULL;
    }
    string_cursor_free(scan_cursor);
    string_cursor_free(cursor);

    string_t *errmsg = string_new();
    if (!errmsg)
        return NULL;

    if (pipe_pos != SIZE_MAX &&
        !has_top_level_equals(string_view_slice(text, pipe_pos + 1u, close_pos - pipe_pos - 1u)))
        pipe_pos = SIZE_MAX;

    /* ---- No bindings: either { expr } or legacy { name = val } ---- */
    if (pipe_pos == SIZE_MAX) {
        string_view_t content = view_rtrim_ascii(string_view_slice(text, body_start, close_pos - body_start));
        string_t *expanded_content = NULL;
        int content_has_top_level_equals;
        symtab_t syms;

        content_has_top_level_equals = has_top_level_equals(content);
        expanded_content = expr_expand_series_text(content, series_TeX_out, NULL, NULL, domain_specialised_out, NULL);
        if (!expanded_content) {
            string_free(errmsg);
            return NULL;
        }
        content = string_view_all(expanded_content);
        size_t sampling_start = sampling_frame ? sampling_frame->position : 0;

        expr_t *result =
            parse_expression_view_with_metadata(content, NULL, "expr_from_string", 0, syntax, false,
                                                &has_symbolic_derivative, &has_symbolic_integral,
                                                &symbolic_integral_bindings);

        if (result) {
            if (bindings_out) {
                symtab_init(&syms);
                if (has_symbolic_integral)
                    *bindings_out = expr_bindings_from_expr_internal(result);
                else if (collect_implicit_symbols(content, &syms, syntax) == 0 && syms.count > 0)
                    *bindings_out = symtab_build_bindings_for_expr(&syms, result);
                else
                    *bindings_out = single_binding_from_node(result);
                symtab_free(&syms);
                *bindings_out = merge_symbolic_integral_bindings(*bindings_out, symbolic_integral_bindings);
                symbolic_integral_bindings = NULL;
            }
            if (bindings_out && *bindings_out)
                (*bindings_out)->has_symbolic_derivative = has_symbolic_derivative;
            if (bindings_out && *bindings_out)
                (*bindings_out)->has_symbolic_integral = has_symbolic_integral;
            string_free(expanded_content);
            string_free(errmsg);
            expr_bindings_free(symbolic_integral_bindings);
            return result;
        }

        if (!content_has_top_level_equals) {
            symtab_init(&syms);
            if (collect_implicit_symbols(content, &syms, syntax) == 0 && syms.count > 0) {
                if (sampling_frame)
                    sampling_frame->position = sampling_start;
                result = parse_expression_view_with_metadata(content, &syms, "expr_from_string", 1, syntax, false,
                                                             &has_symbolic_derivative, &has_symbolic_integral,
                                                             &symbolic_integral_bindings);
            }
            if (result && bindings_out) {
                bindings = has_symbolic_integral ? expr_bindings_from_expr_internal(result)
                                                 : symtab_build_bindings_for_expr(&syms, result);
                bindings = merge_symbolic_integral_bindings(bindings, symbolic_integral_bindings);
                symbolic_integral_bindings = NULL;
            }
            if (bindings)
                bindings->has_symbolic_derivative = has_symbolic_derivative;
            if (bindings)
                bindings->has_symbolic_integral = has_symbolic_integral;
            if (result && bindings_out)
                symtab_discard_storage(&syms);
            else
                symtab_free(&syms);
            if (result) {
                if (bindings_out)
                    *bindings_out = bindings;
                string_free(expanded_content);
                string_free(errmsg);
                expr_bindings_free(symbolic_integral_bindings);
                return result;
            }

            string_free(expanded_content);
            string_free(errmsg);
            expr_bindings_free(symbolic_integral_bindings);
            return NULL;
        }

        string_clear(errmsg);
        if (sampling_frame)
            sampling_frame->position = sampling_start;
        result = parse_pure_const(content, errmsg, syntax);
        if (!result)
            fprintf(stderr, "%s\n", string_c_str(errmsg));
        else {
            if (bindings_out)
                *bindings_out = single_binding_from_node(result);
        }
        string_free(expanded_content);
        string_free(errmsg);
        return result;
    }

    /* ---- Expression with bindings: { expr | vars; consts } ---- */
    string_view_t expr_view = view_rtrim_ascii(string_view_slice(text, body_start, pipe_pos - body_start));
    string_view_t bind_view = string_view_slice(text, pipe_pos + 1u, close_pos - pipe_pos - 1u);
    string_t *expanded_expr = NULL;
    size_t bindings_end = 0u;
    size_t condition_pos = find_binding_conditions(bind_view, &bindings_end);
    string_view_t conditions = string_view_slice(bind_view, 0u, 0u);
    if (condition_pos != SIZE_MAX) {
        conditions = string_view_slice(bind_view, condition_pos, string_view_length(bind_view) - condition_pos);
        bind_view = string_view_slice(bind_view, 0u, bindings_end);
    }
    size_t semi_pos = find_binding_semicolon(bind_view);

    symtab_t syms;
    symtab_init(&syms);

    string_view_t var_bindings = semi_pos != SIZE_MAX ? string_view_slice(bind_view, 0u, semi_pos) : bind_view;

    if (parse_bindings(var_bindings, 1, &syms, errmsg, syntax) < 0) {
        symtab_free(&syms);
        fprintf(stderr, "%s\n", string_c_str(errmsg));
        string_free(expanded_expr);
        string_free(errmsg);
        return NULL;
    }
    if (semi_pos != SIZE_MAX) {
        if (parse_bindings(string_view_slice(bind_view, semi_pos + 1u, string_view_length(bind_view) - semi_pos - 1u),
                           0, &syms, errmsg, syntax) < 0) {
            symtab_free(&syms);
            fprintf(stderr, "%s\n", string_c_str(errmsg));
            string_free(expanded_expr);
            string_free(errmsg);
            return NULL;
        }
    }

    string_t *qualified_body = string_from_view(&expr_view);
    string_t *condition_text = string_from_view(&conditions);
    if (!qualified_body || !condition_text || !expr_distribution_restore(&qualified_body, &condition_text)) {
        symtab_free(&syms);
        string_free(qualified_body);
        string_free(condition_text);
        string_free(errmsg);
        fprintf(stderr, "distribution qualification requires one explicitly grouped occurrence\n");
        return NULL;
    }
    expanded_expr = expr_expand_series_text(string_view_all(qualified_body), series_TeX_out,
                                            expr_series_lookup_binding, &syms, domain_specialised_out, NULL);
    string_free(qualified_body);
    if (!expanded_expr) {
        symtab_free(&syms);
        string_free(condition_text);
        string_free(errmsg);
        return NULL;
    }
    expr_view = string_view_all(expanded_expr);

    if (condition_pos != SIZE_MAX) {
        if (string_byte_length(condition_text)) {
            string_append_cstr(expanded_expr, " where (");
            string_append_cstr(expanded_expr, string_c_str(condition_text));
            string_append_cstr(expanded_expr, ")");
        }
        expr_view = string_view_all(expanded_expr);
    }
    string_free(condition_text);

    if (collect_implicit_symbols(expr_view, &syms, syntax) < 0) {
        symtab_free(&syms);
        fprintf(stderr, "out of memory\n");
        string_free(expanded_expr);
        string_free(errmsg);
        return NULL;
    }

    expr_t *result =
        parse_expression_view_with_metadata(expr_view, &syms, "expr_from_string", 1, syntax, false,
                                            &has_symbolic_derivative, &has_symbolic_integral,
                                            &symbolic_integral_bindings);
    if (result && bindings_out) {
        bindings = has_symbolic_integral ? expr_bindings_from_expr_internal(result)
                                         : symtab_build_bindings_for_expr(&syms, result);
        bindings = merge_symbolic_integral_bindings(bindings, symbolic_integral_bindings);
        symbolic_integral_bindings = NULL;
    }
    if (bindings)
        bindings->has_symbolic_derivative = has_symbolic_derivative;
    if (bindings)
        bindings->has_symbolic_integral = has_symbolic_integral;

    if (result && bindings_out) {
        symtab_discard_storage(&syms);
    } else {
        symtab_free(&syms);
    }
    if (result && bindings_out)
        *bindings_out = bindings;
    expr_bindings_free(symbolic_integral_bindings);
    string_free(expanded_expr);
    string_free(errmsg);
    return result;
}

static expr_t *expr_from_text_unscoped(const string_t *text, expr_bindings_t **bnd_out, string_t **series_TeX_out,
                                       bool *domain_specialised_out, expr_parse_syntax_t syntax)
{
    string_view_t source;
    string_cursor_t *cursor;
    string_t *wrapped;
    expr_t *result;
    unsigned char first = 0u;

    if (series_TeX_out)
        *series_TeX_out = NULL;
    if (domain_specialised_out)
        *domain_specialised_out = false;
    if (!text) {
        if (bnd_out)
            *bnd_out = NULL;
        return NULL;
    }

    source = string_view_trim(string_view_all(text));
    cursor = string_cursor_new_view(source);
    if (!cursor)
        return NULL;
    string_cursor_skip_spaces(cursor);
    if (string_cursor_peek_ascii(cursor, &first) && first == '{') {
        string_cursor_free(cursor);
        return expr_from_string_view_impl(source, bnd_out, series_TeX_out, domain_specialised_out, syntax);
    }
    string_cursor_free(cursor);

    wrapped = string_new_with("{ ");
    if (!wrapped || string_append_string(wrapped, text) != 0 || string_append_cstr(wrapped, " }") != 0) {
        string_free(wrapped);
        if (bnd_out)
            *bnd_out = NULL;
        return NULL;
    }

    result =
        expr_from_string_view_impl(string_view_all(wrapped), bnd_out, series_TeX_out, domain_specialised_out, syntax);
    string_free(wrapped);
    return result;
}

static expr_t *expr_from_text_internal(const string_t *text, expr_bindings_t **bindings, string_t **series_TeX_out,
                                      bool *domain_specialised_out, expr_parse_syntax_t syntax)
{
    expr_sampling_frame_t samples = {0};
    expr_sampling_frame_t *previous = sampling_frame;
    sampling_frame = &samples;
    expr_t *result = expr_from_text_unscoped(text, bindings, series_TeX_out, domain_specialised_out, syntax);
    sampling_frame = previous;
    sampling_frame_clear(&samples);
    return result;
}

expr_t *expr_from_text(const string_t *text, expr_bindings_t **bnd_out)
{
    return expr_from_text_internal(text, bnd_out, NULL, NULL, EXPR_PARSE_EXPRESSION_SYNTAX);
}

/* Report sampled constants to a binding parser without retaining the observer beyond this call. */
expr_t *expr_from_text_with_sampling_internal(const string_t *text, expr_bindings_t **bindings, bool *sampled_out)
{
    bool sampled = false;
    bool *previous = sampling_observer;
    sampling_observer = &sampled;
    expr_t *result = expr_from_text(text, bindings);
    sampling_observer = previous;
    if (previous && sampled)
        *previous = true;
    if (sampled_out)
        *sampled_out = sampled;
    return result;
}

/* Infer differential-equation value bindings without mistaking undeclared function names for scalar parameters. */
expr_t *expr_from_differential_text_internal(const string_t *text, expr_bindings_t **bindings)
{
    return expr_from_text_internal(text, bindings, NULL, NULL, EXPR_PARSE_DIFFERENTIAL_SYNTAX);
}

/* Parse a Function-style expression body from string text. */
expr_t *expr_from_function_body_text(const string_t *text, expr_bindings_t **bnd_out)
{
    return expr_from_text_internal(text, bnd_out, NULL, NULL, EXPR_PARSE_FUNCTION_SYNTAX);
}

/* Parse a Function-style expression body from a C string. */
expr_t *expr_from_function_body(const char *source, expr_bindings_t **bnd_out)
{
    string_t *text;
    expr_t *result;

    if (!source) {
        if (bnd_out)
            *bnd_out = NULL;
        return NULL;
    }
    text = string_new_with(source);
    if (!text) {
        if (bnd_out)
            *bnd_out = NULL;
        return NULL;
    }
    result = expr_from_function_body_text(text, bnd_out);
    string_free(text);
    return result;
}

/* Borrow the common order and endpoint of a Riemann/Hurwitz zeta difference. */
bool expr_series_zeta_difference_parts(const expr_t *result, const expr_t **parameter_out,
                                              const expr_t **endpoint_out)
{
    const expr_t *left = NULL;
    const expr_t *right = NULL;
    bool subtract = false;

    if (!result || !parameter_out || !endpoint_out ||
        !expr_match_add_sub_expr(result, &left, &right, &subtract) || !left || !right)
        return false;
    if (!subtract) {
        if (expr_is_neg(right)) {
            right = right->a;
        } else if (expr_is_neg(left)) {
            const expr_t *negative = left->a;

            left = right;
            right = negative;
        } else {
            return false;
        }
    }
    if (!expr_is_op(left, &ops_zeta) || !expr_is_op(right, &ops_zetah) || !left->a || !right->a || !right->b ||
        !expr_struct_eq(left->a, right->a)) {
        return false;
    }
    *parameter_out = left->a;
    *endpoint_out = right->b;
    return true;
}

/* Parse an expression while preserving its native series derivation and specialisation metadata. */
expr_t *expr_from_string_with_derivation_TeX_internal(const char *s, expr_bindings_t **bnd_out,
                                                      string_t **derivation_TeX_out,
                                                      bool *domain_specialised_out)
{
    string_t *text;
    string_t *series_TeX = NULL;
    expr_t *result;

    if (bnd_out)
        *bnd_out = NULL;
    if (derivation_TeX_out)
        *derivation_TeX_out = NULL;
    if (domain_specialised_out)
        *domain_specialised_out = false;
    if (!s)
        return NULL;

    text = string_new_with(s);
    if (!text)
        return NULL;

    result = expr_from_text_internal(text, bnd_out, derivation_TeX_out ? &series_TeX : NULL,
                                     domain_specialised_out, EXPR_PARSE_EXPRESSION_SYNTAX);
    string_free(text);
    if (result && series_TeX && derivation_TeX_out)
        *derivation_TeX_out = expr_series_derivation_TeX(series_TeX, result);
    string_free(series_TeX);
    return result;
}

/* Parse an expression while preserving any native finite-series derivation. */
expr_t *expr_from_string_with_derivation_TeX(const char *s, expr_bindings_t **bnd_out,
                                             string_t **derivation_TeX_out)
{
    return expr_from_string_with_derivation_TeX_internal(s, bnd_out, derivation_TeX_out, NULL);
}

expr_t *expr_from_string(const char *s, expr_bindings_t **bnd_out)
{
    return expr_from_string_with_derivation_TeX(s, bnd_out, NULL);
}

/* Retain the native series notation for source-labelled figures, without a derivation or binding envelope. */
string_t *expr_source_TeX_internal(const char *source)
{
    string_t *text = source ? string_new_with(source) : NULL, *series = NULL;
    expr_t *expression = text ? expr_from_text_internal(text, NULL, &series, NULL, EXPR_PARSE_EXPRESSION_SYNTAX) : NULL;
    char *body = expression && !series ? expr_to_TeX_body(expression) : NULL;
    string_t *result = expression ? (series ? series : body ? string_new_with(body) : NULL) : NULL;
    if (!expression)
        string_free(series);
    free(body);
    expr_free(expression);
    string_free(text);
    return result;
}

/* Retain authored calculus nodes without changing ordinary parser evaluation. */
expr_t *expr_from_text_preserving_calculus_internal(const string_t *text, expr_bindings_t **bnd_out)
{
    bool previous = preserve_calculus_operations;
    expr_t *result;

    preserve_calculus_operations = true;
    result = expr_from_text(text, bnd_out);
    preserve_calculus_operations = previous;
    return result;
}

/* Equation presentation retains undeclared function calls and authored calculus. */
expr_t *expr_from_presentation_text_internal(const string_t *text)
{
    bool previous = preserve_calculus_operations;
    preserve_calculus_operations = true;
    expr_t *result = expr_from_text_internal(text, NULL, NULL, NULL, EXPR_PARSE_DIFFERENTIAL_SYNTAX);
    preserve_calculus_operations = previous;
    return result;
}

/* Parse explicit operator notation while restoring both thread-local parsing modes on every return. */
expr_t *expr_from_notation_text_internal(const string_t *text, bool formal)
{
    bool previous_calculus = preserve_calculus_operations;
    bool previous_notation = preserve_notation_operations;
    preserve_calculus_operations = true;
    preserve_notation_operations = true;
    expr_t *result = expr_from_text_internal(text, NULL, NULL, NULL,
        formal ? EXPR_PARSE_DIFFERENTIAL_SYNTAX : EXPR_PARSE_EXPRESSION_SYNTAX);
    preserve_notation_operations = previous_notation;
    preserve_calculus_operations = previous_calculus;
    return result;
}

/* Adapt native presentation callers to expression's private string-based parser. */
expr_t *expr_from_string_preserving_calculus_internal(const char *source)
{
    string_t *text = source ? string_new_with(source) : NULL;
    expr_t *result = text ? expr_from_text_preserving_calculus_internal(text, NULL) : NULL;
    string_free(text);
    return result;
}

static expr_binding_entry_t *bnd_find_entry_text(expr_bindings_t *bnd, const string_t *name)
{
    string_t *norm;
    string_t *greek_norm = NULL;
    expr_binding_entry_t *entry = NULL;

    if (!bnd || !bnd->index || !name)
        return NULL;

    norm = expr_normalise_binding_name_text(name);
    if (!norm)
        return NULL;

    dictionary_get(bnd->index, &norm, &entry);
    if (!entry) {
        greek_norm = expr_normalise_greek_alias_text(norm);
        if (greek_norm)
            dictionary_get(bnd->index, &greek_norm, &entry);
    }
    string_free(greek_norm);
    string_free(norm);
    return entry;
}

/* Return the parsed binding whose canonical name or Greek alias matches the supplied text. */
expr_t *expr_bindings_get_text(expr_bindings_t *bnd, const string_t *name)
{
    expr_binding_entry_t *entry = bnd_find_entry_text(bnd, name);

    return entry ? entry->expr : NULL;
}

/* Return the parsed binding whose canonical name or Greek alias matches the supplied C string. */
expr_t *expr_bindings_get(expr_bindings_t *bnd, const char *name)
{
    string_t *text;
    expr_t *expr;

    if (!name)
        return NULL;

    text = string_new_with(name);
    if (!text)
        return NULL;

    expr = expr_bindings_get_text(bnd, text);
    string_free(text);
    return expr;
}

size_t expr_bindings_count(const expr_bindings_t *bnd)
{
    return bnd ? bnd->count : 0u;
}

const char *expr_bindings_name_at(const expr_bindings_t *bnd, size_t index)
{
    if (!bnd || index >= bnd->count || !bnd->entries[index].name)
        return NULL;
    return string_c_str(bnd->entries[index].name);
}

const string_t *expr_bindings_name_text_at(const expr_bindings_t *bnd, size_t index)
{
    if (!bnd || index >= bnd->count)
        return NULL;
    return bnd->entries[index].name;
}

expr_t *expr_bindings_expr_at(expr_bindings_t *bnd, size_t index)
{
    if (!bnd || index >= bnd->count)
        return NULL;
    return bnd->entries[index].expr;
}

bool expr_bindings_is_constant_at(const expr_bindings_t *bnd, size_t index)
{
    return bnd && index < bnd->count && bnd->entries[index].is_constant;
}

bool expr_bindings_has_symbolic_derivative(const expr_bindings_t *bnd)
{
    return bnd && bnd->has_symbolic_derivative;
}

bool expr_bindings_has_symbolic_integral(const expr_bindings_t *bnd)
{
    return bnd && bnd->has_symbolic_integral;
}

expr_t *expr_edit_binding(const expr_t *expr, const expr_bindings_t *bindings, const char *name, const char *value_text,
                          expr_bindings_t **bindings_out)
{
    const expr_binding_entry_t *entry = NULL;
    string_t *name_text = NULL;
    const char *value_start = value_text;
    const char *value_end;
    expr_t *value_expr = NULL;
    expr_t *replacement = NULL;
    expr_t *edited = NULL;
    expr_t *simplified = NULL;
    expr_t *canonical = NULL;
    string_t *text = NULL;
    expr_binding_expr_t *authored_binding_expr = NULL;
    number_t value = NUM_NAN;
    bool empty;
    bool array_value = false;

    if (bindings_out)
        *bindings_out = NULL;
    if (!expr || !bindings || !name)
        return NULL;

    name_text = string_new_with(name);
    if (name_text)
        entry = bnd_find_entry_text((expr_bindings_t *)bindings, name_text);
    if (!entry)
        goto cleanup;

    if (!value_start)
        value_start = "";
    while (*value_start && isspace((unsigned char)*value_start))
        value_start++;
    value_end = value_start + strlen(value_start);
    while (value_end > value_start && isspace((unsigned char)value_end[-1]))
        value_end--;
    empty = value_end == value_start;

    if (empty && entry->is_constant) {
        replacement = expr_new_const(NUM_ZERO);
    } else {
        if (!empty) {
            char *value_copy = strndup(value_start, (size_t)(value_end - value_start));
            string_t *value_source;

            if (!value_copy)
                goto cleanup;
            value_source = string_new_with(value_copy);
            if (value_source) {
                string_cursor_t *value_cursor = string_cursor_new(value_source);
                unsigned char first;

                if (value_cursor) {
                    string_cursor_skip_spaces(value_cursor);
                    array_value = string_cursor_peek_ascii(value_cursor, &first) && first == '[';
                    string_cursor_free(value_cursor);
                }
                authored_binding_expr = array_value ? expr_binding_expr_parse_array_view(string_view_all(value_source), NULL)
                                                    : expr_binding_expr_parse_view(string_view_all(value_source), NULL);
                authored_binding_expr = expr_binding_expr_simplify(authored_binding_expr);
            }
            string_free(value_source);
            if (!array_value)
                value_expr = expr_from_string(value_copy, NULL);
            free(value_copy);
            if ((!array_value && !value_expr) || !authored_binding_expr)
                goto cleanup;
            if (value_expr)
                value = expr_eval(value_expr);
        }

        replacement = entry->is_constant ? expr_new_named_const(value, name) : expr_new_named_var(value, name);
        if (!empty)
            num_destroy(&value);
        if (replacement && authored_binding_expr) {
            replacement->binding_expr = expr_binding_expr_clone(authored_binding_expr);
            if (!replacement->binding_expr)
                goto cleanup;
        }
    }
    if (!replacement)
        goto cleanup;

    edited = expr_substitute(expr, entry->expr, replacement);
    if (!edited)
        goto cleanup;
    simplified = expr_simplify(edited);
    if (!simplified)
        simplified = expr_clone(edited);
    if (!simplified)
        goto cleanup;

    text = expr_to_text(simplified, style_EXPRESSION);
    if (!text)
        goto cleanup;
    canonical = expr_from_text(text, bindings_out);
    if (canonical && bindings_out && *bindings_out && authored_binding_expr) {
        expr_t *canonical_binding = expr_bindings_get(*bindings_out, name);

        if (canonical_binding) {
            expr_binding_expr_free(canonical_binding->binding_expr);
            canonical_binding->binding_expr = expr_binding_expr_clone(authored_binding_expr);
        }
    }

cleanup:
    expr_binding_expr_free(authored_binding_expr);
    string_free(name_text);
    string_free(text);
    expr_free(simplified);
    expr_free(edited);
    expr_free(replacement);
    expr_free(value_expr);
    return canonical;
}

void expr_bindings_free(expr_bindings_t *bnd)
{
    if (!bnd)
        return;
    for (size_t i = 0; i < bnd->count; ++i)
        string_free(bnd->entries[i].name);
    for (size_t i = 0; i < bnd->count; ++i)
        expr_free(bnd->entries[i].expr);
    dictionary_destroy(bnd->index);
    free(bnd->entries);
    free(bnd);
}

static expr_t *expr_from_named_string(const char *expr, const char *const *names, expr_t *const *symbols,
                                      size_t nsymbols, bool function_syntax)
{
    string_t *text;
    string_t **name_texts = NULL;
    expr_t *result;

    if (!expr)
        return NULL;

    text = string_new_with(expr);
    if (!text)
        return NULL;

    if (nsymbols > 0u) {
        name_texts = calloc(nsymbols, sizeof(*name_texts));
        if (!name_texts) {
            string_free(text);
            return NULL;
        }
        for (size_t i = 0; i < nsymbols; ++i) {
            if (!names || !names[i])
                continue;
            name_texts[i] = string_new_with(names[i]);
            if (!name_texts[i]) {
                for (size_t j = 0; j < i; ++j)
                    string_free(name_texts[j]);
                free(name_texts);
                string_free(text);
                return NULL;
            }
        }
    }

    result = function_syntax
                 ? expr_from_function_body_text_with_symbols(text, (const string_t *const *)name_texts, symbols, nsymbols)
                 : expr_from_expression_text(text, (const string_t *const *)name_texts, symbols, nsymbols);
    if (name_texts) {
        for (size_t i = 0; i < nsymbols; ++i)
            string_free(name_texts[i]);
        free(name_texts);
    }
    string_free(text);
    return result;
}

static expr_t *expr_from_expression_text_mode(const string_t *expr, const string_t *const *names,
                                              expr_t *const *symbols, size_t nsymbols, bool preserve_formal_derivatives,
                                              bool simplify, bool function_syntax)
{
    symtab_t syms;
    expr_t *result;

    if (!expr)
        return NULL;
    if (nsymbols > 0 && (!names || !symbols)) {
        fprintf(stderr, "expr_from_expression_text: symbol table is incomplete\n");
        return NULL;
    }
    if (nsymbols > (size_t)INT_MAX) {
        fprintf(stderr, "expr_from_expression_text: too many symbols\n");
        return NULL;
    }

    symtab_init(&syms);
    for (size_t i = 0; i < nsymbols; ++i) {
        if (!names[i] || !symbols[i]) {
            fprintf(stderr, "expr_from_expression_text: null symbol entry\n");
            symtab_free(&syms);
            return NULL;
        }
        if (symtab_has_text(&syms, names[i])) {
            string_fprintf(stderr, "expr_from_expression_text: duplicate symbol '%S'\n", names[i]);
            symtab_free(&syms);
            return NULL;
        }
        if (symtab_add_borrowed_text(&syms, names[i], symbols[i]) != 0) {
            symtab_free(&syms);
            return NULL;
        }
    }

    result =
        parse_expression_view_with_metadata(string_view_all(expr), nsymbols ? &syms : NULL, "expr_from_expression_text",
                                            1, function_syntax ? EXPR_PARSE_FUNCTION_SYNTAX
                                               : preserve_formal_derivatives ? EXPR_PARSE_DIFFERENTIAL_SYNTAX
                                                                           : EXPR_PARSE_EXPRESSION_SYNTAX,
                                            preserve_formal_derivatives, NULL, NULL,
                                            NULL);
    symtab_free(&syms);
    if (simplify)
        result = simplify_parsed_result(result);
    return result;
}

expr_t *expr_from_expression_text(const string_t *expr, const string_t *const *names, expr_t *const *symbols,
                                  size_t nsymbols)
{
    return expr_from_expression_text_mode(expr, names, symbols, nsymbols, false, true, false);
}

expr_t *expr_from_expression_text_formal(const string_t *expr, const string_t *const *names, expr_t *const *symbols,
                                         size_t nsymbols)
{
    return expr_from_expression_text_mode(expr, names, symbols, nsymbols, true, true, false);
}

/* Preserve the authored tree for native differential-equation presentation, independently of solving. */
expr_t *expr_from_expression_text_formal_ordered(const string_t *expr, const string_t *const *names,
                                                 expr_t *const *symbols, size_t nsymbols)
{
    return expr_from_expression_text_mode(expr, names, symbols, nsymbols, true, false, false);
}

/* Parse an ordinary expression with the supplied lexical symbols. */
expr_t *expr_from_expression_string(const char *expr, const char *const *names, expr_t *const *symbols, size_t nsymbols)
{
    return expr_from_named_string(expr, names, symbols, nsymbols, false);
}

/* Resolve Function-style symbols before constructing or reducing calculus operations. */
expr_t *expr_from_function_body_with_symbols(const char *source, const char *const *names,
                                            expr_t *const *symbols, size_t count)
{
    return expr_from_named_string(source, names, symbols, count, true);
}

/* Keep the native Function grammar while borrowing frontend-owned symbols. */
expr_t *expr_from_function_body_text_with_symbols(const string_t *source, const string_t *const *names,
                                                 expr_t *const *symbols, size_t count)
{
    return expr_from_expression_text_mode(source, names, symbols, count, false, false, true);
}
