/**
 * @file test_paired.c
 * @brief Independent paired circular/hyperbolic function accuracy and output-lifetime checks.
 *
 * Public owning pairs are compared with independently rounded MPFR/MPC answers over signed axes,
 * reduced and unreduced arguments, tiny dyadics and stored precision boundaries. Exact fractions use
 * two wider reference budgets. Transactional validation keeps both destinations unchanged on failure.
 * Generated reference fixtures remain ordinary tests and require no memory-analysis tools.
 * Dense prefix boundaries cover every leading dyadic seed and the small-window selection thresholds.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

typedef int (*pair_function_t)(number2_t, number2_t *, number2_t *);

static pair_function_t const functions[] = {num2_sincos, num2_sinhcosh};
static size_t assertions;
static const char *context;

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Paired function failure: %s assertion=%zu errno=%d\n", context, assertions, errno);
        exit(1);
    }
}

static void equal(number2_t value, mpfr_srcptr expected, size_t precision)
{
    require(num2_is_valid(value) && num2_is_real(value));
    require(num2_get_prec_bits(value) == precision);
    char *text = num2_to_c_string(value);
    require(text != NULL);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    require(!mpfr_set_str(actual, text, 10, MPFR_RNDN));
    if (!mpfr_equal_p(actual, expected) || mpfr_signbit(actual) != mpfr_signbit(expected)) {
        fprintf(stderr, "actual=%s expected=", text);
        mpfr_out_str(stderr, 10, 0, expected, MPFR_RNDN);
        fputc('\n', stderr);
        require(false);
    }
    require(true);
    free(text);
    mpfr_clear(actual);
}

static void real_pairs(void)
{
    const size_t precisions[] = {1, 2, 3, 16, 53, 80, 106, 128, 256, 1024, 4096, 6656, 8192, 16384};
    const double inputs[] = {0.0, -0.0, 0x1p-1022, -0x1p-500, .125, -.125, .3141592653589793,
                                -.2718281828459045, .8125, 1, -1, 2, -2, 10, 128};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    char label[128];
    for (unsigned family = 0; family < 2; ++family) {
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            size_t precision = precisions[p];
            require(!num2_set_default_prec_bits(precision));
            mpfr_t source, sine, cosine;
            mpfr_inits2(precision, source, sine, cosine, (mpfr_ptr)0);
            for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
                if (precision > 1024 && i % 3)
                    continue;
                snprintf(label, sizeof(label), "real family=%u precision=%zu input=%a", family, precision, inputs[i]);
                context = label;
                int mode = modes[(p + i) % 4];
                require(!fesetround(mode));
                number2_t value = num2_create_from_double(inputs[i]), outputs[2] = {0};
                mpfr_set_d(source, inputs[i], MPFR_RNDN);
                if (family)
                    mpfr_sinh_cosh(sine, cosine, source, MPFR_RNDN);
                else
                    mpfr_sin_cos(sine, cosine, source, MPFR_RNDN);
                require(!functions[family](value, outputs, outputs + 1));
                require(fegetround() == mode);
                num2_destroy(&value);
                equal(outputs[0], sine, precision);
                equal(outputs[1], cosine, precision);
                num2_destroy(outputs);
                num2_destroy(outputs + 1);
            }
            mpfr_clears(source, sine, cosine, (mpfr_ptr)0);
        }
    }
    require(!fesetround(saved));
}

static void complex_pairs(void)
{
    const size_t precisions[] = {3, 16, 53, 106, 128, 256, 1024, 4096, 6656, 8192, 16384};
    const double inputs[][2] = {{.3141592653589793, -.2718281828459045}, {0, 0}, {-0.0, -0.0},
                                  {.125, 0}, {-.125, -0.0}, {0, .5}, {-0.0, -.5}, {2, -3}, {-.5, .25}};
    char label[128];
    for (unsigned family = 0; family < 2; ++family) {
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            size_t precision = precisions[p];
            require(!num2_set_default_prec_bits(precision));
            mpc_t source, sine, cosine;
            mpc_init2(source, precision);
            mpc_init2(sine, precision);
            mpc_init2(cosine, precision);
            for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
                if (precision > 1024 && i % 4)
                    continue;
                snprintf(label, sizeof(label), "complex family=%u precision=%zu fixture=%zu", family, precision, i);
                context = label;
                number2_t value = num2_create_from_cdouble(__builtin_complex(inputs[i][0], inputs[i][1]));
                number2_t outputs[2] = {0};
                mpc_set_d_d(source, inputs[i][0], inputs[i][1], MPC_RNDNN);
                if (family) {
                    mpc_sinh(sine, source, MPC_RNDNN);
                    mpc_cosh(cosine, source, MPC_RNDNN);
                } else
                    mpc_sin_cos(sine, cosine, source, MPC_RNDNN, MPC_RNDNN);
                require(!functions[family](value, outputs, outputs + 1));
                num2_destroy(&value);
                for (unsigned component = 0; component < 2; ++component) {
                    number2_t r = num2_real_part(outputs[component]), im = num2_imag_part(outputs[component]);
                    mpc_srcptr expected = component ? cosine : sine;
                    equal(r, mpc_realref(expected), precision);
                    equal(im, mpc_imagref(expected), precision);
                    num2_destroy(&r);
                    num2_destroy(&im);
                    num2_destroy(outputs + component);
                }
            }
            mpc_clear(source);
            mpc_clear(sine);
            mpc_clear(cosine);
        }
    }
}

static void rational_pairs(void)
{
    const size_t precisions[] = {3, 53, 106, 256, 1024};
    for (unsigned family = 0; family < 2; ++family) {
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            size_t precision = precisions[p];
            require(!num2_set_default_prec_bits(precision));
            mpfr_t source, first[2], second[2];
            mpfr_init2(source, precision + 256);
            for (unsigned i = 0; i < 2; ++i) {
                mpfr_init2(first[i], precision);
                mpfr_init2(second[i], precision);
            }
            for (long numerator = -13; numerator <= 13; ++numerator) {
                context = "exact fraction input is retained throughout paired refinement";
                for (unsigned pass = 0; pass < 2; ++pass) {
                    mpfr_ptr a = pass ? second[0] : first[0], b = pass ? second[1] : first[1];
                    mpfr_set_prec(source, precision + 256 + pass * 64);
                    mpfr_set_si(source, numerator, MPFR_RNDN);
                    mpfr_div_ui(source, source, 7, MPFR_RNDN);
                    if (family)
                        mpfr_sinh_cosh(a, b, source, MPFR_RNDN);
                    else
                        mpfr_sin_cos(a, b, source, MPFR_RNDN);
                }
                number2_t value = num2_create_from_frac(numerator, 7), outputs[2] = {0};
                require(!functions[family](value, outputs, outputs + 1));
                for (unsigned i = 0; i < 2; ++i) {
                    require(mpfr_equal_p(first[i], second[i]));
                    equal(outputs[i], first[i], precision);
                    num2_destroy(outputs + i);
                }
                num2_destroy(&value);
            }
            mpfr_clear(source);
            for (unsigned i = 0; i < 2; ++i) {
                mpfr_clear(first[i]);
                mpfr_clear(second[i]);
            }
        }
    }
}

/* Exact two-component inputs cover both ends of the short-significand tree policy and the
 * longer-significand fallback; an independent wide MPFR sum supplies the same exact dyadic. */
