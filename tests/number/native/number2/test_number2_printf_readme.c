/**
 * @file test_number2_printf_readme.c
 * @brief Runnable README example for native Number2 printf text and bounded output.
 *
 * This complete programme remains synchronised with the development guide and is run after ordinary
 * regressions. Its string-only dependency closure deliberately excludes external numerical libraries.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's exact fraction, decimal tie and byte-count example. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t fraction = num2_create_from_frac(2, 3);
    number2_t point = num2_create_from_double(1.25);
    string_t *text = num2_sprintf_text("Exact: %n; rounded: %.2n; scientific: %.2N", fraction, point, point);
    if (!text || strcmp(string_c_str(text), "Exact: ⅔; rounded: 1.2; scientific: 1.25E+00")) return 1;
    puts("README example: native numerical output");
    puts(string_c_str(text));
    string_free(text);
    char prefix[5];
    int needed = num2_sprintf(prefix, sizeof(prefix), "%.2N", point);
    printf("Prefix: %s; full bytes: %d\n", prefix, needed);
    return needed != 8 || strcmp(prefix, "1.25");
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
