/**
 * @file test_zeta.c
 * @brief Native inverse-zeta values, ordinals, precision and ownership against independent numerical digits.
 *
 * Published zero-height intervals distinguish ordinals; the production arbitrary-precision forward
 * implementation checks residuals independently of native coefficients and arithmetic. Real and complex
 * source precision, conjugation and invalid discrete indices are stateful executable fixtures. Reference
 * libraries are linked only into this test programme, never the independent implementation archive.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#include "string-t.h"

static unsigned assertions;

static void require(bool condition, const char *label, size_t bits)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL zeta p=%zu: %s (errno=%d)\n", bits, label, errno);
        exit(1);
    }
}

static legacy_number_t copied_real(number_t source)
{
    number_t numerator = {0}, denominator = {0};
    if (!number_real_fraction_parts(source, &numerator, &denominator)) return LEGACY_NUM_NAN;
    char *a = num_to_c_string(numerator), *b = num_to_c_string(denominator);
    legacy_number_t value = a && b ? legacy_num_div(legacy_num_create_from_string(a), legacy_num_create_from_string(b)) : LEGACY_NUM_NAN;
    free(a); free(b);
    num_destroy(&numerator); num_destroy(&denominator);
    return value;
}

static legacy_number_t copied(number_t source)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    legacy_number_t a = copied_real(real), b = copied_real(imaginary);
    legacy_number_t value = legacy_num_is_zero(b) ? a : legacy_num_add(a, legacy_num_mul(LEGACY_NUM_I, b));
    num_destroy(&real); num_destroy(&imaginary);
    return value;
}

static number_t fixture(const char *text, size_t bits)
{
    if (!strcmp(text, "pi")) return NUM_PI;
    if (!strchr(text, 'i')) return num_create_from_string(text);
    char *end;
    double real = strtod(text, &end), imaginary = strtod(end, &end);
    require(*end == 'i' && !end[1], "binary-exact complex fixture syntax", bits);
    return num_const_prec(num_create_from_parts(num_create_from_double(real),
                            num_create_from_double(imaginary)), bits);
}

static bool component_agrees(legacy_number_t actual, legacy_number_t expected, size_t bits)
{
    if (legacy_num_is_zero(expected)) return legacy_num_is_zero(actual);
    legacy_number_t tolerance = legacy_num_mul(legacy_num_abs(expected), legacy_num_ldexp(LEGACY_NUM_ONE, 8 - (int)bits));
    return legacy_num_is_finite(actual) && legacy_num_is_finite(expected) &&
        legacy_num_le(legacy_num_abs(legacy_num_sub(actual, expected)), tolerance);
}

static void check_forward(size_t bits, const char *text)
{
    LEGACY_NUM_SCOPE(scope);
    NUM_SCOPE(native_scope);
    num_set_default_prec_bits(bits);
    legacy_num_set_default_prec_bits(3 * bits + 256);
    number_t source = fixture(text, bits), original = num_clone(source);
    legacy_number_t reference_input = !strcmp(text, "pi") ? legacy_num_const(LEGACY_NUM_PI) : copied(source);
    number_t value = num_zeta(source), slope = num_zetap(source);
    legacy_number_t actual[] = {copied(value), copied(slope)};
    legacy_number_t expected[] = {legacy_num_zeta(reference_input), legacy_num_zetap(reference_input)};
    require(num_is_valid(value) && num_is_valid(slope), text, bits);
    require(num_get_prec_bits(value) == bits && num_get_prec_bits(slope) == bits,
            "forward value and slope retain requested precision", bits);
    for (unsigned result = 0; result < 2; ++result) {
        require(component_agrees(legacy_num_real_part(actual[result]), legacy_num_real_part(expected[result]), bits),
                "independent forward real-component accuracy", bits);
        require(component_agrees(legacy_num_imag_part(actual[result]), legacy_num_imag_part(expected[result]), bits),
                "independent forward imaginary-component accuracy", bits);
    }
    require(num_eq(source, original), "forward source is unchanged", bits);
}

static void check_pole_neighbours(void)
{
    NUM_SCOPE(scope);
    num_set_default_prec_bits(106);
    number_t power = number_shl_floor(NUM_ONE, 2000), distance = num_div(NUM_ONE, power);
    number_t slope = num_neg(number_shl_floor(NUM_ONE, 4000));
    for (unsigned side = 0; side < 2; ++side) {
        number_t point = side ? num_sub(NUM_ONE, distance) : num_add(NUM_ONE, distance);
        number_t expected = side ? num_neg(power) : power;
        require(num_eq(num_zeta(point), expected), "exact original pole distance survives capture", 106);
        require(num_eq(num_zetap(point), slope), "pole-neighbour slope preserves its exact leading scale", 106);
    }
    require(!num_is_valid(num_zeta(NUM_ONE)) && errno == EDOM, "true pole remains a domain error", 106);
}

/* These exact targets share a coarse contour request but require different root digits. Repeating
 * one after the other checks certificate reuse without permitting reuse of a numerical answer. */
