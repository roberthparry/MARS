/**
 * @file integrator_mp.c
 * @brief Precision-aware adaptive numerical integration.
 *
 * Evaluates expressions through number_t arithmetic and adaptively subdivides intervals, including nested
 * multidimensional evaluation. Error estimates and work limits control termination; they do not make divergent
 * integrals convergent. Nested tanh-sinh refinements reuse individual interior-node contributions at full working
 * precision, while retaining logical work accounting and partial-level truncation. Gauss--Kronrod refinement
 * uses the shared priority queue to select the largest error, retaining interval-index ordering for ties.
 *
 * This is part of the integrator_t implementation. Callers configure opaque integrator handles and inspect completion or error
 * information rather than relying on a particular internal algorithm.
 */

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "priority_queue-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#define MARS_INTEGRATOR_INTERNAL_ACCESS
#include "integrator_internal.h"

typedef struct {
    number_t a;
    number_t b;
    number_t result;
    number_t error;
} mp_subinterval_t;

static int mp_interval_priority(const void *left, const void *right, void *context)
{
    size_t a = *(const size_t *)left, b = *(const size_t *)right;
    mp_subinterval_t *const *intervals = context;
    int order = num_cmp((*intervals)[a].error, (*intervals)[b].error);
    return order ? order : (a < b) - (a > b);
}

typedef int (*mp_eval_fn)(void *ctx, const number_t x, number_t *out);

typedef struct {
    integrator_t *ig;
    expr_t *expr;
    size_t ndim;
    expr_t *const *vars;
    const number_t *lo;
    const number_t *hi;
} mp_multi_ctx_t;

static void mp_subinterval_clear(mp_subinterval_t *interval)
{
    if (!interval)
        return;
    num_destroy(&interval->a);
    num_destroy(&interval->b);
    num_destroy(&interval->result);
    num_destroy(&interval->error);
}

static void intg_expr_set_val_num(expr_t *expr, number_t x)
{
    expr_set_val(expr, x);
}

static int intg_expr_eval_num_real(const expr_t *expr, number_t *out)
{
    number_t value;

    if (!out)
        return -1;

    value = expr_eval(expr);
    if (!num_is_real(value) || !num_is_finite(value)) {
        num_destroy(&value);
        return -1;
    }

    *out = value;
    return 0;
}

static number_t mp_midpoint(const number_t a, const number_t b)
{
    number_t sum = num_add(a, b);
    number_t mid = num_mul(sum, NUM_HALF);

    num_destroy(&sum);
    return mid;
}

static number_t mp_num_from_decimal(const char *text)
{
    return num_create_from_string(text);
}

static int mp_gk_pair_index(size_t kronrod_index)
{
    switch (kronrod_index) {
        case 1u:
            return 0;
        case 3u:
            return 1;
        case 5u:
            return 2;
        case 7u:
            return 3;
        default:
            return -1;
    }
}

static int mp_eval_at(expr_t *expr, expr_t *x_var, const number_t x, number_t *out)
{
    if (!expr || !x_var || !out)
        return -1;

    intg_expr_set_val_num(x_var, x);
    return intg_expr_eval_num_real(expr, out);
}

