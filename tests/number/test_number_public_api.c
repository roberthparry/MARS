/**
 * @file test_number_public_api.c
 * @brief Generic number public-contract regressions.
 *
 * Checks common construction, access and operation behaviour exposed by number-t.h. These assertions protect
 * caller-visible semantics independently of backend-specific details.
 *
 * Used by the project test harness for regression verification. Select cases through tests/test_config.json and
 * run suites sequentially; this source is not part of the installed library.
 */

#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string-t.h"
#define MARS_SHARED_NUMBER_STORAGE_INTERNAL_ACCESS
#include "number_storage_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_number.h"
#define MARS_TEST_NUMBER_ARITHMETIC_ORACLES_INTERNAL_ACCESS
#include "test_number_arithmetic_oracles.h"

static void test_general_root_case(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved = num_get_default_prec_bits(), count = 0;
    bool prepared = num_set_default_prec_bits(row->precision) == 0;
    string_t **parts = string_split(row->input, ";", &count);
    NUM_SCOPE(scope);
    number_t value = count == 2 ? num_create_from_string(string_c_str(parts[0])) : (number_t){0};
    number_t order = count == 2 ? num_create_from_string(string_c_str(parts[1])) : (number_t){0};
    number_t before = num_clone(value), before_order = num_clone(order);
    errno = 0;
    number_t result = num_root(value, order);
    int error = errno;
    bool domain = !strcmp(string_c_str(row->operation), "domain");
    number_t expected = num_create_from_string(string_c_str(row->expected));
    number_t difference = num_sub(result, expected), magnitude = num_abs(expected);
    number_t tolerance = num_ldexp(NUM_ONE, -(int)row->precision + 8);
    number_t scaled = num_mul(tolerance, num_gt(magnitude, NUM_ONE) ? magnitude : NUM_ONE);
    number_t distance = num_abs(difference);
    bool matches = domain ? !num_is_valid(result) && error == EDOM :
        num_is_finite(result) && num_le(distance, scaled);
    if (!matches) {
        string_t *text = num_to_string(result);
        fprintf(stderr, "%s: root(%s) -> %s; expected %s (errno %d)\n", string_c_str(row->name),
                string_c_str(row->input), text ? string_c_str(text) : "invalid", string_c_str(row->expected), error);
        string_free(text);
    }
    bool retained_order = num_eq(order, before_order) || (num_is_nan(order) && num_is_nan(before_order));
    TEST_ASSERT_TRUE(prepared && count == 2 && matches, "general principal roots match independent MPC values");
    TEST_ASSERT_TRUE(num_eq(value, before) && retained_order && num_get_default_prec_bits() == row->precision,
                     "root evaluation preserves both operands and the selected precision");
    string_split_free(parts, count);
    num_set_default_prec_bits(saved);
}

static void test_scoped_payload_index(void)
{
    enum { count = 4096 };
    number_t *values = calloc(count, sizeof(*values));
    num_scope_t *outer = num_scope_enter();
    TEST_ASSERT_TRUE(values && outer, "allocate a large numeric ownership scope");
    if (!values || !outer) {
        num_scope_leave(&outer);
        free(values);
        return;
    }
    const char *inputs[] = {"1.125", "7/9", "123456789012345678901", "1.125+0.25i"};
    for (unsigned pass = 0; pass < 2; ++pass) {
        bool ok = true;
        for (unsigned i = 0; i < count; ++i) {
            values[i] = num_create_from_string(inputs[i % 4]);
            ok = ok && num_is_finite(values[i]);
        }
        num_scope_t *inner = num_scope_enter();
        ok = ok && inner;
        for (unsigned i = 0; inner && i < 128; ++i) {
            number_t clone = num_clone(values[(i * 5) % count]);
            ok = ok && num_eq(clone, values[(i * 5) % count]);
            if (i & 1)
                num_destroy(&clone);
        }
        num_scope_leave(&inner);
        /* The odd stride visits every slot, independently of allocation and cleanup order. */
        for (unsigned i = 0; i < count; ++i) {
            unsigned slot = (i * 2053u) % count;
            ok = ok && num_is_finite(values[slot]);
            num_destroy(&values[slot]);
        }
        TEST_ASSERT_TRUE(ok, "nested scopes preserve parent payloads and remove reused pointer keys exactly once");
    }
    number_t third = num_create_from_string("1/3"), sixth = num_create_from_string("1/6");
    number_t detached = num_scope_detach(num_add(third, sixth));
    num_scope_leave(&outer);
    assert_number_string("detached result after indexed scope cleanup", detached, "½");
    num_destroy(&detached);
    free(values);
}

/* Exercise scalar construction, ownership and public arithmetic contracts. */
static void test_immortal_output_owners(void)
{
    NUM_SCOPE(scope);
    number_t outputs[3] = {NUM_NAN, NUM_NAN, NUM_NAN};
    number_t seventeen = num_create_from_long(17), five = num_create_from_long(5);
    TEST_ASSERT_TRUE(num_divmod(seventeen, five, outputs, outputs + 1) == 0 &&
                     num_eq(outputs[0], num_create_from_long(3)) && num_eq(outputs[1], NUM_TWO),
                     "distinct division destinations may start as aliases of an immortal constant");
    num_destroy(outputs);
    num_destroy(outputs + 1);
    outputs[0] = outputs[1] = NUM_NAN;
    TEST_ASSERT_TRUE(num_divmod_round(num_neg(seventeen), five, NUMBER_FLOOR, outputs, outputs + 1) == 0 &&
                     num_eq(outputs[0], num_create_from_long(-4)) && num_eq(outputs[1], num_create_from_long(3)),
                     "rounded division accepts distinct immortal-initialised outputs");
    num_destroy(outputs);
    num_destroy(outputs + 1);
    outputs[0] = outputs[1] = NUM_NAN;
    number_t fraction = num_div(five, num_create_from_long(7));
    TEST_ASSERT_TRUE(num_get_fraction_parts(fraction, outputs, outputs + 1) &&
                     num_eq(outputs[0], five) && num_eq(outputs[1], num_create_from_long(7)),
                     "fraction extraction accepts distinct immortal-initialised outputs");
    num_destroy(outputs);
    num_destroy(outputs + 1);
    outputs[0] = outputs[1] = NUM_NAN;
    number_t thirty = num_create_from_long(30), twenty_one = num_create_from_long(21);
    TEST_ASSERT_TRUE(num_gcdext(thirty, twenty_one, outputs, outputs + 1, outputs + 2) == 0 &&
                     num_eq(outputs[0], num_create_from_long(3)) &&
                     num_eq(num_add(num_mul(thirty, outputs[1]), num_mul(twenty_one, outputs[2])), outputs[0]),
                     "extended GCD treats three immortal aliases as independent destinations");
    for (size_t i = 0; i < 3; ++i)
        num_destroy(outputs + i);
    outputs[0] = NUM_NAN;
    TEST_ASSERT_TRUE(num_divmod(seventeen, five, outputs, outputs) != 0 && num_is_nan(outputs[0]),
                     "one destination passed twice remains rejected without mutation");
}

