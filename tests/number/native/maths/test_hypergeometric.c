/**
 * @file test_hypergeometric.c
 * @brief Database-backed hypergeometric accuracy, exactness, precision and owning-lifetime checks.
 *
 * Persistent original parameters exercise independent MPC identities and defining-series references.
 * Exact and stored fixtures run under all four host modes. Stateful invalid domains, named parameters,
 * mismatched precision and tiny finite-polynomial cancellation remain explicit C fixtures. No test
 * creates a database, changes a timing baseline or invokes a memory-analysis tool.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "hypergeometric_reference.h"

static size_t assertions, precision;
static unsigned selected;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL hypergeometric p=%zu case=%u assertion=%zu errno=%d: %s\n",
                precision, selected, assertions, errno, message);
        abort();
    }
}

static void check(unsigned id, bool stored)
{
    selected = id;
    int saved_mode = fegetround();
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "select host mode");
        num2_scope_t *scope = num2_scope_enter();
        require(scope != NULL, "enter operand scope");
        test_pfq_fixture_t fixture = {0};
        require(test_pfq_fixture_load(id, stored, precision, &fixture), "read persistent fixture");
        mpc_t expected, confirmed, actual;
        mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
        require(test_pfq_reference(&fixture, 192, expected) && test_pfq_reference(&fixture, 320, confirmed) &&
                !mpc_cmp(expected, confirmed), "two independent widened reference answers agree");
        char *before = num2_to_c_string(fixture.argument);
        number2_t result = num2_hypergeometric_pFq(fixture.upper, fixture.upper_count,
                                                   fixture.lower, fixture.lower_count, fixture.argument);
        require(num2_is_valid(result), fixture.name);
        char *after = num2_to_c_string(fixture.argument);
        require(before && after && !strcmp(before, after), "original argument retained exactly");
        free(before); free(after);
        require(num2_get_effective_prec_bits(result) == precision, "widest operand result precision");
        if (num2_is_valid(fixture.expected) && (!stored || precision >= 53)) {
            require(test_pfq_export(fixture.expected, actual) && !mpc_cmp(actual, expected),
                    "SQL exact expected value agrees with independent reference");
            if (id != 15 && !stored)
                require(num2_is_exact(result) && num2_eq(result, fixture.expected),
                        "finite rational or Cartesian polynomial remains exact");
        }
        result = num2_scope_detach(result);
        test_pfq_fixture_clear(&fixture);
        num2_scope_leave(&scope);
        require(test_pfq_export(result, actual), "result outlives operand scope");
        if (mpc_cmp(actual, expected))
            mpfr_fprintf(stderr, "actual=%Ra,%Ra expected=%Ra,%Ra\n", mpc_realref(actual), mpc_imagref(actual),
                         mpc_realref(expected), mpc_imagref(expected));
        require(!mpc_cmp(actual, expected), "independent nearest-even Cartesian coordinates");
        require(fegetround() == modes[mode] && num2_get_default_prec_bits() == precision,
                "host mode and defaults preserved");
        num2_destroy(&result);
        mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    }
    require(!fesetround(saved_mode), "restore original host mode");
}

static void policies(void)
{
    selected = 1000;
    number2_t invalid = {0}, lower = num2_create_from_long(-2), upper = num2_create_from_long(-3);
    number2_t result = num2_hypergeometric_pFq(NULL, 1, NULL, 0, NUM2_ONE);
    require(!num2_is_valid(result) && errno == EINVAL, "missing upper array rejected");
    result = num2_hypergeometric_pFq(NULL, 0, NULL, SIZE_MAX, NUM2_ONE);
    require(!num2_is_valid(result) && errno == EINVAL, "overflowing counts rejected");
    result = num2_hypergeometric_pFq(&invalid, 1, NULL, 0, NUM2_ONE);
    require(!num2_is_valid(result) && errno == EINVAL, "invalid parameter rejected");
    result = num2_hypergeometric_pFq(&upper, 1, &lower, 1, NUM2_ONE);
    require(!num2_is_valid(result) && errno == EDOM, "denominator pole before termination rejected");
    number2_t zero = NUM2_ZERO;
    result = num2_hypergeometric_pFq(NULL, 0, &zero, 1, zero);
    require(!num2_is_valid(result) && errno == EDOM, "joint zero coordinate and denominator pole rejected");
    num2_destroy(&upper); num2_destroy(&lower);

    number2_t named = NUM2_PI;
    result = num2_hypergeometric_pFq(&named, 1, &named, 1, NUM2_QUARTER);
    number2_t expected = num2_exp(NUM2_QUARTER);
    require(num2_is_valid(result) && num2_eq(result, expected), "equal original named parameters cancel");
    num2_destroy(&result); num2_destroy(&expected);

    mpfr_t x;
    mpfr_init2(x, 128);
    mpfr_set_ui(x, 1, MPFR_RNDN);
    mpfr_t epsilon;
    mpfr_init2(epsilon, 128); mpfr_set_ui_2exp(epsilon, 1, -80, MPFR_RNDN);
    mpfr_sub(x, x, epsilon, MPFR_RNDN);
    number2_t point = test_num2_from_mpfr(x), degree = num2_create_from_long(-10);
    result = num2_hypergeometric_pFq(&degree, 1, NULL, 0, point);
    require(num2_is_valid(result) && num2_get_effective_prec_bits(result) >= 128,
            "finite polynomial retains greater stored precision");
    mpfr_set_ui_2exp(x, 1, -800, MPFR_RNDN);
    mpfr_t actual;
    mpfr_init2(actual, 128);
    require(test_num2_real_to_mpfr(result, actual) && !mpfr_cmp(actual, x),
            "tiny finite polynomial is not silently replaced by zero");
    num2_destroy(&point); num2_destroy(&degree); num2_destroy(&result);
    mpfr_clears(x, epsilon, actual, (mpfr_ptr)0);
}

/* The remainder is O(epsilon^2), far below a target ulp of each non-zero first-order
 * imaginary coordinate. A coupled rounded numerator must not erase that coordinate. */