static int mp_interval_init_eval(mp_eval_fn eval, void *ctx, const number_t a, const number_t b, mp_subinterval_t *out)
{
    static const char *xgk_text[8] = {"0.991455371120812639206854697526329", "0.949107912342758524526189684047851",
                                      "0.864864423359769072789712788640926", "0.741531185599394439863864773280788",
                                      "0.586087235467691130294144838258730", "0.405845151377397166906606412076961",
                                      "0.207784955007898467600689403773245", "0"};
    static const char *wg_text[4] = {"0.129484966168869693270611432679082", "0.279705391489276667901467771423780",
                                     "0.381830050505118944950369775488975", "0.417959183673469387755102040816327"};
    static const char *wgk_text[8] = {"0.022935322010529224963732008058970", "0.063092092629978553290700663189204",
                                      "0.104790010322250183839876322541518", "0.140653259715525918745189590510238",
                                      "0.169004726639267902826583426598550", "0.190350578064785409913256402421014",
                                      "0.204432940075298892414161999234649", "0.209482141084727828012999174891714"};
    number_t center = NUM_ZERO;
    number_t half = NUM_ZERO;
    number_t half_abs = NUM_ZERO;
    number_t kronrod_sum = num_clone(NUM_ZERO);
    number_t gauss_sum = num_clone(NUM_ZERO);
    number_t f_center = NUM_ZERO;
    number_t center_weight = NUM_ZERO;
    number_t center_gauss_weight = NUM_ZERO;
    number_t center_term = NUM_ZERO;
    number_t center_gauss_term = NUM_ZERO;
    number_t diff = NUM_ZERO;
    number_t result = NUM_ZERO;
    number_t error = NUM_ZERO;
    int rc = -1;

    if (!eval || !out)
        goto cleanup;

    num_destroy(&center);
    center = mp_midpoint(a, b);
    {
        number_t width = num_sub(b, a);

        num_destroy(&half);
        half = num_mul(width, NUM_HALF);
        num_destroy(&width);
    }
    num_destroy(&half_abs);
    half_abs = num_abs(half);

    if (eval(ctx, center, &f_center) != 0)
        goto cleanup;

    num_destroy(&center_weight);
    center_weight = mp_num_from_decimal(wgk_text[7]);
    num_destroy(&center_gauss_weight);
    center_gauss_weight = mp_num_from_decimal(wg_text[3]);
    num_destroy(&center_term);
    center_term = num_mul(center_weight, f_center);
    num_destroy(&center_gauss_term);
    center_gauss_term = num_mul(center_gauss_weight, f_center);
    num_destroy(&kronrod_sum);
    kronrod_sum = center_term;
    center_term = NUM_ZERO;
    num_destroy(&gauss_sum);
    gauss_sum = center_gauss_term;
    center_gauss_term = NUM_ZERO;

    for (size_t i = 0u; i < 7u; ++i) {
        number_t node = mp_num_from_decimal(xgk_text[i]);
        number_t wk = mp_num_from_decimal(wgk_text[i]);
        number_t offset = num_mul(half, node);
        number_t x_left = num_sub(center, offset);
        number_t x_right = num_add(center, offset);
        number_t f_left = NUM_ZERO;
        number_t f_right = NUM_ZERO;
        number_t f_sum = NUM_ZERO;
        number_t k_term = NUM_ZERO;

        if (eval(ctx, x_left, &f_left) != 0 || eval(ctx, x_right, &f_right) != 0) {
            num_destroy(&k_term);
            num_destroy(&f_sum);
            num_destroy(&f_right);
            num_destroy(&f_left);
            num_destroy(&x_right);
            num_destroy(&x_left);
            num_destroy(&offset);
            num_destroy(&wk);
            num_destroy(&node);
            goto cleanup;
        }

        num_destroy(&f_sum);
        f_sum = num_add(f_left, f_right);
        num_destroy(&k_term);
        k_term = num_mul(wk, f_sum);
        {
            number_t next_k = num_add(kronrod_sum, k_term);
            num_destroy(&kronrod_sum);
            kronrod_sum = next_k;
        }

        {
            int gauss_index = mp_gk_pair_index(i);
            if (gauss_index >= 0) {
                number_t wg = mp_num_from_decimal(wg_text[(size_t)gauss_index]);
                number_t g_term = num_mul(wg, f_sum);
                number_t next_g = num_add(gauss_sum, g_term);

                num_destroy(&gauss_sum);
                gauss_sum = next_g;
                num_destroy(&g_term);
                num_destroy(&wg);
            }
        }

        num_destroy(&k_term);
        num_destroy(&f_sum);
        num_destroy(&f_right);
        num_destroy(&f_left);
        num_destroy(&x_right);
        num_destroy(&x_left);
        num_destroy(&offset);
        num_destroy(&wk);
        num_destroy(&node);
    }

    num_destroy(&result);
    result = num_mul(kronrod_sum, half);
    num_destroy(&diff);
    diff = num_sub(kronrod_sum, gauss_sum);
    {
        number_t abs_diff = num_abs(diff);

        num_destroy(&error);
        error = num_mul(abs_diff, half_abs);
        num_destroy(&abs_diff);
    }

    mp_subinterval_clear(out);
    out->a = num_clone(a);
    out->b = num_clone(b);
    out->result = result;
    out->error = error;
    result = NUM_ZERO;
    error = NUM_ZERO;
    rc = 0;

cleanup:
    num_destroy(&error);
    num_destroy(&result);
    num_destroy(&diff);
    num_destroy(&center_gauss_term);
    num_destroy(&center_term);
    num_destroy(&center_gauss_weight);
    num_destroy(&center_weight);
    num_destroy(&f_center);
    num_destroy(&gauss_sum);
    num_destroy(&kronrod_sum);
    num_destroy(&half_abs);
    num_destroy(&half);
    num_destroy(&center);
    return rc;
}

