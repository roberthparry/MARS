/**
 * @file lab_worker_equation.c
 * @brief Algebraic equation backend for MARS Lab.
 *
 * Linked into the MARS Lab server and dispatched in an isolated calculation process.
 * Runs native equation solving and presents exact, symbolic and numerical solution information. Sampled bindings
 * are used only through the native APIs, not as browser-side algebraic rewriting.
 * Emits tab-separated variable and constant binding records for the Lab editor,
 * including unset values and names rendered in native Expression syntax.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string-t.h"
#include "number-t.h"
#include "expression-t.h"
#include "equation-t.h"
#define MARS_SHARED_EXPR_INTERNAL_ACCESS
#include "internal/expr_internal.h"
#define MARS_SHARED_EQUATION_INTERNAL_ACCESS
#include "internal/equation_internal.h"
#define MARS_LAB_WORKER_INTERNAL_ACCESS
#include "lab_worker_internal.h"
#define MARS_LAB_WORKER_INTERNAL_ACCESS
#include "lab_worker_plot_prepared.h"

static char *dup_string(const char *text)
{
    size_t n;
    char *copy;

    if (!text)
        text = "";
    n = strlen(text);
    copy = malloc(n + 1u);
    if (copy)
        memcpy(copy, text, n + 1u);
    return copy;
}

static char *equ_text_dup(const equation_t *equation, style_t style)
{
    return lab_worker_equation_text(equation, style);
}

static char *expr_text_dup(const expr_t *expr, style_t style)
{
    return lab_worker_expression_text(expr, style);
}

static char *number_text_dup(number_t value)
{
    string_t *text = lab_worker_number_source_text(value);
    char *copy = text ? dup_string(string_c_str(text)) : NULL;

    string_free(text);
    return copy;
}

static char *number_precision_text_dup(number_t value, int precision)
{
    string_t *text = lab_worker_number_text(value, precision);
    char *out = text ? dup_string(string_c_str(text)) : NULL;
    string_free(text);
    return out;
}

static char *expr_TeX_body_dup(const expr_t *expr)
{
    /* MARS Lab's result card has room for a complete Cartesian solution family on each row. */
    char *body = expr_to_TeX_body_wrapped(expr, LAB_WORKER_EQUATION_LINE_LIMIT_LATEX);

    return body ? body : expr_text_dup(expr, style_LATEX);
}

static bool TeX_wrapped_aligned_body(const char *tex, const char **body_out, size_t *body_len_out)
{
    static const char prefix[] = "\\begin{aligned}[t]\n";
    static const char suffix[] = "\n\\end{aligned}";
    const char *body;
    const char *end;
    size_t suffix_len = strlen(suffix);

    if (body_out)
        *body_out = NULL;
    if (body_len_out)
        *body_len_out = 0u;
    if (!tex || strncmp(tex, prefix, strlen(prefix)) != 0)
        return false;

    end = tex + strlen(tex);
    if ((size_t)(end - tex) < suffix_len || strcmp(end - suffix_len, suffix) != 0)
        return false;

    body = tex + strlen(prefix);
    if (*body == '&')
        body++;
    end -= suffix_len;
    while (end > body && (end[-1] == ' ' || end[-1] == '\n' || end[-1] == '\r' || end[-1] == '\t'))
        end--;

    if (body_out)
        *body_out = body;
    if (body_len_out)
        *body_len_out = (size_t)(end - body);
    return true;
}

static void print_aligned_equation_fragment(const char *lhs, const char *rhs)
{
    const char *body = NULL;
    size_t body_len = 0u;

    if (!lhs)
        lhs = "\\text{null}";
    if (!rhs)
        rhs = "\\text{null}";
    if (TeX_wrapped_aligned_body(rhs, &body, &body_len))
        printf("%s &= %.*s", lhs, (int)body_len, body);
    else
        printf("%s &= %s", lhs, rhs);
}

static char *equation_display_TeX_dup(const equation_t *equation)
{
    char *problem = equ_to_TeX_body_wrapped(equation, LAB_WORKER_EQUATION_LINE_LIMIT_LATEX);
    const char *body = NULL;
    size_t body_length = 0u;
    const expr_t *sides[] = {equ_lhs(equation), equ_rhs(equation)};
    string_t *annotated = NULL;
    bool appended = false;
    bool complete = true;

    if (!TeX_wrapped_aligned_body(problem, &body, &body_length))
        return problem;

    /* Inspect both sides of the native equation; never replace the authored series with its closed form. */
    for (size_t i = 0u; i < sizeof(sides) / sizeof(sides[0]); ++i) {
        expr_t *order = NULL;
        expr_t *closed = expr_infinite_power_sum_closed_form(sides[i], &order);
        expr_t *simplified = closed ? expr_display_simplified(closed) : NULL;
        char *series_TeX = closed ? expr_to_TeX_body(sides[i]) : NULL;
        char *closed_TeX = simplified ? expr_to_TeX_body(simplified) : NULL;
        char *order_TeX = order ? expr_to_TeX_body(order) : NULL;

        if (series_TeX && closed_TeX && order_TeX) {
            if (!annotated) {
                annotated = string_new_with("\\begin{aligned}[t]\n");
                if (annotated && string_append_chars(annotated, body, body_length) != 0) {
                    string_free(annotated);
                    annotated = NULL;
                }
            }
            if (annotated) {
                complete = string_append_format(annotated,
                    " \\\\\n%s &= %s,\\qquad \\mathfrak{Re}\\{%s\\}>1",
                    series_TeX, closed_TeX, order_TeX) >= 0;
                appended = appended || complete;
            }
        }
        free(order_TeX);
        free(closed_TeX);
        free(series_TeX);
        expr_free(simplified);
        expr_free(closed);
        expr_free(order);
        if (!complete)
            break;
    }
    if (complete && appended && string_append_cstr(annotated, "\n\\end{aligned}") == 0) {
        char *text = dup_string(string_c_str(annotated));

        if (text) {
            free(problem);
            problem = text;
        }
    }
    string_free(annotated);
    return problem;
}

static equation_t *display_expanded_equation(const equation_t *equation)
{
    expr_bindings_t *bindings;
    const expr_t *wrt = NULL;

    if (!equation)
        return NULL;

    bindings = equ_bindings(equation);
    for (size_t i = 0u; bindings && i < expr_bindings_count(bindings); ++i) {
        if (!expr_bindings_is_constant_at(bindings, i)) {
            wrt = expr_bindings_expr_at(bindings, i);
            break;
        }
    }

    return equ_display_expanded(equation, wrt);
}

