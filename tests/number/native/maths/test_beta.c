/**
 * @file test_beta.c
 * @brief Independent Beta/log-Beta values, integer continuations and Cartesian polynomial identities.
 *
 * Two wider MPFR evaluations establish rounded real references. Integer second arguments additionally
 * use an independent exact rising-product identity, including cancelled negative-integer gamma poles.
 * Cartesian integer-argument cases keep independent rational real and imaginary reference components.
 * Logarithmic cases include exact fractions near one and enormous arguments whose Gamma values overflow.
 * These executable fixtures never enter the implementation archive or change production MARS.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <gmp.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t assertions, current_precision;
static unsigned current_case;
static bool logarithmic_operation;
static size_t current_failure = SIZE_MAX;
static size_t fail_at = SIZE_MAX, allocation_requests;
void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__real_realloc(void *value, size_t bytes);

static bool allocation_failure(void)
{
    if (allocation_requests++ != fail_at)
        return false;
    errno = ENOMEM;
    return true;
}

void *__wrap_malloc(size_t bytes)
{
    return allocation_failure() ? NULL : __real_malloc(bytes);
}

void *__wrap_calloc(size_t count, size_t bytes)
{
    return allocation_failure() ? NULL : __real_calloc(count, bytes);
}

void *__wrap_realloc(void *value, size_t bytes)
{
    return allocation_failure() ? NULL : __real_realloc(value, bytes);
}

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL %sbeta p=%zu case=%u failure=%zu assertion=%zu errno=%d\n",
                logarithmic_operation ? "log" : "", current_precision, current_case, current_failure, assertions, errno);
        abort();
    }
}

static number2_t evaluate(number2_t a, number2_t b)
{
    return logarithmic_operation ? num2_logbeta(a, b) : num2_beta(a, b);
}

static void logbeta_reference(mpfr_ptr output, mpq_srcptr a, mpq_srcptr b, size_t work)
{
    mpfr_t left, right, value;
    mpfr_inits2(work, left, right, value, (mpfr_ptr)0);
    mpfr_set_q(left, a, MPFR_RNDN);
    mpfr_set_q(right, b, MPFR_RNDN);
    mpfr_beta(value, left, right, MPFR_RNDN);
    mpfr_log(value, value, MPFR_RNDN);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(left, right, value, (mpfr_ptr)0);
}

static void real_reference(mpfr_ptr output, mpq_srcptr a, mpq_srcptr b, size_t work)
{
    unsigned long left_index = mpz_cmp_ui(mpq_denref(a), 1) == 0 && mpq_sgn(a) > 0 &&
                               mpz_fits_ulong_p(mpq_numref(a)) ? mpz_get_ui(mpq_numref(a)) : 0;
    unsigned long right_index = mpz_cmp_ui(mpq_denref(b), 1) == 0 && mpq_sgn(b) > 0 &&
                                mpz_fits_ulong_p(mpq_numref(b)) ? mpz_get_ui(mpq_numref(b)) : 0;
    bool choose_left = left_index && (!right_index || left_index < right_index);
    unsigned long index = choose_left ? left_index : right_index;
    if (index && index <= 32) {
        mpq_t product, factor, offset;
        mpq_inits(product, factor, offset, (mpq_ptr)0);
        mpq_set_ui(product, 1, 1);
        mpq_srcptr source = choose_left ? b : a;
        for (unsigned long k = 0; k < index; ++k) {
            mpq_set_ui(offset, k, 1);
            mpq_add(factor, source, offset);
            mpq_mul(product, product, factor);
        }
        if (mpq_sgn(product)) {
            mpz_t factorial;
            mpz_init(factorial);
            mpz_fac_ui(factorial, index - 1);
            mpq_set_z(factor, factorial);
            mpq_div(factor, factor, product);
            mpfr_set_q(output, factor, MPFR_RNDN);
            mpz_clear(factorial);
        } else
            mpfr_set_nan(output);
        mpq_clears(product, factor, offset, (mpq_ptr)0);
        return;
    }
    mpfr_t left, right, result;
    mpfr_inits2(work, left, right, result, (mpfr_ptr)0);
    mpfr_set_q(left, a, MPFR_RNDN);
    mpfr_set_q(right, b, MPFR_RNDN);
    mpfr_beta(result, left, right, MPFR_RNDN);
    mpfr_set(output, result, MPFR_RNDN);
    mpfr_clears(left, right, result, (mpfr_ptr)0);
}

static void real_cases(size_t precision)
{
    static const long inputs[][4] = {
        {1, 8, 3, 8}, {1, 2, 1, 2}, {3, 4, 5, 4}, {17, 43, 103, 43},
        {3, 2, 5, 2}, {41, 8, 129, 8}, {513, 4, 1031, 4}, {10001, 1, 30001, 1},
        {1, 1, 3, 7}, {3, 7, 1, 1}, {4, 1, 2, 1}, {7, 1, 8, 1},
        {-1, 4, 1, 2}, {-5, 4, 3, 4}, {-3, 4, -1, 4}, {-5, 4, -3, 4},
        {-1, 1, 1, 1}, {-2, 1, 2, 1}, {-17, 1, 16, 1}, {-7, 1, 3, 1},
        {0, 1, 1, 2}, {-1, 1, 2, 1}, {-1, 1, -2, 1}, {-2, 1, 1, 2},
    };
    mpq_t a, b, actual;
    mpq_inits(a, b, actual, (mpq_ptr)0);
    mpfr_t expected, confirm, converted;
    mpfr_inits2(precision, expected, confirm, converted, (mpfr_ptr)0);
    for (unsigned i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
        if (logarithmic_operation && (inputs[i][0] <= 0 || inputs[i][2] <= 0))
            continue;
        current_case = i;
        mpq_set_si(a, inputs[i][0], inputs[i][1]);
        mpq_set_si(b, inputs[i][2], inputs[i][3]);
        for (unsigned floating = 0; floating < 2; ++floating) {
            number2_t left, right;
            if (floating) {
                mpfr_set_q(converted, a, MPFR_RNDN);
                left = test_num2_from_mpfr(converted);
                mpfr_get_q(a, converted);
                mpfr_set_q(converted, b, MPFR_RNDN);
                right = test_num2_from_mpfr(converted);
                mpfr_get_q(b, converted);
            } else {
                left = test_num2_from_q(a);
                right = test_num2_from_q(b);
            }
            require(num2_is_valid(left) && num2_is_valid(right));
            void (*reference)(mpfr_ptr, mpq_srcptr, mpq_srcptr, size_t) =
                logarithmic_operation ? logbeta_reference : real_reference;
            reference(expected, a, b, precision + 256);
            reference(confirm, a, b, precision + 512);
            bool finite = mpfr_number_p(expected);
            require(!finite || mpfr_equal_p(expected, confirm));
            errno = 0;
            number2_t result = evaluate(left, right);
            if (!finite)
                require(!num2_is_valid(result) && errno == EDOM);
            else {
                require(num2_is_valid(result) && test_num2_to_q(result, actual));
                mpfr_set_q(converted, actual, MPFR_RNDN);
                if (!mpfr_equal_p(converted, expected)) {
                    gmp_fprintf(stderr, "beta inputs=%Qd,%Qd stored=%Qd floating=%u\n", a, b, actual, floating);
                    mpfr_fprintf(stderr, "actual=%Rg expected=%Rg\n", converted, expected);
                }
                require(mpfr_equal_p(converted, expected));
                number2_t reverse = evaluate(right, left);
                require(num2_is_valid(reverse) && num2_eq(reverse, result));
                num2_destroy(&reverse);
            }
            require(num2_get_default_prec_bits() == precision);
            num2_destroy(&result);
            num2_destroy(&left);
            num2_destroy(&right);
        }
    }
    mpq_clears(a, b, actual, (mpq_ptr)0);
    mpfr_clears(expected, confirm, converted, (mpfr_ptr)0);
}

static void integer_partner_reference(mpq_ptr real, mpq_ptr imag, mpq_srcptr a, mpq_srcptr b, unsigned order)
{
    mpq_t r, i, x, next, temporary, norm;
    mpq_inits(r, i, x, next, temporary, norm, (mpq_ptr)0);
    mpq_set_ui(r, 1, 1);
    for (unsigned k = 0; k < order; ++k) {
        mpq_set_ui(x, k, 1);
        mpq_add(x, x, a);
        mpq_mul(next, r, x);
        mpq_mul(temporary, i, b);
        mpq_sub(next, next, temporary);
        mpq_mul(temporary, r, b);
        mpq_mul(i, i, x);
        mpq_add(i, i, temporary);
        mpq_set(r, next);
    }
    mpq_mul(norm, r, r);
    mpq_mul(temporary, i, i);
    mpq_add(norm, norm, temporary);
    mpq_div(real, r, norm);
    mpq_div(imag, i, norm);
    mpq_neg(imag, imag);
    mpz_t factorial;
    mpz_init(factorial);
    mpz_fac_ui(factorial, order - 1);
    mpq_set_z(temporary, factorial);
    mpq_mul(real, real, temporary);
    mpq_mul(imag, imag, temporary);
    mpz_clear(factorial);
    mpq_clears(r, i, x, next, temporary, norm, (mpq_ptr)0);
}

static void complex_integer_cases(void)
{
    mpq_t a, b, real, imaginary, actual;
    mpq_inits(a, b, real, imaginary, actual, (mpq_ptr)0);
    for (int sign = -1; sign <= 1; sign += 2) {
        mpq_set_si(a, sign * 17, 43);
        mpq_set_si(b, 103, 43);
        number2_t r = test_num2_from_q(a), i = test_num2_from_q(b);
        number2_t source = num2_create_from_parts(r, i);
        require(num2_is_valid(source));
        for (unsigned order = 1; order <= 16; ++order) {
            current_case = 100 + order;
            integer_partner_reference(real, imaginary, a, b, order);
            number2_t n = num2_create_from_long(order), result = num2_beta(source, n);
            require(num2_is_valid(result));
            number2_t parts[] = {num2_real_part(result), num2_imag_part(result)};
            require(test_num2_to_q(parts[0], actual) && mpq_equal(real, actual));
            require(test_num2_to_q(parts[1], actual) && mpq_equal(imaginary, actual));
            num2_destroy(parts);
            num2_destroy(parts + 1);
            num2_destroy(&result);
            num2_destroy(&n);
        }
        num2_destroy(&source);
        num2_destroy(&r);
        num2_destroy(&i);
    }
    mpq_clears(a, b, real, imaginary, actual, (mpq_ptr)0);
}

static void named_sum_cases(void)
{
    const size_t precisions[] = {53, 106, 256, 1024};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    require(!num2_set_default_prec_bits(17));
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        current_case = 200 + p;
        const number2_t positive[] = {NUM2_PI_2, NUM2_INV_E, NUM2_2_SQRTPI};
        const number2_t negative[] = {NUM2_NEG_PI_2, NUM2_NEG_INV_E, NUM2_NEG_TWO_OVER_SQRT_PI};
        for (unsigned identity = 0; identity < 3; ++identity) {
            number2_t left = num2_const_prec(positive[identity], current_precision);
            number2_t right = num2_const_prec(negative[identity], current_precision);
            require(num2_is_valid(left) && num2_is_valid(right));
            number2_t result = num2_beta(left, right), reverse = num2_beta(right, left);
            require(num2_is_valid(result) && num2_is_zero(result));
            require(num2_is_valid(reverse) && num2_is_zero(reverse));
            num2_destroy(&left);
            num2_destroy(&right);
            num2_destroy(&result);
            num2_destroy(&reverse);
        }
        number2_t a = num2_const_prec(NUM2_PI_2, current_precision);
        number2_t opposite = num2_const_prec(NUM2_NEG_PI_2, current_precision);
        require(num2_is_valid(a) && num2_is_valid(opposite));
        number2_t zero = num2_beta(a, opposite);
        require(num2_is_valid(zero) && num2_is_zero(zero));
        num2_destroy(&zero);
        mpfr_t captured, input, right, first, second, actual;
        mpfr_init2(captured, current_precision);
        mpfr_init2(actual, current_precision);
        mpfr_inits2(2 * current_precision + 256, input, right, first, second, (mpfr_ptr)0);
        mpfr_const_pi(captured, MPFR_RNDN);
        mpfr_div_2ui(captured, captured, 1, MPFR_RNDN);
        mpfr_neg(captured, captured, MPFR_RNDN);
        number2_t b = test_num2_from_mpfr(captured), before = num2_clone(b);
        require(num2_is_valid(b) && num2_is_valid(before));
        mpfr_set(right, captured, MPFR_RNDN);
        mpfr_const_pi(input, MPFR_RNDN);
        mpfr_div_2ui(input, input, 1, MPFR_RNDN);
        mpfr_beta(first, input, right, MPFR_RNDN);
        mpfr_prec_round(first, current_precision, MPFR_RNDN);
        mpfr_set_prec(input, 2 * current_precision + 512);
        mpfr_set_prec(right, 2 * current_precision + 512);
        mpfr_set_prec(second, 2 * current_precision + 512);
        mpfr_const_pi(input, MPFR_RNDN);
        mpfr_div_2ui(input, input, 1, MPFR_RNDN);
        mpfr_set(right, captured, MPFR_RNDN);
        mpfr_beta(second, input, right, MPFR_RNDN);
        mpfr_prec_round(second, current_precision, MPFR_RNDN);
        require(mpfr_number_p(first) && !mpfr_zero_p(first) && mpfr_equal_p(first, second));
        for (unsigned m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
            require(!fesetround(modes[m]));
            num2_scope_t *scope = num2_scope_enter();
            require(scope != NULL);
            number2_t result = num2_beta(a, b);
            require(num2_is_valid(result) && test_num2_to_mpfr(result, actual));
            require(mpfr_equal_p(actual, first) && !num2_is_zero(result));
            require(num2_get_prec_bits(result) == current_precision && num2_get_default_prec_bits() == 17);
            require(num2_eq(b, before) && fegetround() == modes[m]);
            result = num2_scope_detach(result);
            num2_scope_leave(&scope);
            require(!scope && !num2_scope_is_active() && num2_is_valid(result));
            num2_destroy(&result);
        }
        num2_destroy(&a);
        num2_destroy(&b);
        num2_destroy(&opposite);
        num2_destroy(&before);
        mpfr_clears(captured, input, right, first, second, actual, (mpfr_ptr)0);
    }
    require(!fesetround(previous));
}

static void failure_case(number2_t a, number2_t b)
{
    number2_t expected = evaluate(a, b), before_a = num2_clone(a), before_b = num2_clone(b);
    size_t saved = num2_get_default_prec_bits();
    require(num2_is_valid(expected) && num2_is_valid(before_a) && num2_is_valid(before_b));
    num2_scope_t *scope = num2_scope_enter();
    require(scope != NULL);
    allocation_requests = 0;
    number2_t baseline = evaluate(a, b);
    size_t requests = allocation_requests;
    require(num2_is_valid(baseline) && num2_eq(baseline, expected));
    num2_destroy(&baseline);
    num2_scope_leave(&scope);
    size_t previous = SIZE_MAX;
    for (size_t selection = 0; selection <= 64; ++selection) {
        size_t failure = selection == 64 ? requests + 1 : selection < 16 || requests < 64 ? selection :
                         16 + (requests - 17) * (selection - 16) / 47;
        if (failure == previous)
            continue;
        previous = failure;
        current_failure = failure;
        scope = num2_scope_enter();
        require(scope != NULL);
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        number2_t result = evaluate(a, b);
        int reported = errno;
        bool injected = allocation_requests > failure;
        fail_at = SIZE_MAX;
        if (injected)
            require(!num2_is_valid(result) && reported == ENOMEM);
        else
            require(num2_is_valid(result) && num2_eq(result, expected));
        num2_destroy(&result);
        num2_scope_leave(&scope);
        require(!scope && !num2_scope_is_active());
        require(num2_eq(a, before_a) && num2_eq(b, before_b));
        require(num2_get_default_prec_bits() == saved);
        result = evaluate(a, b);
        require(num2_is_valid(result) && num2_eq(result, expected));
        num2_destroy(&result);
    }
    num2_destroy(&expected);
    num2_destroy(&before_a);
    num2_destroy(&before_b);
}

static void allocation_cases(void)
{
    const size_t precisions[] = {53, 1024};
    const double inputs[][2] = {{.125, .375}, {-1.25, .75}, {1.25, 2.75}};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        require(!num2_set_default_prec_bits(current_precision));
        for (unsigned i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            if (logarithmic_operation && inputs[i][0] <= 0)
                continue;
            current_case = 300 + 10 * p + i;
            number2_t a = num2_create_from_double(inputs[i][0]), b = num2_create_from_double(inputs[i][1]);
            require(num2_is_valid(a) && num2_is_valid(b));
            failure_case(a, b);
            num2_destroy(&a);
            num2_destroy(&b);
        }
        if (logarithmic_operation)
            continue;
        current_case = 400 + p;
        number2_t real = num2_create_from_frac(17, 43), imag = num2_create_from_frac(103, 43);
        number2_t a = num2_create_from_parts(real, imag), b = num2_create_from_long(7);
        require(num2_is_valid(a) && num2_is_valid(b));
        failure_case(a, b);
        num2_destroy(&real);
        num2_destroy(&imag);
        num2_destroy(&a);
        num2_destroy(&b);
    }
}

static void logarithmic_reference(mpfr_ptr output, size_t work, bool logarithmic)
{
    mpfr_t a, b, sum, left, right, denominator;
    mpfr_inits2(work, a, b, sum, left, right, denominator, (mpfr_ptr)0);
    mpfr_set_ui_2exp(a, 1, 1024, MPFR_RNDN);
    mpfr_set_ui_2exp(b, 1, -1, MPFR_RNDN);
    mpfr_add(sum, a, b, MPFR_RNDN);
    mpfr_lngamma(left, a, MPFR_RNDN);
    mpfr_lngamma(right, b, MPFR_RNDN);
    mpfr_lngamma(denominator, sum, MPFR_RNDN);
    mpfr_add(left, left, right, MPFR_RNDN);
    mpfr_sub(left, left, denominator, MPFR_RNDN);
    if (!logarithmic)
        mpfr_exp(left, left, MPFR_RNDN);
    mpfr_set(output, left, MPFR_RNDN);
    mpfr_clears(a, b, sum, left, right, denominator, (mpfr_ptr)0);
}

static void range_and_domain_cases(void)
{
    const size_t precisions[] = {53, 256};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        current_case = 500 + p;
        require(!num2_set_default_prec_bits(current_precision));
        number2_t huge = num2_shl(NUM2_ONE, 1024), result = num2_beta(huge, NUM2_HALF);
        require(num2_is_valid(huge) && num2_is_valid(result));
        mpfr_t first, second, actual;
        mpfr_inits2(current_precision, first, second, actual, (mpfr_ptr)0);
        logarithmic_reference(first, current_precision + 2048, false);
        logarithmic_reference(second, current_precision + 2304, false);
        require(mpfr_number_p(first) && !mpfr_zero_p(first) && mpfr_equal_p(first, second));
        require(test_num2_to_mpfr(result, actual) && mpfr_equal_p(actual, first));
        num2_destroy(&huge);
        num2_destroy(&result);
        mpfr_clears(first, second, actual, (mpfr_ptr)0);
    }
    current_case = 600;
    number2_t complex = num2_create_from_parts(NUM2_ONE, NUM2_ONE);
    errno = 0;
    number2_t unsupported = num2_beta(complex, NUM2_HALF);
    require(!num2_is_valid(unsupported) && errno == ENOTSUP);
    num2_destroy(&complex);
    number2_t a = num2_create_from_long(-10000), b = num2_create_from_long(5000);
    errno = 0;
    number2_t bounded = num2_beta(a, b);
    require(!num2_is_valid(bounded) && errno == EOVERFLOW);
    num2_destroy(&a);
    num2_destroy(&b);
}

static void logbeta_identities(void)
{
    const size_t precisions[] = {1, 7, 53, 106, 256, 1024};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        current_case = 700 + p;
        require(!num2_set_default_prec_bits(current_precision));
        number2_t unit = num2_logbeta(NUM2_ONE, NUM2_ONE);
        require(num2_is_valid(unit) && num2_is_zero(unit) && num2_get_prec_bits(unit) == current_precision);
        num2_destroy(&unit);
        number2_t real = num2_const_prec(NUM2_HALF, current_precision);
        number2_t cartesian = num2_create_from_parts(real, NUM2_ZERO);
        number2_t result = num2_logbeta(cartesian, real);
        require(num2_is_valid(result) && !num2_is_exact(result));
        number2_t imaginary = num2_imag_part(result), component = num2_real_part(result);
        number2_t scalar = num2_logbeta(real, real);
        require(num2_is_valid(imaginary) && num2_is_zero(imaginary));
        require(num2_is_valid(component) && num2_is_valid(scalar) && num2_eq(component, scalar));
        size_t grown = current_precision + 192;
        require(!num2_set_prec_bits(&scalar, grown));
        mpfr_t expected, captured;
        mpfr_inits2(grown, expected, captured, (mpfr_ptr)0);
        mpfr_t work;
        mpfr_init2(work, grown + 128);
        mpfr_const_pi(work, MPFR_RNDN);
        mpfr_log(work, work, MPFR_RNDN);
        mpfr_set(expected, work, MPFR_RNDN);
        mpq_t exact;
        mpq_init(exact);
        require(test_num2_to_q(scalar, exact));
        mpfr_set_q(captured, exact, MPFR_RNDN);
        require(mpfr_equal_p(captured, expected));
        mpq_clear(exact);
        mpfr_clear(work);
        mpfr_clears(expected, captured, (mpfr_ptr)0);
        num2_destroy(&real);
        num2_destroy(&cartesian);
        num2_destroy(&result);
        num2_destroy(&imaginary);
        num2_destroy(&component);
        num2_destroy(&scalar);
        number2_t invalid = {0};
        errno = 0;
        result = num2_logbeta(invalid, NUM2_ONE);
        require(!num2_is_valid(result) && errno == EINVAL);
        const number2_t excluded[] = {NUM2_ZERO, NUM2_NEG_ONE};
        for (unsigned i = 0; i < 2; ++i) {
            errno = 0;
            result = num2_logbeta(excluded[i], NUM2_ONE);
            require(!num2_is_valid(result) && errno == EDOM);
        }
    }
    current_case = 800;
    number2_t complex = num2_create_from_parts(NUM2_ONE, NUM2_ONE);
    errno = 0;
    number2_t result = num2_logbeta(complex, NUM2_ONE);
    require(!num2_is_valid(result) && errno == ENOTSUP);
    num2_destroy(&complex);
}

static void logbeta_near_unit(void)
{
    const size_t precisions[] = {7, 53, 106, 256};
    mpq_t source;
    mpq_init(source);
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        current_case = 900 + p;
        require(!num2_set_default_prec_bits(current_precision));
        size_t shift = 4 * current_precision + 80;
        mpfr_t input, expected, confirm, actual;
        mpfr_inits2(current_precision + shift + 128, input, expected, confirm, (mpfr_ptr)0);
        mpfr_init2(actual, current_precision);
        for (int direction = -1; direction <= 1; direction += 2) {
            mpz_set_ui(mpq_denref(source), 1);
            mpz_mul_2exp(mpq_denref(source), mpq_denref(source), shift);
            mpz_set(mpq_numref(source), mpq_denref(source));
            if (direction > 0)
                mpz_add_ui(mpq_numref(source), mpq_numref(source), 1);
            else
                mpz_sub_ui(mpq_numref(source), mpq_numref(source), 1);
            number2_t value = test_num2_from_q(source), result = num2_logbeta(NUM2_ONE, value);
            require(num2_is_valid(value) && num2_is_valid(result) && !num2_is_zero(result));
            mpfr_set_q(input, source, MPFR_RNDN);
            mpfr_log(expected, input, MPFR_RNDN);
            mpfr_neg(expected, expected, MPFR_RNDN);
            mpfr_prec_round(expected, current_precision, MPFR_RNDN);
            mpfr_set_prec(input, current_precision + shift + 384);
            mpfr_set_q(input, source, MPFR_RNDN);
            mpfr_log(confirm, input, MPFR_RNDN);
            mpfr_neg(confirm, confirm, MPFR_RNDN);
            mpfr_prec_round(confirm, current_precision, MPFR_RNDN);
            require(mpfr_equal_p(expected, confirm));
            require(test_num2_to_mpfr(result, actual) && mpfr_equal_p(actual, expected));
            num2_destroy(&value);
            num2_destroy(&result);
        }
        mpfr_clears(input, expected, confirm, actual, (mpfr_ptr)0);
    }
    mpq_clear(source);
}

static void logbeta_large_range(void)
{
    const size_t precisions[] = {53, 256};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        current_case = 1000 + p;
        require(!num2_set_default_prec_bits(current_precision));
        number2_t huge = num2_shl(NUM2_ONE, 1024), result = num2_logbeta(huge, NUM2_HALF);
        require(num2_is_valid(huge) && num2_is_valid(result));
        mpfr_t first, second, actual;
        mpfr_inits2(current_precision, first, second, actual, (mpfr_ptr)0);
        logarithmic_reference(first, current_precision + 2048, true);
        logarithmic_reference(second, current_precision + 2304, true);
        require(mpfr_number_p(first) && mpfr_equal_p(first, second));
        require(test_num2_to_mpfr(result, actual) && mpfr_equal_p(actual, first));
        num2_destroy(&huge);
        num2_destroy(&result);
        mpfr_clears(first, second, actual, (mpfr_ptr)0);
    }
}

int main(void)
{
    size_t saved = num2_get_default_prec_bits();
    const size_t precisions[] = {1, 7, 53, 106, 256, 1024, 4096};
    bool only_logarithmic = getenv("NUMBER2_TEST_BETA_LOGARITHMIC") != NULL;
    for (unsigned operation = only_logarithmic ? 1 : 0; operation < 2; ++operation) {
        logarithmic_operation = operation != 0;
        for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            current_precision = precisions[p];
            require(!num2_set_default_prec_bits(current_precision));
            real_cases(current_precision);
            printf("PASS %sbeta real precision=%zu\n", logarithmic_operation ? "log" : "", current_precision);
            fflush(stdout);
        }
        if (!logarithmic_operation) {
            complex_integer_cases();
            named_sum_cases();
            range_and_domain_cases();
        } else {
            logbeta_identities();
            logbeta_near_unit();
            logbeta_large_range();
        }
        allocation_cases();
    }
    require(!num2_set_default_prec_bits(saved));
    mpfr_free_cache();
    printf("PASS beta: %zu assertions\n", assertions);
    return 0;
}
