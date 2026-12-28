/**
 * @file test_number_constants.c
 * @brief Numeric constant representation regressions.
 *
 * Checks shared constants and their behaviour across supported representations. These tests protect exact or
 * precision-aware construction rather than decimal string coincidence alone.
 * A child process also checks real and complex work from an ordinary finaliser before late cache teardown.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "format-t.h"
#include "string-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#define MARS_SHARED_NUMBER_STORAGE_INTERNAL_ACCESS
#include "number_storage_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_number.h"

static struct {
    bool active;
    number_t alias, snapshot, witness, complex_source, complex_snapshot;
} shutdown_fixture;

/* Ordinary finalisers may still materialise shared identities after thread-local allocation caches close. */
static void __attribute__((destructor(200))) check_constant_shutdown(void)
{
    if (!shutdown_fixture.active)
        return;
    shutdown_fixture.active = false;
    bool ok;
    {
        NUM_SCOPE(scope);
        number_t current = num_const_prec(shutdown_fixture.alias, 256);
        number_t complex = num_zeta(shutdown_fixture.complex_source);
        ok = scope && num_is_immortal(shutdown_fixture.alias) && num_is_finite(current) &&
             num_get_prec_bits(current) == 256 && num_gt(current, num_create_from_long(3)) &&
             num_lt(current, num_create_from_long(4)) &&
             num_get_prec_bits(shutdown_fixture.snapshot) == 128 &&
             num_eq(shutdown_fixture.snapshot, shutdown_fixture.witness) &&
             num_is_finite(complex) && num_eq(complex, shutdown_fixture.complex_snapshot);
    }
    num_destroy(&shutdown_fixture.snapshot);
    num_destroy(&shutdown_fixture.witness);
    num_destroy(&shutdown_fixture.alias);
    num_destroy(&shutdown_fixture.complex_source);
    num_destroy(&shutdown_fixture.complex_snapshot);
    if (!ok)
        _Exit(EXIT_FAILURE);
}

/* Child exit runs the real finalisers; no test-only cache clear can shorten the lifetime being checked. */
static void test_constant_shutdown_lifetimes(void)
{
    fflush(NULL);
    pid_t child = fork();
    TEST_ASSERT_TRUE(child >= 0, "create an independent numerical shutdown fixture");
    if (!child) {
        shutdown_fixture.active = true;
        shutdown_fixture.alias = num_clone(NUM_PI);
        shutdown_fixture.snapshot = num_const_prec(NUM_PI, 128);
        shutdown_fixture.witness = num_clone(shutdown_fixture.snapshot);
        shutdown_fixture.complex_source = num_create_from_string("2+i");
        shutdown_fixture.complex_snapshot = num_zeta(shutdown_fixture.complex_source);
        number_t grown = num_const_prec(NUM_PI, 1024);
        bool ok = num_is_finite(grown) && num_get_prec_bits(grown) == 1024 &&
                  num_is_finite(shutdown_fixture.complex_snapshot);
        num_destroy(&grown);
        if (!ok)
            _Exit(EXIT_FAILURE);
        exit(EXIT_SUCCESS);
    }
    int status = 0;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    TEST_ASSERT_TRUE(waited == child && WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS,
                     "shared aliases, old snapshots and complex work remain valid through ordinary finalisation");
}

static void number_angle_case(const void *data)
{
    const test_database_case_t *row = data;
    static number_t (*const functions[])(number_t) = {num_sin, num_cos, num_tan};
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(row->precision);
    long numerator = 0, denominator = 0;
    unsigned operation = 3;
    bool ok = fmt_scan(row->input, "{numerator}/{denominator}", SCAN(numerator), SCAN(denominator)) &&
              fmt_scan(row->operation, "{operation}", SCAN(operation)) && denominator && operation < 3;
    number_t expected = num_create_from_text(row->expected);
    number_t scalar = num_create_from_frac(numerator, denominator);
    for (unsigned materialised = 0; ok && materialised < 2; ++materialised) {
        number_t pi = materialised ? num_const_prec(NUM_PI, row->precision) : num_clone(NUM_PI);
        number_t angle = num_mul(pi, scalar);
        if (materialised && !num_is_exact(angle)) {
            num_set_default_prec_bits(row->precision + 192);
            ok = !num_is_immortal(angle) && num_get_prec_bits(angle) == row->precision && ok;
            num_set_default_prec_bits(row->precision);
        }
        number_t copy = num_clone(angle), wider = num_const_prec(copy, row->precision + 96);
        number_t negative = num_neg(wider), restored_sign = num_neg(negative);
        string_t *record = number_storage_encode(wider);
        number_t decoded = number_storage_decode(record);
        const number_t variants[] = {angle, copy, wider, restored_sign, decoded};
        for (unsigned i = 0; ok && i < sizeof variants / sizeof *variants; ++i) {
            number_t value = functions[operation](variants[i]);
            ok = num_is_finite(value) && num_eq(value, expected) &&
                 (!num_is_exact(expected) || num_is_exact(value)) && ok;
            num_destroy(&value);
        }
        string_free(record);
        test_detail_output("π × %s; %u bits; source=%s; identity/copy/precision/sign/storage=%s",
                            string_c_str(row->input), row->precision, materialised ? "materialised" : "immortal",
                            ok ? "valid" : "failed");
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "native angle identities survive arithmetic, copies, signs, precision and lossless storage");
}