static void tiny_components(void)
{
    selected = 1001;
    unsigned gap = (unsigned)(2 * precision + 256);
    number2_t denominator = num2_shl(NUM2_ONE, gap), epsilon = num2_div(NUM2_ONE, denominator);
    number2_t point = num2_create_from_parts(epsilon, epsilon);
    static const struct { unsigned p, q, lower_n, lower_d, derivative_n, derivative_d; } cases[] = {
        {1, 1, 2, 1, 1, 2},
        {2, 1, 2, 1, 1, 2},
        {0, 1, 1, 2, 2, 1},
        {0, 1, 3, 2, 2, 3},
        {1, 0, 1, 1, 1, 1},
    };
    mpfr_t expected;
    mpfr_init2(expected, precision);
    mpc_t actual;
    mpc_init2(actual, precision);
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        number2_t upper[2] = {i == 4 ? NUM2_I : NUM2_ONE, NUM2_ONE};
        number2_t lower = num2_create_from_frac(cases[i].lower_n, cases[i].lower_d);
        number2_t result = num2_hypergeometric_pFq(upper, cases[i].p, &lower, cases[i].q, point);
        mpfr_set_ui_2exp(expected, cases[i].derivative_n, -(long)gap, MPFR_RNDN);
        mpfr_div_ui(expected, expected, cases[i].derivative_d, MPFR_RNDN);
        require(num2_is_valid(result) && test_pfq_export(result, actual), "tiny-component result");
        require(!mpfr_cmp_ui(mpc_realref(actual), 1) && !mpfr_cmp(mpc_imagref(actual), expected),
                "independent tiny imaginary coordinate survives a unit real coordinate");
        num2_destroy(&lower); num2_destroy(&result);
    }
    mpfr_clear(expected); mpc_clear(actual);
    num2_destroy(&point); num2_destroy(&epsilon); num2_destroy(&denominator);
}

