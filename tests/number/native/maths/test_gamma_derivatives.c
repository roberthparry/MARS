/**
 * @file test_gamma_derivatives.c
 * @brief Independent differentiated Gamma references, capture boundaries and real reflection.
 *
 * MPFR digamma supplies dense real references. Integer and half-integer identities use pi, Euler's
 * constant and zeta(3), with explicit reciprocal sums for trigamma and tetragamma. Every reference
 * is repeated at a wider precision before accepting a final rounding.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#define MARS_NUMBER_SCOPE_INTERNAL_ACCESS
#include "number_scope_internal.h"
#include "test_numeric_reference.h"

static size_t assertions;

static number_t (*const public_functions[])(number_t) = {
    num_digamma, num_trigamma, num_tetragamma
};

typedef struct {
    const numf_t *source;
    unsigned order;
    size_t precision;
} finite_request_t;

static void *finite_workspace(void *context)
{
    const finite_request_t *request = context;
    size_t extra = request->precision >= 512 ? 64 : 53;
    for (;;) {
        size_t working = request->precision + extra;
        numf_t *value = NULL;
        int status = numf_polygamma_enclosed(request->source, request->order, working,
                                              request->precision, &value);
        if (status < 0)
            return NULL;
        if (status) {
            if (!numf_escape(&value)) {
                numf_free(value);
                return NULL;
            }
            return value;
        }
        extra *= 2;
    }
}

static numf_t *finite_polygamma(const numf_t *source, unsigned order, size_t precision)
{
    finite_request_t request = {source, order, precision};
    return numf_workspace_run(finite_workspace, &request);
}
static int current_mode = FE_TONEAREST;

/* The established implementation is a reference only; two wider captures must agree after rounding. */
static void established_reference(mpfr_ptr output, mpfr_srcptr input, unsigned order)
{
    static legacy_number_t (*const operations[])(legacy_number_t) = {legacy_num_digamma, legacy_num_trigamma, legacy_num_tetragamma};
    size_t precision = (size_t)mpfr_get_prec(output), saved = legacy_num_get_default_prec_bits();
    size_t input_precision = (size_t)mpfr_get_prec(input);
    size_t digits = (input_precision > precision ? input_precision : precision) / 3 + 32;
    char *text = NULL;
    if (mpfr_asprintf(&text, "%.*Rg", (int)digits, input) < 0 || legacy_num_set_default_prec_bits(precision))
        abort();
    legacy_number_t source = legacy_num_create_from_string(text);
    mpfr_free_str(text);
    legacy_number_t result = operations[order](source);
    string_t *rendered = legacy_num_is_finite(result) ? legacy_num_to_string(result) : NULL;
    if (!rendered || mpfr_set_str(output, string_c_str(rendered), 10, MPFR_RNDN))
        abort();
    string_free(rendered);
    legacy_num_destroy(&result);
    legacy_num_destroy(&source);
    if (legacy_num_set_default_prec_bits(saved))
        abort();
}

static void check_public(number_t source, mpfr_srcptr input, size_t precision)
{
    mpfr_t reference, wider;
    size_t work = precision > (size_t)mpfr_get_prec(input) ? precision : (size_t)mpfr_get_prec(input);
    mpfr_init2(reference, work + 256);
    mpfr_init2(wider, work + 512);
    mpq_t expected, actual;
    mpq_inits(expected, actual, (mpq_ptr)0);
    for (unsigned order = 0; order < 3; ++order) {
        established_reference(reference, input, order);
        established_reference(wider, input, order);
        mpfr_prec_round(reference, precision, MPFR_RNDN);
        mpfr_prec_round(wider, precision, MPFR_RNDN);
        if (!mpfr_equal_p(reference, wider))
            abort();
        mpfr_get_q(expected, reference);
        number_t result = public_functions[order](source);
        ++assertions;
        if (!num_is_valid(result) || !test_num_to_q(result, actual) || !mpq_equal(expected, actual)) {
            fprintf(stderr, "FAIL public Gamma derivative order=%u p=%zu assertion=%zu errno=%d\n",
                    order, precision, assertions, errno);
            mpfr_fprintf(stderr, "input=%.35Rg expected=%.45Rg\n", input, reference);
            if (num_is_valid(result))
                gmp_fprintf(stderr, "actual=%Qd\n", actual);
            abort();
        }
        if (num_get_effective_prec_bits(result) != precision)
            abort();
        num_destroy(&result);
        mpfr_set_prec(reference, work + 256);
        mpfr_set_prec(wider, work + 512);
    }
    mpq_clears(expected, actual, (mpq_ptr)0);
    mpfr_clears(reference, wider, (mpfr_ptr)0);
}

