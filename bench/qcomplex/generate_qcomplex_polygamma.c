/**
 * @file generate_qcomplex_polygamma.c
 * @brief Generate independent complex digamma-family regression references.
 *
 * This developer programme evaluates binary64 Cartesian inputs with the archived
 * arbitrary-precision oracle at 512 and 768 bits. Both evaluations must produce
 * identical double-double reference components before SQL is emitted. The output
 * augments tests/qcomplex/test_qcomplex.sql; it never changes saved selections.
 * The archived oracle and its external dependencies are not production code.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpfr.h>
#include <mpc.h>

#include "legacy_number-t.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"

static qfloat_t split_component(mpfr_srcptr value)
{
    qfloat_t result;
    mpfr_t remainder;
    mpfr_init2(remainder, mpfr_get_prec(value));
    result.hi = mpfr_get_d(value, MPFR_RNDN);
    mpfr_sub_d(remainder, value, result.hi, MPFR_RNDN);
    result.lo = mpfr_get_d(remainder, MPFR_RNDN);
    mpfr_clear(remainder);
    return result;
}

static qcomplex_t reference(qcomplex_t input, unsigned order, size_t bits)
{
    legacy_num_set_default_prec_bits(bits);
    mpfr_t real_bits, imaginary_bits;
    mpfr_inits2((mpfr_prec_t)bits, real_bits, imaginary_bits, (mpfr_ptr)0);
    mpfr_set_d(real_bits, input.re.hi, MPFR_RNDN);
    mpfr_set_d(imaginary_bits, input.im.hi, MPFR_RNDN);
    legacy_number_t real = bench_number_from_mpfr(real_bits, bits);
    legacy_number_t imaginary = bench_number_from_mpfr(imaginary_bits, bits);
    legacy_number_t source = bench_number_from_parts(real, imaginary, bits);
    mpfr_clears(real_bits, imaginary_bits, (mpfr_ptr)0);
    legacy_number_t value = legacy_num_polygamma(order, source);
    mpc_t result;
    mpc_init2(result, (mpfr_prec_t)bits);
    if (!bench_number_to_mpc(value, result))
        abort();
    qcomplex_t answer = {split_component(mpc_realref(result)), split_component(mpc_imagref(result))};
    mpc_clear(result);
    legacy_num_destroy(&value);
    legacy_num_destroy(&source);
    legacy_num_destroy(&real);
    legacy_num_destroy(&imaginary);
    return answer;
}

static qfloat_t reflection_constant(unsigned power, size_t bits)
{
    mpfr_t value;
    mpfr_init2(value, (mpfr_prec_t)bits);
    mpfr_const_pi(value, MPFR_RNDN);
    mpfr_pow_ui(value, value, power, MPFR_RNDN);
    if (power == 3)
        mpfr_mul_ui(value, value, 2, MPFR_RNDN);
    qfloat_t result = split_component(value);
    mpfr_clear(value);
    return result;
}

static int print_reflection_constants(void)
{
    const char *const names[] = {"QF_PI_SQUARED", "QF_2PI_CUBED"};
    for (unsigned i = 0; i < 2; ++i) {
        qfloat_t first = reflection_constant(i + 2, 512), second = reflection_constant(i + 2, 768);
        if (first.hi != second.hi || first.lo != second.lo)
            return 1;
        printf("const qfloat_t %s = {%a, %a};\n", names[i], first.hi, first.lo);
    }
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--reflection-constants"))
        return print_reflection_constants();
    if (argc != 1)
        return 2;
    static const double points[][2] = {
        {1.2, 0.3}, {0.5, 0.2}, {-0.25, 0.375}, {2.0, 1.0}, {2.0, 250.0}, {-3.0001, 0.0002}
    };
    qcomplex_t expected[3][sizeof points / sizeof *points];
    for (unsigned order = 0; order < 3; ++order)
        for (size_t i = 0; i < sizeof points / sizeof *points; ++i) {
            qcomplex_t input = {{points[i][0], 0}, {points[i][1], 0}};
            qcomplex_t first = reference(input, order, 512), second = reference(input, order, 768);
            if (!isfinite(first.re.hi) || !isfinite(first.im.hi) ||
                first.re.hi != second.re.hi || first.re.lo != second.re.lo ||
                first.im.hi != second.im.hi || first.im.lo != second.im.lo)
                return 1;
            expected[order][i] = first;
        }
    puts("-- Independent 512- and 768-bit archived polygamma references for exact binary64 coordinates.");
    puts("INSERT INTO qcomplex_cases(name,operation,input,expected,precision) VALUES");
    for (unsigned order = 0; order < 3; ++order)
        for (size_t i = 0; i < sizeof points / sizeof *points; ++i) {
            qcomplex_t value = expected[order][i];
            printf("    ('polygamma_%u_%zu','transcendental_components','%u %a 0 %a 0',"
                   "'%a %a %a %a',28)%s\n", order, i, 27 + order, points[i][0], points[i][1],
                   value.re.hi, value.re.lo, value.im.hi, value.im.lo,
                   order == 2 && i + 1 == sizeof points / sizeof *points ? "" : ",");
        }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,"
         "expected=excluded.expected,precision=excluded.precision;");
    return 0;
}
