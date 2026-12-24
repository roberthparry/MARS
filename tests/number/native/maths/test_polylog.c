/**
 * @file test_polylog.c
 * @brief Independent real/complex references for order-one polylogarithms and principal inverse branches.
 *
 * Two wider MPFR/MPC budgets must agree before a candidate is checked. Stateful fixtures retain exact
 * rational branch offsets, full-width captured dyadics, signed zeros, named components, scope lifetimes
 * and every hardware rounding direction. No reference engine enters the numerical implementation.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t assertions;
static number2_t (*const functions[])(number2_t) = {num2_polylog1, num2_polylog1inv};

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL polylog: %s errno=%d\n", message, errno);
        abort();
    }
}

static bool same(mpfr_srcptr a, mpfr_srcptr b)
{
    return mpfr_equal_p(a, b) && (mpfr_signbit(a) == mpfr_signbit(b));
}

static void export_real(mpfr_ptr out, number2_t source)
{
    mpq_t exact;
    mpq_init(exact);
    require(test_num2_to_q(source, exact), "export exact stored component");
    mpfr_set_q(out, exact, MPFR_RNDN);
    if (mpfr_zero_p(out) && !num2_is_exact(source)) {
        char *text = num2_to_c_string(source);
        require(text != NULL, "export zero sign");
        mpfr_set_zero(out, text[0] == '-' ? -1 : 1);
        free(text);
    }
    mpq_clear(exact);
}

static void reference(mpc_ptr result, mpc_srcptr input, bool inverse, bool scalar, size_t working)
{
    mpc_t value;
    mpc_init2(value, working);
    mpc_neg(value, input, MPC_RNDNN);
    if (scalar && (inverse || mpfr_cmp_ui(mpc_realref(input), 1) < 0)) {
        if (inverse)
            mpfr_expm1(mpc_realref(value), mpc_realref(value), MPFR_RNDN);
        else
            mpfr_log1p(mpc_realref(value), mpc_realref(value), MPFR_RNDN);
        mpfr_neg(mpc_realref(value), mpc_realref(value), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(value), 1);
    } else {
        /* Real continuation receives an unsigned exact zero; explicit complex input retains its side. */
        if (scalar)
            mpfr_set_zero(mpc_imagref(value), 1);
        if (inverse) {
            mpc_exp(value, value, MPC_RNDNN);
            mpc_sub_ui(value, value, 1, MPC_RNDNN);
        } else {
            mpc_add_ui(value, value, 1, MPC_RNDNN);
            mpc_log(value, value, MPC_RNDNN);
        }
        mpc_neg(value, value, MPC_RNDNN);
        if (mpfr_zero_p(mpc_realref(input)) && mpfr_zero_p(mpc_imagref(input)))
            mpfr_set(mpc_realref(value), mpc_realref(input), MPFR_RNDN);
    }
    mpc_set(result, value, MPC_RNDNN);
    mpc_clear(value);
}

static void check(number2_t source, mpc_srcptr input, size_t p, bool inverse, bool scalar, size_t extra)
{
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    size_t defaults = num2_get_default_prec_bits();
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, p);
    mpc_init2(confirmed, p);
    mpc_init2(actual, p);
    reference(expected, input, inverse, scalar, p + extra);
    reference(confirmed, input, inverse, scalar, p + extra + 128);
    require(same(mpc_realref(expected), mpc_realref(confirmed)) &&
            same(mpc_imagref(expected), mpc_imagref(confirmed)), "independent reference agreement");
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set hardware rounding");
        number2_t answer = functions[inverse](source);
        require(num2_is_valid(answer), "finite owning result");
        number2_t real = num2_real_part(answer), imaginary = num2_imag_part(answer);
        export_real(mpc_realref(actual), real);
        export_real(mpc_imagref(actual), imaginary);
        bool real_ok = same(mpc_realref(expected), mpc_realref(actual));
        bool imag_ok = same(mpc_imagref(expected), mpc_imagref(actual));
        /* A scalar result has no imaginary zero sign. */
        if (scalar && mpfr_zero_p(mpc_imagref(expected)))
            imag_ok = mpfr_zero_p(mpc_imagref(actual));
        if (!real_ok || !imag_ok) {
            fprintf(stderr, "inverse=%d scalar=%d p=%zu mode=%zu\n", inverse, scalar, p, mode);
            mpfr_fprintf(stderr, "input: %.30Rg %+.30Rgi\nreal: %.60Rg\nwant: %.60Rg\n"
                                "imag: %.60Rg\nwant: %.60Rg\n", mpc_realref(input), mpc_imagref(input),
                         mpc_realref(actual), mpc_realref(expected), mpc_imagref(actual), mpc_imagref(expected));
        }
        require(real_ok && imag_ok, "correctly rounded components and branch sides");
        require(num2_get_effective_prec_bits(answer) == p, "preserve result precision");
        require(fegetround() == modes[mode], "preserve hardware rounding");
        require(num2_get_default_prec_bits() == defaults, "preserve default precision");
        num2_destroy(&real);
        num2_destroy(&imaginary);
        num2_destroy(&answer);
    }
    require(!fesetround(saved), "restore hardware rounding");
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
}

