/**
 * @file test_circular.c
 * @brief Independent circular-profile values, principal inverse branches and exact source distances.
 *
 * Two independently wider MPC evaluations establish final component roundings. Captured dyadics,
 * exact rational offsets, named identities and explicit complex cut sides exercise all host rounding
 * modes without changing the numerical implementation or its precision defaults. Failure selection
 * supports the shared test-configuration isolation workflow.
 */
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"

static number2_t (*const functions[])(number2_t) = {
    num2_versin,
    num2_vercos,
    num2_coversin,
    num2_covercos,
    num2_haversin,
    num2_havercos,
    num2_hacoversin,
    num2_hacovercos,
    num2_arcversin,
    num2_arcvercos,
    num2_arccoversin,
    num2_arccovercos,
    num2_archaversin,
    num2_archavercos,
    num2_archacoversin,
    num2_archacovercos
};
static size_t assertions, precision, operation, current_case;
static size_t selected_precision = SIZE_MAX, selected_operation = SIZE_MAX, selected_case = SIZE_MAX;
static size_t allocation_requests, fail_at = SIZE_MAX, current_failure = SIZE_MAX;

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

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL circular p=%zu op=%zu case=%zu failure=%zu: %s errno=%d\n",
                precision, operation, current_case, current_failure, message, errno);
        abort();
    }
}

/* For non-real fixtures, elliptical coordinates avoid MPC 1.3.1's unbounded asin refinement
 * when Re(1-z*z) is exactly zero. A=(hypot(x+1,y)+hypot(x-1,y))/2, B=x/A. The principal
 * answers have real part asin(B) or acos(B), and signed imaginary magnitude acosh(A). */
static void reference_inverse(mpc_ptr value, bool cosine, size_t working)
{
    if (mpfr_zero_p(mpc_imagref(value))) {
        if (cosine)
            mpc_acos(value, value, MPC_RNDNN);
        else
            mpc_asin(value, value, MPC_RNDNN);
        return;
    }
    mpfr_t plus, minus, average, ratio;
    mpfr_inits2(working, plus, minus, average, ratio, (mpfr_ptr)0);
    bool negative = mpfr_signbit(mpc_imagref(value)) != 0;
    mpfr_add_ui(plus, mpc_realref(value), 1, MPFR_RNDN);
    mpfr_sub_ui(minus, mpc_realref(value), 1, MPFR_RNDN);
    mpfr_hypot(plus, plus, mpc_imagref(value), MPFR_RNDN);
    mpfr_hypot(minus, minus, mpc_imagref(value), MPFR_RNDN);
    mpfr_add(average, plus, minus, MPFR_RNDN);
    mpfr_div_2ui(average, average, 1, MPFR_RNDN);
    mpfr_div(ratio, mpc_realref(value), average, MPFR_RNDN);
    if (cosine)
        mpfr_acos(mpc_realref(value), ratio, MPFR_RNDN);
    else
        mpfr_asin(mpc_realref(value), ratio, MPFR_RNDN);
    mpfr_acosh(mpc_imagref(value), average, MPFR_RNDN);
    if (negative != cosine)
        mpfr_neg(mpc_imagref(value), mpc_imagref(value), MPFR_RNDN);
    mpfr_clears(plus, minus, average, ratio, (mpfr_ptr)0);
}

static void reference(mpc_ptr answer, mpc_srcptr input, bool scalar, size_t working)
{
    unsigned profile = operation % 8;
    bool half = profile >= 4, cosine = (profile & 2) == 0, positive = (profile & 1) != 0;
    mpc_t value;
    mpc_init2(value, working);
    if (operation < 8) {
        if (cosine)
            mpc_cos(value, input, MPC_RNDNN);
        else
            mpc_sin(value, input, MPC_RNDNN);
        if (!positive)
            mpc_neg(value, value, MPC_RNDNN);
        mpc_add_ui(value, value, 1, MPC_RNDNN);
        if (half)
            mpc_div_2ui(value, value, 1, MPC_RNDNN);
    } else {
        mpc_set(value, input, MPC_RNDNN);
        if (half)
            mpc_mul_2ui(value, value, 1, MPC_RNDNN);
        if (positive)
            mpc_sub_ui(value, value, 1, MPC_RNDNN);
        else {
            mpc_neg(value, value, MPC_RNDNN);
            mpc_add_ui(value, value, 1, MPC_RNDNN);
        }
        if (scalar)
            mpfr_set_zero(mpc_imagref(value), 1);
        reference_inverse(value, cosine, working);
    }
    mpc_set(answer, value, MPC_RNDNN);
    mpc_clear(value);
}