static int mp_interval_split_eval(mp_eval_fn eval, void *ctx, const mp_subinterval_t *src, mp_subinterval_t *left,
                                  mp_subinterval_t *right)
{
    number_t m = NUM_ZERO;
    int rc = -1;

    if (!eval || !src || !left || !right)
        goto cleanup;

    num_destroy(&m);
    m = mp_midpoint(src->a, src->b);
    if (mp_interval_init_eval(eval, ctx, src->a, m, left) != 0 ||
        mp_interval_init_eval(eval, ctx, m, src->b, right) != 0) {
        mp_subinterval_clear(left);
        mp_subinterval_clear(right);
        goto cleanup;
    }

    rc = 0;

cleanup:
    num_destroy(&m);
    return rc;
}

static number_t mp_tolerance_threshold(number_t abs_tol, number_t rel_tol, const number_t value)
{
    number_t threshold = num_clone(abs_tol);
    number_t abs_value = num_abs(value);
    number_t relative = num_mul(rel_tol, abs_value);

    if (num_gt(relative, threshold)) {
        num_destroy(&threshold);
        threshold = relative;
        relative = NUM_ZERO;
    }

    num_destroy(&relative);
    num_destroy(&abs_value);
    return threshold;
}

typedef struct {
    number_t contribution;
    number_t absolute_term;
} mp_tanh_sinh_node_t;

typedef struct {
    mp_tanh_sinh_node_t *nodes;
    size_t count;
} mp_tanh_sinh_cache_t;

/* Only successfully evaluated interior nodes own numbers in the cache. */
static void mp_tanh_sinh_cache_clear(mp_tanh_sinh_cache_t *cache)
{
    for (size_t i = 0u; i < cache->count; ++i) {
        num_destroy(&cache->nodes[i].absolute_term);
        num_destroy(&cache->nodes[i].contribution);
    }
    free(cache->nodes);
    cache->nodes = NULL;
    cache->count = 0u;
}

/* Return one for a rounded endpoint, zero for an interior node, or minus one for evaluation failure. */
static int mp_tanh_sinh_node_eval(mp_eval_fn eval, void *ctx, const number_t center, const number_t half_width,
                                  const number_t a, const number_t b, const number_t pi_over_two,
                                  const number_t h, size_t k, mp_tanh_sinh_node_t *node)
{
    number_t k_num = num_create_from_long((long)k);
    number_t t = num_mul(h, k_num);
    number_t sh = num_sinh(t);
    number_t scaled_sh = num_mul(pi_over_two, sh);
    number_t u = num_tanh(scaled_sh);
    number_t ch = num_cosh(t);
    number_t cosh_scaled = num_cosh(scaled_sh);
    number_t denom = num_sqr(cosh_scaled);
    number_t numerator = num_mul(pi_over_two, ch);
    number_t weight_core = num_div(numerator, denom);
    number_t width_weight = num_mul(weight_core, half_width);
    number_t weight = num_mul(width_weight, h);
    number_t x_offset = num_mul(half_width, u);
    number_t x_pos = num_add(center, x_offset);
    number_t x_neg = num_sub(center, x_offset);
    number_t f_pos = NUM_ZERO;
    number_t f_neg = NUM_ZERO;
    int status = -1;

    /* The map is open: never evaluate or cache rounded endpoints. */
    if (num_cmp(x_pos, a) == 0 || num_cmp(x_pos, b) == 0 ||
        num_cmp(x_neg, a) == 0 || num_cmp(x_neg, b) == 0) {
        status = 1;
        goto cleanup;
    }
    if (eval(ctx, x_pos, &f_pos) != 0 || (k > 0u && eval(ctx, x_neg, &f_neg) != 0))
        goto cleanup;

    if (k == 0u) {
        node->contribution = num_mul(weight, f_pos);
    } else {
        number_t pair_sum = num_add(f_pos, f_neg);
        node->contribution = num_mul(weight, pair_sum);
        num_destroy(&pair_sum);
    }

    /* Opposite signs at the two tails must not cancel the error estimate. */
    number_t abs_pos = num_abs(f_pos);
    number_t abs_neg = num_abs(f_neg);
    number_t abs_pair = num_add(abs_pos, abs_neg);
    number_t abs_weight = num_abs(weight);
    node->absolute_term = num_mul(abs_pair, abs_weight);
    num_destroy(&abs_weight);
    num_destroy(&abs_pair);
    num_destroy(&abs_neg);
    num_destroy(&abs_pos);
    status = 0;

cleanup:
    num_destroy(&f_neg);
    num_destroy(&f_pos);
    num_destroy(&x_neg);
    num_destroy(&x_pos);
    num_destroy(&x_offset);
    num_destroy(&weight);
    num_destroy(&width_weight);
    num_destroy(&weight_core);
    num_destroy(&numerator);
    num_destroy(&denom);
    num_destroy(&cosh_scaled);
    num_destroy(&ch);
    num_destroy(&u);
    num_destroy(&scaled_sh);
    num_destroy(&sh);
    num_destroy(&t);
    num_destroy(&k_num);
    return status;
}

