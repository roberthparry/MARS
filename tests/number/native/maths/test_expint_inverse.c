/**
 * @file test_expint_inverse.c
 * @brief Independent widened-MPFR root checks for public native inverse Ei/E1/Li branches.
 *
 * Two reference budgets independently reconstruct each stored, fractional or named target and solve
 * its positive-root equation. All host modes, immutable source handles, final precision and active
 * caller scopes are checked. The candidate receives no reference result or iteration data.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_INVEXPINT_REFERENCE_ACCESS
#include "invexpint_reference.h"

static size_t precision, assertions, selected;
static unsigned family, mode;
static number2_t (*const functions[])(number2_t) = {
    num2_invEi, num2_invE1, num2_invLi
};

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL inverse integral p=%zu family=%u case=%zu mode=%u: %s errno=%d\n",
                precision, family, selected, mode, message, errno);
        abort();
    }
}

static void argument(mpfr_ptr output, number2_t source, unsigned kind)
{
    if (kind == 1) {
        mpfr_set_ui(output, 17, MPFR_RNDN);
        mpfr_div_ui(output, output, 43, MPFR_RNDN);
    } else if (kind == 2)
        mpfr_const_pi(output, MPFR_RNDN);
    else if (kind == 3)
        mpfr_const_euler(output, MPFR_RNDN);
    else
        require(test_num2_to_mpfr(source, output), "original stored target");
}

static void reference(mpfr_ptr output, number2_t source, unsigned kind, size_t extra)
{
    size_t working = 2 * precision + extra;
    mpfr_t target;
    mpfr_init2(target, working);
    argument(target, source, kind);
    if (family == 2) {
        mpfr_t root;
        mpfr_init2(root, working);
        require(invexpint_reference(root, target, false, working), "independent Ei root for inverse Li");
        mpfr_exp(output, root, MPFR_RNDN);
        mpfr_clear(root);
    } else
        require(invexpint_reference(output, target, family == 1, working), "independent reference convergence");
    mpfr_clear(target);
}

static void check(number2_t source, unsigned kind)
{
    number2_t snapshot = num2_clone(source);
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    reference(expected, source, kind, 512);
    reference(confirmed, source, kind, 1024);
    require(mpfr_equal_p(expected, confirmed), "two independently widened root roundings");
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number2_t result = functions[family](source);
        require(num2_is_valid(result) && test_num2_to_mpfr(result, actual), "native owning inverse result");
        if (!mpfr_equal_p(actual, expected)) {
            mpfr_out_str(stderr, 16, 0, actual, MPFR_RNDN);
            fputc('\n', stderr);
            mpfr_out_str(stderr, 16, 0, expected, MPFR_RNDN);
            fputc('\n', stderr);
        }
        require(mpfr_equal_p(actual, expected) && num2_get_prec_bits(result) == precision,
                "independent inverse rounding and final precision");
        require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                fegetround() == modes[mode], "source, default and host mode unchanged");
        num2_destroy(&result);
    }
    require(!fesetround(saved), "restore host mode");
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
    num2_destroy(&snapshot);
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *chosen = getenv("NUMBER2_INVEXPINT_PRECISION"), *case_choice = getenv("NUMBER2_INVEXPINT_CASE");
    const char *family_choice = getenv("NUMBER2_INVEXPINT_FAMILY");
    const char *random_choice = getenv("NUMBER2_INVEXPINT_RANDOM");
    size_t random_count = random_choice ? strtoul(random_choice, NULL, 10) : 0;
    precision = chosen ? strtoul(chosen, NULL, 10) : 53;
    require(scope && !num2_set_default_prec_bits(precision), "caller scope and requested precision");
    require(random_count <= 10000, "bounded full-width sweep");
    mpfr_t generated;
    mpfr_init2(generated, precision);
    uint64_t stream = UINT64_C(0x94d049bb133111eb);
    const long exponents[] = {-1400, -256, -16, -4, 0, 1, 4, 8, 10, 20, 256, 1400};
    const double values[] = {-100, -10, -1, -.5, 0, .000001, .1, .5, 1, 2, 10, 100};
    for (family = 0; family < 3; ++family) {
        bool active_family = !family_choice || family == strtoul(family_choice, NULL, 10);
        size_t count = sizeof(values) / sizeof(*values);
        for (selected = 0; selected < count + 3; ++selected) {
            if (!active_family || (case_choice && selected != strtoul(case_choice, NULL, 10)))
                continue;
            if (family == 1 && selected < count && values[selected] <= 0)
                continue;
            unsigned kind = selected < count ? 0 : (unsigned)(selected - count + 1);
            number2_t source = kind == 1 ? num2_create_from_frac(17, 43) : kind == 2 ? num2_clone(NUM2_PI) :
                               kind == 3 ? num2_clone(NUM2_EULER_MASCHERONI) : num2_create_from_double(values[selected]);
            require(num2_is_valid(source), "original target construction");
            check(source, kind);
            num2_destroy(&source);
        }
        for (size_t index = 0; index < random_count; ++index) {
            selected = 1000 + index;
            mpfr_set_zero(generated, 1);
            for (size_t word = 0; word < (precision + 63) / 64; ++word) {
                stream ^= stream >> 12;
                stream ^= stream << 25;
                stream ^= stream >> 27;
                mpfr_mul_2ui(generated, generated, 64, MPFR_RNDN);
                mpfr_add_ui(generated, generated, stream * UINT64_C(0x2545f4914f6cdd1d), MPFR_RNDN);
            }
            long exponent = exponents[index % (sizeof(exponents) / sizeof(*exponents))];
            if (family == 1 && exponent > 10)
                exponent = 10;
            mpfr_mul_2si(generated, generated, exponent - mpfr_get_exp(generated), MPFR_RNDN);
            if (family != 1 && exponent <= 10 && index % 2)
                mpfr_neg(generated, generated, MPFR_RNDN);
            if (!active_family || (case_choice && selected != strtoul(case_choice, NULL, 10)))
                continue;
            number2_t source = test_num2_from_mpfr(generated);
            require(num2_is_valid(source), "full-width stored original target");
            check(source, 0);
            num2_destroy(&source);
        }
        if (!case_choice && active_family) {
            errno = 0;
            number2_t invalid = functions[family]((number2_t){0});
            require(!num2_is_valid(invalid) && errno == EINVAL, "invalid target rejected");
            num2_destroy(&invalid);
            errno = 0;
            invalid = functions[family](NUM2_I);
            require(!num2_is_valid(invalid) && errno == EDOM, "unsupported complex target rejected");
            num2_destroy(&invalid);
        }
    }
    mpfr_clear(generated);
    if (!case_choice && (!family_choice || strtoul(family_choice, NULL, 10) == 1)) {
        const number2_t targets[] = {NUM2_ZERO, NUM2_NEG_ONE};
        for (size_t index = 0; index < sizeof(targets) / sizeof(*targets); ++index) {
            errno = 0;
            number2_t invalid = num2_invE1(targets[index]);
            require(!num2_is_valid(invalid) && errno == EDOM, "non-positive E1 target rejected");
            num2_destroy(&invalid);
        }
    }
    mpfr_free_cache();
    printf("PASS %zu inverse-integral assertions p=%zu\n", assertions, precision);
    return 0;
}
