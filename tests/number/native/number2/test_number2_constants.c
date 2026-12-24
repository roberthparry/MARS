/**
 * @file test_number2_constants.c
 * @brief Shared lifetime, precision growth, independent constant values and allocation-failure regressions.
 *
 * Stateful public-API cases verify shallow aliases, clone/destruction, scope escape and named components.
 * Number's separately implemented/certified constants supply independent high-precision reference digits,
 * rounded by MPFR for comparison. Exact physical definitions are checked as integer ratios. Allocator
 * injection checks failure transactions without running a memory-analysis tool. Concurrent readers are
 * one explicit cache-publication fixture inside this otherwise sequential executable.
 */
#include <errno.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"
#define MARS_NUMBER2_SCOPE_INTERNAL_ACCESS
#include "number2_scope_internal.h"

void *__real_malloc(size_t size);
void *__real_calloc(size_t count, size_t size);
void *__real_realloc(void *value, size_t size);

static _Thread_local size_t fail_at = SIZE_MAX, allocation_requests;
static size_t assertions;
static const char *context;

static bool allocation_failure(void)
{
    if (allocation_requests++ != fail_at)
        return false;
    errno = ENOMEM;
    return true;
}

void *__wrap_malloc(size_t size)
{
    return allocation_failure() ? NULL : __real_malloc(size);
}

void *__wrap_calloc(size_t count, size_t size)
{
    return allocation_failure() ? NULL : __real_calloc(count, size);
}

void *__wrap_realloc(void *value, size_t size)
{
    return allocation_failure() ? NULL : __real_realloc(value, size);
}

static void require(bool ok, const char *message)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "FAIL %s: %s (errno %d)\n", context ? context : "", message, errno);
        exit(1);
    }
}

typedef struct {
    const char *name;
    const number2_t *value;
    const number_t *reference;
    bool floating;
    bool complex;
} constant_case_t;