/* Stateful negative controls distinguish genuine π identity from close ordinary floating-point values. */
static void number_angle_identity_controls(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(1024);
    number_t tiny = num_create_from_string("1e-100"), near = num_add(NUM_PI, tiny);
    number_t approximate_pi = num_create_from_string("3.1415926535897932384626433832795028841971693993751");
    number_t residual = num_sin(near), ordinary = num_sin(approximate_pi), small = num_sin(tiny);
    number_t a = num_atan(NUM_ONE), b = num_asin(NUM_ONE), c = num_acos(NUM_ZERO);
    number_t zero = num_sin(NUM_PI), half = num_sin(NUM_PI_6), quarter = num_cos(NUM_PI_4);
    number_t sum = num_add(NUM_PI_4, NUM_PI_4), cardinal = num_cos(sum);
    number_t cancelled = num_sub(NUM_PI_3, NUM_PI_3), ratio = num_div(NUM_PI, NUM_PI_2);
    number_t imaginary = num_mul(NUM_I, num_mul_long(NUM_PI, 5)), hyperbolic = num_sinh(imaginary);
    bool ok = !num_is_zero(residual) && num_get_sign(residual) < 0 && !num_is_zero(ordinary) &&
              !num_is_zero(small) && num_get_sign(small) > 0 &&
              num_is_immortal(a) && num_eq(a, NUM_PI_4) && num_is_immortal(b) && num_eq(b, NUM_PI_2) &&
              num_is_immortal(c) && num_eq(c, NUM_PI_2) && num_is_immortal(zero) && num_is_zero(zero) &&
              num_is_immortal(half) && num_eq(half, NUM_HALF) && num_is_immortal(quarter) &&
              num_eq(quarter, NUM_SQRT2_OVER_TWO) && num_is_zero(cardinal) && num_is_exact(cancelled) &&
              num_is_zero(cancelled) && num_is_exact(ratio) && num_eq(ratio, NUM_TWO) && num_is_zero(hyperbolic);
    test_detail_output("identity controls: offsets=%d/%d/%d; inverse aliases=%d/%d/%d; named outputs=%d/%d/%d; "
                        "sum=%d; cancellation=%d/%d; ratio=%d/%d; imaginary angle=%d",
                        !num_is_zero(residual) && num_get_sign(residual) < 0, !num_is_zero(ordinary),
                        !num_is_zero(small) && num_get_sign(small) > 0,
                        num_is_immortal(a) && num_eq(a, NUM_PI_4), num_is_immortal(b) && num_eq(b, NUM_PI_2),
                        num_is_immortal(c) && num_eq(c, NUM_PI_2), num_is_immortal(zero) && num_is_zero(zero),
                        num_is_immortal(half) && num_eq(half, NUM_HALF),
                        num_is_immortal(quarter) && num_eq(quarter, NUM_SQRT2_OVER_TWO), num_is_zero(cardinal),
                        num_is_exact(cancelled), num_is_zero(cancelled), num_is_exact(ratio), num_eq(ratio, NUM_TWO),
                        num_is_zero(hyperbolic));
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "special values return native constants while genuine offsets and approximate π stay numerical");
}