static void ordinary(void)
{
    const size_t precisions[] = {1, 2, 24, 53, 64, 106, 128, 256, 1024, 4096};
    const double reals[] = {-4, -.8125, -0.0, 0.0, .125, .5, .9375, 1.25, 3.5};
    const double imaginaries[] = {-2.5, -.25, -0.0, 0.0, .375, 2.75};
    for (size_t n = 0; n < sizeof(precisions) / sizeof(*precisions); ++n) {
        size_t p = precisions[n];
        require(!num2_set_default_prec_bits(p), "set ordinary precision");
        mpc_t captured;
        mpc_init2(captured, p);
        for (unsigned op = 0; op < 2; ++op) {
            for (size_t r = 0; r < sizeof(reals) / sizeof(*reals); ++r) {
                mpfr_set_d(mpc_realref(captured), reals[r], MPFR_RNDN);
                mpfr_set_zero(mpc_imagref(captured), 1);
                number2_t real = test_num2_from_mpfr(mpc_realref(captured));
                if (op || mpfr_cmp_ui(mpc_realref(captured), 1))
                    check(real, captured, p, op, true, 256);
                for (size_t i = 0; i < sizeof(imaginaries) / sizeof(*imaginaries); ++i) {
                    mpfr_set_d(mpc_imagref(captured), imaginaries[i], MPFR_RNDN);
                    number2_t imaginary = test_num2_from_mpfr(mpc_imagref(captured));
                    number2_t source = num2_create_from_parts(real, imaginary);
                    if ((op || mpfr_cmp_ui(mpc_realref(captured), 1) ||
                         !mpfr_zero_p(mpc_imagref(captured))) &&
                        (!op || mpfr_cmpabs_ui(mpc_imagref(captured), 3) <= 0))
                        check(source, captured, p, op, false, 256);
                    num2_destroy(&imaginary);
                    num2_destroy(&source);
                }
                num2_destroy(&real);
            }
        }
        mpc_clear(captured);
    }
}

