/**
 * @file generate_constant_basis.c
 * @brief Certify dyadic exponential basis seeds using exact native integer intervals.
 *
 * The positive Taylor series for exp(2^-22) supplies lower integer quotients at 64 extra
 * bits. Each discarded remainder contributes less than one unit; after the first zero
 * quotient its decreasing-ratio tail is below two. Exact outward interval squaring supplies
 * exp(2^e) for e=-22..-1. Equal truncated endpoints certify every emitted bit independently
 * of the floating implementation. The file and string APIs publish the complete generated
 * private header only after every exact check succeeds. No reference engine is used.
 */
#include <inttypes.h>
#include <stdio.h>

#include "file-t.h"
#include "string-t.h"
#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"

static bool replace(number_t *destination, number_t next)
{
    if (!num_is_valid(next))
        return false;
    num_destroy(destination);
    *destination = next;
    return true;
}

/* Generate the certified immutable basis at the caller's explicit local output path. */
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    const long seed_bits = 16384, guard_bits = 64;
    number_t one = num_create_from_long(1);
    number_t unit = number_shl_floor(one, seed_bits + guard_bits);
    number_t denominator = num_create_from_long(1), lower = num_new(), quotient = {0}, remainder = {0};
    number_t upper = {0}, low_seed = {0}, high_seed = {0};
    long terms = 0;
    bool ok = num_is_valid(unit) && num_is_valid(denominator) && num_is_valid(lower);
    for (long k = 0; ok; ++k) {
        ok = !num_divmod(unit, denominator, &quotient, &remainder);
        if (!ok || num_is_zero(quotient))
            break;
        number_t ordinal = num_create_from_long(k + 1);
        ok = replace(&lower, num_add(lower, quotient)) &&
             replace(&denominator, num_mul(denominator, ordinal)) &&
             replace(&denominator, number_shl_floor(denominator, 22));
        num_destroy(&ordinal);
        ++terms;
    }
    number_t allowance = num_create_from_long(terms + 2);
    if (ok) {
        upper = num_add(lower, allowance);
        ok = num_is_valid(upper);
    }
    string_t *text = ok ? string_new_with(
        "/**\n * @file numf_exponential_basis_data.h\n"
        " * @brief Exact certified binary prefixes for the scalar exponential constant basis.\n *\n"
        " * Regenerate with tools/generate_constant_basis.c. Exact native Taylor intervals and\n"
        " * outward integer squaring certify floor(2^16384*exp(2^e)), e=-22..-1. Runtime interval\n"
        " * rounding admits a seed only when both endpoints agree; larger or ambiguous requests\n"
        " * retain precision-growing arithmetic. Only Numf constants consume these static words.\n */\n"
        "#pragma once\n#if !defined(MARS_NUMF_CONSTANT_SEED_DATA_INTERNAL_ACCESS)\n"
        "#error \"Define MARS_NUMF_CONSTANT_SEED_DATA_INTERNAL_ACCESS immediately before this header\"\n"
        "#endif\n\n#include <stdint.h>\n\n"
        "/** @brief Exact lower prefixes indexed by e+22; each upper endpoint is one unit greater. */\n"
        "static const uint64_t exponential_basis_words[22][257] = {\n") : NULL;
    ok = ok && text;
    for (unsigned row = 0; ok && row < 22; ++row) {
        ok = replace(&low_seed, number_shr_floor(lower, guard_bits)) &&
             replace(&high_seed, number_shr_floor(upper, guard_bits)) && !num_cmp(low_seed, high_seed);
        number_integer_view_t view;
        ok = ok && num_integer_borrow(&low_seed, &view) && view.count == 257 &&
             string_append_format(text, "    [%2u] = {\n", row) >= 0;
        for (size_t i = 0; ok && i < view.count; ++i)
            ok = string_append_format(text, "        [%3zu] = UINT64_C(0x%016" PRIx64 "),\n", i, view.words[i]) >= 0;
        ok = ok && string_append_cstr(text, "    },\n") >= 0;
        if (row != 21 && ok) {
            ok = replace(&lower, num_mul(lower, lower)) &&
                 replace(&lower, number_shr_floor(lower, seed_bits + guard_bits)) &&
                 replace(&upper, num_mul(upper, upper)) &&
                 replace(&upper, number_shr_floor(upper, seed_bits + guard_bits)) &&
                 replace(&upper, num_add(upper, one));
        }
    }
    ok = ok && string_append_cstr(text, "};\n") >= 0;
    file_t *output = ok ? file_new_cstr(argv[1]) : NULL;
    ok = ok && output && file_write_all_text(output, text);
    file_free(output);
    string_free(text);
    num_destroy(&allowance);
    num_destroy(&high_seed);
    num_destroy(&low_seed);
    num_destroy(&upper);
    num_destroy(&remainder);
    num_destroy(&quotient);
    num_destroy(&lower);
    num_destroy(&denominator);
    num_destroy(&unit);
    num_destroy(&one);
    if (ok)
        printf("PASS exact native exponential basis: 22 x 16384 certified bits, %ld positive series terms\n", terms);
    return !ok;
}