/* Stateful checks exercise per-handle metadata, including immutable constants and lossless saved values. */
static void number_result_display_controls(void)
{
    NUM_SCOPE(scope);
    number_t five = num_create_from_long(5), ten = num_create_from_long(10);
    number_t cosine = num_cos(NUM_ZERO), factorial = num_factorial(5), gamma = num_gamma(five);
    number_t fibonacci = num_fibonacci(10), partition = num_partition(five);
    number_t two = num_create_from_long(2), three = num_create_from_long(3);
    number_t floating_two = num_create_from_double(2), floating_three = num_create_from_double(3);
    number_t magnitude = num_abs(num_create_from_string("3+4i"));
    const struct { number_t value; num_display_t display; long expected; } cases[] = {
        [ 0] = {cosine,                               NUM_DISPLAY_FLOATING,   1},
        [ 1] = {factorial,                            NUM_DISPLAY_EXACT,    120},
        [ 2] = {gamma,                                NUM_DISPLAY_FLOATING,  24},
        [ 3] = {fibonacci,                            NUM_DISPLAY_EXACT,     55},
        [ 4] = {partition,                            NUM_DISPLAY_EXACT,      7},
        [ 5] = {num_add(cosine, NUM_ONE),              NUM_DISPLAY_FLOATING,   2},
        [ 6] = {num_mul(cosine, NUM_ZERO),             NUM_DISPLAY_FLOATING,   0},
        [ 7] = {num_neg(cosine),                       NUM_DISPLAY_FLOATING,  -1},
        [ 8] = {num_inv(cosine),                       NUM_DISPLAY_FLOATING,   1},
        [ 9] = {num_floor(num_div(ten, gamma)),        NUM_DISPLAY_EXACT,      0},
        [10] = {num_cos(NUM_PI),                       NUM_DISPLAY_FLOATING,  -1},
        [11] = {num_pow(two, three),                   NUM_DISPLAY_EXACT,      8},
        [12] = {num_pow(two, floating_three),          NUM_DISPLAY_FLOATING,   8},
        [13] = {num_pow(floating_two, three),          NUM_DISPLAY_FLOATING,   8},
        [14] = {num_pow(floating_two, floating_three), NUM_DISPLAY_FLOATING,   8},
        [15] = {num_pow(cosine, three),                NUM_DISPLAY_FLOATING,   1},
        [16] = {num_pow_int(cosine, 3),                NUM_DISPLAY_FLOATING,   1},
        [17] = {magnitude,                            NUM_DISPLAY_FLOATING,   5},
    };
    bool ok = num_is_exact(cosine) && num_is_immortal(cosine) && num_eq(cosine, NUM_ONE) &&
              num_display_kind(NUM_ONE) == NUM_DISPLAY_EXACT;
    for (size_t i = 0; i < sizeof cases / sizeof *cases; ++i) {
        number_t expected = num_create_from_long(cases[i].expected), copy = num_clone(cases[i].value);
        number_t precise = num_const_prec(cases[i].value, 512);
        string_t *record = number_storage_encode(cases[i].value);
        number_t loaded = record ? number_storage_decode(record) : NUM_NAN;
        ok = num_eq(cases[i].value, expected) && num_display_kind(cases[i].value) == cases[i].display &&
             num_display_kind(copy) == cases[i].display && num_display_kind(precise) == cases[i].display &&
             num_eq(loaded, expected) && num_display_kind(loaded) == cases[i].display && ok;
        test_detail_output("display control %zu: original=%d, clone=%d, widened=%d, saved=%d; expected=%d; equal=%d/%d",
                            i, num_display_kind(cases[i].value), num_display_kind(copy), num_display_kind(precise),
                            num_display_kind(loaded), cases[i].display, num_eq(cases[i].value, expected),
                            num_eq(loaded, expected));
        string_free(record);
    }
    number_t rational_power = num_pow(two, NUM_NEG_ONE);
    number_t root = num_pow(two, NUM_HALF);
    number_t decimal = num_create_from_string("79.33737502024936792276359287711622819061324674312003087844");
    number_t mixed = num_add(NUM_HALF, num_mul(NUM_I, decimal));
    number_t exact_complex = num_add(NUM_HALF, num_mul(NUM_I, NUM_ONE_THIRD));
    string_t *mixed_record = number_storage_encode(mixed);
    number_t mixed_copy = mixed_record ? number_storage_decode(mixed_record) : NUM_NAN;
    number_t tagged_mixed = num_add(cosine, num_mul(NUM_I, NUM_ONE_THIRD));
    string_t *tagged_record = number_storage_encode(tagged_mixed);
    number_t tagged_copy = tagged_record ? number_storage_decode(tagged_record) : NUM_NAN;
    ok = num_eq(rational_power, NUM_HALF) && num_is_exact(rational_power) &&
         num_display_kind(rational_power) == NUM_DISPLAY_EXACT && num_display_kind(root) == NUM_DISPLAY_FLOATING &&
         num_display_kind(mixed) == NUM_DISPLAY_MIXED && !num_is_exact(mixed) && num_is_exact(exact_complex) &&
         num_component_display(mixed, false) == NUM_DISPLAY_EXACT &&
         num_component_display(mixed, true) == NUM_DISPLAY_FLOATING &&
         num_display_kind(mixed_copy) == NUM_DISPLAY_MIXED && num_eq(mixed_copy, mixed) &&
         num_is_exact(tagged_mixed) && num_display_kind(tagged_mixed) == NUM_DISPLAY_MIXED &&
         num_component_display(tagged_copy, false) == NUM_DISPLAY_FLOATING &&
         num_component_display(tagged_copy, true) == NUM_DISPLAY_EXACT && num_eq(tagged_copy, tagged_mixed) && ok;
    test_detail_output("display controls: rational power=%d/%d/%d; root=%d; mixed=%d/%d/%d/%d/%d; "
                        "mixed copy=%d/%d; tagged=%d/%d/%d/%d/%d",
                        num_eq(rational_power, NUM_HALF), num_is_exact(rational_power), num_display_kind(rational_power),
                        num_display_kind(root), num_display_kind(mixed), !num_is_exact(mixed),
                        num_is_exact(exact_complex), num_component_display(mixed, false), num_component_display(mixed, true),
                        num_display_kind(mixed_copy), num_eq(mixed_copy, mixed), num_is_exact(tagged_mixed),
                        num_display_kind(tagged_mixed), num_component_display(tagged_copy, false),
                        num_component_display(tagged_copy, true), num_eq(tagged_copy, tagged_mixed));
    string_free(mixed_record);
    string_free(tagged_record);
    TEST_ASSERT_TRUE(ok, "native display categories survive copies, precision, arithmetic and storage without changing values");
}