static expr_t *substitute_bound_constants(const expr_t *expr, expr_bindings_t *bindings)
{
    expr_t *current;
    bool have_constant_bindings = false;

    if (!expr)
        return NULL;

    if (!bindings) {
        current = (expr_t *)expr;
        expr_retain(current);
        return current;
    }

    for (size_t i = 0u; i < expr_bindings_count(bindings); ++i) {
        const char *name = expr_bindings_name_at(bindings, i);

        if (!expr_bindings_is_constant_at(bindings, i))
            continue;
        if (!name || !name[0])
            continue;
        have_constant_bindings = true;
        break;
    }

    current = (expr_t *)expr;
    expr_retain(current);
    if (!have_constant_bindings)
        return current;

    for (size_t i = 0u; i < expr_bindings_count(bindings); ++i) {
        number_t value;
        number_t needle_seed;
        expr_t *needle;
        expr_t *replacement;
        expr_t *next;
        const char *name = expr_bindings_name_at(bindings, i);
        expr_t *binding_expr = expr_bindings_expr_at(bindings, i);

        if (!expr_bindings_is_constant_at(bindings, i))
            continue;
        if (!name || !name[0])
            continue;

        value = expr_eval(binding_expr);
        if (!num_is_finite(value)) {
            num_destroy(&value);
            continue;
        }

        needle_seed = num_new();
        needle = expr_new_named_var(needle_seed, name);
        num_destroy(&needle_seed);
        replacement = expr_new_const(value);
        num_destroy(&value);
        if (!needle || !replacement) {
            expr_free(needle);
            expr_free(replacement);
            continue;
        }

        next = expr_substitute(current, needle, replacement);
        expr_free(needle);
        expr_free(replacement);
        if (!next)
            continue;

        expr_free(current);
        current = next;
        if (!current)
            return NULL;
    }

    return current;
}

static equation_t *solution_with_bound_constants(const equation_t *solution, expr_bindings_t *bindings)
{
    expr_t *lhs;
    expr_t *rhs;
    equation_t *out;

    if (!solution)
        return NULL;

    lhs = substitute_bound_constants(equ_lhs(solution), bindings);
    rhs = substitute_bound_constants(equ_rhs(solution), bindings);
    if (!lhs || !rhs) {
        expr_free(lhs);
        expr_free(rhs);
        return NULL;
    }

    out = equ_new(lhs, rhs);
    expr_free(rhs);
    expr_free(lhs);
    return out;
}

static const char *solution_binding_name(expr_bindings_t *bindings, const equation_t *solution)
{
    const expr_t *lhs = equ_lhs(solution);

    if (!bindings || !lhs)
        return NULL;

    for (size_t i = 0u; i < expr_bindings_count(bindings); ++i) {
        const char *name = expr_bindings_name_at(bindings, i);
        expr_t *binding_expr = expr_bindings_expr_at(bindings, i);

        if (expr_bindings_is_constant_at(bindings, i) || !expr_struct_eq(binding_expr, lhs) || !name)
            continue;
        return name;
    }

    return NULL;
}

static size_t solution_binding_order(expr_bindings_t *bindings, const equation_t *solution)
{
    const expr_t *lhs = equ_lhs(solution);
    size_t count = bindings ? expr_bindings_count(bindings) : 0u;

    if (!bindings || !lhs)
        return count;

    for (size_t i = 0u; i < count; ++i) {
        expr_t *binding_expr = expr_bindings_expr_at(bindings, i);

        if (!expr_bindings_is_constant_at(bindings, i) && expr_struct_eq(binding_expr, lhs))
            return i;
    }

    return count;
}

static int compare_real_numbers(number_t a, number_t b)
{
    if (num_lt(a, b))
        return -1;
    if (num_gt(a, b))
        return 1;
    return 0;
}

static int compare_solution_values(number_t a, number_t b)
{
    bool a_numeric = num_is_finite(a) && !num_is_nan(a);
    bool b_numeric = num_is_finite(b) && !num_is_nan(b);
    bool a_real;
    bool b_real;
    int comparison = 0;

    if (a_numeric != b_numeric)
        return a_numeric ? -1 : 1;
    if (!a_numeric)
        return 0;

    a_real = num_is_real(a);
    b_real = num_is_real(b);
    if (a_real != b_real)
        return a_real ? -1 : 1;
    if (a_real)
        return compare_real_numbers(a, b);

    {
        number_t a_conjugate = num_conj(a);
        number_t b_conjugate = num_conj(b);
        number_t a_product = num_mul(a, a_conjugate);
        number_t b_product = num_mul(b, b_conjugate);
        number_t a_magnitude_squared = num_real_part(a_product);
        number_t b_magnitude_squared = num_real_part(b_product);

        comparison = compare_real_numbers(a_magnitude_squared, b_magnitude_squared);
        num_destroy(&b_magnitude_squared);
        num_destroy(&a_magnitude_squared);
        num_destroy(&b_product);
        num_destroy(&a_product);
        num_destroy(&b_conjugate);
        num_destroy(&a_conjugate);
    }

    if (comparison == 0) {
        number_t a_real_part = num_real_part(a);
        number_t b_real_part = num_real_part(b);

        comparison = compare_real_numbers(a_real_part, b_real_part);
        num_destroy(&b_real_part);
        num_destroy(&a_real_part);
    }

    if (comparison == 0) {
        number_t a_imaginary_part = num_imag_part(a);
        number_t b_imaginary_part = num_imag_part(b);

        comparison = -compare_real_numbers(a_imaginary_part, b_imaginary_part);
        num_destroy(&b_imaginary_part);
        num_destroy(&a_imaginary_part);
    }

    return comparison;
}

static int compare_solution_indices(const equation_solutions_t *solutions, expr_bindings_t *bindings, size_t a_index,
                                    size_t b_index)
{
    const equation_t *a_solution = equ_solutions_at(solutions, a_index);
    const equation_t *b_solution = equ_solutions_at(solutions, b_index);
    size_t a_binding = solution_binding_order(bindings, a_solution);
    size_t b_binding = solution_binding_order(bindings, b_solution);
    number_t a_value;
    number_t b_value;
    int comparison;

    if (a_binding != b_binding)
        return a_binding < b_binding ? -1 : 1;

    a_value = expr_eval(equ_rhs(a_solution));
    b_value = expr_eval(equ_rhs(b_solution));
    comparison = compare_solution_values(a_value, b_value);
    num_destroy(&b_value);
    num_destroy(&a_value);

    if (comparison != 0)
        return comparison;
    return a_index < b_index ? -1 : a_index > b_index;
}

