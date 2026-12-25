/**
 * @file generate_numf_stirling.c
 * @brief Emit the small exact Stirling seed table using an independent rational difference recurrence.
 *
 * This optional local developer programme uses only Number exact arithmetic. It emits the maintained
 * table embedded in numf_bernoulli.c; runtime evaluation neither invokes this programme nor parses
 * numerical text. Wider coefficients continue to grow independently with the requested precision.
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdint.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"

int main(void)
{
    number_t differences[63] = {0};
    bool valid = true;
    puts("static const stirling_seed_t stirling_seeds[31] = {");
    for (size_t degree = 0; valid && degree < 63; ++degree) {
        differences[degree] = num_create_from_frac(1, (long)(degree + 1));
        valid = num_is_valid(differences[degree]);
        for (size_t j = degree; valid && j; --j) {
            number_t difference = num_sub(differences[j - 1], differences[j]);
            number_t next = num_is_valid(difference) ? num_mul_long(difference, (long)j) : (number_t){0};
            num_destroy(&difference);
            num_destroy(differences + j - 1);
            differences[j - 1] = next;
            valid = num_is_valid(next);
        }
        if (!valid || !degree || degree & 1)
            continue;
        number_t divisor = num_create_from_long((long)(degree * (degree - 1)));
        number_t coefficient = num_is_valid(divisor) ? num_div(differences[0], divisor) : (number_t){0};
        number_t numerator = {0}, denominator = {0};
        number_integer_view_t view;
        unsigned long bottom = 0;
        valid = num_is_valid(coefficient) && num_get_fraction_parts(coefficient, &numerator, &denominator) &&
                num_integer_borrow(&numerator, &view) && view.count <= 3 && num_to_ulong(denominator, &bottom);
        if (valid) {
            uint64_t words[3] = {0};
            for (size_t i = 0; i < view.count; ++i)
                words[i] = view.words[i];
            printf("    [%2zu] = {{UINT64_C(0x%016" PRIx64 "), UINT64_C(0x%016" PRIx64
                   "), UINT64_C(0x%016" PRIx64 ")}, UINT64_C(%12lu)},\n",
                   degree / 2 - 1, words[0], words[1], words[2], bottom);
        }
        num_destroy(&divisor);
        num_destroy(&coefficient);
        num_destroy(&numerator);
        num_destroy(&denominator);
    }
    puts("};");
    for (size_t i = 0; i < 63; ++i)
        num_destroy(differences + i);
    return !valid || ferror(stdout);
}
