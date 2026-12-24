/**
 * @file generate_constant_seed.c
 * @brief Certify a binary logarithm seed using exact native integer interval arithmetic.
 *
 * The positive atanh series ln(2)=2*sum(1/((2*k+1)*3^(2*k+1))) supplies lower integer
 * quotients at 64 extra bits. Each discarded remainder contributes less than one unit;
 * after the first zero quotient the remaining geometric tail contributes less than two.
 * Equal truncated interval endpoints therefore certify every emitted bit independently
 * of the floating constant implementation. The file and string APIs publish the complete
 * generated private header only after that exact check succeeds. No reference engine is used.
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

/* Generate the certified immutable seed at the caller's explicit local output path. */
int main(int argc, char **argv)
{
    if (argc != 2)
        return 2;
    const long seed_bits = 16384, guard_bits = 64;
    number2_t one = num2_create_from_long(1), nine = num2_create_from_long(9);
    number2_t unit = num2_shl(one, seed_bits + guard_bits + 1);
    number2_t power = num2_create_from_long(3), lower = num2_new(), quotient = {0}, remainder = {0};
    number2_t upper = {0}, low_seed = {0}, high_seed = {0};
    long terms = 0;
    bool ok = num2_is_valid(unit) && num2_is_valid(power) && num2_is_valid(lower);
    for (long k = 0; ok; ++k) {
        number2_t ordinal = num2_create_from_long(2 * k + 1);
        number2_t denominator = num2_mul(power, ordinal);
        ok = num2_is_valid(denominator) && !num2_divmod(unit, denominator, &quotient, &remainder);
        num2_destroy(&ordinal);
        num2_destroy(&denominator);
        if (!ok || num2_is_zero(quotient))
            break;
        ok = replace(&lower, num2_add(lower, quotient)) && replace(&power, num2_mul(power, nine));
        ++terms;
    }
    number2_t allowance = num2_create_from_long(terms + 2);
    if (ok) {
        upper = num2_add(lower, allowance);
        low_seed = num2_shr(lower, guard_bits);
        high_seed = num2_shr(upper, guard_bits);
        ok = num2_is_valid(low_seed) && num2_is_valid(high_seed) && !num2_cmp(low_seed, high_seed);
    }
    number2_integer_view_t view;
    ok = ok && num2_integer_borrow(&low_seed, &view) && view.count == (size_t)seed_bits / 64;
    string_t *text = ok ? string_new_with(
        "/**\n * @file numf_constant_seed_data.h\n"
        " * @brief Exact certified initial binary prefix for the immutable logarithm cache.\n *\n"
        " * Regenerate with tools/generate_constant_seed.c. Exact native atanh-series intervals\n"
        " * certify floor(2^16384*ln(2)). Runtime endpoint rounding admits a seed only when both\n"
        " * endpoints agree; larger or ambiguous requests retain precision-growing arithmetic.\n"
        " * Only Numf constants consume these static-lifetime words; no numerical owners are stored.\n */\n"
        "#pragma once\n#if !defined(MARS_NUMF_CONSTANT_SEED_DATA_INTERNAL_ACCESS)\n"
        "#error \"Define MARS_NUMF_CONSTANT_SEED_DATA_INTERNAL_ACCESS immediately before this header\"\n"
        "#endif\n\n#include <stdint.h>\n\n"
        "/** @brief Least-significant-first exact lower prefix; the strict upper endpoint is one unit greater. */\n"
        "static const uint64_t logarithm_two_seed_words[256] = {\n") : NULL;
    ok = ok && text;
    for (size_t i = 0; ok && i < view.count; ++i)
        ok = string_append_format(text, "    [%3zu] = UINT64_C(0x%016" PRIx64 "),\n", i, view.words[i]) >= 0;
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
    num2_destroy(&power);
    num2_destroy(&unit);
    num2_destroy(&nine);
    num2_destroy(&one);
    if (ok)
        printf("PASS exact native ln(2) seed: 16384 certified bits, %ld positive series terms\n", terms);
    return !ok;
}
