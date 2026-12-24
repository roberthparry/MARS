/**
 * @file test_probability.c
 * @brief Independent Gaussian-family values, branch continuations and owning failure boundaries.
 *
 * Two wider MPC closed forms establish component roundings independently for original exact,
 * captured finite and named operands. Endpoint identities, precision growth and scopes run in the
 * ordinary executable. Allocation injection requires the separately built memory-test mode.
 * Generative two-word radicands include extra source bits,
 * distinct alignment patterns and all host rounding modes; numerical references never enter the implementation archive.
 * Quadratic-grid cases include extra source bits, narrowed constant generations and bounded upper squares.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"
#include "test_numeric_reference.h"

typedef number2_t (*operation_t)(number2_t);
static operation_t const functions[] = {
    num2_normal_pdf, num2_normal_logpdf, num2_normal_pdfinv, num2_normal_logpdfinv
};
static size_t assertions, current_precision, current_failure = SIZE_MAX;
static unsigned current_operation, current_case;
#if defined(MARS_NUMBER2_MEMORY_TEST)
static size_t allocation_requests, fail_at = SIZE_MAX;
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
#endif

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Gaussian p=%zu operation=%u case=%u failure=%zu assertion=%zu errno=%d\n",
                current_precision, current_operation, current_case, current_failure, assertions, errno);
        abort();
    }
}

static void reference(mpc_ptr output, mpq_srcptr real, mpq_srcptr imaginary, size_t working, unsigned operation)
{
    mpc_t value;
    mpfr_t normaliser;
    mpc_init2(value, working);
    mpfr_init2(normaliser, working);
    mpfr_set_q(mpc_realref(value), real, MPFR_RNDN);
    mpfr_set_q(mpc_imagref(value), imaginary, MPFR_RNDN);
    mpfr_const_pi(normaliser, MPFR_RNDN);
    mpfr_mul_2ui(normaliser, normaliser, 1, MPFR_RNDN);
    mpfr_log(normaliser, normaliser, MPFR_RNDN);
    if (operation < 2) {
        mpc_sqr(value, value, MPC_RNDNN);
        mpc_div_2ui(value, value, 1, MPC_RNDNN);
        mpc_neg(value, value, MPC_RNDNN);
        mpfr_div_2ui(normaliser, normaliser, 1, MPFR_RNDN);
        mpfr_sub(mpc_realref(value), mpc_realref(value), normaliser, MPFR_RNDN);
        if (operation == 0)
            mpc_exp(value, value, MPC_RNDNN);
    } else {
        if (operation == 2)
            mpc_log(value, value, MPC_RNDNN);
        mpc_mul_2ui(value, value, 1, MPC_RNDNN);
        mpc_neg(value, value, MPC_RNDNN);
        mpfr_sub(mpc_realref(value), mpc_realref(value), normaliser, MPFR_RNDN);
        mpc_sqrt(value, value, MPC_RNDNN);
    }
    mpc_set(output, value, MPC_RNDNN);
    mpc_clear(value);
    mpfr_clear(normaliser);
}

static void compare(number2_t source, mpq_srcptr real, mpq_srcptr imaginary)
{
    mpc_t expected, confirm, actual;
    mpc_init2(expected, current_precision);
    mpc_init2(confirm, current_precision);
    mpc_init2(actual, current_precision);
    reference(expected, real, imaginary, current_precision + 256, current_operation);
    reference(confirm, real, imaginary, current_precision + 512, current_operation);
    require(mpfr_number_p(mpc_realref(expected)) && mpfr_number_p(mpc_imagref(expected)));
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(confirm)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(confirm)));
    number2_t before = num2_clone(source), result = functions[current_operation](source);
    if (!num2_is_valid(before) || !num2_is_valid(result)) {
        char *text = num2_to_c_string(source);
        fprintf(stderr, "source=%s clone=%u result=%u errno=%d\n", text ? text : "NULL",
                num2_is_valid(before), num2_is_valid(result), errno);
        free(text);
    }
    require(num2_is_valid(before) && num2_is_valid(result));
    number2_t components[] = {num2_real_part(result), num2_imag_part(result)};
    mpq_t captured;
    mpq_init(captured);
    for (unsigned part = 0; part < 2; ++part) {
        mpfr_srcptr reference = part ? mpc_imagref(expected) : mpc_realref(expected);
        if (!mpfr_zero_p(reference))
            require(!num2_is_zero(components[part]) &&
                    num2_get_exponent2(components[part]) == mpfr_get_exp(reference) - 1);
        require(test_num2_to_q(components[part], captured));
        mpfr_set_q(part ? mpc_imagref(actual) : mpc_realref(actual), captured, MPFR_RNDN);
    }
    mpq_clear(captured);
    bool same = mpfr_equal_p(mpc_realref(expected), mpc_realref(actual)) &&
                mpfr_equal_p(mpc_imagref(expected), mpc_imagref(actual));
    if (!same) {
        mpfr_fprintf(stderr, "actual=(%Rg,%Rg) expected=(%Rg,%Rg)\n",
                     mpc_realref(actual), mpc_imagref(actual), mpc_realref(expected), mpc_imagref(expected));
    }
    bool unchanged = num2_eq(source, before);
    if (!unchanged) {
        char *a = num2_to_c_string(source), *b = num2_to_c_string(before);
        fprintf(stderr, "source after=%s before=%s valid=%u/%u\n", a ? a : "NULL", b ? b : "NULL",
                num2_is_valid(source), num2_is_valid(before));
        free(a);
        free(b);
    }
    require(same && unchanged);
    if (num2_get_effective_prec_bits(result) != current_precision)
        fprintf(stderr, "result precision=%zu stored=%zu default=%zu\n", num2_get_effective_prec_bits(result),
                num2_get_prec_bits(result), num2_get_default_prec_bits());
    require(num2_get_effective_prec_bits(result) == current_precision);
    num2_destroy(&before);
    num2_destroy(&result);
    num2_destroy(components);
    num2_destroy(components + 1);
    mpc_clear(expected);
    mpc_clear(confirm);
    mpc_clear(actual);
}

static void ordinary_cases(void)
{
    static const long values[][4] = {
        {1, 8, 0, 1}, {17, 43, 0, 1}, {-17, 43, 0, 1}, {1, 1, 0, 1}, {-2, 1, 0, 1},
        {3, 2, 0, 1}, {4, 1, 0, 1}, {1, 8, 3, 8}, {-5, 4, 1, 2}, {3, 2, -7, 4}
    };
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    mpfr_t capture;
    mpfr_init2(capture, current_precision);
    for (unsigned i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        current_case = i;
        for (unsigned floating = 0; floating < 2; ++floating) {
            mpq_set_si(real, values[i][0], values[i][1]);
            mpq_set_si(imaginary, values[i][2], values[i][3]);
            number2_t components[2] = {0};
            mpq_ptr parts[] = {real, imaginary};
            for (unsigned part = 0; part < 2; ++part) {
                if (floating) {
                    mpfr_set_q(capture, parts[part], MPFR_RNDN);
                    mpfr_get_q(parts[part], capture);
                    components[part] = test_num2_from_mpfr(capture);
                } else
                    components[part] = test_num2_from_q(parts[part]);
            }
            number2_t source = mpq_sgn(imaginary) ? num2_create_from_parts(components[0], components[1]) :
                                                  num2_clone(components[0]);
            require(num2_is_valid(source));
            for (unsigned operation = 0; operation < 4; ++operation) {
                current_operation = operation;
                compare(source, real, imaginary);
            }
            num2_destroy(&source);
            num2_destroy(components);
            num2_destroy(components + 1);
        }
    }
    mpfr_clear(capture);
    mpq_clears(real, imaginary, (mpq_ptr)0);
}

static void endpoint_cases(void)
{
    current_case = 100;
    for (unsigned stored = 0; stored < 3; ++stored) {
        number2_t zero = stored ? num2_create_from_double(stored == 2 ? -0.0 : 0.0) : num2_clone(NUM2_ZERO);
        require(num2_is_valid(zero));
        for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
            current_operation = logarithmic;
            number2_t peak = functions[logarithmic](zero);
            require(num2_is_valid(peak) && num2_get_prec_bits(peak) == current_precision);
            if (!logarithmic)
                require(num2_constant_name(peak) != NULL);
            number2_t inverse = functions[2 + logarithmic](peak);
            require(num2_is_valid(inverse) && num2_is_zero(inverse));
            num2_destroy(&inverse);
            size_t grown = current_precision + 192;
            require(!num2_set_prec_bits(&peak, grown));
            inverse = functions[2 + logarithmic](peak);
            require(num2_is_valid(inverse) && num2_is_zero(inverse) && num2_get_prec_bits(inverse) == grown);
            num2_destroy(&inverse);
            num2_destroy(&peak);
        }
        num2_destroy(&zero);
    }
    number2_t complex_zero = num2_create_from_parts(NUM2_ZERO, NUM2_ZERO);
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        number2_t peak = functions[logarithmic](complex_zero), inverse = functions[2 + logarithmic](peak);
        require(num2_is_valid(peak) && num2_is_valid(inverse) && num2_is_zero(inverse));
        num2_destroy(&peak);
        num2_destroy(&inverse);
    }
    num2_destroy(&complex_zero);
    current_operation = 2;
    errno = 0;
    number2_t invalid = num2_normal_pdfinv(NUM2_ZERO);
    require(num2_is_valid(invalid) && num2_is_inf(invalid) && num2_sign(invalid) > 0);
    num2_destroy(&invalid);
    for (unsigned operation = 0; operation < 4; ++operation) {
        errno = 0;
        invalid = functions[operation]((number2_t){0});
        require(!num2_is_valid(invalid) && errno == EINVAL);
    }
}

#if defined(MARS_NUMBER2_MEMORY_TEST)
static void failure_case(number2_t source)
{
    number2_t expected = functions[current_operation](source), before = num2_clone(source);
    require(num2_is_valid(expected) && num2_is_valid(before));
    size_t saved = num2_get_default_prec_bits();
    allocation_requests = 0;
    number2_t baseline = functions[current_operation](source);
    size_t requests = allocation_requests;
    require(num2_is_valid(baseline) && num2_eq(baseline, expected));
    num2_destroy(&baseline);
    size_t previous = SIZE_MAX;
    for (size_t selection = 0; selection <= 48; ++selection) {
        size_t failure = selection == 48 ? requests + 1 : selection < 16 || requests < 48 ? selection :
                         16 + (requests - 17) * (selection - 16) / 31;
        if (failure == previous)
            continue;
        previous = failure;
        current_failure = failure;
        num2_scope_t *scope = num2_scope_enter();
        require(scope != NULL);
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        number2_t result = functions[current_operation](source);
        int reported = errno;
        bool injected = allocation_requests > failure;
        fail_at = SIZE_MAX;
        if (injected && (num2_is_valid(result) || reported != ENOMEM))
            fprintf(stderr, "injection result valid=%u errno=%d requests=%zu baseline=%zu\n",
                    num2_is_valid(result), reported, allocation_requests, requests);
        require(injected ? !num2_is_valid(result) && reported == ENOMEM :
                           num2_is_valid(result) && num2_eq(result, expected));
        num2_destroy(&result);
        num2_scope_leave(&scope);
        require(!scope && !num2_scope_is_active() && num2_eq(source, before));
        require(num2_get_default_prec_bits() == saved);
        result = functions[current_operation](source);
        require(num2_is_valid(result) && num2_eq(result, expected));
        num2_destroy(&result);
    }
    current_failure = SIZE_MAX;
    num2_destroy(&before);
    num2_destroy(&expected);
}

static void allocation_cases(void)
{
    current_precision = 106;
    require(!num2_set_default_prec_bits(current_precision));
    number2_t real = num2_create_from_frac(1, 8), imaginary = num2_create_from_frac(3, 8);
    number2_t complex = num2_create_from_parts(real, imaginary);
    number2_t negative = num2_create_from_long(-2);
    for (unsigned operation = 0; operation < 4; ++operation) {
        current_case = 200 + operation;
        current_operation = operation;
        failure_case(operation == 3 ? negative : real);
        failure_case(complex);
    }
    num2_destroy(&real);
    num2_destroy(&imaginary);
    num2_destroy(&complex);
    num2_destroy(&negative);
    current_precision = 53;
    current_operation = 1;
    current_case = 250;
    require(!num2_set_default_prec_bits(current_precision));
    number2_t short_value = num2_create_from_double(1.25);
    require(num2_is_valid(short_value));
    failure_case(short_value);
    num2_destroy(&short_value);
    short_value = num2_create_from_double(-2);
    current_operation = 3;
    failure_case(short_value);
    num2_destroy(&short_value);
    real = num2_create_from_double(1.25);
    imaginary = num2_create_from_double(-.75);
    complex = num2_create_from_parts(real, imaginary);
    current_operation = 1;
    current_case = 251;
    require(num2_is_valid(complex));
    failure_case(complex);
    current_operation = 0;
    failure_case(complex);
    current_operation = 2;
    failure_case(complex);
    num2_destroy(&real);
    num2_destroy(&imaginary);
    num2_destroy(&complex);
}
#endif

static void short_quadratic_cases(void)
{
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    mpfr_t input;
    mpfr_init2(input, current_precision);
    uint64_t state = UINT64_C(0x95312ad7be436201);
    for (unsigned i = 0; i < 256; ++i) {
        current_case = 500 + i;
        state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
        uint64_t significand = (UINT64_C(1) << 52) | (state & ((UINT64_C(1) << 52) - 1));
        mpfr_set_ui_2exp(input, significand, -50 - (int)(i % 12), MPFR_RNDN);
        mpfr_get_q(real, input);
        number2_t source = test_num2_from_mpfr(input);
        require(num2_is_valid(source));
        current_operation = 1;
        compare(source, real, imaginary);
        number2_t negative = num2_neg(source);
        require(num2_is_valid(negative));
        mpq_neg(real, real);
        current_operation = 3;
        compare(negative, real, imaginary);
        num2_destroy(&negative);
        num2_destroy(&source);
    }
    mpfr_clear(input);
    mpq_clears(real, imaginary, (mpq_ptr)0);
}

static void cartesian_quadratic_cases(void)
{
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    mpfr_t coordinates[2];
    mpfr_init2(coordinates[0], current_precision);
    mpfr_init2(coordinates[1], current_precision);
    uint64_t state = UINT64_C(0xb59e35a741862d03);
    current_operation = 1;
    for (unsigned sample = 0; sample < 128; ++sample) {
        number2_t components[2] = {0};
        for (unsigned part = 0; part < 2; ++part) {
            state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
            uint64_t word = (UINT64_C(1) << 52) | (state & ((UINT64_C(1) << 52) - 1));
            mpfr_set_ui_2exp(coordinates[part], word, -50 - (int)(sample % 12), MPFR_RNDN);
            if ((sample >> part) & 1)
                mpfr_neg(coordinates[part], coordinates[part], MPFR_RNDN);
            if (sample % 17 == part)
                mpfr_set_zero(coordinates[part], (sample & 1) ? -1 : 1);
            components[part] = test_num2_from_mpfr(coordinates[part]);
            require(num2_is_valid(components[part]));
        }
        number2_t source = num2_create_from_parts(components[0], components[1]);
        require(num2_is_valid(source));
        mpfr_get_q(real, coordinates[0]);
        mpfr_get_q(imaginary, coordinates[1]);
        current_case = 1000 + sample;
        compare(source, real, imaginary);
        num2_destroy(&source);
        num2_destroy(components);
        num2_destroy(components + 1);
    }
    mpfr_clear(coordinates[0]);
    mpfr_clear(coordinates[1]);
    mpq_clears(real, imaginary, (mpq_ptr)0);
}

/* Exercise both sides of the density enclosure's component separation and source-size boundaries. */
static void cartesian_density_cases(void)
{
    mpfr_t phase, pi, offset, real, imaginary;
    mpfr_inits2(current_precision + 128, phase, pi, offset, (mpfr_ptr)0);
    mpfr_init2(real, current_precision);
    mpfr_init2(imaginary, current_precision);
    mpfr_const_pi(pi, MPFR_RNDN);
    mpq_t coordinates[2];
    mpq_inits(coordinates[0], coordinates[1], (mpq_ptr)0);
    current_operation = 0;
    for (unsigned sample = 0; sample < 36; ++sample) {
        current_case = 1200 + sample;
        if (sample < 27) {
            mpfr_mul_ui(phase, pi, sample / 9, MPFR_RNDN);
            mpfr_div_2ui(phase, phase, 1, MPFR_RNDN);
            mpfr_set_ui_2exp(offset, 1, -7 - (int)((sample / 3) % 3), MPFR_RNDN);
            mpfr_add(phase, phase, offset, MPFR_RNDN);
            mpfr_mul_ui(phase, phase, 4, MPFR_RNDN);
            mpfr_div_ui(phase, phase, 5, MPFR_RNDN);
            mpfr_set_d(real, 1.25, MPFR_RNDN);
            mpfr_set(imaginary, phase, MPFR_RNDN);
        } else {
            mpfr_set_ui(real, 8, MPFR_RNDN);
            mpfr_set_d(imaginary, .375, MPFR_RNDN);
        }
        if (sample % 3 == 0)
            mpfr_nextbelow(imaginary);
        else if (sample % 3 == 2)
            mpfr_nextabove(imaginary);
        if (sample >= 27) {
            if ((sample / 3) % 3 == 0)
                mpfr_nextbelow(real);
            else if ((sample / 3) % 3 == 2)
                mpfr_nextabove(real);
        }
        if (sample & 1)
            mpfr_neg(real, real, MPFR_RNDN);
        if (sample & 2)
            mpfr_neg(imaginary, imaginary, MPFR_RNDN);
        mpfr_get_q(coordinates[0], real);
        mpfr_get_q(coordinates[1], imaginary);
        number2_t a = test_num2_from_mpfr(real), b = test_num2_from_mpfr(imaginary);
        number2_t source = num2_create_from_parts(a, b);
        require(num2_is_valid(source));
        compare(source, coordinates[0], coordinates[1]);
        num2_destroy(&source);
        num2_destroy(&a);
        num2_destroy(&b);
    }
    mpfr_clears(phase, pi, offset, real, imaginary, (mpfr_ptr)0);
    mpq_clears(coordinates[0], coordinates[1], (mpq_ptr)0);
}

