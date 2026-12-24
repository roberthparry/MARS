/**
 * @file test_number2_beta_complex_readme.c
 * @brief Runnable README example of conjugate Beta and complete analytic log-Beta turns.
 *
 * This programme follows ordinary numerical tests. It uses only public construction, mathematical
 * and formatting APIs, checks the documented output and releases every temporary through its scope.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <stdio.h>
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number2-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Keep the printed example and the existing module guide's accompanying output synchronised. */
static int readme_example(void)
{
    NUM2_SCOPE(scope);
    if (!scope || num2_set_default_prec_bits(128)) return 1;
    number2_t a = num2_create_from_parts(NUM2_ONE, NUM2_HALF), b = num2_conj(a);
    number2_t value = num2_beta(a, b);
    number2_t point = num2_create_from_parts(NUM2_NEG_ONE, NUM2_ONE);
    number2_t logarithm = num2_logbeta(point, num2_create_from_long(3));
    number2_t density = num2_beta_pdf(NUM2_HALF, a, b);
    if (!num2_is_valid(value) || !num2_is_valid(logarithm) || !num2_is_valid(density)) return 1;
    number2_t real = num2_real_part(value), imaginary = num2_imag_part(value);
    number2_t log_real = num2_real_part(logarithm), log_imaginary = num2_imag_part(logarithm);
    number2_t density_real = num2_real_part(density), density_imaginary = num2_imag_part(density);
    string_t *text = fmt_string("Conjugate Beta: ({real:0.0(12)}, {imaginary:0.0(12)})\n"
                                "Analytic log-Beta: ({log_real:0.0(12)}, {log_imaginary:0.0(12)})\n"
                                "Midpoint density: ({density_real:0.0(12)}, {density_imaginary:0.0(12)})\n",
                                FMT(real), FMT(imaginary), FMT(log_real), FMT(log_imaginary),
                                FMT(density_real), FMT(density_imaginary));
    const char *expected = "Conjugate Beta: (0.682569450331, 0.000000000000)\n"
                           "Analytic log-Beta: (0.000000000000, -4.712388980385)\n"
                           "Midpoint density: (1.465052383337, 0.000000000000)\n";
    int status = !text || strcmp(string_c_str(text), expected) || fmt_print("{text}", FMT(text)) < 0;
    string_free(text);
    return status;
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