static const constant_case_t cases[] = {
    {"ZERO", &NUM2_ZERO, &NUM_ZERO, false, false},
    {"ONE", &NUM2_ONE, &NUM_ONE, false, false},
    {"NEG_ONE", &NUM2_NEG_ONE, &NUM_NEG_ONE, false, false},
    {"HALF", &NUM2_HALF, &NUM_HALF, false, false},
    {"ONE_AND_HALF", &NUM2_ONE_AND_HALF, &NUM_ONE_AND_HALF, false, false},
    {"ONE_THIRD", &NUM2_ONE_THIRD, &NUM_ONE_THIRD, false, false},
    {"QUARTER", &NUM2_QUARTER, &NUM_QUARTER, false, false},
    {"ONE_SIXTH", &NUM2_ONE_SIXTH, &NUM_ONE_SIXTH, false, false},
    {"ONE_EIGHTH", &NUM2_ONE_EIGHTH, &NUM_ONE_EIGHTH, false, false},
    {"ONE_TENTH", &NUM2_ONE_TENTH, &NUM_ONE_TENTH, false, false},
    {"TWO", &NUM2_TWO, &NUM_TWO, false, false},
    {"TEN", &NUM2_TEN, &NUM_TEN, false, false},
    {"PI", &NUM2_PI, &NUM_PI, true, false},
    {"LN2", &NUM2_LN2, &NUM_LN2, true, false},
    {"LN10", &NUM2_LN10, &NUM_LN10, true, false},
    {"E", &NUM2_E, &NUM_E, true, false},
    {"2PI", &NUM2_2PI, &NUM_2PI, true, false},
    {"PI_2", &NUM2_PI_2, &NUM_PI_2, true, false},
    {"NEG_PI_2", &NUM2_NEG_PI_2, &NUM_NEG_PI_2, true, false},
    {"PI_4", &NUM2_PI_4, &NUM_PI_4, true, false},
    {"3PI_4", &NUM2_3PI_4, &NUM_3PI_4, true, false},
    {"PI_6", &NUM2_PI_6, &NUM_PI_6, true, false},
    {"PI_3", &NUM2_PI_3, &NUM_PI_3, true, false},
    {"2_PI", &NUM2_2_PI, &NUM_2_PI, true, false},
    {"INV_E", &NUM2_INV_E, &NUM_INV_E, true, false},
    {"NEG_INV_E", &NUM2_NEG_INV_E, &NUM_NEG_INV_E, true, false},
    {"INVLN2", &NUM2_INVLN2, &NUM_INVLN2, true, false},
    {"EULER_MASCHERONI", &NUM2_EULER_MASCHERONI, &NUM_EULER_MASCHERONI, true, false},
    {"PHI", &NUM2_PHI, &NUM_PHI, true, false},
    {"CATALAN", &NUM2_CATALAN, &NUM_CATALAN, true, false},
    {"APERY", &NUM2_APERY, &NUM_APERY, true, false},
    {"SQRT_HALF", &NUM2_SQRT_HALF, &NUM_SQRT_HALF, true, false},
    {"SQRT2", &NUM2_SQRT2, &NUM_SQRT2, true, false},
    {"SQRT3", &NUM2_SQRT3, &NUM_SQRT3, true, false},
    {"SQRT2_OVER_TWO", &NUM2_SQRT2_OVER_TWO, &NUM_SQRT2_OVER_TWO, true, false},
    {"SQRT3_OVER_TWO", &NUM2_SQRT3_OVER_TWO, &NUM_SQRT3_OVER_TWO, true, false},
    {"SQRT_2PI", &NUM2_SQRT_2PI, &NUM_SQRT_2PI, true, false},
    {"SQRT_PI", &NUM2_SQRT_PI, &NUM_SQRT_PI, true, false},
    {"SQRT_PI_OVER_TWO", &NUM2_SQRT_PI_OVER_TWO, &NUM_SQRT_PI_OVER_TWO, true, false},
    {"SQRT1ONPI", &NUM2_SQRT1ONPI, &NUM_SQRT1ONPI, true, false},
    {"2_SQRTPI", &NUM2_2_SQRTPI, &NUM_2_SQRTPI, true, false},
    {"NEG_TWO_OVER_SQRT_PI", &NUM2_NEG_TWO_OVER_SQRT_PI, &NUM_NEG_TWO_OVER_SQRT_PI, true, false},
    {"INV_SQRT_2PI", &NUM2_INV_SQRT_2PI, &NUM_INV_SQRT_2PI, true, false},
    {"LOG_SQRT_2PI", &NUM2_LOG_SQRT_2PI, &NUM_LOG_SQRT_2PI, true, false},
    {"LN_2PI", &NUM2_LN_2PI, &NUM_LN_2PI, true, false},
    {"PI_SQUARED", &NUM2_PI_SQUARED, &NUM_PI_SQUARED, true, false},
    {"2PI_CUBED", &NUM2_2PI_CUBED, &NUM_2PI_CUBED, true, false},
    {"I", &NUM2_I, &NUM_I, false, true},
    {"NEG_I", &NUM2_NEG_I, &NUM_NEG_I, false, true},
    {"SPEED_OF_LIGHT", &NUM2_SPEED_OF_LIGHT, &NUM_SPEED_OF_LIGHT, false, false},
    {"ELEMENTARY_CHARGE", &NUM2_ELEMENTARY_CHARGE, &NUM_ELEMENTARY_CHARGE, false, false},
    {"PLANCK", &NUM2_PLANCK, &NUM_PLANCK, false, false},
    {"BOLTZMANN", &NUM2_BOLTZMANN, &NUM_BOLTZMANN, false, false},
    {"AVOGADRO", &NUM2_AVOGADRO, &NUM_AVOGADRO, false, false},
    {"STANDARD_GRAVITY", &NUM2_STANDARD_GRAVITY, &NUM_STANDARD_GRAVITY, false, false},
    {"ASTRONOMICAL_UNIT", &NUM2_ASTRONOMICAL_UNIT, &NUM_ASTRONOMICAL_UNIT, false, false},
    {"JULIAN_YEAR", &NUM2_JULIAN_YEAR, &NUM_JULIAN_YEAR, false, false},
};