static void dyadic_pairs(void)
{
    const size_t precisions[] = {511, 512, 513, 960, 1024, 2048, 4096, 8192, 16384};
    qfloat_t inputs[72] = {{.5, 0x1p-128}, {-.5, -0x1p-129}, {.8125, -0x1p-80},
                                 {.3141592653589793, 0x1p-110}, {.125, 0x1p-200},
                                 {0x1p-16, -0x1p-144}, {0x1p-17, 0x1p-145},
                                 {.9999999999999999, 0x1p-107}};
    uint64_t random = UINT64_C(0x6ca7a65fc189d320);
    for (size_t i = 8; i < sizeof(inputs) / sizeof(*inputs); ++i) {
        random = random * UINT64_C(6364136223846793005) + 1;
        double high = (double)((random >> 12) | (UINT64_C(1) << 51)) * 0x1p-53;
        double low = (double)((random & UINT64_C(0x1ffffff)) + 1) * 0x1p-128;
        inputs[i] = (qfloat_t){random & 1 ? -high : high, random & 2 ? -low : low};
    }
    char label[128];
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num2_set_default_prec_bits(precision));
        mpfr_t source, low, sine, cosine;
        mpfr_inits2(precision, source, low, sine, cosine, (mpfr_ptr)0);
        for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
            for (unsigned family = 0; family < 2; ++family) {
                snprintf(label, sizeof(label), "dyadic family=%u precision=%zu fixture=%zu", family, precision, i);
                context = label;
                mpfr_set_d(source, inputs[i].hi, MPFR_RNDN);
                mpfr_set_d(low, inputs[i].lo, MPFR_RNDN);
                require(!mpfr_add(source, source, low, MPFR_RNDN));
                if (family)
                    mpfr_sinh_cosh(sine, cosine, source, MPFR_RNDN);
                else
                    mpfr_sin_cos(sine, cosine, source, MPFR_RNDN);
                number2_t value = num2_create_from_qfloat(inputs[i]), outputs[2] = {0};
                require(num2_is_valid(value) && !functions[family](value, outputs, outputs + 1));
                num2_destroy(&value);
                equal(outputs[0], sine, precision);
                equal(outputs[1], cosine, precision);
                num2_destroy(outputs);
                num2_destroy(outputs + 1);
            }
        }
        mpfr_clears(source, low, sine, cosine, (mpfr_ptr)0);
    }
}