static int mp_tanh_sinh_sum_for_h(mp_eval_fn eval, void *ctx, integrator_t *ig,
                                  const number_t center, const number_t half_width,
                                  const number_t a, const number_t b,
                                  const number_t pi_over_two, const number_t h, const number_t term_tolerance,
                                  size_t min_steps, int max_steps, const mp_tanh_sinh_cache_t *previous,
                                  mp_tanh_sinh_cache_t *current, number_t *sum_out, number_t *last_term_out,
                                  size_t *used_steps_out)
{
    number_t sum = num_clone(NUM_ZERO);
    number_t last_term = num_clone(NUM_ZERO);
    size_t used_steps = 0u;
    int quiet_count = 0;
    int status = 1;

    if (!eval || !sum_out || !last_term_out || max_steps < 0 ||
        (size_t)max_steps + 1u > SIZE_MAX / sizeof(*current->nodes))
        goto fail;
    /* Each level is bounded by its remaining logical budget; only two levels are retained. */
    current->nodes = malloc(((size_t)max_steps + 1u) * sizeof(*current->nodes));
    if (!current->nodes)
        goto fail;

    for (size_t k = 0u; k <= (size_t)max_steps; ++k) {
        if (!intg_checkpoint(ig, 0))
            goto fail;
        mp_tanh_sinh_node_t node;
        if (!(k % 2u) && k / 2u < previous->count) {
            /* Halving h leaves this node's coordinate unchanged and halves its weight.
             * Reuse individual nodes, not the previous sum: a final capped level may
             * cover only a prefix of the preceding transformed interval. */
            node.contribution = num_mul(previous->nodes[k / 2u].contribution, NUM_HALF);
            node.absolute_term = num_mul(previous->nodes[k / 2u].absolute_term, NUM_HALF);
        } else {
            int node_status = mp_tanh_sinh_node_eval(eval, ctx, center, half_width, a, b, pi_over_two, h, k, &node);
            if (node_status != 0) {
                if (node_status > 0 && used_steps > 0u)
                    break;
                goto fail;
            }
        }
        current->nodes[current->count++] = node;
        number_t next_sum = num_add(sum, node.contribution);
        num_destroy(&sum);
        sum = next_sum;
        num_destroy(&last_term);
        last_term = num_clone(node.absolute_term);
        /* Cached nodes still consume the same logical work units as fresh nodes. */
        used_steps = k + 1u;

        if (num_lt(node.absolute_term, term_tolerance)) {
            quiet_count += 1;
            if (quiet_count >= 4 && used_steps >= min_steps) {
                status = 0;
                break;
            }
        } else {
            quiet_count = 0;
        }
    }

    *sum_out = sum;
    *last_term_out = last_term;
    if (used_steps_out)
        *used_steps_out = used_steps;
    return status;

fail:
    num_destroy(&last_term);
    num_destroy(&sum);
    return -1;
}