/* Cover logarithmic cancellation on the unit circle and both bounded-source cut-offs. */
static void cartesian_inverse_cases(void)
{
    mpfr_t real, imaginary, centre;
    mpfr_init2(real, current_precision);
    mpfr_init2(imaginary, current_precision);
    mpfr_init2(centre, current_precision + 128);
    mpfr_const_pi(centre, MPFR_RNDN);
    mpfr_mul_2ui(centre, centre, 2, MPFR_RNDN);
    mpfr_ui_div(centre, 1, centre, MPFR_RNDN);
    mpfr_sqrt(centre, centre, MPFR_RNDN);
    mpq_t coordinates[2];
    mpq_inits(coordinates[0], coordinates[1], (mpq_ptr)0);
    current_operation = 2;
    for (unsigned sample = 0; sample < 30; ++sample) {
        current_case = 1300 + sample;
        unsigned group = sample / 6;
        if (group == 0) {
            mpfr_set_ui(real, 3, MPFR_RNDN);
            mpfr_div_ui(real, real, 5, MPFR_RNDN);
            mpfr_set_ui(imaginary, 4, MPFR_RNDN);
            mpfr_div_ui(imaginary, imaginary, 5, MPFR_RNDN);
        } else if (group == 1) {
            mpfr_set_ui_2exp(real, 1, -6, MPFR_RNDN);
            mpfr_set_d(imaginary, 1.25, MPFR_RNDN);
        } else if (group == 2) {
            mpfr_set_ui(real, 8, MPFR_RNDN);
            mpfr_set_ui_2exp(imaginary, 1, -6, MPFR_RNDN);
        } else if (group == 3) {
            mpfr_set(real, centre, MPFR_RNDN);
            mpfr_set(imaginary, centre, MPFR_RNDN);
        } else {
            mpfr_set_ui(real, 1, MPFR_RNDN);
            mpfr_set_ui_2exp(imaginary, 1, -9, MPFR_RNDN);
        }
        if (sample % 3 == 0)
            mpfr_nextbelow(real);
        else if (sample % 3 == 2)
            mpfr_nextabove(real);
        if (sample & 1)
            mpfr_neg(real, real, MPFR_RNDN);
        if (sample & 2)
            mpfr_neg(imaginary, imaginary, MPFR_RNDN);
        mpfr_get_q(coordinates[0], real);
        mpfr_get_q(coordinates[1], imaginary);
        number2_t a = test_num2_from_mpfr(real), b = test_num2_from_mpfr(imaginary);
        number2_t source = num2_create_from_parts(a, b);
        require(num2_is_valid(source));
        compare(source, coordinates[0], coordinates[1]);
        num2_destroy(&source);
        num2_destroy(&a);
        num2_destroy(&b);
    }
    mpfr_clears(real, imaginary, centre, (mpfr_ptr)0);
    mpq_clears(coordinates[0], coordinates[1], (mpq_ptr)0);
}

