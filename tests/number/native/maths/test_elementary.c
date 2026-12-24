/**
 * @file test_elementary.c
 * @brief Independent MPFR checks for native Number2 elementary mathematical families.
 *
 * Dyadic fixtures and endpoint perturbations exercise function domains, signed zero and increasing
 * precision. Wide logarithms additionally straddle the AGM dispatch and cancellation boundaries using
 * source tails longer than the requested result. Reference evaluation happens only in this executable.
 * Source values remain live and unchanged across every call; no memory-tool runtime is used.
 * Optional indices isolate a failing family.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <gmp.h>
#include <math.h>
#include <mpfr.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"
#define MARS_NUMF_MATHS_INTERNAL_ACCESS
#include "numf_maths.h"

static size_t assertions;

/* Composition references round only after an independently guarded MPFR reciprocal and inverse. */
static int reference_reciprocal(mpfr_ptr output, mpfr_srcptr input, mpfr_rnd_t rounding,
                                int (*inverse)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t))
{
    mpfr_prec_t precision = mpfr_get_prec(output) + mpfr_min_prec(input) + 192;
    mpfr_t working;
    mpfr_init2(working, precision);
    mpfr_ui_div(working, 1, input, MPFR_RNDN);
    inverse(working, working, MPFR_RNDN);
    int result = mpfr_set(output, working, rounding);
    mpfr_clear(working);
    return result;
}

static int reference_asec(mpfr_ptr output, mpfr_srcptr input, mpfr_rnd_t rounding)
{
    return reference_reciprocal(output, input, rounding, mpfr_acos);
}

static int reference_acosec(mpfr_ptr output, mpfr_srcptr input, mpfr_rnd_t rounding)
{
    return reference_reciprocal(output, input, rounding, mpfr_asin);
}

static int reference_asech(mpfr_ptr output, mpfr_srcptr input, mpfr_rnd_t rounding)
{
    return reference_reciprocal(output, input, rounding, mpfr_acosh);
}

static int reference_acosech(mpfr_ptr output, mpfr_srcptr input, mpfr_rnd_t rounding)
{
    return reference_reciprocal(output, input, rounding, mpfr_asinh);
}

static int reference_acoth(mpfr_ptr output, mpfr_srcptr input, mpfr_rnd_t rounding)
{
    return reference_reciprocal(output, input, rounding, mpfr_atanh);
}

static int reference_acot(mpfr_ptr output, mpfr_srcptr input, mpfr_rnd_t rounding)
{
    mpfr_t one;
    mpfr_init2(one, 2);
    mpfr_set_ui(one, 1, MPFR_RNDN);
    int result = mpfr_atan2(output, one, input, rounding);
    mpfr_clear(one);
    return result;
}
static int (*const reference[NUMF_MATH_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
    [NUMF_EXP]       = mpfr_exp,
    [NUMF_EXPM1]     = mpfr_expm1,
    [NUMF_EXP2]      = mpfr_exp2,
    [NUMF_EXP10]     = mpfr_exp10,
    [NUMF_LOG]       = mpfr_log,
    [NUMF_LOG1P]     = mpfr_log1p,
    [NUMF_LOG2]      = mpfr_log2,
    [NUMF_LOG10]     = mpfr_log10,
    [NUMF_SIN]       = mpfr_sin,
    [NUMF_COS]       = mpfr_cos,
    [NUMF_TAN]       = mpfr_tan,
    [NUMF_ASIN]      = mpfr_asin,
    [NUMF_ACOS]      = mpfr_acos,
    [NUMF_ATAN]      = mpfr_atan,
    [NUMF_SEC]       = mpfr_sec,
    [NUMF_COSEC]     = mpfr_csc,
    [NUMF_COT]       = mpfr_cot,
    [NUMF_SINH]      = mpfr_sinh,
    [NUMF_COSH]      = mpfr_cosh,
    [NUMF_TANH]      = mpfr_tanh,
    [NUMF_ASINH]     = mpfr_asinh,
    [NUMF_ACOSH]     = mpfr_acosh,
    [NUMF_ATANH]     = mpfr_atanh,
    [NUMF_SECH]      = mpfr_sech,
    [NUMF_COSECH]    = mpfr_csch,
    [NUMF_COTH]      = mpfr_coth,
    [NUMF_MATH_SQRT] = mpfr_sqrt,
    [NUMF_CUBRT]     = mpfr_cbrt,
    [NUMF_ASEC]      = reference_asec,
    [NUMF_ACOSEC]    = reference_acosec,
    [NUMF_ACOT]      = reference_acot,
    [NUMF_ASECH]     = reference_asech,
    [NUMF_ACOSECH]   = reference_acosech,
    [NUMF_ACOTH]     = reference_acoth,
};

static void check_reference(numf_math_t op, const numf_t *source, mpfr_srcptr input,
                            mpfr_srcptr expected, size_t bits)
{
    mpfr_t actual;
    mpfr_init2(actual, bits);
    errno = 0;
    numf_t *answer = numf_elementary(op, source, bits);
    bool ok;
    if (!mpfr_number_p(expected)) {
        static const bool zero_poles[NUMF_MATH_COUNT] = {
            [NUMF_COSEC] = true,
            [NUMF_COT] = true,
            [NUMF_COSECH] = true,
            [NUMF_COTH] = true,
        };
        bool required = mpfr_inf_p(expected) && zero_poles[op] && numf_is_zero(source);
        if (!answer)
            ok = !required;
        else if (mpfr_inf_p(expected)) {
            mpfr_set_inf(actual, numf_signbit(answer) ? -1 : 1);
            ok = numf_classification(answer) == NUMF_CLASS_INFINITY && numf_precision(answer) == bits &&
                 numf_signbit(answer) == !!mpfr_signbit(expected);
        } else {
            mpfr_set_nan(actual);
            ok = numf_classification(source) == NUMF_CLASS_NAN &&
                 numf_classification(answer) == NUMF_CLASS_NAN && numf_precision(answer) == bits;
        }
    } else {
        numf_view_t view;
        ok = answer && numf_borrow(answer, &view) && view.precision == bits;
        if (ok) {
            mpz_t integer;
            mpz_init(integer);
            mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
            mpfr_set_z_2exp(actual, integer, view.scale, MPFR_RNDN);
            if (view.negative)
                mpfr_neg(actual, actual, MPFR_RNDN);
            if (!view.count)
                mpfr_set_zero(actual, view.negative ? -1 : 1);
            mpz_clear(integer);
            ok = mpfr_equal_p(actual, expected) && mpfr_signbit(actual) == mpfr_signbit(expected);
        }
    }
    ++assertions;
    if (!ok) {
        fprintf(stderr, "FAIL elementary op %u precision %zu errno %d\n", op, bits, errno);
        mpfr_fprintf(stderr, "input=%.100Rg\nactual=%.100Rg\nexpected=%.100Rg\n", input, actual, expected);
        exit(1);
    }
    numf_free(answer);
    mpfr_clear(actual);
}

static void check(numf_math_t op, const numf_t *source, mpfr_srcptr input, size_t bits)
{
    mpfr_t expected;
    mpfr_init2(expected, bits);
    reference[op](expected, input, MPFR_RNDN);
    check_reference(op, source, input, expected, bits);
    mpfr_clear(expected);
}

/* Exact exponents provide an independent reference even when the input's exponent exceeds MPFR's range. */
static void binary_logarithm_powers(size_t requested)
{
    const int64_t exponents[] = {INT64_MIN, INT64_MIN + 1, -1075, -1074, -401, -64, -3, -1, 0,
                                 1, 3, 64, 401, 1024, 1075, INT64_MAX - 1, INT64_MAX};
    const size_t precisions[] = {1, 2, 16, 53, 64, 65, 106, 128, 256, 1024, 6656};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpz_t exponent;
    mpz_init(exponent);
    mpfr_t expected, diagnostic;
    mpfr_inits2(64, expected, diagnostic, (mpfr_ptr)0);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        mpfr_set_prec(expected, precision);
        for (size_t e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
            uint64_t one = 1, magnitude = exponents[e] < 0 ? 0 - (uint64_t)exponents[e] : (uint64_t)exponents[e];
            mpz_import(exponent, 1, -1, sizeof(magnitude), 0, 0, &magnitude);
            if (exponents[e] < 0)
                mpz_neg(exponent, exponent);
            mpfr_set_z(expected, exponent, MPFR_RNDN);
            mpfr_set_z(diagnostic, exponent, MPFR_RNDN);
            numf_t *input = numf_from_words(&one, 1, exponents[e], false, 53);
            for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                if (fesetround(modes[m]))
                    abort();
                check_reference(NUMF_LOG2, input, diagnostic, expected, precision);
                if (fegetround() != modes[m])
                    abort();
            }
            numf_free(input);
        }
    }
    if (fesetround(previous))
        abort();
    mpz_clear(exponent);
    mpfr_clears(expected, diagnostic, (mpfr_ptr)0);
}