static int mp_tanh_sinh_integral(mp_eval_fn eval, void *ctx, integrator_t *ig,
                                 number_t a, number_t b, number_t abs_tol, number_t rel_tol,
                                 size_t max_intervals, number_t *result_out, number_t *error_out, size_t *steps_out)
{
    number_t ab_sum = num_add(a, b);
    number_t width = num_sub(b, a);
    number_t half_width = num_mul(width, NUM_HALF);
    number_t center = num_mul(ab_sum, NUM_HALF);
    number_t pi_over_two = num_const_prec_digits(NUM_PI_2, num_get_default_prec_digits() + 16u);
    number_t h = num_clone(NUM_ONE);
    number_t term_scale = num_create_from_string("1e-4");
    number_t term_tolerance = num_mul(abs_tol, term_scale);
    number_t sum = NUM_ZERO;
    number_t previous_sum = NUM_ZERO;
    number_t last_term = num_clone(NUM_ZERO);
    number_t error = NUM_ZERO;
    number_t best_sum = NUM_ZERO;
    number_t best_error = NUM_ZERO;
    bool have_best = false;
    size_t used_steps = 0u;
    int refine_limit = 2;
    int status = 1;
    mp_tanh_sinh_cache_t previous_nodes = {0};
    mp_tanh_sinh_cache_t current_nodes = {0};

    if (!eval || !result_out || !error_out) {
        status = -1;
        goto cleanup;
    }

    for (size_t capacity = max_intervals; capacity > 1u; capacity /= 2u)
        ++refine_limit;

    for (int level = 0; level < refine_limit; ++level) {
        if (!intg_report(ig, "integration.tanh_sinh", (uint64_t)level)) {
            status = -1;
            goto cleanup;
        }
        number_t level_sum = NUM_ZERO;
        number_t level_last_term = NUM_ZERO;
        number_t threshold = NUM_ZERO;
        size_t level_steps = 0u;
        size_t remaining_steps = used_steps < max_intervals ? max_intervals - used_steps : 0u;
        int level_max_steps;
        if (remaining_steps == 0u) {
            num_destroy(&threshold);
            num_destroy(&level_last_term);
            num_destroy(&level_sum);
            break;
        }
        /* Halving h must not halve the covered transformed interval. */
        size_t level_capacity = 8u;
        for (int refinement = 0; refinement < level && level_capacity < remaining_steps; ++refinement) {
            if (level_capacity > SIZE_MAX / 2u) {
                level_capacity = remaining_steps;
                break;
            }
            level_capacity *= 2u;
        }
        level_max_steps = level_capacity > INT_MAX ? INT_MAX : (int)level_capacity;
        if (remaining_steps <= (size_t)level_max_steps)
            level_max_steps = (int)remaining_steps - 1;
        size_t level_min_steps = (size_t)level_max_steps + 1u;
        int sum_status =
            mp_tanh_sinh_sum_for_h(eval, ctx, ig, center, half_width, a, b, pi_over_two, h, term_tolerance, level_min_steps,
                                   level_max_steps, &previous_nodes, &current_nodes, &level_sum, &level_last_term,
                                   &level_steps);

        if (sum_status < 0) {
            num_destroy(&threshold);
            num_destroy(&level_last_term);
            num_destroy(&level_sum);
            status = -1;
            goto cleanup;
        }

        mp_tanh_sinh_cache_clear(&previous_nodes);
        previous_nodes = current_nodes;
        current_nodes = (mp_tanh_sinh_cache_t){0};

        num_destroy(&sum);
        sum = level_sum;
        num_destroy(&last_term);
        last_term = level_last_term;
        used_steps += level_steps;

        if (!num_is_nan(previous_sum)) {
            number_t delta_raw = num_sub(sum, previous_sum);
            number_t delta = num_abs(delta_raw);

            num_destroy(&error);
            error = num_gt(delta, last_term) ? num_clone(delta) : num_clone(last_term);
            num_destroy(&threshold);
            threshold = mp_tolerance_threshold(abs_tol, rel_tol, sum);

            if (!have_best || num_lt(error, best_error)) {
                num_destroy(&best_sum);
                best_sum = num_clone(sum);
                num_destroy(&best_error);
                best_error = num_clone(error);
                have_best = true;
            }

            if (num_le(error, threshold)) {
                status = 0;
            }

            num_destroy(&delta);
            num_destroy(&delta_raw);
        }

        num_destroy(&threshold);
        if (status == 0)
            break;
        if (used_steps >= max_intervals)
            break;

        num_destroy(&previous_sum);
        previous_sum = num_clone(sum);

        {
            number_t next_h = num_mul(h, NUM_HALF);

            num_destroy(&h);
            h = next_h;
        }

        if (sum_status > 0 && used_steps >= max_intervals)
            break;
    }

    if (num_is_nan(error)) {
        num_destroy(&error);
        error = num_clone(last_term);
    }

    *result_out = num_clone(have_best ? best_sum : sum);
    *error_out = num_clone(have_best ? best_error : error);
    if (steps_out)
        *steps_out = used_steps > 0u ? used_steps : 1u;

cleanup:
    mp_tanh_sinh_cache_clear(&current_nodes);
    mp_tanh_sinh_cache_clear(&previous_nodes);
    num_destroy(&best_error);
    num_destroy(&best_sum);
    num_destroy(&error);
    num_destroy(&last_term);
    num_destroy(&previous_sum);
    num_destroy(&sum);
    num_destroy(&term_tolerance);
    num_destroy(&term_scale);
    num_destroy(&h);
    num_destroy(&pi_over_two);
    num_destroy(&center);
    num_destroy(&half_width);
    num_destroy(&width);
    num_destroy(&ab_sum);
    return status;
}

static number_t mp_default_tolerance_from_precision(void)
{
    char text[64];
    size_t digits = num_get_default_prec_digits();
    size_t target_digits = digits > 20u ? digits - 20u : digits;

    if (target_digits < 27u)
        target_digits = 27u;
    snprintf(text, sizeof(text), "1e-%zu", target_digits);
    return num_create_from_string(text);
}

static number_t mp_configured_tolerance(number_t configured)
{
    number_t default_tol = num_create_from_string("1e-27");
    number_t out;

    if (num_eq(configured, default_tol)) {
        num_destroy(&default_tol);
        return mp_default_tolerance_from_precision();
    }
    out = num_clone(configured);
    num_destroy(&default_tol);
    return out;
}