static void range_cases(void)
{
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    const int exponents[] = {-1000, -80, 10};
    for (unsigned i = 0; i < sizeof(exponents) / sizeof(*exponents); ++i) {
        current_case = 300 + i;
        mpq_set_ui(real, 1, 1);
        if (exponents[i] < 0)
            mpq_div_2exp(real, real, (unsigned)-exponents[i]);
        else
            mpq_mul_2exp(real, real, (unsigned)exponents[i]);
        number2_t source = test_num2_from_q(real);
        require(num2_is_valid(source));
        for (unsigned operation = 0; operation < 4; ++operation) {
            current_operation = operation;
            compare(source, real, imaginary);
        }
        num2_destroy(&source);
    }
    mpq_clears(real, imaginary, (mpq_ptr)0);
}

static void rounding_mode_cases(void)
{
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    mpq_set_ui(real, 1, 8);
    number2_t source = num2_create_from_double(.125);
    number2_t negative = num2_create_from_double(-2);
    require(num2_is_valid(source));
    for (unsigned i = 0; i < sizeof(modes) / sizeof(*modes); ++i) {
        current_case = 400 + i;
        require(!fesetround(modes[i]));
        for (unsigned operation = 0; operation < 4; ++operation) {
            current_operation = operation;
            compare(source, real, imaginary);
            require(fegetround() == modes[i]);
        }
        mpq_set_si(real, -2, 1);
        current_operation = 3;
        compare(negative, real, imaginary);
        require(fegetround() == modes[i]);
        mpq_set_ui(real, 1, 8);
    }
    require(!fesetround(saved));
    num2_destroy(&source);
    num2_destroy(&negative);
    mpq_clears(real, imaginary, (mpq_ptr)0);
}