/* A named descriptor must not lose source precision when the result budget is smaller. */
static void binary_logarithm_named(size_t requested)
{
    const number2_t constants[] = {NUM2_PHI, NUM2_PI, NUM2_E, NUM2_LN2};
    const size_t precisions[] = {1, 2, 16, 53, 64, 106, 256};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    size_t saved_precision = num2_get_default_prec_bits();
    int saved_mode = fegetround();
    if (num2_set_default_prec_bits(384))
        abort();
    mpfr_t reference[4];
    for (size_t i = 0; i < 4; ++i)
        mpfr_init2(reference[i], 512);
    mpfr_sqrt_ui(reference[0], 5, MPFR_RNDN);
    mpfr_add_ui(reference[0], reference[0], 1, MPFR_RNDN);
    mpfr_div_2ui(reference[0], reference[0], 1, MPFR_RNDN);
    mpfr_const_pi(reference[1], MPFR_RNDN);
    mpfr_set_ui(reference[2], 1, MPFR_RNDN);
    mpfr_exp(reference[2], reference[2], MPFR_RNDN);
    mpfr_const_log2(reference[3], MPFR_RNDN);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        if (requested && requested != precisions[p])
            continue;
        for (size_t i = 0; i < 4; ++i) {
            for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                if (fesetround(modes[m]))
                    abort();
                check(NUMF_LOG2, num2_payload(constants + i), reference[i], precisions[p]);
                if (fegetround() != modes[m])
                    abort();
            }
        }
    }
    for (size_t i = 0; i < 4; ++i)
        mpfr_clear(reference[i]);
    if (num2_set_default_prec_bits(saved_precision) || fesetround(saved_mode))
        abort();
}

static void ordering(void)
{
    mpfr_t reference[2];
    mpfr_init2(reference[0], 1024);
    mpfr_init2(reference[1], 1024);
    mpz_t integer;
    mpz_init(integer);
    uint64_t state = UINT64_C(8394476321);
    for (unsigned sample = 0; sample < 4096; ++sample) {
        numf_t *values[2] = {0};
        for (unsigned side = 0; side < 2; ++side) {
            uint64_t words[16];
            state = state * UINT64_C(6364136223846793005) + 1;
            size_t count = 1 + ((state >> 24) & 15);
            unsigned trim = (state >> 32) & 63;
            bool negative = state & 1;
            for (size_t i = 0; i < count; ++i) {
                state = state * UINT64_C(6364136223846793005) + 1;
                words[i] = state;
            }
            words[count - 1] = (words[count - 1] >> trim) | 1;
            size_t bits = (count - 1) * 64 + 64 - __builtin_clzll(words[count - 1]);
            int64_t scale = -(int64_t)bits + (sample % 3 ? 0 : (int)side - 1);
            if (!(sample % 31))
                count = 0;
            values[side] = numf_from_words(words, count, scale, negative, 1024);
            mpz_import(integer, count, -1, sizeof(*words), 0, 0, words);
            if (negative)
                mpz_neg(integer, integer);
            mpfr_set_z_2exp(reference[side], integer, scale, MPFR_RNDN);
        }
        int expected = mpfr_cmp(reference[0], reference[1]);
        expected = (expected > 0) - (expected < 0);
        if (!values[0] || !values[1] || numf_order(values[0], values[1]) != expected ||
            numf_order(values[1], values[0]) != -expected || numf_order(values[0], values[0])) {
            fprintf(stderr, "Finite ordering mismatch at sample %u\n", sample);
            exit(1);
        }
        assertions += 3;
        numf_free(values[0]);
        numf_free(values[1]);
    }
    mpz_clear(integer);
    mpfr_clear(reference[0]);
    mpfr_clear(reference[1]);
}

/* A single differing source bit fixes the expected prefix independently of subtraction or convergence. */
static void common_prefix_boundaries(void)
{
    const size_t counts[] = {1, 2, 3, 17, 33, 65, 257};
    const unsigned trims[] = {0, 1, 31, 63};
    const size_t positions[] = {1, 31, 63, 64, 65, 127, 128, 129, 1023, 2047};
    for (size_t c = 0; c < sizeof(counts) / sizeof(*counts); ++c) {
        size_t count = counts[c];
        for (size_t t = 0; t < sizeof(trims) / sizeof(*trims); ++t) {
            unsigned trim = trims[t];
            size_t bits = count * 64 - trim;
            const size_t limits[] = {0, 1, 64, 129, bits + 1};
            for (size_t p = 0; p <= sizeof(positions) / sizeof(*positions); ++p) {
                size_t position = p < sizeof(positions) / sizeof(*positions) ? positions[p] : bits - 1;
                if (!position || position >= bits)
                    continue;
                uint64_t words[count];
                for (size_t i = 0; i < count; ++i)
                    words[i] = 0;
                words[count - 1] = UINT64_C(1) << (63 - trim);
                for (unsigned sign = 0; sign < 2; ++sign) {
                    numf_t *left = numf_from_words(words, count, -(int64_t)bits, sign, bits);
                    size_t bit = bits - 1 - position;
                    words[bit / 64] |= UINT64_C(1) << (bit % 64);
                    numf_t *right = numf_from_words(words, count, -(int64_t)bits, sign, bits);
                    words[bit / 64] &= ~(UINT64_C(1) << (bit % 64));
                    for (size_t l = 0; l < sizeof(limits) / sizeof(*limits); ++l) {
                        size_t expected = position < limits[l] ? position : limits[l];
                        if (!left || !right || numf_common_prefix(left, right, limits[l]) != expected ||
                            numf_common_prefix(right, left, limits[l]) != expected ||
                            numf_common_prefix(left, left, limits[l]) != limits[l]) {
                            fprintf(stderr, "Shared prefix: words=%zu trim=%u position=%zu limit=%zu\n",
                                    count, trim, position, limits[l]);
                            exit(1);
                        }
                        assertions += 3;
                    }
                    numf_free(left);
                    numf_free(right);
                }
            }
        }
    }
}

