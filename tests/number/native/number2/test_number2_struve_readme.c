/**
 * @file test_number2_struve_readme.c
 * @brief Runnable principal Struve example synchronised with the Number2 guide.
 *
 * Run this programme after ordinary numerical checks. The owning public calls, default precision,
 * automatic lifetime scope and printed numerical transcript match the guide's complete example.
 */
#include <stdio.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Match both guide values after independent reference checks have qualified their final digits. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t ordinary = num2_struve_H(NUM2_ZERO, NUM2_ONE);
    number2_t modified = num2_struve_L(NUM2_ZERO, NUM2_ONE);
    if (!num2_is_valid(ordinary) || !num2_is_valid(modified)) return 1;
    printf("H_0(1)=%.12f; L_0(1)=%.12f\n", num2_to_double(ordinary), num2_to_double(modified));
    return 0;
}

static void readme_cylinder(void)
{
    TEST_ASSERT_INT_EQ(readme_example(), 0);
}

/* Register the unchanged guide programme on the output lane after ordinary numerical tests. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_cylinder, readme_examples, "number2,cylinder,readme,output");
    return TEST_EXIT_CODE();
}