/* Stateful exact-word generation exercises enclosure admission and fallback under every host mode. */
static void native_density_grid_cases(void)
{
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    uint64_t state = UINT64_C(0x291a4629dc375b8f);
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    mpfr_t coordinate, boundary, normaliser, target;
    mpfr_init2(coordinate, current_precision);
    mpfr_inits2(384, boundary, normaliser, target, (mpfr_ptr)0);
    mpfr_const_pi(normaliser, MPFR_RNDN);
    mpfr_mul_2ui(normaliser, normaliser, 1, MPFR_RNDN);
    mpfr_sqrt(normaliser, normaliser, MPFR_RNDN);
    current_operation = 0;
    for (unsigned sample = 0; sample < 640; ++sample) {
        state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
        uint64_t word = (UINT64_C(1) << 52) | (state & ((UINT64_C(1) << 52) - 1));
        if (sample < 256)
            mpfr_set_ui_2exp(coordinate, word, -50 - (int)(sample % 12), MPFR_RNDN);
        else {
            if (sample < 384 || sample >= 512) {
                unsigned cell = sample < 384 ? 1 + (sample - 256) * 46 : 1 + (sample - 512) * 369;
                unsigned grid_bits = sample < 384 ? 7 : 10;
                mpfr_const_log2(boundary, MPFR_RNDN);
                mpfr_mul_ui(boundary, boundary, 2 * cell + 1, MPFR_RNDN);
                mpfr_div_2ui(boundary, boundary, grid_bits, MPFR_RNDN);
                mpfr_sqrt(boundary, boundary, MPFR_RNDN);
            } else {
                uint64_t midpoint = (UINT64_C(1) << 53) | (state & ((UINT64_C(1) << 53) - 1)) | 1;
                mpfr_set_ui_2exp(target, midpoint, -56, MPFR_RNDN);
                mpfr_mul(boundary, target, normaliser, MPFR_RNDN);
                mpfr_log(boundary, boundary, MPFR_RNDN);
                mpfr_mul_si(boundary, boundary, -2, MPFR_RNDN);
                mpfr_sqrt(boundary, boundary, MPFR_RNDN);
            }
            mpfr_set(coordinate, boundary, MPFR_RNDN);
            if (sample % 3 == 0)
                mpfr_nextbelow(coordinate);
            else if (sample % 3 == 2)
                mpfr_nextabove(coordinate);
        }
        if (sample & 1)
            mpfr_neg(coordinate, coordinate, MPFR_RNDN);
        mpfr_get_q(real, coordinate);
        number2_t source = test_num2_from_mpfr(coordinate);
        require(num2_is_valid(source));
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            current_case = 4000 + 4 * sample + mode;
            require(!fesetround(modes[mode]));
            compare(source, real, imaginary);
            require(fegetround() == modes[mode]);
        }
        num2_destroy(&source);
    }
    require(!fesetround(saved));
    mpfr_clear(coordinate);
    mpfr_clears(boundary, normaliser, target, (mpfr_ptr)0);
    mpq_clears(real, imaginary, (mpq_ptr)0);
}

