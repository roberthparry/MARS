/**
 * @file test_number2_zeta_pair_readme.c
 * @brief Runnable README example of shared Riemann-zeta value and analytic derivative work.
 *
 * This public-API programme follows the guide exactly and runs after ordinary mathematical checks.
 * Two independently owned answers share the function's native finite sum and coefficient work.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Execute the guide's paired value/slope example with ordinary automatic result cleanup. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t slope = {0};
    number2_t value = num2_zeta_pair(NUM2_TWO, &slope);
    if (!num2_is_valid(value) || !num2_is_valid(slope)) return 1;
    printf("zeta(2)=%.12f; zeta'(2)=%.12f\n", num2_to_double(value), num2_to_double(slope));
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
