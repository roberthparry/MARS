/**
 * @file test_roots.c
 * @brief Public principal-root domains, exact rational midpoint witnesses and independently wider references.
 *
 * Positive real roots are compared with two wider MPFR evaluations. Exact powered halfways use an
 * independent integer construction instead, so an initially rounded rational cannot decide a tie.
 * Complex continuations use independently wider logarithmic MPC references. Borrowed inputs, precision,
 * default policy, host rounding modes, local scopes and partial-allocation failures remain explicit
 * executable fixtures. External numerical libraries are reference engines only.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>

#include "number-t.h"
#include "test_numeric_reference.h"

static size_t assertions, current_precision, allocation_requests, failure_at = SIZE_MAX;
static unsigned long current_degree;
static const char *context;
void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__real_realloc(void *value, size_t bytes);

static bool fail_allocation(void)
{
    if (allocation_requests++ != failure_at)
        return false;
    errno = ENOMEM;
    return true;
}

void *__wrap_malloc(size_t bytes)
{
    return fail_allocation() ? NULL : __real_malloc(bytes);
}

void *__wrap_calloc(size_t count, size_t bytes)
{
    return fail_allocation() ? NULL : __real_calloc(count, bytes);
}

void *__wrap_realloc(void *value, size_t bytes)
{
    return fail_allocation() ? NULL : __real_realloc(value, bytes);
}

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL principal root: %s p=%zu degree=%lu assertion=%zu errno=%d\n",
                context, current_precision, current_degree, assertions, errno);
        abort();
    }
}

static void equal_real(number_t value, mpfr_srcptr expected)
{
    require(num_is_valid(value) && num_is_real(value));
    number_t part = num_real_part(value);
    mpfr_t actual;
    mpfr_init2(actual, current_precision);
    mpq_t exact;
    mpq_init(exact);
    require(num_is_valid(part) && test_num_to_q(part, exact));
    mpfr_set_q(actual, exact, MPFR_RNDN);
    if (!mpfr_equal_p(actual, expected))
        mpfr_fprintf(stderr, "actual=%Rg expected=%Rg\n", actual, expected);
    require(mpfr_equal_p(actual, expected));
    require(num_get_effective_prec_bits(value) == current_precision);
    num_destroy(&part);
    mpq_clear(exact);
    mpfr_clear(actual);
}

static void positive_reference(mpfr_ptr result, mpq_srcptr source, bool pi, size_t extra)
{
    mpfr_t input, root;
    mpfr_inits2(current_precision + extra, input, root, (mpfr_ptr)0);
    if (pi)
        mpfr_const_pi(input, MPFR_RNDN);
    else
        mpfr_set_q(input, source, MPFR_RNDN);
    mpfr_rootn_ui(root, input, current_degree, MPFR_RNDN);
    mpfr_set(result, root, MPFR_RNDN);
    mpfr_clears(input, root, (mpfr_ptr)0);
}

static void positive_cases(void)
{
    context = "exact fractions, captured dyadics and growing named constants";
    static const size_t precisions[] = {1, 7, 53, 64, 106, 128, 256, 1024, 4096};
    static const unsigned long degrees[] = {2, 3, 4, 5, 7, 16, 31, 100, 101, INT_MAX};
    static const long values[][2] = {{0, 1}, {1, 1}, {1, 8}, {17, 43}, {81, 16}, {531441, 1}, {17, 8}};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        require(!num_set_default_prec_bits(current_precision));
        mpq_t source;
        mpq_init(source);
        mpfr_t captured, expected, confirm;
        mpfr_inits2(current_precision, captured, expected, confirm, (mpfr_ptr)0);
        for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
            current_degree = degrees[d];
            number_t order = num_create_from_long((long)current_degree);
            for (size_t i = 0; i <= sizeof(values) / sizeof(*values); ++i) {
                bool pi = i == sizeof(values) / sizeof(*values);
                for (unsigned floating = 0; floating < (pi ? 1u : 2u); ++floating) {
                    if (!pi)
                        mpq_set_si(source, values[i][0], values[i][1]);
                    if (floating) {
                        mpfr_set_q(captured, source, MPFR_RNDN);
                        mpfr_get_q(source, captured);
                    }
                    number_t value = pi ? num_pi() : floating ? test_num_from_mpfr(captured) : test_num_from_q(source);
                    number_t before = num_clone(value);
                    positive_reference(expected, source, pi, 256);
                    positive_reference(confirm, source, pi, 512);
                    require(mpfr_equal_p(expected, confirm));
                    number_t result = num_root(value, order);
                    equal_real(result, expected);
                    require(num_eq(before, value) && num_get_default_prec_bits() == current_precision);
                    num_destroy(&result);
                    num_destroy(&before);
                    num_destroy(&value);
                }
            }
            num_destroy(&order);
        }
        mpfr_clears(captured, expected, confirm, (mpfr_ptr)0);
        mpq_clear(source);
    }
}

/* These exact powered halfways and their rational neighbours never pass through an approximate root reference. */
static void halfway_cases(void)
{
    context = "independent exact rational powers at rounding halfways and immediate numerator neighbours";
    static const size_t precisions[] = {1, 7, 53, 106, 256, 1024};
    static const unsigned long degrees[] = {3, 4, 5, 7, 16, 31, 100};
    mpz_t lower, midpoint, power, numerator, denominator, rounded;
    mpz_inits(lower, midpoint, power, numerator, denominator, rounded, (mpz_ptr)0);
    mpq_t source;
    mpq_init(source);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        const char *selected = getenv("NUMBER_TEST_ROOT_PRECISION");
        if (selected && current_precision != strtoul(selected, NULL, 10))
            continue;
        require(!num_set_default_prec_bits(current_precision));
        mpfr_t expected;
        mpfr_init2(expected, current_precision);
        for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
            current_degree = degrees[d];
            const char *degree = getenv("NUMBER_TEST_ROOT_DEGREE");
            if (degree && current_degree != strtoul(degree, NULL, 10))
                continue;
            number_t order = num_create_from_long((long)current_degree);
            for (unsigned parity = 0; parity < 2; ++parity) {
                mpz_set_ui(lower, 1);
                mpz_mul_2exp(lower, lower, current_precision - 1);
                if (current_precision > 1)
                    mpz_add_ui(lower, lower, parity);
                mpz_mul_2exp(midpoint, lower, 1);
                mpz_add_ui(midpoint, midpoint, 1);
                mpz_pow_ui(power, midpoint, current_degree);
                mpz_set_ui(denominator, 1);
                mpz_mul_2exp(denominator, denominator, current_degree * current_precision);
                for (int offset = -1; offset <= 1; ++offset) {
                    mpz_set(numerator, power);
                    if (offset < 0)
                        mpz_sub_ui(numerator, numerator, 1);
                    else if (offset > 0)
                        mpz_add_ui(numerator, numerator, 1);
                    mpq_set_num(source, numerator);
                    mpq_set_den(source, denominator);
                    mpq_canonicalize(source);
                    mpz_set(rounded, lower);
                    if (offset > 0 || (!offset && mpz_odd_p(lower)))
                        mpz_add_ui(rounded, rounded, 1);
                    mpfr_set_z_2exp(expected, rounded, 1 - (mpfr_exp_t)current_precision, MPFR_RNDN);
                    number_t value = test_num_from_q(source), result = num_root(value, order);
                    equal_real(result, expected);
                    num_destroy(&result);
                    number_t axis = num_create_from_parts(value, NUM_ZERO);
                    result = num_root(axis, order);
                    equal_real(result, expected);
                    num_destroy(&result);
                    num_destroy(&axis);
                    if (current_degree == 3) {
                        result = num_cubrt(value);
                        equal_real(result, expected);
                        num_destroy(&result);
                    }
                    num_destroy(&value);
                }
            }
            num_destroy(&order);
        }
        mpfr_clear(expected);
    }
    mpq_clear(source);
    mpz_clears(lower, midpoint, power, numerator, denominator, rounded, (mpz_ptr)0);
}