/* Full-width dyadics exercise every extraction window and the wide-seed scratch path.
 * Exact integers/fractions and a separately captured floating value share an independent
 * integer-import reference, rather than a decimal conversion of the candidate result. */
static void dense_pairs(void)
{
    const size_t precisions[] = {512, 1024, 2048, 4096, 8192, 16384};
    uint64_t words[256], random = UINT64_C(0x8a30102e5934c7fd);
    unsigned char bytes[2048];
    mpz_t integer;
    mpz_init(integer);
    char label[128];
    context = "full-width dyadic paired inputs";
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p], count = precision / 64, byte_count = count * 8;
        require(!num2_set_default_prec_bits(precision));
        mpfr_t source, sine, cosine;
        mpfr_inits2(precision, source, sine, cosine, (mpfr_ptr)0);
        number2_t denominators[3] = {0}, one = num2_create_from_double(1.0);
        const unsigned shifts[] = {0, 4, 8};
        for (unsigned i = 0; i < 3; ++i)
            denominators[i] = num2_shl(NUM2_ONE, (long)(precision - shifts[i]));
        for (unsigned fixture = 0; fixture < 16; ++fixture) {
            unsigned pattern = fixture % 8, interval = fixture < 8 ? 0 : fixture < 12 ? 1 : 2;
            for (size_t i = 0; i < count; ++i) {
                random = random * UINT64_C(6364136223846793005) + 1;
                words[i] = pattern == 7 ? UINT64_MAX : random;
            }
            if (pattern != 7) {
                if (pattern % 3 == 0)
                    words[count - 1] = (words[count - 1] >> 1) | (UINT64_C(1) << 62);
                else if (pattern % 3 == 1)
                    words[count - 1] |= UINT64_C(1) << 63;
                else
                    words[count - 1] = (words[count - 1] >> 16) | (UINT64_C(1) << 47);
            }
            words[0] |= 1;
            for (size_t i = 0; i < count; ++i)
                for (unsigned j = 0; j < 8; ++j)
                    bytes[byte_count - 1 - (8 * i + j)] = words[i] >> (8 * j);
            mpz_import(integer, count, -1, sizeof(uint64_t), 0, 0, words);
            if (fixture & 1)
                mpz_neg(integer, integer);
            require(!mpfr_set_z(source, integer, MPFR_RNDN));
            require(!mpfr_div_2ui(source, source, precision - shifts[interval], MPFR_RNDN));
            number2_t numerator = num2_create_from_bytes(bytes, byte_count, fixture & 1);
            number2_t values[2] = {0};
            values[0] = num2_div(numerator, denominators[interval]);
            values[1] = num2_mul(values[0], one);
            require(num2_is_valid(values[0]) && num2_is_valid(values[1]) &&
                    num2_get_prec_bits(values[0]) == 0 && num2_get_prec_bits(values[1]) == precision);
            num2_destroy(&numerator);
            for (unsigned family = 0; family < 2; ++family) {
                if (family)
                    mpfr_sinh_cosh(sine, cosine, source, MPFR_RNDN);
                else
                    mpfr_sin_cos(sine, cosine, source, MPFR_RNDN);
                for (unsigned kind = 0; kind < 2; ++kind) {
                    snprintf(label, sizeof(label), "dense family=%u p=%zu fixture=%u kind=%u",
                             family, precision, fixture, kind);
                    context = label;
                    number2_t outputs[2] = {0};
                    require(!functions[family](values[kind], outputs, outputs + 1));
                    equal(outputs[0], sine, precision);
                    equal(outputs[1], cosine, precision);
                    num2_destroy(outputs);
                    num2_destroy(outputs + 1);
                }
            }
            num2_destroy(values);
            num2_destroy(values + 1);
        }
        for (unsigned i = 0; i < 3; ++i)
            num2_destroy(denominators + i);
        num2_destroy(&one);
        mpfr_clears(source, sine, cosine, (mpfr_ptr)0);
    }
    mpz_clear(integer);
}

