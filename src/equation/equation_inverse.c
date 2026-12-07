/**
 * @file equation_inverse.c
 * @brief Branch-aware isolation of nested roots, exponentials, logarithms and positive gamma functions.
 *
 * Removes one outer operation at a time and delegates the smaller equation to the normal solver pipeline.
 * Principal square roots are squared only after checking the target's principal-root range. Positive constant
 * exponential bases use a logarithmic inverse; exact integer exponents are certified by exact exponentiation.
 * Uncertified exponents retain their symbolic logarithmic quotient. Negative or complex constant bases retain
 * the complete integer logarithmic family, with exact principal phases on the real and imaginary axes.
 * No input binding is changed here.
 * Gamma and log gamma enumerate both positive branches only when explicit domain restrictions prove that
 * their argument is positive and real; unrestricted negative and complex branches are not silently omitted.
 */
#include <math.h>
#include <stdlib.h>

#define MARS_EQUATION_INTERNAL_ACCESS
#include "equation_internal.h"

static bool inverse_uses_variable(const expr_t *expression, const expr_t *variable)
{
    expr_t *variables[] = {(expr_t *)variable};
    bool used = false;
    return expression && expr_collect_var_usage(expression, 1, variables, &used) && used;
}

/* Approximation proposes one integer; exact arithmetic must certify it before it is published. */
static expr_t *inverse_exact_exponent(number_t base, number_t target)
{
    if (!num_is_exact(base) || !num_is_exact(target) || !num_is_real(target) || num_sign(target) <= 0)
        return NULL;
    number_t numerator = num_log(target), denominator = num_log(base);
    number_t quotient = num_div(numerator, denominator);
    double candidate = nearbyint(num_to_double(quotient));
    string_t *text = num_to_string(base);
    size_t length = text ? string_byte_length(text) : 0;
    expr_t *result = NULL;
    /* Bound the optional certificate's exact numerator/denominator growth to about one million decimal digits. */
    if (length && isfinite(candidate) && fabs(candidate) <= 1048576.0 / (double)length &&
        equ_computation_step("equation.inverse.certificate")) {
        number_t exponent = num_create_from_long((long)candidate);
        number_t power = num_pow(base, exponent);
        if (num_is_exact(power) && num_eq(power, target))
            result = expr_new_const(exponent);
        num_destroy(&power);
        num_destroy(&exponent);
    }
    string_free(text);
    num_destroy(&quotient);
    num_destroy(&denominator);
    num_destroy(&numerator);
    return result;
}

/* The principal square root has positive real part, or non-negative imaginary part on its boundary. */
static int inverse_square_root_target(const expr_t *target)
{
    number_t value = expr_eval(target);
    if (!num_is_finite(value)) { num_destroy(&value); return 1; }
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool allowed = num_sign(real) > 0 || (num_is_zero(real) && num_sign(imaginary) >= 0);
    num_destroy(&imaginary);
    num_destroy(&real);
    num_destroy(&value);
    return allowed ? 0 : -1;
}

static expr_t *inverse_power_target(const expr_t *base, const expr_t *target, bool *applicable, bool *empty)
{
    number_t base_value = expr_eval(base), target_value = expr_eval(target);
    *applicable = num_is_finite(base_value) && num_is_real(base_value) && num_sign(base_value) > 0 &&
                  !num_eq(base_value, NUM_ONE);
    *empty = *applicable && num_is_zero(target_value);
    expr_t *inverse = *applicable && !*empty ? inverse_exact_exponent(base_value, target_value) : NULL;
    if (*applicable && !*empty && !inverse) {
        expr_t *numerator = expr_log(target), *denominator = expr_log(base);
        inverse = numerator && denominator ? expr_simplify_owned(expr_div(numerator, denominator)) : NULL;
        expr_free(denominator);
        expr_free(numerator);
    }
    num_destroy(&target_value);
    num_destroy(&base_value);
    return inverse;
}