static void check_shared_certificate(size_t bits, long index)
{
    LEGACY_NUM_SCOPE(scope);
    NUM_SCOPE(native_scope);
    num_set_default_prec_bits(bits);
    legacy_num_set_default_prec_bits(bits + 160);
    number_t imaginary = num_create_from_frac(1, 4);
    number_t real[] = {
        num_create_from_frac(1, 8),
        num_div(num_create_from_string("151115727451828646838273"),
            num_create_from_string("1208925819614629174706176"))
    };
    number_t targets[] = {num_create_from_parts(real[0], imaginary),
        num_create_from_parts(real[1], imaginary)};
    number_t original[] = {num_clone(targets[0]), num_clone(targets[1])};
    number_t ordinal = num_create_from_long(index);
    number_t roots[] = {num_zetainvn(targets[0], ordinal), num_zetainvn(targets[1], ordinal)};
    number_t repeated = num_zetainvn(targets[0], ordinal);
    require(num_is_valid(roots[0]) && num_is_valid(roots[1]) && num_is_valid(repeated),
            "shared contour certificate results", bits);
    require(!num_eq(roots[0], roots[1]), "different exact sources retain different root digits", bits);
    require(num_eq(roots[0], repeated), "revisited source retains the same root rounding", bits);
    require(num_to_double(real[0]) == num_to_double(real[1]), "coarse targets coincide", bits);
    legacy_number_t tolerance = legacy_num_ldexp(LEGACY_NUM_ONE, 12 - (int)bits);
    for (unsigned i = 0; i < 2; ++i) {
        legacy_number_t actual = copied(roots[i]), target = copied(targets[i]);
        require(legacy_num_le(legacy_num_abs(legacy_num_sub(legacy_num_zeta(actual), target)), tolerance),
                "distinct target independent widened residual", bits);
        require(num_get_prec_bits(roots[i]) == bits, "shared certificate retains physical result precision", bits);
        require(num_eq(targets[i], original[i]), "shared certificate leaves the exact source unchanged", bits);
        double height = num_to_double(num_imag_part(roots[i]));
        require(index > 0 ? height > 0 && height < 32 : height < 0 && height > -32,
                "shared certificate retains signed ordinal", bits);
    }
    require(num_get_default_prec_bits() == bits && legacy_num_get_default_prec_bits() == bits + 160,
            "shared certificate leaves both defaults unchanged", bits);
}

static void check(size_t bits, const char *target_text, int index, double lower, double upper)
{
    LEGACY_NUM_SCOPE(scope);
    NUM_SCOPE(native_scope);
    num_set_default_prec_bits(bits);
    legacy_num_set_default_prec_bits(bits + 80);
    number_t target = fixture(target_text, bits);
    number_t original = num_clone(target);
    number_t root = num_zetainvn(target, num_create_from_long(index));
    require(num_is_valid(root), "indexed inverse converges", bits);
    require(num_get_prec_bits(root) == bits, "target precision is retained", bits);
    require(num_eq(original, target), "borrowed target is unchanged", bits);
    legacy_number_t actual = copied(root), y = legacy_num_create_from_string(target_text);
    legacy_number_t reference = legacy_num_zetainvn(y, legacy_num_create_from_long(index));
    legacy_number_t tolerance = legacy_num_ldexp(LEGACY_NUM_ONE, 12 - (int)bits);
    require(legacy_num_is_finite(actual) && legacy_num_is_finite(reference) &&
        legacy_num_le(legacy_num_abs(legacy_num_sub(actual, reference)), tolerance), "independent inverse digits agree", bits);
    require(legacy_num_le(legacy_num_abs(legacy_num_sub(legacy_num_zeta(actual), y)), tolerance), "independent zeta residual", bits);
    double height = fabs(num_to_double(num_imag_part(root)));
    require(height > lower && height < upper, "published ordinal-height interval", bits);
    number_t forward = num_zeta(root);
    require(num_is_valid(forward), "native forward evaluation converges", bits);
    require(legacy_num_le(legacy_num_abs(legacy_num_sub(copied(forward), y)), tolerance), "native forward residual", bits);
}

/* README example: selecting the first upper nontrivial zero with native owning values. */
static void readme(void)
{
    NUM_SCOPE(scope);
    num_set_default_prec_bits(106);
    number_t zero = num_zetainvn(NUM_ZERO, NUM_ONE);
    double real = num_to_double(num_real_part(zero)), imaginary = num_to_double(num_imag_part(zero));
    char output[128];
    snprintf(output, sizeof output, "First upper zeta zero: %.12f + %.12fi\n", real, imaginary);
    require(!strcmp(output, "First upper zeta zero: 0.500000000000 + 14.134725141735i\n"), "README output", 106);
    fputs(output, stdout);
}