static size_t *ordered_solution_indices(const equation_solutions_t *solutions, expr_bindings_t *bindings)
{
    size_t count = equ_solutions_count(solutions);
    size_t *indices = malloc(count * sizeof(*indices));

    if (!indices)
        return NULL;

    for (size_t i = 0u; i < count; ++i)
        indices[i] = i;

    for (size_t i = 1u; i < count; ++i) {
        size_t current = indices[i];
        size_t j = i;

        while (j > 0u && compare_solution_indices(solutions, bindings, current, indices[j - 1u]) < 0) {
            indices[j] = indices[j - 1u];
            j--;
        }
        indices[j] = current;
    }

    return indices;
}

static const equation_t *ordered_solution_at(const equation_solutions_t *solutions, const size_t *order, size_t index)
{
    return equ_solutions_at(solutions, order ? order[index] : index);
}

/* Complex storage has no blanket exactness flag; inspect both components without rounding. */
static bool solution_value_is_exact(number_t value)
{
    if (num_is_exact(value))
        return true;
    if (!num_is_finite(value) || num_is_real(value))
        return false;
    number_t real = num_real_part(value);
    number_t imaginary = num_imag_part(value);
    bool exact = num_is_exact(real) && num_is_exact(imaginary);

    num_destroy(&imaginary);
    num_destroy(&real);
    return exact;
}

static bool solution_conjugate_pair(const equation_solutions_t *solutions, const size_t *order, size_t index,
                                    number_t *value_out)
{
    const equation_t *first = ordered_solution_at(solutions, order, index);
    const equation_t *second = index + 1u < equ_solutions_count(solutions)
        ? ordered_solution_at(solutions, order, index + 1u) : NULL;
    number_t first_value = NUM_NAN;
    number_t second_value = NUM_NAN;
    bool paired = false;

    /* Sorting makes conjugates adjacent. Only literal numbers qualify; do not sample symbolic families. */
    if (first && second && expr_struct_eq(equ_lhs(first), equ_lhs(second)) &&
        expr_match_const_value(equ_rhs(first), &first_value) &&
        expr_match_const_value(equ_rhs(second), &second_value) &&
        num_is_finite(first_value) && !num_is_real(first_value) && num_is_finite(second_value)) {
        number_t first_real = num_real_part(first_value);
        number_t second_real = num_real_part(second_value);
        number_t first_imaginary = num_imag_part(first_value);
        number_t second_imaginary = num_imag_part(second_value);
        number_t negative_imaginary = num_neg(first_imaginary);

        /* num_eq permits a tolerance; component ordering requires identical stored values. */
        paired = num_cmp(first_real, second_real) == 0 && num_cmp(negative_imaginary, second_imaginary) == 0;
        num_destroy(&negative_imaginary);
        num_destroy(&second_imaginary);
        num_destroy(&first_imaginary);
        num_destroy(&second_real);
        num_destroy(&first_real);
        if (paired)
            *value_out = num_clone(first_value);
    }
    num_destroy(&second_value);
    num_destroy(&first_value);
    return paired;
}

static char *number_TeX_dup(number_t value)
{
    expr_t *constant = expr_new_const(value);
    char *text = constant ? expr_to_TeX_body(constant) : NULL;

    expr_free(constant);
    return text;
}

static char *solution_pair_rhs_text(number_t value, int precision, bool use_TeX)
{
    number_t real = num_real_part(value);
    number_t imaginary = num_imag_part(value);
    number_t magnitude = num_abs(imaginary);
    char *real_text = use_TeX ? number_TeX_dup(real) : number_precision_text_dup(real, precision);
    char *imaginary_text = use_TeX ? number_TeX_dup(magnitude) : number_precision_text_dup(magnitude, precision);
    char *text = NULL;

    if (real_text && imaginary_text) {
        if (strcmp(imaginary_text, "1") == 0)
            imaginary_text[0] = '\0';
        size_t size = strlen(real_text) + strlen(imaginary_text) + 32u;

        text = malloc(size);
        if (text)
            snprintf(text, size, "%s %s %s%s", real_text, use_TeX ? "\\pm" : "±", imaginary_text,
                     use_TeX && *imaginary_text ? "\\mkern-2mu i" : "i");
    }
    free(imaginary_text);
    free(real_text);
    num_destroy(&magnitude);
    num_destroy(&imaginary);
    num_destroy(&real);
    return text;
}

