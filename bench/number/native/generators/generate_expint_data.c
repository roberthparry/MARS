/**
 * @file generate_expint_data.c
 * @brief Native-only generation and enclosure certification of short E1 Stieltjes moments.
 *
 * For a positive dyadic anchor A, the seed is D0=A*exp(A)*E1(A). Its subsequent moments
 * satisfy Dn=A*(1-D[n-1])/n. Correctly rounded native1024-bit seed factors and ordinary
 * arithmetic introduce less than2^(400-1024) absolute error through degree32 for A<=1024.
 * Endpoint certification produces126 significant digits; conversion to a126-fractional-bit
 * grid adds less than one grid unit. No reference engine supplies digits or coefficients.
 */
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
/* The generator owns the emitted table shape; it never includes Numf's private data header. */
enum { NUMF_EXPINT_E1_ROWS = 225, NUMF_EXPINT_SERIES_TERMS = 33 };

static bool coefficient(const numf_t *value, uint64_t digits[2])
{
    __int128 top = numf_top(value), allowance = 400 - top;
    numf_t *rounded = NULL;
    if (allowance < 0 || allowance > UINT32_MAX ||
        numf_round_relative(value, (unsigned)allowance, 126, &rounded) != 1)
        return false;
    numf_view_t view;
    bool ok = numf_borrow(rounded, &view);
    if (ok) {
        number2_integer_view_t magnitude = {.words = view.words, .count = view.count};
        __int128 shift = (__int128)view.scale + 126;
        uint64_t temporary[3] = {0};
        size_t count = shift < 0 ?
            num2_integer_shift_right_words(temporary, &magnitude, (size_t)-shift, NULL, NULL) :
            num2_integer_shift_left_words(temporary, &magnitude, (size_t)shift);
        ok = count != SIZE_MAX && count <= 2 && !view.negative;
        if (ok) {
            digits[0] = temporary[0];
            digits[1] = temporary[1];
        }
    }
    numf_free(rounded);
    return ok;
}

int main(void)
{
    const size_t precision = 1024;
    puts("/**\n * @file numf_expint_data.c\n"
         " * @brief Native generated scaled Stieltjes moments for bounded short E1 evaluation.\n *\n"
         " * Regenerate with generate_expint_data.c. Native1024-bit work certifies126-bit coefficients;\n"
         " * subsequent fixed-grid conversion leaves at most two units of2^-126 absolute error.\n"
         " * No reference-library digits or externally supplied coefficient fixtures are used.\n */\n"
         "#include <stdint.h>\n\n"
         "#define MARS_NUMF_EXPINT_DATA_INTERNAL_ACCESS\n#include \"numf_expint_data.h\"\n\n"
         "const uint64_t numf_expint_e1_digits[NUMF_EXPINT_E1_ROWS * NUMF_EXPINT_SERIES_TERMS][2] = {");
    for (unsigned row = 0; row < NUMF_EXPINT_E1_ROWS; ++row) {
        int exponent = (int)(row / 16) - 4;
        uint64_t numerator = 16 + row % 16, one = 1;
        numf_t *anchor = numf_from_words(&numerator, 1, exponent - 4, false, precision);
        numf_t *opposite = anchor ? numf_scaled(anchor, 0, true, precision) : NULL;
        numr_t original = opposite ? numr_from_float(opposite) : (numr_t){0};
        numf_t *e1 = opposite ? numf_expint(&original, precision) : NULL;
        if (e1)
            e1 = numf_scaled_take(e1, 0, true);
        numf_t *exponential = e1 ? numf_elementary(NUMF_EXP, anchor, precision) : NULL;
        numf_t *product = exponential ? numf_binary(e1, exponential, NUMF_MULTIPLY, precision) : NULL;
        numf_t *moment = product ? numf_binary(product, anchor, NUMF_MULTIPLY, precision) : NULL;
        numf_t *unit = moment ? numf_from_words(&one, 1, 0, false, precision) : NULL;
        bool ok = unit != NULL;
        for (unsigned degree = 0; ok && degree < NUMF_EXPINT_SERIES_TERMS; ++degree) {
            uint64_t digits[2];
            ok = coefficient(moment, digits);
            if (ok && printf("    [%4u] = {UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64 ")},\n",
                row * NUMF_EXPINT_SERIES_TERMS + degree, digits[0], digits[1]) < 0)
                ok = false;
            if (ok && degree + 1 < NUMF_EXPINT_SERIES_TERMS) {
                numf_t *difference = numf_binary(unit, moment, NUMF_SUBTRACT, precision);
                numf_t *scaled = difference ? numf_binary(difference, anchor, NUMF_MULTIPLY, precision) : NULL;
                numf_t *next = scaled ? numf_with_long(scaled, degree + 1, NUMF_DIVIDE, precision) : NULL;
                numf_free(difference);
                numf_free(scaled);
                numf_free(moment);
                moment = next;
                ok = moment != NULL;
            }
        }
        numr_destroy(&original);
        numf_free(anchor);
        numf_free(opposite);
        numf_free(e1);
        numf_free(exponential);
        numf_free(product);
        numf_free(moment);
        numf_free(unit);
        if (!ok) {
            fprintf(stderr, "native E1 coefficient row%u failed, errno=%d\n", row, errno);
            return 1;
        }
    }
    puts("};\n\nconst uint64_t numf_expint_exp_digits[NUMF_EXPINT_SERIES_TERMS][2] = {");
    unsigned __int128 factorial = 1;
    for (unsigned degree = 0; degree < NUMF_EXPINT_SERIES_TERMS; ++degree) {
        if (degree)
            factorial *= degree;
        unsigned __int128 value = ((unsigned __int128)1 << 126) / factorial;
        if (printf("    [%2u] = {UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64 ")},\n",
                   degree, (uint64_t)value, (uint64_t)(value >> 64)) < 0)
            return 1;
    }
    puts("};");
    return ferror(stdout) != 0;
}