/* Stateful exact-word inputs cross both the native result budget and sparse-argument dispatch boundaries. */
static void sparse_density_cases(void)
{
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    const int exponents[] = {-4, 0, 3, 4};
    int saved = fegetround();
    uint64_t state = UINT64_C(0x7345ac9257f19edb);
    mpz_t integer;
    mpz_init(integer);
    mpfr_t coordinate;
    mpfr_init2(coordinate, current_precision);
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    current_operation = 0;
    for (unsigned sample = 0; sample < 32; ++sample) {
        unsigned width = 105 + sample, count = (width + 63) / 64;
        uint64_t words[3] = {0};
        for (unsigned word = 0; word < count; ++word) {
            state = state * UINT64_C(6364136223846793005) + UINT64_C(1442695040888963407);
            words[word] = state;
        }
        unsigned top = (width - 1) % 64;
        uint64_t leading = UINT64_C(1) << top;
        words[count - 1] = (words[count - 1] & (leading - 1)) | leading;
        words[0] |= 1;
        mpz_import(integer, count, -1, sizeof(*words), 0, 0, words);
        mpfr_set_z_2exp(coordinate, integer, exponents[sample % 4] - (int)width + 1, MPFR_RNDN);
        if (sample & 1)
            mpfr_neg(coordinate, coordinate, MPFR_RNDN);
        mpfr_get_q(real, coordinate);
        number2_t source = test_num2_from_mpfr(coordinate);
        require(num2_is_valid(source));
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            current_case = 50000 + 4 * sample + mode;
            require(!fesetround(modes[mode]));
            compare(source, real, imaginary);
            require(fegetround() == modes[mode]);
        }
        num2_destroy(&source);
    }
    require(!fesetround(saved));
    mpq_clears(real, imaginary, (mpq_ptr)0);
    mpfr_clear(coordinate);
    mpz_clear(integer);
}

