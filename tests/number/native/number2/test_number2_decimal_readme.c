/**
 * @file test_number2_decimal_readme.c
 * @brief Runnable README decimal-scaling example, executed after ordinary numerical checks.
 *
 * Public calls, automatic cleanup, exact text and the complete output transcript stay synchronised
 * with the Number2 development guide. This is an executable example rather than catalogue metadata.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's exact-fraction and finite decimal products and their accompanying output. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t fraction = num2_create_from_frac(2, 3);
    number2_t exact = num2_mul_pow10(fraction, 2);
    char *text = num2_to_c_string(exact);
    if (!text) return 1;
    printf("Exact: %s\n", text);
    free(text);
    number2_t decimal = num2_create_from_double(0.125);
    number2_t finite = num2_mul_pow10(decimal, 3);
    if (!num2_is_valid(finite)) return 1;
    printf("Finite: %.3f\n", num2_to_double(finite));
    return 0;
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
