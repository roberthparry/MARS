/**
 * @file special_limits_reference.c
 * @brief Independent real closed forms shared by mathematical-limit tests and owning comparisons.
 *
 * Direct MPFR functions stay direct entries in the operation table. Composite Gaussian and integral
 * references evaluate their defining real formulas with independent MPFR temporaries. Bracketed inverse
 * error references supply no seed or coefficient to Number2. This file never enters the numerical archive.
 */
#include <limits.h>
#include <mpfr.h>
#include <stddef.h>
#include <stdbool.h>

#include "special_limits_reference.h"
#define MARS_ERROR_INVERSE_REFERENCE_ACCESS
#include "error_inverse_reference.h"

static int inverse_erf(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    (void)rounding;
    if (mpfr_nan_p(source)) { mpfr_set_nan(output); return 0; }
    return error_inverse_reference(output, source, false, 512) ? 0 : INT_MIN;
}

static int inverse_erfc(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    (void)rounding;
    if (mpfr_nan_p(source)) { mpfr_set_nan(output); return 0; }
    return error_inverse_reference(output, source, true, 512) ? 0 : INT_MIN;
}

static int exponential_tail(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    mpfr_neg(output, source, rounding);
    mpfr_eint(output, output, rounding);
    mpfr_neg(output, output, rounding);
    return 0;
}

static int logarithmic_integral(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    mpfr_log(output, source, rounding);
    mpfr_eint(output, output, rounding);
    return 0;
}

static int normal_cdf(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    mpfr_t root;
    mpfr_init2(root, mpfr_get_prec(output));
    mpfr_set_ui(root, 2, rounding);
    mpfr_sqrt(root, root, rounding);
    mpfr_div(output, source, root, rounding);
    mpfr_neg(output, output, rounding);
    mpfr_erfc(output, output, rounding);
    mpfr_div_2ui(output, output, 1, rounding);
    mpfr_clear(root);
    return 0;
}

static int normal_pdf(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    mpfr_t scale;
    mpfr_init2(scale, mpfr_get_prec(output));
    mpfr_const_pi(scale, rounding);
    mpfr_mul_ui(scale, scale, 2, rounding);
    mpfr_sqrt(scale, scale, rounding);
    mpfr_mul(output, source, source, rounding);
    mpfr_div_si(output, output, -2, rounding);
    mpfr_exp(output, output, rounding);
    mpfr_div(output, output, scale, rounding);
    mpfr_clear(scale);
    return 0;
}

static int normal_logpdf(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    mpfr_t scale;
    mpfr_init2(scale, mpfr_get_prec(output));
    mpfr_const_pi(scale, rounding);
    mpfr_mul_ui(scale, scale, 2, rounding);
    mpfr_log(scale, scale, rounding);
    mpfr_div_2ui(scale, scale, 1, rounding);
    mpfr_mul(output, source, source, rounding);
    mpfr_div_si(output, output, -2, rounding);
    mpfr_sub(output, output, scale, rounding);
    mpfr_clear(scale);
    return 0;
}

static int normal_inverse(mpfr_ptr output, mpfr_srcptr source, bool logarithmic, mpfr_rnd_t rounding)
{
    mpfr_t scale;
    mpfr_init2(scale, mpfr_get_prec(output));
    mpfr_const_pi(scale, rounding);
    mpfr_mul_ui(scale, scale, 2, rounding);
    mpfr_log(scale, scale, rounding);
    if (logarithmic) mpfr_set(output, source, rounding);
    else mpfr_log(output, source, rounding);
    mpfr_mul_ui(output, output, 2, rounding);
    mpfr_add(output, output, scale, rounding);
    mpfr_neg(output, output, rounding);
    mpfr_sqrt(output, output, rounding);
    mpfr_clear(scale);
    return 0;
}

static int normal_pdf_inverse(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    return normal_inverse(output, source, false, rounding);
}

static int normal_logpdf_inverse(mpfr_ptr output, mpfr_srcptr source, mpfr_rnd_t rounding)
{
    return normal_inverse(output, source, true, rounding);
}

/* Direct indexing retains direct MPFR entry points for functions which that library implements. */
test_special_limit_fn test_special_limit_operation(unsigned family)
{
    static const test_special_limit_fn functions[] = {
        [0]  = mpfr_erf,
        [1]  = mpfr_erfc,
        [2]  = inverse_erf,
        [3]  = inverse_erfc,
        [4]  = mpfr_eint,
        [5]  = exponential_tail,
        [6]  = logarithmic_integral,
        [7]  = normal_cdf,
        [8]  = normal_pdf,
        [9]  = normal_logpdf,
        [10] = normal_pdf_inverse,
        [11] = normal_logpdf_inverse,
    };
    return family < sizeof(functions) / sizeof(*functions) ? functions[family] : NULL;
}