int main(int argc, char **argv)
{
    size_t original = num_get_default_prec_bits(), reference_original = legacy_num_get_default_prec_bits();
    const size_t precisions[] = {53, 106, 256, 512};
    static const char *const points[] = {"0", "-2", "-3/2", "-63/2", "1/3", "2", "8", "31/2", "64",
        "0.5+14.125i", "2+0.125i", "-2+0.125i", "-2-0.125i", "1+0.125i", "0+32i", "63+0.125i", "pi"};
    /* Focused ordinary regressions must not launch unrelated high-ordinal contour work. The
     * default path below retains every original case and its README programme at the end. */
    const char *selection = getenv("NUMBER_ZETA_CASE");
    if (selection) {
        if (!strcmp(selection, "forward")) {
            size_t count = argc > 1 ? 1 : sizeof precisions / sizeof *precisions;
            for (size_t i = 0; i < count; ++i) {
                size_t bits = argc > 1 ? strtoul(argv[1], NULL, 10) : precisions[i];
                for (size_t point = 0; point < sizeof points / sizeof *points; ++point)
                    check_forward(bits, points[point]);
            }
            check_pole_neighbours();
        } else if (!strcmp(selection, "certificate")) {
            const size_t budgets[] = {106, 256};
            for (size_t i = 0; i < sizeof budgets / sizeof *budgets; ++i) {
                check_shared_certificate(budgets[i], 1);
                check_shared_certificate(budgets[i], -1);
            }
        } else if (!strcmp(selection, "readme")) {
            readme();
        } else {
            require(!strcmp(selection, "first_zero"), "recognised ordinary selection", original);
            check(106, "0", 1, 14, 15);
        }
        num_set_default_prec_bits(original);
        legacy_num_set_default_prec_bits(reference_original);
        printf("Native zeta selected %s: %u assertions passed\n", selection, assertions);
        return 0;
    }
    /* Sparse higher-index requests must not manufacture cached entries for preceding ordinals. */
    check(192, "0", 15, 65, 66);
    check(256, "0", 50, 143, 144);
    check(192, "0", -15, 65, 66);
    size_t count = argc > 1 ? 1 : sizeof precisions / sizeof *precisions;
    for (size_t i = 0; i < count; ++i) {
        size_t bits = argc > 1 ? strtoul(argv[1], NULL, 10) : precisions[i];
        check(bits, "0", 1, 14, 15);
        check(bits, "0", 2, 21, 22);
        check(bits, "0", -1, 14, 15);
        for (size_t point = 0; point < sizeof points / sizeof *points; ++point)
            check_forward(bits, points[point]);
    }
    check_pole_neighbours();
    check(106, "0.125+0.25i", 1, 0, 32);
    check(106, "0.125+0.25i", -1, 0, 32);
    check_shared_certificate(106, 1);
    check_shared_certificate(106, -1);
    check_shared_certificate(256, 1);
    check_shared_certificate(256, -1);
    {
        LEGACY_NUM_SCOPE(scope);
        NUM_SCOPE(native_scope);
        num_set_default_prec_bits(106);
        legacy_num_set_default_prec_bits(186);
        number_t value = num_zeta(NUM_TWO), slope = num_zetap(NUM_ZERO);
        number_t recovered = num_zetainv(value), trivial = num_zeta(num_create_from_long(-2));
        legacy_number_t tolerance = legacy_num_ldexp(LEGACY_NUM_ONE, -90);
        require(num_is_valid(value) && legacy_num_le(legacy_num_abs(legacy_num_sub(copied(value), legacy_num_zeta(LEGACY_NUM_TWO))), tolerance),
                "ordinary real forward value", 106);
        require(num_is_valid(slope) && legacy_num_le(legacy_num_abs(legacy_num_sub(copied(slope), legacy_num_zetap(LEGACY_NUM_ZERO))), tolerance),
                "derivative at zero", 106);
        require(num_is_valid(recovered) && legacy_num_le(legacy_num_abs(legacy_num_sub(copied(recovered), LEGACY_NUM_TWO)), tolerance),
                "ordinary real inverse", 106);
        require(num_is_valid(trivial) && num_is_zero(trivial), "exact trivial zero", 106);
    }
    {
        NUM_SCOPE(scope);
        require(!num_is_valid(num_zetainvn(NUM_ZERO, NUM_ZERO)), "zero index is rejected", 0);
        require(!num_is_valid(num_zetainvn(NUM_ZERO, num_create_from_frac(1, 2))), "fractional index rejected", 0);
        require(!num_is_valid(num_zetainvn(NUM_ZERO, num_create_from_long(513))), "resource index rejected", 0);
        require(!num_is_valid(num_zetainvn((number_t){0}, NUM_ONE)), "invalid target rejected", 0);
        number_t fallback = num_zetainv(NUM_ZERO), indexed = num_zetainvn(NUM_ZERO, NUM_ONE);
        require(num_is_valid(fallback) && num_eq(fallback, indexed), "domain fallback selects index +1", original);
    }
    if (!getenv("NUMBER_ZETA_SKIP_README")) readme();
    num_set_default_prec_bits(original);
    legacy_num_set_default_prec_bits(reference_original);
    printf("Native zeta: %u assertions passed\n", assertions);
    return 0;
}
