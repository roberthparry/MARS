/**
 * @file test_expr_reverse_mode.c
 * @brief Reverse-mode differentiation regressions.
 *
 * Checks gradients across supported graph operations and special-function variables. This group exercises reverse
 * accumulation separately from ordinary symbolic derivative construction.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include "test_expr.h"

static void test_reverse_gradient_polynomial(void)
{
    expr_t *x = test_expr_new_named_var_d(1.0, "x");
    expr_t *y = test_expr_new_named_var_d(2.0, "y");
    expr_t *x2 = expr_pow_d(x, 2.0);
    expr_t *xy = expr_mul(x, y);
    expr_t *y2 = expr_pow_d(y, 2.0);
    expr_t *t0 = expr_add(x2, xy);
    expr_t *f = expr_add(t0, y2);
    const expr_t *vars[2] = {x, y};
    number_t value;
    number_t grads[2];
    number_t want;

    if (expr_eval_derivatives(f, 2, vars, &value, grads) != 0) {
        printf(C_BOLD C_RED "FAIL" C_RESET " reverse polynomial gradient returned error\n");
        TEST_FAIL();
    }

    want = num_create_from_string("7");
    ASSERT_EXPR_NUMBER_EQ(value, want);
    num_destroy(&want);
    want = num_create_from_string("4");
    ASSERT_EXPR_NUMBER_EQ(grads[0], want);
    num_destroy(&want);
    want = num_create_from_string("5");
    ASSERT_EXPR_NUMBER_EQ(grads[1], want);
    num_destroy(&want);

    num_destroy(&grads[1]);
    num_destroy(&grads[0]);
    num_destroy(&value);
    expr_free(f);
    expr_free(t0);
    expr_free(y2);
    expr_free(xy);
    expr_free(x2);
    expr_free(y);
    expr_free(x);
}

static void test_reverse_gradient_shared_subexpression(void)
{
    expr_t *x = test_expr_new_named_var_d(1.5, "x");
    expr_t *y = test_expr_new_named_var_d(-0.5, "y");
    expr_t *s = expr_add(x, y);
    expr_t *f = expr_mul(s, s);
    const expr_t *vars[2] = {x, y};
    number_t value;
    number_t grads[2];
    number_t want;

    if (expr_eval_derivatives(f, 2, vars, &value, grads) != 0) {
        printf(C_BOLD C_RED "FAIL" C_RESET " reverse shared-subexpression gradient returned error\n");
        TEST_FAIL();
    }

    want = num_create_from_string("1");
    ASSERT_EXPR_NUMBER_EQ(value, want);
    num_destroy(&want);
    want = num_create_from_string("2");
    ASSERT_EXPR_NUMBER_EQ(grads[0], want);
    ASSERT_EXPR_NUMBER_EQ(grads[1], want);
    num_destroy(&want);

    num_destroy(&grads[1]);
    num_destroy(&grads[0]);
    num_destroy(&value);
    expr_free(f);
    expr_free(s);
    expr_free(y);
    expr_free(x);
}

static void test_reverse_matches_symbolic_composite(void)
{
    expr_t *x = test_expr_new_named_var_d(1.0, "x");
    expr_t *y = test_expr_new_named_var_d(2.0, "y");
    expr_t *xy = expr_mul(x, y);
    expr_t *sin_xy = expr_sin(xy);
    expr_t *exp_term = expr_exp(sin_xy);
    expr_t *log_y = expr_log(y);
    expr_t *x_log_y = expr_mul(x, log_y);
    expr_t *f = expr_add(exp_term, x_log_y);
    const expr_t *vars[2] = {x, y};
    number_t grads[2];
    number_t value;
    expr_t *df_dx = expr_create_deriv(f, x);
    expr_t *df_dy = expr_create_deriv(f, y);
    number_t want;

    if (expr_eval_derivatives(f, 2, vars, &value, grads) != 0) {
        printf(C_BOLD C_RED "FAIL" C_RESET " reverse composite gradient returned error\n");
        TEST_FAIL();
    }

    want = expr_eval(f);
    ASSERT_EXPR_NUMBER_EQ(value, want);
    num_destroy(&want);
    want = expr_eval(df_dx);
    ASSERT_EXPR_NUMBER_CLOSE(grads[0], want);
    num_destroy(&want);
    want = expr_eval(df_dy);
    ASSERT_EXPR_NUMBER_CLOSE(grads[1], want);
    num_destroy(&want);

    num_destroy(&grads[1]);
    num_destroy(&grads[0]);
    num_destroy(&value);
    expr_free(df_dy);
    expr_free(df_dx);
    expr_free(f);
    expr_free(x_log_y);
    expr_free(log_y);
    expr_free(exp_term);
    expr_free(sin_xy);
    expr_free(xy);
    expr_free(y);
    expr_free(x);
}

static void test_reverse_gradient_missing_variable(void)
{
    expr_t *x = test_expr_new_named_var_d(3.0, "x");
    expr_t *z = test_expr_new_named_var_d(9.0, "z");
    expr_t *f = expr_mul_d(x, 4.0);
    const expr_t *vars[2] = {x, z};
    number_t grads[2];
    number_t want;

    if (expr_eval_derivatives(f, 2, vars, NULL, grads) != 0) {
        printf(C_BOLD C_RED "FAIL" C_RESET " reverse missing-variable gradient returned error\n");
        TEST_FAIL();
    }

    want = num_create_from_string("4");
    ASSERT_EXPR_NUMBER_EQ(grads[0], want);
    num_destroy(&want);
    ASSERT_EXPR_NUMBER_EQ(grads[1], NUM_ZERO);

    num_destroy(&grads[1]);
    num_destroy(&grads[0]);
    expr_free(f);
    expr_free(z);
    expr_free(x);
}

static void test_reverse_gradient_polynomial_num(void)
{
    size_t old_prec_bits = num_get_default_prec_bits();
    number_t x0;
    number_t y0;
    number_t want;
    expr_t *x;
    expr_t *y;
    expr_t *x2;
    expr_t *xy;
    expr_t *y2;
    expr_t *t0;
    expr_t *f;
    const expr_t *vars[2];
    number_t value;
    number_t grads[2];

    ASSERT_EQ_INT(num_set_default_prec_bits(384u), 0);
    x0 = num_create_from_string("1");
    y0 = num_create_from_string("2");
    x = expr_new_named_var(x0, "x");
    y = expr_new_named_var(y0, "y");
    num_destroy(&y0);
    num_destroy(&x0);
    x2 = expr_pow_d(x, 2.0);
    xy = expr_mul(x, y);
    y2 = expr_pow_d(y, 2.0);
    t0 = expr_add(x2, xy);
    f = expr_add(t0, y2);
    vars[0] = x;
    vars[1] = y;

    ASSERT_EQ_INT(expr_eval_derivatives(f, 2u, vars, &value, grads), 0);
    want = num_create_from_string("7");
    ASSERT_EXPR_NUMBER_EQ(value, want);
    num_destroy(&want);
    want = num_create_from_string("4");
    ASSERT_EXPR_NUMBER_EQ(grads[0], want);
    num_destroy(&want);
    want = num_create_from_string("5");
    ASSERT_EXPR_NUMBER_EQ(grads[1], want);
    num_destroy(&want);
    ASSERT_TRUE(num_is_exact(value));
    ASSERT_EQ_INT((int)num_get_prec_bits(value), 0);
    ASSERT_EQ_INT((int)num_get_prec_bits(grads[0]), 53);
    ASSERT_EQ_INT((int)num_get_prec_bits(grads[1]), 53);

    num_destroy(&grads[1]);
    num_destroy(&grads[0]);
    num_destroy(&value);
    expr_free(f);
    expr_free(t0);
    expr_free(y2);
    expr_free(xy);
    expr_free(x2);
    expr_free(y);
    expr_free(x);
    ASSERT_EQ_INT(num_set_default_prec_bits(old_prec_bits), 0);
}

static void test_reverse_gradient_complex_number_t(void)
{
    number_t z0 = num_create_from_string("1 + 2i");
    expr_t *z = expr_new_named_var(z0, "z");
    expr_t *exp_z = expr_exp(z);
    expr_t *z2 = expr_pow_d(z, 2.0);
    expr_t *f = expr_add(exp_z, z2);
    expr_t *df_dz = expr_create_deriv(f, z);
    const expr_t *vars[1] = {z};
    number_t value;
    number_t grad;
    number_t want_value;
    number_t want_grad;

    ASSERT_EQ_INT(expr_eval_derivatives(f, 1u, vars, &value, &grad), 0);
    want_value = expr_eval(f);
    want_grad = expr_eval(df_dz);

    ASSERT_EXPR_NUMBER_CLOSE(value, want_value);
    ASSERT_EXPR_NUMBER_CLOSE(grad, want_grad);
    ASSERT_TRUE(!num_is_real(value));
    ASSERT_TRUE(!num_is_real(grad));

    num_destroy(&want_grad);
    num_destroy(&want_value);
    num_destroy(&grad);
    num_destroy(&value);
    expr_free(df_dz);
    expr_free(f);
    expr_free(z2);
    expr_free(exp_z);
    expr_free(z);
    num_destroy(&z0);

    {
        expr_t *x = test_expr_new_named_var_d(16.0, "x");
        expr_t *cube_root = expr_cubrt(x);
        expr_t *order = test_expr_new_const_d(4.0);
        expr_t *fourth_root = expr_root(x, order);
        expr_t *sum = expr_add(cube_root, fourth_root);
        expr_t *derivative = expr_create_deriv(sum, x);
        const expr_t *root_vars[1] = {x};
        number_t root_value;
        number_t root_gradient;
        number_t want_gradient;

        ASSERT_EQ_INT(expr_eval_derivatives(sum, 1u, root_vars, &root_value, &root_gradient), 0);
        want_gradient = expr_eval(derivative);
        ASSERT_EXPR_NUMBER_CLOSE(root_gradient, want_gradient);

        num_destroy(&want_gradient);
        num_destroy(&root_gradient);
        num_destroy(&root_value);
        expr_free(derivative);
        expr_free(sum);
        expr_free(fourth_root);
        expr_free(order);
        expr_free(cube_root);
        expr_free(x);
    }
}

static void assert_reverse_matches_symbolic(expr_t *function, size_t variable_count, expr_t *const *variables)
{
    const expr_t **wrt = calloc(variable_count, sizeof(*wrt));
    number_t *gradients = calloc(variable_count, sizeof(*gradients));
    number_t value;

    ASSERT_NOT_NULL(wrt);
    ASSERT_NOT_NULL(gradients);
    for (size_t i = 0u; i < variable_count; ++i)
        wrt[i] = variables[i];
    ASSERT_EQ_INT(expr_eval_derivatives(function, variable_count, wrt, &value, gradients), 0);
    for (size_t i = 0u; i < variable_count; ++i) {
        expr_t *derivative = expr_create_deriv(function, variables[i]);
        number_t want;

        ASSERT_NOT_NULL(derivative);
        want = expr_eval(derivative);
        ASSERT_EXPR_NUMBER_CLOSE(gradients[i], want);
        num_destroy(&want);
        expr_free(derivative);
        num_destroy(&gradients[i]);
    }
    num_destroy(&value);
    free(gradients);
    free(wrt);
}

static void test_reverse_modified_cylindrical_arguments(void)
{
    const double orders[] = {0.0, 1.0, -1.0, -1.5, 0.25};
    for (size_t i = 0u; i < sizeof(orders) / sizeof(orders[0]); ++i) {
        expr_t *order = test_expr_new_const_d(orders[i]);
        expr_t *x = test_expr_new_named_var_d(1.2, "x");
        expr_t *bessel = expr_bessel_I(order, x), *struve = expr_struve_L(order, x);
        expr_t *ordinary = expr_struve_H(order, x);
        expr_t *variables[] = {x};
        assert_reverse_matches_symbolic(bessel, 1u, variables);
        assert_reverse_matches_symbolic(struve, 1u, variables);
        assert_reverse_matches_symbolic(ordinary, 1u, variables);
        if (orders[i] == 0.0 || orders[i] == 1.0 || orders[i] == -1.0) {
            expr_set_val(x, NUM_ZERO);
            assert_reverse_matches_symbolic(bessel, 1u, variables);
            assert_reverse_matches_symbolic(struve, 1u, variables);
            assert_reverse_matches_symbolic(ordinary, 1u, variables);
        }
        expr_free(ordinary); expr_free(struve); expr_free(bessel); expr_free(x); expr_free(order);
    }
}

static void test_reverse_bessel_y_complex_arguments(void)
{
    const double orders[] = {0.0, 1.0, -0.5, -1.5, -2.5, 0.25};
    number_t value = num_create_from_string("1+i");
    for (size_t i = 0u; i < sizeof(orders) / sizeof(orders[0]); ++i) {
        expr_t *order = test_expr_new_const_d(orders[i]);
        expr_t *x = test_expr_new_named_var_d(1.0, "x");
        expr_set_val(x, value);
        expr_t *function = expr_bessel_Y(order, x), *variables[] = {x};
        number_t evaluated = expr_eval(function);
        ASSERT_TRUE(num_is_finite(evaluated));
        num_destroy(&evaluated);
        assert_reverse_matches_symbolic(function, 1u, variables);
        expr_free(function); expr_free(x); expr_free(order);
    }
    num_destroy(&value);
}

static void test_reverse_special_function_arguments(void)
{
    expr_t *order = test_expr_new_const_d(0.25);
    expr_t *mu = test_expr_new_const_d(0.5);
    expr_t *nu = test_expr_new_const_d(0.25);
    expr_t *x = test_expr_new_named_var_d(1.2, "x");
    expr_t *bessel_J = expr_bessel_J(order, x);
    expr_t *bessel_Y = expr_bessel_Y(order, x);
    expr_t *lommel = expr_lommel_S(mu, nu, x);
    expr_t *variables[] = {x};

    ASSERT_NOT_NULL(bessel_J);
    ASSERT_NOT_NULL(bessel_Y);
    ASSERT_NOT_NULL(lommel);
    assert_reverse_matches_symbolic(bessel_J, 1u, variables);
    assert_reverse_matches_symbolic(bessel_Y, 1u, variables);
    assert_reverse_matches_symbolic(lommel, 1u, variables);

    expr_free(lommel);
    expr_free(bessel_Y);
    expr_free(bessel_J);
    expr_free(x);
    expr_free(nu);
    expr_free(mu);
    expr_free(order);
}

static void test_reverse_hypergeometric_argument(void)
{
    expr_t *upper_value = test_expr_new_const_d(0.5);
    expr_t *lower_value = test_expr_new_const_d(1.5);
    expr_t *x = test_expr_new_named_var_d(0.2, "x");
    const expr_t *upper[] = {upper_value};
    const expr_t *lower[] = {lower_value};
    expr_t *function = expr_hypergeometric_pFq(1u, upper, 1u, lower, x);
    expr_t *variables[] = {x};

    ASSERT_NOT_NULL(function);
    assert_reverse_matches_symbolic(function, 1u, variables);

    expr_free(function);
    expr_free(x);
    expr_free(lower_value);
    expr_free(upper_value);
}

static void test_reverse_qdigamma_arguments(void)
{
    expr_t *q = test_expr_new_named_var_d(0.5, "q");
    expr_t *z = test_expr_new_named_var_d(1.2, "z");
    expr_t *function = expr_qdigamma(q, z);
    const expr_t *variables[] = {q, z};
    number_t value = NUM_NAN;
    number_t gradients[2] = {NUM_NAN, NUM_NAN};

    ASSERT_NOT_NULL(function);
    ASSERT_EQ_INT(expr_eval_derivatives(function, 2u, variables, &value, gradients), 0);
    ASSERT_TRUE(num_is_finite(value));
    ASSERT_TRUE(num_is_finite(gradients[0]));
    ASSERT_TRUE(num_is_finite(gradients[1]));

    num_destroy(&gradients[1]);
    num_destroy(&gradients[0]);
    num_destroy(&value);
    expr_free(function);
    number_t retained_q = expr_eval(q), retained_z = expr_eval(z);
    ASSERT_TRUE(num_to_double(retained_q) == 0.5 && num_to_double(retained_z) == 1.2);
    num_destroy(&retained_z);
    num_destroy(&retained_q);
    expr_free(z);
    expr_free(q);
}

static void test_reverse_lerch_phi_arguments(void)
{
    expr_t *z = test_expr_new_named_var_d(0.5, "z");
    expr_t *s = test_expr_new_named_var_d(0.0, "s");
    expr_t *a = test_expr_new_named_var_d(1.0, "a");
    expr_t *function = expr_lerch_phi(z, s, a);
    const expr_t *variables[] = {z, s, a};
    number_t value = NUM_NAN, gradients[3] = {NUM_NAN, NUM_NAN, NUM_NAN};
    double expected_s = 0.0, power = 0.5;

    /* At s = 0 the value is geometric; its order derivative is a convergent logarithmic series. */
    for (unsigned k = 1u; k <= 64u; ++k) {
        expected_s -= power * log((double)k + 1.0);
        power *= 0.5;
    }
    ASSERT_NOT_NULL(function);
    ASSERT_EQ_INT(expr_eval_derivatives(function, 3u, variables, &value, gradients), 0);
    ASSERT_TRUE(fabs(num_to_double(value) - 2.0) < 1e-12);
    ASSERT_TRUE(fabs(num_to_double(gradients[0]) - 4.0) < 1e-12);
    ASSERT_TRUE(fabs(num_to_double(gradients[1]) - expected_s) < 1e-8);
    ASSERT_TRUE(num_is_zero(gradients[2]));
    for (size_t i = 0u; i < 3u; ++i)
        num_destroy(&gradients[i]);
    num_destroy(&value);
    expr_free(function);
    expr_free(a);
    expr_free(s);
    expr_free(z);
}

