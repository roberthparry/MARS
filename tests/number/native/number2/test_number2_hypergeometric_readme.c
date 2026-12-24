/**
 * @file test_number2_hypergeometric_readme.c
 * @brief Runnable hypergeometric example synchronised with the local Number2 guide.
 *
 * Run this README example after ordinary tests. It demonstrates parameter arrays, exact terminating
 * polynomials, selected precision, scope ownership and the module's ordinary format adapter.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Print the documented output after checking it independently of the formatter's argument ownership. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t upper[] = {NUM2_ONE}, lower[] = {num2_create_from_long(2)};
    number2_t series = num2_hypergeometric_pFq(upper, 1, lower, 1, NUM2_ONE_EIGHTH);
    number2_t order[] = {num2_create_from_long(-3)};
    number2_t polynomial = num2_hypergeometric_pFq(order, 1, NULL, 0, num2_create_from_long(2));
    if (!num2_is_valid(series) || !num2_is_valid(polynomial)) return 1;
    string_t *text = fmt_string("Confluent pFq: {series:0.0(12)}\nTerminating pFq: {polynomial}\n",
                                FMT(series), FMT(polynomial));
    bool ok = text && !strcmp(string_c_str(text), "Confluent pFq: 1.065187624535\nTerminating pFq: -1\n");
    puts("README example: native hypergeometric arrays");
    int bytes = text ? fmt_print("{text}", FMT(text)) : -1;
    string_free(text);
    return !ok || bytes < 0;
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