static const struct {
    const char *name;
    const number2_t *value;
} aliases[] = {
    {"1/e", &NUM2_INV_E},
    {"1/ln(2)", &NUM2_INVLN2},
    {"2*pi", &NUM2_2PI},
    {"log(sqrt(2@pi))", &NUM2_LOG_SQRT_2PI},
    {"-pi/2", &NUM2_NEG_PI_2},
    {"π²", &NUM2_PI_SQUARED},
    {"ln(2*pi)", &NUM2_LN_2PI},
    {"(2pi)^3", &NUM2_2PI_CUBED},
    {"sqrt(@pi)", &NUM2_SQRT_PI},
    {"-π/2", &NUM2_NEG_PI_2},
    {"1/sqrt(pi)", &NUM2_SQRT1ONPI},
    {"10", &NUM2_TEN},
    {"2/sqrt(pi)", &NUM2_2_SQRTPI},
    {"π/2", &NUM2_PI_2},
    {"π/3", &NUM2_PI_3},
    {"π/6", &NUM2_PI_6},
    {"π/4", &NUM2_PI_4},
    {"pi", &NUM2_PI},
    {"1/√(2π)", &NUM2_INV_SQRT_2PI},
    {"sqrt(2)/2", &NUM2_SQRT2_OVER_TWO},
    {"pi^2", &NUM2_PI_SQUARED},
    {"2/@pi", &NUM2_2_PI},
    {"0", &NUM2_ZERO},
    {"1", &NUM2_ONE},
    {"2", &NUM2_TWO},
    {"sqrt2/2", &NUM2_SQRT2_OVER_TWO},
    {"√2", &NUM2_SQRT2},
    {"√3", &NUM2_SQRT3},
    {"log(sqrt(2*pi))", &NUM2_LOG_SQRT_2PI},
    {"-1", &NUM2_NEG_ONE},
    {"-@pi/2", &NUM2_NEG_PI_2},
    {"ln10", &NUM2_LN10},
    {"sqrt_pi_over_two", &NUM2_SQRT_PI_OVER_TWO},
    {"@pi^2", &NUM2_PI_SQUARED},
    {"sqrt(@pi/2)", &NUM2_SQRT_PI_OVER_TWO},
    {"3π/4", &NUM2_3PI_4},
    {"i", &NUM2_I},
    {"1/ln2", &NUM2_INVLN2},
    {"3*pi/4", &NUM2_3PI_4},
    {"e", &NUM2_E},
    {"-i", &NUM2_NEG_I},
    {"sqrt(2@pi)", &NUM2_SQRT_2PI},
    {"√π", &NUM2_SQRT_PI},
    {"-2/√π", &NUM2_NEG_TWO_OVER_SQRT_PI},
    {"-2/sqrt(@pi)", &NUM2_NEG_TWO_OVER_SQRT_PI},
    {"1/sqrt(@pi)", &NUM2_SQRT1ONPI},
    {"2π", &NUM2_2PI},
    {"(2@pi)^3", &NUM2_2PI_CUBED},
    {"(2*pi)^3", &NUM2_2PI_CUBED},
    {"1/sqrt_pi", &NUM2_SQRT1ONPI},
    {"phi", &NUM2_PHI},
    {"sqrt(3)/2", &NUM2_SQRT3_OVER_TWO},
    {"@pi/6", &NUM2_PI_6},
    {"@pi/4", &NUM2_PI_4},
    {"-1/e", &NUM2_NEG_INV_E},
    {"@pi/2", &NUM2_PI_2},
    {"@pi/3", &NUM2_PI_3},
    {"√(2π)", &NUM2_SQRT_2PI},
    {"log(√(2π))", &NUM2_LOG_SQRT_2PI},
    {"1/sqrt(2*pi)", &NUM2_INV_SQRT_2PI},
    {"2pi", &NUM2_2PI},
    {"sqrt3/2", &NUM2_SQRT3_OVER_TWO},
    {"3/2", &NUM2_ONE_AND_HALF},
    {"ln(2π)", &NUM2_LN_2PI},
    {"sqrt_pi", &NUM2_SQRT_PI},
    {"2/pi", &NUM2_2_PI},
    {"gamma", &NUM2_EULER_MASCHERONI},
    {"1/sqrt(2@pi)", &NUM2_INV_SQRT_2PI},
    {"√3/2", &NUM2_SQRT3_OVER_TWO},
    {"-2/sqrt(pi)", &NUM2_NEG_TWO_OVER_SQRT_PI},
    {"√2/2", &NUM2_SQRT2_OVER_TWO},
    {"2/sqrt(@pi)", &NUM2_2_SQRTPI},
    {"(2π)³", &NUM2_2PI_CUBED},
    {"2/π", &NUM2_2_PI},
    {"@phi", &NUM2_PHI},
    {"ln2", &NUM2_LN2},
    {"2/sqrt_pi", &NUM2_2_SQRTPI},
    {"ln(2pi)", &NUM2_LN_2PI},
    {"-2/sqrt_pi", &NUM2_NEG_TWO_OVER_SQRT_PI},
    {"ln(2)", &NUM2_LN2},
    {"3@pi/4", &NUM2_3PI_4},
    {"@pi", &NUM2_PI},
    {"√(π/2)", &NUM2_SQRT_PI_OVER_TWO},
    {"sqrt(2pi)", &NUM2_SQRT_2PI},
    {"@gamma", &NUM2_EULER_MASCHERONI},
    {"sqrt(1/2)", &NUM2_SQRT_HALF},
    {"1/√π", &NUM2_SQRT1ONPI},
    {"ln(2@pi)", &NUM2_LN_2PI},
    {"1/10", &NUM2_ONE_TENTH},
    {"log(sqrt_2pi)", &NUM2_LOG_SQRT_2PI},
    {"3pi/4", &NUM2_3PI_4},
    {"invln2", &NUM2_INVLN2},
    {"sqrt_2pi", &NUM2_SQRT_2PI},
    {"sqrt(2*pi)", &NUM2_SQRT_2PI},
    {"sqrt(pi/2)", &NUM2_SQRT_PI_OVER_TWO},
    {"2@pi", &NUM2_2PI},
    {"sqrt(2)", &NUM2_SQRT2},
    {"sqrt(pi)", &NUM2_SQRT_PI},
    {"2/√π", &NUM2_2_SQRTPI},
    {"ln(10)", &NUM2_LN10},
    {"1/sqrt_2pi", &NUM2_INV_SQRT_2PI},
    {"sqrt(3)", &NUM2_SQRT3},
    {"log(sqrt(2pi))", &NUM2_LOG_SQRT_2PI},
    {"1/3", &NUM2_ONE_THIRD},
    {"1/2", &NUM2_HALF},
    {"1/4", &NUM2_QUARTER},
    {"1/6", &NUM2_ONE_SIXTH},
    {"1/8", &NUM2_ONE_EIGHTH},
    {"sqrt2", &NUM2_SQRT2},
    {"sqrt3", &NUM2_SQRT3},
    {"pi/4", &NUM2_PI_4},
    {"pi/6", &NUM2_PI_6},
    {"pi/2", &NUM2_PI_2},
    {"pi/3", &NUM2_PI_3},
    {"sqrt_half", &NUM2_SQRT_HALF},
    {"1/sqrt(2pi)", &NUM2_INV_SQRT_2PI},
    {"φ", &NUM2_PHI},
    {"π", &NUM2_PI},
    {"γ", &NUM2_EULER_MASCHERONI},
    {"√(1/2)", &NUM2_SQRT_HALF},
    {"G", &NUM2_CATALAN},
    {"catalan", &NUM2_CATALAN},
    {"ζ(3)", &NUM2_APERY},
    {"apery", &NUM2_APERY},
    {"speed_of_light", &NUM2_SPEED_OF_LIGHT},
    {"elementary_charge", &NUM2_ELEMENTARY_CHARGE},
    {"planck", &NUM2_PLANCK},
    {"boltzmann", &NUM2_BOLTZMANN},
    {"avogadro", &NUM2_AVOGADRO},
    {"standard_gravity", &NUM2_STANDARD_GRAVITY},
    {"astronomical_unit", &NUM2_ASTRONOMICAL_UNIT},
    {"julian_year", &NUM2_JULIAN_YEAR},
};