static void paired_boundaries(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {1, 2, 53, 64, 65, 96, 106, 107, 127, 128, 256, 448, 468, 469, 476, 477, 512, 1024};
    const unsigned centres[] = {1, 16384, 32768, 65536};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t input;
    mpfr_init2(input, 2048);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        for (size_t c = 0; c < sizeof(centres) / sizeof(*centres); ++c) {
            for (int side = -1; side <= 1; ++side) {
                mpz_set_ui(magnitude, centres[c]);
                mpz_mul_2exp(magnitude, magnitude, precision);
                if (side < 0)
                    mpz_sub_ui(magnitude, magnitude, 1);
                else if (side > 0)
                    mpz_add_ui(magnitude, magnitude, 1);
                uint64_t words[18];
                size_t count;
                mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, magnitude);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    int64_t scale = -(int64_t)precision - 16;
                    numf_t *value = numf_from_words(words, count, scale, negative, precision + 32);
                    mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                        if (fesetround(modes[m]))
                            abort();
                        check(operation, value, input, precision);
                        if (fegetround() != modes[m])
                            abort();
                    }
                    numf_free(value);
                }
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
    mpz_clear(magnitude);
}

static void hyperbolic_log_boundaries(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {1, 2, 53, 64, 96, 106, 128, 256, 512, 1024};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t input;
    mpfr_init2(input, 2048);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        const unsigned numerators[] = {1, 9, 5}, denominators[] = {2, 3, 2};
        size_t first = operation == NUMF_ASINH ? 0 : 1, limit = operation == NUMF_ASINH ? 1 : 3;
        for (size_t anchor = first; anchor < limit; ++anchor) {
            for (int neighbour = -1; neighbour <= 1; ++neighbour) {
                mpz_set_ui(magnitude, numerators[anchor]);
                mpz_mul_2exp(magnitude, magnitude, precision + 32);
                if (neighbour < 0)
                    mpz_sub_ui(magnitude, magnitude, 1);
                else if (neighbour > 0)
                    mpz_add_ui(magnitude, magnitude, 1);
                uint64_t words[18];
                size_t count;
                mpz_export(words, &count, -1, sizeof(*words), 0, 0, magnitude);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    int64_t scale = -(int64_t)precision - 32 - denominators[anchor];
                    numf_t *source = numf_from_words(words, count, scale, negative, precision + 48);
                    mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                        if (fesetround(modes[m]))
                            abort();
                        check(operation, source, input, precision);
                        if (fegetround() != modes[m])
                            abort();
                    }
                    numf_free(source);
                }
            }
        }
    }
    if (fesetround(saved))
        abort();
    mpfr_clear(input);
    mpz_clear(magnitude);
}

static void paired_work_bounds(void)
{
    const size_t precisions[] = {31, 32, 53, 63, 64, 65, 83, 91, 95, 96, 101, 106, 127, 128, 137, 138,
                                 159, 160, 161, 191, 192, 255, 256, 288, 335, 336, 337, 341, 342, 343, 344,
                                 352, 467, 468, 469, 470, 512, 8191, 8192, 8193};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_rounding = fegetround();
    const double inputs[] = {.125, -.375, .8125, -.75, .3141592653589793, -.2718281828459045,
                             0x1.fffffffffffffp-1, 0x1.fffffffffffffp-18, 0x1p-17, 0x1.0000000000001p-17,
                             0x1p-5, -0x1p-5, 0x1.fffffffffffffp-6, 0x1.0000000000001p-5, 1, -1,
                             1.125, -1.25, 2.3953488372093021, -3.1702127659574466, 7.99, -7.99};
    bool (*const pairs[])(const numf_t *, size_t, numf_t **, numf_t **) = {
        numf_sincos_work, numf_sinhcosh_work
    };
    int (*const references[2][2])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
        {mpfr_sin, mpfr_cos}, {mpfr_sinh, mpfr_cosh}
    };
    mpz_t integer;
    mpz_init(integer);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        mpfr_t source, expected, actual, error, bound;
        mpfr_inits2(precision + 96, source, expected, actual, error, bound, (mpfr_ptr)0);
        for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            for (unsigned variant = 0; variant < (precision <= 352 ? 8u : 1u); ++variant) {
                if (fesetround(modes[variant % 4]))
                    abort();
                mpfr_set_d(source, inputs[i], MPFR_RNDN);
                if (variant >= 4) {
                    mpfr_set_ui_2exp(error, 1, -(mpfr_exp_t)precision - 48, MPFR_RNDN);
                    mpfr_add(source, source, error, MPFR_RNDN);
                }
                mpfr_exp_t scale = mpfr_get_z_2exp(integer, source);
                bool negative = mpz_sgn(integer) < 0;
                mpz_abs(integer, integer);
                uint64_t words[132];
                size_t count;
                mpz_export(words, &count, -1, sizeof(*words), 0, 0, integer);
                numf_t *value = numf_from_words(words, count, scale, negative, precision + 96);
                for (unsigned family = 0; family < 2; ++family) {
                    numf_t *outputs[2] = {0};
                    bool ok = value && pairs[family](value, precision, outputs, outputs + 1);
                    for (unsigned component = 0; ok && component < 2; ++component) {
                        numf_view_t view;
                        ok = numf_borrow(outputs[component], &view) && view.precision == precision;
                        if (!ok)
                            break;
                        mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
                        mpfr_set_z_2exp(actual, integer, view.scale, MPFR_RNDN);
                        if (view.negative)
                            mpfr_neg(actual, actual, MPFR_RNDN);
                        references[family][component](expected, source, MPFR_RNDN);
                        mpfr_sub(error, actual, expected, MPFR_RNDN);
                        mpfr_abs(error, error, MPFR_RNDN);
                        mpfr_abs(bound, expected, MPFR_RNDN);
                        mpfr_mul_ui(bound, bound, 128 * precision, MPFR_RNDN);
                        mpfr_div_2ui(bound, bound, precision, MPFR_RNDN);
                        ok = mpfr_lessequal_p(error, bound);
                        ++assertions;
                    }
                    numf_free(outputs[0]);
                    numf_free(outputs[1]);
                    if (!ok) {
                        fprintf(stderr, "Working pair error bound: family=%u p=%zu input=%a variant=%u\n",
                                family, precision, inputs[i], variant);
                        exit(1);
                    }
                }
                numf_free(value);
            }
        }
        mpfr_clears(source, expected, actual, error, bound, (mpfr_ptr)0);
    }
    mpz_clear(integer);
    if (fesetround(saved_rounding))
        abort();
}