static void inverse_midpoint_cases(void)
{
    mpfr_t normaliser, target, captured;
    mpfr_inits2(current_precision + 128, normaliser, target, (mpfr_ptr)0);
    mpfr_init2(captured, current_precision);
    mpfr_const_pi(normaliser, MPFR_RNDN);
    mpfr_mul_2ui(normaliser, normaliser, 1, MPFR_RNDN);
    mpfr_log(normaliser, normaliser, MPFR_RNDN);
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    current_operation = 3;
    for (int power = -2; power <= 2; ++power) {
        mpfr_set_ui_2exp(target, 1, 2 * power, MPFR_RNDN);
        mpfr_add(target, target, normaliser, MPFR_RNDN);
        mpfr_div_2ui(target, target, 1, MPFR_RNDN);
        mpfr_neg(target, target, MPFR_RNDN);
        for (int neighbour = -1; neighbour <= 1; ++neighbour) {
            current_case = 800 + 3 * (power + 2) + neighbour + 1;
            mpfr_set(captured, target, MPFR_RNDN);
            if (neighbour < 0)
                mpfr_nextbelow(captured);
            else if (neighbour > 0)
                mpfr_nextabove(captured);
            mpfr_get_q(real, captured);
            number2_t source = test_num2_from_mpfr(captured);
            require(num2_is_valid(source));
            compare(source, real, imaginary);
            num2_destroy(&source);
        }
    }
    mpq_clears(real, imaginary, (mpq_ptr)0);
    mpfr_clears(normaliser, target, captured, (mpfr_ptr)0);
}