static void validation(void)
{
    context = "invalid paired destinations preserve both prior values";
    number2_t invalid = {0}, input = num2_create_from_long(1), destination = num2_create_from_long(7);
    long stored;
    for (unsigned family = 0; family < 2; ++family) {
        require(functions[family](input, &destination, &destination) == -1 && errno == EINVAL);
        require(num2_to_long(destination, &stored) && stored == 7);
        require(functions[family](input, NULL, &destination) == -1 && errno == EINVAL);
        require(functions[family](invalid, &invalid, &destination) == -1 && errno == EINVAL);
        require(!num2_is_valid(invalid) && num2_to_long(destination, &stored) && stored == 7);
    }
    num2_destroy(&input);
    num2_destroy(&destination);
}

/* Floor roots have an independent exact integer oracle, including the scratch-allocation boundary. */
static void grid_roots(void)
{
    const size_t widths[] = {0, 1, 2, 3, 16, 17, 18, 31, 32, 64, 127, 128, 129, 256, 257};
    uint64_t words[257], root[129], expected[129], random = UINT64_C(0x7d25d160b5b0eacd);
    mpz_t input, reference;
    mpz_inits(input, reference, NULL);
    context = "arbitrary-width fixed-grid floor root agrees with exact integer reference";
    for (size_t w = 0; w < sizeof(widths) / sizeof(*widths); ++w) {
        size_t count = widths[w];
        for (unsigned fixture = 0; fixture < 32; ++fixture) {
            for (size_t i = 0; i < count; ++i) {
                random = random * UINT64_C(6364136223846793005) + 1;
                words[i] = random;
            }
            if (count)
                words[count - 1] = fixture & 1 ? UINT64_C(1) << fixture : words[count - 1] | (UINT64_C(1) << 63);
            mpz_import(input, count, -1, sizeof(uint64_t), 0, 0, words);
            mpz_sqrt(reference, input);
            size_t expected_count = 0;
            mpz_export(expected, &expected_count, -1, sizeof(uint64_t), 0, 0, reference);
            number2_integer_view_t view = {.words = count ? words : NULL, .count = count};
            size_t used = num2_integer_sqrt_floor_words(count ? root : NULL, &view);
            require(used == expected_count);
            require(!used || !memcmp(root, expected, used * sizeof(uint64_t)));
        }
    }
    number2_integer_view_t invalid = {.words = words, .count = 1};
    words[0] = 0;
    root[0] = 17;
    require(num2_integer_sqrt_floor_words(root, &invalid) == SIZE_MAX && errno == EINVAL && root[0] == 17);
    mpz_clears(input, reference, NULL);
}