static uint64_t next_word(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

/* Every order and limb boundary receives varied significands; the seed and final rounding have separate references. */
static void refinement_cases(void)
{
    context = "varied exact ratios and captured dyadics across root orders, binades and precision boundaries";
    static const size_t precisions[] = {7, 31, 65, 95, 106, 129, 191, 256, 513, 1024, 4096};
    uint64_t state = UINT64_C(0x8516904e71f2d3b7);
    mpq_t source;
    mpq_init(source);
    mpz_t numerator, denominator;
    mpz_inits(numerator, denominator, (mpz_ptr)0);
    for (size_t sample = 0; sample < 1200; ++sample) {
        current_precision = precisions[sample % (sizeof(precisions) / sizeof(*precisions))];
        current_degree = 4 + sample % 97;
        require(!num_set_default_prec_bits(current_precision));
        uint64_t words[4];
        for (unsigned i = 0; i < 4; ++i)
            words[i] = next_word(&state);
        words[3] |= 1;
        mpz_import(numerator, 4, -1, sizeof(*words), 0, 0, words);
        words[1] |= 1;
        mpz_import(denominator, 2, -1, sizeof(*words), 0, 0, words);
        mpq_set_num(source, numerator);
        mpq_set_den(source, denominator);
        mpq_canonicalize(source);
        long scale = (long)(next_word(&state) % 1025) - 512;
        if (scale < 0)
            mpq_div_2exp(source, source, (unsigned long)-scale);
        else
            mpq_mul_2exp(source, source, (unsigned long)scale);
        mpfr_t captured, expected, confirm;
        mpfr_inits2(current_precision, captured, expected, confirm, (mpfr_ptr)0);
        bool floating = sample % 3 == 0;
        if (floating) {
            mpfr_set_q(captured, source, MPFR_RNDN);
            mpfr_get_q(source, captured);
        }
        number_t value = floating ? test_num_from_mpfr(captured) : test_num_from_q(source);
        number_t order = num_create_from_long((long)current_degree), before = num_clone(value);
        positive_reference(expected, source, false, 256);
        positive_reference(confirm, source, false, 512);
        require(mpfr_equal_p(expected, confirm));
        number_t result = num_root(value, order);
        equal_real(result, expected);
        require(num_eq(before, value) && num_get_default_prec_bits() == current_precision);
        num_destroy(&result);
        num_destroy(&before);
        num_destroy(&order);
        num_destroy(&value);
        mpfr_clears(captured, expected, confirm, (mpfr_ptr)0);
    }
    mpz_clears(numerator, denominator, (mpz_ptr)0);
    mpq_clear(source);
}

static void domain_cases(void)
{
    context = "integer-root indices accept equivalent storage; zero and non-finite orders remain invalid";
    current_precision = 106;
    current_degree = 4;
    require(!num_set_default_prec_bits(current_precision));
    number_t value = num_create_from_long(16), four = num_create_from_double(4);
    number_t real_order = num_create_from_parts(four, NUM_ZERO);
    number_t answer = num_root(value, real_order);
    mpfr_t expected;
    mpfr_init2(expected, current_precision);
    mpfr_set_ui(expected, 2, MPFR_RNDN);
    equal_real(answer, expected);
    number_t limit = num_create_from_long(INT_MAX), outside = num_add_long(limit, 1), cleared = {0};
    num_destroy(&limit);
    number_t bad[] = {NUM_ZERO, NUM_NAN, NUM_INF, cleared};
    for (size_t i = 0; i < sizeof(bad) / sizeof(*bad); ++i) {
        errno = 0;
        number_t result = num_root(value, bad[i]);
        require(!num_is_valid(result) && errno == EDOM);
        num_destroy(&result);
        num_destroy(bad + i);
    }
    number_t general_orders[] = {num_create_from_long(-3), NUM_ONE, num_create_from_frac(3, 2),
                                  NUM_I, NUM_PI, outside};
    for (size_t i = 0; i < sizeof(general_orders) / sizeof(*general_orders); ++i) {
        number_t general = num_root(value, general_orders[i]);
        require(num_is_valid(general) && num_is_finite(general));
        num_destroy(&general);
        num_destroy(general_orders + i);
    }
    errno = 0;
    number_t invalid = num_root((number_t){0}, four);
    require(!num_is_valid(invalid) && errno == EINVAL);
    num_destroy(&invalid);
    num_destroy(&answer);
    num_destroy(&real_order);
    num_destroy(&four);
    num_destroy(&value);
    mpfr_clear(expected);
}

static void complex_reference(mpc_ptr output, long real, long imaginary, size_t extra)
{
    mpc_t value;
    mpc_init2(value, current_precision + extra);
    mpc_set_si_si(value, real, imaginary, MPC_RNDNN);
    if (real || imaginary) {
        mpc_log(value, value, MPC_RNDNN);
        mpc_div_ui(value, value, current_degree, MPC_RNDNN);
        mpc_exp(value, value, MPC_RNDNN);
    }
    mpc_set(output, value, MPC_RNDNN);
    mpc_clear(value);
}

static void complex_cases(void)
{
    context = "principal negative-real and Cartesian branches agree with independently wider complex references";
    static const size_t precisions[] = {7, 53, 106, 256, 1024};
    static const unsigned long degrees[] = {4, 5, 7, 16, 101};
    static const long coordinates[][2] = {{-16, 0}, {0, 1}, {1, 2}, {-3, -4}, {-1, 0}, {0, 0}};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        const char *selected = getenv("NUMBER_TEST_ROOT_PRECISION");
        if (selected && current_precision != strtoul(selected, NULL, 10))
            continue;
        require(!num_set_default_prec_bits(current_precision));
        mpc_t expected, confirm;
        mpc_init2(expected, current_precision);
        mpc_init2(confirm, current_precision);
        for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
            current_degree = degrees[d];
            const char *degree = getenv("NUMBER_TEST_ROOT_DEGREE");
            if (degree && current_degree != strtoul(degree, NULL, 10))
                continue;
            number_t order = num_create_from_long((long)current_degree);
            for (size_t i = 0; i < sizeof(coordinates) / sizeof(*coordinates); ++i) {
                complex_reference(expected, coordinates[i][0], coordinates[i][1], 256);
                complex_reference(confirm, coordinates[i][0], coordinates[i][1], 512);
                require(mpfr_equal_p(mpc_realref(expected), mpc_realref(confirm)) &&
                        mpfr_equal_p(mpc_imagref(expected), mpc_imagref(confirm)));
                number_t real = num_create_from_long(coordinates[i][0]);
                number_t imaginary = num_create_from_long(coordinates[i][1]);
                number_t value = num_create_from_parts(real, imaginary), before = num_clone(value);
                number_t result = num_root(value, order);
                require(num_is_valid(result));
                if (selected) {
                    char *text = num_to_c_string(result);
                    fprintf(stderr, "root(%ld%+ldi,%lu)=%s\n", coordinates[i][0], coordinates[i][1],
                            current_degree, text ? text : "NULL");
                    free(text);
                }
                number_t components[] = {num_real_part(result), num_imag_part(result)};
                equal_real(components[0], mpc_realref(expected));
                equal_real(components[1], mpc_imagref(expected));
                require(num_eq(before, value));
                num_destroy(components);
                num_destroy(components + 1);
                num_destroy(&result);
                num_destroy(&before);
                num_destroy(&value);
                num_destroy(&real);
                num_destroy(&imaginary);
            }
            num_destroy(&order);
        }
        mpc_clear(expected);
        mpc_clear(confirm);
    }
}

