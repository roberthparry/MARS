/**
 * @file test_normal_cdf_density.c
 * @brief Independently verify the native fixed-grid Gaussian density before cumulative-tail rounding.
 *
 * Full-width106-bit sources exercise192-bit square capture, binary reduction and every host mode.
 * Two wider MPFR evaluations agree before their value is compared with the declared relative radius.
 * Reference digits do not enter the implementation, and no memory instrumentation is used.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"

#include "test_numeric_reference.h"

static unsigned current_case, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL bounded native density case=%u: %s errno=%d\n", current_case, message, errno);
        abort();
    }
}

static void reference(mpfr_ptr output, mpfr_srcptr input, mpfr_prec_t working)
{
    mpfr_t value, normaliser;
    mpfr_inits2(working, value, normaliser, (mpfr_ptr)0);
    mpfr_sqr(value, input, MPFR_RNDN);
    mpfr_div_2ui(value, value, 1, MPFR_RNDN);
    mpfr_neg(value, value, MPFR_RNDN);
    mpfr_exp(value, value, MPFR_RNDN);
    mpfr_const_pi(normaliser, MPFR_RNDN);
    mpfr_mul_2ui(normaliser, normaliser, 1, MPFR_RNDN);
    mpfr_sqrt(normaliser, normaliser, MPFR_RNDN);
    mpfr_div(value, value, normaliser, MPFR_RNDN);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(value, normaliser, (mpfr_ptr)0);
}

int main(void)
{
    require(!num2_set_default_prec_bits(106), "requested source precision");
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    mpfr_t input, low, expected, confirmed, actual, difference, radius;
    mpfr_inits2(106, input, low, (mpfr_ptr)0);
    mpfr_inits2(256, expected, confirmed, actual, difference, radius, (mpfr_ptr)0);
    mpfr_set_ui_2exp(radius, 1, -114, MPFR_RNDN);
    uint64_t stream = UINT64_C(0x2545f4914f6cdd1d);
    long double worst = 0;
    for (current_case = 0; current_case < 2048; ++current_case) {
        stream ^= stream >> 12;
        stream ^= stream << 25;
        stream ^= stream >> 27;
        mpfr_set_uj(input, stream, MPFR_RNDN);
        mpfr_div_2ui(input, input, 64, MPFR_RNDN);
        mpfr_mul_ui(input, input, 15, MPFR_RNDN);
        mpfr_set_d(low, 7.125, MPFR_RNDN);
        mpfr_add(input, input, low, MPFR_RNDN);
        mpfr_set_uj(low, stream * UINT64_C(0x9e3779b97f4a7c15), MPFR_RNDN);
        mpfr_div_2ui(low, low, 120, MPFR_RNDN);
        mpfr_add(input, input, low, MPFR_RNDN);
        reference(expected, input, 512);
        reference(confirmed, input, 768);
        require(mpfr_equal_p(expected, confirmed), "independent density roundings agree");
        number2_t source = test_num2_from_mpfr(input);
        numr_t original = num2_real_borrow(source);
        numf_t *owned = NULL;
        const numf_t *finite = numr_float_operand(&original, 192, &owned);
        require(finite != NULL, "capture original source");
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "set host rounding mode");
            numf_t *square = numf_binary(finite, finite, NUMF_MULTIPLY, 192), *density = NULL;
            require(square && numf_replace(&square, numf_take_scaled(&square, -1, false)), "guarded squared half");
            require(numf_normal_density_pair(square, &density) == 1, "bounded density work");
            number2_t value = num2_float_publish(density);
            require(num2_is_valid(value) && test_num2_to_mpfr(value, actual), "capture native work digits");
            mpfr_sub(difference, actual, expected, MPFR_RNDN);
            mpfr_abs(difference, difference, MPFR_RNDN);
            mpfr_div(difference, difference, expected, MPFR_RNDU);
            require(mpfr_cmp(difference, radius) <= 0 && fegetround() == modes[mode], "declared relative radius and host mode");
            mpfr_div(difference, difference, radius, MPFR_RNDU);
            long double relative = mpfr_get_ld(difference, MPFR_RNDU);
            if (relative > worst)
                worst = relative;
            num2_destroy(&value);
            numf_free(square);
        }
        numf_free(owned);
        num2_destroy(&source);
    }
    require(!fesetround(original_mode), "restore original mode");
    mpfr_clears(input, low, expected, confirmed, actual, difference, radius, (mpfr_ptr)0);
    mpfr_free_cache();
    printf("PASS %u bounded density assertions; worst error/radius=%.9Lg\n", assertions, worst);
    return 0;
}
