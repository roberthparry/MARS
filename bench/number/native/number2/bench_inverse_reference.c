/**
 * @file bench_inverse_reference.c
 * @brief Accuracy-checked MPFR/MPC compositions used only by local benchmarks and their tests.
 *
 * Inputs and results retain the requested precision. Reference answers are independently recomputed
 * with two larger budgets; timed work then uses the smallest tested guard budget reproducing that
 * answer. Owning runs include temporary and result allocation; reused runs exclude both. Constant
 * caching is permitted equally for the reference and independent implementation. No Number2 result
 * is used to choose reference precision or mathematical branches.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdlib.h>

#define MARS_NUMBER2_BENCH_REFERENCE_INTERNAL_ACCESS
#include "bench_inverse_reference.h"

struct _bench_inverse_t {
    bench_inverse_kind_t kind;
    size_t bits;
    size_t guard;
    bool complex_value;
    bool positive_real;
    mpfr_t real_input, real_result, real_work, expected_real, one, half_pi;
    mpc_t complex_input, complex_result, complex_work, expected_complex, complex_one;
};

static int (*const real_functions[BENCH_INVERSE_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
    [BENCH_INVERSE_ASEC]    = mpfr_acos,
    [BENCH_INVERSE_ACOSEC]  = mpfr_asin,
    [BENCH_INVERSE_ASECH]   = mpfr_acosh,
    [BENCH_INVERSE_ACOSECH] = mpfr_asinh,
    [BENCH_INVERSE_ACOTH]   = mpfr_atanh,
    [BENCH_INVERSE_SEC]     = mpfr_cos,
    [BENCH_INVERSE_COSEC]   = mpfr_sin,
    [BENCH_INVERSE_COT]     = mpfr_tan,
    [BENCH_INVERSE_SECH]    = mpfr_cosh,
    [BENCH_INVERSE_COSECH]  = mpfr_sinh,
    [BENCH_INVERSE_COTH]    = mpfr_tanh,
};

static int (*const complex_functions[BENCH_INVERSE_COUNT])(mpc_ptr, mpc_srcptr, mpc_rnd_t) = {
    [BENCH_INVERSE_ASEC]    = mpc_acos,
    [BENCH_INVERSE_ACOSEC]  = mpc_asin,
    [BENCH_INVERSE_ASECH]   = mpc_acosh,
    [BENCH_INVERSE_ACOSECH] = mpc_asinh,
    [BENCH_INVERSE_ACOTH]   = mpc_atanh,
    [BENCH_INVERSE_SEC]     = mpc_cos,
    [BENCH_INVERSE_COSEC]   = mpc_sin,
    [BENCH_INVERSE_COT]     = mpc_tan,
    [BENCH_INVERSE_SECH]    = mpc_cosh,
    [BENCH_INVERSE_COSECH]  = mpc_sinh,
    [BENCH_INVERSE_COTH]    = mpc_tanh,
};

static const bool reciprocal_after[BENCH_INVERSE_COUNT] = {
    [BENCH_INVERSE_SEC]    = true,
    [BENCH_INVERSE_COSEC]  = true,
    [BENCH_INVERSE_COT]    = true,
    [BENCH_INVERSE_SECH]   = true,
    [BENCH_INVERSE_COSECH] = true,
    [BENCH_INVERSE_COTH]   = true,
};

static bool equal_real(mpfr_srcptr a, mpfr_srcptr b)
{
    return mpfr_number_p(a) && mpfr_number_p(b) && mpfr_equal_p(a, b) &&
           mpfr_signbit(a) == mpfr_signbit(b);
}

static bool equal_complex(mpc_srcptr a, mpc_srcptr b)
{
    return equal_real(mpc_realref(a), mpc_realref(b)) && equal_real(mpc_imagref(a), mpc_imagref(b));
}

static void real_work(bench_inverse_t *reference, mpfr_ptr output)
{
    if (reference->kind == BENCH_INVERSE_ACOT)
        mpfr_atan2(output, reference->one, reference->real_input, MPFR_RNDN);
    else if (reciprocal_after[reference->kind]) {
        real_functions[reference->kind](output, reference->real_input, MPFR_RNDN);
        mpfr_ui_div(output, 1, output, MPFR_RNDN);
    } else {
        mpfr_ui_div(output, 1, reference->real_input, MPFR_RNDN);
        real_functions[reference->kind](output, output, MPFR_RNDN);
    }
}

/* The canonical logarithm difference independently checks the faster right-half-plane atan identity. */
static void complex_work(bench_inverse_t *reference, mpc_ptr output, bool canonical)
{
    if (reciprocal_after[reference->kind]) {
        complex_functions[reference->kind](output, reference->complex_input, MPC_RNDNN);
        mpc_div(output, reference->complex_one, output, MPC_RNDNN);
    } else if (reference->kind != BENCH_INVERSE_ACOT) {
        mpc_ui_div(output, 1, reference->complex_input, MPC_RNDNN);
        complex_functions[reference->kind](output, output, MPC_RNDNN);
    } else if (reference->positive_real && !canonical) {
        mpc_atan(output, reference->complex_input, MPC_RNDNN);
        mpfr_sub(mpc_realref(output), reference->half_pi, mpc_realref(output), MPFR_RNDN);
        mpfr_neg(mpc_imagref(output), mpc_imagref(output), MPFR_RNDN);
        if (mpfr_zero_p(mpc_imagref(reference->complex_input)))
            mpfr_set_zero(mpc_imagref(output), 1);
    } else {
        mpc_t lower, imaginary;
        mpc_init2(lower, mpc_get_prec(output));
        mpc_init2(imaginary, 2);
        mpc_set_ui_ui(imaginary, 0, 1, MPC_RNDNN);
        mpc_add(output, reference->complex_input, imaginary, MPC_RNDNN);
        mpc_sub(lower, reference->complex_input, imaginary, MPC_RNDNN);
        mpc_log(output, output, MPC_RNDNN);
        mpc_log(lower, lower, MPC_RNDNN);
        mpc_sub(output, output, lower, MPC_RNDNN);
        mpc_div(output, output, imaginary, MPC_RNDNN);
        mpc_div_2ui(output, output, 1, MPC_RNDNN);
        mpc_clear(lower);
        mpc_clear(imaginary);
    }
}