static size_t mp_guard_precision_bits(size_t user_bits)
{
    size_t extra = 160u;

    if (user_bits >= ((size_t)-1) - extra)
        return user_bits;
    return user_bits + extra;
}

static int mp_adaptive_integral(mp_eval_fn eval, void *ctx, integrator_t *ig, number_t a, number_t b, number_t *result,
                                number_t *error_est)
{
    mp_subinterval_t *intervals = NULL;
    priority_queue_t *priorities = NULL;
    number_t total = NUM_ZERO;
    number_t total_err = NUM_ZERO;
    number_t abs_tol = NUM_ZERO;
    number_t rel_tol = NUM_ZERO;
    number_t a_work = NUM_ZERO;
    number_t b_work = NUM_ZERO;
    size_t capacity = 64u;
    size_t count = 0u;
    int status = 0;
    size_t user_bits;
    size_t guard_bits;
    size_t user_digits;

    if (!eval || !ig || !result || !num_is_real(a) || !num_is_real(b)) {
        num_destroy(&b_work);
        num_destroy(&a_work);
        num_destroy(&rel_tol);
        num_destroy(&abs_tol);
        num_destroy(&total_err);
        num_destroy(&total);
        return -1;
    }

    user_bits = num_get_default_prec_bits();
    user_digits = num_get_default_prec_digits();
    num_destroy(&abs_tol);
    abs_tol = mp_configured_tolerance(ig->abs_tol);
    num_destroy(&rel_tol);
    rel_tol = mp_configured_tolerance(ig->rel_tol);
    guard_bits = mp_guard_precision_bits(user_bits);
    if (guard_bits > user_bits && num_set_default_prec_bits(guard_bits) != 0) {
        num_destroy(&b_work);
        num_destroy(&a_work);
        num_destroy(&rel_tol);
        num_destroy(&abs_tol);
        num_destroy(&total_err);
        num_destroy(&total);
        return -1;
    }

    num_destroy(&a_work);
    a_work = num_as_inexact_real_prec(a, guard_bits);
    num_destroy(&b_work);
    b_work = num_as_inexact_real_prec(b, guard_bits);

    if (num_eq(a_work, b_work)) {
        *result = num_clone(NUM_ZERO);
        if (error_est) {
            *error_est = num_clone(NUM_ZERO);
        }
        ig->last_intervals = 1u;
        num_set_default_prec_bits(user_bits);
        num_destroy(&b_work);
        num_destroy(&a_work);
        num_destroy(&rel_tol);
        num_destroy(&abs_tol);
        num_destroy(&total_err);
        num_destroy(&total);
        return 0;
    }

    {
        number_t ts_result = NUM_ZERO;
        number_t ts_error = NUM_ZERO;
        size_t ts_steps = 0u;
        int ts_status = mp_tanh_sinh_integral(eval, ctx, ig, a_work, b_work, abs_tol, rel_tol, ig->max_intervals,
                                              &ts_result, &ts_error, &ts_steps);

        if (!intg_checkpoint(ig, 0)) {
            num_destroy(&ts_error);
            num_destroy(&ts_result);
            goto fail;
        }

        if (ts_status == 0 ||
            (ts_status > 0 && user_digits >= 80u && num_is_finite(ts_error) && !num_is_nan(ts_error))) {
            *result = ts_result;
            ts_result = NUM_ZERO;
            if (num_set_prec_bits(result, user_bits) != 0) {
                num_destroy(&ts_error);
                num_destroy(&ts_result);
                goto fail;
            }
            if (error_est) {
                *error_est = ts_error;
                ts_error = NUM_ZERO;
                if (num_set_prec_bits(error_est, user_bits) != 0) {
                    num_destroy(&ts_error);
                    num_destroy(&ts_result);
                    goto fail;
                }
            }
            ig->last_intervals = ts_steps > 0u ? ts_steps : 1u;
            num_destroy(&ts_error);
            num_destroy(&ts_result);
            if (ts_status > 0)
                status = 1;
            goto cleanup;
        }

        num_destroy(&ts_error);
        num_destroy(&ts_result);
    }

    intervals = calloc(capacity, sizeof(*intervals));
    if (!intervals)
        goto fail;

    if (mp_interval_init_eval(eval, ctx, a_work, b_work, &intervals[0]) != 0)
        goto fail;

    count = 1u;
    priorities = pq_new(sizeof(size_t), mp_interval_priority, NULL, &intervals);
    size_t initial = 0;
    if (!priorities || !pq_reserve(priorities, capacity) || !pq_push(priorities, &initial))
        goto fail;
    num_destroy(&total);
    total = num_clone(intervals[0].result);
    num_destroy(&total_err);
    total_err = num_clone(intervals[0].error);

    while (1) {
        if (!intg_report(ig, "integration.gauss_kronrod", count))
            goto fail;
        number_t thresh = mp_tolerance_threshold(abs_tol, rel_tol, total);
        size_t worst = 0u;

        if (num_le(total_err, thresh)) {
            num_destroy(&thresh);
            break;
        }
        num_destroy(&thresh);

        if (count >= ig->max_intervals) {
            status = 1;
            break;
        }

        if (!pq_pop(priorities, &worst))
            goto fail;

        if (count >= capacity) {
            mp_subinterval_t *tmp;

            if (capacity > SIZE_MAX / 2u / sizeof(*intervals)) {
                errno = EOVERFLOW;
                goto fail;
            }
            capacity *= 2u;
            tmp = realloc(intervals, capacity * sizeof(*intervals));
            if (!tmp)
                goto fail;
            intervals = tmp;
            if (!pq_reserve(priorities, capacity))
                goto fail;
        }

        {
            mp_subinterval_t left = {0};
            mp_subinterval_t right = {0};
            number_t old_result = num_clone(intervals[worst].result);
            number_t old_error = num_clone(intervals[worst].error);
            number_t split_result = NUM_ZERO;
            number_t split_error = NUM_ZERO;
            number_t total_minus_old = NUM_ZERO;
            number_t err_minus_old = NUM_ZERO;
            number_t next_total = NUM_ZERO;
            number_t next_total_err = NUM_ZERO;

            if (mp_interval_split_eval(eval, ctx, &intervals[worst], &left, &right) != 0) {
                num_destroy(&next_total_err);
                num_destroy(&next_total);
                num_destroy(&err_minus_old);
                num_destroy(&total_minus_old);
                num_destroy(&split_error);
                num_destroy(&split_result);
                num_destroy(&old_error);
                num_destroy(&old_result);
                goto fail;
            }

            num_destroy(&split_result);
            split_result = num_add(left.result, right.result);
            num_destroy(&split_error);
            split_error = num_add(left.error, right.error);
            num_destroy(&total_minus_old);
            total_minus_old = num_sub(total, old_result);
            num_destroy(&err_minus_old);
            err_minus_old = num_sub(total_err, old_error);
            num_destroy(&next_total);
            next_total = num_add(total_minus_old, split_result);
            num_destroy(&next_total_err);
            next_total_err = num_add(err_minus_old, split_error);

            num_destroy(&total);
            num_destroy(&total_err);
            total = next_total;
            total_err = next_total_err;
            next_total = NUM_ZERO;
            next_total_err = NUM_ZERO;

            mp_subinterval_clear(&intervals[worst]);
            intervals[worst] = left;
            intervals[count] = right;
            count += 1u;

            num_destroy(&next_total_err);
            num_destroy(&next_total);
            num_destroy(&err_minus_old);
            num_destroy(&total_minus_old);
            num_destroy(&split_error);
            num_destroy(&split_result);
            num_destroy(&old_error);
            num_destroy(&old_result);
        }
        size_t added = count - 1;
        if (!pq_push(priorities, &worst) || !pq_push(priorities, &added))
            goto fail;
    }

    *result = total;
    total = NUM_ZERO;
    if (num_set_prec_bits(result, user_bits) != 0)
        goto fail;
    if (error_est) {
        *error_est = num_clone(total_err);
        if (num_set_prec_bits(error_est, user_bits) != 0)
            goto fail;
    }
    ig->last_intervals = count;
    goto cleanup;

fail:
    status = -1;

cleanup:
    num_set_default_prec_bits(user_bits);
    num_destroy(&b_work);
    num_destroy(&a_work);
    pq_free(priorities);
    for (size_t i = 0u; i < count; ++i)
        mp_subinterval_clear(&intervals[i]);
    free(intervals);
    num_destroy(&rel_tol);
    num_destroy(&abs_tol);
    num_destroy(&total_err);
    num_destroy(&total);
    return status;
}