static void exact_and_tiny(void)
{
    const size_t precisions[] = {2, 53, 106, 256};
    const unsigned offsets[] = {128, 512, 2048};
    mpq_t value;
    mpq_init(value);
    for (size_t n = 0; n < sizeof(precisions) / sizeof(*precisions); ++n) {
        size_t p = precisions[n];
        require(!num2_set_default_prec_bits(p), "set exact-source precision");
        for (size_t b = 0; b < sizeof(offsets) / sizeof(*offsets); ++b) {
            unsigned offset = offsets[b];
            mpc_t input;
            mpc_init2(input, offset * 2 + p + 512);
            for (unsigned odd = 0; odd < 2; ++odd) {
                mpz_set_ui(mpq_denref(value), 1);
                mpz_mul_2exp(mpq_denref(value), mpq_denref(value), offset);
                if (odd)
                    mpz_add_ui(mpq_denref(value), mpq_denref(value), 3);
                for (unsigned sign = 0; sign < 2; ++sign) {
                    for (unsigned centre = 0; centre < 2; ++centre) {
                        mpz_set_ui(mpq_numref(value), 0);
                        if (centre)
                            mpz_set(mpq_numref(value), mpq_denref(value));
                        if (sign)
                            mpz_sub_ui(mpq_numref(value), mpq_numref(value), 1);
                        else
                            mpz_add_ui(mpq_numref(value), mpq_numref(value), 1);
                        mpq_canonicalize(value);
                        mpfr_set_q(mpc_realref(input), value, MPFR_RNDN);
                        mpfr_set_zero(mpc_imagref(input), 1);
                        number2_t source = test_num2_from_q(value);
                        for (unsigned op = 0; op < 2; ++op)
                            check(source, input, p, op, true, offset * 2 + 256);
                        num2_destroy(&source);
                    }
                }
            }
            /* A short real coordinate and a tiny imaginary coordinate exercise cancellation in both outputs. */
            mpfr_set_zero(mpc_realref(input), 1);
            mpfr_set_ui_2exp(mpc_imagref(input), 1, -(long)offset, MPFR_RNDN);
            number2_t real = test_num2_from_mpfr(mpc_realref(input));
            number2_t imaginary = test_num2_from_mpfr(mpc_imagref(input));
            number2_t source = num2_create_from_parts(real, imaginary);
            require(!num2_set_prec_bits(&source, p), "capture tiny complex coordinate at result precision");
            for (unsigned op = 0; op < 2; ++op)
                check(source, input, p, op, false, offset * 2 + 256);
            num2_destroy(&real);
            num2_destroy(&imaginary);
            num2_destroy(&source);
            mpc_clear(input);
        }
    }
    mpq_clear(value);
}

static void branches(void)
{
    const size_t precisions[] = {2, 24, 53, 256};
    for (size_t n = 0; n < sizeof(precisions) / sizeof(*precisions); ++n) {
        size_t p = precisions[n];
        require(!num2_set_default_prec_bits(p), "set branch precision");
        mpc_t input;
        mpc_init2(input, p + 512);
        mpfr_set_d(mpc_realref(input), .5, MPFR_RNDN);
        for (unsigned side = 0; side < 2; ++side) {
            mpfr_const_pi(mpc_imagref(input), side ? MPFR_RNDU : MPFR_RNDD);
            for (unsigned sign = 0; sign < 2; ++sign) {
                if (sign)
                    mpfr_neg(mpc_imagref(input), mpc_imagref(input), MPFR_RNDN);
                number2_t imaginary = test_num2_from_mpfr(mpc_imagref(input));
                number2_t source = num2_create_from_parts(NUM2_HALF, imaginary);
                errno = 0;
                number2_t result = num2_polylog1inv(source);
                require(side ? !num2_is_valid(result) && errno == EDOM : num2_is_valid(result),
                        "classify full-source pi neighbour without low-precision comparison");
                num2_destroy(&result);
                num2_destroy(&source);
                num2_destroy(&imaginary);
                mpq_t exact;
                mpq_init(exact);
                mpfr_get_q(exact, mpc_imagref(input));
                imaginary = test_num2_from_q(exact);
                source = num2_create_from_parts(NUM2_HALF, imaginary);
                errno = 0;
                result = num2_polylog1inv(source);
                require(side ? !num2_is_valid(result) && errno == EDOM : num2_is_valid(result),
                        "classify exact rational pi neighbour through adaptive source recapture");
                num2_destroy(&result);
                num2_destroy(&source);
                num2_destroy(&imaginary);
                mpq_clear(exact);
            }
        }
        number2_t boundary = num2_create_from_parts(NUM2_HALF, NUM2_PI);
        errno = 0;
        number2_t result = num2_polylog1inv(boundary);
        require(!num2_is_valid(result) && errno == EDOM, "reject exact named strip boundary");
        num2_destroy(&boundary);
        errno = 0;
        result = num2_polylog1(NUM2_ONE);
        require(!num2_is_valid(result) && errno == EDOM, "reject finite-only logarithm pole");
        static number2_t (*const logarithms[])(number2_t) = {num2_log, num2_log1p, num2_log2, num2_log10};
        for (unsigned operation = 0; operation < sizeof(logarithms) / sizeof(*logarithms); ++operation) {
            for (unsigned representation = 0; representation < 4; ++representation) {
                number2_t endpoint = operation == 1 ? NUM2_NEG_ONE : NUM2_ZERO;
                number2_t real = representation & 1 ? num2_create_from_double(operation == 1 ? -1 : 0) :
                                                      num2_clone(endpoint);
                number2_t imaginary = representation == 2 ? num2_clone(NUM2_ZERO) : num2_create_from_double(-0.0);
                number2_t source = representation >= 2 ? num2_create_from_parts(real, imaginary) : num2_clone(real);
                errno = 0;
                number2_t pole = logarithms[operation](source);
                require(!num2_is_valid(pole) && errno == EDOM,
                        "all logarithmic poles share EDOM across exact, ordinary and Cartesian representations");
                num2_destroy(&real); num2_destroy(&imaginary); num2_destroy(&source); num2_destroy(&pole);
            }
        }
        mpc_clear(input);
    }
    errno = 0;
    require(!num2_is_valid(num2_polylog1((number2_t){0})) && errno == EINVAL, "reject invalid forward source");
    errno = 0;
    require(!num2_is_valid(num2_polylog1inv((number2_t){0})) && errno == EINVAL, "reject invalid inverse source");
}