/* A zero imaginary coordinate retains its branch side, including exact rational root midpoints above. */
static void axis_cases(void)
{
    context = "positive real axes and both signed-zero sides of the negative-real principal branch";
    static const size_t precisions[] = {7, 106, 256};
    static const unsigned long degrees[] = {3, 4, 7, 31, 100};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        current_precision = precisions[p];
        require(!num_set_default_prec_bits(current_precision));
        for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
            current_degree = degrees[d];
            number_t order = num_create_from_long((long)current_degree);
            for (unsigned real_sign = 0; real_sign < 2; ++real_sign) {
                for (unsigned side = 0; side < 2; ++side) {
                    number_t real = num_create_from_long(real_sign ? -16 : 16);
                    number_t zero = num_create_from_double(side ? -0.0 : 0.0);
                    /* Capturing a double preserves its 53 bits; select this fixture's smaller or wider precision. */
                    require(!num_set_prec_bits(&zero, current_precision));
                    number_t input = num_create_from_parts(real, zero), result = num_root(input, order);
                    mpc_t expected, confirm;
                    mpc_init2(expected, current_precision);
                    mpc_init2(confirm, current_precision);
                    for (unsigned check = 0; check < 2; ++check) {
                        mpc_t wide;
                        mpc_init2(wide, current_precision + 256 * (check + 1));
                        mpfr_set_si(mpc_realref(wide), real_sign ? -16 : 16, MPFR_RNDN);
                        mpfr_set_zero(mpc_imagref(wide), side ? -1 : 1);
                        mpc_log(wide, wide, MPC_RNDNN);
                        mpc_div_ui(wide, wide, current_degree, MPC_RNDNN);
                        mpc_exp(wide, wide, MPC_RNDNN);
                        mpc_set(check ? confirm : expected, wide, MPC_RNDNN);
                        mpc_clear(wide);
                    }
                    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(confirm)) &&
                            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(confirm)));
                    number_t parts[] = {num_real_part(result), num_imag_part(result)};
                    equal_real(parts[0], mpc_realref(expected));
                    equal_real(parts[1], mpc_imagref(expected));
                    require(real_sign || (bool)signbit(num_to_double(parts[1])) == (bool)side);
                    num_destroy(parts);
                    num_destroy(parts + 1);
                    num_destroy(&result);
                    num_destroy(&input);
                    num_destroy(&real);
                    num_destroy(&zero);
                    mpc_clear(expected);
                    mpc_clear(confirm);
                }
            }
            num_destroy(&order);
        }
    }
}