/* Exact dyadics on both sides of the certified atan interval boundaries retain the same nearest result. */
static void atan_reduced_neighbours(size_t requested)
{
    const size_t precisions[] = {1, 24, 32, 53, 65, 106, 128, 256, 512, 943, 944, 945, 975, 976, 977,
                                 991, 992, 993, 1023, 1024, 1025, 1983, 1984, 1985,
                                 1999, 2000, 2001, 2047, 2048, 2049, 4096, 6656, 8192, 16384};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpfr_t input;
    mpfr_init2(input, 600);
    mpz_t magnitude;
    mpz_init(magnitude);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        mpfr_set_prec(input, precision + 32);
        const size_t endpoints[] = {1, 2, 3, 13, 14, 15, 16, 17, 23, 24, 25, 31, 32, 33,
                                     precision > 8 ? precision / 2 - 1 : 1,
                                     precision / 2, precision / 2 + 1, precision, precision + 1};
        for (size_t e = 0; e < sizeof(endpoints) / sizeof(*endpoints); ++e) {
            size_t endpoint = endpoints[e];
            if (endpoint > precision + 16)
                continue;
            for (int delta = -1; delta <= 1; ++delta) {
                mpz_set_ui(magnitude, 1);
                mpz_mul_2exp(magnitude, magnitude, precision + 16 - endpoint);
                if (delta < 0)
                    mpz_sub_ui(magnitude, magnitude, 1);
                else if (delta > 0)
                    mpz_add_ui(magnitude, magnitude, 1);
                uint64_t words[(precision + 32 + 63) / 64];
                size_t count;
                mpz_export(words, &count, -1, sizeof(*words), 0, 0, magnitude);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    int64_t scale = -(int64_t)(precision + 16);
                    numf_t *value = numf_from_words(words, count, scale, negative, precision + 32);
                    mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        if (fesetround(modes[mode]))
                            abort();
                        check(NUMF_ATAN, value, input, precision);
                        if (fegetround() != modes[mode])
                            abort();
                    }
                    numf_free(value);
                }
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpz_clear(magnitude);
    mpfr_clear(input);
}

/* Retain input distances at the branch points and at both ends of the real-axis enclosure interval. */
static void inverse_reciprocal_boundaries(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {1, 2, 16, 53, 106, 256, 512, 8099, 8100, 8101, 8192, 16384};
    const unsigned centres[] = {1, 224, 256};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpz_t integer;
    mpz_init(integer);
    mpfr_t input;
    mpfr_init2(input, 640);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && precision != requested)
            continue;
        if (precision > 512 && operation != NUMF_ACOT && operation != NUMF_ACOTH)
            continue;
        mpfr_set_prec(input, precision + 64);
        for (size_t centre = 0; centre < sizeof(centres) / sizeof(*centres); ++centre) {
            for (int side = -1; side <= 1; ++side) {
                mpz_set_ui(integer, centres[centre]);
                mpz_mul_2exp(integer, integer, precision + 40);
                if (side < 0)
                    mpz_sub_ui(integer, integer, 1);
                else if (side > 0)
                    mpz_add_ui(integer, integer, 1);
                uint64_t words[(precision + 64 + 63) / 64];
                size_t count;
                mpz_export(words, &count, -1, sizeof(*words), 0, 0, integer);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    int64_t scale = -(int64_t)precision - 48;
                    numf_t *value = numf_from_words(words, count, scale, negative, precision + 64);
                    mpfr_set_z_2exp(input, integer, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        if (fesetround(modes[mode]))
                            abort();
                        check(operation, value, input, precision);
                        if (fegetround() != modes[mode])
                            abort();
                    }
                    numf_free(value);
                }
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
    mpz_clear(integer);
}