void run_number_constant_tests(void)
{
    TEST_RUN_SUBTEST(test_constant_shutdown_lifetimes, NULL);
    test_run_database_cases(__FILE__, __LINE__, "number.angles", "tests.run_number_constant_tests.angles",
                            number_angle_case);
    number_angle_identity_controls();
    number_result_display_controls();
    printf(C_CYAN "Testing named constants and decimal powers...\n" C_RESET);

    {
        size_t saved = num_get_default_prec_bits();
        const number_t constants[] = {NUM_PI, NUM_PI_6, NUM_SQRT3};
        bool ok = true;
        for (size_t i = 0u; i < sizeof constants / sizeof *constants; ++i) {
            num_set_default_prec_bits(96u);
            number_t low = num_const_prec(constants[i], 96u), shared = num_clone(constants[i]);
            (void)num_get_prec_bits(shared);
            num_set_default_prec_bits(2048u);
            number_t high = num_clone(constants[i]), reference = num_const_prec(constants[i], 2048u);
            number_t retained = num_clone(low);
            ok = ok && num_get_prec_bits(high) >= 2048u && num_get_prec_bits(retained) == 96u &&
                 num_eq(high, reference) && num_eq(retained, low);
            num_set_default_prec_bits(96u);
            ok = ok && num_get_prec_bits(shared) == 96u && num_get_prec_bits(reference) == 2048u;
            num_destroy(&retained);
            num_destroy(&reference);
            num_destroy(&high);
            num_destroy(&low);
            num_destroy(&shared);
        }
        num_set_default_prec_bits(saved);
        ASSERT_TRUE(ok);
    }

    {
        const size_t precisions[] = {64u, 128u, 512u};
        const char *aliases[] = {"sqrt_pi_over_two", "sqrt(pi/2)", "sqrt(@pi/2)", "√(π/2)"};
        for (size_t i = 0u; i < sizeof precisions / sizeof *precisions; ++i) {
            number_t pi = num_const_prec(NUM_PI, precisions[i]);
            number_t half_pi = num_div(pi, NUM_TWO);
            number_t expected = num_sqrt(half_pi);
            number_t actual = num_const_prec(NUM_SQRT_PI_OVER_TWO, precisions[i]);
            ASSERT_NUMBER_EQ(actual, expected);
            num_destroy(&actual);
            num_destroy(&expected);
            num_destroy(&half_pi);
            num_destroy(&pi);
        }
        for (size_t i = 0u; i < sizeof aliases / sizeof *aliases; ++i) {
            number_t parsed = num_create_from_string(aliases[i]);
            ASSERT_NUMBER_EQ(parsed, NUM_SQRT_PI_OVER_TWO);
            assert_number_string_prefix("sqrt(pi/2) alias", parsed, "1.253314137315500251207882642405");
            num_destroy(&parsed);
        }
    }

    {
        number_t pi = NUM_PI;
        number_t e = NUM_E;
        number_t gamma = NUM_EULER_MASCHERONI;
        number_t phi = NUM_PHI;
        number_t i = NUM_I;
        number_t sqrt3 = NUM_SQRT3;
        number_t million = num_pow10(6);
        number_t sin_pi_6 = num_sin(NUM_PI_6);
        number_t sin_pi_4 = num_sin(NUM_PI_4);
        number_t sin_pi_3 = num_sin(NUM_PI_3);
        number_t sin_pi_2 = num_sin(NUM_PI_2);
        number_t cos_pi_6 = num_cos(NUM_PI_6);
        number_t cos_pi_4 = num_cos(NUM_PI_4);
        number_t cos_pi_3 = num_cos(NUM_PI_3);
        number_t cos_pi_2 = num_cos(NUM_PI_2);
        number_t cos_3pi_4 = num_cos(NUM_3PI_4);
        number_t tan_pi_6 = num_tan(NUM_PI_6);
        number_t tan_pi_4 = num_tan(NUM_PI_4);
        number_t tan_pi_3 = num_tan(NUM_PI_3);
        number_t tan_3pi_4 = num_tan(NUM_3PI_4);
        number_t tan_pi_2 = num_tan(NUM_PI_2);
        number_t pi_over_two = num_div(NUM_PI, NUM_TWO);
        number_t tan_pi_over_two = num_tan(pi_over_two);
        number_t neg_pi_2 = num_neg(NUM_PI_2);
        number_t tan_neg_pi_2 = num_tan(neg_pi_2);
        number_t sin_pi_6_pair = NUM_ZERO;
        number_t cos_pi_6_pair = NUM_ZERO;
        number_t i_pi_6 = num_mul(NUM_I, NUM_PI_6);
        number_t i_pi_3 = num_mul(NUM_I, NUM_PI_3);
        number_t i_pi_4 = num_mul(NUM_I, NUM_PI_4);
        number_t i_3pi_4 = num_mul(NUM_I, NUM_3PI_4);
        number_t sinh_i_pi_6 = num_sinh(i_pi_6);
        number_t cosh_i_pi_3 = num_cosh(i_pi_3);
        number_t tanh_i_pi_4 = num_tanh(i_pi_4);
        number_t tanh_i_3pi_4 = num_tanh(i_3pi_4);
        number_t sinh_i_pi_3_pair = NUM_ZERO;
        number_t cosh_i_pi_3_pair = NUM_ZERO;
        number_t i_half_sqrt3 = num_mul(NUM_I, NUM_SQRT3_OVER_TWO);
        number_t half_sqrt2 = NUM_SQRT2_OVER_TWO;
        number_t half_sqrt3 = NUM_SQRT3_OVER_TWO;
        number_t neg_half_sqrt2 = num_neg(NUM_SQRT2_OVER_TWO);
        number_t inv_sqrt3 = num_div(NUM_ONE, NUM_SQRT3);
        number_t i_half = num_mul(NUM_I, NUM_HALF);
        number_t i_value = NUM_I;
        number_t neg_i = NUM_NEG_I;

        assert_number_string_prefix("NUM_PI", pi, "3.141592653589793238462643383279");
        assert_number_string_prefix("NUM_E", e, "2.718281828459045235360287471352");
        assert_number_string_prefix("NUM_EULER_MASCHERONI", gamma, "0.577215664901532860606512090082");
        assert_number_string_prefix("NUM_PHI", phi, "1.618033988749894848204586834365");
        assert_number_string_prefix("NUM_SQRT3", sqrt3, "1.732050807568877293527446341505");
        assert_number_string_prefix("NUM_SQRT2_OVER_TWO", half_sqrt2, "0.707106781186547524400844362104");
        assert_number_string_prefix("NUM_SQRT3_OVER_TWO", half_sqrt3, "0.866025403784438646763723170752");
        assert_number_string_prefix("NUM_NEG_PI_2", NUM_NEG_PI_2, "-1.570796326794896619231321691639");
        assert_number_string("NUM_I", i, "i");
        assert_number_string("NUM_NEG_I", neg_i, "-i");
        assert_number_string("num_pow10(6)", million, "1000000");

        ASSERT_TRUE(num_is_real(pi));
        ASSERT_TRUE(num_is_real(e));
        ASSERT_TRUE(num_is_real(gamma));
        ASSERT_TRUE(num_is_real(phi));
        ASSERT_TRUE(num_is_real(sqrt3));
        ASSERT_TRUE(!num_is_real(i));
        ASSERT_TRUE(!num_is_exact(pi));
        ASSERT_TRUE(!num_is_exact(e));
        ASSERT_TRUE(!num_is_exact(gamma));
        ASSERT_TRUE(!num_is_exact(phi));
        ASSERT_TRUE(num_get_prec_bits(pi) > 0u);
        ASSERT_EQ_INT((int)num_get_prec_bits(phi), (int)num_get_default_prec_bits());
        ASSERT_NUMBER_EQ(sin_pi_6, NUM_HALF);
        ASSERT_NUMBER_EQ(sin_pi_4, half_sqrt2);
        ASSERT_NUMBER_EQ(sin_pi_3, half_sqrt3);
        ASSERT_NUMBER_EQ(sin_pi_2, NUM_ONE);
        ASSERT_NUMBER_EQ(cos_pi_6, half_sqrt3);
        ASSERT_NUMBER_EQ(cos_pi_4, half_sqrt2);
        ASSERT_NUMBER_EQ(cos_pi_3, NUM_HALF);
        ASSERT_NUMBER_EQ(cos_pi_2, NUM_ZERO);
        ASSERT_NUMBER_EQ(cos_3pi_4, neg_half_sqrt2);
        ASSERT_NUMBER_EQ(tan_pi_6, inv_sqrt3);
        ASSERT_NUMBER_EQ(tan_pi_4, NUM_ONE);
        ASSERT_NUMBER_EQ(tan_pi_3, NUM_SQRT3);
        ASSERT_NUMBER_EQ(tan_3pi_4, NUM_NEG_ONE);
        ASSERT_NUMBER_EQ(tan_pi_over_two, NUM_INF);
        ASSERT_NUMBER_EQ(neg_pi_2, NUM_NEG_PI_2);
        ASSERT_NUMBER_EQ(tan_pi_2, NUM_INF);
        ASSERT_NUMBER_EQ(tan_neg_pi_2, NUM_NINF);
        ASSERT_EQ_INT(num_sincos(NUM_PI_6, &sin_pi_6_pair, &cos_pi_6_pair), 0);
        ASSERT_NUMBER_EQ(sin_pi_6_pair, NUM_HALF);
        ASSERT_NUMBER_EQ(cos_pi_6_pair, half_sqrt3);
        ASSERT_NUMBER_EQ(sinh_i_pi_6, i_half);
        ASSERT_NUMBER_EQ(cosh_i_pi_3, NUM_HALF);
        ASSERT_NUMBER_EQ(tanh_i_pi_4, i_value);
        ASSERT_NUMBER_EQ(tanh_i_3pi_4, neg_i);
        ASSERT_EQ_INT(num_sinhcosh(i_pi_3, &sinh_i_pi_3_pair, &cosh_i_pi_3_pair), 0);
        ASSERT_NUMBER_EQ(sinh_i_pi_3_pair, i_half_sqrt3);
        ASSERT_NUMBER_EQ(cosh_i_pi_3_pair, NUM_HALF);

        num_destroy(&pi);
        num_destroy(&e);
        num_destroy(&gamma);
        num_destroy(&phi);
        num_destroy(&sqrt3);
        num_destroy(&i);
        num_destroy(&million);
        num_destroy(&sin_pi_6);
        num_destroy(&sin_pi_4);
        num_destroy(&sin_pi_3);
        num_destroy(&sin_pi_2);
        num_destroy(&cos_pi_6);
        num_destroy(&cos_pi_4);
        num_destroy(&cos_pi_3);
        num_destroy(&cos_pi_2);
        num_destroy(&cos_3pi_4);
        num_destroy(&tan_pi_6);
        num_destroy(&tan_pi_4);
        num_destroy(&tan_pi_3);
        num_destroy(&tan_3pi_4);
        num_destroy(&tan_pi_2);
        num_destroy(&pi_over_two);
        num_destroy(&tan_pi_over_two);
        num_destroy(&neg_pi_2);
        num_destroy(&tan_neg_pi_2);
        num_destroy(&sin_pi_6_pair);
        num_destroy(&cos_pi_6_pair);
        num_destroy(&i_pi_6);
        num_destroy(&i_pi_3);
        num_destroy(&i_pi_4);
        num_destroy(&i_3pi_4);
        num_destroy(&sinh_i_pi_6);
        num_destroy(&cosh_i_pi_3);
        num_destroy(&tanh_i_pi_4);
        num_destroy(&tanh_i_3pi_4);
        num_destroy(&sinh_i_pi_3_pair);
        num_destroy(&cosh_i_pi_3_pair);
        num_destroy(&i_half_sqrt3);
        num_destroy(&half_sqrt2);
        num_destroy(&half_sqrt3);
        num_destroy(&neg_half_sqrt2);
        num_destroy(&inv_sqrt3);
        num_destroy(&i_half);
        num_destroy(&i_value);
        num_destroy(&neg_i);
    }

    {
        number_t parsed_pi = num_create_from_string("@pi");
        number_t parsed_gamma = num_create_from_string("@gamma");
        number_t parsed_phi = num_create_from_string("@phi");
        number_t parsed_sqrt2 = num_create_from_string("sqrt2");
        number_t parsed_inf = num_create_from_string("inf");
        number_t parsed_bad_sqrt2 = num_create_from_string("@sqrt2");
        number_t parsed_bad_inf = num_create_from_string("@inf");
        number_t named = NUM_NAN;
        string_t *pi_text;
        string_t *bad_sqrt2_text;
        string_t *bad_inf_text;

        ASSERT_TRUE(strcmp(num_constant_name(NUM_PI), "π") == 0);
        ASSERT_TRUE(strcmp(num_constant_name(NUM_EULER_MASCHERONI), "γ") == 0);
        ASSERT_TRUE(strcmp(num_constant_name(NUM_SQRT2), "√2") == 0);
        ASSERT_TRUE(strcmp(num_constant_name(NUM_I), "i") == 0);

        ASSERT_TRUE(num_constant_value("@pi", &named));
        ASSERT_NUMBER_EQ(named, NUM_PI);
        num_destroy(&named);
        ASSERT_TRUE(num_constant_value("gamma", &named));
        ASSERT_NUMBER_EQ(named, NUM_EULER_MASCHERONI);
        num_destroy(&named);
        ASSERT_TRUE(num_constant_value("sqrt2", &named));
        ASSERT_NUMBER_EQ(named, NUM_SQRT2);
        num_destroy(&named);
        ASSERT_TRUE(!num_constant_value("@sqrt2", &named));
        ASSERT_TRUE(!num_constant_value("@inf", &named));

        pi_text = string_new_with("π");
        ASSERT_TRUE(pi_text != NULL);
        ASSERT_TRUE(num_constant_value_text(pi_text, &named));
        ASSERT_NUMBER_EQ(named, NUM_PI);
        num_destroy(&named);
        string_free(pi_text);

        ASSERT_NUMBER_EQ(parsed_pi, NUM_PI);
        ASSERT_NUMBER_EQ(parsed_gamma, NUM_EULER_MASCHERONI);
        ASSERT_NUMBER_EQ(parsed_phi, NUM_PHI);
        ASSERT_NUMBER_EQ(parsed_sqrt2, NUM_SQRT2);
        ASSERT_NUMBER_EQ(parsed_inf, NUM_INF);

        bad_sqrt2_text = num_to_string(parsed_bad_sqrt2);
        bad_inf_text = num_to_string(parsed_bad_inf);
        ASSERT_TRUE(bad_sqrt2_text == NULL);
        ASSERT_TRUE(bad_inf_text == NULL);

        string_free(bad_sqrt2_text);
        string_free(bad_inf_text);
        num_destroy(&parsed_pi);
        num_destroy(&parsed_gamma);
        num_destroy(&parsed_phi);
        num_destroy(&parsed_sqrt2);
        num_destroy(&parsed_inf);
        num_destroy(&parsed_bad_sqrt2);
        num_destroy(&parsed_bad_inf);
    }
}