static void test_exact_power_float_exponents(void)
{
    NUM_SCOPE(scope);
    number_t two = num_create_from_double(2), half = num_create_from_double(0.5);
    number_t quarter = num_create_from_double(0.25), eighth = num_create_from_double(0.125);
    number_t square = num_pow(num_create_from_long(3), two);
    number_t root = num_pow(num_create_from_long(9), half);
    number_t fourth = num_pow(num_create_from_long(16), quarter);
    number_t last = num_pow(num_create_from_long(256), eighth);
    TEST_ASSERT_TRUE(num_is_exact(square) && num_eq(square, num_create_from_long(9)) &&
                     num_is_exact(root) && num_eq(root, num_create_from_long(3)) &&
                     num_is_exact(fourth) && num_eq(fourth, NUM_TWO) &&
                     num_is_exact(last) && num_eq(last, NUM_TWO),
                     "exact bases retain exact integer powers and perfect power-of-two roots with floating exponents");
    number_t base = num_create_from_long(484), negative_one = num_create_from_double(-1);
    number_t reciprocal = num_pow(base, negative_one);
    TEST_ASSERT_TRUE(num_is_exact(reciprocal) && num_eq(reciprocal, num_inv(base)),
                     "a floating minus-one exponent retains the exact reciprocal");
    number_t ordinary = num_pow(num_create_from_long(4), num_create_from_double(2.5));
    TEST_ASSERT_TRUE(num_is_finite(ordinary) && !num_is_exact(ordinary) &&
                     num_eq(ordinary, num_create_from_long(32)),
                     "other floating exponents retain ordinary numerical evaluation");
}

static void test_named_comparison_precision(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(128);
    number_t source = num_create_from_string("1+i"), argument = num_arg(source);
    number_t quarter_pi = num_div(NUM_PI, num_create_from_long(4));
    bool ok = num_eq(argument, quarter_pi) && num_cmp(argument, quarter_pi) == 0;
    number_t wider = num_const_prec(NUM_PI, 512);
    number_t adjacent = num_add(argument, num_ldexp(NUM_ONE, -127));
    ok = ok && num_is_valid(wider) && num_eq(argument, quarter_pi) && num_cmp(argument, quarter_pi) == 0 &&
         !num_eq(adjacent, quarter_pi) && num_gt(adjacent, quarter_pi);
    number_t captured = num_const_prec(NUM_E, 53), reference = num_const_prec(NUM_E, 256);
    number_t point = num_create_from_double(num_to_double(captured));
    ok = !num_set_prec_bits(&point, 256) && ok;
    number_t difference = num_sub(captured, reference), point_difference = num_sub(point, reference);
    ok = !num_is_zero(difference) && num_eq(difference, point_difference) && ok;
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "constant cache growth preserves snapshot arithmetic, point comparisons and adjacent values");
}

static void test_mixed_comparison_precision(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(128);
    number_t exact = num_create_from_frac(2, 5), point = num_create_from_string("0.4");
    number_t next = num_add(point, num_ldexp(NUM_ONE, -128));
    number_t neighbour = num_add(exact, num_ldexp(NUM_ONE, -256));
    bool ok = num_eq(point, exact) && num_eq(exact, point) && num_cmp(point, exact) == 0 &&
              num_gt(next, exact) && !num_eq(next, exact) && num_gt(neighbour, exact) && !num_eq(neighbour, exact);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "mixed relations capture exact operands once while exact-only neighbours remain distinct");
}

static void test_named_reciprocal_identity(void)
{
    NUM_SCOPE(scope);
    number_t reciprocal = num_div(NUM_NEG_ONE, NUM_E);
    number_t principal = num_lambert_W0(reciprocal), lower = num_lambert_Wm1(reciprocal);
    number_t inverse = num_inv(NUM_E), logarithm = num_div(NUM_ONE, NUM_LN2);
    TEST_ASSERT_TRUE(num_is_finite(principal) && num_eq(principal, NUM_NEG_ONE) &&
                     num_is_finite(lower) && num_eq(lower, NUM_NEG_ONE) &&
                     num_constant_name(reciprocal) && num_constant_name(inverse) && num_constant_name(logarithm),
                     "exact named reciprocal arithmetic retains catalogue identities at both Lambert branches");
}

static bool native_record_roundtrip(number_t source)
{
    string_t *record = number_storage_encode(source);
    number_t restored = record ? number_storage_decode(record) : NUM_NAN;
    string_t *encoded = number_storage_encode(restored);
    number_t a = num_const_prec(source, 2048), b = num_const_prec(restored, 2048);
    bool ok = record && encoded && !string_compare(record, encoded) && num_eq(a, b);
    string_free(encoded);
    string_free(record);
    num_destroy(&a); num_destroy(&b); num_destroy(&restored);
    return ok;
}