/* Sweep every compact working-grid boundary with source digits exceeding the polynomial's import grid. */
static void polynomial_boundaries(numf_math_t operation, size_t requested)
{
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    uint64_t state = UINT64_C(0x84137a9ce6052dbf);
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t input;
    mpfr_init2(input, 256);
    for (size_t precision = 32; precision <= 112; ++precision) {
        if (requested && precision != requested)
            continue;
        for (unsigned sample = 0; sample < 40; ++sample) {
            state = state * UINT64_C(6364136223846793005) + 1;
            uint64_t words[2] = {state | 1, (state >> 17) & UINT16_MAX};
            if (sample == 0) {
                words[0] = 1;
                words[1] = 0;
            } else if (sample == 1) {
                words[0] = UINT64_MAX;
                words[1] = UINT16_MAX;
            } else if (sample == 2) {
                words[0] = UINT64_C(1) << 63;
                words[1] = 0;
            } else if (sample == 3) {
                words[0] = UINT64_MAX;
                words[1] = 0;
            }
            mpz_import(magnitude, 2, -1, sizeof(uint64_t), 0, 0, words);
            for (unsigned negative = 0; negative < 2; ++negative) {
                numf_t *source = numf_from_words(words, 2, -80, negative, 128);
                mpfr_set_z_2exp(input, magnitude, -80, MPFR_RNDN);
                if (negative)
                    mpfr_neg(input, input, MPFR_RNDN);
                for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                    if (fesetround(modes[m]))
                        abort();
                    check(operation, source, input, precision);
                    if (fegetround() != modes[m])
                        abort();
                }
                numf_free(source);
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
    mpz_clear(magnitude);
}

/* Independent full-width sources straddle wider coefficient-grid and reduced-argument boundaries. */
static void wide_polynomial_boundaries(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {127, 128, 129, 135, 136, 137, 191, 192, 193, 247, 248, 249,
                                 255, 256, 257, 343, 344, 345, 346, 347, 348, 349, 350, 351, 352};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    uint64_t state = UINT64_C(0x3916d51b72e849af);
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t input;
    mpfr_init2(input, 512);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p], bits = precision + 64, count = (bits + 63) / 64;
        if (requested && requested != precision)
            continue;
        for (unsigned sample = 0; sample < 24; ++sample) {
            uint64_t words[7] = {0};
            for (size_t word = 0; word < count; ++word) {
                state = state * UINT64_C(6364136223846793005) + 1;
                words[word] = sample == 0 ? UINT64_MAX : state;
            }
            if (bits % 64)
                words[count - 1] &= (UINT64_C(1) << (bits % 64)) - 1;
            words[(bits - 1) / 64] |= UINT64_C(1) << ((bits - 1) % 64);
            words[0] |= 1;
            mpz_import(magnitude, count, -1, sizeof(uint64_t), 0, 0, words);
            int64_t scale = -(int64_t)bits - sample % 17;
            for (unsigned negative = 0; negative < 2; ++negative) {
                numf_t *source = numf_from_words(words, count, scale, negative, bits);
                mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
                if (negative)
                    mpfr_neg(input, input, MPFR_RNDN);
                for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                    if (fesetround(modes[mode]))
                        abort();
                    check(operation, source, input, precision);
                    if (fegetround() != modes[mode])
                        abort();
                }
                numf_free(source);
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
    mpz_clear(magnitude);
}

/* Full-width dyadics straddle the coefficient/binary dispatch boundary and exercise wide pair rounding.
 * References consume the exact imported source; changing the host rounding mode must change neither
 * that source nor the independently rounded mathematical answer. No display tolerance is used. */
/* Negative exponential saturation must not turn the sinh reconstruction denominator into zero.
 * Exact integer sources cover short and multiword outputs, including the reciprocal family. */
static void hyperbolic_negative_saturation(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {1, 2, 32, 53, 106, 128, 255, 256, 257, 512, 1024};
    const long inputs[] = {-32, -128, -256, -1024, -4096};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpfr_t input;
    mpfr_init2(input, 64);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            numf_t *source = numf_small(inputs[i], 64);
            mpfr_set_si(input, inputs[i], MPFR_RNDN);
            for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                if (fesetround(modes[mode]))
                    abort();
                check(operation, source, input, precision);
                if (fegetround() != modes[mode])
                    abort();
            }
            numf_free(source);
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
}

static void binary_scalar_boundaries(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {255, 256, 257, 511, 512, 513, 1024, 1244, 1245, 1246, 2048, 4096, 16384};
    const int shifts[] = {-16, -4, -1, 0, 1, 2, 4, 8};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    uint64_t state = UINT64_C(0x76df8b516e341a2d);
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t input;
    mpfr_init2(input, 64);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p], bits = precision + 64, count = (bits + 63) / 64;
        if (requested && requested != precision)
            continue;
        mpfr_set_prec(input, bits);
        for (unsigned sample = 0; sample < 2; ++sample) {
            uint64_t words[count];
            for (size_t word = 0; word < count; ++word) {
                state = state * UINT64_C(6364136223846793005) + 1;
                words[word] = sample ? state : UINT64_MAX;
            }
            if (bits % 64)
                words[count - 1] &= (UINT64_C(1) << (bits % 64)) - 1;
            words[(bits - 1) / 64] |= UINT64_C(1) << ((bits - 1) % 64);
            words[0] |= 1;
            mpz_import(magnitude, count, -1, sizeof(uint64_t), 0, 0, words);
            for (size_t shift = 0; shift < sizeof(shifts) / sizeof(*shifts); ++shift) {
                int64_t scale = -(int64_t)bits + shifts[shift];
                for (unsigned negative = 0; negative < 2; ++negative) {
                    numf_t *source = numf_from_words(words, count, scale, negative, bits);
                    mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        if (fesetround(modes[mode]))
                            abort();
                        check(operation, source, input, precision);
                        if (fegetround() != modes[mode])
                            abort();
                    }
                    numf_free(source);
                }
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
    mpz_clear(magnitude);
}

/* Rounded dyadic neighbours of pi/2 multiples remain numeric inputs, rather than exact named angles.
 * Tiny residuals and large tangents require cancellation-aware refinement at the full requested budget. */
static void trigonometric_reduction_neighbours(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {256, 512, 1024, 2048};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t centre, input;
    mpfr_inits2(64, centre, input, (mpfr_ptr)0);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        mpfr_set_prec(centre, precision);
        mpfr_set_prec(input, precision);
        for (unsigned multiple = 1; multiple <= 4; ++multiple) {
            mpfr_const_pi(centre, MPFR_RNDN);
            mpfr_mul_ui(centre, centre, multiple, MPFR_RNDN);
            mpfr_div_2ui(centre, centre, 1, MPFR_RNDN);
            for (int side = -1; side <= 1; ++side) {
                mpfr_set(input, centre, MPFR_RNDN);
                if (side < 0)
                    mpfr_nextbelow(input);
                else if (side > 0)
                    mpfr_nextabove(input);
                mpfr_exp_t scale = mpfr_get_z_2exp(magnitude, input);
                uint64_t words[(precision + 63) / 64];
                size_t count;
                mpz_export(words, &count, -1, sizeof(*words), 0, 0, magnitude);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    numf_t *source = numf_from_words(words, count, scale, negative, precision);
                    mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        if (fesetround(modes[mode]))
                            abort();
                        check(operation, source, input, precision);
                        if (fegetround() != modes[mode])
                            abort();
                    }
                    numf_free(source);
                }
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clears(centre, input, (mpfr_ptr)0);
    mpz_clear(magnitude);
}

/* Full-width source tails and neighbouring reduced endpoints exercise exponential reconstruction. */
static void exponential_reduction_boundaries(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {1, 7, 53, 63, 64, 65, 79, 80, 81, 83, 95, 96, 97, 105, 106, 107,
                                 127, 128, 129, 149, 165, 173, 174, 175, 176, 177, 178, 179, 180,
                                 181, 182, 183, 184, 185, 191, 192, 215, 216, 217, 223, 224, 225,
                                 255, 256, 257, 512, 1024};
    const int exponents[] = {0, 1, 3};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    uint64_t state = UINT64_C(0xf827bb7394a6e2c1);
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t input;
    mpfr_init2(input, 1200);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p], bits = precision + 32, count = (bits + 63) / 64;
        if (requested && precision != requested)
            continue;
        for (unsigned sample = 0; sample < 40; ++sample) {
            uint64_t words[17];
            for (size_t i = 0; i < count; ++i) {
                state = state * UINT64_C(6364136223846793005) + 1;
                words[i] = sample == 0 ? (i == 0) : sample == 1 ? UINT64_MAX : state;
            }
            if (bits % 64)
                words[count - 1] &= UINT64_MAX >> (64 - bits % 64);
            mpz_import(magnitude, count, -1, sizeof(uint64_t), 0, 0, words);
            for (size_t e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
                int64_t scale = exponents[e] - (int64_t)bits;
                for (unsigned negative = 0; negative < 2; ++negative) {
                    numf_t *source = numf_from_words(words, count, scale, negative, bits);
                    mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                        if (fesetround(modes[m]))
                            abort();
                        check(operation, source, input, precision);
                        if (fegetround() != modes[m])
                            abort();
                    }
                    numf_free(source);
                }
            }
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
    mpz_clear(magnitude);
}

/* Cube exact dyadic root midpoints, then perturb below and above them at independent source grids.
 * Extra source bits force radicand truncation; exponent residues exercise every cube-root binade. */