/* Preserve exact principal phases on both axes without evaluating pi to a decimal approximation. */
static expr_t *inverse_principal_log(const expr_t *source, expr_t **unit_phase)
{
    number_t value = expr_eval(source);
    number_t real = num_real_part(value), imaginary = num_imag_part(value);
    bool negative_real = num_is_finite(value) && num_is_zero(imaginary) && num_sign(real) < 0;
    bool imaginary_axis = num_is_finite(value) && num_is_zero(real) && !num_is_zero(imaginary);
    expr_t *result = NULL;
    if (negative_real || imaginary_axis) {
        expr_t *magnitude = negative_real ? expr_neg(source) : expr_abs(source);
        expr_t *logarithm = magnitude ? expr_log(magnitude) : NULL;
        expr_t *pi = expr_new_named_const(NUM_PI, "@pi");
        expr_t *unit = expr_new_named_const(NUM_I, "i");
        number_t ratio = imaginary_axis && num_sign(imaginary) < 0 ? num_neg(NUM_HALF)
                            : num_clone(imaginary_axis ? NUM_HALF : NUM_ONE);
        expr_t *scale = expr_new_const(ratio);
        num_destroy(&ratio);
        expr_t *phase = pi && scale ? expr_mul(pi, scale) : NULL;
        expr_t *rotation = phase && unit ? expr_mul(unit, phase) : NULL;
        result = logarithm && rotation ? expr_simplify_owned(expr_add(logarithm, rotation)) : NULL;
        if (result && unit_phase) {
            number_t absolute = num_abs(value);
            if (num_eq(absolute, NUM_ONE)) {
                *unit_phase = expr_clone(phase);
                if (!*unit_phase) {
                    expr_free(result);
                    result = NULL;
                }
            }
            num_destroy(&absolute);
        }
        expr_free(rotation);
        expr_free(phase);
        expr_free(scale);
        expr_free(unit);
        expr_free(pi);
        expr_free(logarithm);
        expr_free(magnitude);
    } else
        result = expr_log(source);
    num_destroy(&imaginary);
    num_destroy(&real);
    num_destroy(&value);
    return result;
}

/* Invert exp(z Log(a)) as an affine integer family; Log(a) itself stays on its principal branch. */
static expr_t *inverse_complex_power_target(const expr_t *base, const expr_t *target, const char *branch)
{
    expr_t *phase = NULL;
    expr_t *logarithm = inverse_principal_log(base, &phase);
    expr_t *target_logarithm = inverse_principal_log(target, NULL);
    expr_t *pi = expr_new_named_const(NUM_PI, "@pi");
    expr_t *unit = expr_new_named_const(NUM_I, "i");
    expr_t *two = expr_const_long(2);
    expr_t *two_pi = two && pi ? expr_mul(two, pi) : NULL;
    expr_t *rotation = two_pi && unit ? expr_mul(two_pi, unit) : NULL;
    /* For Log(a) = i theta, divide by i exactly before simplifying the real period and imaginary centre. */
    expr_t *rotated = target_logarithm && unit ? expr_mul(unit, target_logarithm) : NULL;
    expr_t *period = phase && two_pi ? expr_simplify_owned(expr_div(two_pi, phase))
                       : (rotation && logarithm ? expr_simplify_owned(expr_div(rotation, logarithm)) : NULL);
    expr_t *centre = phase && rotated ? expr_simplify_owned(expr_div(rotated, phase))
                       : (target_logarithm && logarithm
                              ? expr_simplify_owned(expr_div(target_logarithm, logarithm)) : NULL);
    expr_t *index = expr_new_named_var(NUM_NAN, branch);
    expr_t *offset = period && index ? expr_mul(period, index) : NULL;
    expr_t *result = centre && offset
                         ? expr_simplify_owned(phase ? expr_sub(offset, centre) : expr_add(offset, centre)) : NULL;
    expr_free(offset);
    expr_free(index);
    expr_free(centre);
    expr_free(period);
    expr_free(rotated);
    expr_free(rotation);
    expr_free(two_pi);
    expr_free(two);
    expr_free(unit);
    expr_free(pi);
    expr_free(target_logarithm);
    expr_free(logarithm);
    expr_free(phase);
    return result;
}

static int inverse_side(const equation_t *source, const expr_t *left, const expr_t *right,
                         const expr_t *variable, const char *branch,
                         equation_solutions_t *solutions)
{
    if (!inverse_uses_variable(left, variable) || inverse_uses_variable(right, variable))
        return 1;
    const expr_t *inner = NULL, *base = NULL;
    expr_t *target = NULL;
    if (expr_match_exp_expr(left, &inner))
        target = expr_simplify_owned(expr_log(right));
    else if (expr_match_log_expr(left, &inner))
        target = expr_simplify_owned(expr_exp(right));
    else if (expr_match_sqrt_expr(left, &inner)) {
        int range = inverse_square_root_target(right);
        if (range > 0) return 1;
        if (range < 0) { solutions->status = EQUATION_SOLVE_NO_SOLUTIONS; return 0; }
        target = expr_simplify_owned(expr_pow_long(right, 2));
    } else if (expr_match_pow_expr(left, &base, &inner) && !inverse_uses_variable(base, variable)) {
        bool applicable = false, empty = false;
        number_t value = expr_eval(base), target_value = expr_eval(right);
        bool complex_base = num_is_finite(value) && !num_is_zero(value) &&
                            (!num_is_real(value) || num_sign(value) < 0);
        if (complex_base) {
            applicable = true;
            empty = num_is_zero(target_value);
            if (!empty)
                target = inverse_complex_power_target(base, right, branch);
        } else
            target = inverse_power_target(base, right, &applicable, &empty);
        num_destroy(&target_value);
        num_destroy(&value);
        if (!applicable) return 1;
        if (empty) { solutions->status = EQUATION_SOLVE_NO_SOLUTIONS; return 0; }
    } else
        return 1;
    /* Nested inversions must reserve any branch parameters introduced by the outer inverse. */
    equation_t *reduced = target ? equ_reduction_new(source, inner, target) : NULL;
    int status = reduced ? equ_solve_for_into(reduced, variable, solutions) : -1;
    equ_free(reduced);
    expr_free(target);
    return status;
}