static void dense_public_cases(void)
{
    const size_t precisions[] = {1, 2, 7, 31, 53, 64, 79, 105, 106, 107, 128, 256, 512, 1024};
    size_t saved = num_get_default_prec_bits();
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (num_set_default_prec_bits(precision))
            abort();
        mpfr_t input;
        mpfr_init2(input, precision);
        for (long i = -24; i <= 24; ++i) {
            if (!i)
                continue;
            mpfr_set_si(input, 17 * i, MPFR_RNDN);
            mpfr_div_ui(input, input, 43, MPFR_RNDN);
            if (mpfr_sgn(input) <= 0 && mpfr_integer_p(input))
                continue;
            number_t source = test_num_from_mpfr(input);
            check_public(source, input, precision);
            num_destroy(&source);
        }
        mpfr_clear(input);
        printf("PASS public Gamma derivative dense p=%zu\n", precision);
        fflush(stdout);
    }
    if (num_set_default_prec_bits(saved))
        abort();
}

static void public_domains(void)
{
    for (unsigned order = 0; order < 3; ++order) {
        errno = 0;
        number_t invalid = public_functions[order]((number_t){0});
        if (num_is_valid(invalid) || errno != EINVAL)
            abort();
        ++assertions;
        for (long i = -8; i <= 0; ++i) {
            number_t pole = num_create_from_long(i);
            errno = 0;
            invalid = public_functions[order](pole);
            if (num_is_valid(invalid) || errno != EDOM)
                abort();
            ++assertions;
            num_destroy(&pole);
        }
        number_t complex = num_create_from_parts(NUM_ONE, NUM_ONE);
        errno = 0;
        number_t result = public_functions[order](complex);
        if (!num_is_valid(result) || num_get_effective_prec_bits(result) != num_get_effective_prec_bits(complex))
            abort();
        ++assertions;
        num_destroy(&result);
        num_destroy(&complex);
    }
}

static void exact_and_named_cases(void)
{
    const size_t precisions[] = {1, 2, 53, 106, 256};
    const number_t constants[] = {NUM_PI, NUM_E, NUM_EULER_MASCHERONI, NUM_PHI, NUM_LN2};
    size_t saved = num_get_default_prec_bits();
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (num_set_default_prec_bits(precision))
            abort();
        mpfr_t input;
        mpfr_init2(input, precision + 768);
        for (unsigned i = 0; i < sizeof(constants) / sizeof(*constants); ++i) {
            if (!i)
                mpfr_const_pi(input, MPFR_RNDN);
            else if (i == 1) {
                mpfr_set_ui(input, 1, MPFR_RNDN);
                mpfr_exp(input, input, MPFR_RNDN);
            } else if (i == 2)
                mpfr_const_euler(input, MPFR_RNDN);
            else if (i == 3) {
                mpfr_sqrt_ui(input, 5, MPFR_RNDN);
                mpfr_add_ui(input, input, 1, MPFR_RNDN);
                mpfr_div_2ui(input, input, 1, MPFR_RNDN);
            } else
                mpfr_const_log2(input, MPFR_RNDN);
            check_public(constants[i], input, precision);
            if (!num_is_immortal(constants[i]) || num_get_default_prec_bits() != precision)
                abort();
            assertions += 2;
        }
        mpq_t exact;
        mpq_init(exact);
        number_t denominator = number_shl_floor(NUM_ONE, (long)(precision + 80));
        number_t offset = num_div(NUM_ONE, denominator), centre = num_create_from_long(-2);
        for (unsigned side = 0; side < 2; ++side) {
            number_t source = side ? num_add(centre, offset) : num_sub(centre, offset);
            if (!test_num_to_q(source, exact))
                abort();
            mpfr_set_q(input, exact, MPFR_RNDN);
            check_public(source, input, precision);
            number_t container = num_create_from_parts(source, NUM_ZERO);
            for (unsigned order = 0; order < 3; ++order) {
                number_t real = public_functions[order](source), complex = public_functions[order](container);
                if (!num_is_valid(real) || !num_is_valid(complex) || !num_eq(real, complex))
                    abort();
                ++assertions;
                num_destroy(&real);
                num_destroy(&complex);
            }
            num_destroy(&container);
            num_destroy(&source);
        }
        num_destroy(&centre);
        num_destroy(&offset);
        num_destroy(&denominator);
        mpq_clear(exact);
        mpfr_clear(input);
        printf("PASS exact/named Gamma derivatives p=%zu\n", precision);
        fflush(stdout);
    }
    if (num_set_default_prec_bits(saved))
        abort();
}