static int mp_eval_multi_outer(void *ctx, const number_t x, number_t *out)
{
    mp_multi_ctx_t *multi = (mp_multi_ctx_t *)ctx;
    size_t outer;
    size_t saved_last_intervals;
    expr_t *saved_exact_result = NULL;

    if (!multi || !out || multi->ndim == 0 || !intg_checkpoint(multi->ig, 0))
        return -1;

    outer = multi->ndim - 1u;

    if (multi->ndim == 1u) {
        if (!intg_checkpoint(multi->ig, 1))
            return -1;
        int status = mp_eval_at(multi->expr, multi->vars[0], x, out);
        return intg_checkpoint(multi->ig, 0) ? status : -1;
    }

    expr_set_val(multi->vars[outer], x);
    saved_last_intervals = multi->ig->last_intervals;
    saved_exact_result = expr_retain_expr(intg_get_exact_result(multi->ig));
    {
        int status =
            intg_integral_multi_num(multi->ig, multi->expr, outer, multi->vars, multi->lo, multi->hi, out, NULL);

        if (status < 0) {
            multi->ig->last_intervals = saved_last_intervals;
            intg_set_exact_result_owned(multi->ig, saved_exact_result);
            return -1;
        }
    }
    multi->ig->last_intervals = saved_last_intervals;
    intg_set_exact_result_owned(multi->ig, saved_exact_result);
    return 0;
}