/* Exercise the bounded two-word input contract directly, including more source bits than the requested answer. */
static void inverse_radicand_cases(void)
{
    static const size_t precisions[] = {65, 106};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    uint64_t state = UINT64_C(0x375be8a29d4160cf);
    size_t accepted = 0, declined = 0;
    mpz_t integer;
    mpz_init(integer);
    mpfr_t normaliser[2], work[2], expected[2], actual;
    mpfr_init2(actual, 106);
    for (unsigned i = 0; i < 2; ++i) {
        mpfr_init2(normaliser[i], 512 + 256 * i);
        mpfr_init2(work[i], 512 + 256 * i);
        mpfr_init2(expected[i], 106);
        mpfr_const_pi(normaliser[i], MPFR_RNDN);
        mpfr_mul_2ui(normaliser[i], normaliser[i], 1, MPFR_RNDN);
        mpfr_log(normaliser[i], normaliser[i], MPFR_RNDN);
    }
    current_operation = 3;
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        mpfr_set_prec(actual, current_precision);
        mpfr_set_prec(expected[0], current_precision);
        mpfr_set_prec(expected[1], current_precision);
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]));
            for (unsigned sample = 0; sample < 8192; ++sample) {
                current_case = 1000 + sample;
                uint64_t words[2];
                for (unsigned i = 0; i < 2; ++i) {
                    state ^= state << 13;
                    state ^= state >> 7;
                    state ^= state << 17;
                    words[i] = state;
                }
                words[1] &= (UINT64_C(1) << 59) - 1;
                if (words[1] < (UINT64_C(7) << 53))
                    words[1] += UINT64_C(7) << 53;
                unsigned dropped = sample % 3 * 16;
                int64_t scale = -120 + (int64_t)dropped;
                if (dropped) {
                    words[0] = (words[0] >> dropped) | (words[1] << (64 - dropped));
                    words[1] >>= dropped;
                }
                size_t count = 2;
                if (sample % 4 == 3) {
                    words[0] = (words[0] & ((UINT64_C(1) << 53) - 1)) | (UINT64_C(1) << 50);
                    words[1] = 0;
                    scale = -50;
                    count = 1;
                }
                words[0] |= 1;
                uint64_t saved[2] = {words[0], words[1]};
                numf_view_t source = {.words = words, .count = count, .scale = scale,
                                      .negative = true, .precision = 128};
                numf_t *answer = NULL;
                int status = numf_normal_logpdfinv_short(&source, current_precision, &answer);
                require(status >= 0 && fegetround() == modes[mode]);
                require(words[0] == saved[0] && words[1] == saved[1]);
                if (!status) {
                    require(answer == NULL);
                    ++declined;
                    continue;
                }
                ++accepted;
                mpz_import(integer, count, -1, sizeof(*words), 0, 0, words);
                for (unsigned i = 0; i < 2; ++i) {
                    mpfr_set_z_2exp(work[i], integer, scale + 1, MPFR_RNDN);
                    mpfr_sub(work[i], work[i], normaliser[i], MPFR_RNDN);
                    mpfr_sqrt(work[i], work[i], MPFR_RNDN);
                    mpfr_set(expected[i], work[i], MPFR_RNDN);
                }
                require(mpfr_equal_p(expected[0], expected[1]));
                numf_view_t value;
                require(numf_borrow(answer, &value) && !value.negative && value.precision == current_precision);
                mpz_import(integer, value.count, -1, sizeof(*value.words), 0, 0, value.words);
                mpfr_set_z_2exp(actual, integer, value.scale, MPFR_RNDN);
                require(mpfr_equal_p(actual, expected[0]));
                numf_free(answer);
            }
        }
    }
    require(accepted > 60000 && declined > 0);
    require(!fesetround(saved_mode));
    for (unsigned i = 0; i < 2; ++i) {
        mpfr_clear(normaliser[i]);
        mpfr_clear(work[i]);
        mpfr_clear(expected[i]);
    }
    mpfr_clear(actual);
    mpz_clear(integer);
    printf("PASS inverse normal radicands: %zu accepted, %zu declined; all host rounding modes\n", accepted, declined);
}

/* Retained constant prefixes and exact source squares share a grid after cache growth and narrowing. */
static void quadratic_grid_cases(void)
{
    static const size_t precisions[] = {128, 256, 512, 4096, 129, 255, 257, 511};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    uint64_t state = UINT64_C(0x9e3c7b14568a2fd1);
    size_t accepted = 0;
    mpz_t integer;
    mpz_init(integer);
    current_operation = 1;
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        mpfr_t normaliser[2], work[2], expected[2], actual;
        mpfr_init2(actual, current_precision);
        for (unsigned i = 0; i < 2; ++i) {
            mpfr_init2(normaliser[i], current_precision + 256 + 256 * i);
            mpfr_init2(work[i], current_precision + 256 + 256 * i);
            mpfr_init2(expected[i], current_precision);
            mpfr_const_pi(normaliser[i], MPFR_RNDN);
            mpfr_mul_2ui(normaliser[i], normaliser[i], 1, MPFR_RNDN);
            mpfr_log(normaliser[i], normaliser[i], MPFR_RNDN);
        }
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]));
            for (unsigned sample = 0; sample < 256; ++sample) {
                current_case = 10000 + sample;
                size_t bits = current_precision + sample % 17, count = (bits + 63) / 64;
                uint64_t words[65], saved[65];
                for (size_t i = 0; i < count; ++i) {
                    state ^= state << 13;
                    state ^= state >> 7;
                    state ^= state << 17;
                    words[i] = state;
                }
                unsigned high = (unsigned)((bits - 1) % 64 + 1);
                words[count - 1] &= UINT64_MAX >> (64 - high);
                words[count - 1] |= UINT64_C(1) << (high - 1);
                words[0] |= 1;
                memcpy(saved, words, count * sizeof(*words));
                int64_t scale = 2 - (int64_t)bits - (int64_t)(sample % 9);
                numf_view_t source = {.words = words, .count = count, .scale = scale,
                                      .negative = sample % 2 != 0, .precision = bits};
                numf_t *answer = NULL;
                int status = numf_normal_logpdf_dyadic(&source, current_precision, &answer);
                require(status >= 0 && fegetround() == modes[mode]);
                require(!memcmp(saved, words, count * sizeof(*words)));
                if (!status) {
                    require(answer == NULL);
                    continue;
                }
                ++accepted;
                mpz_import(integer, count, -1, sizeof(*words), 0, 0, words);
                for (unsigned i = 0; i < 2; ++i) {
                    mpfr_set_z_2exp(work[i], integer, scale, MPFR_RNDN);
                    mpfr_sqr(work[i], work[i], MPFR_RNDN);
                    mpfr_add(work[i], work[i], normaliser[i], MPFR_RNDN);
                    mpfr_div_2ui(work[i], work[i], 1, MPFR_RNDN);
                    mpfr_neg(work[i], work[i], MPFR_RNDN);
                    mpfr_set(expected[i], work[i], MPFR_RNDN);
                }
                require(mpfr_equal_p(expected[0], expected[1]));
                numf_view_t value;
                require(numf_borrow(answer, &value) && value.negative && value.precision == current_precision);
                mpz_import(integer, value.count, -1, sizeof(*value.words), 0, 0, value.words);
                mpfr_set_z_2exp(actual, integer, value.scale, MPFR_RNDN);
                mpfr_neg(actual, actual, MPFR_RNDN);
                require(mpfr_equal_p(actual, expected[0]));
                numf_free(answer);
            }
        }
        for (unsigned i = 0; i < 2; ++i) {
            mpfr_clear(normaliser[i]);
            mpfr_clear(work[i]);
            mpfr_clear(expected[i]);
        }
        mpfr_clear(actual);
    }
    require(accepted > 8000);
    require(!fesetround(saved_mode));
    mpz_clear(integer);
    printf("PASS quadratic grids: %zu accepted; cache narrowing and all host rounding modes\n", accepted);
}