/* A rational parameter arbitrarily close to a terminating integer is not that integer. The
 * independent reference retains its full distance before the binomial power is evaluated. */
static void near_integer_parameter(void)
{
    selected = 1002;
    unsigned gap = (unsigned)(2 * precision + 256);
    number2_t denominator = num2_shl(NUM2_ONE, gap), epsilon = num2_div(NUM2_ONE, denominator);
    number2_t upper = num2_add_long(epsilon, -4), point = num2_create_from_parts(NUM2_HALF, NUM2_HALF);
    number2_t result = num2_hypergeometric_pFq(&upper, 1, NULL, 0, point);
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    for (unsigned iteration = 0; iteration < 2; ++iteration) {
        size_t working = 3 * precision + 512 + 256 * iteration;
        mpc_t argument, exponent;
        mpc_init2(argument, working); mpc_init2(exponent, working);
        mpfr_set_d(mpc_realref(argument), .5, MPFR_RNDN);
        mpfr_set_d(mpc_imagref(argument), -.5, MPFR_RNDN);
        mpfr_set_ui_2exp(mpc_realref(exponent), 1, -(long)gap, MPFR_RNDN);
        mpfr_ui_sub(mpc_realref(exponent), 4, mpc_realref(exponent), MPFR_RNDN);
        mpfr_set_zero(mpc_imagref(exponent), 1);
        mpc_pow(argument, argument, exponent, MPC_RNDNN);
        mpc_set(iteration ? confirmed : expected, argument, MPC_RNDNN);
        mpc_clear(argument); mpc_clear(exponent);
    }
    require(!mpc_cmp(expected, confirmed), "independently widened near-integer reference");
    require(num2_is_valid(result) && test_pfq_export(result, actual), "near-integer non-terminating result");
    require(!mpc_cmp(actual, expected) && !mpfr_zero_p(mpc_imagref(actual)),
            "near-integer parameter keeps its non-zero imaginary result");
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    num2_destroy(&result); num2_destroy(&point); num2_destroy(&upper);
    num2_destroy(&epsilon); num2_destroy(&denominator);
}

/* A distant source bit distinguishes a nearly conjugate pair from an exact symmetry. Two
 * independently widened defining-series references retain that bit before evaluating any term. */
static void near_conjugate_parameters(void)
{
    selected = 1003;
    NUM2_SCOPE(scope);
    unsigned gap = (unsigned)(2 * precision + 256);
    number2_t epsilon = num2_div(NUM2_ONE, num2_shl(NUM2_ONE, gap));
    number2_t real = num2_create_from_frac(3, 4);
    test_pfq_fixture_t fixture = {
        .upper = {num2_create_from_parts(real, NUM2_QUARTER),
                  num2_create_from_parts(real, num2_sub(epsilon, NUM2_QUARTER))},
        .lower = {num2_create_from_frac(5, 4)}, .argument = NUM2_QUARTER,
        .upper_count = 2, .lower_count = 1, .identity = 6
    };
    number2_t result = num2_hypergeometric_pFq(fixture.upper, 2, fixture.lower, 1, fixture.argument);
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    require(test_pfq_reference(&fixture, 2 * precision + 512, expected) &&
            test_pfq_reference(&fixture, 2 * precision + 768, confirmed) && !mpc_cmp(expected, confirmed),
            "independently widened nearly conjugate reference");
    require(num2_is_valid(result) && test_pfq_export(result, actual), "nearly conjugate pair result");
    require(!mpc_cmp(actual, expected) && !mpfr_zero_p(mpc_imagref(actual)),
            "original nearly conjugate pair does not acquire a structural zero");
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
}