static char *solution_symbolic_pair_text(const equation_solutions_t *solutions, const size_t *order, size_t index,
                                         bool use_TeX)
{
    const equation_t *first = ordered_solution_at(solutions, order, index);
    const equation_t *second = index + 1u < equ_solutions_count(solutions)
        ? ordered_solution_at(solutions, order, index + 1u) : NULL;
    expr_t *real = NULL, *imaginary = NULL, *other_real = NULL, *other_imaginary = NULL;
    expr_t *negative = NULL, *scaled_real = NULL, *scaled_imaginary = NULL, *imaginary_unit = NULL, *term = NULL;
    const expr_t *numerator = NULL, *denominator = NULL, *other_numerator = NULL, *other_denominator = NULL;
    number_t literal = NUM_NAN, imaginary_value = NUM_NAN;
    bool has_imaginary = false, other_has_imaginary = false;
    char *real_text = NULL, *imaginary_text = NULL, *denominator_text = NULL, *text = NULL;

    number_t other_literal = NUM_NAN;
    bool numeric_pair = first && second && expr_match_const_value(equ_rhs(first), &literal) &&
                        expr_match_const_value(equ_rhs(second), &other_literal);
    bool exact_real_pair = numeric_pair && num_is_exact(literal) && num_is_real(literal) &&
                           num_is_exact(other_literal) && num_is_real(other_literal);
    num_destroy(&other_literal);
    if (first && second && (!numeric_pair || exact_real_pair)) {
        string_t *paired = equ_solution_pair_rhs_text(first, second, use_TeX ? style_LATEX : style_UNBOUND);
        if (paired) {
            text = dup_string(string_c_str(paired));
            string_free(paired);
            goto cleanup;
        }
    }
    /* Pair remaining closed complex expressions without comparing approximate values. */
    if (!first || !second || numeric_pair || !expr_struct_eq(equ_lhs(first), equ_lhs(second)) ||
        expr_has_unbound_parameters(equ_rhs(first), 0u, NULL) ||
        expr_has_unbound_parameters(equ_rhs(second), 0u, NULL) ||
        !expr_cartesian_parts_for_display(equ_rhs(first), &real, &imaginary, &has_imaginary) ||
        !expr_cartesian_parts_for_display(equ_rhs(second), &other_real, &other_imaginary, &other_has_imaginary) ||
        !has_imaginary || !other_has_imaginary)
        goto cleanup;
    expr_t *raw_negative = expr_neg(other_imaginary);
    negative = raw_negative ? expr_simplify(raw_negative) : NULL;
    expr_free(raw_negative);
    if (!negative || !expr_simplify_same_factor(real, other_real) ||
        !expr_simplify_same_factor(imaginary, negative))
        goto cleanup;
    imaginary_value = expr_eval(imaginary);
    if (!num_is_real(imaginary_value) || !num_is_finite(imaginary_value) || num_is_zero(imaginary_value))
        goto cleanup;
    if (num_sign(imaginary_value) < 0) {
        expr_t *positive = expr_neg(imaginary);
        expr_free(imaginary);
        imaginary = expr_simplify(positive);
        expr_free(positive);
    }

    if (expr_match_div_expr(equ_rhs(first), &numerator, &denominator) &&
        expr_match_div_expr(equ_rhs(second), &other_numerator, &other_denominator) &&
        expr_simplify_same_factor(denominator, other_denominator)) {
        expr_t *raw_real = expr_mul(real, denominator);
        expr_t *raw_imaginary = expr_mul(imaginary, denominator);
        scaled_real = raw_real ? expr_simplify(raw_real) : NULL;
        scaled_imaginary = raw_imaginary ? expr_simplify(raw_imaginary) : NULL;
        expr_free(raw_imaginary);
        expr_free(raw_real);
        denominator_text = use_TeX ? expr_to_TeX_body(denominator) : expr_text_dup(denominator, style_UNBOUND);
        if (!denominator_text)
            goto cleanup;
    } else {
        scaled_real = expr_clone(real);
        scaled_imaginary = expr_clone(imaginary);
    }
    imaginary_unit = expr_new_named_const(NUM_I, "i");
    num_destroy(&literal);
    bool unit = expr_match_const_value(scaled_imaginary, &literal) && num_is_one(literal);
    term = unit ? expr_clone(imaginary_unit) : expr_mul(imaginary_unit, scaled_imaginary);
    real_text = use_TeX ? expr_to_TeX_body(scaled_real) : expr_text_dup(scaled_real, style_UNBOUND);
    imaginary_text = use_TeX ? expr_to_TeX_body(term) : expr_text_dup(term, style_UNBOUND);
    if (!real_text || !imaginary_text)
        goto cleanup;
    size_t size = strlen(real_text) + strlen(imaginary_text) + (denominator_text ? strlen(denominator_text) : 0u) + 48u;
    text = malloc(size);
    if (text) {
        if (denominator_text)
            snprintf(text, size, use_TeX ? "\\frac{%s \\pm %s}{%s}" : "(%s ± %s)/%s",
                     real_text, imaginary_text, denominator_text);
        else
            snprintf(text, size, "%s %s %s", real_text, use_TeX ? "\\pm" : "±", imaginary_text);
    }

cleanup:
    free(denominator_text);
    free(imaginary_text);
    free(real_text);
    expr_free(term);
    expr_free(imaginary_unit);
    expr_free(scaled_imaginary);
    expr_free(scaled_real);
    expr_free(negative);
    expr_free(other_imaginary);
    expr_free(other_real);
    expr_free(imaginary);
    expr_free(real);
    num_destroy(&imaginary_value);
    num_destroy(&literal);
    return text;
}

static bool bindings_have_name(const expr_bindings_t *bindings, const char *name)
{
    size_t count = expr_bindings_count(bindings);

    for (size_t i = 0u; i < count; ++i)
        if (strcmp(expr_bindings_name_at(bindings, i), name) == 0)
            return true;
    return false;
}

static const char *solutions_integer_branch_parameter(const equation_solutions_t *solutions,
                                                      expr_bindings_t *bindings, const size_t *order,
                                                      const char *dependent)
{
    static const char *const preferences[] = {"n", "m", "k", "l", "j", "r"};
    size_t count = equ_solutions_count(solutions);
    size_t preferred = sizeof preferences / sizeof *preferences;
    bool available[sizeof preferences / sizeof *preferences];
    for (size_t i = 0; i < preferred; ++i)
        available[i] = !bindings_have_name(bindings, preferences[i]);
    /* Build each expression's symbol dictionary once: compact forms such as 4n are still dependencies. */
    for (size_t i = 0; preferred && i < count; ++i) {
        const equation_t *solution = ordered_solution_at(solutions, order, i);
        const char *name = dependent ? solution_binding_name(bindings, solution) : NULL;
        if (dependent && (!name || strcmp(name, dependent)))
            continue;
        expr_bindings_t *symbols = expr_bindings_from_expr_internal(equ_rhs(solution));
        for (size_t j = 0; j < preferred; ++j) {
            if (available[j] && expr_bindings_get(symbols, preferences[j])) {
                preferred = j;
                break;
            }
        }
        expr_bindings_free(symbols);
    }
    return preferred < sizeof preferences / sizeof *preferences ? preferences[preferred] : NULL;
}

/* Abbreviate large exact solution sets with one dependency-ordered set of native definitions. */
static bool print_abbreviated_solutions(const equation_solutions_t *solutions, const size_t *order, bool TeX)
{
    string_t *text = equ_solutions_compact_text(solutions, order, TeX ? style_LATEX : style_UNBOUND);
    if (!text)
        return false;
    printf("%s%s\n", TeX ? "solutions_TeX " : "display_solutions ", string_c_str(text));
    string_free(text);
    return true;
}

static void print_solutions(const equation_solutions_t *solutions, expr_bindings_t *bindings, const size_t *order,
                            int precision, bool compact)
{
    size_t count = equ_solutions_count(solutions);
    const char *heading = compact ? "display_solutions " : "solutions   ";

    if (compact && print_abbreviated_solutions(solutions, order, false))
        return;

    if (count == 0u) {
        printf("%s\n", heading);
        return;
    }

    for (size_t i = 0u; i < count; ++i) {
        const equation_t *solution = ordered_solution_at(solutions, order, i);
        const char *name = solution_binding_name(bindings, solution);
        number_t pair = NUM_NAN;
        bool paired = compact && name && solution_conjugate_pair(solutions, order, i, &pair);
        char *pair_text = paired ? solution_pair_rhs_text(pair, precision, false) : NULL;
        bool symbolic_pair = false;

        if (!pair_text && compact && name) {
            pair_text = solution_symbolic_pair_text(solutions, order, i, false);
            symbolic_pair = pair_text != NULL;
        }

        if (pair_text) {
            printf("%s%s %s %s\n", i == 0u ? heading : "            ", name,
                   symbolic_pair || solution_value_is_exact(pair) ? "=" : "≈", pair_text);
            free(pair_text);
            num_destroy(&pair);
            ++i;
            continue;
        }
        num_destroy(&pair);
        equation_t *display = solution_with_bound_constants(solution, bindings);
        const equation_t *shown = display ? display : solution;
        char *rhs_text = expr_text_dup(equ_rhs(shown), style_UNBOUND);
        char *text = equ_text_dup(shown, style_UNBOUND);

        if (name && rhs_text)
            printf("%s%s = %s\n", i == 0u ? heading : "            ", name, rhs_text);
        else
            printf("%s%s\n", i == 0u ? heading : "            ", text ? text : "(null)");
        equ_free(display);
        free(text);
        free(rhs_text);
    }
}

