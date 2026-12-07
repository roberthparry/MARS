/**
 * @file expr_domain.c
 * @brief Native domain conditions, live coordinate projections and constant specialisation.
 *
 * Tracks and presents restrictions on transform and equation results and specialises supplied constants when they
 * settle those restrictions. Live real and imaginary projections preserve later parameter values. A borrowed body
 * query supports compact formula presentation while the guarded source retains every restriction for evaluation.
 *
 * This is part of the expr_t implementation. Preserve expression ownership, symbol identity and mathematical
 * domain restrictions when extending these operations.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MARS_EXPR_INTERNAL_ACCESS
#include "expr_internal.h"


static bool domain_numeric(const expr_t *expr);

/* Preserve non-zero tests while removing roots, powers and fixed non-zero scalar factors. */
const expr_t *expr_domain_nonzero_base(const expr_t *value)
{
    for (unsigned depth = 0u; value && depth < 128u; ++depth) {
        if (expr_is_neg(value) || expr_is_op(value, &ops_abs) || expr_is_sqrt_expr(value)) {
            value = value->a;
            continue;
        }
        const expr_t *base = NULL;
        number_t exponent = NUM_NAN;
        bool power = expr_match_pow_const(value, &base, &exponent) && num_is_finite(exponent) &&
                     num_is_real(exponent) && !num_is_zero(exponent);
        num_destroy(&exponent);
        if (power) {
            value = base;
            continue;
        }
        if (expr_is_mul(value) || expr_is_div(value)) {
            const expr_t *factor = value->b;
            const expr_t *operand = value->a;
            if (expr_is_mul(value) && !expr_is_unnamed_const(factor)) {
                factor = value->a;
                operand = value->b;
            }
            if (expr_is_unnamed_const(factor) && num_is_finite(factor->c) && !num_is_zero(factor->c)) {
                value = operand;
                continue;
            }
        }
        break;
    }
    return value;
}

/* Recognise |z| > 0 as z != 0 without changing the predicate's evaluation. */
const expr_t *expr_domain_nonzero_operand(const expr_t *condition)
{
    return condition && expr_is_op(condition->a, &ops_abs) && condition->b &&
                   expr_const_is_zero(condition->b->a) ? expr_domain_nonzero_base(condition->a->a) : NULL;
}

static bool domain_same_value(const expr_t *left, const expr_t *right)
{
    // Parsed conditions and inferred transform targets can have separate IDs for the same free name.
    if (expr_is_var(left) && expr_is_var(right) && left->name && right->name &&
        strcmp(left->name, right->name) == 0)
        return true;
    return expr_simplify_same_factor(left, right);
}

static number_t real_bound_eval(expr_t *expr)
{
    number_t value = expr_eval(expr->a);
    number_t result = num_is_finite(value) ? num_real_part(value) : num_clone(NUM_NAN);
    num_destroy(&value);
    return result;
}

static expr_t *real_bound_new(const expr_t *value)
{
    if (value->ops == &ops_real_bound || value->ops == &ops_imag_coordinate)
        return expr_retain_expr(value);
    if (domain_numeric(value)) {
        number_t number = expr_eval(value);
        number_t real = num_is_finite(number) ? num_real_part(number) : num_clone(NUM_NAN);
        expr_t *result = expr_new_const(real);
        num_destroy(&real);
        num_destroy(&number);
        return result;
    }
    return expr_new_unary_internal(&ops_real_bound, expr_retain_expr(value));
}

static expr_t *real_bound_simplify(const expr_t *expr, expr_t *a, expr_t *b)
{
    (void)expr;
    expr_t *result = real_bound_new(a);
    expr_free(a);
    expr_free(b);
    return result;
}

const expr_ops_t ops_real_bound = {
    .eval = real_bound_eval, .kind = EXPR_KIND_REAL_BOUND, .arity = EXPR_OP_UNARY,
    .expression_name = "Re", .function_name = "realpart", .apply_unary = real_bound_new, .simplify = real_bound_simplify,
};

