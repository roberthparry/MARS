/**
 * @file test_clausen_inverse.c
 * @brief Independent selected real and Cartesian inverse Clausen accuracy and ownership checks.
 *
 * Two widened positive-term references prove exact output rounding cells. Original finite, exact,
 * named, tiny and stationary-endpoint targets exercise the private real implementation. Separate
 * direct-zeta MPC sums enclose Cartesian inverse disks before native results are inspected. Source/
 * default preservation and all four host modes are stateful checks; no native forward value supplies
 * a reference target or expected inverse output. Public integration remains separate work.
 * An optional NUMBER_CLAUSEN_INV_TRACE environment flag locates long independent-reference or native phases.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number-t.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER_CLAUSEN_REFERENCE_ACCESS
#include "clausen_reference.h"

static size_t precision, selected, selection = SIZE_MAX, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL real inverse Cl2 p=%zu case=%zu: %s errno=%d\n",
                precision, selected, message, errno);
        abort();
    }
}

static bool wanted(size_t value)
{
    return selection == SIZE_MAX || value == selection;
}

static void phase(const char *name)
{
    if (getenv("NUMBER_CLAUSEN_INV_TRACE")) {
        fprintf(stderr, "phase p=%zu case=%zu: %s\n", precision, selected, name);
        fflush(stderr);
    }
}

static void check(number_t source)
{
    if (!wanted(selected))
        return;
    number_t original = num_clone(source);
    mpfr_t expected, confirmed, actual;
    mpfr_inits2(precision, expected, confirmed, actual, (mpfr_ptr)0);
    phase("real reference160");
    require(test_clausen2_inverse_reference(source, 160, expected), "independent inverse rounding cell");
    phase("real reference256");
    require(test_clausen2_inverse_reference(source, 256, confirmed), "restarted wider inverse rounding cell");
    require(mpfr_equal_p(expected, confirmed), "independent guard budgets agree");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        phase("real native owner");
        require(!fesetround(modes[mode]), "select host mode");
        size_t default_precision = num_get_default_prec_bits(), source_precision = num_get_prec_bits(source);
        numr_t input = num_real_borrow(source);
        numf_t *result = numf_clausen2_inverse(&input, precision);
        number_t owner = result ? num_float_publish(result) : (number_t){0};
        require(num_is_valid(owner), "enclosed native real inverse");
        require(num_get_effective_prec_bits(owner) == precision && test_num_real_to_mpfr(owner, actual),
                "independent owning result precision and export");
        if (!mpfr_equal_p(actual, expected) || mpfr_signbit(actual) != mpfr_signbit(expected)) {
            mpfr_fprintf(stderr, "actual=%Ra expected=%Ra\n", actual, expected);
            require(false, "independently rounded real inverse");
        }
        ++assertions;
        require(num_eq(source, original) && num_get_prec_bits(source) == source_precision,
                "complete original source and precision preserved");
        require(fegetround() == modes[mode] && num_get_default_prec_bits() == default_precision,
                "host mode and default preserved");
        num_destroy(&owner);
    }
    require(!fesetround(saved), "restore host mode");
    num_destroy(&original);
    mpfr_clears(expected, confirmed, actual, (mpfr_ptr)0);
}

static void reject(number_t source)
{
    if (!wanted(selected))
        return;
    numr_t input = num_real_borrow(source);
    errno = 0;
    numf_t *result = numf_clausen2_inverse(&input, precision);
    require(!result && errno == EDOM, "original target outside the increasing real branch rejected");
    numf_free(result);
}

static void check_complex(number_t real, number_t imaginary)
{
    if (!wanted(selected))
        return;
    mpfr_t expected[2], confirmed[2], actual;
    mpfr_inits2(precision, expected[0], expected[1], confirmed[0], confirmed[1], actual, (mpfr_ptr)0);
    phase("complex reference160");
    require(test_clausen2_complex_inverse_reference(real, imaginary, 160, expected[0], expected[1]),
            "independent complex inverse disk");
    phase("complex reference256");
    require(test_clausen2_complex_inverse_reference(real, imaginary, 256, confirmed[0], confirmed[1]) &&
            mpfr_equal_p(expected[0], confirmed[0]) && mpfr_equal_p(expected[1], confirmed[1]),
            "independently wider complex inverse disk agrees");
    number_t snapshots[2] = {num_clone(real), num_clone(imaginary)};
    size_t source_precision[2] = {num_get_prec_bits(real), num_get_prec_bits(imaginary)};
    numr_t r = num_real_borrow(real), i = num_real_borrow(imaginary);
    numc_t *source = numc_create(&r, &i);
    require(source && num_is_valid(snapshots[0]) && num_is_valid(snapshots[1]), "original component owners");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        phase("complex native owner");
        require(!fesetround(modes[mode]), "select complex host mode");
        size_t default_precision = num_get_default_prec_bits();
        numc_t *result = numc_clausen2_inverse(source, precision);
        number_t owner = result ? num_complex_publish(result) : (number_t){0};
        require(num_is_valid(owner), "enclosed native complex inverse owner");
        if (selected == 360 && mode + 1 == sizeof(modes) / sizeof(*modes)) {
            numc_free(source);
            source = NULL;
        }
        number_t parts[2] = {num_real_part(owner), num_imag_part(owner)};
        for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
            require(num_get_effective_prec_bits(parts[coordinate]) == precision &&
                    test_num_real_to_mpfr(parts[coordinate], actual), "independent complex result precision and export");
            if (!mpfr_equal_p(actual, expected[coordinate])) {
                mpfr_fprintf(stderr, "component=%u actual=%Ra expected=%Ra\n", coordinate, actual, expected[coordinate]);
                require(false, "independently rounded complex inverse");
            }
            ++assertions;
        }
        require(num_eq(real, snapshots[0]) && num_eq(imaginary, snapshots[1]) &&
                num_get_prec_bits(real) == source_precision[0] &&
                num_get_prec_bits(imaginary) == source_precision[1], "both original sources and precisions preserved");
        require(fegetround() == modes[mode] && num_get_default_prec_bits() == default_precision,
                "complex host mode and default preserved");
        num_destroy(parts);
        num_destroy(parts + 1);
        num_destroy(&owner);
    }
    require(!fesetround(saved), "restore complex host mode");
    numc_free(source);
    num_destroy(snapshots);
    num_destroy(snapshots + 1);
    mpfr_clears(expected[0], expected[1], confirmed[0], confirmed[1], actual, (mpfr_ptr)0);
}

int main(void)
{
    NUM_SCOPE(scope);
    const char *budget = getenv("NUMBER_CLAUSEN_INV_PRECISION"), *choice = getenv("NUMBER_CLAUSEN_INV_CASE");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    if (choice)
        selection = strtoul(choice, NULL, 10);
    require(scope && !num_set_default_prec_bits(precision), "scope and explicit precision");
    static const double values[] = {.000001, .125, .5, .75, .9, 1, 1.01, 1.014, 1.0149};
    for (size_t index = 0; index < sizeof(values) / sizeof(*values); ++index) {
        selected = index;
        number_t source = num_create_from_double(values[index]);
        check(source);
        num_destroy(&source);
    }
    selected = 20;
    number_t fraction = num_create_from_frac(1, 3);
    check(fraction);
    num_destroy(&fraction);
    selected = 21;
    check(NUM_LN2);
    selected = 22;
    check(NUM_CATALAN);
    selected = 23;
    check(NUM_EULER_MASCHERONI);
    selected = 24;
    number_t named_owner = num_const_prec(NUM_LN2, precision);
    check(named_owner);
    num_destroy(&named_owner);
    for (unsigned sign = 0; sign < 2; ++sign) {
        selected = 30 + sign;
        number_t zero = num_create_from_double(sign ? -0.0 : 0.0);
        check(zero);
        num_destroy(&zero);
    }
    static const long exponents[] = {-512, -20000};
    mpfr_t value;
    mpfr_init2(value, precision);
    for (unsigned index = 0; index < sizeof(exponents) / sizeof(*exponents); ++index) {
        selected = 40 + index;
        mpfr_set_ui_2exp(value, 3, exponents[index], MPFR_RNDN);
        number_t source = test_num_from_mpfr(value);
        check(source);
        num_destroy(&source);
    }
    if (wanted(100) || wanted(101)) {
        require(test_clausen2_reference(NUM_PI_3, 256, value), "independent stationary maximum snapshot");
        mpfr_nextbelow(value);
        selected = 100;
        number_t below = test_num_from_mpfr(value);
        check(below);
        num_destroy(&below);
        mpfr_nextabove(value);
        mpfr_nextabove(value);
        selected = 101;
        number_t above = test_num_from_mpfr(value);
        reject(above);
        num_destroy(&above);
    }
    if (wanted(110) || wanted(111)) {
        mpfr_t point, offset, target;
        mpfr_inits2(precision + 128, point, offset, (mpfr_ptr)0);
        mpfr_init2(target, precision + 96);
        mpfr_set_ui_2exp(point, 1, -1, MPFR_RNDN);
        mpfr_set_ui_2exp(offset, 1, -(mpfr_exp_t)precision - 1, MPFR_RNDN);
        mpfr_add(point, point, offset, MPFR_RNDN);
        number_t midpoint = test_num_from_mpfr(point);
        require(test_clausen2_reference(midpoint, 256, target), "independent exact output midpoint ordinate");
        num_destroy(&midpoint);
        mpfr_nextbelow(target);
        selected = 110;
        number_t below = test_num_from_mpfr(target);
        check(below);
        num_destroy(&below);
        mpfr_nextabove(target);
        mpfr_nextabove(target);
        selected = 111;
        number_t above = test_num_from_mpfr(target);
        check(above);
        num_destroy(&above);
        mpfr_clears(point, offset, target, (mpfr_ptr)0);
    }
    selected = 200;
    number_t negative = num_create_from_long(-1);
    reject(negative);
    num_destroy(&negative);
    selected = 201;
    number_t excessive = num_create_from_frac(51, 50);
    reject(excessive);
    num_destroy(&excessive);
    static const double points[][2] = {{.000001,.000001}, {.125,.125}, {.5,.25}, {.9,.125},
                                      {1,.125}, {1.01,.125}, {1.5,.25}, {2,.25}, {3,.25},
                                      {.5,-.25}, {.000001,-.0000005}, {1.0149,.000001}};
    mpfr_set_prec(value, precision + 96);
    for (size_t index = 0; index < sizeof(points) / sizeof(*points); ++index) {
        selected = 300 + index;
        if (!wanted(selected))
            continue;
        mpfr_set_d(value, points[index][0], MPFR_RNDN);
        number_t real = test_num_from_mpfr(value);
        mpfr_set_d(value, points[index][1], MPFR_RNDN);
        number_t imaginary = test_num_from_mpfr(value);
        check_complex(real, imaginary);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    selected = 320;
    number_t real_fraction = num_create_from_frac(1, 3), imaginary_fraction = num_create_from_frac(1, 7);
    check_complex(real_fraction, imaginary_fraction);
    num_destroy(&real_fraction);
    num_destroy(&imaginary_fraction);
    selected = 321;
    number_t eighth = num_create_from_frac(1, 8);
    check_complex(NUM_LN2, eighth);
    num_destroy(&eighth);
    static const long transverse[] = {-80, -512, -20000};
    for (unsigned index = 0; index < sizeof(transverse) / sizeof(*transverse); ++index) {
        selected = 330 + index;
        if (!wanted(selected))
            continue;
        mpfr_set_ui_2exp(value, 3, transverse[index], MPFR_RNDN);
        number_t imaginary = test_num_from_mpfr(value);
        number_t real = num_create_from_frac(1, 2);
        check_complex(real, imaginary);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    for (unsigned index = 0; index < sizeof(transverse) / sizeof(*transverse); ++index) {
        selected = 340 + index;
        if (!wanted(selected))
            continue;
        mpfr_set_si_2exp(value, -3, transverse[index], MPFR_RNDN);
        number_t imaginary = test_num_from_mpfr(value);
        number_t real = num_create_from_frac(1, 2);
        check_complex(real, imaginary);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    selected = 350;
    if (wanted(selected)) {
        mpfr_set_ui_2exp(value, 3, -512, MPFR_RNDN);
        number_t real = test_num_from_mpfr(value);
        mpfr_set_ui_2exp(value, 3, -20000, MPFR_RNDN);
        number_t imaginary = test_num_from_mpfr(value);
        check_complex(real, imaginary);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    selected = 360;
    if (wanted(selected)) {
        number_t real = num_create_from_frac(1, 2);
        mpfr_set_ui_2exp(value, 3, -512, MPFR_RNDN);
        number_t imaginary = test_num_from_mpfr(value);
        check_complex(real, imaginary);
        num_destroy(&real);
        num_destroy(&imaginary);
    }
    for (unsigned wide = 0; wide < 2; ++wide) {
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 370 + 2 * wide + sign;
            if (!wanted(selected))
                continue;
            mpfr_t maximum;
            mpfr_init2(maximum, precision + (wide ? 512 : 0));
            require(test_clausen2_reference(NUM_PI_3, 256, maximum), "original stationary target snapshot");
            mpfr_nextbelow(maximum);
            number_t real = test_num_from_mpfr(maximum);
            mpfr_set_si_2exp(value, sign ? -3 : 3, -20000, MPFR_RNDN);
            number_t imaginary = test_num_from_mpfr(value);
            check_complex(real, imaginary);
            num_destroy(&real);
            num_destroy(&imaginary);
            mpfr_clear(maximum);
        }
    }
    mpfr_clear(value);
    printf("PASS %zu private inverse Clausen assertions p=%zu\n", assertions, precision);
    return 0;
}