static void identity(mpfr_ptr output, mpfr_srcptr x, unsigned order)
{
    if (!order) {
        mpfr_digamma(output, x, MPFR_RNDN);
        return;
    }
    mpfr_prec_t precision = mpfr_get_prec(output);
    mpfr_t value, term, at;
    mpfr_inits2(precision, value, term, at, (mpfr_ptr)0);
    bool half = !mpfr_integer_p(x);
    if (order == 1) {
        mpfr_const_pi(value, MPFR_RNDN);
        mpfr_sqr(value, value, MPFR_RNDN);
        mpfr_div_ui(value, value, half ? 2 : 6, MPFR_RNDN);
    } else {
        mpfr_zeta_ui(value, 3, MPFR_RNDN);
        mpfr_mul_si(value, value, half ? -14 : -2, MPFR_RNDN);
    }
    mpfr_set_ui(at, 1, MPFR_RNDN);
    if (half)
        mpfr_div_2ui(at, at, 1, MPFR_RNDN);
    if (mpfr_cmp(x, at) < 0) {
        mpfr_set(at, x, MPFR_RNDN);
        while (mpfr_cmp_d(at, half ? .5 : 1.0) < 0) {
            mpfr_pow_ui(term, at, order + 1, MPFR_RNDN);
            mpfr_ui_div(term, order == 1 ? 1 : 2, term, MPFR_RNDN);
            if (order == 1)
                mpfr_add(value, value, term, MPFR_RNDN);
            else
                mpfr_sub(value, value, term, MPFR_RNDN);
            mpfr_add_ui(at, at, 1, MPFR_RNDN);
        }
    }
    while (mpfr_cmp(at, x) < 0) {
        mpfr_pow_ui(term, at, order + 1, MPFR_RNDN);
        mpfr_ui_div(term, order == 1 ? 1 : 2, term, MPFR_RNDN);
        if (order == 1)
            mpfr_sub(value, value, term, MPFR_RNDN);
        else
            mpfr_add(value, value, term, MPFR_RNDN);
        mpfr_add_ui(at, at, 1, MPFR_RNDN);
    }
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(value, term, at, (mpfr_ptr)0);
}

