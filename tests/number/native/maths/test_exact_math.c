/**
 * @file test_exact_math.c
 * @brief Independent exact-rational source checks near elementary-function domain boundaries.
 *
 * Exact neighbours of plus/minus one retain their full rational offsets before evaluation. MPFR
 * captures each dyadic exactly at a separately chosen wider budget, then rounds the elementary result
 * once to the requested precision. These stateful fixtures exercise the public numerical boundary,
 * source lifetime and all host rounding modes without any reference-engine implementation fallback.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

typedef struct {
    const char *name;
    number2_t (*candidate)(number2_t);
    int (*reference)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    long centre;
    long direction;
    bool reciprocal;
} operation_t;

static const operation_t operations[] = {
    {"log1p",           num2_log1p,   mpfr_log1p, -1,  1, false},
    {"acos",            num2_acos,    mpfr_acos,   1, -1, false},
    {"acosh",           num2_acosh,   mpfr_acosh,  1,  1, false},
    {"atanh positive",  num2_atanh,   mpfr_atanh,  1, -1, false},
    {"atanh negative",  num2_atanh,   mpfr_atanh, -1,  1, false},
    {"asin positive",   num2_asin,    mpfr_asin,   1, -1, false},
    {"asin negative",   num2_asin,    mpfr_asin,  -1,  1, false},
    {"asec positive",   num2_asec,    mpfr_acos,   1,  1, true},
    {"acosec positive", num2_acosec,  mpfr_asin,   1,  1, true},
    {"acosec negative", num2_acosec,  mpfr_asin,  -1, -1, true},
    {"asech",           num2_asech,   mpfr_acosh,  1, -1, true},
    {"acoth positive",  num2_acoth,   mpfr_atanh,  1,  1, true},
    {"acoth negative",  num2_acoth,   mpfr_atanh, -1, -1, true},
};

static size_t assertions;

static void require(bool condition, const char *description)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL exact mathematical source: %s errno=%d\n", description, errno);
        abort();
    }
}

static void neighbour(mpq_ptr input, long centre, long direction, unsigned offset_bits, bool odd)
{
    mpz_set_ui(mpq_denref(input), 1);
    mpz_mul_2exp(mpq_denref(input), mpq_denref(input), offset_bits);
    if (odd)
        mpz_add_ui(mpq_denref(input), mpq_denref(input), 3);
    mpz_mul_si(mpq_numref(input), mpq_denref(input), centre);
    if (direction > 0)
        mpz_add_ui(mpq_numref(input), mpq_numref(input), 1);
    else
        mpz_sub_ui(mpq_numref(input), mpq_numref(input), 1);
    mpq_canonicalize(input);
}

static void check(unsigned operation, size_t precision, unsigned offset_bits, bool odd)
{
    const operation_t *row = operations + operation;
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int rounding = fegetround();
    size_t defaults = num2_get_default_prec_bits();
    require(!num2_set_default_prec_bits(precision), "set result precision");
    mpq_t input, actual, expected;
    mpq_inits(input, actual, expected, (mpq_ptr)0);
    neighbour(input, row->centre, row->direction, offset_bits, odd);
    number2_t source = test_num2_from_q(input);
    require(num2_is_valid(source) && num2_is_exact(source), "construct exact rational neighbour");
    number2_t complex_source = num2_create_from_parts(source, NUM2_ZERO);
    require(num2_is_valid(complex_source), "construct the same rational as a complex real component");
    mpfr_t captured, reference, wider, confirmed;
    mpfr_init2(captured, offset_bits + precision + 128);
    mpfr_init2(wider, offset_bits + precision + 256);
    mpfr_init2(reference, precision);
    mpfr_init2(confirmed, precision);
    require(!mpfr_set_q(captured, input, MPFR_RNDN) || odd, "capture every dyadic bit or a wider rational prefix");
    mpfr_set_q(wider, input, MPFR_RNDN);
    if (row->reciprocal) {
        mpfr_ui_div(captured, 1, captured, MPFR_RNDN);
        mpfr_ui_div(wider, 1, wider, MPFR_RNDN);
    }
    row->reference(reference, captured, MPFR_RNDN);
    row->reference(confirmed, wider, MPFR_RNDN);
    require(mpfr_equal_p(reference, confirmed), "two independent reference budgets agree");
    require(mpfr_number_p(reference), "finite direct reference result");
    mpfr_get_q(expected, reference);
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        for (unsigned complex = 0; complex < 2; ++complex) {
            require(!fesetround(modes[mode]), "set host rounding");
            errno = 0;
            number2_t result = row->candidate(complex ? complex_source : source);
            number2_t real = num2_real_part(result), imaginary = num2_imag_part(result);
            bool equal = num2_is_valid(result) && num2_is_real(result) &&
                         num2_is_zero(imaginary) && test_num2_to_q(real, actual) && mpq_equal(actual, expected);
            if (!equal) {
                fprintf(stderr, "%s precision=%zu offset_bits=%u host_mode=%d complex=%u odd=%u\n",
                        row->name, precision, offset_bits, modes[mode], complex, odd);
                if (num2_is_valid(real) && test_num2_to_q(real, actual))
                    gmp_fprintf(stderr, "actual=%Qd\nexpected=%Qd\n", actual, expected);
            }
            require(equal, "correct result from the original exact source");
            require(num2_get_effective_prec_bits(result) == precision, "requested result precision");
            require(fegetround() == modes[mode], "preserve host rounding");
            num2_destroy(&real);
            num2_destroy(&imaginary);
            num2_destroy(&result);
        }
    }
    require(test_num2_to_q(source, actual) && mpq_equal(actual, input), "retain exact live source");
    num2_destroy(&source);
    num2_destroy(&complex_source);
    mpfr_clears(captured, reference, wider, confirmed, (mpfr_ptr)0);
    mpq_clears(input, actual, expected, (mpq_ptr)0);
    require(!num2_set_default_prec_bits(defaults), "restore precision");
    require(!fesetround(rounding), "restore host rounding");
}

typedef struct {
    const char *name;
    number2_t (*candidate)(number2_t);
    int (*reference)(mpc_ptr, mpc_srcptr, mpc_rnd_t);
    long centre, direction;
    bool imaginary, reciprocal;
} complex_operation_t;

/* MPC has no direct log1p entry. The reference budget captures the endpoint subtraction exactly. */
static int reference_log1p(mpc_ptr output, mpc_srcptr input, mpc_rnd_t rounding)
{
    mpc_t shifted;
    mpc_init2(shifted, mpfr_get_prec(mpc_realref(input)));
    mpc_add_ui(shifted, input, 1, MPC_RNDNN);
    int status = mpc_log(output, shifted, rounding);
    mpc_clear(shifted);
    return status;
}