/* Cartesian coordinates use the existing number-layer projections. They are not holomorphic derivatives. */
expr_t *expr_real_coordinate(const expr_t *value)
{
    return real_bound_new(value);
}

static number_t imag_coordinate_eval(expr_t *expr)
{
    number_t value = expr_eval(expr->a);
    number_t result = num_is_finite(value) ? num_imag_part(value) : num_clone(NUM_NAN);
    num_destroy(&value);
    return result;
}

/* Keep a complex coordinate intact while allowing its imaginary component to be integrated out. */
expr_t *expr_imag_coordinate(const expr_t *value)
{
    if (value->ops == &ops_real_bound || value->ops == &ops_imag_coordinate)
        return expr_const_zero();
    if (domain_numeric(value)) {
        number_t number = expr_eval(value);
        number_t imag = num_is_finite(number) ? num_imag_part(number) : num_clone(NUM_NAN);
        expr_t *result = expr_new_const(imag);
        num_destroy(&imag);
        num_destroy(&number);
        return result;
    }
    return expr_new_unary_internal(&ops_imag_coordinate, expr_retain_expr(value));
}

static expr_t *imag_coordinate_simplify(const expr_t *expr, expr_t *a, expr_t *b)
{
    (void)expr;
    expr_t *result = expr_imag_coordinate(a);
    expr_free(a);
    expr_free(b);
    return result;
}

const expr_ops_t ops_imag_coordinate = {
    .eval = imag_coordinate_eval, .kind = EXPR_KIND_IMAG_COORDINATE, .arity = EXPR_OP_UNARY,
    .expression_name = "Im", .function_name = "imagpart", .apply_unary = expr_imag_coordinate,
    .simplify = imag_coordinate_simplify,
};

static number_t real_parameter_eval(expr_t *expr)
{
    number_t value = expr_eval(expr->a);
    bool valid = num_is_finite(value) && num_is_real(value);
    num_destroy(&value);
    return num_clone(valid ? NUM_ONE : NUM_ZERO);
}

/* Retain a real-domain predicate's live coordinate rather than a detached copy. */
expr_t *expr_real_parameter(const expr_t *value)
{
    return value ? expr_new_unary_internal(&ops_real_parameter, expr_retain_expr(value)) : NULL;
}

const expr_ops_t ops_real_parameter = {
    .eval = real_parameter_eval, .kind = EXPR_KIND_REAL_PARAMETER, .arity = EXPR_OP_UNARY,
    .expression_name = "real_parameter", .function_name = "real_parameter",
    .apply_unary = expr_real_parameter,
};

static number_t real_comparison_eval(expr_t *expr)
{
    number_t left = expr_eval(expr->a), right = expr_eval(expr->b);
    bool valid = num_is_finite(left) && num_is_real(left) && num_is_finite(right) && num_is_real(right) &&
                 (expr->ops == &ops_real_at_least ? num_ge(left, right) : num_gt(left, right));
    num_destroy(&right);
    num_destroy(&left);
    return num_clone(valid ? NUM_ONE : NUM_ZERO);
}

static expr_t *real_greater_new(const expr_t *left, const expr_t *right)
{
    return expr_real_comparison(left, right, false);
}

static expr_t *real_at_least_new(const expr_t *left, const expr_t *right)
{
    return expr_real_comparison(left, right, true);
}

const expr_ops_t ops_real_greater = {
    .eval = real_comparison_eval, .kind = EXPR_KIND_REAL_GREATER, .arity = EXPR_OP_BINARY,
    .diff_kind = EXPR_DIFF_NONE, .expression_name = "real_greater", .function_name = "real_greater",
    .apply_binary = real_greater_new,
};