/* Scaled short arguments exercise reconstruction, near-zero circular components and source signs. */
static void scaled_pairs(void)
{
    const size_t precisions[] = {512, 1024, 4096, 6656, 8192, 16384};
    const double inputs[] = {1, -1, 2, -2, 3, 10, -10, 127, -128, 255.5,
                                0x1.921fb54442d18p+0, 0x1.921fb54442d17p+0, 0x1.921fb54442d19p+0,
                                0x1.921fb54442d18p+1, 0x1.921fb54442d17p+1, 0x1.921fb54442d19p+1,
                                0x1.2d97c7f3321d2p+2, 0x1.2d97c7f3321d1p+2, 0x1.2d97c7f3321d3p+2};
    char label[160];
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num2_set_default_prec_bits(precision));
        mpfr_t input, sine, cosine;
        mpfr_inits2(precision, input, sine, cosine, (mpfr_ptr)0);
        for (unsigned family = 0; family < 2; ++family) {
            for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
                snprintf(label, sizeof(label), "scaled family=%u precision=%zu input=%a", family, precision, inputs[i]);
                context = label;
                number2_t source = num2_create_from_double(inputs[i]), outputs[2] = {0};
                mpfr_set_d(input, inputs[i], MPFR_RNDN);
                if (family)
                    mpfr_sinh_cosh(sine, cosine, input, MPFR_RNDN);
                else
                    mpfr_sin_cos(sine, cosine, input, MPFR_RNDN);
                require(!functions[family](source, outputs, outputs + 1));
                equal(outputs[0], sine, precision);
                equal(outputs[1], cosine, precision);
                num2_destroy(&source);
                num2_destroy(outputs);
                num2_destroy(outputs + 1);
            }
        }
        mpfr_clears(input, sine, cosine, (mpfr_ptr)0);
    }
}

typedef struct {
    number2_t source;
    mpfr_t expected[2];
    size_t precision;
    unsigned family;
} growth_case_t;

typedef struct {
    const growth_case_t *cases;
    number2_t outputs[20][2];
    unsigned order;
    bool succeeded;
} growth_worker_t;

/* Each thread owns its answers. Immutable source precision was fixed before any thread starts. */
static void *grow_pairs(void *context)
{
    growth_worker_t *worker = context;
    worker->succeeded = true;
    for (unsigned i = 0; i < 20; ++i) {
        unsigned index = (i * 7 + worker->order) % 20;
        const growth_case_t *fixture = worker->cases + index;
        if (functions[fixture->family](fixture->source, worker->outputs[index], worker->outputs[index] + 1)) {
            worker->succeeded = false;
            break;
        }
    }
    return NULL;
}

/* Different traversal orders exercise shared seed publication and growth without changing the
 * process-wide default precision concurrently. Earlier returned answers must remain independent. */