static void check(number2_t source, mpc_srcptr input, bool scalar, size_t extra)
{
    if ((selected_operation != SIZE_MAX && selected_operation != operation) ||
        (selected_case != SIZE_MAX && selected_case != current_case))
        return;
    if (getenv("NUMBER2_TEST_CIRCULAR_TRACE")) {
        fprintf(stderr, "CASE circular p=%zu op=%zu case=%zu\n", precision, operation, current_case);
        fflush(stderr);
    }
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    size_t defaults = num2_get_default_prec_bits();
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision);
    mpc_init2(confirmed, precision);
    mpc_init2(actual, precision);
    mpq_t exported;
    mpq_init(exported);
    reference(expected, input, scalar, precision + extra);
    reference(confirmed, input, scalar, precision + extra + 256);
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(confirmed)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(confirmed)), "wider reference agreement");
    number2_t before = num2_clone(source);
    require(num2_is_valid(before), "source snapshot");
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host rounding mode");
        errno = 0;
        number2_t answer = functions[operation](source);
        require(num2_is_valid(answer), "owning numerical answer");
        number2_t parts[] = {num2_real_part(answer), num2_imag_part(answer)};
        require(test_num2_to_q(parts[0], exported), "export stored real component");
        mpfr_set_q(mpc_realref(actual), exported, MPFR_RNDN);
        require(test_num2_to_q(parts[1], exported), "export stored imaginary component");
        mpfr_set_q(mpc_imagref(actual), exported, MPFR_RNDN);
        bool same = mpfr_equal_p(mpc_realref(actual), mpc_realref(expected)) &&
                    mpfr_equal_p(mpc_imagref(actual), mpc_imagref(expected));
        if (!same)
            mpfr_fprintf(stderr, "input=(%.40Rg,%+.40Rg) actual=(%.70Rg,%+.70Rg) expected=(%.70Rg,%+.70Rg)\n",
                         mpc_realref(input), mpc_imagref(input), mpc_realref(actual), mpc_imagref(actual),
                         mpc_realref(expected), mpc_imagref(expected));
        require(same, "rounded components and principal branch");
        if (scalar && operation >= 8 && mpfr_zero_p(mpc_realref(expected)))
            require((signbit(num2_to_double(parts[0])) != 0) == (mpfr_signbit(mpc_realref(expected)) != 0),
                    "scalar inverse structural zero sign");
        require(num2_get_effective_prec_bits(answer) == precision, "result precision");
        require(num2_eq(source, before), "immutable original source");
        require(num2_get_default_prec_bits() == defaults && fegetround() == modes[mode], "unchanged controls");
        num2_destroy(parts);
        num2_destroy(parts + 1);
        num2_destroy(&answer);
    }
    num2_destroy(&before);
    require(!fesetround(saved_mode), "restore host rounding");
    mpc_clear(expected);
    mpc_clear(confirmed);
    mpc_clear(actual);
    mpq_clear(exported);
}

static void ordinary_cases(void)
{
    static const double reals[] = {-2.5, -.125, 0, .125, .5, 1, 1.5, 2, 2.5};
    static const double imaginaries[] = {-.375, -0.0, 0.0, .375};
    mpc_t input;
    mpc_init2(input, precision);
    for (operation = 0; operation < 16; ++operation) {
        current_case = 0;
        for (unsigned r = 0; r < sizeof(reals) / sizeof(*reals); ++r) {
            mpfr_set_d(mpc_realref(input), reals[r], MPFR_RNDN);
            mpfr_set_zero(mpc_imagref(input), 1);
            number2_t real = test_num2_from_mpfr(mpc_realref(input));
            check(real, input, true, 256);
            ++current_case;
            for (unsigned i = 0; i < sizeof(imaginaries) / sizeof(*imaginaries); ++i) {
                mpfr_set_d(mpc_imagref(input), imaginaries[i], MPFR_RNDN);
                number2_t imaginary = test_num2_from_mpfr(mpc_imagref(input));
                number2_t source = num2_create_from_parts(real, imaginary);
                check(source, input, false, 256);
                ++current_case;
                num2_destroy(&source);
                num2_destroy(&imaginary);
            }
            num2_destroy(&real);
        }
    }
    mpc_clear(input);
}