static void check(mpfr_srcptr input, unsigned order, size_t precision)
{
    mpfr_t expected, wider, source;
    size_t input_precision = (size_t)mpfr_get_prec(input);
    size_t work = precision > input_precision ? precision : input_precision;
    mpfr_inits2(work + 256, expected, source, (mpfr_ptr)0);
    mpfr_init2(wider, work + 512);
    mpfr_set(source, input, MPFR_RNDN);
    identity(expected, source, order);
    identity(wider, source, order);
    mpfr_prec_round(expected, precision, MPFR_RNDN);
    mpfr_prec_round(wider, precision, MPFR_RNDN);
    if (!mpfr_equal_p(expected, wider))
        abort();
    number_t captured = test_num_from_mpfr(input);
    numr_t real = num_real_borrow(captured);
    numf_t *x = numr_float_copy(&real, (size_t)mpfr_get_prec(input));
    numf_t *answer = x ? finite_polygamma(x, order, precision) : NULL;
    number_t value = num_float_publish(answer);
    mpq_t wanted, actual;
    mpq_inits(wanted, actual, (mpq_ptr)0);
    mpfr_get_q(wanted, expected);
    ++assertions;
    if (!num_is_valid(value) || !test_num_to_q(value, actual) || !mpq_equal(wanted, actual)) {
        fprintf(stderr, "FAIL positive polygamma order=%u p=%zu mode=%d assertion=%zu errno=%d\n",
                order, precision, current_mode, assertions, errno);
        mpfr_fprintf(stderr, "input=%.20Rg expected=%.40Rg\n", input, expected);
        if (num_is_valid(value))
            gmp_fprintf(stderr, "actual=%Qd\n", actual);
        abort();
    }
    if ((size_t)mpfr_get_prec(input) == precision) {
        number_t public_value = public_functions[order](captured);
        ++assertions;
        if (!num_is_valid(public_value) || !test_num_to_q(public_value, actual) || !mpq_equal(wanted, actual))
            abort();
        num_destroy(&public_value);
    }
    numf_free(x);
    num_destroy(&value);
    num_destroy(&captured);
    mpq_clears(wanted, actual, (mpq_ptr)0);
    mpfr_clears(expected, wider, source, (mpfr_ptr)0);
}

static void cancellation(void)
{
    const size_t precisions[] = {53, 106, 256};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p], input_precision = precision + 128;
        mpfr_t low, high, middle, value;
        mpfr_inits2(input_precision, low, high, middle, value, (mpfr_ptr)0);
        mpfr_set_ui(low, 1, MPFR_RNDN);
        mpfr_set_ui(high, 2, MPFR_RNDN);
        for (size_t i = 0; i < input_precision + 8; ++i) {
            mpfr_add(middle, low, high, MPFR_RNDN);
            mpfr_div_2ui(middle, middle, 1, MPFR_RNDN);
            if (mpfr_equal_p(middle, low) || mpfr_equal_p(middle, high))
                break;
            mpfr_digamma(value, middle, MPFR_RNDN);
            mpfr_set(mpfr_sgn(value) > 0 ? high : low, middle, MPFR_RNDN);
        }
        check(low, 0, precision);
        check(high, 0, precision);
        mpfr_clears(low, high, middle, value, (mpfr_ptr)0);
    }
}

/* Compact exponent extremes must remain compact. The next asymptotic terms lie far below a
 * requested ulp; independent wider logarithms settle digamma without constructing the input integer. */
