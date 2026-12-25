/**
 * @file test_number_appell_readme.c
 * @brief Runnable development-guide example for all four Appell families and Lauricella values.
 *
 * The documented terminating Appell call retains an exact fraction. Three Lauricella variables
 * share the same public API and produce the recorded decimal output. This programme runs after
 * ordinary checks; a public temporary scope releases its numerical owners.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Reproduce the documented inputs and compare their complete displayed output. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t exact = num_appell_F1(NUM_NEG_ONE, NUM_ONE, NUM_ONE, NUM_TWO,
                                     num_create_from_frac(1, 2), num_create_from_frac(1, 4));
    number_t b[] = {NUM_ONE, NUM_ONE, NUM_ONE};
    number_t x[] = {num_create_from_frac(1, 4), num_create_from_frac(1, 8), num_create_from_frac(-1, 4)};
    number_t numerical = num_lauricella_F(NUM_TWO, b, NUM_TWO, x, 3);
    number_t second = num_appell_F2(num_create_from_long(-2), NUM_ONE, NUM_ONE, NUM_TWO,
                                      num_create_from_long(3), num_create_from_frac(1, 2), num_create_from_frac(1, 4));
    number_t third = num_appell_F3(NUM_NEG_ONE, NUM_NEG_ONE, NUM_ONE, NUM_ONE, NUM_TWO,
                                     num_create_from_frac(1, 2), num_create_from_frac(1, 4));
    number_t fourth = num_appell_F4(NUM_NEG_ONE, NUM_ONE, NUM_TWO, num_create_from_long(3),
                                      num_create_from_frac(1, 2), num_create_from_frac(1, 4));
    if (!num_is_valid(exact) || !num_is_exact(exact) || !num_is_valid(numerical)) return 1;
    char *fraction = num_to_c_string(exact);
    char *fraction2 = num_to_c_string(second), *fraction3 = num_to_c_string(third);
    char *fraction4 = num_to_c_string(fourth);
    string_t *decimal = num_sprintf_text("FD value: %.12n\n", numerical);
    bool ok = fraction && !strcmp(fraction, "5/8") && fraction2 && !strcmp(fraction2, "15/32") &&
              fraction3 && !strcmp(fraction3, "31/48") && fraction4 && !strcmp(fraction4, "2/3") && decimal &&
              num_is_exact(second) && num_is_exact(third) && num_is_exact(fourth) &&
              !strcmp(string_c_str(decimal), "FD value: 1.21904761905\n");
    if (ok) printf("F1 polynomial: %s\n%sF2 polynomial: %s\nF3 polynomial: %s\nF4 polynomial: %s\n",
                   fraction, string_c_str(decimal), fraction2, fraction3, fraction4);
    free(fraction); free(fraction2); free(fraction3); free(fraction4); string_free(decimal);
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