static void cube_root_boundaries(size_t requested)
{
    const size_t precisions[] = {1, 2, 16, 53, 64, 65, 96, 106, 107, 127, 128, 256,
                                 318, 319, 320, 321, 383, 384, 385, 512, 1024,
                                 2047, 2048, 2049, 4096, 6143, 6144, 6145, 6656};
    const int exponents[] = {-19, -2, -1, 0, 1, 2, 19};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpz_t root, cube, source;
    mpz_inits(root, cube, source, NULL);
    mpfr_t input;
    mpfr_init2(input, 53);
    uint64_t state = UINT64_C(0x57418e3b6f29c0ad);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        for (unsigned pattern = 0; pattern < 3; ++pattern) {
            mpz_set_ui(root, 1);
            mpz_mul_2exp(root, root, pattern == 2 ? precision : precision - 1);
            if (pattern == 2)
                mpz_sub_ui(root, root, 1);
            else if (pattern == 1)
                mpz_setbit(root, 0);
            mpz_mul_2exp(root, root, 1);
            mpz_add_ui(root, root, 1);
            mpz_pow_ui(cube, root, 3);
            for (unsigned extended = 0; extended < 2; ++extended) {
                size_t extra = extended ? precision + 17 : 0;
                for (int neighbour = -1; neighbour <= 1; ++neighbour) {
                    mpz_mul_2exp(source, cube, extra);
                    if (neighbour < 0)
                        mpz_sub_ui(source, source, 1);
                    else if (neighbour > 0)
                        mpz_add_ui(source, source, 1);
                    size_t source_bits = mpz_sizeinbase(source, 2), count;
                    uint64_t words[(source_bits + 63) / 64];
                    mpz_export(words, &count, -1, sizeof(*words), 0, 0, source);
                    mpfr_set_prec(input, source_bits);
                    for (size_t e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
                        int64_t scale = -3 * (int64_t)(precision + 1) - (int64_t)extra + exponents[e];
                        for (unsigned negative = 0; negative < 2; ++negative) {
                            numf_t *value = numf_from_words(words, count, scale, negative, source_bits);
                            mpfr_set_z_2exp(input, source, scale, MPFR_RNDN);
                            if (negative)
                                mpfr_neg(input, input, MPFR_RNDN);
                            for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                                if (fesetround(modes[m]))
                                    abort();
                                check(NUMF_CUBRT, value, input, precision);
                                if (fegetround() != modes[m])
                                    abort();
                            }
                            numf_free(value);
                        }
                    }
                }
            }
        }
        if (precision >= 384) {
            size_t source_bits = 2 * precision + 97, count = (source_bits + 63) / 64;
            uint64_t words[count];
            mpfr_set_prec(input, source_bits);
            for (unsigned sample = 0; sample < 32; ++sample) {
                for (size_t i = 0; i < count; ++i) {
                    state = state * UINT64_C(6364136223846793005) + 1;
                    words[i] = sample == 0 ? UINT64_MAX : state;
                }
                unsigned high_bits = (source_bits - 1) % 64 + 1;
                if (high_bits < 64)
                    words[count - 1] &= (UINT64_C(1) << high_bits) - 1;
                words[count - 1] |= UINT64_C(1) << (high_bits - 1);
                words[0] |= 1;
                mpz_import(source, count, -1, sizeof(*words), 0, 0, words);
                int64_t scale = -(int64_t)source_bits + (int64_t)(sample % 7) - 3;
                for (unsigned negative = 0; negative < 2; ++negative) {
                    numf_t *value = numf_from_words(words, count, scale, negative, source_bits);
                    mpfr_set_z_2exp(input, source, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                        if (fesetround(modes[m]))
                            abort();
                        check(NUMF_CUBRT, value, input, precision);
                        if (fegetround() != modes[m])
                            abort();
                    }
                    numf_free(value);
                }
            }
        }
        const int64_t scales[] = {INT64_MIN + 2, INT64_MAX - 1};
        for (size_t s = 0; s < sizeof(scales) / sizeof(*scales); ++s) {
            for (unsigned negative = 0; negative < 2; ++negative) {
                uint64_t one = 1;
                numf_t *value = numf_from_words(&one, 1, scales[s], negative, 53);
                numf_t *answer = numf_elementary(NUMF_CUBRT, value, precision);
                numf_view_t view;
                ++assertions;
                if (!answer || !numf_borrow(answer, &view) || view.count != 1 || view.words[0] != 1 ||
                    view.scale != scales[s] / 3 || view.negative != negative || view.precision != precision)
                    abort();
                numf_free(answer);
                numf_free(value);
                uint64_t three = 3;
                numf_t *ordinary = numf_from_words(&three, 1, 0, negative, 53);
                numf_t *shifted = numf_from_words(&three, 1, scales[s], negative, 53);
                numf_t *low = numf_elementary(NUMF_CUBRT, ordinary, precision);
                numf_t *high = numf_elementary(NUMF_CUBRT, shifted, precision);
                numf_view_t low_view, high_view;
                ++assertions;
                if (!low || !high || !numf_borrow(low, &low_view) || !numf_borrow(high, &high_view) ||
                    low_view.count != high_view.count || low_view.scale + scales[s] / 3 != high_view.scale ||
                    low_view.negative != high_view.negative || high_view.precision != precision)
                    abort();
                for (size_t i = 0; i < low_view.count; ++i) {
                    ++assertions;
                    if (low_view.words[i] != high_view.words[i])
                        abort();
                }
                numf_free(ordinary);
                numf_free(shifted);
                numf_free(low);
                numf_free(high);
            }
        }
    }
    if (fesetround(saved))
        abort();
    mpfr_clear(input);
    mpz_clears(root, cube, source, NULL);
}

/* Check odd logarithmic families on both signs while retaining the caller's reference source. */
static void check_logarithmic_signs(numf_math_t operation, const numf_t *value, mpfr_ptr input, size_t precision)
{
    check(operation, value, input, precision);
    if (operation != NUMF_ATANH)
        return;
    numf_t *negative = numf_scaled(value, 0, true, precision + 80);
    if (!negative)
        abort();
    mpfr_neg(input, input, MPFR_RNDN);
    check(operation, negative, input, precision);
    mpfr_neg(input, input, MPFR_RNDN);
    numf_free(negative);
}

/* Independent wide dyadics straddle one, the cancellation exclusion and the series/AGM precision crossovers.
 * Large binary exponents also exercise reconstruction without overflowing the normalised mantissa. */