static bool same_handle(number2_t a, number2_t b)
{
    return !memcmp(&a, &b, sizeof(a));
}

static void value_as_mpfr(mpfr_ptr out, number2_t value)
{
    numf_view_t view;
    require(numf_borrow(num2_payload(&value), &view), "finite view");
    mpz_t integer;
    mpz_init(integer);
    mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    if (view.negative)
        mpz_neg(integer, integer);
    mpfr_set_z_2exp(out, integer, view.scale, MPFR_RNDN);
    mpz_clear(integer);
}

static void aliases_and_lifetime(void)
{
    context = "cold lifetime";
    require(!num2_is_immortal((number2_t){0}) && !num2_is_immortal(num2_new()), "ordinary values are unnamed");
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        context = cases[i].name;
        number2_t original = *cases[i].value;
        allocation_requests = 0;
        fail_at = 0;
        number2_t first = num2_clone(original), second = num2_clone(first);
        require(num2_is_immortal(original) && same_handle(first, original) && same_handle(second, original),
                "clone aliases permanent identity");
        num2_destroy(&first);
        num2_destroy(&second);
        require(!allocation_requests && !num2_is_valid(first) && !num2_is_valid(second),
                "clone and destruction allocate nothing");
        fail_at = SIZE_MAX;
        require(same_handle(original, *cases[i].value), "global survives local destruction");
        const char *name = num2_constant_name(original);
        number2_t found = {0};
        require(name && num2_constant_value(name, &found) && same_handle(found, original), "canonical name round trip");
        require(num2_set_prec_bits(&found, 192) == -1 && same_handle(found, original), "precision mutation rejected");
    }
    context = "constant aliases";
    for (size_t i = 0; i < sizeof(aliases) / sizeof(*aliases); ++i) {
        number2_t found = {0};
        require(num2_constant_value(aliases[i].name, &found) && same_handle(found, *aliases[i].value),
                aliases[i].name);
    }
    const char *invalid[] = {"", "not_a_constant", "pi ", "PI", "pi/0", "speed_of_light?"};
    number2_t unchanged = num2_create_from_long(17), saved = unchanged;
    for (size_t i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i)
        require(!num2_constant_value(invalid[i], &unchanged) && same_handle(unchanged, saved), "unknown name preserves output");
    require(!num2_constant_value(NULL, &unchanged) && !num2_constant_value("pi", NULL), "NULL lookup rejected");
    num2_destroy(&unchanged);
    require(num2_is_immortal(num2_pi()) && num2_is_immortal(num2_e()), "convenience functions share globals");
    number2_t default_value = num2_const_prec(NUM2_PI, 0), decimal = num2_const_prec_digits(NUM2_E, 24);
    require(num2_get_prec_bits(default_value) == num2_get_default_prec_bits() &&
            num2_get_prec_bits(decimal) == 80, "binary default and decimal snapshot budgets");
    num2_destroy(&default_value);
    num2_destroy(&decimal);
}

