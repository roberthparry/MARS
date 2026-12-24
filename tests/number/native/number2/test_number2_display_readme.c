/**
 * @file test_number2_display_readme.c
 * @brief Runnable README presentation-policy example, executed after ordinary tests.
 *
 * This programme stays synchronised with the development guide's scalar and mixed-component example.
 * The queries inspect presentation without converting the exact square root or taking ownership.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>

#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Run the documented presentation example after the ordinary numerical and policy checks. */
static int display_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t fraction = num2_create_from_frac(2, 3);
    number2_t decimal = num2_create_from_string("0.125");
    number2_t mixed = num2_create_from_parts(fraction, decimal);
    number2_t rounded = num2_floor(decimal);
    number2_t four = num2_create_from_long(4);
    number2_t root = num2_sqrt(four);
    if (num2_display_kind(fraction) != NUM2_DISPLAY_EXACT ||
        num2_display_kind(decimal) != NUM2_DISPLAY_FLOATING ||
        num2_display_kind(mixed) != NUM2_DISPLAY_MIXED ||
        num2_component_display(mixed, false) != NUM2_DISPLAY_EXACT ||
        num2_component_display(mixed, true) != NUM2_DISPLAY_FLOATING ||
        num2_display_kind(rounded) != NUM2_DISPLAY_EXACT ||
        num2_display_kind(root) != NUM2_DISPLAY_FLOATING || !num2_is_exact(root)) return 1;
    puts("fraction: exact; decimal: floating");
    puts("complex: mixed (real: exact; imaginary: floating)");
    puts("floor: exact; sqrt(4): floating with exact storage");
    return 0;
}

static void readme_display(void)
{
    TEST_ASSERT_INT_EQ(display_example(), 0);
}

/* Register the documented programme as output, separately from ordinary regression cases. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_display, readme_examples, "number2,readme,output,presentation");
    return TEST_EXIT_CODE();
}
