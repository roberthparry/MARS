/**
 * @file generate_numf_stirling.c
 * @brief Emit the small exact Stirling seed table using an independent rational difference recurrence.
 *
 * This optional local developer programme uses only Number2 exact arithmetic. It emits the maintained
 * table embedded in numf_bernoulli.c; runtime evaluation neither invokes this programme nor parses
 * numerical text. Wider coefficients continue to grow independently with the requested precision.
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdint.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"

int main(void)
{
    number2_t differences[63] = {0};
    bool valid = true;
    puts("static const stirling_seed_t stirling_seeds[31] = {");
    for (size_t degree = 0; valid && degree < 63; ++degree) {
        differences[degree] = num2_create_from_frac(1, (long)(degree + 1));
        valid = num2_is_valid(differences[degree]);
        for (size_t j = degree; valid && j; --j) {
            number2_t difference = num2_sub(differences[j - 1], differences[j]);
            number2_t next = num2_is_valid(difference) ? num2_mul_long(difference, (long)j) : (number2_t){0};
            num2_destroy(&difference);
            num2_destroy(differences + j - 1);
            differences[j - 1] = next;
            valid = num2_is_valid(next);
        }
        if (!valid || !degree || degree & 1)
            continue;
        number2_t divisor = num2_create_from_long((long)(degree * (degree - 1)));
        number2_t coefficient = num2_is_valid(divisor) ? num2_div(differences[0], divisor) : (number2_t){0};
        number2_t numerator = {0}, denominator = {0};
        number2_integer_view_t view;
        unsigned long bottom = 0;
        valid = num2_is_valid(coefficient) && num2_get_fraction_parts(coefficient, &numerator, &denominator) &&
                num2_integer_borrow(&numerator, &view) && view.count <= 3 && num2_to_ulong(denominator, &bottom);
        if (valid) {
            uint64_t words[3] = {0};
            for (size_t i = 0; i < view.count; ++i)
                words[i] = view.words[i];
            printf("    [%2zu] = {{UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64
                   "), UINT64_C(0x%016" PRIx64 ")}, UINT64_C(%12lu)},\n",
                   degree / 2 - 1, words[0], words[1], words[2], bottom);
        }
        num2_destroy(&divisor);
        num2_destroy(&coefficient);
        num2_destroy(&numerator);
        num2_destroy(&denominator);
    }
    puts("};");
    for (size_t i = 0; i < 63; ++i)
        num2_destroy(differences + i);
    return !valid || ferror(stdout);
}