static void snapshots_and_precision(void)
{
    const size_t precisions[] = {1, 2, 16, 53, 64, 106, 128, 256, 512};
    for (size_t i = 0; i < sizeof(cases) / sizeof(*cases); ++i) {
        context = cases[i].name;
        for (size_t j = 0; j < sizeof(precisions) / sizeof(*precisions); ++j) {
            size_t p = precisions[j];
            require(!num2_set_default_prec_bits(p), "set default");
            number2_t snapshot = num2_const_prec(*cases[i].value, p);
            require(num2_is_valid(snapshot) && !num2_is_immortal(snapshot), "owned materialisation");
            require(num2_is_exact(snapshot) == !cases[i].floating, "exactness retained");
            if (cases[i].floating) {
                require(num2_constant_name(snapshot) &&
                        !strcmp(num2_constant_name(snapshot), num2_constant_name(*cases[i].value)),
                        "floating snapshot retains its mathematical identity");
                require(num2_get_prec_bits(*cases[i].value) == p && num2_get_prec_bits(snapshot) == p,
                        "shared effective precision follows default");
                number_t reference = num_const_prec(*cases[i].reference, p + 192);
                string_t *text = fmt_string("{reference:0.#(*)}", FMT(reference));
                require(text != NULL, "independent reference rendering");
                mpfr_t actual, expected;
                mpfr_init2(actual, p);
                mpfr_init2(expected, p);
                require(!mpfr_set_str(expected, string_c_str(text), 10, MPFR_RNDN), "parse independent reference");
                value_as_mpfr(actual, snapshot);
                if (!mpfr_equal_p(actual, expected)) {
                    mpfr_fprintf(stderr, "%s at %zu bits: actual %.80Rg expected %.80Rg\n",
                                 cases[i].name, p, actual, expected);
                    require(false, "correctly rounded reference mismatch");
                }
                mpfr_clear(actual);
                mpfr_clear(expected);
                string_free(text);
                num_destroy(&reference);
            } else
                require(num2_eq(snapshot, *cases[i].value), "exact snapshot equals shared value");
            require(!num2_set_default_prec_bits(p + 37), "change default after snapshot");
            require(!cases[i].floating || num2_get_prec_bits(snapshot) == p, "snapshot keeps selected precision");
            num2_destroy(&snapshot);
        }
    }
    context = "precision reuse";
    num2_set_default_prec_bits(53);
    number2_t saved = num2_const(NUM2_PI);
    number2_t precise = num2_const_prec(NUM2_PI, 256), raised = num2_const_prec(NUM2_PI, 16);
    require(!num2_set_prec_bits(&raised, 256) && num2_eq(raised, precise),
            "owned constant regenerates when precision rises");
    num2_destroy(&raised);
    num2_destroy(&precise);
    numf_view_t before, after;
    require(numf_borrow(num2_payload(&NUM2_PI), &before), "borrow before growth");
    uint64_t first_word = before.words[0];
    number2_t grown = num2_const_prec(NUM2_PI, 2048);
    require(num2_get_prec_bits(grown) == 2048 && before.words[0] == first_word, "old borrowed generation remains valid");
    num2_set_default_prec_bits(16);
    require(numf_borrow(num2_payload(&NUM2_PI), &after) && after.precision == 16 &&
            num2_get_prec_bits(NUM2_PI) == 16 && num2_get_prec_bits(saved) == 53,
            "precision decrease does not expose retained cache precision");
    number2_t ordinary = num2_create_from_string("1.25");
    require(num2_constant_name(ordinary) == NULL, "ordinary floats have no constant name");
    num2_destroy(&ordinary);
    num2_destroy(&saved);
    num2_destroy(&grown);
}

