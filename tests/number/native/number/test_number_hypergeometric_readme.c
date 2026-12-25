/**
 * @file test_number_hypergeometric_readme.c
 * @brief Runnable hypergeometric example synchronised with the local Number guide.
 *
 * Run this README example after ordinary tests. It demonstrates parameter arrays, exact terminating
 * polynomials, selected precision, scope ownership and the module's ordinary format adapter.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Print the documented output after checking it independently of the formatter's argument ownership. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t upper[] = {NUM_ONE}, lower[] = {num_create_from_long(2)};
    number_t series = num_hypergeometric_pFq(upper, 1, lower, 1, NUM_ONE_EIGHTH);
    number_t order[] = {num_create_from_long(-3)};
    number_t polynomial = num_hypergeometric_pFq(order, 1, NULL, 0, num_create_from_long(2));
    if (!num_is_valid(series) || !num_is_valid(polynomial)) return 1;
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number,readme,output");
    return TEST_EXIT_CODE();
}