const expr_ops_t ops_real_at_least = {
    .eval = real_comparison_eval, .kind = EXPR_KIND_REAL_AT_LEAST, .arity = EXPR_OP_BINARY,
    .diff_kind = EXPR_DIFF_NONE, .expression_name = "real_at_least", .function_name = "real_at_least",
    .apply_binary = real_at_least_new,
};

/* Domain indicators retain both operands so later parameter bindings are checked when evaluated. */
expr_t *expr_real_comparison(const expr_t *left, const expr_t *right, bool inclusive)
{
    return left && right ? expr_new_binary_internal(inclusive ? &ops_real_at_least : &ops_real_greater,
                                                    expr_retain_expr(left), expr_retain_expr(right)) : NULL;
}

static number_t nonnegative_integer_eval(expr_t *expr)
{
    number_t value = expr_eval(expr->a);
    bool valid = num_is_finite(value) && num_is_real(value) && num_is_integer(value) && num_ge(value, NUM_ZERO);
    num_destroy(&value);
    return num_clone(valid ? NUM_ONE : NUM_ZERO);
}

static expr_t *nonnegative_integer_new(const expr_t *value)
{
    return expr_new_unary_internal(&ops_nonnegative_integer, expr_clone(value));
}

const expr_ops_t ops_nonnegative_integer = {
    .eval = nonnegative_integer_eval, .kind = EXPR_KIND_NONNEGATIVE_INTEGER, .arity = EXPR_OP_UNARY,
    .expression_name = "nonnegative_integer", .function_name = "nonnegative_integer",
    .apply_unary = nonnegative_integer_new,
};

/* A formula restricted to finite arguments in open right half-planes. */
static number_t real_domain_eval(expr_t *expr)
{
    for (const expr_t *pair = expr->b; pair; pair = pair->b->b) {
        number_t value = expr_eval(pair->a);
        number_t limit = expr_eval(pair->b->a);
        number_t real = num_real_part(value);
        bool valid = num_is_finite(value) && num_is_finite(limit) && num_is_real(limit) && num_gt(real, limit);
        num_destroy(&real);
        num_destroy(&limit);
        num_destroy(&value);
        if (!valid)
            return num_clone(NUM_NAN);
    }
    return expr_eval(expr->a);
}

static expr_t *real_domain_deriv(expr_t *expr)
{
    const expr_t *wrt = expr_current_wrt_internal();
    expr_t *derivative = wrt ? expr_create_deriv(expr->a, wrt) : NULL;
    if (!derivative)
        return NULL;
    /* Differentiate on the interior of the existing domain; do not differentiate its predicates. */
    expr_t *out = expr_alloc(&ops_real_domain);
    out->a = derivative;
    out->b = expr_clone(expr->b);
    return out;
}

static bool domain_numeric(const expr_t *expr)
{
    expr_bindings_t *bindings = expr_bindings_from_expr_internal(expr);
    bool numeric = expr_bindings_count(bindings) == 0u;
    expr_bindings_free(bindings);
    return numeric;
}

/* Strip finite numeric translations, retaining the symbolic centre and its real offset. */
static const expr_t *domain_shift_centre(const expr_t *value, number_t *shift)
{
    *shift = num_clone(NUM_ZERO);
    while (expr_is_op(value, &ops_add) || expr_is_op(value, &ops_sub)) {
        const expr_t *constant = value->b;
        const expr_t *centre = value->a;
        bool subtract = expr_is_op(value, &ops_sub);
        if (!domain_numeric(constant)) {
            if (subtract || !domain_numeric(value->a))
                break;
            constant = value->a;
            centre = value->b;
        }
        number_t offset = expr_eval(constant);
        if (!num_is_finite(offset)) {
            num_destroy(&offset);
            break;
        }
        number_t real = num_real_part(offset);
        number_t next = subtract ? num_sub(*shift, real) : num_add(*shift, real);
        num_destroy(&offset);
        num_destroy(&real);
        num_destroy(shift);
        *shift = next;
        value = centre;
    }
    return value;
}

