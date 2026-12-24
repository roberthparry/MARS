/**
 * @file test_normal_cdf_mills.c
 * @brief Independently check generated Gaussian Mills rows across their complete admitted intervals.
 *
 * Integer anchors first initialise rows under all four host modes. Full-width106-bit deterministic
 * sources and half-unit boundaries then check the declared relative radius against two wider MPFR
 * closed forms. Reference digits never enter the candidate, and no memory tools are invoked.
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

static unsigned assertions, current_case;
static long double worst;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL native Mills row case=%u: %s errno=%d\n", current_case, message, errno);
        abort();
    }
}

static void reference(mpfr_ptr output, mpfr_srcptr input, mpfr_prec_t working)
{
    mpfr_t value, root, square;
    mpfr_inits2(working, value, root, square, (mpfr_ptr)0);
    mpfr_sqrt_ui(root, 2, MPFR_RNDN);
    mpfr_div(value, input, root, MPFR_RNDN);
    mpfr_erfc(value, value, MPFR_RNDN);
    mpfr_sqr(square, input, MPFR_RNDN);
    mpfr_div_2ui(square, square, 1, MPFR_RNDN);
    mpfr_exp(square, square, MPFR_RNDN);
    mpfr_mul(value, value, square, MPFR_RNDN);
    mpfr_const_pi(root, MPFR_RNDN);
    mpfr_div_2ui(root, root, 1, MPFR_RNDN);
    mpfr_sqrt(root, root, MPFR_RNDN);
    mpfr_mul(value, value, root, MPFR_RNDN);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(value, root, square, (mpfr_ptr)0);
}

static void check(mpfr_srcptr input)
{
    mpfr_t expected, confirmed, actual, difference, radius;
    mpfr_inits2(256, expected, confirmed, actual, difference, radius, (mpfr_ptr)0);
    reference(expected, input, 512);
    reference(confirmed, input, 768);
    require(mpfr_equal_p(expected, confirmed), "independent wider Mills values agree");
    number2_t source = test_num2_from_mpfr(input), snapshot = num2_clone(source);
    numr_t original = num2_real_borrow(source);
    numf_t *owned = NULL, *work = NULL;
    const numf_t *finite = numr_float_operand(&original, 192, &owned);
    int mode = fegetround();
    require(finite && numf_normal_mills_pair(finite, &work) == 1, "native row work");
    number2_t result = num2_float_publish(work);
    require(num2_is_valid(result) && test_num2_to_mpfr(result, actual), "native row digits");
    mpfr_sub(difference, actual, expected, MPFR_RNDN);
    mpfr_abs(difference, difference, MPFR_RNDN);
    mpfr_div(difference, difference, expected, MPFR_RNDU);
    mpfr_set_ui_2exp(radius, 1, -114, MPFR_RNDN);
    require(mpfr_cmp(difference, radius) <= 0 && num2_eq(source, snapshot) && fegetround() == mode,
            "relative radius, unchanged source and host mode");
    mpfr_div(difference, difference, radius, MPFR_RNDU);
    long double relative = mpfr_get_ld(difference, MPFR_RNDU);
    if (relative > worst)
        worst = relative;
    num2_destroy(&result);
    num2_destroy(&snapshot);
    num2_destroy(&source);
    numf_free(owned);
    mpfr_clears(expected, confirmed, actual, difference, radius, (mpfr_ptr)0);
}

int main(void)
{
    static const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    require(!num2_set_default_prec_bits(106), "requested source precision");
    mpfr_t input, low;
    mpfr_inits2(106, input, low, (mpfr_ptr)0);
    for (unsigned centre = 8; centre <= 16; ++centre) {
        current_case = centre;
        require(!fesetround(modes[centre % 4]), "first-generation host mode");
        mpfr_set_ui(input, centre, MPFR_RNDN);
        check(input);
    }
    uint64_t stream = UINT64_C(0x94d049bb133111eb);
    for (current_case = 0; current_case < 1043; ++current_case) {
        if (current_case < 19)
            mpfr_set_d(input, 7.5 + current_case * .5, MPFR_RNDN);
        else {
            stream ^= stream >> 12;
            stream ^= stream << 25;
            stream ^= stream >> 27;
            mpfr_set_uj(input, stream, MPFR_RNDN);
            mpfr_div_2ui(input, input, 64, MPFR_RNDN);
            mpfr_mul_ui(input, input, 9, MPFR_RNDN);
            mpfr_set_d(low, 7.5, MPFR_RNDN);
            mpfr_add(input, input, low, MPFR_RNDN);
            mpfr_set_uj(low, stream * UINT64_C(0x9e3779b97f4a7c15), MPFR_RNDN);
            mpfr_div_2ui(low, low, 120, MPFR_RNDN);
            mpfr_add(input, input, low, MPFR_RNDN);
            if (mpfr_cmp_d(input, 16.5) > 0)
                mpfr_set_d(input, 16.5, MPFR_RNDN);
        }
        for (unsigned mode = 0; mode < 4; ++mode) {
            require(!fesetround(modes[mode]), "evaluation host mode");
            check(input);
        }
    }
    require(!fesetround(original_mode), "restore original host mode");
    mpfr_clears(input, low, (mpfr_ptr)0);
    mpfr_free_cache();
    printf("PASS %u native Mills assertions; worst error/radius=%.9Lg\n", assertions, worst);
    return 0;
}