#if defined(MARS_NUMBER2_MEMORY_TEST)
static int cold_case(const char *selection)
{
    char *end = NULL;
    errno = 0;
    size_t failure = (size_t)strtoull(selection, &end, 10);
    if (errno || !*selection || !end || *end)
        return 2;
    const char *precision = getenv("NUMBER2_TEST_GAUSSIAN_COLD_PRECISION");
    current_precision = precision ? (size_t)strtoull(precision, NULL, 10) : 53;
    bool cartesian = getenv("NUMBER2_TEST_GAUSSIAN_COLD_COMPLEX") != NULL;
    if (current_precision != 53 && current_precision != 106)
        return 2;
    current_operation = getenv("NUMBER2_TEST_GAUSSIAN_COLD_INVERSE") ? 3 :
                        getenv("NUMBER2_TEST_GAUSSIAN_COLD_PDF_INVERSE") ? 2 :
                        getenv("NUMBER2_TEST_GAUSSIAN_COLD_DENSITY") ? 0 : 1;
    current_case = 900;
    require(!num2_set_default_prec_bits(current_precision));
    number2_t source = num2_create_from_double(current_operation == 3 ? -2 : 1.25);
    require(num2_is_valid(source));
    if (cartesian) {
        number2_t imaginary = num2_create_from_double(-.75);
        number2_t complete = num2_create_from_parts(source, imaginary);
        num2_destroy(&source);
        num2_destroy(&imaginary);
        source = complete;
        require(num2_is_valid(source));
    }
    allocation_requests = 0;
    fail_at = failure;
    errno = 0;
    number2_t result = functions[current_operation](source);
    int reported = errno;
    size_t requests = allocation_requests;
    fail_at = SIZE_MAX;
    require(requests > failure ? !num2_is_valid(result) && reported == ENOMEM : num2_is_valid(result));
    num2_destroy(&result);
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    mpq_set_si(real, current_operation == 3 ? -2 : 5, current_operation == 3 ? 1 : 4);
    if (cartesian)
        mpq_set_si(imaginary, -3, 4);
    compare(source, real, imaginary);
    mpq_clears(real, imaginary, (mpq_ptr)0);
    num2_destroy(&source);
    mpfr_free_cache();
    printf("PASS Gaussian cold p=%zu complex=%u operation=%u failure=%zu requests=%zu\n",
           current_precision, cartesian, current_operation, failure, requests);
    return 0;
}
#endif

int main(void)
{
#if defined(MARS_NUMBER2_MEMORY_TEST)
    const char *cold = getenv("NUMBER2_TEST_GAUSSIAN_COLD");
    if (cold)
        return cold_case(cold);
#endif
    size_t saved = num2_get_default_prec_bits();
    const char *precision_choice = getenv("NUMBER2_TEST_GAUSSIAN_PRECISION");
    bool endpoints_only = getenv("NUMBER2_TEST_GAUSSIAN_ENDPOINTS") != NULL;
    const size_t precisions[] = {1, 7, 53, 65, 106, 107, 127, 128, 255, 256, 511, 512, 1024, 4096, 6656};
    size_t executed = 0;
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        if (precision_choice && strtoul(precision_choice, NULL, 10) != current_precision)
            continue;
        ++executed;
        require(!num2_set_default_prec_bits(current_precision));
        if (endpoints_only) {
            endpoint_cases();
            printf("PASS Gaussian isolated endpoints precision=%zu\n", current_precision);
            continue;
        }
        ordinary_cases();
        endpoint_cases();
        if (current_precision >= 53 && current_precision <= 256)
            range_cases();
        if (current_precision >= 106)
            sparse_density_cases();
        if (current_precision >= 53 && current_precision <= 512)
            inverse_midpoint_cases();
        if (current_precision >= 53) {
            cartesian_quadratic_cases();
            cartesian_density_cases();
            cartesian_inverse_cases();
        }
        if (current_precision == 53) {
            rounding_mode_cases();
            short_quadratic_cases();
            native_density_grid_cases();
        }
        printf("PASS Gaussian precision=%zu\n", current_precision);
        fflush(stdout);
    }
    require(executed != 0);
#if defined(MARS_NUMBER2_MEMORY_TEST)
    allocation_cases();
#endif
    if (!precision_choice && !endpoints_only) {
        inverse_radicand_cases();
        quadratic_grid_cases();
    }
    require(!num2_set_default_prec_bits(saved));
    mpfr_free_cache();
    printf("PASS Gaussian family: %zu assertions\n", assertions);
    return 0;
}
