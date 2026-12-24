/**
 * @file generate_normal_native_data.c
 * @brief Generate native Gaussian range-reduction pairs and independently check their error budget.
 *
 * Number2 evaluates2^(j/1024)/sqrt(2*pi) at512 and1024 bits and supplies every emitted digit.
 * An independent1536-bit MPFR closed form checks the resulting two-double pair within2^-100
 * relatively. The complete header is assembled with string_t and written through the file API
 * only after all rows pass. Reference arithmetic never enters the numerical library.
 */
#include <fenv.h>
#include <math.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>

#include "file-t.h"
#include "string-t.h"
#include "number2-t.h"

static bool native_row(unsigned row, size_t precision, qfloat_t *pair)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(precision))
        return false;
    number2_t index = num2_create_from_long(row), divisor = num2_create_from_long(1024);
    number2_t logarithm = num2_mul(NUM2_LN2, index);
    number2_t argument = num2_div(logarithm, divisor);
    number2_t exponential = num2_exp(argument);
    number2_t density = num2_mul(exponential, NUM2_INV_SQRT_2PI);
    if (!num2_is_valid(density))
        return false;
    *pair = num2_to_qfloat(density);
    return isfinite(pair->hi) && isfinite(pair->lo) && pair->hi > 0;
}

static bool reference_pair(mpfr_srcptr expected, qfloat_t pair, bool relative)
{
    mpfr_t actual, error, bound;
    mpfr_inits2(1536, actual, error, bound, (mpfr_ptr)0);
    if (relative) {
        mpfr_set_d(actual, pair.lo, MPFR_RNDN);
        mpfr_add_ui(actual, actual, 1, MPFR_RNDN);
        mpfr_mul_d(actual, actual, pair.hi, MPFR_RNDN);
    } else {
        mpfr_set_d(actual, pair.hi, MPFR_RNDN);
        mpfr_add_d(actual, actual, pair.lo, MPFR_RNDN);
    }
    mpfr_sub(error, actual, expected, MPFR_RNDN);
    mpfr_abs(error, error, MPFR_RNDN);
    mpfr_div_2ui(bound, expected, 100, MPFR_RNDN);
    bool ok = mpfr_less_p(error, bound);
    mpfr_clears(actual, error, bound, (mpfr_ptr)0);
    return ok;
}

static bool reference_row(unsigned row, qfloat_t pair, bool relative)
{
    mpfr_t expected, root;
    mpfr_inits2(1536, expected, root, (mpfr_ptr)0);
    mpfr_set_ui(expected, row, MPFR_RNDN);
    mpfr_div_2ui(expected, expected, 10, MPFR_RNDN);
    mpfr_exp2(expected, expected, MPFR_RNDN);
    mpfr_const_pi(root, MPFR_RNDN);
    mpfr_mul_2ui(root, root, 1, MPFR_RNDN);
    mpfr_sqrt(root, root, MPFR_RNDN);
    mpfr_div(expected, expected, root, MPFR_RNDN);
    bool ok = reference_pair(expected, pair, relative);
    mpfr_clears(expected, root, (mpfr_ptr)0);
    return ok;
}

/* Generate a complete checked header at the caller's explicit local output path. */
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    int saved_mode = fegetround();
    size_t saved_precision = num2_get_default_prec_bits();
    if (fesetround(FE_TONEAREST))
        return 1;
    string_t *text = string_new_with(
        "/**\n * @file numf_normal_native_data.h\n"
        " * @brief Native generated Gaussian range-reduction pairs for bounded binary64 work.\n *\n"
        " * Regenerate with tools/generate_normal_native_data.c. Number2 supplies both double\n"
        " * components; independent wider checks bound every pair's relative error below2^-100.\n"
        " * Only the owning Numf implementation consumes this immutable directly indexed table.\n */\n"
        "#pragma once\n#if !defined(MARS_NUMF_NORMAL_NATIVE_DATA_INTERNAL_ACCESS)\n"
        "#error \"Define MARS_NUMF_NORMAL_NATIVE_DATA_INTERNAL_ACCESS immediately before this header\"\n#endif\n\n");
    bool ok = text && !num2_set_default_prec_bits(1024);
    number2_t logarithm = ok ? num2_const_prec(NUM2_LN2, 1024) : (number2_t){0};
    qfloat_t split = num2_to_qfloat(logarithm);
    num2_destroy(&logarithm);
    split.hi = ldexp(split.hi, -10);
    split.lo = ldexp(split.lo, -10);
    mpfr_t expected_logarithm;
    mpfr_init2(expected_logarithm, 1536);
    mpfr_const_log2(expected_logarithm, MPFR_RNDN);
    mpfr_div_2ui(expected_logarithm, expected_logarithm, 10, MPFR_RNDN);
    ok = ok && reference_pair(expected_logarithm, split, false);
    mpfr_clear(expected_logarithm);
    if (ok)
        ok = string_append_format(text,
            "/** @brief Immutable high/residual split ofln(2)/1024, with static lifetime and no release. */\n"
            "static const double normal_ln2_grid[2] = {%a, %a};\n\n", split.hi, split.lo) >= 0;
    if (ok)
        ok = string_append_cstr(text,
        "/**\n * @brief Immutable high/relative-correction pairs for2^(j/1024)/sqrt(2*pi), j=0..1023.\n"
        " * Static-lifetime numerical data require no release and are never modified.\n */\n"
        "static const double normal_density_grid[1024][2] = {\n") >= 0;
    for (unsigned row = 0; row < 1024 && ok; ++row) {
        qfloat_t first, second;
        ok = native_row(row, 512, &first) && native_row(row, 1024, &second) &&
             first.hi == second.hi && first.lo == second.lo && reference_row(row, second, false);
        if (ok) {
            second.lo /= second.hi;
            ok = reference_row(row, second, true);
        }
        if (ok)
            ok = string_append_format(text, "    [%4u] = {%a, %a},\n", row, second.hi, second.lo) >= 0;
        if (!ok)
            fprintf(stderr, "FAIL native Gaussian coefficient row=%u\n", row);
    }
    if (ok)
        ok = string_append_cstr(text, "};\n") >= 0;
    file_t *output = ok ? file_new_cstr(argv[1]) : NULL;
    ok = ok && output && file_write_all_text(output, text);
    file_free(output);
    string_free(text);
    ok = !num2_set_default_prec_bits(saved_precision) && !fesetround(saved_mode) && ok;
    mpfr_free_cache();
    if (ok)
        puts("PASS native Gaussian data:1024 independently checked relative pairs and logarithmic split");
    return !ok;
}
