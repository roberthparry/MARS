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

#include "number-t.h"
#include "number2-t.h"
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

static number_t copied_real(number2_t source)
{
    number2_t numerator = {0}, denominator = {0};
    if (!num2_get_fraction_parts(source, &numerator, &denominator)) return NUM_NAN;
    char *a = num2_to_c_string(numerator), *b = num2_to_c_string(denominator);
    number_t value = a && b ? num_div(num_create_from_string(a), num_create_from_string(b)) : NUM_NAN;
    free(a); free(b);
    num2_destroy(&numerator); num2_destroy(&denominator);
    return value;
}

static number_t copied(number2_t source)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    number_t a = copied_real(real), b = copied_real(imaginary);
    number_t value = num_is_zero(b) ? a : num_add(a, num_mul(NUM_I, b));
    num2_destroy(&real); num2_destroy(&imaginary);
    return value;
}

static number2_t fixture(const char *text, size_t bits)
{
    if (!strcmp(text, "pi")) return NUM2_PI;
    if (!strchr(text, 'i')) return num2_create_from_string(text);
    char *end;
    double real = strtod(text, &end), imaginary = strtod(end, &end);
    require(*end == 'i' && !end[1], "binary-exact complex fixture syntax", bits);
    return num2_const_prec(num2_create_from_parts(num2_create_from_double(real),
                            num2_create_from_double(imaginary)), bits);
}

static bool component_agrees(number_t actual, number_t expected, size_t bits)
{
    if (num_is_zero(expected)) return num_is_zero(actual);
    number_t tolerance = num_mul(num_abs(expected), num_ldexp(NUM_ONE, 8 - (int)bits));
    return num_is_finite(actual) && num_is_finite(expected) &&
        num_le(num_abs(num_sub(actual, expected)), tolerance);
}

static void check_forward(size_t bits, const char *text)
{
    NUM_SCOPE(scope);
    NUM2_SCOPE(native_scope);
    num2_set_default_prec_bits(bits);
    num_set_default_prec_bits(3 * bits + 256);
    number2_t source = fixture(text, bits), original = num2_clone(source);
    number_t reference_input = !strcmp(text, "pi") ? num_const(NUM_PI) : copied(source);
    number2_t value = num2_zeta(source), slope = num2_zetap(source);
    number_t actual[] = {copied(value), copied(slope)};
    number_t expected[] = {num_zeta(reference_input), num_zetap(reference_input)};
    require(num2_is_valid(value) && num2_is_valid(slope), text, bits);
    require(num2_get_prec_bits(value) == bits && num2_get_prec_bits(slope) == bits,
            "forward value and slope retain requested precision", bits);
    for (unsigned result = 0; result < 2; ++result) {
        require(component_agrees(num_real_part(actual[result]), num_real_part(expected[result]), bits),
                "independent forward real-component accuracy", bits);
        require(component_agrees(num_imag_part(actual[result]), num_imag_part(expected[result]), bits),
                "independent forward imaginary-component accuracy", bits);
    }
    require(num2_eq(source, original), "forward source is unchanged", bits);
}

static void check_pole_neighbours(void)
{
    NUM2_SCOPE(scope);
    num2_set_default_prec_bits(106);
    number2_t power = num2_shl(NUM2_ONE, 2000), distance = num2_div(NUM2_ONE, power);
    number2_t slope = num2_neg(num2_shl(NUM2_ONE, 4000));
    for (unsigned side = 0; side < 2; ++side) {
        number2_t point = side ? num2_sub(NUM2_ONE, distance) : num2_add(NUM2_ONE, distance);
        number2_t expected = side ? num2_neg(power) : power;
        require(num2_eq(num2_zeta(point), expected), "exact original pole distance survives capture", 106);
        require(num2_eq(num2_zetap(point), slope), "pole-neighbour slope preserves its exact leading scale", 106);
    }
    require(!num2_is_valid(num2_zeta(NUM2_ONE)) && errno == EDOM, "true pole remains a domain error", 106);
}

