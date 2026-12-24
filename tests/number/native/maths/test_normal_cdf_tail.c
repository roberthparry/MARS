/**
 * @file test_normal_cdf_tail.c
 * @brief Independently verify the native Gaussian tail's centre and absolute radius before endpoint rounding.
 *
 * Fixed grid points and deterministic binary64 fixtures cover the admitted magnitude interval. MPFR
 * computes two wider direct complementary references; agreement precedes comparison with the native
 * centre/radius. Reference digits never enter the candidate. The probe restores host rounding and
 * reports every assertion without invoking memory tools or publishing numerical application changes.
 */
#include <fenv.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"

static unsigned assertions, current_case;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL native Gaussian tail case=%u: %s\n", current_case, message);
        abort();
    }
}

static void reference(mpfr_ptr output, double source, mpfr_prec_t working)
{
    mpfr_t input, root;
    mpfr_inits2(working, input, root, (mpfr_ptr)0);
    mpfr_set_d(input, source, MPFR_RNDN);
    mpfr_sqrt_ui(root, 2, MPFR_RNDN);
    mpfr_div(input, input, root, MPFR_RNDN);
    mpfr_erfc(input, input, MPFR_RNDN);
    mpfr_div_2ui(input, input, 1, MPFR_RNDN);
    mpfr_set(output, input, MPFR_RNDN);
    mpfr_clears(input, root, (mpfr_ptr)0);
}

int main(void)
{
    int original_mode = fegetround();
    require(!fesetround(FE_TONEAREST), "select the native kernel's required rounding mode");
    mpfr_t expected, confirmed, point, radius, difference;
    mpfr_inits2(256, expected, confirmed, point, radius, difference, (mpfr_ptr)0);
    uint64_t stream = UINT64_C(0x9e3779b97f4a7c15);
    long double worst = 0;
    for (current_case = 0; current_case < 4098; ++current_case) {
        double x;
        if (current_case < 2050)
            x = 8 + current_case / 256.0;
        else {
            stream ^= stream >> 12;
            stream ^= stream << 25;
            stream ^= stream >> 27;
            uint64_t sample = stream * UINT64_C(0x2545f4914f6cdd1d);
            x = 8 + ldexp((double)(sample >> 11), -50);
        }
        if (x > 16)
            x = 16;
        long double native_value, native_radius;
        require(numf_normal_tail_work(x, &native_value, &native_radius), "native centre and radius");
        reference(expected, x, 512);
        reference(confirmed, x, 1024);
        require(mpfr_equal_p(expected, confirmed), "two wider reference roundings agree");
        mpfr_set_ld(point, native_value, MPFR_RNDN);
        mpfr_set_ld(radius, native_radius, MPFR_RNDN);
        mpfr_sub(difference, point, expected, MPFR_RNDN);
        mpfr_abs(difference, difference, MPFR_RNDN);
        require(mpfr_cmp(difference, radius) <= 0, "native absolute radius contains the independent value");
        mpfr_div(difference, difference, radius, MPFR_RNDN);
        long double ratio = mpfr_get_ld(difference, MPFR_RNDU);
        if (ratio > worst)
            worst = ratio;
    }
    require(!fesetround(original_mode), "restore host rounding mode");
    mpfr_clears(expected, confirmed, point, radius, difference, (mpfr_ptr)0);
    mpfr_free_cache();
    printf("PASS %u native tail assertions; worst error/radius=%.9Lg\n", assertions, worst);
    return 0;
}