static void compact_exponents(void)
{
    const size_t precisions[] = {53, 106, 256};
    const int64_t exponents[] = {512, 4096, INT64_MAX / 8};
    const uint64_t word = 1;
    size_t saved = num_get_default_prec_bits();
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (num_set_default_prec_bits(precision))
            abort();
        for (unsigned e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
            int64_t exponent = exponents[e];
            number_t source = num_float_publish(numf_from_words(&word, 1, exponent, false, precision));
            if (!num_is_valid(source))
                abort();
            for (unsigned order = 0; order < 3; ++order) {
                number_t result = public_functions[order](source);
                if (!num_is_valid(result) || num_get_effective_prec_bits(result) != precision) {
                    fprintf(stderr, "FAIL compact derivative owner p=%zu order=%u exponent=%lld errno=%d\n",
                            precision, order, (long long)exponent, errno);
                    abort();
                }
                if (!order) {
                    mpfr_t first, second, actual;
                    mpfr_init2(first, precision + 128);
                    mpfr_init2(second, precision + 256);
                    mpfr_init2(actual, precision);
                    mpfr_const_log2(first, MPFR_RNDN);
                    mpfr_const_log2(second, MPFR_RNDN);
                    mpfr_mul_si(first, first, (long)exponent, MPFR_RNDN);
                    mpfr_mul_si(second, second, (long)exponent, MPFR_RNDN);
                    mpfr_prec_round(first, precision, MPFR_RNDN);
                    mpfr_prec_round(second, precision, MPFR_RNDN);
                    mpq_t exact;
                    mpq_init(exact);
                    if (!test_num_to_q(result, exact))
                        abort();
                    mpfr_set_q(actual, exact, MPFR_RNDN);
                    if (!mpfr_equal_p(first, second) || !mpfr_equal_p(first, actual)) {
                        fprintf(stderr, "FAIL compact digamma reference p=%zu exponent=%lld\n",
                                precision, (long long)exponent);
                        abort();
                    }
                    mpq_clear(exact);
                    mpfr_clears(first, second, actual, (mpfr_ptr)0);
                } else {
                    numr_t real = num_real_borrow(result);
                    numf_t *copy = numr_float_copy(&real, precision);
                    numf_view_t view = {0};
                    if (!copy || !numf_borrow(copy, &view) || view.count != 1 || view.words[0] != 1 ||
                        view.scale != -(int64_t)order * exponent || view.negative != (order == 2)) {
                        fprintf(stderr, "FAIL compact derivative representation p=%zu order=%u exponent=%lld "
                                "count=%zu scale=%lld negative=%u\n", precision, order, (long long)exponent,
                                view.count, (long long)view.scale, view.negative);
                        abort();
                    }
                    numf_free(copy);
                }
                ++assertions;
                num_destroy(&result);
            }
            num_destroy(&source);
        }
    }
    if (num_set_default_prec_bits(saved))
        abort();
    puts("PASS compact extreme-exponent Gamma derivatives");
}

static void scope_lifetimes(void)
{
    const size_t precisions[] = {53, 106, 1024};
    size_t saved = num_get_default_prec_bits();
    number_t source = num_create_from_long(-7), divisor = num_create_from_long(13);
    number_t ratio = num_div(source, divisor);
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        if (num_set_default_prec_bits(precisions[p]))
            abort();
        /* This bounded fixture fits the inline53-bit representation; wider results own a payload. */
        size_t expected_owners = precisions[p] <= 53 ? 0 : 1;
        for (unsigned order = 0; order < 3; ++order) {
            number_t expected = public_functions[order](ratio);
            num_scope_t *outer = num_scope_enter(), *inner = outer ? num_scope_enter() : NULL;
            num_scope_view_t view = {0};
            if (!num_is_valid(expected) || !inner)
                abort();
            number_t value = public_functions[order](ratio);
            if (!num_is_valid(value) || !num_eq(value, expected) ||
                !num_scope_inspect(inner, &view) || view.owned_values != expected_owners) {
                fprintf(stderr, "FAIL Gamma scope registration p=%zu order=%u valid=%u owned=%zu indexed=%zu\n",
                        precisions[p], order, num_is_valid(value), view.owned_values, view.indexed_values);
                abort();
            }
            ++assertions;
            value = num_scope_detach(value);
            if (!num_scope_inspect(inner, &view) || view.owned_values)
                abort();
            ++assertions;
            num_scope_leave(&inner);
            if (!num_eq(value, expected) || !num_scope_inspect(outer, &view) || view.owned_values)
                abort();
            ++assertions;
            number_t temporary = public_functions[order](ratio);
            if (!num_is_valid(temporary) || !num_eq(temporary, expected) ||
                !num_scope_inspect(outer, &view) || view.owned_values != expected_owners)
                abort();
            ++assertions;
            num_scope_leave(&outer);
            if (num_scope_is_active() || !num_scope_inspect(NULL, &view) || view.indexed_values ||
                view.index_capacity || !num_eq(value, expected) || !num_is_valid(ratio))
                abort();
            if (!expected_owners) {
                if (!num_is_valid(temporary) || !num_eq(temporary, expected))
                    abort();
                num_destroy(&temporary);
                ++assertions;
            }
            ++assertions;
            num_destroy(&value);
            num_destroy(&expected);
        }
    }
    num_destroy(&ratio);
    num_destroy(&source);
    num_destroy(&divisor);
    if (num_set_default_prec_bits(saved))
        abort();
    puts("PASS nested Gamma derivative scope ownership and detached lifetimes");
}

