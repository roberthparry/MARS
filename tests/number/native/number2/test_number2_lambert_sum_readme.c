/**
 * @file test_number2_lambert_sum_readme.c
 * @brief Runnable README example of exact owning constant-base Lambert-sum evaluation.
 *
 * This programme mirrors the development guide verbatim and prints its accompanying output. Run it
 * after ordinary Lambert and shared mathematical regressions; it uses ordinary scope ownership and
 * no allocation interception or memory-analysis tool.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope)
        return 1;
    number2_t a = num2_create_from_string("1/2");
    number2_t weight = num2_create_from_long(2), count = num2_create_from_long(10);
    number2_t answer = num2_lambert_S(a, NUM2_ONE, NUM2_ZERO, weight, NUM2_ZERO, count);
    char *text = num2_is_valid(answer) ? num2_to_c_string(answer) : NULL;
    if (!text)
        return 1;
    printf("Lambert section: %s\n", text);
    free(text);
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