static void test_reverse_appell_variables(void)
{
    expr_t *a = test_expr_new_const_d(0.5);
    expr_t *b1 = test_expr_new_const_d(0.25);
    expr_t *b2 = test_expr_new_const_d(0.4);
    expr_t *c = test_expr_new_const_d(1.5);
    expr_t *x = test_expr_new_named_var_d(0.1, "x");
    expr_t *y = test_expr_new_named_var_d(0.2, "y");
    expr_t *function = expr_appell_F1(a, b1, b2, c, x, y);
    expr_t *variables[] = {x, y};

    ASSERT_NOT_NULL(function);
    assert_reverse_matches_symbolic(function, 2u, variables);

    expr_free(function);
    expr_free(y);
    expr_free(x);
    expr_free(c);
    expr_free(b2);
    expr_free(b1);
    expr_free(a);
}

static void test_reverse_lauricella_variables(void)
{
    expr_t *a = test_expr_new_const_d(0.5);
    expr_t *b1 = test_expr_new_const_d(0.25);
    expr_t *b2 = test_expr_new_const_d(0.4);
    expr_t *b3 = test_expr_new_const_d(0.3);
    expr_t *c = test_expr_new_const_d(1.5);
    expr_t *x = test_expr_new_named_var_d(0.1, "x");
    expr_t *y = test_expr_new_named_var_d(0.15, "y");
    expr_t *z = test_expr_new_named_var_d(0.2, "z");
    const expr_t *parameters[] = {b1, b2, b3};
    const expr_t *arguments[] = {x, y, z};
    expr_t *function = expr_lauricella_F(a, 3u, parameters, c, arguments);
    expr_t *variables[] = {x, y, z};

    ASSERT_NOT_NULL(function);
    assert_reverse_matches_symbolic(function, 3u, variables);

    expr_free(function);
    expr_free(z);
    expr_free(y);
    expr_free(x);
    expr_free(c);
    expr_free(b3);
    expr_free(b2);
    expr_free(b1);
    expr_free(a);
}