static void mixed_precision(void)
{
    context = "higher-precision participant";
    num2_set_default_prec_bits(4096);
    number2_t high = num2_create_from_string("0.125");
    num2_set_default_prec_bits(16);
    number2_t sum = num2_add(NUM2_PI, high);
    number2_t pi = num2_const_prec(NUM2_PI, 4096), expected = num2_add(pi, high);
    require(num2_get_prec_bits(sum) == 4096 && num2_eq(sum, expected),
            "shared operand regenerates for higher-precision scalar arithmetic");
    num2_destroy(&sum);
    num2_destroy(&expected);
    number2_t pair = num2_create_from_parts(NUM2_LN2, high);
    number2_t third = num2_create_from_frac(1, 3), result = num2_mul(pair, third);
    number2_t ln2 = num2_const_prec(NUM2_LN2, 4352), explicit_pair = num2_create_from_parts(ln2, high);
    expected = num2_mul(explicit_pair, third);
    require(!num2_set_prec_bits(&expected, 4096), "round independent guarded component result");
    require(num2_eq(result, expected), "named complex component regenerates before exact-fraction arithmetic");
    num2_destroy(&high);
    num2_destroy(&pi);
    num2_destroy(&pair);
    num2_destroy(&third);
    num2_destroy(&result);
    num2_destroy(&ln2);
    num2_destroy(&explicit_pair);
    num2_destroy(&expected);
}

static void exact_definitions(void)
{
    static const struct {const number2_t *constant; const char *ratio;} definitions[] = {
        {&NUM2_HALF, "1/2"},
        {&NUM2_ONE_AND_HALF, "3/2"},
        {&NUM2_ONE_THIRD, "1/3"},
        {&NUM2_QUARTER, "1/4"},
        {&NUM2_ONE_SIXTH, "1/6"},
        {&NUM2_ONE_EIGHTH, "1/8"},
        {&NUM2_ONE_TENTH, "1/10"},
        {&NUM2_SPEED_OF_LIGHT, "299792458/1"},
        {&NUM2_ELEMENTARY_CHARGE, "1602176634/10000000000000000000000000000"},
        {&NUM2_PLANCK, "662607015/1000000000000000000000000000000000000000000"},
        {&NUM2_BOLTZMANN, "1380649/100000000000000000000000000000"},
        {&NUM2_AVOGADRO, "602214076000000000000000/1"},
        {&NUM2_STANDARD_GRAVITY, "196133/20000"},
        {&NUM2_ASTRONOMICAL_UNIT, "149597870700/1"},
        {&NUM2_JULIAN_YEAR, "31557600/1"},
    };
    context = "exact definitions";
    for (size_t i = 0; i < sizeof(definitions) / sizeof(*definitions); ++i) {
        number2_t expected = num2_create_from_string(definitions[i].ratio);
        require(num2_is_valid(expected) && num2_is_exact(*definitions[i].constant) &&
                num2_eq(expected, *definitions[i].constant), "exact physical/rational identity");
        require(num2_is_integer(expected) == num2_is_integer(*definitions[i].constant),
                "integer-valued physical definitions participate in the integer family");
        number2_t sum = num2_add(*definitions[i].constant, expected);
        number2_t doubled = num2_mul(expected, NUM2_TWO);
        require(num2_eq(sum, doubled), "exact constant arithmetic");
        num2_destroy(&expected);
        num2_destroy(&sum);
        num2_destroy(&doubled);
    }
    number2_t square = num2_sqr(NUM2_I);
    require(num2_is_exact(NUM2_I) && num2_eq(square, NUM2_NEG_ONE), "imaginary unit has exact components");
    num2_destroy(&square);
    number2_t gcd = num2_gcd(NUM2_SPEED_OF_LIGHT, NUM2_TEN), two = num2_create_from_long(2);
    require(num2_eq(gcd, two), "integer-valued physical constant supports integer-only operations");
    num2_destroy(&gcd);
    num2_destroy(&two);
}