/* Any parameter position can supply the greatest precision, independently of the current
 * default or a real-valued Cartesian container. These stateful fixtures deliberately stay in C. */
static void participating_precisions(void)
{
    selected = 1004;
    for (unsigned widest = 0; widest < 3; ++widest) {
        for (unsigned cartesian = 0; cartesian < 2; ++cartesian) {
            NUM2_SCOPE(scope);
            mpfr_t coordinate;
            mpfr_init2(coordinate, 64);
            number2_t values[3];
            static const double constants[] = {1, 2, .125};
            for (unsigned i = 0; i < 3; ++i) {
                mpfr_set_d(coordinate, constants[i], MPFR_RNDN);
                number2_t value = test_num2_from_mpfr(coordinate);
                if (i == widest) value = num2_const_prec(value, 384);
                if (cartesian && i == widest)
                    value = num2_create_from_parts(value, num2_new_with_prec_bits(64));
                values[i] = value;
                require(num2_is_valid(value), "mixed-precision operand construction");
            }
            test_pfq_fixture_t fixture = {.upper = {values[0]}, .lower = {values[1]}, .argument = values[2],
                                          .upper_count = 1, .lower_count = 1, .identity = 2};
            number2_t result = num2_hypergeometric_pFq(fixture.upper, 1, fixture.lower, 1, fixture.argument);
            mpc_t expected, confirmed, actual;
            mpc_init2(expected, 384); mpc_init2(confirmed, 384); mpc_init2(actual, 384);
            require(test_pfq_reference(&fixture, 192, expected) && test_pfq_reference(&fixture, 320, confirmed) &&
                    !mpc_cmp(expected, confirmed), "mixed-precision independent reference");
            require(num2_is_valid(result) && num2_get_effective_prec_bits(result) == 384 &&
                    test_pfq_export(result, actual) && !mpc_cmp(actual, expected),
                    "widest original parameter selects the independently rounded result");
            require(num2_get_default_prec_bits() == precision, "mixed work retains the selected default");
            mpfr_clear(coordinate); mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
        }
    }
}

/* Run the stored catalogue without creating or synchronising test data. */
int main(void)
{
    const char *bits = getenv("NUMBER2_PFQ_PRECISION"), *id = getenv("NUMBER2_PFQ_CASE");
    const char *storage = getenv("NUMBER2_PFQ_STORED");
    precision = bits ? strtoul(bits, NULL, 10) : 53;
    require(!num2_set_default_prec_bits(precision), "select default precision");
    unsigned wanted = 0;
    if (id) {
        char *end = NULL;
        unsigned long parsed = strtoul(id, &end, 10);
        if (!*id || *end || !parsed || parsed > UINT_MAX || (parsed > 1004 && parsed >= 1000))
            require(false, "valid isolated fixture or policy identity");
        wanted = (unsigned)parsed;
    }
    if (storage && strcmp(storage, "0") && strcmp(storage, "1"))
        require(false, "valid stored-source selection");
    if (id && wanted < 1000) {
        if (!storage || !strcmp(storage, "0")) check(wanted, false);
        if (!storage || !strcmp(storage, "1")) check(wanted, true);
    }
    unsigned fixture = 0;
    while (!id) {
        unsigned next;
        require(test_pfq_fixture_next(fixture, &next), "enumerate persistent fixture identities");
        if (!next) break;
        fixture = next;
        if (!storage || !strcmp(storage, "0")) check(fixture, false);
        if (!storage || !strcmp(storage, "1")) check(fixture, true);
    }
    if (!id || wanted == 1000) policies();
    if (!id || wanted == 1001) tiny_components();
    if (!id || wanted == 1002) near_integer_parameter();
    if (!id || wanted == 1003) near_conjugate_parameters();
    if (!id || wanted == 1004) participating_precisions();
    printf("PASS %zu hypergeometric assertions p=%zu\n", assertions, precision);
    mpfr_free_cache();
    return 0;
}
