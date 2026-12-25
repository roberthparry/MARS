/**
 * @file test_polygamma.c
 * @brief General-order Gamma derivative identities and independent wider reference comparisons.
 *
 * Integer and half-integer identities use MPFR zeta and Gamma rather than the candidate's Bernoulli
 * expansion. Ordinary positive and negative dyadics are also checked against two wider evaluations
 * from the established Number implementation. Every candidate call includes owning result release.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <gmp.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"

static size_t assertions;

/* High-order tails decay quickly. This independent direct reference sums the original meromorphic
 * reciprocal series, bounding its unsummed positive tail by the integral plus its first term. */
static void convergent_reference(mpfr_ptr result, mpfr_srcptr x, unsigned order)
{
    size_t p = mpfr_get_prec(result);
    mpfr_t at, factorial, power, term, sum, bound, integral;
    mpfr_inits2(p + 64, at, factorial, power, term, sum, bound, integral, (mpfr_ptr)0);
    mpfr_set(at, x, MPFR_RNDN);
    mpfr_set_ui(factorial, (unsigned long)order + 1, MPFR_RNDN);
    mpfr_gamma(factorial, factorial, MPFR_RNDN);
    mpfr_set_zero(sum, 1);
    for (size_t k = 0;; ++k) {
        mpfr_pow_ui(power, at, (unsigned long)order + 1, MPFR_RNDN);
        mpfr_div(term, factorial, power, MPFR_RNDN);
        mpfr_add(sum, sum, term, MPFR_RNDN);
        mpfr_add_ui(at, at, 1, MPFR_RNDN);
        if (mpfr_sgn(at) > 0) {
            mpfr_pow_ui(power, at, order, MPFR_RNDD);
            mpfr_div(integral, factorial, power, MPFR_RNDU);
            mpfr_div_ui(integral, integral, order, MPFR_RNDU);
            mpfr_mul(power, power, at, MPFR_RNDD);
            mpfr_div(bound, factorial, power, MPFR_RNDU);
            mpfr_add(bound, bound, integral, MPFR_RNDU);
            if (mpfr_get_exp(bound) < mpfr_get_exp(sum) - (mpfr_exp_t)p - 16)
                break;
        }
        if (k > 1000000)
            abort();
    }
    if (!(order & 1))
        mpfr_neg(sum, sum, MPFR_RNDN);
    mpfr_set(result, sum, MPFR_RNDN);
    mpfr_clears(at, factorial, power, term, sum, bound, integral, (mpfr_ptr)0);
}

static void established(mpfr_ptr result, mpfr_srcptr x, unsigned order)
{
    size_t p = mpfr_get_prec(result), saved = legacy_num_get_default_prec_bits();
    char *input = NULL;
    if (mpfr_asprintf(&input, "%.*Rg", (int)(mpfr_get_prec(x) / 3 + 32), x) < 0 ||
        legacy_num_set_default_prec_bits(p))
        abort();
    legacy_number_t source = legacy_num_create_from_string(input);
    mpfr_free_str(input);
    legacy_number_t value = legacy_num_polygamma(order, source);
    string_t *text = legacy_num_is_finite(value) ? legacy_num_to_string(value) : NULL;
    if (!text || mpfr_set_str(result, string_c_str(text), 10, MPFR_RNDN)) {
        fprintf(stderr, "FAIL established reference m=%u p=%zu errno=%d\n", order, p, errno);
        abort();
    }
    string_free(text);
    legacy_num_destroy(&value);
    legacy_num_destroy(&source);
    if (legacy_num_set_default_prec_bits(saved))
        abort();
}

/* psi_m(1)=(-1)^(m+1)*m!*zeta(m+1); the half argument adds 2^(m+1)-1.
 * Finite recurrence reaches other integer and half-integer fixtures independently of reflection. */