static void test_native_pair_capture(void)
{
    NUM_SCOPE(scope);
    const qfloat_t sources[] = {QF_PI, QF_E, {1, 0x1p-200}, {0x1p900, 0x1p-900}};
    for (size_t i = 0; i < sizeof sources / sizeof *sources; ++i) {
        number_t source = num_create_from_qfloat(sources[i]), clone = num_clone(source);
        number_t wide = num_const_prec(clone, 2048);
        number_t high = num_const_prec(num_create_from_double(sources[i].hi), 2048);
        number_t low = num_const_prec(num_create_from_double(sources[i].lo), 2048);
        number_t expected = num_add(high, low);
        number_t complex = num_create_from_qcomplex((qcomplex_t){sources[i], sources[i]});
        number_t copied = num_clone(complex), real = num_real_part(copied), imaginary = num_imag_part(copied);
        number_t negative = num_neg(source), positive = num_neg(negative);
        TEST_ASSERT_TRUE(num_get_prec_bits(source) == 106 && num_eq(wide, expected) &&
                         num_eq(num_const_prec(positive, 2048), expected) &&
                         num_eq(num_const_prec(real, 2048), expected) &&
                         num_eq(num_const_prec(imaginary, 2048), expected),
                         "native pairs retain both complete supplied components through scalar and complex cloning");
        TEST_ASSERT_TRUE(native_record_roundtrip(source) && native_record_roundtrip(negative) &&
                         native_record_roundtrip(complex),
                         "native pair records preserve every supplied scalar and complex bit beyond the working budget");
    }
}

static void test_dyadic_angle_provenance(void)
{
    NUM_SCOPE(scope);
    number_t two = num_create_from_double(2), half = num_create_from_qfloat(QF_HALF);
    number_t turn = num_mul(two, NUM_PI), quarter = num_mul(NUM_PI, half);
    number_t phase = num_div(num_mul(NUM_I, NUM_PI), two), exponential = num_exp(phase);
    TEST_ASSERT_TRUE(num_is_zero(num_sin(turn)) && num_is_one(num_sin(quarter)) && num_eq(exponential, NUM_I),
                     "ordinary stored dyadic coefficients retain exact named-angle identities");
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(256);
    number_t height = num_div(num_mul(NUM_TWO, num_log(NUM_TWO)), NUM_PI);
    number_t exponent = num_create_from_parts(num_create_from_long(4), num_neg(height));
    number_t bases[] = {num_clone(NUM_I), num_neg(NUM_I),
        num_create_from_parts(num_create_from_double(0), num_create_from_double(1)),
        num_create_from_parts(num_create_from_double(0), num_create_from_double(-1))};
    number_t tolerance = num_create_from_string("1e-70");
    for (size_t i = 0; i < sizeof bases / sizeof *bases; ++i) {
        number_t power = i % 2 ? num_conj(exponent) : num_clone(exponent);
        number_t result = num_pow(bases[i], power), imaginary = num_imag_part(result);
        number_t error = num_abs(num_sub(result, NUM_TWO));
        TEST_ASSERT_TRUE(num_is_finite(result) && num_is_zero(imaginary) && num_lt(error, tolerance),
                         "unit-axis powers preserve proved zero phases with exact and captured floating components");
    }
    number_t neighbour = num_create_from_parts(num_ldexp(NUM_ONE, -80), NUM_ONE);
    number_t nearby = num_pow(neighbour, exponent), nearby_imaginary = num_imag_part(nearby);
    TEST_ASSERT_TRUE(num_is_finite(nearby) && !num_is_zero(nearby_imaginary),
                     "a neighbouring non-axis power retains its nonzero phase");
    num_set_default_prec_bits(saved);
}

static void test_exact_radical_identity(void)
{
    NUM_SCOPE(scope);
    size_t saved = num_get_default_prec_bits();
    number_t root = num_sqrt(num_create_from_long(3));
    number_t widened = num_const_prec(root, 2048);
    number_t reference = num_const_prec(NUM_SQRT3, 2048);
    number_t reciprocal = num_div(NUM_ONE, num_sqrt(NUM_TWO));
    TEST_ASSERT_TRUE(num_eq(widened, reference) && num_eq(reciprocal, NUM_SQRT_HALF),
                     "proven exact radicands preserve named roots and their reciprocal identity");
    number_t point = num_create_from_double(1.25);
    TEST_ASSERT_TRUE(num_set_prec_bits(&point, 106) == 0, "select an ordinary scoped root's stored precision");
    number_t rounded = num_sqrt(point), residual = num_abs(num_sub(num_sqr(rounded), point));
    TEST_ASSERT_TRUE(num_get_prec_bits(rounded) == 106 && !num_is_exact(rounded) &&
                     num_lt(residual, num_ldexp(NUM_ONE, -103)) && native_record_roundtrip(rounded),
                     "an ordinary one-word root retains its scope, precision and serialised value");
    TEST_ASSERT_TRUE(num_get_default_prec_bits() == saved, "root evaluation leaves the working policy unchanged");
}

