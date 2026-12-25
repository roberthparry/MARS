/**
 * @file test_number_clausen_order_readme.c
 * @brief Runnable guide example for explicit integer Clausen orders and exact named endpoints.
 *
 * Public calls, expected output and guide text remain synchronised. This example uses native
 * numeric printf presentation and links without numerical reference libraries. Run it after ordinary checks.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's explicit-order calculation, scoped ownership and native output exactly. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t first = num_clausen(1, NUM_PI);
    number_t third = num_clausen(3, NUM_ZERO);
    number_t fourth = num_clausen(4, NUM_PI);
    string_t *text = num_sprintf_text("Cl1(pi): %.12n\nCl3(0): %.12n\nCl4(pi): %.12n\n", first, third, fourth);
    bool ok = text && !strcmp(string_c_str(text),
                              "Cl1(pi): -0.69314718056\nCl3(0): 1.20205690316\nCl4(pi): 0\n");
    if (ok) fputs(string_c_str(text), stdout);
    else if (text) fprintf(stderr, "README Clausen output mismatch: [%s]\n", string_c_str(text));
    string_free(text);
    return !ok;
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