static void identity(mpfr_ptr result, long half_units, unsigned order)
{
    size_t p = mpfr_get_prec(result);
    mpfr_t factorial, factor, at, term;
    mpfr_inits2(p, factorial, factor, at, term, (mpfr_ptr)0);
    mpfr_set_ui(factorial, (unsigned long)order + 1, MPFR_RNDN);
    mpfr_gamma(factorial, factorial, MPFR_RNDN);
    mpfr_zeta_ui(result, (unsigned long)order + 1, MPFR_RNDN);
    bool half = half_units & 1;
    if (half) {
        mpfr_set_ui_2exp(factor, 1, (mpfr_exp_t)order + 1, MPFR_RNDN);
        mpfr_sub_ui(factor, factor, 1, MPFR_RNDN);
        mpfr_mul(result, result, factor, MPFR_RNDN);
    }
    mpfr_mul(result, result, factorial, MPFR_RNDN);
    if (!(order & 1))
        mpfr_neg(result, result, MPFR_RNDN);
    long start = half ? 1 : 2;
    for (long k = start; k != half_units;) {
        bool downward = k > half_units;
        if (downward)
            k -= 2;
        mpfr_set_si(at, k, MPFR_RNDN);
        mpfr_div_2ui(at, at, 1, MPFR_RNDN);
        mpfr_pow_ui(term, at, (unsigned long)order + 1, MPFR_RNDN);
        mpfr_div(term, factorial, term, MPFR_RNDN);
        if ((order & 1) == downward)
            mpfr_add(result, result, term, MPFR_RNDN);
        else
            mpfr_sub(result, result, term, MPFR_RNDN);
        if (!downward)
            k += 2;
    }
    mpfr_clears(factorial, factor, at, term, (mpfr_ptr)0);
}

static void check_result(number_t source, mpfr_srcptr expected, unsigned order, size_t precision)
{
    mpfr_t actual;
    mpfr_init2(actual, precision);
    number_t original = num_clone(source);
    number_t result = num_polygamma(order, source);
    int reported = errno;
    number_t real = num_is_valid(result) ? num_real_part(result) : (number_t){0};
    number_t imaginary = num_is_valid(result) ? num_imag_part(result) : (number_t){0};
    bool valid = num_is_valid(result) && num_is_valid(real) && test_num_to_mpfr(real, actual);
    if (!valid || !mpfr_equal_p(expected, actual) || num_get_effective_prec_bits(result) != precision ||
        !num_is_valid(imaginary) || !num_is_zero(imaginary) || !num_eq(source, original) ||
        num_get_default_prec_bits() != precision) {
        fprintf(stderr, "FAIL polygamma m=%u p=%zu errno=%d valid=%d mode=%d\n",
                order, precision, reported, valid, fegetround());
        mpfr_fprintf(stderr, "expected=%.60Rg actual=%.60Rg\n", expected, actual);
        abort();
    }
    assertions += 5;
    num_destroy(&real);
    num_destroy(&imaginary);
    num_destroy(&result);
    num_destroy(&original);
    mpfr_clear(actual);
}