static void print_solution_TeX_rows(const equation_solutions_t *solutions, expr_bindings_t *bindings,
                                    const size_t *order, const char *first_separator, const char *dependent)
{
    size_t count = equ_solutions_count(solutions);
    size_t printed = 0;

    for (size_t i = 0u; i < count; ++i) {
        const equation_t *solution = ordered_solution_at(solutions, order, i);
        const char *name = solution_binding_name(bindings, solution);
        if (dependent && (!name || strcmp(name, dependent)))
            continue;
        number_t pair = NUM_NAN;
        bool paired = name && solution_conjugate_pair(solutions, order, i, &pair);
        char *pair_TeX = paired ? solution_pair_rhs_text(pair, 0, true) : NULL;
        bool symbolic_pair = false;

        if (!pair_TeX && name) {
            pair_TeX = solution_symbolic_pair_text(solutions, order, i, true);
            symbolic_pair = pair_TeX != NULL;
        }

        if (pair_TeX) {
            printf("%s%s &%s %s", printed++ == 0u ? first_separator : " \\\\\n", name,
                   symbolic_pair || solution_value_is_exact(pair) ? "=" : "\\approx", pair_TeX);
            free(pair_TeX);
            num_destroy(&pair);
            ++i;
            continue;
        }
        num_destroy(&pair);
        equation_t *display = solution_with_bound_constants(solution, bindings);
        const equation_t *shown = display ? display : solution;
        char *rhs_TeX = expr_TeX_body_dup(equ_rhs(shown));
        char *tex = equ_text_dup(shown, style_LATEX);

        if (name && rhs_TeX) {
            printf("%s", printed++ == 0u ? first_separator : " \\\\\n");
            print_aligned_equation_fragment(name, rhs_TeX);
        } else
            printf("%s%s", printed++ == 0u ? first_separator : " \\\\\n", tex ? tex : "\\text{null}");
        equ_free(display);
        free(tex);
        free(rhs_TeX);
    }
}

static void print_solutions_TeX(const equation_solutions_t *solutions, expr_bindings_t *bindings, const size_t *order)
{
    const char *branch_parameter;

    if (print_abbreviated_solutions(solutions, order, true))
        return;

    if (equ_solutions_count(solutions) == 0u) {
        /* With no solution rows, retain the problem's TeX and report the status in the Solutions card. */
        printf("solutions_TeX \n");
        return;
    }

    printf("solutions_TeX \\begin{aligned}");
    if (equ_solutions_family_note(solutions))
        printf("&\\text{Non-trivial zeros found} \\\\\n");
    print_solution_TeX_rows(solutions, bindings, order, " ", NULL);
    branch_parameter = solutions_integer_branch_parameter(solutions, bindings, order, NULL);
    if (branch_parameter)
        printf(" \\\\\n& %s \\in \\mathbb{Z}", branch_parameter);
    printf(" \\end{aligned}\n");
}

static void print_derivation_TeX(const char *equation_TeX, const equation_solutions_t *solutions,
                                 expr_bindings_t *bindings, const size_t *order)
{
    const char *equation_body = NULL;
    size_t equation_body_len = 0u;

    if (!equation_TeX || !strstr(equation_TeX, "\\sum_") || equ_solutions_count(solutions) == 0u ||
        !TeX_wrapped_aligned_body(equation_TeX, &equation_body, &equation_body_len)) {
        printf("derivation_TeX \n");
        return;
    }

    printf("derivation_TeX \\begin{aligned}[t]\n%.*s \\\\\n", (int)equation_body_len, equation_body);
    print_solution_TeX_rows(solutions, bindings, order, "", NULL);
    printf("\n\\end{aligned}\n");
}

static bool substitute_named_zero_if_present(expr_t **expr_io, const char *name)
{
    number_t zero_value;
    expr_t *needle;
    expr_t *zero;
    expr_t *next;
    char *before;
    char *after;
    bool changed = false;

    if (!expr_io || !*expr_io || !name)
        return false;

    before = expr_text_dup(*expr_io, style_UNBOUND);
    zero_value = num_create_from_long(0L);
    needle = expr_new_named_var(NUM_NAN, name);
    zero = expr_new_const(zero_value);
    num_destroy(&zero_value);
    next = (needle && zero) ? expr_substitute(*expr_io, needle, zero) : NULL;
    expr_free(needle);
    expr_free(zero);
    if (!next) {
        free(before);
        return false;
    }

    after = expr_text_dup(next, style_UNBOUND);
    changed = before && after && strcmp(before, after) != 0;
    free(before);
    free(after);

    expr_free(*expr_io);
    *expr_io = next;
    return changed;
}

static void sample_note(char *out, size_t capacity, bool sampled_k, bool sampled_branch, const char *branch_parameter)
{
    if (!out || capacity == 0u)
        return;
    if (sampled_k && sampled_branch)
        snprintf(out, capacity, "  (k = 0, %s = 0)", branch_parameter);
    else if (sampled_k)
        snprintf(out, capacity, "  (k = 0)");
    else if (sampled_branch)
        snprintf(out, capacity, "  (%s = 0)", branch_parameter);
    else
        out[0] = '\0';
}

static bool expr_is_integer_literal(const expr_t *expr)
{
    char *text = expr_text_dup(expr, style_UNBOUND);
    const char *cursor = text;
    bool is_integer = false;

    if (cursor && (*cursor == '+' || *cursor == '-'))
        cursor++;
    if (cursor && *cursor) {
        is_integer = true;
        for (; *cursor; ++cursor)
            if (!isdigit((unsigned char)*cursor)) {
                is_integer = false;
                break;
            }
    }
    free(text);
    return is_integer;
}