/* Compare strict half-planes only when their centres and bound ordering are proved. */
static bool domain_predicate_implies(const expr_t *strong, const expr_t *weak)
{
    number_t strong_shift, weak_shift;
    const expr_t *strong_centre = domain_shift_centre(strong->a, &strong_shift);
    const expr_t *weak_centre = domain_shift_centre(weak->a, &weak_shift);
    bool implies = false;
    if (domain_same_value(strong_centre, weak_centre)) {
        number_t difference = NUM_NAN;
        if (domain_same_value(strong->b->a, weak->b->a)) {
            difference = num_clone(NUM_ZERO);
        } else if (domain_numeric(strong->b->a) && domain_numeric(weak->b->a)) {
            number_t strong_bound = expr_eval(strong->b->a);
            number_t weak_bound = expr_eval(weak->b->a);
            if (num_is_finite(strong_bound) && num_is_real(strong_bound) &&
                num_is_finite(weak_bound) && num_is_real(weak_bound))
                difference = num_sub(strong_bound, weak_bound);
            num_destroy(&weak_bound);
            num_destroy(&strong_bound);
        }
        number_t offset = num_sub(weak_shift, strong_shift);
        number_t gap = num_add(difference, offset);
        implies = num_is_finite(gap) && num_is_real(gap) && num_ge(gap, NUM_ZERO);
        num_destroy(&gap);
        num_destroy(&offset);
        num_destroy(&difference);
    }
    num_destroy(&weak_shift);
    num_destroy(&strong_shift);
    return implies;
}

static expr_t *real_domain_simplify(const expr_t *expr, expr_t *a, expr_t *b)
{
    (void)expr;
    if (expr_is_integral_transform(a)) {
        expr_t *evaluated = expr_transform_result(a);
        if (evaluated) {
            expr_free(a);
            a = evaluated;
        }
    }
    while (a && a->ops == &ops_real_domain) {
        expr_t *wrapper = a;
        a = wrapper->a;
        expr_t **end = &b;
        while (*end)
            end = &(*end)->b->b;
        *end = wrapper->b;
        wrapper->a = wrapper->b = NULL;
        expr_free(wrapper);
    }
    expr_t *out = expr_alloc(&ops_real_domain);
    out->a = a;
    expr_t **tail = &out->b;
    for (const expr_t *pair = b; pair; pair = pair->b->b) {
        // Domains are normally tiny; cap implication comparisons for large user-authored lists.
        bool duplicate = false;
        unsigned int compared = 0u;
        for (expr_t *seen = out->b; seen && compared < 64u; seen = seen->b->b, ++compared) {
            if (domain_predicate_implies(seen, pair)) {
                duplicate = true;
                break;
            }
            if (domain_predicate_implies(pair, seen)) {
                expr_free(seen->a);
                expr_free(seen->b->a);
                seen->a = pair->a;
                seen->b->a = pair->b->a;
                expr_retain(seen->a);
                expr_retain(seen->b->a);
                duplicate = true;
                break;
            }
        }
        if (duplicate)
            continue;
        if (domain_numeric(pair->a) && domain_numeric(pair->b->a)) {
            number_t value = expr_eval(pair->a);
            number_t limit = expr_eval(pair->b->a);
            number_t real = num_real_part(value);
            bool valid = num_is_finite(value) && num_is_finite(limit) && num_is_real(limit) && num_gt(real, limit);
            num_destroy(&real);
            num_destroy(&limit);
            num_destroy(&value);
            if (!valid) {
                expr_free(out);
                expr_free(b);
                return expr_new_const(NUM_NAN);
            }
            continue;
        }
        *tail = expr_alloc(&ops_argument_list);
        /* Keep the predicate's live symbols linked to the formula's bindings. */
        (*tail)->a = pair->a;
        expr_retain((*tail)->a);
        (*tail)->b = expr_alloc(&ops_argument_list);
        (*tail)->b->a = pair->b->a;
        expr_retain((*tail)->b->a);
        tail = &(*tail)->b->b;
    }
    expr_free(b);
    if (!out->b) {
        out->a = NULL;
        expr_free(out);
        return a;
    }
    return out;
}