static void concurrent_growth(void)
{
    const size_t precisions[] = {2048, 4096, 8192, 16384, 6656};
    const long numerators[] = {17, 103};
    growth_case_t cases[20] = {0};
    growth_worker_t workers[4] = {0};
    pthread_t threads[4];
    size_t saved = num2_get_default_prec_bits();
    context = "paired immutable seeds survive concurrent precision growth";
    for (unsigned p = 0; p < 5; ++p) {
        size_t precision = precisions[p];
        require(!num2_set_default_prec_bits(precision));
        for (unsigned n = 0; n < 2; ++n) {
            for (unsigned family = 0; family < 2; ++family) {
                growth_case_t *fixture = cases + (p * 2 + n) * 2 + family;
                fixture->precision = precision;
                fixture->family = family;
                number2_t ratio = num2_create_from_frac(numerators[n], 43);
                number2_t one = num2_create_from_double(1);
                fixture->source = num2_mul(ratio, one);
                num2_destroy(&ratio);
                num2_destroy(&one);
                require(num2_is_valid(fixture->source));
                mpfr_t input;
                mpfr_init2(input, precision);
                mpfr_set_ui(input, (unsigned long)numerators[n], MPFR_RNDN);
                mpfr_div_ui(input, input, 43, MPFR_RNDN);
                mpfr_init2(fixture->expected[0], precision);
                mpfr_init2(fixture->expected[1], precision);
                if (family)
                    mpfr_sinh_cosh(fixture->expected[0], fixture->expected[1], input, MPFR_RNDN);
                else
                    mpfr_sin_cos(fixture->expected[0], fixture->expected[1], input, MPFR_RNDN);
                mpfr_clear(input);
            }
        }
    }
    require(!num2_set_default_prec_bits(saved));
    for (unsigned i = 0; i < 4; ++i) {
        workers[i].cases = cases;
        workers[i].order = i * 3;
        require(!pthread_create(threads + i, NULL, grow_pairs, workers + i));
    }
    for (unsigned i = 0; i < 4; ++i)
        require(!pthread_join(threads[i], NULL));
    for (unsigned i = 0; i < 4; ++i) {
        require(workers[i].succeeded);
        for (unsigned j = 0; j < 20; ++j) {
            for (unsigned component = 0; component < 2; ++component) {
                equal(workers[i].outputs[j][component], cases[j].expected[component], cases[j].precision);
                num2_destroy(workers[i].outputs[j] + component);
            }
        }
    }
    for (unsigned j = 0; j < 20; ++j) {
        num2_destroy(&cases[j].source);
        mpfr_clear(cases[j].expected[0]);
        mpfr_clear(cases[j].expected[1]);
    }
}

/* Each full-width source keeps its final bit. Empty inner nibbles and both sides of the
 * small-window crossover cannot be mistaken for a shorter or differently scaled input. */
static void prefix_boundaries(void)
{
    const size_t precisions[] = {2048, 4096};
    const int shifts[] = {-16, -4, -3, 0, 8};
    unsigned char bytes[512];
    mpz_t integer;
    mpz_init(integer);
    char label[128];
    for (unsigned p = 0; p < 2; ++p) {
        size_t precision = precisions[p], count = precision / 8;
        context = "dense prefix precision selection";
        require(!num2_set_default_prec_bits(precision));
        mpfr_t input, sine, cosine;
        mpfr_inits2(precision, input, sine, cosine, (mpfr_ptr)0);
        number2_t one = num2_create_from_double(1);
        for (unsigned shift = 0; shift < 5; ++shift) {
            for (unsigned prefix = 8; prefix < 16; ++prefix) {
                memset(bytes, prefix & 1 ? 0 : 0xff, count);
                bytes[0] = prefix << 4 | ((prefix * 3 + shift) & 15);
                bytes[1] = prefix & 1 ? 0 : 0xff;
                bytes[count - 1] |= 1;
                mpz_import(integer, count, 1, 1, 0, 0, bytes);
                if (prefix & 1)
                    mpz_neg(integer, integer);
                require(!mpfr_set_z(input, integer, MPFR_RNDN));
                require(!mpfr_mul_2si(input, input, shifts[shift] - (long)precision, MPFR_RNDN));
                number2_t exact = num2_create_from_bytes(bytes, count, prefix & 1);
                number2_t floating = num2_mul(exact, one);
                number2_t source = num2_ldexp(floating, shifts[shift] - (int)precision);
                num2_destroy(&exact);
                num2_destroy(&floating);
                for (unsigned family = 0; family < 2; ++family) {
                    snprintf(label, sizeof(label), "dense prefix=%u shift=%d p=%zu family=%u",
                             prefix, shifts[shift], precision, family);
                    context = label;
                    number2_t outputs[2] = {0};
                    if (family)
                        mpfr_sinh_cosh(sine, cosine, input, MPFR_RNDN);
                    else
                        mpfr_sin_cos(sine, cosine, input, MPFR_RNDN);
                    require(!functions[family](source, outputs, outputs + 1));
                    equal(outputs[0], sine, precision);
                    equal(outputs[1], cosine, precision);
                    num2_destroy(outputs);
                    num2_destroy(outputs + 1);
                }
                num2_destroy(&source);
            }
        }
        num2_destroy(&one);
        mpfr_clears(input, sine, cosine, (mpfr_ptr)0);
    }
    mpz_clear(integer);
}