static void controls_group(size_t precision, unsigned long degree)
{
    context = "native root rounding is independent of the host mode and escaping results retain one owner";
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    current_precision = precision;
    current_degree = degree;
    require(!num_set_default_prec_bits(current_precision));
    int previous = fegetround();
    mpfr_t source, expected;
    mpfr_inits2(current_precision, source, expected, (mpfr_ptr)0);
    mpfr_set_d(source, 1.375, MPFR_RNDN);
    mpfr_rootn_ui(expected, source, current_degree, MPFR_RNDN);
    number_t value = test_num_from_mpfr(source), order = num_create_from_long((long)current_degree);
    for (size_t i = 0; i < sizeof(modes) / sizeof(*modes); ++i) {
        require(!fesetround(modes[i]));
        number_t result = num_root(value, order);
        equal_real(result, expected);
        require(fegetround() == modes[i]);
        num_destroy(&result);
    }
    require(!fesetround(previous));
    number_t kept = {0};
    {
        NUM_SCOPE(scope);
        require(scope != NULL);
        number_t input = num_clone(value), result = num_root(input, order);
        require(num_is_valid(result));
        kept = num_scope_detach(result);
        num_destroy(&input);
    }
    equal_real(kept, expected);
    num_destroy(&kept);
    num_destroy(&order);
    num_destroy(&value);
    mpfr_clears(source, expected, (mpfr_ptr)0);
}