static void named(void)
{
    const size_t precisions[] = {2, 53, 106, 256, 1024};
    for (size_t n = 0; n < sizeof(precisions) / sizeof(*precisions); ++n) {
        size_t p = precisions[n];
        require(!num2_set_default_prec_bits(p), "set named precision");
        mpc_t input;
        mpc_init2(input, p + 512);
        mpfr_const_pi(mpc_realref(input), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(input), 1);
        for (unsigned op = 0; op < 2; ++op)
            check(NUM2_PI, input, p, op, true, 256);
        mpfr_const_log2(mpc_realref(input), MPFR_RNDN);
        mpfr_const_pi(mpc_imagref(input), MPFR_RNDN);
        mpfr_div_2ui(mpc_imagref(input), mpc_imagref(input), 1, MPFR_RNDN);
        number2_t source = num2_create_from_parts(NUM2_LN2, NUM2_PI_2);
        for (unsigned op = 0; op < 2; ++op)
            check(source, input, p, op, false, 256);
        num2_destroy(&source);
        const number2_t ordinates[] = {NUM2_E, NUM2_SQRT_2PI, NUM2_LN10, NUM2_2PI, NUM2_PI_SQUARED};
        mpfr_t values[5];
        for (size_t c = 0; c < 5; ++c)
            mpfr_init2(values[c], p + 512);
        mpfr_set_ui(values[0], 1, MPFR_RNDN);
        mpfr_exp(values[0], values[0], MPFR_RNDN);
        mpfr_const_pi(values[1], MPFR_RNDN);
        mpfr_mul_2ui(values[1], values[1], 1, MPFR_RNDN);
        mpfr_set(values[3], values[1], MPFR_RNDN);
        mpfr_sqrt(values[1], values[1], MPFR_RNDN);
        mpfr_set_ui(values[2], 10, MPFR_RNDN);
        mpfr_log(values[2], values[2], MPFR_RNDN);
        mpfr_const_pi(values[4], MPFR_RNDN);
        mpfr_sqr(values[4], values[4], MPFR_RNDN);
        mpfr_set_d(mpc_realref(input), .5, MPFR_RNDN);
        for (size_t c = 0; c < 5; ++c) {
            source = num2_create_from_parts(NUM2_HALF, ordinates[c]);
            if (c < 3) {
                mpfr_set(mpc_imagref(input), values[c], MPFR_RNDN);
                check(source, input, p, true, false, 256);
            } else {
                errno = 0;
                number2_t result = num2_polylog1inv(source);
                require(!num2_is_valid(result) && errno == EDOM, "reject named ordinate outside principal strip");
                num2_destroy(&result);
            }
            require(num2_is_immortal(ordinates[c]), "strip query preserves named ordinate identity");
            num2_destroy(&source);
            mpfr_clear(values[c]);
        }
        require(num2_is_immortal(NUM2_PI) && num2_is_immortal(NUM2_LN2), "preserve immortal descriptors");
        mpc_clear(input);
    }
}

