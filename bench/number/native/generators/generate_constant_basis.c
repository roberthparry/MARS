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
#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"

static bool replace(number2_t *destination, number2_t next)
{
    if (!num2_is_valid(next))
        return false;
    num2_destroy(destination);
    *destination = next;
    return true;
}

/* Generate the certified immutable basis at the caller's explicit local output path. */
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    const long seed_bits = 16384, guard_bits = 64;
    number2_t one = num2_create_from_long(1);
    number2_t unit = num2_shl(one, seed_bits + guard_bits);
    number2_t denominator = num2_create_from_long(1), lower = num2_new(), quotient = {0}, remainder = {0};
    number2_t upper = {0}, low_seed = {0}, high_seed = {0};
    long terms = 0;
    bool ok = num2_is_valid(unit) && num2_is_valid(denominator) && num2_is_valid(lower);
    for (long k = 0; ok; ++k) {
        ok = !num2_divmod(unit, denominator, &quotient, &remainder);
        if (!ok || num2_is_zero(quotient))
            break;
        number2_t ordinal = num2_create_from_long(k + 1);
        ok = replace(&lower, num2_add(lower, quotient)) &&
             replace(&denominator, num2_mul(denominator, ordinal)) &&
             replace(&denominator, num2_shl(denominator, 22));
        num2_destroy(&ordinal);
        ++terms;
    }
    number2_t allowance = num2_create_from_long(terms + 2);
    if (ok) {
        upper = num2_add(lower, allowance);
        ok = num2_is_valid(upper);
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
        ok = replace(&low_seed, num2_shr(lower, guard_bits)) &&
             replace(&high_seed, num2_shr(upper, guard_bits)) && !num2_cmp(low_seed, high_seed);
        number2_integer_view_t view;
        ok = ok && num2_integer_borrow(&low_seed, &view) && view.count == 257 &&
             string_append_format(text, "    [%2u] = {\n", row) >= 0;
        for (size_t i = 0; ok && i < view.count; ++i)
            ok = string_append_format(text, "        [%3zu] = UINT64_C(0x%016" PRIx64 "),\n", i, view.words[i]) >= 0;
        ok = ok && string_append_cstr(text, "    },\n") >= 0;
        if (row != 21 && ok) {
            ok = replace(&lower, num2_mul(lower, lower)) &&
                 replace(&lower, num2_shr(lower, seed_bits + guard_bits)) &&
                 replace(&upper, num2_mul(upper, upper)) &&
                 replace(&upper, num2_shr(upper, seed_bits + guard_bits)) &&
                 replace(&upper, num2_add(upper, one));
        }
    }
    ok = ok && string_append_cstr(text, "};\n") >= 0;
    file_t *output = ok ? file_new_cstr(argv[1]) : NULL;
    ok = ok && output && file_write_all_text(output, text);
    file_free(output);
    string_free(text);
    num2_destroy(&allowance);
    num2_destroy(&high_seed);
    num2_destroy(&low_seed);
    num2_destroy(&upper);
    num2_destroy(&remainder);
    num2_destroy(&quotient);
    num2_destroy(&lower);
    num2_destroy(&denominator);
    num2_destroy(&unit);
    num2_destroy(&one);
    if (ok)
        printf("PASS exact native exponential basis: 22 x 16384 certified bits, %ld positive series terms\n", terms);
    return !ok;
}