void test_reverse_mode(void)
{
    TEST_RUN_SUBTEST(test_reverse_gradient_polynomial, NULL);
    TEST_RUN_SUBTEST(test_reverse_gradient_shared_subexpression, NULL);
    TEST_RUN_SUBTEST(test_reverse_matches_symbolic_composite, NULL);
    TEST_RUN_SUBTEST(test_reverse_gradient_missing_variable, NULL);
    TEST_RUN_SUBTEST(test_reverse_gradient_polynomial_num, NULL);
    TEST_RUN_SUBTEST(test_reverse_gradient_complex_number_t, NULL);
    TEST_RUN_SUBTEST(test_reverse_special_function_arguments, NULL);
    TEST_RUN_SUBTEST(test_reverse_modified_cylindrical_arguments, NULL);
    TEST_RUN_SUBTEST(test_reverse_bessel_y_complex_arguments, NULL);
    TEST_RUN_SUBTEST(test_reverse_qdigamma_arguments, NULL);
    TEST_RUN_SUBTEST(test_reverse_lerch_phi_arguments, NULL);
    TEST_RUN_SUBTEST(test_reverse_hypergeometric_argument, NULL);
    TEST_RUN_SUBTEST(test_reverse_appell_variables, NULL);
    TEST_RUN_SUBTEST(test_reverse_lauricella_variables, NULL);
}
