/**
 * @file test_li_roots.c
 * @brief Independent original-source logarithmic-integral checks beside its real zero.
 *
 * A widened reference locates the zero only to choose stored input neighbours. Two separate
 * log/Ei reference budgets then evaluate each actual stored input. Twice the requested precision
 * protects cancellation that a fixed number of reference guard bits would not contain.
 * Every host mode, final precision and immutable source is checked without memory instrumentation.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t precision, assertions;
static unsigned selected, mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL Li zero p=%zu neighbour=%u mode=%u: %s errno=%d\n",
                precision, selected, mode, message, errno);
        abort();
    }
}

static void reference(mpfr_ptr output, mpfr_srcptr input, size_t extra)
{
    mpfr_t logarithm, value;
    mpfr_inits2(2 * precision + extra, logarithm, value, (mpfr_ptr)0);
    mpfr_log(logarithm, input, MPFR_RNDN);
    mpfr_eint(value, logarithm, MPFR_RNDN);
    mpfr_set(output, value, MPFR_RNDN);
    mpfr_clears(logarithm, value, (mpfr_ptr)0);
}

/* Choose neighbours of exp(the positive Ei zero), then check the stored inputs independently. */
int main(void)
{
    const char *choice = getenv("NUMBER2_LI_PRECISION");
    precision = choice ? strtoul(choice, NULL, 10) : 106;
    require(precision >= 16 && precision <= 6656 && !num2_set_default_prec_bits(precision), "selected precision");
    mpfr_t t, previous, residual, derivative, delta, generated, expected, confirmed, actual;
    mpfr_inits2(precision + 512, t, previous, residual, derivative, delta, (mpfr_ptr)0);
    mpfr_inits2(precision, generated, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_set_d(t, .3725, MPFR_RNDN);
    bool stable = false;
    for (unsigned iteration = 0; iteration < 24; ++iteration) {
        mpfr_set(previous, t, MPFR_RNDN);
        mpfr_eint(residual, t, MPFR_RNDN);
        mpfr_exp(derivative, t, MPFR_RNDN);
        mpfr_mul(delta, residual, t, MPFR_RNDN);
        mpfr_div(delta, delta, derivative, MPFR_RNDN);
        mpfr_sub(t, t, delta, MPFR_RNDN);
        if (mpfr_equal_p(t, previous)) {
            stable = true;
            break;
        }
    }
    require(stable, "widened fixture seed converges");
    mpfr_exp(generated, t, MPFR_RNDN);
    mpfr_nextbelow(generated);
    mpfr_nextbelow(generated);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (selected = 0; selected < 5; ++selected) {
        number2_t source = test_num2_from_mpfr(generated), snapshot = num2_clone(source);
        require(num2_is_valid(source) && num2_is_valid(snapshot), "original neighbour source");
        reference(expected, generated, 512);
        reference(confirmed, generated, 1024);
        require(mpfr_equal_p(expected, confirmed) && !mpfr_zero_p(expected), "two cancellation-safe references");
        for (mode = 0; mode < 4; ++mode) {
            require(!fesetround(modes[mode]), "set host mode");
            number2_t result = num2_Li(source);
            require(num2_is_valid(result) && test_num2_to_mpfr(result, actual), "finite owning result");
            require(mpfr_equal_p(actual, expected) && num2_get_prec_bits(result) == precision,
                    "independent near-zero rounding and final precision");
            require(num2_eq(source, snapshot) && num2_get_default_prec_bits() == precision &&
                    fegetround() == modes[mode], "source, default and host mode unchanged");
            num2_destroy(&result);
        }
        require(!fesetround(saved), "restore host mode");
        num2_destroy(&snapshot);
        num2_destroy(&source);
        mpfr_nextabove(generated);
    }
    mpfr_clears(t, previous, residual, derivative, delta, generated, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    printf("PASS %zu Li zero-neighbour assertions p=%zu\n", assertions, precision);
    return 0;
}
