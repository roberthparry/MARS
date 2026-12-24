/**
 * @file test_number2_nonfinite_readme.c
 * @brief Runnable development-guide example for non-finite values and principal-root output.
 *
 * This programme stays synchronised with the guide and runs after ordinary checks. It exercises
 * public literal construction, classification, ownership and native C text without a reference engine.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's classified values and principal square-root output. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t missing = num2_create_from_string("NaN");
    number2_t negative_infinity = num2_create_from_string("-Infinity");
    number2_t root = num2_sqrt(negative_infinity);
    if (!num2_is_nan(missing) || !num2_is_inf(negative_infinity) || !num2_is_valid(root)) return 1;
    char *text = num2_to_c_string(root);
    if (!text) return 1;
    puts("README example: non-finite values");
    printf("NaN: %s; infinity: %s\n", num2_is_nan(missing) ? "yes" : "no",
           num2_is_inf(negative_infinity) ? "yes" : "no");
    printf("sqrt(-inf): %s\n", text);
    int failed = strcmp(text, "0.0 + infi") != 0;
    free(text);
    return failed;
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