int main(int argc, char **argv)
{
    const char *isolated = getenv("NUMBER_GAMMA_DERIVATIVE_CASE");
    if (isolated && !strcmp(isolated, "compact_exponents")) {
        compact_exponents();
        printf("PASS isolated compact Gamma derivatives: %zu assertions\n", assertions);
        return 0;
    }
    if (isolated && !strcmp(isolated, "scope_lifetimes")) {
        scope_lifetimes();
        printf("PASS isolated Gamma derivative lifetimes: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 2)
        return 2;
    size_t selected = argc == 2 ? strtoul(argv[1], NULL, 10) : 0;
    const size_t precisions[] = {1, 2, 7, 31, 53, 64, 106, 128, 256, 512, 1024, 4096};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (selected && precision != selected)
            continue;
        mpfr_t input;
        mpfr_init2(input, precision < 8 ? 8 : precision);
        for (unsigned i = 1; i <= 24; ++i) {
            mpfr_set_ui(input, i, MPFR_RNDN);
            mpfr_div_2ui(input, input, 1, MPFR_RNDN);
            for (unsigned order = 0; order < 3; ++order)
                check(input, order, precision);
        }
        for (unsigned i = 1; i <= 32; ++i) {
            mpfr_set_ui(input, 37 * i, MPFR_RNDN);
            mpfr_div_ui(input, input, 43, MPFR_RNDN);
            check(input, 0, precision);
        }
        mpfr_clear(input);
        printf("PASS positive polygamma precision=%zu\n", precision);
        fflush(stdout);
    }
    if (selected) {
        printf("PASS isolated Gamma derivatives p=%zu: %zu assertions\n", selected, assertions);
        return 0;
    }
    const size_t reflection_bits[] = {53, 106, 256, 1024};
    for (size_t p = 0; p < sizeof(reflection_bits) / sizeof(*reflection_bits); ++p) {
        size_t precision = reflection_bits[p];
        mpfr_t input;
        mpfr_init2(input, precision);
        for (unsigned i = 1; i <= 24; ++i) {
            mpfr_set_si(input, -(long)(2 * i - 1), MPFR_RNDN);
            mpfr_div_2ui(input, input, 1, MPFR_RNDN);
            for (unsigned order = 0; order < 3; ++order)
                check(input, order, precision);
        }
        for (unsigned i = 1; i <= 32; ++i) {
            mpfr_set_si(input, -(long)(37 * i), MPFR_RNDN);
            mpfr_div_ui(input, input, 43, MPFR_RNDN);
            check(input, 0, precision);
        }
        mpfr_clear(input);
    }
    cancellation();
    dense_public_cases();
    public_domains();
    exact_and_named_cases();
    compact_exponents();
    scope_lifetimes();
    const int modes[] = {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
        current_mode = modes[m];
        if (fesetround(current_mode))
            abort();
        mpfr_t input;
        mpfr_init2(input, 106);
        for (unsigned i = 1; i <= 12; ++i) {
            mpfr_set_ui(input, i, MPFR_RNDN);
            mpfr_div_2ui(input, input, 1, MPFR_RNDN);
            for (unsigned order = 0; order < 3; ++order) {
                check(input, order, 53);
                if (fegetround() != current_mode)
                    abort();
            }
        }
        mpfr_clear(input);
    }
    if (fesetround(saved))
        abort();
    printf("PASS native Gamma derivatives: %zu assertions\n", assertions);
    return 0;
}