static const complex_operation_t complex_operations[] = {
    {"acos above 1",     num2_acos,    mpc_acos,   1,  1, false, false},
    {"acos below -1",    num2_acos,    mpc_acos,  -1, -1, false, false},
    {"asin above 1",     num2_asin,    mpc_asin,   1,  1, false, false},
    {"asin below -1",    num2_asin,    mpc_asin,  -1, -1, false, false},
    {"acosh below 1",    num2_acosh,   mpc_acosh,  1, -1, false, false},
    {"acosh below -1",   num2_acosh,   mpc_acosh, -1, -1, false, false},
    {"atanh above 1",    num2_atanh,   mpc_atanh,  1,  1, false, false},
    {"atanh below -1",   num2_atanh,   mpc_atanh, -1, -1, false, false},
    {"log1p below -1",   num2_log1p,   reference_log1p, -1, -1, false, false},
    {"asinh below i",    num2_asinh,   mpc_asinh,  1, -1, true,  false},
    {"asinh above i",    num2_asinh,   mpc_asinh,  1,  1, true,  false},
    {"asinh below -i",   num2_asinh,   mpc_asinh, -1, -1, true,  false},
    {"atan below i",     num2_atan,    mpc_atan,   1, -1, true,  false},
    {"atan above i",     num2_atan,    mpc_atan,   1,  1, true,  false},
    {"atan below -i",    num2_atan,    mpc_atan,  -1, -1, true,  false},
    {"acosech below i",  num2_acosech, mpc_asinh,  1, -1, true,  true},
    {"acosech above i",  num2_acosech, mpc_asinh,  1,  1, true,  true},
    {"acosech below -i", num2_acosech, mpc_asinh, -1, -1, true,  true},
    {"acosech above -i", num2_acosech, mpc_asinh, -1,  1, true,  true},
};