static number_t eval_solution_rhs_with_sampled_indices(const expr_t *rhs, const char *branch_parameter,
                                                       bool *sampled_k_out, bool *sampled_branch_out,
                                                       bool *exact_out)
{
    number_t value;

    if (sampled_k_out)
        *sampled_k_out = false;
    if (sampled_branch_out)
        *sampled_branch_out = false;
    if (exact_out)
        *exact_out = false;

    value = expr_eval(rhs);
    if (num_is_finite(value) && !num_is_nan(value)) {
        if (exact_out)
            *exact_out = solution_value_is_exact(value) || expr_is_integer_literal(rhs);
        return value;
    }

    {
        bool sampled_k = false;
        bool sampled_branch = false;
        expr_t *sampled = expr_clone(rhs);
        expr_t *simplified = sampled ? expr_display_simplified(sampled) : NULL;
        number_t sampled_value = simplified ? expr_eval(simplified) : num_new();

        if (num_is_finite(sampled_value) && !num_is_nan(sampled_value)) {
            if (exact_out)
                *exact_out = solution_value_is_exact(sampled_value) || expr_is_integer_literal(simplified);
            expr_free(simplified);
            expr_free(sampled);
            num_destroy(&value);
            return sampled_value;
        }
        expr_free(simplified);
        num_destroy(&sampled_value);

        sampled_k = branch_parameter && strcmp(branch_parameter, "k") != 0 &&
                    substitute_named_zero_if_present(&sampled, "k");
        sampled_branch = branch_parameter && substitute_named_zero_if_present(&sampled, branch_parameter);
        simplified = sampled ? expr_display_simplified(sampled) : NULL;
        sampled_value = simplified ? expr_eval(simplified) : num_new();

        if (exact_out)
            *exact_out = solution_value_is_exact(sampled_value) || num_is_integer(sampled_value) ||
                         expr_is_integer_literal(simplified);

        expr_free(simplified);
        expr_free(sampled);

        if (num_is_finite(sampled_value) && !num_is_nan(sampled_value)) {
            num_destroy(&value);
            if (sampled_k_out)
                *sampled_k_out = sampled_k;
            if (sampled_branch_out)
                *sampled_branch_out = sampled_branch;
            return sampled_value;
        }

        num_destroy(&sampled_value);
    }

    return value;
}

static string_t *solution_numerics(const equation_solutions_t *solutions, expr_bindings_t *bindings,
                                    const size_t *order, int precision, const char *prefix)
{
    size_t count = equ_solutions_count(solutions);
    const char *branch_parameter = solutions_integer_branch_parameter(solutions, bindings, order, NULL);
    string_t *text = string_new();
    if (!text)
        return NULL;

    if (count == 0u) {
        string_append_format(text, "%s\n", prefix);
        return text;
    }

    for (size_t i = 0u; i < count; ++i) {
        const equation_t *solution = ordered_solution_at(solutions, order, i);
        const char *name = solution_binding_name(bindings, solution);
        equation_t *display = solution_with_bound_constants(solution, bindings);
        const equation_t *shown = display ? display : solution;
        bool sampled_k = false;
        bool sampled_branch = false;
        bool exact = false;
        char note[64];
        number_t value = eval_solution_rhs_with_sampled_indices(equ_rhs(shown), branch_parameter, &sampled_k,
                                                                &sampled_branch, &exact);
        if (!num_is_finite(value)) {
            num_destroy(&value);
            equ_free(display);
            continue;
        }
        if (!strncmp(prefix, "numeric ", 8))
            string_append_format(text, "numeric_indices %zu\n", i);
        char *value_text = number_precision_text_dup(value, precision);
        const char *relation = exact ? "=" : "≈";

        sample_note(note, sizeof(note), sampled_k, sampled_branch, branch_parameter);

        /* Label every protocol row so decoding never exposes continuation padding in a result card. */
        if (name && value_text)
            string_append_format(text, "%s%s %s %s%s\n", prefix, name, relation, value_text, note);
        else
            string_append_format(text, "%s%s%s\n", prefix, value_text ? value_text : "(null)", note);

        free(value_text);
        num_destroy(&value);
        equ_free(display);
    }
    return text;
}

static void print_solution_numerics(const equation_solutions_t *solutions, expr_bindings_t *bindings,
                                    const size_t *order, int precision, const char *prefix)
{
    string_t *text = solution_numerics(solutions, bindings, order, precision, prefix);
    if (text)
        fputs(string_c_str(text), stdout);
    string_free(text);
}

/* Use finite native values only: never sample an arbitrary member of an infinite symbolic family for this view. */
static number_t *solution_plot_roots(const equation_solutions_t *solutions, expr_bindings_t *bindings,
                                      const size_t *order, size_t *root_count)
{
    *root_count = 0;
    size_t count = equ_solutions_count(solutions);
    if (!count || count > 256 || solutions_integer_branch_parameter(solutions, bindings, order, NULL))
        return NULL;
    number_t *roots = calloc(count, sizeof(*roots));
    bool nonreal = false;
    for (size_t i = 0; roots && i < count; ++i) {
        const equation_t *solution = ordered_solution_at(solutions, order, i);
        equation_t *display = solution_with_bound_constants(solution, bindings);
        number_t value = expr_eval(equ_rhs(display ? display : solution));
        if (num_is_finite(value)) {
            nonreal |= !num_is_real(value);
            roots[(*root_count)++] = value;
        } else {
            num_destroy(&value);
        }
        equ_free(display);
    }
    if (!nonreal) {
        for (size_t i = 0; i < *root_count; ++i)
            num_destroy(&roots[i]);
        free(roots);
        roots = NULL;
        *root_count = 0;
    }
    return roots;
}

/* Retain the solved affine graphs, rather than choosing a single integer member for later viewport requests. */
static size_t solution_plot_families(const equation_solutions_t *solutions, expr_bindings_t *bindings,
                                     const size_t *order, expr_t **families, string_t **parameters)
{
    size_t count = equ_solutions_count(solutions), filled = 0;
    const char *branch = solutions_integer_branch_parameter(solutions, bindings, order, NULL);
    if (!branch || !count || count > 16)
        return 0;
    for (size_t i = 0; i < count; ++i) {
        const equation_t *solution = ordered_solution_at(solutions, order, i);
        equation_t *display = solution_with_bound_constants(solution, bindings);
        families[i] = expr_clone(equ_rhs(display ? display : solution));
        parameters[i] = string_new_with(branch);
        ++filled;
        number_t origin = NUM_NAN, step = NUM_NAN;
        bool ok = families[i] && parameters[i] &&
                  lab_worker_integer_family(families[i], parameters[i], &origin, &step);
        num_destroy(&step);
        num_destroy(&origin);
        equ_free(display);
        if (!ok) {
            for (size_t j = 0; j < filled; ++j) {
                expr_free(families[j]);
                string_free(parameters[j]);
                families[j] = NULL;
                parameters[j] = NULL;
            }
            return 0;
        }
    }
    return filled;
}

