/**
 * @file test_number_qdigamma_readme.c
 * @brief Runnable README example of q-digamma and its positive-argument recurrence.
 *
 * This programme mirrors the development guide and runs after ordinary mathematical checks. Its
 * displayed recurrence step is ln(2) for the exact base one half; no reference engine is linked.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Execute the README example with ordinary automatic result cleanup. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t q = num_create_from_frac(1, 2);
    number_t first = num_qdigamma(q, NUM_ONE);
    number_t second = num_qdigamma(q, NUM_TWO);
    number_t step = num_sub(second, first);
    if (!num_is_valid(step)) return 1;
    printf("q-digamma recurrence step: %.12f\n", num_to_double(step));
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
