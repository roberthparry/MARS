/**
 * @file test_number_hurwitz_readme.c
 * @brief Runnable offline guide example for native positive-shift Hurwitz zeta and its derivative.
 *
 * The ordinary executable retains the guide's calls and expected output, without numerical reference
 * libraries. Its output check runs after the ordinary mathematical checks and owns all results in a scope.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Reproduce the guide's original exact inputs, native owning calls and displayed numerical output. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t value = num_zetah(NUM_TWO, NUM_HALF);
    number_t derivative = num_zatahp(NUM_TWO, NUM_HALF);
    if (!num_is_valid(value) || !num_is_valid(derivative)) return 1;
    string_t *text = num_sprintf_text("zeta(2,1/2): %.12n\n", value);
    bool ok = text && !strcmp(string_c_str(text), "zeta(2,1/2): 4.93480220054\n");
    if (ok) fputs(string_c_str(text), stdout);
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