/* These exact targets share a coarse contour request but require different root digits. Repeating
 * one after the other checks certificate reuse without permitting reuse of a numerical answer. */
static void check_shared_certificate(size_t bits, long index)
{
    NUM_SCOPE(scope);
    NUM2_SCOPE(native_scope);
    num2_set_default_prec_bits(bits);
    num_set_default_prec_bits(bits + 160);
    number2_t imaginary = num2_create_from_frac(1, 4);
    number2_t real[] = {
        num2_create_from_frac(1, 8),
        num2_div(num2_create_from_string("151115727451828646838273"),
            num2_create_from_string("1208925819614629174706176"))
    };
    number2_t targets[] = {num2_create_from_parts(real[0], imaginary),
        num2_create_from_parts(real[1], imaginary)};
    number2_t original[] = {num2_clone(targets[0]), num2_clone(targets[1])};
    number2_t ordinal = num2_create_from_long(index);
    number2_t roots[] = {num2_zetainvn(targets[0], ordinal), num2_zetainvn(targets[1], ordinal)};
    number2_t repeated = num2_zetainvn(targets[0], ordinal);
    require(num2_is_valid(roots[0]) && num2_is_valid(roots[1]) && num2_is_valid(repeated),
            "shared contour certificate results", bits);
    require(!num2_eq(roots[0], roots[1]), "different exact sources retain different root digits", bits);
    require(num2_eq(roots[0], repeated), "revisited source retains the same root rounding", bits);
    require(num2_to_double(real[0]) == num2_to_double(real[1]), "coarse targets coincide", bits);
    number_t tolerance = num_ldexp(NUM_ONE, 12 - (int)bits);
    for (unsigned i = 0; i < 2; ++i) {
        number_t actual = copied(roots[i]), target = copied(targets[i]);
        require(num_le(num_abs(num_sub(num_zeta(actual), target)), tolerance),
                "distinct target independent widened residual", bits);
        require(num2_get_prec_bits(roots[i]) == bits, "shared certificate retains physical result precision", bits);
        require(num2_eq(targets[i], original[i]), "shared certificate leaves the exact source unchanged", bits);
        double height = num2_to_double(num2_imag_part(roots[i]));
        require(index > 0 ? height > 0 && height < 32 : height < 0 && height > -32,
                "shared certificate retains signed ordinal", bits);
    }
    require(num2_get_default_prec_bits() == bits && num_get_default_prec_bits() == bits + 160,
            "shared certificate leaves both defaults unchanged", bits);
}

static void check(size_t bits, const char *target_text, int index, double lower, double upper)
{
    NUM_SCOPE(scope);
    NUM2_SCOPE(native_scope);
    num2_set_default_prec_bits(bits);
    num_set_default_prec_bits(bits + 80);
    number2_t target = fixture(target_text, bits);
    number2_t original = num2_clone(target);
    number2_t root = num2_zetainvn(target, num2_create_from_long(index));
    require(num2_is_valid(root), "indexed inverse converges", bits);
    require(num2_get_prec_bits(root) == bits, "target precision is retained", bits);
    require(num2_eq(original, target), "borrowed target is unchanged", bits);
    number_t actual = copied(root), y = num_create_from_string(target_text);
    number_t reference = num_zetainvn(y, num_create_from_long(index));
    number_t tolerance = num_ldexp(NUM_ONE, 12 - (int)bits);
    require(num_is_finite(actual) && num_is_finite(reference) &&
        num_le(num_abs(num_sub(actual, reference)), tolerance), "independent inverse digits agree", bits);
    require(num_le(num_abs(num_sub(num_zeta(actual), y)), tolerance), "independent zeta residual", bits);
    double height = fabs(num2_to_double(num2_imag_part(root)));
    require(height > lower && height < upper, "published ordinal-height interval", bits);
    number2_t forward = num2_zeta(root);
    require(num2_is_valid(forward), "native forward evaluation converges", bits);
    require(num_le(num_abs(num_sub(copied(forward), y)), tolerance), "native forward residual", bits);
}