/* Stored cut-side fixtures exercise exact and floating sources under every hardware rounding direction. */
static void test_reciprocal_real_axis_case(const void *data)
{
    const test_database_case_t *row = data;
    size_t saved_precision = num_get_default_prec_bits();
    int saved_rounding = fegetround();
    bool prepared = num_set_default_prec_digits(row->precision) == 0;
    TEST_ASSERT_TRUE(prepared, "select the stored reciprocal-axis precision");
    if (!prepared)
        return;
    size_t precision = num_get_default_prec_bits();
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    for (size_t i = 0; i < sizeof modes / sizeof *modes; ++i) {
        NUM_SCOPE(scope);
        TEST_ASSERT_TRUE(fesetround(modes[i]) == 0, "select the reciprocal-axis hardware rounding direction");
        bool real_input = !strcmp(string_c_str(row->operation), "real");
        bool lower = !strcmp(string_c_str(row->operation), "lower");
        number_t source = num_create_from_string(string_c_str(row->input));
        number_t zero = num_create_from_string(lower ? "-0.0" : "0.0");
        number_t argument = real_input ? num_clone(source) : num_create_from_parts(source, zero);
        number_t before = num_clone(argument), result = num_acoth(argument);
        number_t real = num_real_part(result), imaginary = num_imag_part(result);
        number_t expected_real = num_atanh(source);
        number_t angle_sign = num_create_from_string(string_c_str(row->expected));
        number_t angle = num_const_prec(NUM_PI_2, precision), expected_imaginary = num_mul(angle, angle_sign);
        TEST_ASSERT_TRUE(num_is_finite(result) && num_get_prec_bits(result) == precision &&
                         num_eq(real, expected_real) && num_eq(imaginary, expected_imaginary),
                         "the real cut retains its scalar value and independently recorded reciprocal-side angle");
        number_t retained_zero = num_imag_part(argument);
        TEST_ASSERT_TRUE(num_eq(argument, before) && (real_input ||
                         (bool)signbit(num_to_double(retained_zero)) == lower),
                         "reciprocal-axis evaluation preserves its source and the imaginary zero's sign");
        TEST_ASSERT_TRUE(fegetround() == modes[i] && num_get_default_prec_bits() == precision,
                         "reciprocal-axis evaluation preserves the hardware and default precision policies");
    }
    fesetround(saved_rounding);
    num_set_default_prec_bits(saved_precision);
}