static void controls_and_scopes(void)
{
    controls_group(106, 7);
    controls_group(256, 4);
    controls_group(256, 31);
    controls_group(1024, 31);
    controls_group(512, 7);
    controls_group(8192, 3);
}

static void allocation_group(size_t precision, unsigned long degree, bool complex)
{
    const char *selected_precision = getenv("NUMBER_TEST_ROOT_PRECISION");
    const char *selected_degree = getenv("NUMBER_TEST_ROOT_DEGREE");
    if ((selected_precision && precision != strtoul(selected_precision, NULL, 10)) ||
        (selected_degree && degree != strtoul(selected_degree, NULL, 10)))
        return;
    context = "each owning root allocation may fail without changing borrowed operands or default precision";
    current_precision = precision;
    current_degree = degree;
    require(!num_set_default_prec_bits(current_precision));
    number_t inputs[4];
    inputs[0] = num_create_from_double(1.375);
    require(!num_set_prec_bits(inputs, current_precision));
    inputs[1] = num_create_from_frac(17, 43);
    inputs[2] = num_create_from_parts(NUM_ONE, NUM_ONE);
    inputs[3] = num_create_from_parts(inputs[1], NUM_ZERO);
    size_t cases = complex ? sizeof(inputs) / sizeof(*inputs) : 2;
    number_t order = num_create_from_long((long)current_degree);
    for (size_t i = 0; i < cases; ++i) {
        number_t before = num_clone(inputs[i]), warm = num_root(inputs[i], order);
        require(num_is_valid(before) && num_is_valid(warm));
        num_destroy(&warm);
        allocation_requests = 0;
        number_t complete = num_root(inputs[i], order);
        size_t requests = allocation_requests;
        /* Compact results may need no allocation; inject failure at every allocation that actually occurs. */
        require(num_is_valid(complete));
        require(num_eq(inputs[i], before) && num_get_default_prec_bits() == current_precision);
        for (size_t failure = 0; failure < requests; ++failure) {
            allocation_requests = 0;
            failure_at = failure;
            errno = 0;
            number_t result = num_root(inputs[i], order);
            int error = errno;
            failure_at = SIZE_MAX;
            require(!num_is_valid(result) && error == ENOMEM);
            require(num_eq(inputs[i], before) && num_get_default_prec_bits() == current_precision);
            num_destroy(&result);
        }
        num_destroy(&complete);
        num_destroy(&before);
        num_destroy(inputs + i);
    }
    for (size_t i = cases; i < sizeof(inputs) / sizeof(*inputs); ++i)
        num_destroy(inputs + i);
    num_destroy(&order);
}