static void check(double input, unsigned order, size_t precision, bool dense)
{
    if (getenv("NUMBER_TEST_TRACE")) {
        fprintf(stderr, "CHECK m=%u p=%zu x=%a dense=%d\n", order, precision, input, dense);
        fflush(stderr);
    }
    if (num_set_default_prec_bits(precision))
        abort();
    mpfr_t x, first, second;
    mpfr_init2(x, precision > 53 ? precision : 53);
    mpfr_set_d(x, input, MPFR_RNDN);
    if (dense) {
        mpfr_t offset;
        mpfr_init2(offset, mpfr_get_prec(x));
        mpfr_set_ui(offset, 17, MPFR_RNDN);
        mpfr_div_ui(offset, offset, 43, MPFR_RNDN);
        mpfr_add(x, x, offset, MPFR_RNDN);
        mpfr_clear(offset);
    }
    unsigned identity_loss = 0;
    unsigned long extent = (unsigned long)(input < 0 ? -input * 2 : input * 2) + 2;
    while (extent >>= 1)
        ++identity_loss;
    double twice = input * 2;
    bool simple_identity = !dense && twice == (long)twice;
    size_t reference_extra = simple_identity && input != 1 && input != .5 ?
                            ((size_t)order + 1) * identity_loss : 0;
    mpfr_init2(first, precision + 256 + reference_extra);
    mpfr_init2(second, precision + 512 + reference_extra);
    if (simple_identity) {
        identity(first, (long)twice, order);
        identity(second, (long)twice, order);
    } else if (order >= 257) {
        convergent_reference(first, x, order);
        convergent_reference(second, x, order);
    } else {
        established(first, x, order);
        established(second, x, order);
    }
    mpfr_prec_round(first, precision, MPFR_RNDN);
    mpfr_prec_round(second, precision, MPFR_RNDN);
    if (!mpfr_equal_p(first, second)) {
        fprintf(stderr, "FAIL reference disagreement m=%u p=%zu x=%a\n", order, precision, input);
        abort();
    }
    number_t source = test_num_from_mpfr(x);
    if (num_set_prec_bits(&source, precision))
        abort();
    /* Fixture values are short dyadics; even p=1 uses their exact original source where possible. */
    if (precision < 53) {
        num_destroy(&source);
        mpq_t fraction;
        mpq_init(fraction);
        mpfr_get_q(fraction, x);
        source = test_num_from_q(fraction);
        mpq_clear(fraction);
    }
    check_result(source, first, order, precision);
    num_destroy(&source);
    mpfr_clears(x, first, second, (mpfr_ptr)0);
}

static void named_cases(void)
{
    const number_t constants[] = {NUM_PI, NUM_E, NUM_EULER_MASCHERONI, NUM_PHI, NUM_LN2};
    const size_t precisions[] = {1, 53, 106, 256};
    const unsigned orders[] = {3, 7, 16};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (num_set_default_prec_bits(precision))
            abort();
        for (unsigned selected = 0; selected < 5; ++selected)
            for (unsigned m = 0; m < 3; ++m) {
                mpfr_t values[2], x;
                mpfr_init2(x, precision + 768);
                for (unsigned k = 0; k < 2; ++k) {
                    size_t work = precision + 256 * (k + 1);
                    mpfr_init2(values[k], work);
                    mpfr_set_prec(x, work);
                    if (!selected)
                        mpfr_const_pi(x, MPFR_RNDN);
                    else if (selected == 1) {
                        mpfr_set_ui(x, 1, MPFR_RNDN);
                        mpfr_exp(x, x, MPFR_RNDN);
                    } else if (selected == 2)
                        mpfr_const_euler(x, MPFR_RNDN);
                    else if (selected == 3) {
                        mpfr_sqrt_ui(x, 5, MPFR_RNDN);
                        mpfr_add_ui(x, x, 1, MPFR_RNDN);
                        mpfr_div_2ui(x, x, 1, MPFR_RNDN);
                    } else
                        mpfr_const_log2(x, MPFR_RNDN);
                    established(values[k], x, orders[m]);
                    mpfr_prec_round(values[k], precision, MPFR_RNDN);
                }
                if (!mpfr_equal_p(values[0], values[1]))
                    abort();
                check_result(constants[selected], values[0], orders[m], precision);
                number_t container = num_create_from_parts(constants[selected], NUM_ZERO);
                check_result(container, values[0], orders[m], precision);
                num_destroy(&container);
                mpfr_clears(x, values[0], values[1], (mpfr_ptr)0);
            }
    }
}

