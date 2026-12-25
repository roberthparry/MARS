/**
 * @file test_number_rounding_readme.c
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

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static int readme_example(void)
{
    NUM_SCOPE(scope);
    size_t previous = num_get_default_prec_bits();
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t source = num_create_from_cdouble(1.75 - 0.25 * I);
    number_t value = num_floor(source);
    number_t zero = num_ceil(num_create_from_double(-0.25));
    number_t decimal = num_roundn(num_create_from_double(0.15), 1);
    number_t exact = num_roundn(num_create_from_string("3/20"), 1);
    number_t significant = num_rounds(num_create_from_long(1250), 2);
    bool ok = num_is_valid(value) && num_is_valid(zero) && num_is_valid(decimal) &&
              num_is_valid(exact) && num_is_valid(significant);
    if (ok) {
        printf("floor: %.0f%+.0fi; precision: %zu bits\n",
                num_to_double(num_real_part(value)), num_to_double(num_imag_part(value)),
                num_get_prec_bits(value));
        printf("ceil(-0.25): %s0; precision: %zu bits\n",
                signbit(num_to_double(zero)) ? "-" : "", num_get_prec_bits(zero));
        printf("roundn: stored binary %.1f; exact %.1f\n", num_to_double(decimal), num_to_double(exact));
        printf("rounds(1250, 2): %.0f\n", num_to_double(significant));
    }
    return !ok || num_set_default_prec_bits(previous);
}

static void readme_programme(void)
{
    TEST_ASSERT_INT_EQ(readme_example(), 0);
}

/* Run the documented programme on the shared output lane after ordinary numerical regressions. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number,readme,output");
    return TEST_EXIT_CODE();
}