/* Persisted small angles cover both sides of the wide work-series thresholds in every host mode. */
static void tiny_work_pairs(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    context = "read-only small-angle fixtures";
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK);
    require(sqlite3_prepare_v2(database, "SELECT id,precision,coefficient,shift FROM paired_small_case ORDER BY id",
                             -1, &rows, NULL) == SQLITE_OK);
    size_t saved = num2_get_default_prec_bits();
    int saved_mode = fegetround(), status;
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    char label[128];
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned id = (unsigned)sqlite3_column_int(rows, 0);
        size_t precision = (size_t)sqlite3_column_int64(rows, 1), working = precision + 80;
        long coefficient = (long)sqlite3_column_int64(rows, 2), shift = (long)sqlite3_column_int64(rows, 3);
        snprintf(label, sizeof(label), "small-angle fixture=%u p=%zu", id, precision);
        context = label;
        require(!num2_set_default_prec_bits(precision) && !fesetround(modes[id % 4]));
        mpfr_t input, sine, cosine;
        mpfr_inits2(precision, input, sine, cosine, (mpfr_ptr)0);
        mpfr_set_si(input, coefficient, MPFR_RNDN);
        mpfr_mul_2si(input, input, shift, MPFR_RNDN);
        mpfr_sin_cos(sine, cosine, input, MPFR_RNDN);
        number2_t integer = num2_create_from_long(coefficient);
        numf_t *source = numf_from_fraction(integer, NUM2_ONE, working), *s = NULL, *c = NULL;
        source = numf_scaled_take(source, shift, false);
        require(source && numf_sincos_work(source, working, &s, &c));
        number2_t a = num2_float_publish(numf_with_precision(s, precision));
        number2_t b = num2_float_publish(numf_with_precision(c, precision));
        equal(a, sine, precision); equal(b, cosine, precision);
        require(fegetround() == modes[id % 4] && num2_get_default_prec_bits() == precision);
        num2_destroy(&a); num2_destroy(&b); num2_destroy(&integer);
        numf_free(source); numf_free(s); numf_free(c);
        mpfr_clears(input, sine, cosine, (mpfr_ptr)0);
    }
    require(status == SQLITE_DONE);
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!fesetround(saved_mode) && !num2_set_default_prec_bits(saved));
}

/* Run ordinary generated-reference checks; an optional family selection supports failure isolation. */
int main(int argc, char **argv)
{
    int selected = argc > 1 ? atoi(argv[1]) : -1;
    if (selected < 0 || selected == 0)
        real_pairs();
    if (selected < 0 || selected == 1)
        complex_pairs();
    if (selected < 0 || selected == 2)
        rational_pairs();
    if (selected < 0 || selected == 3)
        validation();
    if (selected < 0 || selected == 4)
        dyadic_pairs();
    if (selected < 0 || selected == 5)
        grid_roots();
    if (selected < 0 || selected == 6)
        dense_pairs();
    if (selected < 0 || selected == 7)
        scaled_pairs();
    if (selected < 0 || selected == 8)
        concurrent_growth();
    if (selected < 0 || selected == 9)
        prefix_boundaries();
    if (selected < 0 || selected == 10)
        tiny_work_pairs();
    printf("PASS public paired functions: %zu assertions\n", assertions);
    return 0;
}
