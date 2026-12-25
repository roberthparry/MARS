/**
 * @file test_number_decimal_readme.c
 * @brief Runnable README decimal-scaling example, executed after ordinary numerical checks.
 *
 * Public calls, automatic cleanup, exact text and the complete output transcript stay synchronised
 * with the Number development guide. This is an executable example rather than catalogue metadata.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's exact-fraction and finite decimal products and their accompanying output. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t fraction = num_create_from_frac(2, 3);
    number_t exact = num_mul_pow10(fraction, 2);
    char *text = num_to_c_string(exact);
    if (!text) return 1;
    printf("Exact: %s\n", text);
    free(text);
    number_t decimal = num_create_from_double(0.125);
    number_t finite = num_mul_pow10(decimal, 3);
    if (!num_is_valid(finite)) return 1;
    printf("Finite: %.3f\n", num_to_double(finite));
    return 0;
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