static void exact_distance_cases(void)
{
    mpq_t fraction;
    mpq_init(fraction);
    static const unsigned distances[] = {128, 512, 2048};
    for (unsigned i = 0; i < sizeof(distances) / sizeof(*distances); ++i) {
        unsigned bits = distances[i];
        mpc_t input;
        mpc_init2(input, 2 * bits + precision + 1024);
        for (unsigned centre = 0; centre < 3; ++centre) {
            for (unsigned sign = 0; sign < 2; ++sign) {
                mpz_set_ui(mpq_denref(fraction), 1);
                mpz_mul_2exp(mpq_denref(fraction), mpq_denref(fraction), bits);
                mpz_add_ui(mpq_denref(fraction), mpq_denref(fraction), 3);
                mpz_mul_ui(mpq_numref(fraction), mpq_denref(fraction), centre);
                if (sign)
                    mpz_sub_ui(mpq_numref(fraction), mpq_numref(fraction), 1);
                else
                    mpz_add_ui(mpq_numref(fraction), mpq_numref(fraction), 1);
                mpq_canonicalize(fraction);
                mpfr_set_q(mpc_realref(input), fraction, MPFR_RNDN);
                mpfr_set_zero(mpc_imagref(input), 1);
                number2_t source = test_num2_from_q(fraction);
                current_case = 1000 + 100 * i + 2 * centre + sign;
                for (operation = 0; operation < 16; ++operation)
                    check(source, input, true, 2 * bits + 512);
                num2_destroy(&source);
            }
        }
        mpc_clear(input);
    }
    mpq_clear(fraction);
}

static void named_cases(void)
{
    const number2_t values[] = {NUM2_PI, NUM2_2PI, NUM2_PI_2, NUM2_NEG_PI_2,
                                NUM2_PI_4, NUM2_3PI_4, NUM2_PI_6, NUM2_PI_3};
    static const long numerators[] = {1, 2, 1, -1, 1, 3, 1, 1};
    static const unsigned denominators[] = {1, 1, 2, 2, 4, 4, 6, 3};
    mpc_t source;
    mpc_init2(source, precision + 512);
    for (unsigned v = 0; v < sizeof(values) / sizeof(*values); ++v) {
        mpfr_const_pi(mpc_realref(source), MPFR_RNDN);
        mpfr_mul_si(mpc_realref(source), mpc_realref(source), numerators[v], MPFR_RNDN);
        mpfr_div_ui(mpc_realref(source), mpc_realref(source), denominators[v], MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(source), 1);
        current_case = 2000 + v;
        for (operation = 0; operation < 8; ++operation) {
            if ((selected_operation != SIZE_MAX && selected_operation != operation) ||
                (selected_case != SIZE_MAX && selected_case != current_case))
                continue;
            unsigned profile = operation % 4;
            bool cosine = profile < 2, positive = (profile & 1) != 0;
            mpc_t expected;
            mpc_init2(expected, precision);
            /* Exact axes must not use the tiny residual of a captured pi in the oracle. */
            bool axis = v < 4;
            if (axis) {
                const long sine[] = {0, 0, 1, -1}, cosines[] = {-1, 1, 0, 0};
                long factor = cosine ? cosines[v] : sine[v];
                mpfr_set_si(mpc_realref(expected), 1 + (positive ? factor : -factor), MPFR_RNDN);
                if (operation >= 4)
                    mpfr_div_2ui(mpc_realref(expected), mpc_realref(expected), 1, MPFR_RNDN);
                mpfr_set_zero(mpc_imagref(expected), 1);
            } else
                reference(expected, source, true, precision + 512);
            number2_t answer = functions[operation](values[v]);
            mpfr_t actual;
            mpfr_init2(actual, precision);
            require(num2_is_valid(answer) && test_num2_to_mpfr(answer, actual), "named profile answer");
            require(mpfr_equal_p(actual, mpc_realref(expected)), "named profile rounding and exact axes");
            require(num2_is_immortal(values[v]), "named source remains immortal");
            require(num2_get_effective_prec_bits(answer) == precision, "named profile requested precision");
            num2_destroy(&answer);
            mpfr_clear(actual);
            mpc_clear(expected);
        }
    }
    mpc_clear(source);
}

static void reduced_grid_cases(void)
{
    uint64_t state = UINT64_C(0x23a5f89d1b74c6e1);
    mpz_t integer;
    mpz_init(integer);
    mpc_t input;
    mpc_init2(input, precision);
    for (unsigned sample = 0; sample < 32; ++sample) {
        mpz_set_ui(integer, 0);
        for (size_t word = 0; word < (precision + 63) / 64; ++word) {
            state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
            mpz_mul_2exp(integer, integer, 64);
            mpz_add_ui(integer, integer, state | 1);
        }
        mpfr_set_z(mpc_realref(input), integer, MPFR_RNDN);
        mpfr_mul_2si(mpc_realref(input), mpc_realref(input),
                    -mpfr_get_exp(mpc_realref(input)) - (long)(sample % 17), MPFR_RNDN);
        if (sample & 1)
            mpfr_neg(mpc_realref(input), mpc_realref(input), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(input), 1);
        number2_t source = test_num2_from_mpfr(mpc_realref(input));
        current_case = 3000 + sample;
        for (operation = 0; operation < 16; ++operation)
            check(source, input, true, 256);
        num2_destroy(&source);
    }
    mpc_clear(input);
    mpz_clear(integer);
}

