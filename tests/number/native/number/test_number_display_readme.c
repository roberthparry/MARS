/**
 * @file test_number_display_readme.c
 * @brief Runnable README presentation-policy example, executed after ordinary tests.
 *
 * This programme stays synchronised with the development guide's scalar and mixed-component example.
 * The queries inspect presentation without converting the exact square root or taking ownership.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>

#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Run the documented presentation example after the ordinary numerical and policy checks. */
static int display_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t fraction = num_create_from_frac(2, 3);
    number_t decimal = num_create_from_string("0.125");
    number_t mixed = num_create_from_parts(fraction, decimal);
    number_t rounded = num_floor(decimal);
    number_t four = num_create_from_long(4);
    number_t root = num_sqrt(four);
    if (num_display_kind(fraction) != NUM_DISPLAY_EXACT ||
        num_display_kind(decimal) != NUM_DISPLAY_FLOATING ||
        num_display_kind(mixed) != NUM_DISPLAY_MIXED ||
        num_component_display(mixed, false) != NUM_DISPLAY_EXACT ||
        num_component_display(mixed, true) != NUM_DISPLAY_FLOATING ||
        num_display_kind(rounded) != NUM_DISPLAY_EXACT ||
        num_display_kind(root) != NUM_DISPLAY_FLOATING || !num_is_exact(root)) return 1;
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_display, readme_examples, "number,readme,output,presentation");
    return TEST_EXIT_CODE();
}