static void wide_logarithmic_boundaries(numf_math_t operation, size_t requested)
{
    const size_t precisions[] = {975, 976, 977, 991, 992, 993, 1023, 1024, 1025,
                                 1983, 1984, 1985, 1999, 2000, 2001, 2007, 2008, 2009, 2010, 2011,
                                 2047, 2048, 2049, 4031, 4032, 4042, 4043, 4044, 4055, 4056, 4057,
                                 4095, 4096, 6656, 8099, 8100, 8101, 8150, 8151, 8152, 8192, 16384};
    const unsigned centres[] = {63, 64, 65, 96};
    const int exponents[] = {-10000, 0, 10000};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpz_t integer;
    mpz_init(integer);
    mpfr_t input;
    mpfr_init2(input, 53);
    uint64_t random = UINT64_C(0xd6597c831ba5402f);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        mpfr_set_prec(input, precision + 80);
        for (size_t centre = 0; centre < sizeof(centres) / sizeof(*centres); ++centre) {
            for (int side = -1; side <= 1; ++side) {
                mpz_set_ui(integer, centres[centre]);
                mpz_mul_2exp(integer, integer, precision + 64);
                if (side < 0)
                    mpz_sub_ui(integer, integer, 1);
                else if (side > 0)
                    mpz_add_ui(integer, integer, 1);
                size_t count;
                uint64_t words[(precision + 80 + 63) / 64];
                mpz_export(words, &count, -1, sizeof(*words), 0, 0, integer);
                for (size_t e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
                    int64_t scale = exponents[e] - (int64_t)precision - 70;
                    numf_t *value = numf_from_words(words, count, scale, false, precision + 80);
                    mpfr_set_z_2exp(input, integer, scale, MPFR_RNDN);
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        if (fesetround(modes[mode]))
                            abort();
                        check_logarithmic_signs(operation, value, input, precision);
                        if (fegetround() != modes[mode])
                            abort();
                    }
                    numf_free(value);
                }
            }
        }
        for (unsigned sample = 0; sample < 8; ++sample) {
            size_t bits = precision + 80, count = (bits + 63) / 64;
            uint64_t words[count];
            for (size_t i = 0; i < count; ++i) {
                random = random * UINT64_C(6364136223846793005) + 1;
                words[i] = random;
            }
            unsigned last = (unsigned)((bits - 1) % 64 + 1);
            words[count - 1] &= UINT64_MAX >> (64 - last);
            words[count - 1] |= UINT64_C(1) << (last - 1);
            words[0] |= 1;
            int64_t scale = -(int64_t)bits + (int)sample - 3;
            mpz_import(integer, count, -1, sizeof(*words), 0, 0, words);
            mpfr_set_z_2exp(input, integer, scale, MPFR_RNDN);
            numf_t *value = numf_from_words(words, count, scale, false, bits);
            for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                if (fesetround(modes[mode]))
                    abort();
                check_logarithmic_signs(operation, value, input, precision);
                if (fegetround() != modes[mode])
                    abort();
            }
            numf_free(value);
        }
    }
    if (fesetround(previous))
        abort();
    mpfr_clear(input);
    mpz_clear(integer);
}

/* Both sides of the wide inverse dispatch retain every source bit and every host rounding mode. */
static void atan_newton_boundaries(size_t requested)
{
    const size_t precisions[] = {4031, 4032, 4033, 4095, 4096, 4097, 8192, 16384};
    const unsigned long ratios[][2] = {{17, 43}, {103, 43}, {1, 8}, {1, 65536},
                                        {1, 131072}, {65535, 65536}, {65537, 65536}};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpz_t integer;
    mpz_init(integer);
    mpfr_t input;
    mpfr_init2(input, 64);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p], bits = precision + 64, capacity = (bits + 63) / 64;
        if (requested && requested != precision)
            continue;
        mpfr_set_prec(input, bits);
        uint64_t words[capacity];
        for (size_t sample = 0; sample < sizeof(ratios) / sizeof(*ratios); ++sample) {
            mpfr_set_ui(input, ratios[sample][0], MPFR_RNDN);
            mpfr_div_ui(input, input, ratios[sample][1], MPFR_RNDN);
            mpfr_exp_t scale = mpfr_get_z_2exp(integer, input);
            size_t count = 0;
            mpz_export(words, &count, -1, sizeof(*words), 0, 0, integer);
            for (unsigned negative = 0; negative < 2; ++negative) {
                if (negative)
                    mpfr_neg(input, input, MPFR_RNDN);
                numf_t *source = numf_from_words(words, count, scale, negative, bits);
                if (!source)
                    abort();
                for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                    if (fesetround(modes[mode]))
                        abort();
                    check(NUMF_ATAN, source, input, precision);
                    if (fegetround() != modes[mode])
                        abort();
                }
                numf_free(source);
            }
        }
    }
    if (fesetround(saved))
        abort();
    mpfr_clear(input);
    mpz_clear(integer);
}

