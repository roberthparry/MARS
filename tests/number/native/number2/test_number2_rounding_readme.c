/**
 * @file test_number2_rounding_readme.c
 * @brief Runnable README example for Cartesian rounding, decimal halves and retained floating precision.
 *
 * This matches the development guide's public API example, including its complete output. Numeric
 * scope cleanup releases all mathematical results; the original precision default is restored.
 * It links the independent archive without external arbitrary-precision numerical libraries.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <complex.h>
#include <math.h>
#include <stdio.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static int readme_example(void)
{
    NUM2_SCOPE(scope);
    size_t previous = num2_get_default_prec_bits();
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t source = num2_create_from_cdouble(1.75 - 0.25 * I);
    number2_t value = num2_floor(source);
    number2_t zero = num2_ceil(num2_create_from_double(-0.25));
    number2_t decimal = num2_roundn(num2_create_from_double(0.15), 1);
    number2_t exact = num2_roundn(num2_create_from_string("3/20"), 1);
    number2_t significant = num2_rounds(num2_create_from_long(1250), 2);
    bool ok = num2_is_valid(value) && num2_is_valid(zero) && num2_is_valid(decimal) &&
              num2_is_valid(exact) && num2_is_valid(significant);
    if (ok) {
        printf("floor: %.0f%+.0fi; precision: %zu bits\n",
                num2_to_double(num2_real_part(value)), num2_to_double(num2_imag_part(value)),
                num2_get_prec_bits(value));
        printf("ceil(-0.25): %s0; precision: %zu bits\n",
                signbit(num2_to_double(zero)) ? "-" : "", num2_get_prec_bits(zero));
        printf("roundn: stored binary %.1f; exact %.1f\n", num2_to_double(decimal), num2_to_double(exact));
        printf("rounds(1250, 2): %.0f\n", num2_to_double(significant));
    }
    return !ok || num2_set_default_prec_bits(previous);
}

static void readme_programme(void)
{
    TEST_ASSERT_INT_EQ(readme_example(), 0);
}

/* Run the documented programme on the shared output lane after ordinary numerical regressions. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number2,readme,output");
    return TEST_EXIT_CODE();
}