static void complex_check(unsigned operation, size_t precision, unsigned offset_bits, bool odd, bool off_axis)
{
    const complex_operation_t *row = complex_operations + operation;
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int rounding = fegetround();
    size_t defaults = num2_get_default_prec_bits();
    require(!num2_set_default_prec_bits(precision), "set complex result precision");
    mpq_t input, orthogonal, expected[2], actual;
    mpq_inits(input, orthogonal, expected[0], expected[1], actual, (mpq_ptr)0);
    neighbour(input, row->centre, row->direction, offset_bits, odd);
    if (off_axis)
        neighbour(orthogonal, 0, row->direction, offset_bits, odd);
    number2_t scalar = test_num2_from_q(input);
    number2_t other = test_num2_from_q(orthogonal);
    number2_t source = row->imaginary ? num2_create_from_parts(other, scalar) :
                                       num2_create_from_parts(scalar, other);
    require(num2_is_valid(source) && num2_is_exact(source), "construct exact complex neighbour");
    mpc_t reference_input, reference, wider, confirmed;
    mpc_init2(reference_input, offset_bits + precision + 128);
    mpc_init2(wider, offset_bits + precision + 256);
    mpc_init2(reference, precision);
    mpc_init2(confirmed, precision);
    mpc_set_ui(reference_input, 0, MPC_RNDNN);
    mpc_set_ui(wider, 0, MPC_RNDNN);
    mpfr_ptr coordinate = row->imaginary ? mpc_imagref(reference_input) : mpc_realref(reference_input);
    require(!mpfr_set_q(coordinate, input, MPFR_RNDN) || odd, "capture complex source at wider precision");
    mpfr_set_q(row->imaginary ? mpc_imagref(wider) : mpc_realref(wider), input, MPFR_RNDN);
    mpfr_set_q(row->imaginary ? mpc_realref(reference_input) : mpc_imagref(reference_input), orthogonal, MPFR_RNDN);
    mpfr_set_q(row->imaginary ? mpc_realref(wider) : mpc_imagref(wider), orthogonal, MPFR_RNDN);
    if (row->reciprocal) {
        mpc_ui_div(reference_input, 1, reference_input, MPC_RNDNN);
        mpc_ui_div(wider, 1, wider, MPC_RNDNN);
    }
    row->reference(reference, reference_input, MPC_RNDNN);
    row->reference(confirmed, wider, MPC_RNDNN);
    require(mpfr_equal_p(mpc_realref(reference), mpc_realref(confirmed)) &&
            mpfr_equal_p(mpc_imagref(reference), mpc_imagref(confirmed)), "two complex reference budgets agree");
    require(mpfr_number_p(mpc_realref(reference)) && mpfr_number_p(mpc_imagref(reference)),
            "finite principal complex reference");
    mpfr_get_q(expected[0], mpc_realref(reference));
    mpfr_get_q(expected[1], mpc_imagref(reference));
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        for (unsigned form = 0; form < (row->imaginary || off_axis ? 1u : 2u); ++form) {
            require(!fesetround(modes[mode]), "set complex host rounding");
            number2_t result = row->candidate(form ? scalar : source);
            if (!num2_is_valid(result))
                fprintf(stderr, "%s precision=%zu offset_bits=%u form=%u odd=%u errno=%d\n",
                        row->name, precision, offset_bits, form, odd, errno);
            require(num2_is_valid(result), "principal result from exact source");
            number2_t components[2] = {num2_real_part(result), num2_imag_part(result)};
            for (unsigned component = 0; component < 2; ++component) {
                bool equal = test_num2_to_q(components[component], actual) && mpq_equal(actual, expected[component]);
                if (!equal) {
                    fprintf(stderr, "%s precision=%zu offset_bits=%u component=%u form=%u odd=%u\n",
                            row->name, precision, offset_bits, component, form, odd);
                    gmp_fprintf(stderr, "actual=%Qd\nexpected=%Qd\n", actual, expected[component]);
                }
                require(equal, "correct principal component from original exact source");
                num2_destroy(components + component);
            }
            require(fegetround() == modes[mode], "preserve complex host rounding");
            require(num2_get_effective_prec_bits(result) == precision, "complex result precision");
            num2_destroy(&result);
        }
    }
    num2_destroy(&source);
    num2_destroy(&scalar);
    num2_destroy(&other);
    mpc_clear(reference_input);
    mpc_clear(reference);
    mpc_clear(wider);
    mpc_clear(confirmed);
    mpq_clears(input, orthogonal, expected[0], expected[1], actual, (mpq_ptr)0);
    require(!num2_set_default_prec_bits(defaults), "restore complex precision");
    require(!fesetround(rounding), "restore complex host rounding");
}

