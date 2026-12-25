/**
 * @file test_number_complex_inverse_readme.c
 * @brief Runnable README example of local and convex-domain complex inverse-integral branches.
 *
 * This programme follows ordinary numerical checks. Exact public construction, owning inverse
 * functions and the Format adapter reproduce the existing module guide's accompanying output.
 * The numerical scope releases temporary owners; the formatted string is checked and freed.
 * The shared MARS harness registers the unchanged example on its output lane.
 */
#include <string.h>

#include "format-t.h"
#include "string-t.h"
#include "number-t.h"
#include "test_harness.h"

TEST_SUITE_CONFIG(TEST_CONFIG_GLOBAL);

/* Keep the guide example and its independently generated output synchronised. */
static int readme_example(void)
{
    NUM_SCOPE(scope);
    if (!scope || num_set_default_prec_bits(128)) return 1;
    number_t imaginary = num_create_from_frac(1, 1024);
    number_t y = num_create_from_parts(NUM_ONE, imaginary);
    number_t ei = num_invEi(y), e1 = num_invE1(y), li = num_invLi(y);
    if (!num_is_valid(ei) || !num_is_valid(e1) || !num_is_valid(li)) return 1;
    number_t er = num_real_part(ei), em = num_imag_part(ei);
    number_t tr = num_real_part(e1), tm = num_imag_part(e1);
    number_t lr = num_real_part(li), lm = num_imag_part(li);
    number_t wide = num_create_from_parts(NUM_ONE, NUM_ONE);
    number_t wei = num_invEi(wide), we1 = num_invE1(wide), wli = num_invLi(wide);
    if (!num_is_valid(wei) || !num_is_valid(we1) || !num_is_valid(wli)) return 1;
    number_t wr = num_real_part(wei), wi = num_imag_part(wei);
    number_t xr = num_real_part(we1), xi = num_imag_part(we1);
    number_t yr = num_real_part(wli), yi = num_imag_part(wli);
    string_t *text = fmt_string("README example: complex inverse integrals\n"
        "invEi(1+i/1024): ({er:0.0(12)}, {em:0.0(12)})\n"
        "invE1(1+i/1024): ({tr:0.0(12)}, {tm:0.0(12)})\n"
        "invLi(1+i/1024): ({lr:0.0(12)}, {lm:0.0(12)})\n"
        "invEi(1+i): ({wr:0.0(12)}, {wi:0.0(12)})\n"
        "invE1(1+i): ({xr:0.0(12)}, {xi:0.0(12)})\n"
        "invLi(1+i): ({yr:0.0(12)}, {yi:0.0(12)})\n",
        FMT(er), FMT(em), FMT(tr), FMT(tm), FMT(lr), FMT(lm),
        FMT(wr), FMT(wi), FMT(xr), FMT(xi), FMT(yr), FMT(yi));
    const char *expected = "README example: complex inverse integrals\n"
        "invEi(1+i/1024): (0.677549890945, 0.000336035503)\n"
        "invE1(1+i/1024): (0.264736739350, -0.000336890115)\n"
        "invLi(1+i/1024): (1.969047325145, 0.000661669833)\n"
        "invEi(1+i): (0.649371235370, 0.356530439337)\n"
        "invE1(1+i): (0.081495494061, -0.210887571291)\n"
        "invLi(1+i): (1.793950699491, 0.668151335812)\n";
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
    TEST_RUN_OUTPUT_IN_GROUP_TAGS(readme_programme, readme_examples, "number,readme,output");
    return TEST_EXIT_CODE();
}