static void expected_at(bench_inverse_t *reference, size_t guard, mpfr_ptr real, mpc_ptr complex_value)
{
    if (reference->complex_value) {
        mpc_t work;
        mpc_init2(work, reference->bits + guard);
        complex_work(reference, work, true);
        mpc_set(complex_value, work, MPC_RNDNN);
        mpc_clear(work);
    } else {
        mpfr_t work;
        mpfr_init2(work, reference->bits + guard);
        real_work(reference, work);
        mpfr_set(real, work, MPFR_RNDN);
        mpfr_clear(work);
    }
}

static bool outputs_equal(bench_inverse_t *reference)
{
    return reference->complex_value ? equal_complex(reference->complex_result, reference->expected_complex) :
                                      equal_real(reference->real_result, reference->expected_real);
}

/* Allocate scratch only when it is wider than the independently owned final result. */
static void real_evaluate(bench_inverse_t *reference, mpfr_ptr output, bool reusable)
{
    if (!reference->guard) {
        real_work(reference, output);
        return;
    }
    mpfr_t temporary;
    if (!reusable)
        mpfr_init2(temporary, reference->bits + reference->guard);
    mpfr_ptr work = reusable ? reference->real_work : temporary;
    real_work(reference, work);
    mpfr_set(output, work, MPFR_RNDN);
    if (!reusable)
        mpfr_clear(temporary);
}

static void complex_evaluate(bench_inverse_t *reference, mpc_ptr output, bool reusable)
{
    if (!reference->guard) {
        complex_work(reference, output, false);
        return;
    }
    mpc_t temporary;
    if (!reusable)
        mpc_init2(temporary, reference->bits + reference->guard);
    mpc_ptr work = reusable ? reference->complex_work : temporary;
    complex_work(reference, work, false);
    mpc_set(output, work, MPC_RNDNN);
    if (!reusable)
        mpc_clear(temporary);
}

/* Timed evaluation contains the same complete result and scratch lifetime in every owning iteration. */
void bench_inverse_run(bench_inverse_t *reference, bool owning)
{
    if (reference->complex_value) {
        mpc_t result;
        if (owning)
            mpc_init2(result, reference->bits);
        complex_evaluate(reference, owning ? result : reference->complex_result, !owning);
        if (owning)
            mpc_clear(result);
    } else {
        mpfr_t result;
        if (owning)
            mpfr_init2(result, reference->bits);
        real_evaluate(reference, owning ? result : reference->real_result, !owning);
        if (owning)
            mpfr_clear(result);
    }
}