/* README example: selecting the first upper nontrivial zero with native owning values. */
static void readme(void)
{
    NUM2_SCOPE(scope);
    num2_set_default_prec_bits(106);
    number2_t zero = num2_zetainvn(NUM2_ZERO, NUM2_ONE);
    double real = num2_to_double(num2_real_part(zero)), imaginary = num2_to_double(num2_imag_part(zero));
    char output[128];
    snprintf(output, sizeof output, "First upper zeta zero: %.12f + %.12fi\n", real, imaginary);
    require(!strcmp(output, "First upper zeta zero: 0.500000000000 + 14.134725141735i\n"), "README output", 106);
    fputs(output, stdout);
}

int main(int argc, char **argv)
{
    size_t original = num2_get_default_prec_bits(), reference_original = num_get_default_prec_bits();
    const size_t precisions[] = {53, 106, 256, 512};
    static const char *const points[] = {"0", "-2", "-3/2", "-63/2", "1/3", "2", "8", "31/2", "64",
        "0.5+14.125i", "2+0.125i", "-2+0.125i", "-2-0.125i", "1+0.125i", "0+32i", "63+0.125i", "pi"};
    /* Focused ordinary regressions must not launch unrelated high-ordinal contour work. The
     * default path below retains every original case and its README programme at the end. */
    const char *selection = getenv("NUMBER2_ZETA_CASE");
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
        num2_set_default_prec_bits(original);
        num_set_default_prec_bits(reference_original);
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
        NUM_SCOPE(scope);
        NUM2_SCOPE(native_scope);
        num2_set_default_prec_bits(106);
        num_set_default_prec_bits(186);
        number2_t value = num2_zeta(NUM2_TWO), slope = num2_zetap(NUM2_ZERO);
        number2_t recovered = num2_zetainv(value), trivial = num2_zeta(num2_create_from_long(-2));
        number_t tolerance = num_ldexp(NUM_ONE, -90);
        require(num2_is_valid(value) && num_le(num_abs(num_sub(copied(value), num_zeta(NUM_TWO))), tolerance),
                "ordinary real forward value", 106);
        require(num2_is_valid(slope) && num_le(num_abs(num_sub(copied(slope), num_zetap(NUM_ZERO))), tolerance),
                "derivative at zero", 106);
        require(num2_is_valid(recovered) && num_le(num_abs(num_sub(copied(recovered), NUM_TWO)), tolerance),
                "ordinary real inverse", 106);
        require(num2_is_valid(trivial) && num2_is_zero(trivial), "exact trivial zero", 106);
    }
    {
        NUM2_SCOPE(scope);
        require(!num2_is_valid(num2_zetainvn(NUM2_ZERO, NUM2_ZERO)), "zero index is rejected", 0);
        require(!num2_is_valid(num2_zetainvn(NUM2_ZERO, num2_create_from_frac(1, 2))), "fractional index rejected", 0);
        require(!num2_is_valid(num2_zetainvn(NUM2_ZERO, num2_create_from_long(513))), "resource index rejected", 0);
        require(!num2_is_valid(num2_zetainvn((number2_t){0}, NUM2_ONE)), "invalid target rejected", 0);
        number2_t fallback = num2_zetainv(NUM2_ZERO), indexed = num2_zetainvn(NUM2_ZERO, NUM2_ONE);
        require(num2_is_valid(fallback) && num2_eq(fallback, indexed), "domain fallback selects index +1", original);
    }
    if (!getenv("NUMBER2_ZETA_SKIP_README")) readme();
    num2_set_default_prec_bits(original);
    num_set_default_prec_bits(reference_original);
    printf("Native zeta: %u assertions passed\n", assertions);
    return 0;
}
