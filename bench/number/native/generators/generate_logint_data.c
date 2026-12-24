/**
 * @file generate_logint_data.c
 * @brief Generate isolated scaled-Ei Taylor rows from native independently rounded seed operations.
 *
 * F(t)=exp(-t)*Ei(t), G(u)=F(A*(1+u)), gives c[n+1]=((-1)^n-A*c[n])/(n+1).
 * For A<=1024 and n<=33, native1024-bit seed and recurrence errors stay below2^-624 absolutely.
 * Fixed-grid truncation adds less than one126-bit grid unit. No reference digits enter generation.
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
/* The generator owns the emitted shape without including a private implementation header. */
enum { NUMF_LOGINT_ROWS = 225, NUMF_LOGINT_TERMS = 34 };

static bool coefficient(const numf_t *value, uint64_t digits[2], bool *negative)
{
    numf_view_t view;
    if (numf_top(value) > 2 || !numf_borrow(value, &view))
        return false;
    number2_integer_view_t magnitude = {.words = view.words, .count = view.count};
    __int128 shift = (__int128)view.scale + 126;
    uint64_t temporary[3] = {0};
    size_t count = shift < 0 ?
        num2_integer_shift_right_words(temporary, &magnitude, (size_t)-shift, NULL, NULL) :
        num2_integer_shift_left_words(temporary, &magnitude, (size_t)shift);
    if (count == SIZE_MAX || count > 2)
        return false;
    digits[0] = temporary[0];
    digits[1] = temporary[1];
    *negative = count && view.negative;
    return true;
}

int main(void)
{
    const size_t precision = 1024;
    uint64_t signs[NUMF_LOGINT_ROWS] = {0};
    puts("/**\n * @file numf_logint_data.c\n"
         " * @brief Native generated scaled-Ei Taylor coefficients for isolated short Li work.\n *\n"
         " * Native1024-bit seeds and recurrence carry less than2^-624 absolute error.\n"
         " * Fixed-grid truncation gives a conservative two-unit126-bit-grid coefficient radius.\n"
         " * Regenerate with generate_logint_data.c; no reference numerical engine supplies digits.\n */\n"
         "#include <stdint.h>\n\n"
         "#define MARS_NUMF_LOGINT_DATA_INTERNAL_ACCESS\n#include \"numf_logint_data.h\"\n\n"
         "const uint64_t numf_logint_digits[NUMF_LOGINT_ROWS * NUMF_LOGINT_TERMS][2] = {");
    for (unsigned row = 0; row < NUMF_LOGINT_ROWS; ++row) {
        int exponent = (int)(row / 16) - 4;
        uint64_t numerator = 16 + row % 16, one = 1;
        numf_t *anchor = numf_from_words(&numerator, 1, exponent - 4, false, precision);
        numr_t original = anchor ? numr_from_float(anchor) : (numr_t){0};
        numf_t *integral = anchor ? numf_expint(&original, precision) : NULL;
        numf_t *opposite = integral ? numf_scaled(anchor, 0, true, precision) : NULL;
        numf_t *exponential = opposite ? numf_elementary(NUMF_EXP, opposite, precision) : NULL;
        numf_t *moment = exponential ? numf_binary(integral, exponential, NUMF_MULTIPLY, precision) : NULL;
        numf_t *unit = moment ? numf_from_words(&one, 1, 0, false, precision) : NULL;
        bool ok = unit != NULL;
        for (unsigned degree = 0; ok && degree < NUMF_LOGINT_TERMS; ++degree) {
            uint64_t words[2];
            bool negative;
            ok = coefficient(moment, words, &negative);
            if (ok) {
                if (negative)
                    signs[row] |= UINT64_C(1) << degree;
                if (printf("    [%4u] = {UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64 ")},\n",
                        row * NUMF_LOGINT_TERMS + degree, words[0], words[1]) < 0)
                    ok = false;
            }
            if (ok && degree + 1 < NUMF_LOGINT_TERMS) {
                numf_t *product = numf_binary(anchor, moment, NUMF_MULTIPLY, precision);
                numf_t *offset = product ? numf_scaled(unit, 0, (degree & 1) != 0, precision) : NULL;
                numf_t *difference = offset ? numf_binary(offset, product, NUMF_SUBTRACT, precision) : NULL;
                numf_t *next = difference ? numf_with_long(difference, degree + 1, NUMF_DIVIDE, precision) : NULL;
                numf_free(product);
                numf_free(offset);
                numf_free(difference);
                numf_free(moment);
                moment = next;
                ok = moment != NULL;
            }
        }
        numr_destroy(&original);
        numf_free(anchor);
        numf_free(integral);
        numf_free(opposite);
        numf_free(exponential);
        numf_free(moment);
        numf_free(unit);
        if (!ok) {
            fprintf(stderr, "scaled-Ei row%u failed, errno=%d\n", row, errno);
            return 1;
        }
    }
    puts("};\n\nconst uint64_t numf_logint_signs[NUMF_LOGINT_ROWS] = {");
    for (unsigned row = 0; row < NUMF_LOGINT_ROWS; ++row)
        if (printf("    [%3u] = UINT64_C(0x%016" PRIx64 "),\n", row, signs[row]) < 0)
            return 1;
    puts("};");
    return ferror(stdout) != 0;
}
