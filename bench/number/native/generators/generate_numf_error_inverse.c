/**
 * @file generate_numf_error_inverse.c
 * @brief Native coefficient generator for the real inverse-error Taylor grids.
 *
 * Independent Number root enclosures supply centres; the differential identity
 * f'=sqrt(pi)/2*exp(f*f) generates ordinary Taylor coefficients at320 bits. No reference
 * numerical engine supplies digits. Generated native prefixes remain experimental until
 * separate wider references verify their rounding and residual bounds across the grid.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_MATH_INTERNAL_ACCESS
#include "number_math_internal.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"

enum { grid_precision = 320, grid_rows = 15, grid_terms = 100 };

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "FAIL native inverse coefficient generation errno=%d\n", errno);
        exit(1);
    }
}

static long double prefix(const numf_t *source)
{
    numf_view_t view;
    require(numf_borrow(source, &view));
    if (!view.count)
        return 0;
    long double value = ldexpl((long double)view.words[view.count - 1],
                               (int)(view.scale + 64 * (view.count - 1)));
    if (view.count > 1)
        value += ldexpl((long double)view.words[view.count - 2],
                         (int)(view.scale + 64 * (view.count - 2)));
    return view.negative ? -value : value;
}

static numf_t *convolution(numf_t *const *left, numf_t *const *right, unsigned order, bool weighted)
{
    numf_t *sum = numf_small(0, grid_precision);
    require(sum != NULL);
    for (unsigned i = 0; i <= order; ++i) {
        numf_t *term = numf_binary(left[i], right[order - i], NUMF_MULTIPLY, grid_precision);
        require(term != NULL);
        if (weighted)
            require(numf_replace(&term, numf_with_long(term, i + 1, NUMF_MULTIPLY, grid_precision)));
        require(numf_replace(&sum, numf_binary(sum, term, NUMF_ADD, grid_precision)));
        numf_free(term);
    }
    return sum;
}

static void pair_prefix(const numf_t *source, unsigned order, uint64_t words[2])
{
    numf_view_t view;
    require(numf_borrow(source, &view));
    uint64_t temporary[8] = {0};
    number_integer_view_t value = {.words = view.words, .count = view.count};
    __int128 shift = (__int128)view.scale + 124 - 5 * order;
    size_t count = shift < 0 ? num_integer_shift_right_words(temporary, &value, (size_t)-shift, NULL, NULL) :
                               num_integer_shift_left_words(temporary, &value, (size_t)shift);
    require(count != SIZE_MAX && count <= 2 && !view.negative);
    words[0] = temporary[0];
    words[1] = temporary[1];
}

int main(int argc, char **argv)
{
    bool pairs = argc == 2 && !strcmp(argv[1], "pair");
    if (argc > 2 || (argc == 2 && !pairs))
        return 2;
    unsigned lengths[grid_rows], offsets[grid_rows + 1] = {0};
    uint64_t centre_words[grid_rows][2] = {0};
    int64_t centre_scale[grid_rows] = {0};
    size_t centre_bits[grid_rows] = {0};
    for (unsigned row = 0; row < grid_rows; ++row) {
        unsigned terms = 0, numerator = 3 * (16 - row);
        unsigned __int128 power = 1;
        unsigned goal = pairs ? 72 : 82;
        while (power < (unsigned __int128)1 << goal) {
            power = power * numerator / 2;
            ++terms;
        }
        if (pairs)
            terms = 2 * terms + 4;
        require(terms <= grid_terms);
        lengths[row] = terms;
        offsets[row + 1] = offsets[row] + terms;
    }
    printf("/** @file numf_error_inverse%s_data.h\n * @brief Native-generated local inverse-error Taylor prefixes; regenerate with generate_numf_error_inverse.c.\n */\n", pairs ? "_pair" : "");
    printf("#if !defined(MARS_ERROR_INVERSE_GRID%s_ACCESS) && \\\n"
           "    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)\n"
           "#error \"Define MARS_ERROR_INVERSE_GRID%s_ACCESS immediately before this private header\"\n#endif\n\n",
           pairs ? "_PAIR" : "", pairs ? "_PAIR" : "");
    if (pairs)
        printf("#include <stddef.h>\n#include <stdint.h>\n\n");
    printf("/** @brief Prefix offsets of the15 immutable dyadic-centre coefficient rows. */\n");
    printf("static const unsigned short inverse_grid%s_offsets[16] = {", pairs ? "_pair" : "");
    for (unsigned row = 0; row <= grid_rows; ++row)
        printf("%s%u", row ? ", " : "", offsets[row]);
    printf("};\n/** @brief Native coefficient prefixes generated from320-bit arithmetic. */\n");
    if (pairs)
        printf("static const uint64_t inverse_grid_pair_coefficients[%u][2] = {\n", offsets[grid_rows]);
    else
        printf("static const long double inverse_grid_coefficients[%u] = {\n", offsets[grid_rows]);
    for (unsigned row = 0; row < grid_rows; ++row) {
        numf_t *coefficients[grid_terms] = {0}, *square[grid_terms] = {0}, *slopes[grid_terms] = {0};
        numf_t *target = numf_small(row, grid_precision), *root = NULL;
        require(target && numf_replace(&target, numf_scaled(target, -4, false, grid_precision)));
        require(numf_error_inverse_work(target, false, true, grid_precision + 128,
                                              grid_precision, &root) == 1);
        coefficients[0] = root;
        if (pairs) {
            numf_t *rounded = row ? NULL : numf_small(0, 106);
            if (row)
                require(numf_round_relative(root, 0, 106, &rounded) == 1);
            numf_view_t centre;
            require(rounded && numf_borrow(rounded, &centre) && centre.count <= 2);
            for (size_t word = 0; word < centre.count; ++word)
                centre_words[row][word] = centre.words[word];
            centre_scale[row] = centre.scale;
            centre_bits[row] = centre.count ? 64 * (centre.count - 1) +
                64u - (unsigned)__builtin_clzll(centre.words[centre.count - 1]) : 0;
            numf_free(rounded);
        }
        square[0] = numf_binary(root, root, NUMF_MULTIPLY, grid_precision);
        const numf_t *constant = numf_constant_borrow(NUMF_CONST_SQRT_PI, grid_precision);
        numf_t *exponential = square[0] ? numf_eval_work(NUMF_EXP, square[0], grid_precision) : NULL;
        slopes[0] = constant && exponential ? numf_binary(constant, exponential, NUMF_MULTIPLY, grid_precision) : NULL;
        require(slopes[0] && numf_replace(slopes, numf_scaled(slopes[0], -1, false, grid_precision)));
        coefficients[1] = slopes[0] ? numf_with_precision(slopes[0], grid_precision) : NULL;
        require(coefficients[1] != NULL);
        numf_free(exponential);
        for (unsigned order = 1; order + 1 < lengths[row]; ++order) {
            square[order] = convolution(coefficients, coefficients, order, false);
            slopes[order] = convolution(square + 1, slopes, order - 1, true);
            require(numf_replace(slopes + order, numf_with_long(slopes[order], order, NUMF_DIVIDE, grid_precision)));
            coefficients[order + 1] = numf_with_long(slopes[order], order + 1, NUMF_DIVIDE, grid_precision);
            require(coefficients[order + 1] != NULL);
        }
        printf("    /* Centre %u/16; %u terms; tail below2^-%u on its nearest-centre interval. */\n",
               row, lengths[row], pairs ? 143u : 81u);
        for (unsigned order = 0; order < lengths[row]; ++order) {
            if (pairs) {
                uint64_t words[2];
                pair_prefix(coefficients[order], order, words);
                printf("    {UINT64_C(0x%016lx), UINT64_C(0x%016lx)},\n", words[0], words[1]);
            } else
                printf("    %LaL,%s", prefix(coefficients[order]),
                        order % 4 == 3 || order + 1 == lengths[row] ? "\n" : " ");
        }
        numf_free(target);
        numf_clear(coefficients, grid_terms);
        numf_clear(square, grid_terms);
        numf_clear(slopes, grid_terms);
    }
    printf("};\n");
    if (pairs) {
        printf("/** @brief Canonical centre values with independent320-bit endpoint agreement at106 bits. */\n");
        printf("typedef struct {\n");
        printf("    uint64_t words[2]; /**< Canonical positive significand, least significant first. */\n");
        printf("    int64_t scale; /**< Exact binary scale of the canonical significand. */\n");
        printf("    size_t bits; /**< Canonical significant-bit count, zero only at the origin. */\n");
        printf("} inverse_grid_centre_t;\n");
        printf("/** @brief Immutable checked106-bit constant terms for every dyadic grid centre. */\n");
        printf("static const inverse_grid_centre_t inverse_grid_pair_centres[15] = {\n");
        for (unsigned row = 0; row < grid_rows; ++row)
            printf("    {{UINT64_C(0x%016lx), UINT64_C(0x%016lx)}, %lld, %zu},\n",
                   centre_words[row][0], centre_words[row][1], (long long)centre_scale[row], centre_bits[row]);
        printf("};\n");
        return ferror(stdout) ? 1 : 0;
    }
    printf("/** @brief Native prefixes of1/n! for a separately bounded reduced exponential. */\n");
    printf("static const long double inverse_exponential_coefficients[24] = {\n");
    numf_t *coefficient = numf_small(1, grid_precision);
    require(coefficient != NULL);
    for (unsigned order = 0; order < 24; ++order) {
        if (order)
            require(numf_replace(&coefficient, numf_with_long(coefficient, order, NUMF_DIVIDE, grid_precision)));
        printf("    %LaL,%s", prefix(coefficient), order % 4 == 3 ? "\n" : " ");
    }
    numf_free(coefficient);
    printf("};\n");
    return ferror(stdout) ? 1 : 0;
}