/* MPFR real-domain failures select the same principal complex continuation as the public numerical API. */
bench_inverse_t *bench_inverse_new(bench_inverse_kind_t kind, size_t bits, double real, double imaginary,
                                  bool complex_input)
{
    if (kind <= BENCH_INVERSE_NONE || kind >= BENCH_INVERSE_COUNT || bits < 2 ||
        bits > (size_t)MPFR_PREC_MAX - 4096 || !isfinite(real) || !isfinite(imaginary)) {
        errno = EINVAL;
        return NULL;
    }
    bench_inverse_t *reference = calloc(1, sizeof(*reference));
    if (!reference)
        return NULL;
    reference->kind = kind;
    reference->bits = bits;
    reference->complex_value = complex_input;
    mpfr_inits2(bits, reference->real_input, reference->real_result, reference->real_work,
                reference->expected_real, reference->half_pi, (mpfr_ptr)0);
    mpfr_init2(reference->one, 2);
    mpfr_set_ui(reference->one, 1, MPFR_RNDN);
    mpfr_set_d(reference->real_input, real, MPFR_RNDN);
    mpc_init2(reference->complex_input, bits);
    mpc_init2(reference->complex_result, bits);
    mpc_init2(reference->complex_work, bits);
    mpc_init2(reference->expected_complex, bits);
    mpc_init2(reference->complex_one, 2);
    mpc_set_ui(reference->complex_one, 1, MPC_RNDNN);
    mpc_set_d_d(reference->complex_input, real, complex_input ? imaginary : 0.0, MPC_RNDNN);
    reference->positive_real = mpfr_sgn(mpc_realref(reference->complex_input)) > 0;
    if (!complex_input) {
        expected_at(reference, 128, reference->real_result, reference->complex_result);
        reference->complex_value = !mpfr_number_p(reference->real_result);
    }
    size_t guard = 128;
    bool agreement = false;
    for (; guard <= 2048; guard *= 2) {
        expected_at(reference, guard, reference->expected_real, reference->expected_complex);
        expected_at(reference, guard * 2, reference->real_result, reference->complex_result);
        if (outputs_equal(reference)) {
            agreement = true;
            break;
        }
    }
    if (!agreement)
        goto failure;
    for (guard = 0; guard <= 2048; guard = guard ? guard * 2 : 4) {
        reference->guard = guard;
        mpfr_set_prec(reference->real_work, bits + guard);
        mpc_set_prec(reference->complex_work, bits + guard);
        mpfr_set_prec(reference->half_pi, bits + guard);
        mpfr_const_pi(reference->half_pi, MPFR_RNDN);
        mpfr_div_2ui(reference->half_pi, reference->half_pi, 1, MPFR_RNDN);
        bench_inverse_run(reference, false);
        if (outputs_equal(reference))
            return reference;
    }
failure:
    bench_inverse_free(reference);
    errno = EDOM;
    return NULL;
}

/* Queries expose reference policy without leaking temporary or callback representations. */
bool bench_inverse_complex(const bench_inverse_t *reference)
{
    return reference && reference->complex_value;
}

/* Report calibration so every timed CSV identifies its true working precision. */
size_t bench_inverse_guard(const bench_inverse_t *reference)
{
    return reference ? reference->guard : 0;
}

/* Compare independent decimal exports and the actual timed composition with its high-precision answer. */
bool bench_inverse_matches(bench_inverse_t *reference, const char *real, const char *imaginary)
{
    if (!reference || !real || (reference->complex_value && !imaginary))
        return false;
    bench_inverse_run(reference, false);
    if (!outputs_equal(reference))
        return false;
    if (reference->complex_value) {
        if (mpfr_set_str(mpc_realref(reference->complex_result), real, 10, MPFR_RNDN) ||
            mpfr_set_str(mpc_imagref(reference->complex_result), imaginary, 10, MPFR_RNDN))
            return false;
    } else if (mpfr_set_str(reference->real_result, real, 10, MPFR_RNDN))
        return false;
    bool ok = outputs_equal(reference);
    if (!ok && getenv("NUMBER2_REFERENCE_TRACE")) {
        fprintf(stderr, "Reference kind=%u bits=%zu guard=%zu supplied=(%s,%s) expected=",
                reference->kind, reference->bits, reference->guard, real, imaginary ? imaginary : "0");
        if (reference->complex_value)
            mpc_out_str(stderr, 16, 0, reference->expected_complex, MPC_RNDNN);
        else
            mpfr_out_str(stderr, 16, 0, reference->expected_real, MPFR_RNDN);
        fputc('\n', stderr);
    }
    return ok;
}

/* Every MPFR/MPC object is initialised before publication and released exactly once. */
void bench_inverse_free(bench_inverse_t *reference)
{
    if (!reference)
        return;
    mpfr_clears(reference->real_input, reference->real_result, reference->real_work,
                 reference->expected_real, reference->one, reference->half_pi, (mpfr_ptr)0);
    mpc_clear(reference->complex_input);
    mpc_clear(reference->complex_result);
    mpc_clear(reference->complex_work);
    mpc_clear(reference->expected_complex);
    mpc_clear(reference->complex_one);
    free(reference);
}
