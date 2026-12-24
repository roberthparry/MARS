/**
 * @file test_number2_qdigamma_readme.c
 * @brief Runnable README example of q-digamma and its positive-argument recurrence.
 *
 * This programme mirrors the development guide and runs after ordinary mathematical checks. Its
 * displayed recurrence step is ln(2) for the exact base one half; no reference engine is linked.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Execute the README example with ordinary automatic result cleanup. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t q = num2_create_from_frac(1, 2);
    number2_t first = num2_qdigamma(q, NUM2_ONE);
    number2_t second = num2_qdigamma(q, NUM2_TWO);
    number2_t step = num2_sub(second, first);
    if (!num2_is_valid(step)) return 1;
    printf("q-digamma recurrence step: %.12f\n", num2_to_double(step));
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