/* These paired monotone branches cover the positive gamma domain, including its common stationary endpoint. */
int equ_solve_positive_gamma(const equation_t *source, const expr_t *dependent, const expr_t *target,
                             const expr_t *variable, const expr_t *domain, equation_solutions_t *solutions)
{
    typedef struct {
        expr_t *(*forward)(const expr_t *);
        expr_t *(*branches[2])(const expr_t *);
        number_t (*minimum_value)(number_t);
    } inverse_family_t;
    static const inverse_family_t families[] = {
        {expr_gamma,  {expr_gammainv_m1,  expr_gammainv},  num_gamma},
        {expr_lgamma, {expr_lgammainv_m1, expr_lgammainv}, num_lgamma},
    };
    const expr_t *inner = NULL;
    const inverse_family_t *family = NULL;
    /* Two structural family alternatives; expression owns operation identity and argument matching. */
    for (size_t i = 0; i < sizeof families / sizeof *families && !family; ++i) {
        expr_t *prototype = families[i].forward(variable);
        if (prototype && expr_match_same_reapplicable_unary_function(dependent, prototype, &inner))
            family = &families[i];
        expr_free(prototype);
    }
    if (!family || !expr_domain_implies_positive_real(domain, inner))
        return 1;
    expr_bindings_t *bindings = expr_bindings_from_expr_internal(target);
    bool constant = bindings && expr_bindings_count(bindings) == 0u;
    expr_bindings_free(bindings);
    expr_t *zero = expr_const_long(0);
    expr_t *stationary_expression = zero ? expr_digammainv(zero) : NULL;
    expr_free(zero);
    if (!stationary_expression)
        return -1;
    expr_t *prototype = family->forward(variable);
    expr_t *authored_target = expr_expand_preserved_for_display(target);
    const expr_t *target_argument = NULL;
    bool stationary_target = prototype && expr_match_same_reapplicable_unary_function(authored_target, prototype,
                                                                                       &target_argument) &&
                             expr_struct_eq(target_argument, stationary_expression);
    expr_free(authored_target);
    expr_free(prototype);
    size_t branch_count = stationary_target ? 1u : 2u;
    if (constant && !stationary_target) {
        number_t value = expr_eval(target), stationary = num_digammainv(NUM_ZERO);
        number_t minimum = family->minimum_value(stationary);
        bool real = num_is_finite(value) && num_is_real(value);
        bool known = num_is_finite(minimum) && num_is_real(minimum);
        bool below = real && known && num_lt(value, minimum);
        num_destroy(&minimum);
        num_destroy(&stationary);
        num_destroy(&value);
        if (!known) {
            expr_free(stationary_expression);
            return -1;
        }
        if (!real || below) {
            expr_free(stationary_expression);
            solutions->status = EQUATION_SOLVE_NO_SOLUTIONS;
            return 0;
        }
    }
    for (size_t branch = 0; branch < branch_count; ++branch) {
        expr_t *root = stationary_target ? expr_clone(stationary_expression) : family->branches[branch](target);
        equation_t *reduced = root ? equ_reduction_new(source, inner, root) : NULL;
        equation_solutions_t *part = equ_solutions_new();
        int status = reduced && part ? equ_solve_for_into(reduced, variable, part) : -1;
        expr_free(root);
        equ_free(reduced);
        if (status == 0 && !part->count && part->status == EQUATION_SOLVE_UNSOLVED)
            status = 1;
        for (size_t i = 0; status == 0 && i < part->count; ++i)
            status = equ_append_solution_expr(variable, equ_rhs(part->solutions[i]), solutions);
        equ_solutions_free(part);
        if (status != 0) {
            expr_free(stationary_expression);
            equ_solutions_clear(solutions);
            return status;
        }
    }
    expr_free(stationary_expression);
    return 0;
}

/* Invert an isolated outer operation on either side, preserving the original equation and its bindings. */
int equ_try_solve_unary_inverse(const equation_t *equation, const expr_t *variable, equation_solutions_t *solutions)
{
    if (!equation || !variable || !solutions) return -1;
    const char *branch = equ_branch_parameter_name(equation);
    int status = inverse_side(equation, equ_lhs(equation), equ_rhs(equation), variable, branch, solutions);
    return status == 1 ? inverse_side(equation, equ_rhs(equation), equ_lhs(equation), variable, branch, solutions) : status;
}