const expr_ops_t ops_real_domain = {
    .eval = real_domain_eval, .deriv = real_domain_deriv, .reverse = expr_reverse_not_differentiable,
    .kind = EXPR_KIND_REAL_DOMAIN, .arity = EXPR_OP_BINARY, .diff_kind = EXPR_DIFF_SMOOTH,
    .expression_name = "where", .function_name = "where",
    .simplify = real_domain_simplify,
};

/* Arguments are the formula followed by (value, real lower bound) pairs. */
expr_t *expr_real_domain_from_args(size_t count, expr_t *const *args)
{
    if (!args || count < 3u || !(count & 1u))
        return NULL;
    for (size_t index = 0u; index < count; ++index)
        if (!args[index])
            return NULL;
    expr_t *out = expr_alloc(&ops_real_domain);
    out->a = expr_retain_expr(args[0]);
    expr_t **tail = &out->b;
    for (size_t index = 1u; index < count; ++index) {
        *tail = expr_alloc(&ops_argument_list);
        (*tail)->a = expr_retain_expr(args[index]);
        tail = &(*tail)->b;
    }
    return out;
}

/* Borrow the displayed algebra without changing or forgetting the source's evaluable restrictions. */
const expr_t *expr_domain_body(const expr_t *expr)
{
    while (expr && expr->ops == &ops_real_domain)
        expr = expr->a;
    return expr;
}

/* Branch selection uses authored inequalities, never a variable's current numerical binding. */
bool expr_domain_implies_positive_real(const expr_t *domain, const expr_t *value)
{
    if (!value)
        return false;
    for (const expr_t *wrapper = domain; wrapper && wrapper->ops == &ops_real_domain; wrapper = wrapper->a) {
        for (const expr_t *pair = wrapper->b; pair; pair = pair->b->b) {
            const expr_t *comparison = pair->a;
            bool strict = comparison->ops == &ops_real_greater;
            if ((!strict && comparison->ops != &ops_real_at_least) ||
                !domain_same_value(comparison->a, value) || !domain_numeric(comparison->b) ||
                !expr_const_is_zero(pair->b->a))
                continue;
            number_t bound = expr_eval(comparison->b);
            bool positive = num_is_finite(bound) && num_is_real(bound) &&
                            (strict ? num_ge(bound, NUM_ZERO) : num_gt(bound, NUM_ZERO));
            num_destroy(&bound);
            if (positive)
                return true;
        }
    }
    return false;
}

/* Carry outer domain conditions onto a new body without detaching its live binding nodes. */
expr_t *expr_with_domain_of(const expr_t *expr, const expr_t *domain)
{
    if (!expr || !domain || domain->ops != &ops_real_domain)
        return NULL;
    expr_t *out = expr_alloc(&ops_real_domain);
    out->a = (expr_t *)expr;
    expr_retain(expr);
    expr_t **tail = &out->b;
    for (const expr_t *wrapper = domain; wrapper && wrapper->ops == &ops_real_domain; wrapper = wrapper->a) {
        for (const expr_t *argument = wrapper->b; argument; argument = argument->b) {
            *tail = expr_alloc(&ops_argument_list);
            (*tail)->a = argument->a;
            expr_retain(argument->a);
            tail = &(*tail)->b;
        }
    }
    return out;
}

static bool contains_real_domain(const expr_t *expr)
{
    return expr && (expr->ops == &ops_real_domain || contains_real_domain(expr->a) || contains_real_domain(expr->b));
}

