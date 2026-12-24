/**
 * @file test_sinc_inverse_rounding.c
 * @brief Exact near-midpoint targets force inverse-sinc root enclosures to widen beyond ordinary guards.
 *
 * Independently generated dyadic targets bracket sinc at binary output midpoints. MPFR roots at two
 * wider budgets and the known monotone direction establish which neighbouring result is required.
 * The candidate receives only an exact rational target, never reference root or iteration data.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_INVSINC_REFERENCE_ACCESS
#include "invsinc_reference.h"

static size_t precision, assertions;
static unsigned centre, side, mode;

static void require(bool valid, const char *message)
{
    ++assertions;
    if (!valid) {
        fprintf(stderr, "FAIL inverse-sinc midpoint p=%zu centre=%u side=%u mode=%u: %s errno=%d\n",
                precision, centre, side, mode, message, errno);
        abort();
    }
}

int main(void)
{
    NUM2_SCOPE(scope);
    const char *choice = getenv("NUMBER2_INVSINC_PRECISION");
    precision = choice ? strtoul(choice, NULL, 10) : 53;
    require(scope && !num2_set_default_prec_bits(precision), "scope and precision");
    size_t source_bits = 2 * precision + 256, working = source_bits + 512;
    mpfr_t midpoint, temporary, value, pi, target, expected, confirmed, lower, upper, actual;
    mpfr_inits2(working, midpoint, temporary, value, pi, (mpfr_ptr)0);
    mpfr_init2(target, source_bits);
    mpfr_inits2(precision, expected, confirmed, lower, upper, actual, (mpfr_ptr)0);
    mpq_t exact;
    mpq_init(exact);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (centre = 1; centre <= 2; ++centre) {
        mpfr_set_ui(midpoint, 1, MPFR_RNDN);
        mpfr_div_2ui(midpoint, midpoint, centre, MPFR_RNDN);
        mpfr_set(lower, midpoint, MPFR_RNDN);
        mpfr_set(upper, lower, MPFR_RNDN);
        mpfr_nextabove(upper);
        mpfr_set_ui(temporary, 1, MPFR_RNDN);
        mpfr_div_2ui(temporary, temporary, precision + centre, MPFR_RNDN);
        mpfr_add(midpoint, midpoint, temporary, MPFR_RNDN);
        mpfr_sinpi(value, midpoint, MPFR_RNDN);
        mpfr_const_pi(pi, MPFR_RNDN);
        mpfr_mul(temporary, pi, midpoint, MPFR_RNDN);
        mpfr_div(value, value, temporary, MPFR_RNDN);
        for (side = 0; side < 2; ++side) {
            mpfr_set(target, value, MPFR_RNDN);
            if (side)
                mpfr_nextabove(target);
            else
                mpfr_nextbelow(target);
            mpfr_get_q(exact, target);
            number2_t source = test_num2_from_q(exact), snapshot = num2_clone(source);
            require(num2_is_valid(source) && num2_is_exact(source), "exact original near-midpoint target");
            require(invsinc_reference(expected, target, 2 * precision + 512, 0) &&
                    invsinc_reference(confirmed, target, 2 * precision + 1024, 0) &&
                    mpfr_equal_p(expected, confirmed) && mpfr_equal_p(expected, side ? lower : upper),
                    "independent roots and monotone midpoint side");
            for (mode = 0; mode < 4; ++mode) {
                require(!fesetround(modes[mode]), "host mode");
                number2_t result = num2_invsinc(source);
                require(num2_is_valid(result) && test_num2_to_mpfr(result, actual), "native inverse owner");
                require(mpfr_equal_p(expected, actual) && num2_get_prec_bits(result) == precision,
                        "certified neighbouring output rounding");
                require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                        fegetround() == modes[mode], "source, default and host mode unchanged");
                num2_destroy(&result);
            }
            num2_destroy(&snapshot);
            num2_destroy(&source);
        }
    }
    require(!fesetround(saved_mode), "restore host mode");
    mpq_clear(exact);
    mpfr_clears(midpoint, temporary, value, pi, target, expected, confirmed, lower, upper, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    printf("PASS %zu inverse-sinc midpoint assertions p=%zu\n", assertions, precision);
    return 0;
}