static void wide_and_cancellation(void)
{
    const size_t precisions[] = {511, 512, 513, 1024, 4096, 8192, 16384};
    for (size_t n = 0; n < sizeof(precisions) / sizeof(*precisions); ++n) {
        size_t p = precisions[n];
        require(!num2_set_default_prec_bits(p), "set wide precision");
        mpc_t input;
        mpc_init2(input, p);
        for (unsigned variant = 0; variant < 4; ++variant) {
            mpfr_set_si(mpc_realref(input), variant & 1 ? -23 : 17, MPFR_RNDN);
            mpfr_div_ui(mpc_realref(input), mpc_realref(input), 43, MPFR_RNDN);
            mpfr_set_zero(mpc_imagref(input), 1);
            number2_t real = test_num2_from_mpfr(mpc_realref(input));
            for (unsigned op = 0; op < 2; ++op)
                check(real, input, p, op, true, 256);
            mpfr_set_si(mpc_imagref(input), variant & 2 ? -97 : 11, MPFR_RNDN);
            mpfr_div_ui(mpc_imagref(input), mpc_imagref(input), 47, MPFR_RNDN);
            number2_t imaginary = test_num2_from_mpfr(mpc_imagref(input));
            number2_t source = num2_create_from_parts(real, imaginary);
            for (unsigned op = 0; op < 2; ++op)
                check(source, input, p, op, false, 256);
            num2_destroy(&real);
            num2_destroy(&imaginary);
            num2_destroy(&source);
        }
        mpc_clear(input);
    }
    const size_t boundaries[] = {24, 53, 106, 256};
    for (size_t n = 0; n < sizeof(boundaries) / sizeof(*boundaries); ++n) {
        size_t p = boundaries[n];
        require(!num2_set_default_prec_bits(p), "set cancellation precision");
        mpc_t input;
        mpc_init2(input, p);
        mpfr_t boundary;
        mpfr_init2(boundary, p + 256);
        /* exp(x)*cos(y)=1 is the real-zero curve for expm1. Adjacent finite y values must retain
         * their tiny real result; the separated-output enclosure is required to decline them. */
        mpfr_set_d(mpc_realref(input), -.125, MPFR_RNDN);
        mpfr_set_d(boundary, -.125, MPFR_RNDN);
        mpfr_exp(boundary, boundary, MPFR_RNDN);
        mpfr_acos(boundary, boundary, MPFR_RNDN);
        for (unsigned side = 0; side < 2; ++side) {
            mpfr_set(mpc_imagref(input), boundary, side ? MPFR_RNDU : MPFR_RNDD);
            number2_t real = test_num2_from_mpfr(mpc_realref(input));
            number2_t imaginary = test_num2_from_mpfr(mpc_imagref(input));
            number2_t source = num2_create_from_parts(real, imaginary);
            check(source, input, p, true, false, p + 256);
            num2_destroy(&real);
            num2_destroy(&imaginary);
            num2_destroy(&source);
        }
        mpfr_clear(boundary);
        mpc_clear(input);
    }
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "ordinary") && strcmp(argv[1], "tiny") &&
                     strcmp(argv[1], "branches") && strcmp(argv[1], "named") && strcmp(argv[1], "wide")))
        return 2;
    size_t saved = num2_get_default_prec_bits();
    if (argc == 1 || !strcmp(argv[1], "ordinary"))
        ordinary();
    if (argc == 1 || !strcmp(argv[1], "tiny"))
        exact_and_tiny();
    if (argc == 1 || !strcmp(argv[1], "branches"))
        branches();
    if (argc == 1 || !strcmp(argv[1], "named"))
        named();
    if (argc == 1 || !strcmp(argv[1], "wide"))
        wide_and_cancellation();
    require(!num2_set_default_prec_bits(saved), "restore default precision");
    printf("PASS order-one polylogarithm family: %zu assertions\n", assertions);
    return 0;
}