/* Discrete finite outputs may occupy value storage without losing wide source precision or scope independence. */
static void test_wide_literal_precision(void)
{
    const size_t precisions[] = {2, 53, 54, 106, 256, 65536, 65537};
    size_t saved = num_get_default_prec_bits();
    bool equal = true, precision = true;
    for (size_t i = 0; i < sizeof precisions / sizeof *precisions; ++i) {
        num_set_default_prec_bits(precisions[i]);
        num_scope_t *scope = num_scope_enter();
        number_t source = num_create_from_string("0.7"), other = num_clone(source);
        number_t zero = num_sub(source, other);
        number_t values[] = {zero, num_neg(zero), num_div(source, other)};
        for (unsigned part = 0; part < 3; ++part) values[part] = num_scope_detach(values[part]);
        num_scope_leave(&scope);
        for (unsigned part = 0; part < 3; ++part) {
            number_t copy = num_clone(values[part]);
            equal = num_eq(copy, part == 2 ? NUM_ONE : NUM_ZERO) && !num_is_exact(copy) && equal;
            precision = num_get_prec_bits(copy) == precisions[i] &&
                        num_get_prec_bits(values[part]) == precisions[i] && precision;
            num_destroy(&copy); num_destroy(values + part);
        }
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(equal, "discrete floating results and their independent clones outlive their source scope");
    TEST_ASSERT_TRUE(precision, "discrete outputs preserve all requested precision bits across the value-storage boundary");
}

/* Detached snapshots compare with scoped reference copies before their original owner expires. */
static void test_detached_float_copies(void)
{
    static const size_t precisions[] = {54, 64, 106, 127, 128, 129, 191, 192, 193, 255, 256, 257,
                                      448, 512, 768, 2048, 4096, 65537};
    static const char *const inputs[] = {"0.7", "-0.7", "-0.0"};
    size_t saved = num_get_default_prec_bits();
    int saved_mode = fegetround();
    bool equal = true, independent = true;
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        num_set_default_prec_bits(precisions[p]);
        for (size_t input = 0; input < sizeof inputs / sizeof *inputs; ++input) {
            num_scope_t *scope = num_scope_enter();
            independent = scope != NULL && independent;
            number_t source = num_create_from_string(inputs[input]);
            number_t expected[] = {num_clone(source), num_conj(source), num_abs(source), num_neg(source)};
            source = num_scope_detach(source);
            for (unsigned part = 0; part < 4; ++part) expected[part] = num_scope_detach(expected[part]);
            num_scope_leave(&scope);
            number_t copies[] = {num_clone(source), num_conj(source), num_abs(source), num_neg(source)};
            num_destroy(&source);
            for (unsigned part = 0; part < 4; ++part) {
                equal = num_eq(copies[part], expected[part]) &&
                        signbit(num_to_double(copies[part])) == signbit(num_to_double(expected[part])) && equal;
                independent = num_get_prec_bits(copies[part]) == precisions[p] &&
                              num_get_default_prec_bits() == precisions[p] && fegetround() == saved_mode && independent;
                num_destroy(copies + part); num_destroy(expected + part);
            }
        }
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(equal, "detached copies retain every reference value and zero sign after source destruction");
    TEST_ASSERT_TRUE(independent, "odd-word and vector-boundary copies retain precision, defaults and host mode");
}

typedef struct {
    number_t source;
    number_t result;
    bool valid;
    bool exact_division;
} float_copy_request_t;

/* A fresh thread has no inherited scope: exercise both native final-owner success and rejection. */
static void *exact_division_worker(void *context)
{
    float_copy_request_t *request = context;
    number_t shifted = num_shl(NUM_ONE, 127), divisor = num_add_long(shifted, 17);
    number_t product = num_mul(request->source, divisor), nearby = num_add_long(product, 1);
    num_destroy(&shifted);
    request->result = num_divexact(product, divisor);
    request->valid = num_eq(request->result, request->source);
    for (unsigned repeat = 0; repeat < 64; ++repeat) {
        number_t quotient = num_divexact(product, divisor);
        errno = 0;
        number_t rejected = num_divexact(nearby, divisor);
        request->valid = num_eq(quotient, request->source) && !num_is_valid(rejected) && errno == EDOM && request->valid;
        num_destroy(&quotient); num_destroy(&rejected);
    }
    num_destroy(&product); num_destroy(&nearby); num_destroy(&divisor);
    return NULL;
}

static void *float_copy_worker(void *context)
{
    float_copy_request_t *request = context;
    if (request->exact_division) return exact_division_worker(context);
    request->result = num_clone(request->source);
    request->valid = num_eq(request->result, request->source);
    for (unsigned repeat = 0; repeat < 16; ++repeat) {
        number_t temporary = num_neg(request->source);
        request->valid = num_is_valid(temporary) && request->valid;
        num_destroy(&temporary);
    }
    return NULL;
}

static bool join_copy_worker(float_copy_request_t *request)
{
    pthread_t thread;
    if (pthread_create(&thread, NULL, float_copy_worker, request)) return false;
    int status = pthread_join(thread, NULL);
    if (status) {
        fprintf(stderr, "Cannot join numerical ownership fixture: %s\n", strerror(status));
        abort();
    }
    return true;
}

/* A result may leave its creating thread; only already-released storage belongs to thread cleanup. */
static void test_float_copy_thread_lifetimes(void)
{
    static const size_t precisions[] = {54, 256, 2048, 4096};
    size_t saved = num_get_default_prec_bits();
    bool valid = true;
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        num_set_default_prec_bits(precisions[p]);
        number_t source = num_create_from_string("-0.7"), expected = num_clone(source);
        float_copy_request_t request = {.source = source};
        bool joined = join_copy_worker(&request);
        valid = joined && request.valid && valid;
        num_destroy(&source);
        valid = num_eq(request.result, expected) && num_get_prec_bits(request.result) == precisions[p] && valid;
        num_destroy(&request.result); num_destroy(&expected);
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(valid, "independent floating results survive source destruction and their creating thread's exit");
}

/* Exact owners and mixed Cartesian components share no live storage with thread-exit cleanup. */
static void test_integer_complex_thread_lifetimes(void)
{
    static const char *const inputs[] = {
        "13407807929942597099574024998205846127479365820592393377723561443721764030073546976801874298166903427690031",
        "7/13",
        "13407807929942597099574024998205846127479365820592393377723561443721764030073546976801874298166903427690031/97",
        "0.7+0.125i", "7/13+0.125i", "0.7+0.2i"
    };
    static const size_t precisions[] = {54, 256, 2048, 4096, 5120, 6656, 7680, 8192};
    size_t saved = num_get_default_prec_bits();
    bool valid = true;
    for (unsigned p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        num_set_default_prec_bits(precisions[p]);
        for (unsigned i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
            number_t source = num_create_from_string(inputs[i]), expected = num_clone(source);
            size_t precision = num_get_prec_bits(source);
            float_copy_request_t request = {.source = source};
            bool joined = join_copy_worker(&request);
            valid = joined && request.valid && valid;
            num_destroy(&source);
            valid = num_eq(request.result, expected) && num_get_prec_bits(request.result) == precision && valid;
            num_destroy(&request.result); num_destroy(&expected);
        }
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(valid, "exact and independently typed Cartesian owners survive their creating thread's exit");
}

/* Exact quotient owners must use matching storage and remain live after their thread's idle cleanup. */
static void test_exact_division_thread_lifetimes(void)
{
    static const unsigned widths[] = {128, 192, 256, 512, 1024, 1855, 1856, 1857};
    bool valid = true;
    for (size_t i = 0; i < sizeof widths / sizeof *widths; ++i) {
        number_t shifted = num_shl(NUM_ONE, widths[i]), magnitude = num_add_long(shifted, 37);
        num_destroy(&shifted);
        for (unsigned negative = 0; negative < 2; ++negative) {
            number_t source = negative ? num_neg(magnitude) : num_clone(magnitude);
            number_t expected = num_clone(source);
            float_copy_request_t request = {.source = source, .exact_division = true};
            bool joined = join_copy_worker(&request);
            valid = joined && request.valid && num_eq(request.result, source) && valid;
            num_destroy(&source);
            valid = num_eq(request.result, expected) && valid;
            num_destroy(&request.result); num_destroy(&expected);
        }
        num_destroy(&magnitude);
    }
    TEST_ASSERT_TRUE(valid, "exact and rejected quotients retain independent storage through thread exit and reuse");
}

/* Exercise source/result lifetimes, embedded signs and the exact/named fallbacks together. */
static void test_complex_borrowed_owners(void)
{
    const size_t precisions[] = {53, 106, 256, 4096, 4608, 5120, 5632, 6144, 6656, 7168, 7680, 8192};
    const char *parts[][2] = {{"1.25", "-0.75"}, {"-0.0", "0.0"}, {"1e300", "-1e-300"},
                              {"7/13", "-0.375"}, {"pi", "ln2"}, {"0.7", "-0.2"}};
    size_t saved = num_get_default_prec_bits();
    bool independent = true, signs = true;
    for (size_t p = 0; p < sizeof precisions / sizeof *precisions; ++p) {
        independent = num_set_default_prec_bits(precisions[p]) == 0 && independent;
        for (size_t i = 0; i < sizeof parts / sizeof *parts; ++i) {
            NUM_SCOPE(scope);
            number_t real = num_create_from_string(parts[i][0]), imaginary = num_create_from_string(parts[i][1]);
            number_t source = num_create_from_parts(real, imaginary), before = num_clone(source);
            number_t negative = num_neg(source), conjugate = num_conj(source);
            number_t sum = num_add(source, source), difference = num_sub(source, source);
            number_t product = num_mul(source, source), quotient = num_is_zero(source) ? NUM_ONE : num_div(source, source);
            independent = num_eq(source, before) && num_eq(num_real_part(negative), num_neg(real)) &&
                          num_eq(num_imag_part(negative), num_neg(imaginary)) &&
                          num_eq(num_real_part(conjugate), real) &&
                          num_eq(num_imag_part(conjugate), num_neg(imaginary)) &&
                          num_is_zero(difference) && num_is_finite(sum) && num_is_finite(product) &&
                          num_eq(quotient, NUM_ONE) && independent;
            if (num_is_zero(imaginary)) {
                bool original = signbit(num_to_double(imaginary));
                signs = (bool)signbit(num_to_double(num_imag_part(negative))) != original &&
                        (bool)signbit(num_to_double(num_imag_part(conjugate))) != original && signs;
            }
            num_destroy(&source); num_destroy(&real); num_destroy(&imaginary);
            independent = num_eq(num_neg(negative), before) && num_eq(num_conj(conjugate), before) &&
                          num_is_finite(sum) && num_is_finite(product) && independent;
        }
    }
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(independent, "complex arithmetic borrows inputs and leaves independent results after source destruction");
    TEST_ASSERT_TRUE(signs, "embedded complex signed copies reverse imaginary zero signs independently");
}

/* Preserve the public zero sides verified against the frozen original Cartesian power implementation. */
static void test_complex_power_zero_sides(void)
{
    const unsigned bits[] = {2, 53, 256, 4096};
    const int exponents[] = {4, 16, 64};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    size_t saved = num_get_default_prec_bits();
    int saved_rounding = fegetround();
    bool correct = true;
    for (unsigned p = 0; p < sizeof bits / sizeof *bits; ++p) {
        correct = num_set_default_prec_bits(bits[p]) == 0 && correct;
        for (unsigned lower = 0; lower < 2; ++lower) {
            NUM_SCOPE(scope);
            number_t one = num_create_from_string("1.0"), imaginary = num_create_from_string(lower ? "-1.0" : "1.0");
            number_t source = num_create_from_parts(one, imaginary), before = num_clone(source);
            for (unsigned n = 0; n < sizeof exponents / sizeof *exponents; ++n) {
                for (unsigned m = 0; m < sizeof modes / sizeof *modes; ++m) {
                    correct = fesetround(modes[m]) == 0 && correct;
                    number_t result = num_pow_int(source, exponents[n]);
                    number_t real = num_real_part(result), part = num_imag_part(result);
                    bool negative = n ? !lower : lower;
                    correct = num_is_zero(part) && (bool)signbit(num_to_double(part)) == negative &&
                              num_is_finite(real) && num_eq(source, before) && correct;
                    num_destroy(&result); num_destroy(&real); num_destroy(&part);
                }
            }
        }
    }
    fesetround(saved_rounding);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(correct, "exact Cartesian cancellation retains the established independent zero sides");
}

/* Register public contracts and their persistent axis fixtures before README examples. */
void run_number_public_api_tests(void)
{
    printf(C_CYAN "Testing number_t as a standalone public API...\n" C_RESET);
    TEST_RUN_SUBTEST(test_scoped_payload_index, NULL);
    TEST_RUN_SUBTEST(test_immortal_output_owners, NULL);
    TEST_RUN_SUBTEST(test_exact_power_float_exponents, NULL);
    TEST_RUN_SUBTEST(test_named_comparison_precision, NULL);
    TEST_RUN_SUBTEST(test_mixed_comparison_precision, NULL);
    TEST_RUN_SUBTEST(test_named_reciprocal_identity, NULL);
    TEST_RUN_SUBTEST(test_native_pair_capture, NULL);
    TEST_RUN_SUBTEST(test_dyadic_angle_provenance, NULL);
    TEST_RUN_SUBTEST(test_exact_radical_identity, NULL);
    TEST_RUN_SUBTEST(test_complex_borrowed_owners, NULL);
    TEST_RUN_SUBTEST(test_complex_power_zero_sides, NULL);
    TEST_RUN_SUBTEST(test_floating_accumulation_boundaries, NULL);
    TEST_RUN_SUBTEST(test_wide_literal_precision, NULL);
    TEST_RUN_SUBTEST(test_detached_float_copies, NULL);
    TEST_RUN_SUBTEST(test_float_copy_thread_lifetimes, NULL);
    TEST_RUN_SUBTEST(test_integer_complex_thread_lifetimes, NULL);
    TEST_RUN_SUBTEST(test_exact_division_thread_lifetimes, NULL);
    test_run_database_cases(__FILE__, __LINE__, "number.reciprocal_axis", "tests.run_number_public_api_tests",
                            test_reciprocal_real_axis_case);
    test_run_database_cases(__FILE__, __LINE__, "number.general_root", "tests.run_number_public_api_tests",
                            test_general_root_case);
    test_run_database_cases(__FILE__, __LINE__, "number.power_arithmetic", "tests.run_number_public_api_tests",
                            test_number_arithmetic_oracle_case);

    /* Internal arithmetic scopes must return their results to the caller's temporary scope. */
    {
        NUM_SCOPE(scope);
        const char *inputs[] = {"1/3", "2.5", "-2.5", "2.5-1.5i"};

        for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            number_t input = num_create_from_string(inputs[i]);

            TEST_ASSERT_TRUE(num_is_finite(num_round(input)), "scoped round result remains live");
            TEST_ASSERT_TRUE(num_is_finite(num_roundn(input, 1)), "scoped decimal rounding remains live");
            TEST_ASSERT_TRUE(num_is_finite(num_rounds(input, 2)), "scoped significant rounding remains live");
            TEST_ASSERT_TRUE(num_is_finite(num_add_long(input, 2)), "scoped integer addition remains live");
            TEST_ASSERT_TRUE(num_is_finite(num_mul_long(input, 2)), "scoped integer multiplication remains live");
            TEST_ASSERT_TRUE(num_is_finite(num_arg(input)), "scoped argument remains live");
            TEST_ASSERT_TRUE(num_is_finite(num_sinc(input)), "scoped sinc remains live");
            if (num_is_real(input)) {
                TEST_ASSERT_TRUE(num_is_finite(num_ceil(input)), "scoped ceiling remains live");
                TEST_ASSERT_TRUE(num_is_finite(num_rect(input)), "scoped rectangular pulse remains live");
                TEST_ASSERT_TRUE(num_is_finite(num_tri(input)), "scoped triangular pulse remains live");
                TEST_ASSERT_TRUE(num_is_finite(num_circ(input)), "scoped aperture remains live");
            }
        }
        TEST_ASSERT_TRUE(num_is_finite(num_ln(NUM_NEG_ONE)), "scoped logarithm branch remains live");
        /* These results deliberately rely on scope cleanup: Valgrind checks the ownership transfer. */
    }

    {
        const char *inputs[] = {"1234.567", "0.001234", "-1250", "9.99", "0", "999/1000", "1/3"};
        const char *expected[] = {"1200", "0.0012", "-1300", "10", "0", "1", "33/100"};
        for (size_t i = 0u; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            number_t input = num_create_from_string(inputs[i]);
            number_t result = num_rounds(input, 2u);
            number_t wanted = num_create_from_string(expected[i]);
            test_detail_output("rounds(%s, 2); expected %s", inputs[i], expected[i]);
            TEST_ASSERT_TRUE(num_eq(result, wanted), "significant decimal digits");
            if (num_is_exact(input))
                TEST_ASSERT_TRUE(num_is_exact(result), "exact significant rounding retains an exact decimal fraction");
            num_destroy(&wanted);
            num_destroy(&result);
            num_destroy(&input);
        }
        number_t input = num_create_from_frac(-125, 100);
        number_t result = num_roundn(input, 1);
        number_t wanted = num_create_from_frac(-13, 10);
        TEST_ASSERT_TRUE(num_eq(result, wanted), "roundn retains exact decimal half");
        num_destroy(&wanted);
        num_destroy(&result);
        num_destroy(&input);
        result = num_rounds(NUM_ONE, 0u);
        TEST_ASSERT_TRUE(num_is_nan(result), "zero significant digits rejected");
        num_destroy(&result);
        result = num_rounds(NUM_ONE, UINT_MAX);
        TEST_ASSERT_TRUE(num_eq(result, NUM_ONE), "large unsigned count does not allocate an enormous exact power");
        num_destroy(&result);
        result = num_roundn(NUM_ONE, INT_MIN);
        TEST_ASSERT_TRUE(num_is_zero(result), "extreme negative places");
        num_destroy(&result);
        result = num_roundn(NUM_ONE, INT_MAX);
        TEST_ASSERT_TRUE(num_eq(result, NUM_ONE), "extreme positive places");
        num_destroy(&result);
        input = num_create_from_string("1.2345e-310");
        wanted = num_create_from_string("1.23e-310");
        result = num_rounds(input, 3u);
        TEST_ASSERT_TRUE(num_eq(result, wanted), "small decimal exponents do not underflow during scaling");
        num_destroy(&wanted);
        num_destroy(&result);
        num_destroy(&input);
    }

    {
        const char *inputs[] = {"2.49", "2.5", "-2.5", "-2.49", "1/2", "-1/2",
                                "9007199254740993", "18014398509481987/2", "2.5 - 1.5i"};
        const char *expected[] = {"2", "3", "-3", "-2", "1", "-1", "9007199254740993",
                                  "9007199254740994", "3 - 2i"};
        for (size_t i = 0u; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            number_t input = num_create_from_string(inputs[i]);
            number_t result = num_round(input);
            assert_number_string("nearest integer", result, expected[i]);
            num_destroy(&result);
            num_destroy(&input);
        }
        number_t fixed[] = {num_create_from_double(-2.5), num_create_from_qfloat((qfloat_t){0.5, -0x1p-100}),
                             num_create_from_qcomplex(qc_make(qf_from_double(2.5), qf_from_double(-1.5)))};
        const char *fixed_expected[] = {"-3", "0", "3 - 2i"};
        for (size_t i = 0u; i < sizeof(fixed) / sizeof(*fixed); ++i) {
            number_t result = num_round(fixed[i]);
            assert_number_string("fixed precision rounding", result, fixed_expected[i]);
            num_destroy(&result);
            num_destroy(&fixed[i]);
        }
        number_t precise = num_new_with_prec_bits(256u);
        num_set_from_string(&precise, "2.4999999999999999999999999999999999999999");
        number_t result = num_round(precise);
        assert_number_string("multiprecision below half", result, "2");
        num_destroy(&result);
        num_destroy(&precise);
    }

    {
        number_t a = num_create_from_string("2");
        number_t b = num_create_from_string("3");
        number_t frac = num_create_from_string("5/6");
        number_t dec = num_create_from_string("1.25");
        number_t z = num_create_from_string("1 + 2i");
        number_t complex_lhs = num_create_from_string("2 + 3i");
        number_t complex_rhs = num_create_from_string("1 + 8i");
        number_t div_lhs = num_create_from_string("5 + i");
        number_t div_rhs = num_create_from_string("5 - i");
        number_t wide_complex_lhs = num_create_from_string("18446744073709551616 + i");
        number_t wide_complex_rhs = num_create_from_string("18446744073709551616 - i");
        number_t wide_complex_want = num_create_from_string("340282366920938463463374607431768211457");

        number_t sum = num_add(a, b);
        number_t quot = num_div(a, b);
        number_t product = num_mul(sum, frac);
        number_t complex_product = num_mul(complex_lhs, complex_rhs);
        number_t complex_quot = num_div(div_lhs, div_rhs);
        number_t wide_complex_product = num_mul(wide_complex_lhs, wide_complex_rhs);
        number_t logged = num_log(dec);
        number_t ln_dec = num_ln(dec);
        number_t thousand = num_create_from_long(1000);
        number_t log10_thousand = num_log10(thousand);
        number_t lg_thousand = num_lg(thousand);
        number_t rooted = num_sqrt(z);
        number_t cube_radicand = num_create_from_long(-8);
        number_t cube_root = num_cubrt(cube_radicand);
        number_t cube_round_trip = num_pow_int(cube_root, 3);
        number_t cube_difference = num_sub(cube_round_trip, cube_radicand);
        number_t cube_error = num_abs(cube_difference);
        number_t fourth_radicand = num_create_from_long(81);
        number_t fourth_order = num_create_from_long(4);
        number_t fourth_root = num_root(fourth_radicand, fourth_order);
        number_t fourth_difference = num_sub(fourth_root, b);
        number_t fourth_error = num_abs(fourth_difference);
        number_t root_tolerance = num_create_from_string("1e-25");
        number_t floored = num_floor(dec);
        number_t ceiled = num_ceil(dec);
        number_t constant = NUM_PI;
        number_t i_constant = NUM_I;
        number_t cloned = num_clone(product);
        number_t pi_cloned = num_clone(constant);
        number_t i_cloned = num_clone(i_constant);

        assert_number_string("num_add(\"2\", \"3\")", sum, "5");
        assert_number_string("num_div(\"2\", \"3\")", quot, "⅔");
        assert_number_string("num_mul(\"5\", \"5/6\")", product, "²⁵⁄₆");
        assert_number_string("num_mul(\"2 + 3i\", \"1 + 8i\")", complex_product, "-22 + 19i");
        assert_number_string("num_div(\"5 + i\", \"5 - i\")", complex_quot, "¹²⁄₁₃ + ⁵⁄₁₃i");
        ASSERT_NUMBER_EQ(wide_complex_product, wide_complex_want);
        ASSERT_TRUE(num_is_exact(wide_complex_product));
        assert_number_string("num_clone(\"25/6\")", cloned, "²⁵⁄₆");
        assert_number_string("num_log10(1000)", log10_thousand, "3");
        ASSERT_NUMBER_EQ(ln_dec, logged);
        ASSERT_NUMBER_EQ(lg_thousand, log10_thousand);
        assert_number_string("num_floor(1.25)", floored, "1");
        assert_number_string("num_ceil(1.25)", ceiled, "2");
        assert_number_string_prefix("NUM_PI", constant, "3.141592653589793238462643383279");
        assert_number_string_prefix("num_clone(NUM_PI)", pi_cloned, "3.141592653589793238462643383279");
        assert_number_string("num_clone(NUM_I)", i_cloned, "i");

        ASSERT_TRUE(num_is_real(a));
        ASSERT_TRUE(num_is_real(frac));
        ASSERT_TRUE(num_is_real(dec));
        ASSERT_TRUE(!num_is_real(z));
        ASSERT_TRUE(num_is_real(logged));
        ASSERT_TRUE(!num_is_real(rooted));
        ASSERT_TRUE(!num_is_real(cube_root));
        ASSERT_TRUE(num_lt(cube_error, root_tolerance));
        ASSERT_TRUE(num_lt(fourth_error, root_tolerance));
        ASSERT_TRUE(num_is_exact(a));
        ASSERT_TRUE(num_is_exact(frac));
        ASSERT_TRUE(!num_is_exact(dec));
        ASSERT_NUMBER_EQ(product, cloned);

        num_destroy(&a);
        num_destroy(&b);
        num_destroy(&frac);
        num_destroy(&dec);
        num_destroy(&z);
        num_destroy(&complex_lhs);
        num_destroy(&complex_rhs);
        num_destroy(&div_lhs);
        num_destroy(&div_rhs);
        num_destroy(&wide_complex_lhs);
        num_destroy(&wide_complex_rhs);
        num_destroy(&wide_complex_want);
        num_destroy(&sum);
        num_destroy(&quot);
        num_destroy(&product);
        num_destroy(&complex_product);
        num_destroy(&complex_quot);
        num_destroy(&wide_complex_product);
        num_destroy(&logged);
        num_destroy(&ln_dec);
        num_destroy(&thousand);
        num_destroy(&log10_thousand);
        num_destroy(&lg_thousand);
        num_destroy(&rooted);
        num_destroy(&cube_radicand);
        num_destroy(&cube_root);
        num_destroy(&cube_round_trip);
        num_destroy(&cube_difference);
        num_destroy(&cube_error);
        num_destroy(&fourth_radicand);
        num_destroy(&fourth_order);
        num_destroy(&fourth_root);
        num_destroy(&fourth_difference);
        num_destroy(&fourth_error);
        num_destroy(&root_tolerance);
        num_destroy(&floored);
        num_destroy(&ceiled);
        num_destroy(&constant);
        num_destroy(&i_constant);
        num_destroy(&cloned);
        num_destroy(&pi_cloned);
        num_destroy(&i_cloned);
    }

    {
        num_scope_t *outer = NULL;
        num_scope_t *inner = NULL;
        number_t one_third = num_create_from_string("1/3");
        number_t one_sixth = num_create_from_string("1/6");
        number_t two = num_create_from_long(2);
        number_t five = num_create_from_long(5);
        number_t one = num_create_from_long(1);
        number_t sum;
        number_t detached;
        number_t outer_sum;
        number_t inner_sum;
        number_t inner_promoted;

        ASSERT_TRUE(!num_scope_is_active());

        outer = num_scope_enter();
        ASSERT_TRUE(num_scope_is_active());

        sum = num_add(one_third, one_sixth);
        detached = num_scope_detach(sum);
        assert_number_string("num_scope_detach(scoped 1/3 + 1/6)", detached, "½");

        num_scope_leave(&outer);
        ASSERT_TRUE(!num_scope_is_active());

        assert_number_string("detached scoped result survives leave", detached, "½");
        num_destroy(&detached);

        outer = num_scope_enter();
        outer_sum = num_add(two, five);
        inner = num_scope_enter();
        inner_sum = num_add(outer_sum, one);
        inner_promoted = num_scope_detach(inner_sum);
        num_scope_leave(&inner);

        assert_number_string("nested detached scoped result", inner_promoted, "8");

        num_destroy(&outer_sum);
        num_scope_leave(&outer);
        ASSERT_TRUE(!num_scope_is_active());

        num_destroy(&inner_promoted);
        num_destroy(&one);
        num_destroy(&five);
        num_destroy(&two);
        num_destroy(&one_third);
        num_destroy(&one_sixth);
    }

    {
        number_t a = num_create_from_string("2");
        number_t b = num_create_from_string("5/6");
        number_t c = num_add(a, b);
        string_t *text = num_to_string(c);

        ASSERT_NOT_NULL(text);
        printf(C_WHITE C_BOLD "README example" C_RESET "\n");
        printf("    2 + 5/6 = %s\n\n", text ? string_c_str(text) : "(null)");
        ASSERT_TRUE(text && strcmp(string_c_str(text), "¹⁷⁄₆") == 0);

        string_free(text);
        num_destroy(&a);
        num_destroy(&b);
        num_destroy(&c);
    }
}