typedef struct {
    mp_eval_fn evaluate;
    void *context;
    number_t lower;
    number_t upper;
    bool lower_infinite;
    bool upper_infinite;
} mp_improper_ctx_t;

/* Open rational maps cover half-lines or the whole real line without sampling infinity. */
static int mp_eval_improper(void *context, const number_t t, number_t *out)
{
    const mp_improper_ctx_t *map = context;
    number_t remaining = num_sub(NUM_ONE, t), distance = num_div(t, remaining);
    number_t square = num_sqr(remaining), jacobian = num_div(NUM_ONE, square);
    number_t point = NUM_NAN, value = NUM_NAN;
    if (map->lower_infinite && map->upper_infinite) {
        number_t other = num_div(remaining, t), left_square = num_sqr(t);
        number_t left_weight = num_div(NUM_ONE, left_square), weight = num_add(jacobian, left_weight);
        point = num_sub(distance, other);
        num_destroy(&jacobian);
        jacobian = weight;
        num_destroy(&left_weight); num_destroy(&left_square); num_destroy(&other);
    } else {
        point = map->lower_infinite ? num_sub(map->upper, distance) : num_add(map->lower, distance);
    }
    int status = num_is_finite(point) ? map->evaluate(map->context, point, &value) : -1;
    if (status == 0) {
        number_t weighted = num_mul(value, jacobian);
        if (num_is_real(weighted) && num_is_finite(weighted))
            *out = weighted;
        else {
            num_destroy(&weighted);
            status = -1;
        }
    }
    num_destroy(&value); num_destroy(&point); num_destroy(&jacobian);
    num_destroy(&square); num_destroy(&distance); num_destroy(&remaining);
    return status;
}

static int mp_integral_domain(mp_eval_fn evaluate, void *context, integrator_t *ig,
                                number_t a, number_t b, number_t *result, number_t *error)
{
    if (num_is_finite(a) && num_is_finite(b))
        return mp_adaptive_integral(evaluate, context, ig, a, b, result, error);
    if (!num_is_real(a) || !num_is_real(b) || num_is_nan(a) || num_is_nan(b) || num_eq(a, b))
        return -1;
    bool reverse = num_gt(a, b);
    number_t lower = reverse ? b : a, upper = reverse ? a : b;
    mp_improper_ctx_t map = {.evaluate = evaluate, .context = context, .lower = lower, .upper = upper,
                              .lower_infinite = num_eq(lower, NUM_NINF), .upper_infinite = num_eq(upper, NUM_INF)};
    if ((!map.lower_infinite && !num_is_finite(lower)) || (!map.upper_infinite && !num_is_finite(upper)))
        return -1;
    int status = mp_adaptive_integral(mp_eval_improper, &map, ig, NUM_ZERO, NUM_ONE, result, error);
    if (status >= 0 && reverse) {
        number_t negative = num_neg(*result);
        num_destroy(result);
        *result = negative;
    }
    return status;
}

int intg_integral_multi_num(integrator_t *ig, expr_t *expr, size_t ndim, expr_t *const *vars, const number_t *lo,
                            const number_t *hi, number_t *result, number_t *error_est)
{
    mp_multi_ctx_t multi;
    int fast_status;

    if (!ig || !expr || !vars || !lo || !hi || !result || ndim == 0)
        return -1;

    if (!intg_report(ig, "integration.symbolic", 0) || !intg_checkpoint(ig, 1))
        return -1;
    fast_status = try_integral_multi_special_affine(ig, expr, ndim, vars, lo, hi, result, error_est);
    if (!intg_checkpoint(ig, 0))
        return -1;
    if (fast_status != 0)
        return fast_status > 0 ? 0 : -1;

    multi.ig = ig;
    multi.expr = expr;
    multi.ndim = ndim;
    multi.vars = vars;
    multi.lo = lo;
    multi.hi = hi;

    return mp_integral_domain(mp_eval_multi_outer, &multi, ig, lo[ndim - 1u], hi[ndim - 1u], result, error_est);
}