/* Retain the finished solve before automatic plotting; numerical roots must not be recomputed just for a chart. */
static void prepare_equation_plot(const equation_t *equation, const equation_solutions_t *solutions,
                                  const char *input, const char *precision_text, int precision)
{
    expr_bindings_t *bindings = equ_bindings(equation);
    const char *axis = NULL;
    for (size_t i = 0; i < expr_bindings_count(bindings); ++i) {
        if (expr_bindings_is_constant_at(bindings, i))
            continue;
        if (axis)
            return;
        axis = expr_bindings_name_at(bindings, i);
    }
    if (!axis)
        return;
    size_t *order = ordered_solution_indices(solutions, bindings);
    string_t *numeric = equ_solutions_count(solutions)
        ? solution_numerics(solutions, bindings, order, precision, "plot_solutions ")
        : string_sprintf("plot_solutions %s\n", equ_solutions_proven_empty(solutions)
                                                   ? "No solutions." : "No explicit solutions found.");
    const char *keys[] = {input, axis, precision_text, "equation"};
    const expr_t *curves[] = {equ_lhs(equation), equ_rhs(equation)};
    char *TeX = equ_to_TeX_body_wrapped(equation, LAB_WORKER_EQUATION_LINE_LIMIT_LATEX);
    size_t root_count = 0;
    number_t *roots = solution_plot_roots(solutions, bindings, order, &root_count);
    expr_t *families[16] = {0};
    string_t *parameters[16] = {0};
    size_t family_count = solution_plot_families(solutions, bindings, order, families, parameters);
    if (numeric && TeX) {
        if (family_count)
            lab_worker_plot_prepared_emit(keys, input, TeX, (const expr_t *const *)families, parameters,
                                           family_count, true, numeric, NULL, 0);
        else
            lab_worker_plot_prepared_emit(keys, input, TeX, curves, NULL, 2, false, numeric, roots, root_count);
    }
    for (size_t i = 0; i < family_count; ++i) {
        expr_free(families[i]);
        string_free(parameters[i]);
    }
    for (size_t i = 0; i < root_count; ++i)
        num_destroy(&roots[i]);
    free(roots);
    free(TeX);
    string_free(numeric);
    free(order);
}

/* Retain worksheet-precision numerical solutions for reuse while only the viewport changes. */
string_t *lab_worker_equation_plot_solutions(const equation_t *equation, int precision,
                                             number_t **roots, size_t *root_count, expr_t **families,
                                             string_t **parameters, size_t *family_count)
{
    *family_count = 0;
    equation_solutions_t *solutions = equ_derive_solutions_with_context(equation, NULL);
    expr_bindings_t *bindings = equ_bindings(equation);
    string_t *text;
    if (solutions && equ_solutions_count(solutions)) {
        size_t *order = ordered_solution_indices(solutions, bindings);
        text = solution_numerics(solutions, bindings, order, precision, "plot_solutions ");
        *roots = solution_plot_roots(solutions, bindings, order, root_count);
        *family_count = solution_plot_families(solutions, bindings, order, families, parameters);
        free(order);
    } else {
        *roots = NULL;
        *root_count = 0;
        text = string_sprintf("plot_solutions %s\n", solutions && equ_solutions_proven_empty(solutions)
                                        ? "No solutions." : "No explicit solutions found.");
    }
    equ_solutions_free(solutions);
    return text;
}

/* Prefer time, then the conventional Cartesian abscissa, only for a two-variable relation. */
size_t lab_worker_equation_horizontal(const expr_bindings_t *bindings)
{
    size_t count = expr_bindings_count(bindings), indices[2], variables = 0;
    for (size_t i = 0; i < count; ++i) {
        if (expr_bindings_is_constant_at(bindings, i))
            continue;
        if (variables == 2)
            return count;
        indices[variables++] = i;
    }
    if (variables != 2)
        return count;
    static const char *const preferred[] = {"t", "x"};
    /* Two convention names and two coordinates, independent of the equation's spelling or operation. */
    for (size_t i = 0; i < sizeof preferred / sizeof *preferred; ++i)
        for (size_t j = 0; j < 2; ++j)
            if (!strcmp(expr_bindings_name_at(bindings, indices[j]), preferred[i]))
                return indices[j];
    return indices[0];
}

/* Use explicit dependent-coordinate solutions when available; retain all branches in the Solutions card. */
static void print_dependent_TeX(const equation_solutions_t *solutions, expr_bindings_t *bindings, const size_t *order)
{
    size_t horizontal = lab_worker_equation_horizontal(bindings), count = expr_bindings_count(bindings);
    if (horizontal == count)
        return;
    const char *dependent = NULL;
    for (size_t i = 0; i < count; ++i)
        if (i != horizontal && !expr_bindings_is_constant_at(bindings, i))
            dependent = expr_bindings_name_at(bindings, i);
    bool found = false;
    for (size_t i = 0; i < equ_solutions_count(solutions); ++i) {
        const char *name = solution_binding_name(bindings, equ_solutions_at(solutions, i));
        found |= name && dependent && !strcmp(name, dependent);
    }
    if (found) {
        printf("display_TeX \\begin{aligned}");
        print_solution_TeX_rows(solutions, bindings, order, " ", dependent);
        const char *branch = solutions_integer_branch_parameter(solutions, bindings, order, dependent);
        if (branch)
            printf(" \\\\\n& %s \\in \\mathbb{Z}", branch);
        printf(" \\end{aligned}\n");
    }
}

/* Keep original worksheet bindings available even when the plot uses a temporary numerical member. */
void lab_worker_equation_bindings(const equation_t *equation)
{
    expr_bindings_t *bindings = equ_bindings(equation);
    size_t horizontal = lab_worker_equation_horizontal(bindings);
    size_t count = expr_bindings_count(bindings), variables = 0, input = count;
    const expr_t *height = lab_worker_equation_height(equation, equ_lhs(equation)) ? equ_lhs(equation) :
                           lab_worker_equation_height(equation, equ_rhs(equation)) ? equ_rhs(equation) : NULL;
    /* For an explicit three-coordinate graph, start on an input axis rather than its authored height symbol. */
    for (size_t i = 0; height && i < count; ++i) {
        if (expr_bindings_is_constant_at(bindings, i))
            continue;
        ++variables;
        if (input == count && expr_bindings_expr_at(bindings, i) != height)
            input = i;
    }
    if (horizontal == count && variables == 3)
        horizontal = input;

    /* Emit the horizontal coordinate first, then each remaining binding in native order. */
    for (size_t position = 0u; position < expr_bindings_count(bindings); ++position) {
        size_t i = horizontal < expr_bindings_count(bindings)
                       ? (position == 0 ? horizontal : position <= horizontal ? position - 1 : position) : position;
        const char *name = expr_bindings_name_at(bindings, i);
        expr_t *binding = expr_bindings_expr_at(bindings, i);
        if (!name || !binding)
            continue;

        char *value_text = expr_binding_value_to_string(binding);
        expr_t *named = expr_new_named_var(NUM_NAN, name);
        char *expression_name = named ? expr_to_string(named, style_UNBOUND) : NULL;
        printf("binding     %s\t%s\t%s\n", expr_bindings_is_constant_at(bindings, i) ? "constant" : "variable",
               expression_name ? expression_name : name, value_text ? value_text : "NAN");
        free(expression_name);
        expr_free(named);
        free(value_text);
    }
}

