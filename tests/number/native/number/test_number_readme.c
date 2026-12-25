/**
 * @file test_number_readme.c
 * @brief Executable public fraction example for the local Number development guide.
 *
 * Run after ordinary numerical and formatting checks. Native construction, parsed
 * construction, exact addition and mask presentation all use the sole public API.
 * Every owning value is released without exposing concrete rational storage.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Exercise the documented fraction example after ordinary checks have completed. */
static int fraction_example(void)
{
    NUM_SCOPE(scope);
    if (!scope)
        return 1;
    number_t half = num_create_from_frac(1, 2);
    number_t third = num_create_from_string("1/3");
    number_t total = num_add(half, third);
    number_t mixed = num_create_from_frac(17, 6);
    string_t *text = fmt_string("Exact: {total}; decimal: {total:0.0(12)}; mixed: {mixed:# ?/?}", FMT(total), FMT(mixed));
    bool ok = text && !strcmp(string_c_str(text), "Exact: ⅚; decimal: 0.833333333333; mixed: 2 5/6");
    puts("README example: public number fractions");
    int bytes = text ? fmt_print("{text}\n", FMT(text)) : -1;
    string_free(text);
    number_t scanned = {0};
    bool input_ok = fmt_scan("²/₃", "{scanned}", SCAN(scanned));
    int input_bytes = input_ok ? fmt_print("Input: {scanned}; decimal: {scanned:0.000}\n", FMT(scanned)) : -1;
    return !ok || bytes < 0 || !input_ok || input_bytes < 0;
}

static void readme_fractions(void)
{
    TEST_ASSERT_INT_EQ(fraction_example(), 0);
}

/* Register the documented programme as output, separately from ordinary regression cases. */
int tests_main(void)
{
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_fractions, readme_examples, "number,readme,output,fractions");
    return TEST_EXIT_CODE();
}
