/**
 * @file generate_qfloat_roots.c
 * @brief Independent component fixtures for the fixed-precision cube-root dispatch.
 *
 * A 512-bit MPFR calculation imports both native components exactly before taking the root.
 * The result is exported as independently rounded high and residual low doubles. SQL output
 * covers the cube-root and general third-root entry points without a test-time oracle dependency.
 */
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <mpfr.h>

int main(void)
{
    static const double inputs[][2] = {
        {0, 0}, {-0.0, 0}, {1, 0}, {8, 0}, {27, 0}, {0.7, 0}, {1.23456789, 0},
        {1, 0x1p-100}, {1, -0x1p-100}, {8, 0x1p-100}, {27, -0x1p-96},
        {0x1p-1074, 0}, {DBL_MIN, 0x1p-1074}, {0x1p-1000, -0x1p-1054},
        {DBL_MAX, 0}, {0x1p1000, 0x1p945}, {-8, 0}, {INFINITY, 0}, {-INFINITY, 0}, {NAN, 0}
    };
    mpfr_t source, value, low;
    mpfr_inits2(512, source, value, low, (mpfr_ptr)0);
    puts("\n-- Independent 512-bit MPFR cube roots, including finite scaling and existing real-root domain rules.");
    puts("INSERT INTO qfloat_cases(name,operation,input,expected,precision) VALUES");
    for (size_t i = 0; i < sizeof inputs / sizeof *inputs; ++i) {
        mpfr_set_d(source, inputs[i][0], MPFR_RNDN);
        if (inputs[i][1]) mpfr_add_d(source, source, inputs[i][1], MPFR_RNDN);
        if (inputs[i][0] < 0) mpfr_set_nan(value);
        else mpfr_cbrt(value, source, MPFR_RNDN);
        double high = mpfr_get_d(value, MPFR_RNDN), residual = 0;
        if (isfinite(high)) {
            mpfr_sub_d(low, value, high, MPFR_RNDN);
            residual = mpfr_get_d(low, MPFR_RNDN);
        }
        for (unsigned entry = 0; entry < 2; ++entry)
            printf("    ('arithmetic_cube_root_%02zu_%u','arithmetic_components','%u %a %a 0x0p+0 0x0p+0',"
                   "'%a %a',31)%c\n", i, entry, entry + 15, inputs[i][0], inputs[i][1], high, residual,
                   i + 1 == sizeof inputs / sizeof *inputs && entry ? '\n' : ',');
    }
    puts("ON CONFLICT(name) DO UPDATE SET operation=excluded.operation,input=excluded.input,\n"
         "    expected=excluded.expected,precision=excluded.precision;");
    mpfr_clears(source, value, low, (mpfr_ptr)0);
    return ferror(stdout) ? 1 : 0;
}