static void native_short_cases(bool inverse)
{
    if (precision > (inverse ? 106 : 53) ||
        (selected_operation != SIZE_MAX && (selected_operation >= 8) != inverse))
        return;
    uint64_t state = UINT64_C(0x8f7d0c1ab235649e);
    size_t offered = 0, accepted = 0;
    mpc_t input;
    mpc_init2(input, precision);
    for (unsigned sample = 0; sample < 512; ++sample) {
        current_case = (inverse ? 6000 : 4000) + sample;
        if (selected_case != SIZE_MAX && selected_case != current_case)
            continue;
        state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
        mpfr_set_uj(mpc_realref(input), state | 1, MPFR_RNDN);
        if (precision > 64) {
            state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
            mpfr_mul_2ui(mpc_realref(input), mpc_realref(input), 64, MPFR_RNDN);
            mpfr_add_ui(mpc_realref(input), mpc_realref(input), state | 1, MPFR_RNDN);
        }
        require(!mpfr_set_exp(mpc_realref(input), -1 - (long)(sample % (inverse ? 2 : 15))),
                "native source exponent");
        if (!inverse && (sample & 1))
            mpfr_neg(mpc_realref(input), mpc_realref(input), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(input), 1);
        number2_t source = test_num2_from_mpfr(mpc_realref(input));
        numr_t real = num2_real_borrow(source);
        numf_t *owned = NULL;
        const numf_t *finite = numr_float_operand(&real, precision, &owned);
        require(finite && !owned, "borrow original native dyadic");
        for (operation = inverse ? 8 : 0; operation < (inverse ? 16 : 8); ++operation) {
            if (selected_operation != SIZE_MAX && selected_operation != operation)
                continue;
            numf_t *direct = NULL;
            int status = inverse ? numf_inverse_circular_profile_native(finite, operation - 8, precision, &direct) :
                                   numf_circular_profile_native(finite, operation, precision, &direct);
            require(status >= 0 && (direct != NULL) == (status == 1), "native acceptance contract");
            accepted += status == 1;
            ++offered;
            numf_free(direct);
            check(source, input, true, 256);
        }
        num2_destroy(&source);
    }
    if (offered) {
        require(LDBL_MANT_DIG != 64 || (inverse ? accepted != 0 : accepted * 10 > offered * 9),
                "native path accepts a substantial independent sample");
        printf("PASS native %scircular grid p=%zu accepted=%zu/%zu\n", inverse ? "inverse " : "",
               precision, accepted, offered);
    }
    mpc_clear(input);
}

/* cos(real)*cosh(imaginary) near one forces the affine profile to retain severe cancellation.
 * Immediate neighbours straddle the crossing; the oracle doubles its budget before final rounding. */
static void complex_cancellation_cases(void)
{
    if (precision < 53 || precision > 256 || (selected_operation != SIZE_MAX && selected_operation >= 8))
        return;
    mpfr_t crossing, hyperbolic;
    mpfr_inits2(precision + 256, crossing, hyperbolic, (mpfr_ptr)0);
    mpc_t input;
    mpc_init2(input, precision);
    for (unsigned sample = 0; sample < 4; ++sample) {
        double imaginary = sample & 1 ? .75 : .125;
        mpfr_set_d(hyperbolic, imaginary, MPFR_RNDN);
        mpfr_cosh(hyperbolic, hyperbolic, MPFR_RNDN);
        mpfr_ui_div(crossing, 1, hyperbolic, MPFR_RNDN);
        mpfr_acos(crossing, crossing, MPFR_RNDN);
        for (unsigned neighbour = 0; neighbour < 3; ++neighbour) {
            current_case = 7000 + 3 * sample + neighbour;
            mpfr_set(mpc_realref(input), crossing, MPFR_RNDN);
            if (neighbour == 0)
                mpfr_nextbelow(mpc_realref(input));
            else if (neighbour == 2)
                mpfr_nextabove(mpc_realref(input));
            mpfr_set_d(mpc_imagref(input), sample & 2 ? -imaginary : imaginary, MPFR_RNDN);
            number2_t real = test_num2_from_mpfr(mpc_realref(input));
            number2_t imag = test_num2_from_mpfr(mpc_imagref(input));
            number2_t source = num2_create_from_parts(real, imag);
            for (operation = 0; operation < 8; ++operation)
                check(source, input, false, precision + 256);
            num2_destroy(&source);
            num2_destroy(&real);
            num2_destroy(&imag);
        }
    }
    mpc_clear(input);
    mpfr_clears(crossing, hyperbolic, (mpfr_ptr)0);
}