static void complex_boundaries(int selected, size_t selected_precision, unsigned selected_offset)
{
    const size_t precisions[] = {1, 53, 256};
    const unsigned offsets[] = {128, 512, 4096};
    for (unsigned operation = 0; operation < sizeof(complex_operations) / sizeof(*complex_operations); ++operation) {
        if (selected >= 0 && operation != (unsigned)selected)
            continue;
        for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            if (selected_precision && precisions[p] != selected_precision)
                continue;
            for (unsigned k = 0; k < sizeof(offsets) / sizeof(*offsets); ++k) {
                if (!selected_offset || offsets[k] == selected_offset) {
                    for (unsigned odd = 0; odd < 2; ++odd) {
                        complex_check(operation, precisions[p], offsets[k], odd, false);
                        if (complex_operations[operation].candidate == num2_atan ||
                            complex_operations[operation].candidate == num2_atanh)
                            complex_check(operation, precisions[p], offsets[k], odd, true);
                    }
                }
            }
        }
    }
}

/* Optional operation/precision/offset arguments isolate a failing numerical fixture. */
int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "complex")) {
        complex_boundaries(argc > 2 ? atoi(argv[2]) : -1, argc > 3 ? strtoull(argv[3], NULL, 10) : 0,
                           argc > 4 ? (unsigned)strtoul(argv[4], NULL, 10) : 0);
        require(assertions != 0, "select at least one complex fixture");
        printf("PASS exact complex mathematical boundaries: %zu assertions\n", assertions);
        return 0;
    }
    const size_t precisions[] = {1, 2, 53, 106, 256};
    const unsigned offsets[] = {128, 512, 4096};
    int selected = argc > 1 ? atoi(argv[1]) : -1;
    size_t selected_precision = argc > 2 ? strtoull(argv[2], NULL, 10) : 0;
    unsigned selected_offset = argc > 3 ? (unsigned)strtoul(argv[3], NULL, 10) : 0;
    for (unsigned operation = 0; operation < sizeof(operations) / sizeof(*operations); ++operation) {
        if (selected >= 0 && operation != (unsigned)selected)
            continue;
        for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            if (selected_precision && precisions[p] != selected_precision)
                continue;
            for (unsigned k = 0; k < sizeof(offsets) / sizeof(*offsets); ++k) {
                if (!selected_offset || offsets[k] == selected_offset) {
                    for (unsigned odd = 0; odd < 2; ++odd)
                        check(operation, precisions[p], offsets[k], odd);
                }
            }
        }
    }
    if (selected < 0)
        complex_boundaries(-1, 0, 0);
    require(assertions != 0, "select at least one numerical fixture");
    printf("PASS exact mathematical source boundaries: %zu assertions\n", assertions);
    return 0;
}
