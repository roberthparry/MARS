/**
 * @file test_number2_appell_readme.c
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

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Reproduce the documented inputs and compare their complete displayed output. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t exact = num2_appell_F1(NUM2_NEG_ONE, NUM2_ONE, NUM2_ONE, NUM2_TWO,
                                     num2_create_from_frac(1, 2), num2_create_from_frac(1, 4));
    number2_t b[] = {NUM2_ONE, NUM2_ONE, NUM2_ONE};
    number2_t x[] = {num2_create_from_frac(1, 4), num2_create_from_frac(1, 8), num2_create_from_frac(-1, 4)};
    number2_t numerical = num2_lauricella_F(NUM2_TWO, b, NUM2_TWO, x, 3);
    number2_t second = num2_appell_F2(num2_create_from_long(-2), NUM2_ONE, NUM2_ONE, NUM2_TWO,
                                      num2_create_from_long(3), num2_create_from_frac(1, 2), num2_create_from_frac(1, 4));
    number2_t third = num2_appell_F3(NUM2_NEG_ONE, NUM2_NEG_ONE, NUM2_ONE, NUM2_ONE, NUM2_TWO,
                                     num2_create_from_frac(1, 2), num2_create_from_frac(1, 4));
    number2_t fourth = num2_appell_F4(NUM2_NEG_ONE, NUM2_ONE, NUM2_TWO, num2_create_from_long(3),
                                      num2_create_from_frac(1, 2), num2_create_from_frac(1, 4));
    if (!num2_is_valid(exact) || !num2_is_exact(exact) || !num2_is_valid(numerical)) return 1;
    char *fraction = num2_to_c_string(exact);
    char *fraction2 = num2_to_c_string(second), *fraction3 = num2_to_c_string(third);
    char *fraction4 = num2_to_c_string(fourth);
    string_t *decimal = num2_sprintf_text("FD value: %.12n\n", numerical);
    bool ok = fraction && !strcmp(fraction, "5/8") && fraction2 && !strcmp(fraction2, "15/32") &&
              fraction3 && !strcmp(fraction3, "31/48") && fraction4 && !strcmp(fraction4, "2/3") && decimal &&
              num2_is_exact(second) && num2_is_exact(third) && num2_is_exact(fourth) &&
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number2,readme,output");
    return TEST_EXIT_CODE();
}