static void print_equation_fields(const equation_t *equation, const equation_solutions_t *solutions,
                                  expr_bindings_t *bindings, const char *input, const char *status, int precision)
{
    expr_t *residual = equ_residual(equation);
    expr_t *display_residual = residual ? expr_display_simplified(residual) : NULL;
    equation_t *display_equation = display_expanded_equation(equation);
    const equation_t *shown_equation = display_equation ? display_equation : equation;
    number_t residual_value = residual ? expr_eval(residual) : num_new();
    int old_precision = expr_set_number_precision_local(precision > 0 ? precision : -1);
    char *equation_text = equ_text_dup(equation, style_EXPRESSION);
    char *unbound_text = equ_text_dup(shown_equation, style_UNBOUND);
    char *function_text = equ_text_dup(shown_equation, style_FUNCTION);
    char *tex = equation_display_TeX_dup(shown_equation);
    char *residual_text = display_residual ? expr_text_dup(display_residual, style_UNBOUND) : NULL;
    char *residual_value_text = number_text_dup(residual_value);
    size_t *solution_order = ordered_solution_indices(solutions, bindings);

    printf("input       %s\n", input ? input : "");
    printf("equation    %s\n", equation_text ? equation_text : "");
    printf("unbound     %s\n", unbound_text ? unbound_text : "");
    printf("function    %s\n", function_text ? function_text : "");
    printf("tex         %s\n", tex ? tex : "");
    printf("residual    %s\n", residual_text ? residual_text : "");
    printf("error       %s\n", residual_value_text ? residual_value_text : "");
    printf("status      %s\n", status ? status : "unsolved");
    printf("search_note %s\n", equ_solutions_search_note(solutions) ? equ_solutions_search_note(solutions) : "");
    printf("family_note %s\n", equ_solutions_family_note(solutions) ? equ_solutions_family_note(solutions) : "");
    printf("interpretation_note %s\n", equ_interpretation_note(equation) ? equ_interpretation_note(equation) : "");
    lab_worker_equation_bindings(equation);
    print_solutions(solutions, bindings, solution_order, precision, false);
    print_solutions(solutions, bindings, solution_order, precision, true);
    print_solutions_TeX(solutions, bindings, solution_order);
    print_dependent_TeX(solutions, bindings, solution_order);
    print_derivation_TeX(tex, solutions, bindings, solution_order);
    print_solution_numerics(solutions, bindings, solution_order, precision, "numeric     ");

    free(solution_order);
    free(residual_value_text);
    free(residual_text);
    free(tex);
    free(function_text);
    free(unbound_text);
    free(equation_text);
    equ_free(display_equation);
    expr_free(display_residual);
    num_destroy(&residual_value);
    expr_free(residual);
    expr_set_number_precision_local(old_precision);
}

/* Validate through the native relation scanner before paging and ordinary parsing can duplicate diagnostics. */
static const char *equation_input_error(const char *input)
{
    string_t *text = string_new_with(input);
    string_view_t body, bindings;
    bool has_bindings = false;
    const char *error = NULL;
    if (!text || !equ_input_parts(text, &body, &bindings, &has_bindings)) {
        error = "Check the equation's brackets and binding declarations.";
    } else {
        size_t offset = 0u;
        equ_input_relation_t relation, extra;
        int found = equ_input_next_relation(body, &offset, &relation);
        if (found == 0) {
            error = "Enter an equation with '=' or '=='. To evaluate a formula, use Expression mode.";
        } else if (found < 0) {
            error = "Check the equation's brackets and binding declarations.";
        } else if (relation.kind != EQU_RELATION_EQUAL || equ_input_next_relation(body, &offset, &extra) != 0) {
            error = "Use one '=' or '==' between the two sides of the equation.";
        } else {
            size_t right = relation.position + relation.width;
            if (string_view_is_empty(string_view_trim(string_view_slice(body, 0u, relation.position))) ||
                string_view_is_empty(string_view_trim(string_view_slice(body, right, string_view_length(body) - right))))
                error = "Enter an expression on both sides of '='.";
        }
    }
    string_free(text);
    return error;
}

/* Execute this built-in calculation mode in a fresh server child process. */
int lab_worker_equation(int argc, char **argv)
{
    const char *input = argc > 1 ? argv[1] : "{ 2*x + 3 = 7 | x = NAN }";
    const char *input_error = equation_input_error(input);
    if (input_error) {
        printf("error       %s\n", input_error);
        return 1;
    }
    if (argc >= 5 && !strcmp(argv[3], "--solution-pages")) {
        int paged = lab_worker_equation_pages(argc, argv);
        if (paged != 2 || strcmp(argv[4], "0"))
            return paged;
        /* Ordinary equations and explicit starting bindings retain their existing solver. */
        if (argc > 5 && !strcmp(argv[5], "--plot-cache")) {
            char *ordinary[] = {argv[0], argv[1], argv[2], "--plot-cache", NULL};
            return lab_worker_equation(4, ordinary);
        }
        argc = 3;
    }
    int precision = argc > 2 ? atoi(argv[2]) : 64;
    equation_t *equation;
    equation_solutions_t *solutions = NULL;
    const char *status = "unsolved";
    int rc = 0;

    if (precision > 0)
        lab_worker_set_precision(precision);

    equation = equ_from_string(input);
    if (!equation) {
        printf("error       Could not read the equation. Check both expressions and their brackets.\n");
        return 1;
    }

    solutions = equ_derive_solutions_with_context(equation, NULL);
    if (!solutions)
        rc = 1;
    else if (equ_solutions_count(solutions) > 0u)
        status = "solved";
    else if (equ_solutions_proven_empty(solutions))
        status = "no solutions";

    if (rc == 0) {
        print_equation_fields(equation, solutions, equ_bindings(equation), input, status, precision);
        if (argc == 4 && !strcmp(argv[3], "--plot-cache"))
            prepare_equation_plot(equation, solutions, input, argv[2], precision);
    } else
        fprintf(stderr, "could not solve equation\n");

    equ_solutions_free(solutions);
    equ_free(equation);
    return rc;
}