static void rounding_modes(void)
{
    const int modes[] = {FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const size_t precisions[] = {1, 53, 106, 256};
    const unsigned orders[] = {3, 7, 16};
    int saved = fegetround();
    for (unsigned mode = 0; mode < 3; ++mode) {
        if (fesetround(modes[mode]))
            abort();
        for (unsigned p = 0; p < 4; ++p)
            for (unsigned m = 0; m < 3; ++m) {
                check(1.25, orders[m], precisions[p], false);
                check(-1.25, orders[m], precisions[p], false);
            }
    }
    if (fesetround(saved))
        abort();
}

static void dispatch_cases(void)
{
    static number_t (*const aliases[])(number_t) = {num_digamma, num_trigamma, num_tetragamma};
    number_t real = num_create_from_frac(-7, 8);
    for (unsigned order = 0; order < 3; ++order) {
        number_t first = aliases[order](real), second = num_polygamma(order, real);
        if (!num_is_valid(first) || !num_is_valid(second) || !num_eq(first, second))
            abort();
        assertions += 3;
        num_destroy(&first);
        num_destroy(&second);
    }
    num_destroy(&real);
    number_t complex = num_create_from_parts(NUM_ZERO, NUM_ONE);
    size_t precision = num_get_effective_prec_bits(complex);
    for (unsigned order = 3; order <= 16; ++order) {
        number_t invalid = num_polygamma(order, (number_t){0});
        if (num_is_valid(invalid) || errno != EINVAL)
            abort();
        number_t pole = num_polygamma(order, NUM_ZERO);
        if (num_is_valid(pole) || errno != EDOM)
            abort();
        number_t nonreal = num_polygamma(order, complex);
        /* Independent Cartesian accuracy lives in test_complex_polygamma; this fixture checks admission. */
        if (!num_is_valid(nonreal) || num_get_effective_prec_bits(nonreal) != precision)
            abort();
        num_destroy(&nonreal);
        assertions += 6;
    }
    num_destroy(&complex);
}

int main(int argc, char **argv)
{
    size_t saved = num_get_default_prec_bits();
    mpfr_exp_t old_min = mpfr_get_emin(), old_max = mpfr_get_emax();
    if (mpfr_set_emin(mpfr_get_emin_min()) || mpfr_set_emax(mpfr_get_emax_max()))
        abort();
    if (argc == 4 || argc == 5) {
        check(strtod(argv[1], NULL), (unsigned)strtoul(argv[2], NULL, 10), strtoul(argv[3], NULL, 10), argc == 5);
    } else if (argc == 1) {
        static const size_t precisions[] = {1, 53, 106, 256, 1024};
        static const unsigned orders[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 31, 64, 128, 257};
        static const double inputs[] = {
            1, .5, 2, 8, -.5, -1.5, -16.5, .125, 1.25, -1.25, -5.125, -128.25, -128.5, -1024.5
        };
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p)
            for (size_t m = 0; m < sizeof(orders) / sizeof(*orders); ++m) {
                for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i)
                    check(inputs[i], orders[m], precisions[p], false);
                if (precisions[p] >= 53 && orders[m] <= 16)
                    for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i)
                        check(inputs[i], orders[m], precisions[p], true);
                printf("PASS polygamma order=%u precision=%zu\n", orders[m], precisions[p]);
                fflush(stdout);
            }
        dispatch_cases();
        check(1, UINT_MAX, 53, false);
        check(.125, UINT_MAX, 106, false);
        const size_t wide_precisions[] = {4096, 16384};
        const unsigned wide_orders[] = {3, 7, 16};
        for (unsigned p = 0; p < 2; ++p)
            for (unsigned m = 0; m < 3; ++m) {
                check(.125, wide_orders[m], wide_precisions[p], false);
                check(-1.25, wide_orders[m], wide_precisions[p], false);
                check(-128.5, wide_orders[m], wide_precisions[p], false);
                check(.125, wide_orders[m], wide_precisions[p], true);
                check(-128.5, wide_orders[m], wide_precisions[p], true);
            }
        named_cases();
        rounding_modes();
    } else
        return 2;
    if (num_set_default_prec_bits(saved) || mpfr_set_emin(old_min) || mpfr_set_emax(old_max))
        abort();
    mpfr_free_cache();
    printf("PASS general polygamma: %zu comparisons\n", assertions);
    return 0;
}