static void scopes_components_and_mutation(void)
{
    context = "scope and components";
    number2_t escaped = {0}, component = {0};
    {
        NUM2_SCOPE(scope);
        require(scope != NULL, "scope entry");
        num2_scope_view_t before, after;
        num2_scope_inspect(scope, &before);
        escaped = num2_clone(NUM2_PI);
        number2_t half = num2_clone(NUM2_HALF), unit = num2_clone(NUM2_I);
        num2_scope_inspect(scope, &after);
        require(before.owned_values == after.owned_values && before.record_blocks == after.record_blocks,
                "shared roots never enter scope ownership");
        number2_t pair = num2_create_from_parts(NUM2_PI, NUM2_HALF);
        require(num2_is_valid(pair), "construct constant components");
        component = num2_real_part(pair);
        require(num2_is_immortal(component) && same_handle(component, NUM2_PI), "component retains constant identity");
        num2_destroy(&half);
        num2_destroy(&unit);
        num2_destroy(&pair);
    }
    require(same_handle(escaped, NUM2_PI) && num2_is_valid(component), "shared handles outlive scope");
    number2_t alias = NUM2_HALF;
    require(!num2_set_long(&alias, 17) && num2_to_double(alias) == 17.0 &&
            num2_to_double(NUM2_HALF) == .5, "exact setter replaces local alias");
    require(num2_copy(&alias, &NUM2_PI) && same_handle(alias, NUM2_PI), "copy shares source identity");
    number2_t ordinary = num2_create_from_string("1.25");
    require(num2_copy(&alias, &ordinary) && !num2_is_immortal(alias) && num2_eq(alias, ordinary),
            "copy into local constant alias leaves global untouched");
    string_t *name = string_new_with("pi");
    number2_t found = {0};
    require(name && num2_constant_value_text(name, &found) && same_handle(found, NUM2_PI), "string name lookup");
    string_free(name);
    string_t *text = fmt_string("{value:0.0(12)}", FMT(value, NUM2_PI));
    require(text && !strcmp(string_c_str(text), "3.141592653590"), "constant mask output");
    string_free(text);
    number2_t scanned = NUM2_PI;
    require(!fmt_scan("invalid", "{scanned}", SCAN(scanned)) && same_handle(scanned, NUM2_PI),
            "failed scan preserves constant alias");
    require(fmt_scan("0.125", "{scanned}", SCAN(scanned)) && !num2_is_immortal(scanned) &&
            num2_to_double(scanned) == .125, "successful scan replaces only the local alias");
    num2_destroy(&scanned);
    num2_destroy(&alias);
    num2_destroy(&ordinary);
    num2_destroy(&escaped);
    num2_destroy(&component);
}

static void allocation_failures(void)
{
    context = "allocation failure";
    num2_set_default_prec_bits(128);
    const number2_t constants[] = {NUM2_PI, NUM2_HALF, NUM2_I, NUM2_PLANCK};
    for (size_t i = 0; i < sizeof(constants) / sizeof(*constants); ++i) {
        bool succeeded = false;
        for (size_t fault = 0; fault < 128 && !succeeded; ++fault) {
            allocation_requests = 0;
            fail_at = fault;
            number2_t snapshot = num2_const_prec(constants[i], 128);
            fail_at = SIZE_MAX;
            succeeded = num2_is_valid(snapshot);
            require(same_handle(constants[i], num2_clone(constants[i])), "failure preserves immortal identity");
            if (succeeded)
                require(!num2_is_immortal(snapshot), "successful retry owns independent snapshot");
            num2_destroy(&snapshot);
        }
        require(succeeded, "all snapshot allocation points terminate in success");
    }
    allocation_requests = 0;
    fail_at = 0;
    number2_t failed = num2_const_prec(NUM2_LN10, 8192);
    fail_at = SIZE_MAX;
    require(!num2_is_valid(failed) && num2_is_immortal(NUM2_LN10), "failed cache growth preserves named descriptor");
}

typedef struct {size_t bits; bool ok;} thread_case_t;

static void *cache_reader(void *data)
{
    thread_case_t *row = data;
    row->ok = true;
    for (size_t i = 0; i < 12; ++i) {
        number2_t snapshot = num2_const_prec(NUM2_PHI, row->bits + i * 17);
        row->ok = row->ok && num2_is_valid(snapshot) && !num2_is_immortal(snapshot) &&
                  num2_get_prec_bits(snapshot) == row->bits + i * 17;
        num2_destroy(&snapshot);
    }
    return NULL;
}

static void concurrent_cache_growth(void)
{
    context = "concurrent cache readers";
    pthread_t threads[4];
    thread_case_t rows[4] = {{600, false}, {760, false}, {920, false}, {1080, false}};
    for (size_t i = 0; i < 4; ++i)
        require(!pthread_create(threads + i, NULL, cache_reader, rows + i), "create cache reader");
    for (size_t i = 0; i < 4; ++i)
        require(!pthread_join(threads[i], NULL) && rows[i].ok, "immutable cache survives concurrent growth");
}

static void *workspace_root(void *context)
{
    size_t precision = *(const size_t *)context;
    numf_t *value = numf_constant_work(NUMF_CONST_SQRT2, precision);
    if (!value || !numf_escape(&value)) {
        numf_free(value);
        return NULL;
    }
    return value;
}

static void *overwrite_workspace(void *context)
{
    for (uint64_t word = 1; word <= 1000; ++word) {
        numf_t *value = numf_from_words(&word, 1, 0, true, 128);
        if (!value)
            return NULL;
        numf_free(value);
    }
    return context;
}

