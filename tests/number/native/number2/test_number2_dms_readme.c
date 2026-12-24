/**
 * @file test_number2_dms_readme.c
 * @brief Runnable README example for exact degree and enclosed radian sexagesimal output.
 *
 * Public calls and expected bytes stay synchronised with the development guide. This string-only
 * example links without reference numerical libraries and runs after ordinary numerical checks.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match the guide's two-thirds angle in both explicitly selected input units. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t angle = num2_create_from_frac(2, 3);
    string_t *degrees = num2_to_dms(angle, false, 6);
    string_t *radians = num2_to_dms(angle, true, 6);
    bool ok = degrees && radians && !strcmp(string_c_str(degrees), "0°40′00″") &&
              !strcmp(string_c_str(radians), "38°11′49.870831″");
    if (ok) {
        puts("README example: explicit angle units");
        printf("Degrees: %s\nRadians: %s\n", string_c_str(degrees), string_c_str(radians));
    }
    string_free(degrees); string_free(radians);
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