static void allocation_cases(void)
{
    if (precision != 53 && precision != 106)
        return;
    number2_t real = num2_create_from_double(.375), imaginary = num2_create_from_double(.125);
    number2_t sources[] = {num2_clone(real), num2_create_from_frac(1, 3),
                           num2_create_from_parts(real, imaginary), NUM2_PI_6};
    for (unsigned input = 0; input < sizeof(sources) / sizeof(*sources); ++input) {
        current_case = 5000 + input;
        if (selected_case != SIZE_MAX && selected_case != current_case)
            continue;
        number2_t before = num2_clone(sources[input]);
        require(num2_is_valid(before), "allocation fixture snapshot");
        for (operation = 0; operation < 16; ++operation) {
            if (selected_operation != SIZE_MAX && selected_operation != operation)
                continue;
            NUM2_SCOPE(scope);
            require(scope != NULL, "allocation fixture scope");
            for (unsigned warm = 0; warm < 2; ++warm) {
                number2_t answer = functions[operation](sources[input]);
                require(num2_is_valid(answer), "warm owning allocation fixture");
                num2_destroy(&answer);
            }
            allocation_requests = 0;
            number2_t probe = functions[operation](sources[input]);
            size_t count = allocation_requests;
            require(num2_is_valid(probe), "measured allocation fixture");
            num2_destroy(&probe);
            for (current_failure = 0; current_failure <= count; ++current_failure) {
                allocation_requests = 0;
                fail_at = current_failure;
                errno = 0;
                number2_t answer = functions[operation](sources[input]);
                int reported = errno;
                fail_at = SIZE_MAX;
                require(num2_is_valid(answer) == (current_failure == count), "transactional allocation failure");
                if (!num2_is_valid(answer))
                    require(reported == ENOMEM, "preserved allocation error");
                num2_destroy(&answer);
                require(num2_eq(sources[input], before), "failure preserves the borrowed source");
                require(num2_get_default_prec_bits() == precision, "failure preserves default precision");
                answer = functions[operation](sources[input]);
                require(num2_is_valid(answer), "immediate numerical recovery");
                num2_destroy(&answer);
            }
            current_failure = SIZE_MAX;
        }
        num2_destroy(&before);
    }
    for (unsigned input = 0; input < sizeof(sources) / sizeof(*sources); ++input)
        num2_destroy(sources + input);
    num2_destroy(&real);
    num2_destroy(&imaginary);
}

static size_t selection(const char *name)
{
    const char *value = getenv(name);
    return value ? (size_t)strtoull(value, NULL, 10) : SIZE_MAX;
}

int main(void)
{
    selected_precision = selection("NUMBER2_TEST_CIRCULAR_PRECISION");
    selected_operation = selection("NUMBER2_TEST_CIRCULAR_OPERATION");
    selected_case = selection("NUMBER2_TEST_CIRCULAR_CASE");
    size_t saved = num2_get_default_prec_bits();
    if (selected_operation == SIZE_MAX && selected_case == SIZE_MAX) {
        for (operation = 0; operation < 16; ++operation) {
            errno = 0;
            number2_t answer = functions[operation]((number2_t){0});
            require(!num2_is_valid(answer) && errno == EINVAL, "invalid source contract");
        }
    }
    const size_t precisions[] = {1, 7, 53, 106, 256, 1024};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        precision = precisions[p];
        if (selected_precision != SIZE_MAX && selected_precision != precision)
            continue;
        require(!num2_set_default_prec_bits(precision), "set requested precision");
        ordinary_cases();
        named_cases();
        reduced_grid_cases();
        native_short_cases(false);
        native_short_cases(true);
        if (precision >= 53 && precision <= 256)
            exact_distance_cases();
        complex_cancellation_cases();
        allocation_cases();
        printf("PASS circular profiles precision=%zu\n", precision);
        fflush(stdout);
    }
    require(!num2_set_default_prec_bits(saved), "restore requested precision");
    mpfr_free_cache();
    printf("PASS circular profiles: %zu assertions\n", assertions);
    return 0;
}