static void workspace_cache_lifetime(void)
{
    context = "cache publication and escaped results survive automatic workspace reuse";
    const size_t precisions[] = {65, 256, 1024};
    for (size_t i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        size_t precision = precisions[i];
        numf_t *escaped = numf_workspace_run(workspace_root, &precision);
        require(escaped != NULL, "create named root inside workspace");
        require(numf_workspace_run(overwrite_workspace, &precision) == &precision, "reuse expired workspace storage");
        number2_t snapshot = num2_const_prec(NUM2_SQRT2, precision);
        require(num2_is_valid(snapshot), "read persistent cached generation after workspace reuse");
        mpfr_t actual, expected;
        mpfr_init2(actual, precision);
        mpfr_init2(expected, precision);
        mpfr_set_ui(expected, 2, MPFR_RNDN);
        mpfr_sqrt(expected, expected, MPFR_RNDN);
        value_as_mpfr(actual, snapshot);
        require(mpfr_equal_p(actual, expected), "cached root remains correctly rounded");
        /* This unregistered handle is a read-only view; escaped retains the sole release obligation. */
        value_as_mpfr(actual, num2_wrap(escaped, &number2_numf_backend));
        require(mpfr_equal_p(actual, expected), "escaped result owns independent persistent digits");
        mpfr_clear(actual);
        mpfr_clear(expected);
        num2_destroy(&snapshot);
        numf_free(escaped);
    }
}

static void named_root_branches(void)
{
    context = "named negative roots retain principal complex promotion";
    const number2_t values[] = {NUM2_NEG_PI_2, NUM2_NEG_INV_E, NUM2_NEG_TWO_OVER_SQRT_PI};
    const size_t precisions[] = {1, 24, 53, 65, 106, 128, 256};
    size_t previous_precision = num2_get_default_prec_bits();
    for (size_t i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        size_t precision = precisions[i];
        require(!num2_set_default_prec_bits(precision), "set root precision");
        for (size_t j = 0; j < sizeof(values) / sizeof(*values); ++j) {
            number2_t snapshot = num2_const_prec(values[j], precision);
            require(num2_is_valid(snapshot), "create named negative snapshot");
            const number2_t inputs[] = {values[j], snapshot};
            for (size_t k = 0; k < sizeof(inputs) / sizeof(*inputs); ++k) {
                numf_view_t view;
                require(numf_borrow(num2_payload(inputs + k), &view), "borrow exact source generation");
                mpfr_t source, expected, actual;
                mpfr_init2(source, view.count * 64);
                mpfr_init2(expected, precision);
                mpfr_init2(actual, precision);
                value_as_mpfr(source, inputs[k]);
                mpfr_neg(source, source, MPFR_RNDN);
                mpfr_sqrt(expected, source, MPFR_RNDN);
                number2_t root = num2_sqrt(inputs[k]);
                require(num2_is_valid(root), "negative named root has a complex result");
                number2_t real = num2_real_part(root), imaginary = num2_imag_part(root);
                require(num2_is_valid(real) && num2_is_valid(imaginary) && !num2_sign(real),
                        "principal root has a zero real component");
                value_as_mpfr(actual, imaginary);
                if (!mpfr_equal_p(actual, expected))
                    mpfr_fprintf(stderr, "Named root p=%zu value=%zu snapshot=%zu source_bits=%zu: "
                                         "actual %.90Rg expected %.90Rg\n", precision, j, k, view.count * 64,
                                 actual, expected);
                require(mpfr_equal_p(actual, expected), "principal imaginary root matches independent rounding");
                num2_destroy(&real);
                num2_destroy(&imaginary);
                num2_destroy(&root);
                mpfr_clears(source, expected, actual, (mpfr_ptr)0);
            }
            num2_destroy(&snapshot);
        }
    }
    require(!num2_set_default_prec_bits(previous_precision), "restore root precision");
}

int main(int argc, char **argv)
{
    const char *selected = argc > 1 ? argv[1] : NULL;
    if (!selected || !strcmp(selected, "workspace"))
        workspace_cache_lifetime();
    if (!selected || !strcmp(selected, "lifetime"))
        aliases_and_lifetime();
    if (!selected || !strcmp(selected, "mixed"))
        mixed_precision();
    if (!selected || !strcmp(selected, "values"))
        snapshots_and_precision();
    if (!selected || !strcmp(selected, "exact"))
        exact_definitions();
    if (!selected || !strcmp(selected, "scopes"))
        scopes_components_and_mutation();
    if (!selected || !strcmp(selected, "failures"))
        allocation_failures();
    if (!selected || !strcmp(selected, "threads"))
        concurrent_cache_growth();
    if (!selected || !strcmp(selected, "roots"))
        named_root_branches();
    printf("PASS immortal constants: %zu assertions\n", assertions);
    return 0;
}