int main(int argc, char **argv)
{
    if (getenv("NUMBER2_PAIR_WORK_BOUNDS_ONLY")) {
        paired_work_bounds();
        printf("PASS pair work bounds: %zu comparisons\n", assertions);
        return 0;
    }
    const double inputs[] = {-8, -1.125, -1, -.75, -.125, -0.0, 0, .125, .5, .75, .8125, 1, 1.125, 2, 8,
                             .3141592653589793, 1.3141592653589793};
    const size_t precisions[] = {1, 2, 16, 24, 25, 26, 27, 28, 31, 32, 33, 53, 63, 64, 65, 106, 128, 256};
    int selected = argc > 1 ? atoi(argv[1]) : -1;
    size_t requested = argc > 2 ? strtoul(argv[2], NULL, 10) : 0;
    if (selected < 0) {
        ordering();
        common_prefix_boundaries();
        paired_work_bounds();
    }
    mpfr_t input;
    mpfr_init2(input, 4096);
    for (unsigned op = 0; op < NUMF_MATH_COUNT; ++op) {
        if (selected >= 0 && (unsigned)selected != op)
            continue;
        if (op == NUMF_CUBRT)
            cube_root_boundaries(requested);
        if (op == NUMF_ATAN) {
            atan_reduced_neighbours(requested);
            atan_newton_boundaries(requested);
        }
        if ((op >= NUMF_LOG && op <= NUMF_LOG10) || op == NUMF_ATANH)
            wide_logarithmic_boundaries((numf_math_t)op, requested);
        if (op == NUMF_LOG2) {
            binary_logarithm_powers(requested);
            binary_logarithm_named(requested);
        }
        if (op == NUMF_EXP || op == NUMF_EXPM1)
            exponential_reduction_boundaries((numf_math_t)op, requested);
        if (op == NUMF_ASINH || op == NUMF_ACOSH)
            hyperbolic_log_boundaries((numf_math_t)op, requested);
        if (op == NUMF_SINH || op == NUMF_COSECH)
            hyperbolic_negative_saturation((numf_math_t)op, requested);
        if (op >= NUMF_ASEC && op <= NUMF_ACOTH)
            inverse_reciprocal_boundaries((numf_math_t)op, requested);
        if ((op >= NUMF_SIN && op <= NUMF_TAN) || (op >= NUMF_SEC && op <= NUMF_TANH) ||
            (op >= NUMF_SECH && op <= NUMF_COTH)) {
            polynomial_boundaries((numf_math_t)op, requested);
            wide_polynomial_boundaries((numf_math_t)op, requested);
            binary_scalar_boundaries((numf_math_t)op, requested);
        }
        if ((op >= NUMF_SIN && op <= NUMF_TAN) || (op >= NUMF_SEC && op <= NUMF_COT))
            trigonometric_reduction_neighbours((numf_math_t)op, requested);
        if (op == NUMF_EXP || op == NUMF_EXPM1 || op == NUMF_EXP2 || op == NUMF_EXP10 || op == NUMF_LOG1P ||
            (op >= NUMF_SIN && op <= NUMF_TAN) ||
            (op >= NUMF_SEC && op <= NUMF_TANH) || (op >= NUMF_SECH && op <= NUMF_COTH))
            paired_boundaries((numf_math_t)op, requested);
        for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            numf_t *value = numf_from_qfloat((qfloat_t){inputs[i], 0}, 53);
            mpfr_set_d(input, inputs[i], MPFR_RNDN);
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p)
                if (!requested || requested == precisions[p])
                    check((numf_math_t)op, value, input, precisions[p]);
            numf_free(value);
        }
        if (op != NUMF_EXP && op != NUMF_EXPM1 && op != NUMF_EXP2 && op != NUMF_EXP10) {
            const uint64_t words[][5] = {{1, 0, 0, 0, 1}, {UINT64_MAX, UINT64_MAX, UINT64_MAX, UINT64_MAX, 0},
                                         {1, 0, 0, 0, 0}};
            for (size_t i = 0; i < sizeof(words) / sizeof(*words); ++i) {
                numf_t *value = numf_from_words(words[i], 5, -256, false, 512);
                mpz_t integer;
                mpz_init(integer);
                mpz_import(integer, 5, -1, sizeof(uint64_t), 0, 0, words[i]);
                mpfr_set_z_2exp(input, integer, -256, MPFR_RNDN);
                for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p)
                    if (!requested || requested == precisions[p])
                        check((numf_math_t)op, value, input, precisions[p]);
                mpz_clear(integer);
                numf_free(value);
            }
        }
        if (op >= NUMF_SIN && op <= NUMF_TAN) {
            uint64_t state = 42739;
            for (unsigned i = 0; i < 128; ++i) {
                state = state * UINT64_C(6364136223846793005) + 1;
                uint64_t magnitude = 1 + ((state >> 32) & 1048575);
                bool negative = state & 1;
                numf_t *value = numf_from_words(&magnitude, 1, -16, negative, 53);
                mpfr_set_ui_2exp(input, magnitude, -16, MPFR_RNDN);
                if (negative)
                    mpfr_neg(input, input, MPFR_RNDN);
                for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p)
                    if (!requested || requested == precisions[p])
                        check((numf_math_t)op, value, input, precisions[p]);
                numf_free(value);
            }
        }
        if (op >= NUMF_LOG && op <= NUMF_LOG10) {
            const size_t grid_precisions[] = {53, 106, 256, 512};
            const int exponents[] = {-257, 0, 259};
            mpz_t integer;
            mpz_init(integer);
            for (size_t p = 0; p < sizeof(grid_precisions) / sizeof(*grid_precisions); ++p) {
                size_t precision = grid_precisions[p];
                if (requested && requested != precision)
                    continue;
                /* Retain every former grid case and exercise both sides of the finer anchor cells. */
                for (unsigned grid = 4; grid <= 5; ++grid) {
                    unsigned unit = 1u << grid;
                    for (unsigned index = 3 * unit / 4; index <= 3 * unit / 2; ++index) {
                        for (unsigned boundary = 0; boundary < 2; ++boundary) {
                            for (int side = -1; side <= 1; ++side) {
                                mpz_set_ui(integer, 2 * index + boundary);
                                mpz_mul_2exp(integer, integer, precision);
                                if (side < 0)
                                    mpz_sub_ui(integer, integer, 1);
                                else if (side > 0)
                                    mpz_add_ui(integer, integer, 1);
                                uint64_t words[10];
                                size_t count;
                                mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, integer);
                                for (size_t e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
                                    int64_t scale = exponents[e] - (int64_t)precision - grid - 1;
                                    numf_t *value = numf_from_words(words, count, scale, false, precision + 8);
                                    mpfr_set_z_2exp(input, integer, scale, MPFR_RNDN);
                                    check((numf_math_t)op, value, input, precision);
                                    numf_free(value);
                                }
                            }
                        }
                    }
                }
            }
            mpz_clear(integer);
        }
        if (op == NUMF_LOG1P || op == NUMF_ASINH || op == NUMF_ATANH) {
            const size_t boundary_precisions[] = {53, 106, 256, 512, 2048, 8192};
            const unsigned centres[] = {1, 8, 32};
            mpz_t integer;
            mpz_init(integer);
            for (size_t p = 0; p < sizeof(boundary_precisions) / sizeof(*boundary_precisions); ++p) {
                size_t precision = boundary_precisions[p];
                if (requested && requested != precision)
                    continue;
                mpfr_set_prec(input, precision + 16);
                for (size_t c = 0; c < sizeof(centres) / sizeof(*centres); ++c) {
                    for (int side = -1; side <= 1; ++side) {
                        mpz_set_ui(integer, centres[c]);
                        mpz_mul_2exp(integer, integer, precision);
                        if (side < 0)
                            mpz_sub_ui(integer, integer, 1);
                        else if (side > 0)
                            mpz_add_ui(integer, integer, 1);
                        uint64_t words[130];
                        size_t count;
                        mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, integer);
                        for (unsigned negative = 0; negative < 2; ++negative) {
                            int64_t scale = -(int64_t)precision - 5;
                            numf_t *value = numf_from_words(words, count, scale, negative, precision + 8);
                            mpfr_set_z_2exp(input, integer, scale, MPFR_RNDN);
                            if (negative)
                                mpfr_neg(input, input, MPFR_RNDN);
                            check((numf_math_t)op, value, input, precision);
                            numf_free(value);
                        }
                    }
                }
            }
            mpz_clear(integer);
            mpfr_set_prec(input, 4096);
        }
        /* Deterministic differential coverage spans all reduced families and the heap-workspace boundary. */
        uint64_t random = UINT64_C(938741) + op;
        const size_t extended[] = {53, 106, 256, 512, 2048, 8192};
        for (unsigned sample = 0; sample < 48; ++sample) {
            random = random * UINT64_C(6364136223846793005) + 1;
            uint64_t magnitude = 1 + ((random >> 32) & 1048575);
            bool negative = random & 1;
            numf_t *value = numf_from_words(&magnitude, 1, -18, negative, 53);
            mpfr_set_ui_2exp(input, magnitude, -18, MPFR_RNDN);
            if (negative)
                mpfr_neg(input, input, MPFR_RNDN);
            for (size_t p = 0; p < sizeof(extended) / sizeof(*extended); ++p)
                if ((sample < 3 || p < 3) && (!requested || requested == extended[p]))
                    check((numf_math_t)op, value, input, extended[p]);
            numf_free(value);
        }
        printf("PASS elementary function %u\n", op);
        fflush(stdout);
    }
    mpfr_clear(input);
    printf("PASS native elementary families: %zu comparisons\n", assertions);
    return 0;
}
