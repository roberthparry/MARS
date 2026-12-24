/**
 * @file generate_gamma_fixed.c
 * @brief Reproduce immutable bounded log-Gamma grids through native coefficient construction.
 *
 * The native384-bit cosine nodes and log-Gamma work generate both signed coefficient grids.
 * Their existing interpolation, derivative-norm and accumulator checks precede publication.
 * No reference engine supplies digits. File and string APIs write a complete private header;
 * this developer programme is excluded from the numerical archive and ordinary application builds.
 */
#include <inttypes.h>
#include <stdio.h>

#include "file-t.h"
#include "string-t.h"
#include "number2-t.h"
#define MARS_NUMBER2_MATH_INTERNAL_ACCESS
#include "number2_math_internal.h"

/* Write reproducible native words only after both checked constructions finish. */
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    uint64_t narrow[64][2], wide[72][3];
    unsigned counts[2];
    bool ok = numf_gamma_fixed_generate(narrow, wide, counts);
    string_t *text = ok ? string_new_with(
        "/**\n * @file numf_gamma_seed_data.h\n"
        " * @brief Native-generated signed coefficient grids for bounded log-Gamma work.\n *\n"
        " * Regenerate with tools/generate_gamma_fixed.c. Native384-bit nodes and log-Gamma\n"
        " * work supply these126-bit and160-bit fractional grids; no reference digits are used.\n"
        " * Existing interpolation and Clenshaw error bounds remain in the owning implementation.\n"
        " * Only Numf Gamma consumes these static-lifetime, least-significant-first words.\n */\n"
        "#pragma once\n#if !defined(MARS_NUMF_GAMMA_SEED_DATA_INTERNAL_ACCESS)\n"
        "#error \"Define MARS_NUMF_GAMMA_SEED_DATA_INTERNAL_ACCESS immediately before this header\"\n"
        "#endif\n\n#include <stdint.h>\n\n"
        "/** @brief Signed126-grid Chebyshev coefficients in two's-complement word order. */\n"
        "static const uint64_t gamma_fixed_seed_words[64][2] = {\n") : NULL;
    ok = ok && text;
    for (unsigned k = 0; ok && k < 64; ++k)
        ok = string_append_format(text, "    [%2u] = {UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64 ")},\n",
                                  k, narrow[k][0], narrow[k][1]) >= 0;
    ok = ok && string_append_cstr(text,
        "};\n\n/** @brief Signed160-grid Chebyshev coefficients in three two's-complement words. */\n"
        "static const uint64_t gamma_wide_seed_words[72][3] = {\n") >= 0;
    for (unsigned k = 0; ok && k < 72; ++k)
        ok = string_append_format(text,
            "    [%2u] = {UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64 ")},\n",
            k, wide[k][0], wide[k][1], wide[k][2]) >= 0;
    ok = ok && string_append_format(text,
        "};\n\n/** @brief Retained non-zero prefix lengths for the narrow and wide grids respectively. */\n"
        "static const unsigned gamma_seed_counts[2] = {%u, %u};\n", counts[0], counts[1]) >= 0;
    file_t *output = ok ? file_new_cstr(argv[1]) : NULL;
    ok = ok && output && file_write_all_text(output, text);
    file_free(output); string_free(text);
    if (ok)
        printf("PASS native log-Gamma seeds: %u narrow terms, %u wide terms\n", counts[0], counts[1]);
    return !ok;
}