static void allocation_cases(void)
{
    allocation_group(106, 3, true);
    allocation_group(106, 5, true);
    allocation_group(256, 4, true);
    allocation_group(256, 5, true);
    allocation_group(1024, 7, true);
    allocation_group(256, 31, true);
    allocation_group(1024, 31, true);
    allocation_group(8192, 3, false);
}

int main(void)
{
    size_t precision = num_get_default_prec_bits();
    int rounding = fegetround();
    bool isolated = getenv("NUMBER_TEST_ROOT_COMPLEX") != NULL;
    bool halfway = getenv("NUMBER_TEST_ROOT_HALFWAY") != NULL;
    bool allocation = getenv("NUMBER_TEST_ROOT_ALLOCATION") != NULL;
    bool axis = getenv("NUMBER_TEST_ROOT_AXIS") != NULL;
    if (axis) {
        axis_cases();
    } else if (allocation) {
        allocation_cases();
    } else if (halfway) {
        halfway_cases();
    } else if (!isolated) {
        positive_cases();
        halfway_cases();
        refinement_cases();
        domain_cases();
    }
    if (!halfway && !allocation && !axis)
        complex_cases();
    if (!isolated && !halfway && !allocation && !axis) {
        axis_cases();
        controls_and_scopes();
        allocation_cases();
    }
    require(!num_set_default_prec_bits(precision) && rounding == fegetround());
    printf("PASS public principal roots: %zu assertions\n", assertions);
    return 0;
}
