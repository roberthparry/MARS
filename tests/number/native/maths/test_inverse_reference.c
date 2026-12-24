/**
 * @file test_inverse_reference.c
 * @brief Validate timed reciprocal and inverse reference compositions before comparing their performance.
 *
 * Independent high-precision reference agreement determines each fixture's guard budget. Public Number2
 * outputs must reproduce that answer, including principal continuations and signed zeros. Repeated owned
 * and reusable calls exercise reference lifetime and input preservation outside benchmark intervals.
 * Precision sweeps and branch-side constructions require executable C fixtures; no memory tool is used.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_BENCH_REFERENCE_INTERNAL_ACCESS
#include "bench_inverse_reference.h"

static size_t assertions;

static number2_t (*const functions[BENCH_INVERSE_COUNT])(number2_t) = {
    [BENCH_INVERSE_ASEC]    = num2_asec,
    [BENCH_INVERSE_ACOSEC]  = num2_acosec,
    [BENCH_INVERSE_ACOT]    = num2_acot,
    [BENCH_INVERSE_ASECH]   = num2_asech,
    [BENCH_INVERSE_ACOSECH] = num2_acosech,
    [BENCH_INVERSE_ACOTH]   = num2_acoth,
    [BENCH_INVERSE_SEC]     = num2_sec,
    [BENCH_INVERSE_COSEC]   = num2_cosec,
    [BENCH_INVERSE_COT]     = num2_cot,
    [BENCH_INVERSE_SECH]    = num2_sech,
    [BENCH_INVERSE_COSECH]  = num2_cosech,
    [BENCH_INVERSE_COTH]    = num2_coth,
};

static void check(bench_inverse_kind_t kind, size_t precision, double r, double i, bool complex_input)
{
    if (num2_set_default_prec_bits(precision))
        abort();
    bench_inverse_t *reference = bench_inverse_new(kind, precision, r, i, complex_input);
    number2_t input = complex_input ? num2_create_from_cdouble(__builtin_complex(r, i)) :
                                      num2_create_from_double(r);
    number2_t answer = functions[kind](input);
    bool ok = !reference && !num2_is_valid(answer);
    if (reference && num2_is_valid(answer)) {
        number2_t real = num2_real_part(answer), imaginary = num2_imag_part(answer);
        char *a = num2_to_c_string(real), *b = num2_to_c_string(imaginary);
        ok = a && b;
        for (unsigned attempt = 0; ok && attempt < 3; ++attempt) {
            bench_inverse_run(reference, true);
            bench_inverse_run(reference, false);
            ok = bench_inverse_matches(reference, a, b);
        }
        free(a);
        free(b);
        num2_destroy(&real);
        num2_destroy(&imaginary);
    }
    ++assertions;
    if (!ok) {
        fprintf(stderr, "FAIL inverse reference: operation=%u precision=%zu input=(%a,%a) complex=%d\n",
                kind, precision, r, i, complex_input);
        exit(1);
    }
    bench_inverse_free(reference);
    num2_destroy(&input);
    num2_destroy(&answer);
}

int main(int argc, char **argv)
{
    const size_t precisions[] = {16, 53, 106, 256, 512, 1024};
    const double inputs[][2] = {{.125, .25}, {.375, -.75}, {.8125, .015625},
                                {.3141592653589793, -.2718281828459045},
                                {1.25, 0}, {1.375, -0.0}, {1.8125, 0},
                                {-1.25, 0}, {-1.375, -0.0}, {-.375, .75},
                                {-.8125, -.5}, {0, .5}, {-0.0, -.5},
                                {0, 2}, {-0.0, -2}};
    for (unsigned kind = BENCH_INVERSE_ASEC; kind < BENCH_INVERSE_COUNT; ++kind) {
        if (argc > 1 && kind != (unsigned)strtoul(argv[1], NULL, 10))
            continue;
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            size_t precision = precisions[p];
            if (argc > 2 && precision != strtoul(argv[2], NULL, 10))
                continue;
            for (size_t input = 0; input < sizeof(inputs) / sizeof(*inputs); ++input) {
                check(kind, precision, inputs[input][0], inputs[input][1], true);
                if (inputs[input][0] != 0)
                    check(kind, precision, inputs[input][0], 0, false);
            }
        }
    }
    printf("PASS timed inverse reference compositions: %zu assertions\n", assertions);
    return 0;
}