/* Work on an owned clone, including condition metadata which is not an algebraic operator. */
static void domain_replace_constant(expr_t **node, const char *name, const expr_t *replacement)
{
    expr_t *expr = *node;
    if (!expr)
        return;
    if (expr_is_const(expr) && expr->name && strcmp(expr->name, name) == 0) {
        *node = expr_clone(replacement);
        expr_free(expr);
        return;
    }
    domain_replace_constant(&expr->a, name, replacement);
    domain_replace_constant(&expr->b, name, replacement);
    expr->simplified = false;
    if (expr->ops == &ops_pow && domain_numeric(expr->b)) {
        number_t exponent = expr_eval(expr->b);
        if (num_is_integer(exponent)) {
            *node = expr_pow(expr->a, &exponent);
            expr_free(expr);
        }
        num_destroy(&exponent);
    } else if (expr->ops == &ops_gamma && domain_numeric(expr->a)) {
        number_t order = expr_eval(expr->a);
        if (num_is_integer(order) && num_gt(order, NUM_ZERO)) {
            number_t factorial = num_gamma(order);
            *node = expr_new_const(factorial);
            num_destroy(&factorial);
            expr_free(expr);
        }
        num_destroy(&order);
    }
}

/* Preserve the source transform until its supplied constants have selected the appropriate formula and domain. */
expr_t *expr_transform_bound_constants(const expr_t *expr)
{
    expr_t *result = NULL;
    expr_bindings_t *bindings = expr_bindings_from_expr_internal(expr);
    for (size_t index = 0u; index < expr_bindings_count(bindings); ++index) {
        expr_t *binding = expr_bindings_get(bindings, expr_bindings_name_at(bindings, index));
        if (!expr_is_const(binding))
            continue;
        number_t value = expr_eval(binding);
        if (num_is_finite(value)) {
            expr_t *replacement = binding->binding_expr ? expr_binding_expr_eval_expr(binding->binding_expr)
                                                       : expr_new_const(value);
            if (replacement) {
                if (!result)
                    result = expr_clone(expr);
                domain_replace_constant(&result, binding->name, replacement);
            }
            expr_free(replacement);
        }
        num_destroy(&value);
    }
    expr_bindings_free(bindings);
    return result;
}

static expr_t *domain_specialise_copy(const expr_t *expr)
{
    expr_t *result = expr_transform_bound_constants(expr);
    if (!result)
        result = expr_clone(expr);
    expr_t *out = expr_beautify(result);
    expr_free(result);
    return out;
}

/* Specialise supplied constant parameters, never the free transform variable. */
expr_t *expr_transform_specialise_constants(const expr_t *expr)
{
    expr_t *simplified = expr_simplify(expr);
    expr_t *out = contains_real_domain(simplified) ? domain_specialise_copy(simplified) : NULL;
    expr_free(simplified);
    return out;
}

/* Retain authored inner operations when the outer transform is still unresolved. */
char *expr_formal_transform_TeX(const expr_t *source, const expr_t *result)
{
    const expr_t *domain = result;
    while (source && source->ops == &ops_real_domain)
        source = source->a;
    while (result && result->ops == &ops_real_domain)
        result = result->a;
    if (!expr_is_integral_transform(source) || !expr_is_integral_transform(result) ||
        !expr_contains_calculus_request(source->a))
        return NULL;
    expr_t *evaluated = expr_transform_result(result);
    if (evaluated) {
        expr_free(evaluated);
        return NULL;
    }
    expr_t *request = expr_clone(source);
    if (!request)
        return NULL;
    expr_t *operand = expr_transform_bound_constants(source->a);
    if (operand) {
        expr_free(request->a);
        request->a = operand;
    }
    expr_t *conditioned = expr_with_domain_of(request, domain);
    char *out = expr_to_TeX_operation_body(conditioned ? conditioned : request);
    expr_free(conditioned);
    expr_free(request);
    return out;
}

/* Present an evaluated transform as an identity without changing the result algebra. */
