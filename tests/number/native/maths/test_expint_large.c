/**
 * @file test_expint_large.c
 * @brief Check large real Ei retries against independently widened MPFR evaluations.
 *
 * The1024-bit unit-boundary case reproduces an asymptotic retry that previously fell into an
 * unsupported series region. Large positive and negative exponents also check finite native storage.
 * Each input remains immutable and all four host modes must produce identical target rounding.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t assertions, precision;
static unsigned selected_case, selected_mode;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL large Ei p=%zu case=%u mode=%u: %s errno=%d\n",
                precision, selected_case, selected_mode, message, errno);
        abort();
    }
}

int main(void)
{
    const char *chosen = getenv("NUMBER2_EI_LARGE_PRECISION"), *case_choice = getenv("NUMBER2_EI_LARGE_CASE");
    precision = chosen ? strtoul(chosen, NULL, 10) : 1024;
    require(!num2_set_default_prec_bits(precision), "requested precision");
    const long inputs[] = {1024, -1024, 4096, -4096, 1000000, -1000000, 2048, -2048};
    mpfr_t source, wide, expected, confirmed, actual;
    mpfr_inits2(precision, source, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_init2(wide, precision + 512);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    for (selected_case = 0; selected_case < sizeof(inputs) / sizeof(*inputs); ++selected_case) {
        if (case_choice && selected_case != strtoul(case_choice, NULL, 10))
            continue;
        if (precision > 1024 && (selected_case == 2 || selected_case == 3))
            continue;
        number2_t value = num2_create_from_double(inputs[selected_case]), snapshot = num2_clone(value);
        require(num2_is_valid(value) && test_num2_to_mpfr(value, source), "original finite stored input");
        mpfr_set_prec(wide, precision + 512);
        mpfr_eint(wide, source, MPFR_RNDN);
        mpfr_set(expected, wide, MPFR_RNDN);
        mpfr_set_prec(wide, precision + 1024);
        mpfr_eint(wide, source, MPFR_RNDN);
        mpfr_set(confirmed, wide, MPFR_RNDN);
        require(mpfr_equal_p(expected, confirmed), "two wider final reference roundings");
        for (selected_mode = 0; selected_mode < 4; ++selected_mode) {
            require(!fesetround(modes[selected_mode]), "selected host mode");
            number2_t result = num2_Ei(value);
            require(num2_is_valid(result) && test_num2_to_mpfr(result, actual), "finite owning result");
            require(mpfr_equal_p(actual, expected) && num2_get_prec_bits(result) == precision,
                    "large-argument rounding and precision");
            require(num2_eq(value, snapshot) && num2_get_default_prec_bits() == precision &&
                    fegetround() == modes[selected_mode], "source, default and mode unchanged");
            num2_destroy(&result);
        }
        require(!fesetround(saved), "restore host mode");
        num2_destroy(&snapshot);
        num2_destroy(&value);
    }
    mpfr_clears(source, wide, expected, confirmed, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    printf("PASS %zu large Ei assertions p=%zu\n", assertions, precision);
    return 0;
}
