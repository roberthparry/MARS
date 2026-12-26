/**
 * @file test_numf.c
 * @brief Differential finite-binary rounding, qfloat boundaries and precision-policy ownership tests.
 *
 * Exact source words and independently rounded reference values cover halfway ties, carry propagation,
 * signed zero, changes in precision and extreme exponents. Guarded spans check the shared integer shift
 * contract. A narrow backend fixture exercises public per-value precision before arithmetic registration.
 * Independent exact products also check every word length in the bounded upper-product enclosure.
 * Constructed dense product midpoint neighbours cover both sides of the final rounding boundary.
 * Partial top words and unequal canonical lengths exercise product guard planning across word boundaries.
 * Rectangular Newton factors cover high-budget products, all host modes and exact midpoint neighbours.
 * Exact quotient exponents also cover unequal lengths, equal leading prefixes and power-of-two ratios.
 * Neighbouring quotient significands cover every65..120-bit budget, exact midpoint neighbours,
 * both signs, unchanged inputs and incoming hardware rounding controls.
 * Owning two-word quotients also vary both normalisation shifts and cancel common extreme exponents.
 * These are ordinary deterministic tests; no memory-tool runtime is required.
 */
#include <errno.h>
#include <fenv.h>
#include <float.h>
#include <gmp.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch.h"
#define MARS_NUMBER_SCOPE_INTERNAL_ACCESS
#include "number_scope.h"
#define MARS_NUMBER_FLOAT_INTERNAL_ACCESS
#include "number_float.h"
#define MARS_NUMBER_MATH_INTERNAL_ACCESS
#include "number_math.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMF_ARITHMETIC_INTERNAL_ACCESS
#include "numf_arithmetic.h"
#define MARS_NUMF_MATHS_INTERNAL_ACCESS
#include "numf_maths.h"

static size_t assertions;
static const char *context;

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "Finite floating failure: %s, assertion %zu, errno %d\n", context, assertions, errno);
        exit(1);
    }
}

static void owner_allocation_lifetimes(void)
{
    context = "independent aligned numerical allocations survive cache turnover and payload changes";
    static const size_t sizes[] = {1, 8, 9, 31, 48, 65, 127, 256, 513, 1024, 1025, 4096};
    enum { LIVE_COUNT = 4096 };
    unsigned char *owners[LIVE_COUNT];
    for (unsigned pass = 0; pass < 3; ++pass) {
        for (unsigned i = 0; i < LIVE_COUNT; ++i) {
            size_t bytes = sizes[(i + pass) % (sizeof sizes / sizeof *sizes)];
            owners[i] = num_owned_allocate(bytes);
            require(owners[i] && (uintptr_t)owners[i] % _Alignof(max_align_t) == 0);
            memset(owners[i], (unsigned char)(i + pass), bytes);
        }
        num_owned_release_idle_storage();
        for (unsigned i = 0; i < LIVE_COUNT; ++i) {
            size_t bytes = sizes[(i + pass) % (sizeof sizes / sizeof *sizes)];
            for (size_t j = 0; j < bytes; ++j) require(owners[i][j] == (unsigned char)(i + pass));
            /* Numerical metadata may shrink without changing the allocation's actual capacity. */
            memset(owners[i], 0, bytes < sizeof(size_t) ? bytes : sizeof(size_t));
            errno = E2BIG;
            num_owned_release(owners[i]);
            require(errno == E2BIG);
        }
    }
    errno = 0;
    require(!num_owned_allocate(SIZE_MAX) && errno == EOVERFLOW);
    errno = E2BIG;
    num_owned_release(NULL);
    require(errno == E2BIG);
}

static void half_power_extents(void)
{
    context = "half-integer powers retain valid final exponents when their exact intermediate would overflow";
    static const int64_t scales[] = {INT64_MAX / 5, -(INT64_MAX / 5), INT64_MAX / 8, -(INT64_MAX / 8)};
    uint64_t one = 1, seven = 7;
    for (unsigned i = 0; i < sizeof scales / sizeof *scales; ++i) {
        numf_t *source = numf_from_words(&one, 1, scales[i], false, 128);
        numf_t *exponent = numf_from_words(&seven, 1, -1, false, 128), *direct = source;
        require(source && exponent);
        int status = numf_power_bounded(source, exponent, 128, &direct);
        require(i < 2 ? status == 0 && direct == source : status == 1 && direct != source);
        __int128 scale = (__int128)scales[i] * 7;
        bool odd = scale % 2 != 0;
        __int128 half = scale / 2 - (scale < 0 && odd);
        numf_t *factor = odd ? numf_constant_work(NUMF_CONST_SQRT2, 128) : numf_small(1, 128);
        numf_t *expected_value = numf_scaled_take(factor, (int64_t)half, false);
        require(expected_value != NULL);
        if (status == 1) {
            require(!numf_order(direct, expected_value));
            numf_free(direct);
        }
        number_t base = num_float_publish(source), index = num_float_publish(exponent);
        number_t expected = num_float_publish(expected_value), actual = num_pow(base, index);
        require(num_is_valid(actual) && num_eq(actual, expected) && num_get_prec_bits(actual) == 128);
        num_destroy(&actual); num_destroy(&expected); num_destroy(&base); num_destroy(&index);
    }
}

static void equal(numf_t *value, mpfr_srcptr expected, size_t precision)
{
    require(value != NULL);
    numf_view_t view;
    require(numf_borrow(value, &view) && view.precision == precision && numf_precision(value) == precision);
    require(!view.count || (view.words[0] & 1));
    require(view.negative == (mpfr_signbit(expected) != 0));
    mpz_t integer;
    mpz_init(integer);
    mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    require(mpz_sizeinbase(integer, 2) <= precision || !view.count);
    if (view.negative)
        mpz_neg(integer, integer);
    mpfr_t actual;
    mpfr_init2(actual, precision);
    mpfr_set_z_2exp(actual, integer, view.scale, MPFR_RNDN);
    if (!view.count && view.negative)
        mpfr_set_zero(actual, -1);
    require(mpfr_equal_p(actual, expected));
    mpfr_clear(actual);
    mpz_clear(integer);
}

static void differential(void)
{
    context = "finite rounding, signs, precision and qfloat exponent boundaries";
    const size_t precisions[] = {1, 2, 3, 24, 53, 64, 96, 105, 106, 107, 128, 256, 1024, 4096};
    const int64_t scales[] = {-1000000000, -1075, -1074, -1000, -65, -1, 0, 1, 450, 1020, 1023, 10000};
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1277);
    mpz_t source;
    mpz_init(source);
    mpfr_t expected;
    mpfr_init2(expected, 2);
    for (unsigned trial = 0; trial < 320; ++trial) {
        size_t bits = trial < 16 ? trial : (trial * 337) % 8193;
        mpz_urandomb(source, random, bits);
        if (bits)
            mpz_setbit(source, bits - 1);
        if (trial % 7 == 0 && bits)
            mpz_sub_ui(source, source, 1);
        uint64_t words[130] = {0}, unchanged[130];
        size_t count;
        mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, source);
        memcpy(unchanged, words, sizeof(words));
        for (size_t j = 0; j < sizeof(precisions) / sizeof(*precisions); ++j) {
            size_t precision = precisions[j];
            int64_t scale = scales[(trial + j) % (sizeof(scales) / sizeof(*scales))];
            bool negative = ((trial + j) & 1) != 0;
            mpfr_set_prec(expected, precision);
            mpfr_set_z_2exp(expected, source, scale, MPFR_RNDN);
            if (negative)
                mpfr_neg(expected, expected, MPFR_RNDN);
            numf_t *value = numf_from_words(words, count, scale, negative, precision);
            equal(value, expected, precision);
            if (count <= 2) {
                unsigned __int128 pair = count ? words[0] : 0;
                if (count == 2)
                    pair |= (unsigned __int128)words[1] << 64;
                numf_t *exact = numf_round_exact_pair(pair, scale, negative, precision);
                equal(exact, expected, precision);
                numf_free(exact);
            }
            require(!memcmp(words, unchanged, sizeof(words)));
            size_t new_precision = precisions[(j + 5) % (sizeof(precisions) / sizeof(*precisions))];
            numf_t *changed = numf_with_precision(value, new_precision);
            mpfr_prec_round(expected, new_precision, MPFR_RNDN);
            equal(changed, expected, new_precision);
            numf_free(changed);
            numf_free(value);
        }
    }
    context = "wide rounding carries and canonical low bits across word boundaries";
    const size_t wide_precisions[] = {129, 191, 192, 193, 255, 256, 257, 511, 512, 1024, 4096};
    for (size_t j = 0; j < sizeof(wide_precisions) / sizeof(*wide_precisions); ++j) {
        size_t precision = wide_precisions[j];
        mpfr_set_prec(expected, precision);
        for (unsigned trailing = 0; trailing < 194; ++trailing) {
            /* Both an all-ones carry to a new high word and a carry ending inside a word must
             * canonicalise correctly. The halfway and adjacent source values choose both sides. */
            for (unsigned pattern = 0; pattern < 4; ++pattern) {
                mpz_set_ui(source, 1);
                mpz_mul_2exp(source, source, precision);
                mpz_sub_ui(source, source, pattern < 2 ? 1 : 3);
                mpz_mul_2exp(source, source, trailing + 1);
                mpz_add_ui(source, source, pattern & 1 ? 3 : 1);
                uint64_t words[70] = {0}, unchanged[70];
                size_t count;
                mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, source);
                memcpy(unchanged, words, sizeof(words));
                mpfr_set_z_2exp(expected, source, -5000, MPFR_RNDN);
                numf_t *value = numf_from_words(words, count, -5000, false, precision);
                equal(value, expected, precision);
                require(!memcmp(words, unchanged, sizeof(words)));
                numf_free(value);
            }
        }
    }
    mpfr_clear(expected);
    mpz_clear(source);
    gmp_randclear(random);
}

/* Storage packing must preserve both the full precision budget and the external digit span. */
/* Ordinary dispatch metadata must neither materialise named identities nor mutate failure outputs. */
static void ordinary_metadata(void)
{
    context = "positive ordinary precision queries retain bounds, ownership and errno";
    const int64_t scales[] = {-10000, -1, 0, 8, 9, 10000};
    uint64_t one = 1;
    for (size_t i = 0; i < sizeof(scales) / sizeof(*scales); ++i) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            for (unsigned nonzero = 0; nonzero < 2; ++nonzero) {
                numf_t *value = numf_from_words(&one, nonzero, scales[i], negative != 0, 128);
                require(value != NULL);
                size_t precision = 12345;
                errno = E2BIG;
                bool result = numf_positive_ordinary_precision(value, 9, &precision);
                bool expected = !negative && nonzero && scales[i] + 1 <= 9;
                require(result == expected && precision == (expected ? 128 : 12345) && errno == E2BIG);
                require(!numf_positive_ordinary_precision(value, 9, NULL) && errno == E2BIG);
                numf_free(value);
            }
        }
    }
    number_t named[] = {NUM_PI, num_const_prec(NUM_PI, 128)};
    for (unsigned i = 0; i < 2; ++i) {
        require(num_is_valid(named[i]) && num_backend_of(named + i)->kind == NUMBER_FLOAT);
        size_t precision = 12345;
        errno = E2BIG;
        require(!numf_positive_ordinary_precision(num_payload(named + i), 9, &precision) &&
                precision == 12345 && errno == E2BIG);
        num_destroy(named + i);
    }
    size_t precision = 12345;
    errno = E2BIG;
    require(!numf_positive_ordinary_precision(NULL, 9, &precision) && precision == 12345 && errno == E2BIG);
}

static void metadata_boundaries(void)
{
    context = "full precision metadata and compact/extended word-span ownership";
    const uint64_t budgets[] = {UINT64_C(0xffffffff), UINT64_C(0x100000000),
                                UINT64_C(1) << 60, (uint64_t)INT64_MAX / 4};
    uint64_t one = 1;
    for (size_t i = 0; i < sizeof(budgets) / sizeof(*budgets); ++i) {
        if (budgets[i] > SIZE_MAX || !num_precision_valid((size_t)budgets[i]))
            continue;
        size_t p = (size_t)budgets[i];
        numf_t *value = numf_from_words(&one, 1, -1, false, p);
        numf_t *copy = numf_clone(value);
        numf_view_t view;
        require(value && copy && numf_precision(value) == p && numf_precision(copy) == p);
        require(numf_borrow(copy, &view) && view.precision == p && view.count == 1 &&
                view.words[0] == 1 && view.scale == -1);
        copy = numf_scaled_take(copy, 1, true);
        require(copy && numf_borrow(copy, &view) && view.precision == p && view.negative &&
                view.count == 1 && view.words[0] == 1 && view.scale == 0);
        numf_t *moved = numf_take_scaled(&copy, -1, true);
        require(!copy && moved && numf_borrow(moved, &view) && view.precision == p && !view.negative &&
                view.count == 1 && view.words[0] == 1 && view.scale == -1);
        numf_free(moved);
        numf_free(value);
    }
    numf_t *empty = NULL;
    require(!numf_take_scaled(&empty, 1, true) && !empty);
    numf_t *edge = numf_from_words(&one, 1, INT64_MAX, false, 106);
    require(edge != NULL);
    errno = 0;
    require(!numf_take_scaled(&edge, 1, false) && !edge && errno == EOVERFLOW);
    number_t named = num_pi();
    const numf_t *identity = num_payload(&named);
    numf_t *slot = (numf_t *)identity;
    numf_t *snapshot = numf_take_scaled(&slot, -1, false);
    require(!slot && snapshot && snapshot != identity && numf_is_immortal(identity) && !numf_is_immortal(snapshot));
    numf_free(snapshot);
    uint64_t words[8] = {1, UINT64_MAX, 7, 9, 11, UINT64_MAX, 13, UINT64_MAX};
    for (size_t count = 6; count <= 8; ++count) {
        numf_t *value = numf_from_words(words, count, -200, false, 512);
        numf_t *copy = numf_clone(value);
        size_t bytes = numf_embedded_size(value);
        void *storage = malloc(bytes);
        numf_t *embedded = numf_copy_embedded(value, storage, bytes);
        require(value && copy && storage && embedded);
        const numf_t *variants[] = {value, copy, embedded};
        for (size_t i = 0; i < sizeof(variants) / sizeof(*variants); ++i) {
            numf_view_t view;
            require(numf_borrow(variants[i], &view) && view.precision == 512 && view.count == count &&
                    view.scale == -200 && !view.negative && !memcmp(words, view.words, count * sizeof(*words)));
        }
        numf_free(embedded);
        free(storage);
        numf_free(copy);
        numf_free(value);
    }
    context = "embedded floating pairs preserve independent values, precision and transactional failure outputs";
    numf_t *real = numf_from_words(&one, 1, -1, false, 53);
    numf_t *imaginary = numf_from_words(&one, 1, INT64_MIN, true, 106);
    require(real && imaginary);
    numf_t *r_copy = real, *i_copy = imaginary;
    errno = 0;
    require(!numf_allocate_embedded_pair(SIZE_MAX, real, imaginary, &r_copy, &i_copy, NULL) && errno == EOVERFLOW);
    require(r_copy == real && i_copy == imaginary);
    errno = 0;
    require(!numf_allocate_embedded_pair(0, real, imaginary, &r_copy, &r_copy, NULL) && errno == EINVAL);
    require(r_copy == real && i_copy == imaginary);
    errno = 0;
    require(!numf_allocate_embedded_pair(0, NULL, imaginary, &r_copy, &i_copy, NULL) && errno == EINVAL);
    require(r_copy == real && i_copy == imaginary);
    void *parent = numf_allocate_embedded_pair(33, real, imaginary, &r_copy, &i_copy, NULL);
    require(parent && r_copy && i_copy && r_copy != real && i_copy != imaginary);
    memset(parent, 0x5a, 33);
    numf_free(real);
    numf_free(imaginary);
    numf_view_t r_view, i_view;
    require(numf_borrow(r_copy, &r_view) && r_view.precision == 53 && !r_view.negative &&
            r_view.count == 1 && r_view.words[0] == 1 && r_view.scale == -1);
    require(numf_borrow(i_copy, &i_view) && i_view.precision == 106 && i_view.negative &&
            i_view.count == 1 && i_view.words[0] == 1 && i_view.scale == INT64_MIN);
    numf_t *detached = numf_clone(i_copy);
    numf_free(r_copy);
    numf_free(i_copy);
    num_owned_release(parent);
    require(detached && numf_borrow(detached, &i_view) && i_view.precision == 106 &&
            i_view.negative && i_view.count == 1 && i_view.words[0] == 1 && i_view.scale == INT64_MIN);
    numf_free(detached);
}

static void boundaries(void)
{
    context = "halfway rounding, qfloat admission, signed zero and exponent overflow";
    const uint64_t values[] = {0, 1, 3, 5, 7, 9, 11, 15, 31, 63, UINT64_MAX};
    mpfr_t expected;
    mpfr_init2(expected, 2);
    for (size_t i = 0; i < sizeof(values) / sizeof(*values); ++i) {
        for (unsigned precision = 1; precision < 66; ++precision) {
            mpfr_set_prec(expected, precision);
            mpfr_set_uj(expected, values[i], MPFR_RNDN);
            numf_t *value = numf_from_words(values + i, 1, 0, false, precision);
            equal(value, expected, precision);
            numf_free(value);
        }
    }
    uint64_t one = 1;
    numf_view_t view;
    numf_t *value = numf_from_words(&one, 1, -1074, false, 106);
    require(value && numf_borrow(value, &view) && view.qfloat && view.scale == -1074);
    numf_free(value);
    value = numf_from_words(&one, 1, -1075, false, 106);
    require(value && numf_borrow(value, &view) && !view.qfloat && view.scale == -1075);
    numf_free(value);
    value = numf_from_words(&one, 1, 1023, false, 106);
    require(value && numf_borrow(value, &view) && !view.qfloat && view.scale == 1023);
    numf_free(value);
    value = numf_from_words(&one, 1, 0, false, 107);
    require(value && numf_borrow(value, &view) && view.qfloat && view.precision == 107);
    numf_free(value);
    uint64_t two = 2;
    errno = 0;
    require(!numf_from_words(&two, 1, INT64_MAX, false, 1) && errno == EOVERFLOW);
    require(!numf_from_words(&one, 1, 0, false, 0) && errno == EINVAL);
    require(!numf_from_words(NULL, 1, 0, false, 53) && errno == EINVAL);
    require(!numf_with_precision(NULL, 53) && errno == EINVAL);
    mpfr_clear(expected);
}

static void rounding_exponents(void)
{
    context = "canonical rounding checks both exponent limits after every binary-factor removal";
    for (unsigned removed = 0; removed <= 128; ++removed) {
        unsigned __int128 magnitude = removed == 128 ? ~(unsigned __int128)0 : (unsigned __int128)1 << removed;
        for (unsigned edge = 0; edge < 2; ++edge) {
            for (int offset = -1; offset <= 1; ++offset) {
                __int128 expected = (__int128)(edge ? INT64_MAX : INT64_MIN) + offset;
                __int128 source_scale = expected - removed;
                errno = 0;
                numf_t *value = numf_round_pair(magnitude, source_scale, false, 1, 0);
                bool representable = expected >= INT64_MIN && expected <= INT64_MAX;
                require((value != NULL) == representable);
                if (representable) {
                    numf_view_t view;
                    require(numf_borrow(value, &view) && view.count == 1 && view.words[0] == 1 &&
                            view.scale == (int64_t)expected);
                } else
                    require(errno == EOVERFLOW);
                numf_free(value);
                errno = 0;
                value = numf_round_exact_pair(magnitude, source_scale, false, 1);
                require((value != NULL) == representable);
                if (representable) {
                    numf_view_t exact;
                    require(numf_borrow(value, &exact) && exact.count == 1 && exact.words[0] == 1 &&
                            exact.scale == (int64_t)expected);
                } else
                    require(errno == EOVERFLOW);
                numf_free(value);
                if (removed < 128) {
                    errno = 0;
                    value = numf_capture_rounded_pair(magnitude, source_scale, false, 1);
                    require((value != NULL) == representable);
                    if (representable) {
                        numf_view_t canonical;
                        require(numf_borrow(value, &canonical) && canonical.count == 1 && canonical.words[0] == 1 &&
                                canonical.scale == (int64_t)expected);
                    } else
                        require(errno == EOVERFLOW);
                    numf_free(value);
                }
            }
        }
        for (int sign = -1; sign <= 1; sign += 2) {
            errno = 0;
            require(!numf_round_pair(magnitude, ((__int128)1 << 126) * sign, false, 1, 0) && errno == EOVERFLOW);
            errno = 0;
            require(!numf_round_exact_pair(magnitude, ((__int128)1 << 126) * sign, false, 1) && errno == EOVERFLOW);
        }
    }
    /* A completed wide quotient may carry to one at any word boundary. Its original scale can lie
     * outside int64_t even when removal of all those zero bits makes the final exponent representable. */
    for (unsigned removed = 128; removed <= 512; ++removed) {
        uint64_t words[9] = {0};
        words[removed / 64] = UINT64_C(1) << (removed % 64);
        for (unsigned edge = 0; edge < 2; ++edge) {
            for (int offset = -1; offset <= 1; ++offset) {
                __int128 expected = (__int128)(edge ? INT64_MAX : INT64_MIN) + offset;
                bool representable = expected >= INT64_MIN && expected <= INT64_MAX;
                errno = 0;
                numf_t *value = numf_capture_rounded_words(words, removed / 64 + 1, expected - removed,
                                                            false, 1);
                require((value != NULL) == representable);
                if (representable) {
                    numf_view_t view;
                    require(numf_borrow(value, &view) && view.count == 1 && view.words[0] == 1 &&
                            view.scale == (int64_t)expected && view.precision == 1);
                } else
                    require(errno == EOVERFLOW);
                numf_free(value);
            }
        }
        __int128 maximum = (__int128)(((unsigned __int128)1 << 127) - 1);
        errno = 0;
        require(!numf_capture_rounded_words(words, removed / 64 + 1, maximum, false, 1) && errno == EOVERFLOW);
    }
    for (int sign = -1; sign <= 1; sign += 2) {
        for (unsigned negative = 0; negative < 2; ++negative) {
            numf_t *zero = numf_capture_rounded_pair(0, ((__int128)1 << 126) * sign, negative, 1);
            numf_view_t view;
            require(zero && numf_borrow(zero, &view) && !view.count && !view.scale && view.negative == negative);
            numf_free(zero);
        }
    }
}

/* Unequal Newton factors retain a complete high product and a bounded triangular low corner. */
static void rectangular_products(void)
{
    const size_t counts[] = {32, 33, 48, 64, 65, 96, 128, 129, 256};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1954);
    mpz_t integers[2];
    mpz_inits(integers[0], integers[1], NULL);
    mpfr_t operands[2], expected;
    mpfr_inits2(64, operands[0], operands[1], expected, (mpfr_ptr)0);
    char label[160];
    for (size_t selection = 0; selection < sizeof(counts) / sizeof(*counts); ++selection) {
        size_t short_count = counts[selection];
        for (unsigned extent = 0; extent < 3; ++extent) {
            size_t long_count = 2 * short_count - 1 + extent;
            for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]));
                for (unsigned sample = 0; sample < 16; ++sample) {
                    size_t precision = sample < 8 ?
                        (long_count + 1) * 64 - sample % 31 - (2 * sample) % 31 -
                            (66u - (unsigned)__builtin_clzll(2 * short_count)) - sample :
                        (long_count - 1) * 64 - sample;
                    snprintf(label, sizeof(label), "rectangular product %zu/%zu, sample %u, mode %u",
                             long_count, short_count, sample, mode);
                    context = label;
                    numf_t *values[2];
                    for (unsigned part = 0; part < 2; ++part) {
                        size_t bits = (part ? short_count : long_count) * 64 - (sample * (part + 1)) % 31;
                        mpz_urandomb(integers[part], random, bits);
                        mpz_setbit(integers[part], bits - 1);
                        mpz_setbit(integers[part], 0);
                        uint64_t words[513];
                        size_t used;
                        mpz_export(words, &used, -1, sizeof(*words), 0, 0, integers[part]);
                        int64_t scale = 2 - (int64_t)bits;
                        bool negative = (sample & (1u << part)) != 0;
                        values[part] = numf_from_words(words, used, scale, negative, bits);
                        mpfr_set_prec(operands[part], bits);
                        mpfr_set_z_2exp(operands[part], integers[part], scale, MPFR_RNDN);
                        if (negative)
                            mpfr_neg(operands[part], operands[part], MPFR_RNDN);
                        equal(values[part], operands[part], bits);
                    }
                    mpfr_set_prec(expected, precision);
                    mpfr_mul(expected, operands[0], operands[1], MPFR_RNDN);
                    for (unsigned reverse = 0; reverse < 2; ++reverse) {
                        numf_t *answer = numf_binary(values[reverse], values[!reverse], NUMF_MULTIPLY, precision);
                        equal(answer, expected, precision);
                        numf_free(answer);
                    }
                    equal(values[0], operands[0], numf_precision(values[0]));
                    equal(values[1], operands[1], numf_precision(values[1]));
                    require(fegetround() == modes[mode]);
                    numf_free(values[0]);
                    numf_free(values[1]);
                }
            }
        }
    }
    require(!fesetround(saved_mode));
    mpfr_clears(operands[0], operands[1], expected, (mpfr_ptr)0);
    mpz_clears(integers[0], integers[1], NULL);
    gmp_randclear(random);
}

/* Odd multipliers have an inverse modulo2^d, permitting exact final-halfway neighbours. */
static void rectangular_midpoints(void)
{
    const size_t counts[] = {32, 65, 129};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    mpz_t left, right, modulus, inverse, tail;
    mpz_inits(left, right, modulus, inverse, tail, NULL);
    mpfr_t a, b, expected;
    mpfr_inits2(64, a, b, expected, (mpfr_ptr)0);
    context = "rectangular products at exact halfways and immediate exact neighbours";
    for (size_t selection = 0; selection < sizeof(counts) / sizeof(*counts); ++selection) {
        size_t short_bits = counts[selection] * 64;
        for (unsigned extent = 0; extent < 3; ++extent) {
            size_t long_bits = (2 * counts[selection] - 1 + extent) * 64;
            size_t precision = long_bits - 32, discarded = short_bits + 31;
            mpz_set_ui(right, 1);
            mpz_setbit(right, short_bits - 1);
            mpz_setbit(right, short_bits / 2);
            mpz_set_ui(modulus, 0);
            mpz_setbit(modulus, discarded);
            require(mpz_invert(inverse, right, modulus) != 0);
            for (int neighbour = -1; neighbour <= 1; ++neighbour) {
                mpz_set_ui(tail, 0);
                mpz_setbit(tail, discarded - 1);
                if (neighbour < 0)
                    mpz_sub_ui(tail, tail, 1);
                else if (neighbour > 0)
                    mpz_add_ui(tail, tail, 1);
                mpz_mul(tail, tail, inverse);
                mpz_mod(tail, tail, modulus);
                mpz_set(left, tail);
                mpz_setbit(left, long_bits - 1);
                uint64_t left_words[259], right_words[129];
                size_t nl, nr;
                mpz_export(left_words, &nl, -1, sizeof(*left_words), 0, 0, left);
                mpz_export(right_words, &nr, -1, sizeof(*right_words), 0, 0, right);
                mpfr_set_prec(a, long_bits);
                mpfr_set_prec(b, short_bits);
                mpfr_set_prec(expected, precision);
                mpfr_set_z(a, left, MPFR_RNDN);
                mpfr_set_z(b, right, MPFR_RNDN);
                mpfr_mul(expected, a, b, MPFR_RNDN);
                for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                    require(!fesetround(modes[mode]));
                    numf_t *x = numf_from_words(left_words, nl, 0, false, long_bits);
                    numf_t *y = numf_from_words(right_words, nr, 0, false, short_bits);
                    for (unsigned reverse = 0; reverse < 2; ++reverse) {
                        numf_t *answer = numf_binary(reverse ? y : x, reverse ? x : y, NUMF_MULTIPLY, precision);
                        equal(answer, expected, precision);
                        numf_free(answer);
                    }
                    require(fegetround() == modes[mode]);
                    numf_free(x);
                    numf_free(y);
                }
            }
        }
    }
    require(!fesetround(saved_mode));
    mpfr_clears(a, b, expected, (mpfr_ptr)0);
    mpz_clears(left, right, modulus, inverse, tail, NULL);
}

static void qfloat_capture(void)
{
    context = "exact finite double-double capture, sparse components and cancellation";
    const qfloat_t pairs[] = {{1.0, 0x1p-80}, {1.0, -0x1p-80}, {1.0, DBL_TRUE_MIN},
                              {-1.0, DBL_TRUE_MIN}, {DBL_MAX, DBL_MAX}, {1.0, -1.0},
                              {-0.0, 0.0}, {0.0, -0.0}, {0.0, -0x1p-1074}, {-1.0, -0x1p-1074}};
    const size_t precisions[] = {1, 2, 53, 64, 106, 107, 256, 4096};
    mpfr_t high, low, expected;
    mpfr_inits2(4096, high, low, expected, (mpfr_ptr)0);
    for (size_t i = 0; i < sizeof(pairs) / sizeof(*pairs); ++i) {
        for (size_t j = 0; j < sizeof(precisions) / sizeof(*precisions); ++j) {
            size_t precision = precisions[j];
            mpfr_set_d(high, pairs[i].hi, MPFR_RNDN);
            mpfr_set_d(low, pairs[i].lo, MPFR_RNDN);
            mpfr_set_prec(expected, 4096);
            mpfr_add(expected, high, low, MPFR_RNDN);
            if (pairs[i].hi == 0.0 && pairs[i].lo == 0.0)
                mpfr_set_zero(expected, signbit(pairs[i].hi) ? -1 : 1);
            mpfr_prec_round(expected, precision, MPFR_RNDN);
            numf_t *value = numf_from_qfloat(pairs[i], precision);
            equal(value, expected, precision);
            numf_free(value);
        }
    }
    errno = 0;
    numf_t *classified = numf_from_qfloat((qfloat_t){NAN, 0.0}, 106);
    require(classified && numf_classification(classified) == NUMF_CLASS_NAN &&
            numf_precision(classified) == 106 && errno == 0);
    numf_free(classified);
    mpfr_clears(high, low, expected, (mpfr_ptr)0);
}

static void arithmetic(void)
{
    const size_t precisions[] = {1, 2, 3, 24, 53, 64, 96, 106, 107, 128, 256, 1024, 4096};
    static int (*const reference[NUMF_OPERATION_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
    };
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1279);
    mpz_t integers[2];
    mpz_inits(integers[0], integers[1], NULL);
    mpfr_t operands[2], expected;
    mpfr_inits2(4096, operands[0], operands[1], expected, (mpfr_ptr)0);
    char label[160];
    for (unsigned trial = 0; trial < 260; ++trial) {
        numf_t *values[2];
        size_t result_precision = precisions[trial % (sizeof(precisions) / sizeof(*precisions))];
        for (unsigned i = 0; i < 2; ++i) {
            size_t precision = precisions[(trial + i * 3) % (sizeof(precisions) / sizeof(*precisions))];
            size_t bits = trial < 50 ? 1 + trial % 53 : 1 + (trial * (31 + i * 6)) % 4096;
            mpz_urandomb(integers[i], random, bits);
            if (trial % (17 + i) == 0)
                mpz_set_ui(integers[i], 0);
            bool negative = (trial & (1u << i)) != 0;
            int64_t scale = trial < 50 ? -(int64_t)bits + (int64_t)(trial % 17) :
                                           (int64_t)((trial * (113 + i * 29)) % 20001) - 10000;
            uint64_t words[64] = {0};
            size_t count;
            mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, integers[i]);
            values[i] = numf_from_words(words, count, scale, negative, precision);
            mpfr_set_prec(operands[i], precision);
            mpfr_set_z_2exp(operands[i], integers[i], scale, MPFR_RNDN);
            if (negative)
                mpfr_neg(operands[i], operands[i], MPFR_RNDN);
        }
        for (numf_operation_t operation = NUMF_ADD; operation < NUMF_OPERATION_COUNT; ++operation) {
            snprintf(label, sizeof(label), "finite arithmetic trial %u, operation %u, precision %zu",
                     trial, operation, result_precision);
            context = label;
            mpfr_set_prec(expected, result_precision);
            if (operation == NUMF_DIVIDE && mpfr_zero_p(operands[1])) {
                errno = 0;
                numf_t *result = numf_binary(values[0], values[1], operation, result_precision);
                mpfr_div(expected, operands[0], operands[1], MPFR_RNDN);
                require(result && numf_precision(result) == result_precision && errno == 0);
                require(numf_classification(result) ==
                        (mpfr_nan_p(expected) ? NUMF_CLASS_NAN : NUMF_CLASS_INFINITY));
                if (!mpfr_nan_p(expected))
                    require(numf_signbit(result) == !!mpfr_signbit(expected));
                numf_free(result);
                continue;
            }
            reference[operation](expected, operands[0], operands[1], MPFR_RNDN);
            numf_t *result = numf_binary(values[0], values[1], operation, result_precision);
            equal(result, expected, result_precision);
            numf_free(result);
            equal(values[0], operands[0], numf_precision(values[0]));
            equal(values[1], operands[1], numf_precision(values[1]));
        }
        snprintf(label, sizeof(label), "finite square root trial %u, precision %zu", trial, result_precision);
        context = label;
        mpfr_set_prec(expected, result_precision);
        if (mpfr_sgn(operands[0]) < 0) {
            errno = 0;
            require(!numf_sqrt(values[0], result_precision) && errno == EDOM);
        } else {
            mpfr_sqrt(expected, operands[0], MPFR_RNDN);
            numf_t *root = numf_sqrt(values[0], result_precision);
            equal(root, expected, result_precision);
            numf_free(root);
        }
        numf_free(values[0]);
        numf_free(values[1]);
    }
    context = "huge exponent gaps resolve halfway ties without enormous scratch";
    const uint64_t one = 1;
    for (uint64_t numerator = 5; numerator <= 7; numerator += 2) {
        for (unsigned sign = 0; sign < 4; ++sign) {
            numf_t *a = numf_from_words(&numerator, 1, -2, sign & 1, 106);
            numf_t *b = numf_from_words(&one, 1, -1000000000, sign & 2, 106);
            mpfr_set_prec(operands[0], 106);
            mpfr_set_prec(operands[1], 106);
            mpfr_set_ui_2exp(operands[0], numerator, -2, MPFR_RNDN);
            mpfr_set_ui_2exp(operands[1], 1, -1000000000, MPFR_RNDN);
            if (sign & 1)
                mpfr_neg(operands[0], operands[0], MPFR_RNDN);
            if (sign & 2)
                mpfr_neg(operands[1], operands[1], MPFR_RNDN);
            for (numf_operation_t op = NUMF_ADD; op <= NUMF_SUBTRACT; ++op) {
                mpfr_set_prec(expected, 2);
                reference[op](expected, operands[0], operands[1], MPFR_RNDN);
                numf_t *result = numf_binary(a, b, op, 2);
                equal(result, expected, 2);
                numf_free(result);
                result = numf_binary(b, a, op, 2);
                reference[op](expected, operands[1], operands[0], MPFR_RNDN);
                equal(result, expected, 2);
                numf_free(result);
            }
            numf_free(a);
            numf_free(b);
        }
    }
    mpfr_clears(operands[0], operands[1], expected, (mpfr_ptr)0);
    mpz_clears(integers[0], integers[1], NULL);
    gmp_randclear(random);
}

static void dispatch_rounding_modes(void)
{
    context = "exact binary64 dispatch respects the caller's hardware rounding environment";
    int previous = fegetround();
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const uint64_t words[] = {UINT64_C(0x1371982acef701), UINT64_C(0x1a362773da1be5)};
    const int64_t scales[] = {-453, -52, 348, 349};
    const size_t precisions[] = {16, 53, 106, 128};
    static int (*const operations[NUMF_OPERATION_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
    };
    mpfr_t a, b, expected;
    mpfr_inits2(53, a, b, expected, (mpfr_ptr)0);
    for (size_t scale = 0; scale < sizeof(scales) / sizeof(*scales); ++scale) {
        numf_t *left = numf_from_words(words, 1, scales[scale], false, 53);
        numf_t *right = numf_from_words(words + 1, 1, scales[scale] - 32, true, 53);
        mpfr_set_uj_2exp(a, words[0], scales[scale], MPFR_RNDN);
        mpfr_set_uj_2exp(b, words[1], scales[scale] - 32, MPFR_RNDN);
        mpfr_neg(b, b, MPFR_RNDN);
        for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]));
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                size_t precision = precisions[p];
                mpfr_set_prec(expected, precision);
                for (numf_operation_t operation = NUMF_ADD; operation < NUMF_OPERATION_COUNT; ++operation) {
                    operations[operation](expected, a, b, MPFR_RNDN);
                    numf_t *result = numf_binary(left, right, operation, precision);
                    equal(result, expected, precision);
                    numf_free(result);
                }
            }
        }
        numf_free(left);
        numf_free(right);
    }
    require(!fesetround(previous));
    mpfr_clears(a, b, expected, (mpfr_ptr)0);
}

static void native_double_rounding(void)
{
    int previous = fegetround();
    require(!fesetround(FE_TONEAREST));
    context = "native addition preserves the side of every lower-precision halfway boundary";
    mpfr_t x, y, expected, intermediate, naive;
    mpfr_inits2(53, x, y, expected, intermediate, naive, (mpfr_ptr)0);
    const uint64_t one = 1;
    for (size_t precision = 1; precision < 53; ++precision) {
        uint64_t halfway = (UINT64_C(1) << precision) | 1;
        for (unsigned sign = 0; sign < 4; ++sign) {
            numf_t *left = numf_from_words(&halfway, 1, -(int64_t)precision, sign & 1, 53);
            numf_t *right = numf_from_words(&one, 1, -160, sign & 2, 53);
            mpfr_set_uj_2exp(x, halfway, -(long)precision, MPFR_RNDN);
            mpfr_set_ui_2exp(y, 1, -160, MPFR_RNDN);
            if (sign & 1)
                mpfr_neg(x, x, MPFR_RNDN);
            if (sign & 2)
                mpfr_neg(y, y, MPFR_RNDN);
            mpfr_set_prec(expected, precision);
            mpfr_add(expected, x, y, MPFR_RNDN);
            numf_t *result = numf_binary(left, right, NUMF_ADD, precision);
            equal(result, expected, precision);
            numf_free(result);
            mpfr_sub(expected, x, y, MPFR_RNDN);
            result = numf_binary(left, right, NUMF_SUBTRACT, precision);
            equal(result, expected, precision);
            numf_free(result);
            numf_free(left);
            numf_free(right);
        }
    }
    static int (*const operations[NUMF_OPERATION_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
    };
    unsigned double_roundings[NUMF_OPERATION_COUNT + 1] = {0};
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1283);
    mpz_t word;
    mpz_init(word);
    char label[120];
    for (unsigned trial = 0; trial < 128; ++trial) {
        uint64_t words[2];
        numf_t *values[2];
        for (unsigned input = 0; input < 2; ++input) {
            mpz_urandomb(word, random, 52);
            words[input] = (uint64_t)mpz_get_ui(word) | UINT64_C(0x10000000000000);
            bool negative = (trial & (1u << input)) != 0;
            values[input] = numf_from_words(words + input, 1, -52 - (int64_t)input, negative, 53);
            mpfr_ptr operand = input ? y : x;
            mpfr_set_uj_2exp(operand, words[input], -52 - (long)input, MPFR_RNDN);
            if (negative)
                mpfr_neg(operand, operand, MPFR_RNDN);
        }
        for (size_t precision = 1; precision <= 53; ++precision) {
            mpfr_set_prec(expected, precision);
            for (numf_operation_t operation = NUMF_ADD; operation < NUMF_OPERATION_COUNT; ++operation) {
                snprintf(label, sizeof(label), "native double trial %u, operation %u, precision %zu",
                         trial, operation, precision);
                context = label;
                operations[operation](expected, x, y, MPFR_RNDN);
                numf_t *result = numf_binary(values[0], values[1], operation, precision);
                equal(result, expected, precision);
                numf_free(result);
                if (precision == 52) {
                    operations[operation](intermediate, x, y, MPFR_RNDN);
                    mpfr_set_prec(naive, precision);
                    mpfr_set(naive, intermediate, MPFR_RNDN);
                    double_roundings[operation] += !mpfr_equal_p(naive, expected);
                }
            }
            if (!mpfr_signbit(x)) {
                snprintf(label, sizeof(label), "native double square root trial %u, precision %zu", trial, precision);
                context = label;
                mpfr_sqrt(expected, x, MPFR_RNDN);
                numf_t *result = numf_sqrt(values[0], precision);
                equal(result, expected, precision);
                numf_free(result);
                if (precision == 52) {
                    mpfr_sqrt(intermediate, x, MPFR_RNDN);
                    mpfr_set_prec(naive, precision);
                    mpfr_set(naive, intermediate, MPFR_RNDN);
                    double_roundings[NUMF_OPERATION_COUNT] += !mpfr_equal_p(naive, expected);
                }
            }
        }
        numf_free(values[0]);
        numf_free(values[1]);
    }
    context = "each native operation exercises cases where naive double rounding would give a wrong answer";
    for (unsigned operation = 0; operation <= NUMF_OPERATION_COUNT; ++operation)
        require(double_roundings[operation] != 0);
    mpz_clear(word);
    gmp_randclear(random);
    mpfr_clears(x, y, expected, intermediate, naive, (mpfr_ptr)0);
    require(!fesetround(previous));
}

static void native_precision_boundary(void)
{
    context = "53 through 58 significant bits retain source digits before arithmetic";
    const uint64_t one = 1;
    mpfr_t x, expected;
    mpfr_inits2(64, x, expected, (mpfr_ptr)0);
    numf_t *unity = numf_from_words(&one, 1, 0, false, 53);
    for (size_t precision = 53; precision <= 58; ++precision) {
        uint64_t word = (UINT64_C(1) << (precision - 1)) | 1;
        numf_t *value = numf_from_words(&word, 1, 1 - (int64_t)precision, false, precision);
        numf_view_t view;
        require(value && numf_borrow(value, &view) && view.qfloat == (precision == 53));
        mpfr_set_uj_2exp(x, word, 1 - (long)precision, MPFR_RNDN);
        mpfr_set_prec(expected, precision);
        mpfr_sub_ui(expected, x, 1, MPFR_RNDN);
        require(!mpfr_zero_p(expected));
        numf_t *difference = numf_binary(value, unity, NUMF_SUBTRACT, precision);
        equal(difference, expected, precision);
        numf_free(difference);
        mpfr_mul(expected, x, x, MPFR_RNDN);
        numf_t *product = numf_binary(value, value, NUMF_MULTIPLY, precision);
        equal(product, expected, precision);
        numf_free(product);
        numf_free(value);
    }
    numf_free(unity);
    context = "a high-precision policy can cache an exactly representable native value without losing its budget";
    const uint64_t native_word = UINT64_C(0x1371982acef701);
    numf_t *cached = numf_from_words(&native_word, 1, -52, false, 4096);
    numf_view_t view;
    require(cached && numf_borrow(cached, &view) && view.qfloat && view.precision == 4096);
    mpfr_set_uj_2exp(x, native_word, -52, MPFR_RNDN);
    mpfr_set_prec(expected, 53);
    mpfr_mul(expected, x, x, MPFR_RNDN);
    numf_t *product = numf_binary(cached, cached, NUMF_MULTIPLY, 53);
    equal(product, expected, 53);
    numf_free(product);
    require(numf_precision(cached) == 4096);
    numf_free(cached);
    mpfr_clears(x, expected, (mpfr_ptr)0);
}

static void word_division(void)
{
    context = "single-word exact quotient rounding through 128 bits with all normalisation distances";
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_rounding = fegetround();
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1284);
    mpz_t integer;
    mpz_init(integer);
    mpfr_t left, right, expected;
    mpfr_inits2(64, left, right, expected, (mpfr_ptr)0);
    const uint64_t edges[] = {1, 2, 3, 5, 7, 11, UINT64_C(0x8000000000000000), UINT64_MAX};
    char label[128];
    for (unsigned trial = 0; trial < 512; ++trial) {
        require(!fesetround(modes[trial % 4]));
        uint64_t a, b;
        if (trial < 64) {
            a = edges[trial / 8];
            b = edges[trial % 8];
        } else {
            mpz_urandomb(integer, random, 64);
            a = mpz_get_ui(integer) | 1;
            mpz_urandomb(integer, random, 64);
            b = mpz_get_ui(integer) | 1;
            if (trial >= 160) {
                a >>= trial % 64;
                b >>= trial / 4 % 64;
                a |= 1;
                b |= 1;
            }
        }
        bool negative_a = trial & 1, negative_b = trial & 2;
        numf_t *x = numf_from_words(&a, 1, 10000, negative_a, 64);
        numf_t *y = numf_from_words(&b, 1, -10000, negative_b, 64);
        mpfr_set_ui_2exp(left, a, 10000, MPFR_RNDN);
        mpfr_set_ui_2exp(right, b, -10000, MPFR_RNDN);
        if (negative_a)
            mpfr_neg(left, left, MPFR_RNDN);
        if (negative_b)
            mpfr_neg(right, right, MPFR_RNDN);
        for (size_t precision = 1; precision <= 128; ++precision) {
            snprintf(label, sizeof(label), "single-word quotient trial %u, precision %zu", trial, precision);
            context = label;
            mpfr_set_prec(expected, precision);
            mpfr_div(expected, left, right, MPFR_RNDN);
            numf_t *result = numf_binary(x, y, NUMF_DIVIDE, precision);
            equal(result, expected, precision);
            numf_free(result);
#if defined(MARS_NUMF_PAIR_ROUND_NATIVE)
            /* The native two-DIV path and independent C scratch path share no normalisation code. */
            if (precision > 64) {
                result = numf_divide_word(a, b, 20000, negative_a != negative_b, precision);
                equal(result, expected, precision);
                numf_free(result);
                result = numf_divide_word_wide(a, b, 20000, negative_a != negative_b, precision);
                equal(result, expected, precision);
                numf_free(result);
            }
#endif
        }
        numf_free(x);
        numf_free(y);
    }
    mpfr_clears(left, right, expected, (mpfr_ptr)0);
    mpz_clear(integer);
    gmp_randclear(random);
    require(!fesetround(saved_rounding));
}

static void word_division_controls(void)
{
#if defined(__x86_64__) && defined(__GLIBC__)
    context = "word quotient preserves caller precision and rounding controls";
    fenv_t saved;
    require(!fegetenv(&saved));
    const unsigned short precision_controls[] = {0, 0x200, 0x300};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const size_t result_precisions[] = {64, 65, 96, 106, 107, 127, 128};
    mpfr_t x, y, expected;
    mpfr_inits2(64, x, y, expected, (mpfr_ptr)0);
    uint64_t state = UINT64_C(0x6d891eb42305af7c);
    for (size_t p = 0; p < sizeof(precision_controls) / sizeof(*precision_controls); ++p) {
        for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            fenv_t changed = saved;
            changed.__control_word = (saved.__control_word & ~0x300u) | precision_controls[p];
            require(!fesetenv(&changed) && !fesetround(modes[mode]) && !fegetenv(&changed));
            for (unsigned sample = 0; sample < 64; ++sample) {
                state = state * UINT64_C(6364136223846793005) + 1;
                uint64_t a = state | 1;
                state = state * UINT64_C(6364136223846793005) + 1;
                uint64_t b = state | 1;
                mpfr_set_ui(x, a, MPFR_RNDN);
                mpfr_set_ui(y, b, MPFR_RNDN);
                for (size_t i = 0; i < sizeof(result_precisions) / sizeof(*result_precisions); ++i) {
                    size_t precision = result_precisions[i];
                    mpfr_set_prec(expected, precision);
                    mpfr_div(expected, x, y, MPFR_RNDN);
                    numf_t *result = numf_divide_word(a, b, 0, false, precision);
                    equal(result, expected, precision);
                    numf_free(result);
                    fenv_t after;
                    require(!fegetenv(&after) && after.__control_word == changed.__control_word);
                }
            }
        }
    }
    mpfr_clears(x, y, expected, (mpfr_ptr)0);
    require(!fesetenv(&saved));
#endif
}

static void pair_quotients(void)
{
    int previous_rounding = fegetround();
    const int rounding_modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1319);
    mpz_t source[2];
    mpz_inits(source[0], source[1], NULL);
    mpfr_t left, right, expected;
    mpfr_inits2(128, left, right, expected, (mpfr_ptr)0);
    const size_t precisions[] = {65, 80, 96, 106, 107, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128};
    char label[160];
    for (unsigned trial = 0; trial < 8192; ++trial) {
        if (!(trial % 2048))
            require(!fesetround(rounding_modes[trial / 2048]));
        size_t bits[2] = {1 + trial % 128, 65 + (trial * 17) % 64};
        unsigned __int128 values[2];
        for (unsigned i = 0; i < 2; ++i) {
            mpz_urandomb(source[i], random, bits[i]);
            mpz_setbit(source[i], bits[i] - 1);
            if (trial % 8 == i) {
                mpz_set_ui(source[i], 0);
                mpz_setbit(source[i], bits[i] - 1);
            } else if (trial % 8 == i + 2) {
                mpz_set_ui(source[i], 0);
                mpz_setbit(source[i], bits[i]);
                mpz_sub_ui(source[i], source[i], 1);
            }
            uint64_t words[2] = {0};
            size_t count;
            mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, source[i]);
            values[i] = words[0] | (unsigned __int128)words[1] << 64;
        }
        if (trial % 8 >= 5) {
            int difference = (int)(trial % 8) - 6;
            values[0] = values[1] + difference;
            if (!values[0])
                values[0] = values[1];
            uint64_t words[2] = {(uint64_t)values[0], values[0] >> 64};
            mpz_import(source[0], 2, -1, sizeof(uint64_t), 0, 0, words);
        }
        mpfr_set_z(left, source[0], MPFR_RNDN);
        mpfr_set_z(right, source[1], MPFR_RNDN);
        int64_t scale = trial & 1 ? 10000 : -10000;
        uint64_t left_words[] = {(uint64_t)values[0], values[0] >> 64};
        uint64_t right_words[] = {(uint64_t)values[1], values[1] >> 64};
        numf_t *owned_left[] = {numf_from_words(left_words, 2, scale, false, 128),
                                numf_from_words(left_words, 2, scale, true, 128)};
        numf_t *owned_right = numf_from_words(right_words, 2, 0, false, 128);
        require(owned_left[0] && owned_left[1] && owned_right);
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            size_t precision = precisions[p];
            bool negative = (trial + p) & 1;
            snprintf(label, sizeof(label), "bounded two-word quotient %u precision %zu", trial, precision);
            context = label;
            mpfr_set_prec(expected, precision);
            mpfr_div(expected, left, right, MPFR_RNDN);
            mpfr_mul_2si(expected, expected, scale, MPFR_RNDN);
            if (negative)
                mpfr_neg(expected, expected, MPFR_RNDN);
            numf_t *result = numf_divide_pair(values[0], values[1], scale, negative, precision);
            equal(result, expected, precision);
            numf_free(result);
            /* Owning dispatch must preserve the exact kernel's midpoint and hardware-mode decisions. */
            result = numf_binary(owned_left[negative], owned_right, NUMF_DIVIDE, precision);
            equal(result, expected, precision);
            numf_free(result);
        }
        numf_free(owned_left[0]);
        numf_free(owned_left[1]);
        numf_free(owned_right);
    }
    mpfr_clears(left, right, expected, (mpfr_ptr)0);
    mpz_clears(source[0], source[1], NULL);
    gmp_randclear(random);
    require(!fesetround(previous_rounding));
}

static void bounded_arithmetic(void)
{
    const size_t widths[] = {1, 16, 53, 63, 64, 65, 95, 96, 105, 106, 107, 126, 127, 128};
    const size_t precisions[] = {1, 2, 3, 16, 53, 58, 64, 96, 106, 107, 127, 128, 129, 256};
    const int64_t gaps[] = {0, 1, 2, 31, 32, 33, 63, 64, 65, 126, 127, 128, 129};
    int (*const operations[])(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t) = {
        mpfr_add, mpfr_sub, mpfr_mul, mpfr_div
    };
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1285);
    mpz_t source[2];
    mpz_inits(source[0], source[1], NULL);
    mpfr_t reference[2], expected;
    mpfr_inits2(128, reference[0], reference[1], expected, (mpfr_ptr)0);
    char label[160];
    for (size_t width = 0; width < sizeof(widths) / sizeof(*widths); ++width) {
        for (size_t gap = 0; gap < sizeof(gaps) / sizeof(*gaps); ++gap) {
            numf_t *values[2];
            for (unsigned i = 0; i < 2; ++i) {
                size_t bits = widths[(width + i * 3) % (sizeof(widths) / sizeof(*widths))];
                mpz_urandomb(source[i], random, bits);
                mpz_setbit(source[i], bits - 1);
                mpz_setbit(source[i], 0);
                if (gap % 3 == 0) {
                    mpz_set_ui(source[i], 1);
                    mpz_mul_2exp(source[i], source[i], bits);
                    mpz_sub_ui(source[i], source[i], 1);
                }
                uint64_t words[2] = {0};
                size_t count;
                mpz_export(words, &count, -1, sizeof(*words), 0, 0, source[i]);
                int64_t scale = -10000 + (i ? gaps[gap] : 0);
                values[i] = numf_from_words(words, count, scale, false, 128);
                require(values[i] != NULL);
                mpfr_set_z_2exp(reference[i], source[i], scale, MPFR_RNDN);
            }
            for (unsigned signs = 0; signs < 4; ++signs) {
                numf_t *signed_values[2];
                for (unsigned i = 0; i < 2; ++i) {
                    numf_view_t view;
                    require(numf_borrow(values[i], &view));
                    signed_values[i] = numf_from_words(view.words, view.count, view.scale, signs & (1u << i), 128);
                    require(signed_values[i] != NULL);
                    if ((mpfr_signbit(reference[i]) != 0) != ((signs & (1u << i)) != 0))
                        mpfr_neg(reference[i], reference[i], MPFR_RNDN);
                }
                for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                    size_t precision = precisions[p];
                    mpfr_set_prec(expected, precision);
                    for (numf_operation_t operation = NUMF_ADD; operation < NUMF_OPERATION_COUNT; ++operation) {
                        snprintf(label, sizeof(label), "bounded arithmetic width %zu gap %lld signs %u op %u bits %zu",
                                 widths[width], (long long)gaps[gap], signs, operation, precision);
                        context = label;
                        operations[operation](expected, reference[0], reference[1], MPFR_RNDN);
                        numf_t *result = numf_binary(signed_values[0], signed_values[1], operation, precision);
                        equal(result, expected, precision);
                        numf_free(result);
                    }
                }
                numf_free(signed_values[0]);
                numf_free(signed_values[1]);
            }
            numf_free(values[0]);
            numf_free(values[1]);
        }
    }
    mpfr_clears(reference[0], reference[1], expected, (mpfr_ptr)0);
    mpz_clears(source[0], source[1], NULL);
    gmp_randclear(random);
}

static void upper_product_midpoints(void)
{
    const size_t lengths[] = {4, 16, 17, 32, 33, 47, 48, 64, 104, 127, 128, 129, 255, 256, 257, 511, 512, 513};
    const long offsets[] = {-513, -257, -33, -3, -1, 0, 1, 3, 33, 257, 513};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    mpz_t source[2];
    mpz_inits(source[0], source[1], NULL);
    mpfr_t operands[2], expected;
    mpfr_inits2((NUM_INTEGER_UPPER_PRODUCT_WORDS + 1) * 64, operands[0], operands[1], expected, (mpfr_ptr)0);
    uint64_t words[2][NUM_INTEGER_UPPER_PRODUCT_WORDS + 1];
    char label[160];
    for (size_t length = 0; length < sizeof(lengths) / sizeof(*lengths); ++length) {
        size_t precision = lengths[length] * 64;
        mpz_set_ui(source[0], 1);
        mpz_mul_2exp(source[0], source[0], precision);
        mpz_sub_ui(source[0], source[0], 1);
        for (size_t offset = 0; offset < sizeof(offsets) / sizeof(*offsets); ++offset) {
            mpz_set_ui(source[1], 1);
            mpz_mul_2exp(source[1], source[1], precision - 1);
            if (offsets[offset] < 0)
                mpz_sub_ui(source[1], source[1], (unsigned long)-offsets[offset]);
            else
                mpz_add_ui(source[1], source[1], (unsigned long)offsets[offset]);
            for (unsigned signs = 0; signs < 4; ++signs) {
                numf_t *values[2];
                for (unsigned i = 0; i < 2; ++i) {
                    memset(words[i], 0, sizeof(words[i]));
                    size_t count;
                    mpz_export(words[i], &count, -1, sizeof(uint64_t), 0, 0, source[i]);
                    values[i] = numf_from_words(words[i], count, -9000, signs & (1u << i), precision);
                    require(values[i] != NULL);
                    mpfr_set_z_2exp(operands[i], source[i], -9000, MPFR_RNDN);
                    if (signs & (1u << i))
                        mpfr_neg(operands[i], operands[i], MPFR_RNDN);
                }
                for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                    require(!fesetround(modes[mode]));
                    for (int delta = -2; delta <= 1; ++delta) {
                        size_t target = (size_t)((int64_t)precision + delta);
                        snprintf(label, sizeof(label), "dense product midpoint length %zu offset %ld signs %u bits %zu",
                                 lengths[length], offsets[offset], signs, target);
                        context = label;
                        mpfr_set_prec(expected, target);
                        mpfr_mul(expected, operands[0], operands[1], MPFR_RNDN);
                        numf_t *result = numf_binary(values[0], values[1], NUMF_MULTIPLY, target);
                        equal(result, expected, target);
                        require(fegetround() == modes[mode]);
                        numf_free(result);
                    }
                }
                for (unsigned i = 0; i < 2; ++i) {
                    equal(values[i], operands[i], precision);
                    numf_free(values[i]);
                }
            }
        }
    }
    require(!fesetround(saved_mode));
    mpfr_clears(operands[0], operands[1], expected, (mpfr_ptr)0);
    mpz_clears(source[0], source[1], NULL);
}

static void upper_product_boundaries(void)
{
    const size_t lengths[] = {16, 17, 32, 33, 65, 129, 130, 257, 258, 512, 513};
    const unsigned leading[] = {1, 2, 3, 7, 16, 31, 47, 63};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1725);
    mpz_t source[2];
    mpz_inits(source[0], source[1], NULL);
    mpfr_t operands[2], expected;
    mpfr_inits2((NUM_INTEGER_UPPER_PRODUCT_WORDS + 1) * 64, operands[0], operands[1], expected, (mpfr_ptr)0);
    uint64_t words[2][NUM_INTEGER_UPPER_PRODUCT_WORDS + 1];
    char label[160];
    for (size_t n = 0; n < sizeof(lengths) / sizeof(*lengths); ++n) {
        for (size_t top = 0; top < sizeof(leading) / sizeof(*leading); ++top) {
            size_t precision = (lengths[n] - 1) * 64 + leading[top];
            for (unsigned shortened = 0; shortened < 2; ++shortened) {
                for (unsigned i = 0; i < 2; ++i) {
                    mpz_urandomb(source[i], random, precision);
                    mpz_setbit(source[i], precision - 1);
                    if (!i && shortened) {
                        mpz_fdiv_q_2exp(source[i], source[i], leading[top]);
                        mpz_setbit(source[i], 0);
                        mpz_mul_2exp(source[i], source[i], leading[top]);
                    } else
                        mpz_setbit(source[i], 0);
                }
                for (unsigned signs = 0; signs < 4; ++signs) {
                    numf_t *values[2];
                    for (unsigned i = 0; i < 2; ++i) {
                        memset(words[i], 0, sizeof(words[i]));
                        size_t count;
                        mpz_export(words[i], &count, -1, sizeof(uint64_t), 0, 0, source[i]);
                        values[i] = numf_from_words(words[i], count, -9000, signs & (1u << i), precision);
                        require(values[i] != NULL);
                        numf_view_t view;
                        require(numf_borrow(values[i], &view));
                        require(view.count == lengths[n] - (!i && shortened));
                        mpfr_set_z_2exp(operands[i], source[i], -9000, MPFR_RNDN);
                        if (signs & (1u << i))
                            mpfr_neg(operands[i], operands[i], MPFR_RNDN);
                    }
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        require(!fesetround(modes[mode]));
                        for (int delta = -1; delta <= 1; ++delta) {
                            size_t target = (size_t)((int64_t)precision + delta);
                            snprintf(label, sizeof(label), "partial product length %zu top %u shortened %u signs %u bits %zu",
                                     lengths[n], leading[top], shortened, signs, target);
                            context = label;
                            mpfr_set_prec(expected, target);
                            mpfr_mul(expected, operands[0], operands[1], MPFR_RNDN);
                            numf_t *result = numf_binary(values[0], values[1], NUMF_MULTIPLY, target);
                            equal(result, expected, target);
                            require(fegetround() == modes[mode]);
                            numf_free(result);
                        }
                    }
                    for (unsigned i = 0; i < 2; ++i) {
                        equal(values[i], operands[i], precision);
                        numf_free(values[i]);
                    }
                }
            }
        }
    }
    require(!fesetround(saved_mode));
    mpfr_clears(operands[0], operands[1], expected, (mpfr_ptr)0);
    mpz_clears(source[0], source[1], NULL);
    gmp_randclear(random);
}

static void upper_products(void)
{
    upper_product_midpoints();
    upper_product_boundaries();
    context = "independent upper-product enclosure and complete endpoint rounding";
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1479);
    mpz_t source[2], complete, lower, distance, limit;
    mpz_inits(source[0], source[1], complete, lower, distance, limit, NULL);
    mpz_set_ui(limit, 3);
    mpz_mul_2exp(limit, limit, 64);
    mpfr_t operands[2], expected;
    mpfr_inits2(NUM_INTEGER_UPPER_PRODUCT_WORDS * 64, operands[0], operands[1], expected, (mpfr_ptr)0);
    uint64_t words[2][NUM_INTEGER_UPPER_PRODUCT_WORDS], originals[2][NUM_INTEGER_UPPER_PRODUCT_WORDS];
    uint64_t guarded[NUM_INTEGER_UPPER_PRODUCT_WORDS + 3], block_guarded[NUM_INTEGER_UPPER_PRODUCT_WORDS + 5];
    char label[128];
    for (size_t count = 2; count <= NUM_INTEGER_UPPER_PRODUCT_WORDS; ++count) {
        for (unsigned sample = 0; sample < 16; ++sample) {
            snprintf(label, sizeof(label), "upper-product length %zu sample %u", count, sample);
            context = label;
            for (unsigned i = 0; i < 2; ++i) {
                mpz_urandomb(source[i], random, count * 64);
                mpz_setbit(source[i], count * 64 - 1);
                if (sample < 3) {
                    mpz_set_ui(source[i], sample != 0);
                    mpz_mul_2exp(source[i], source[i], count * 64);
                    if (sample)
                        mpz_sub_ui(source[i], source[i], 1 + i * (sample == 2));
                }
                memset(words[i], 0, sizeof(words[i]));
                size_t used;
                mpz_export(words[i], &used, -1, sizeof(uint64_t), 0, 0, source[i]);
            }
            memcpy(originals, words, sizeof(words));
            guarded[0] = guarded[count + 2] = UINT64_C(0x76543210abcdef98);
            const uint64_t *right = sample == 3 ? words[0] : words[1];
            num_integer_product_upper_words(guarded + 1, words[0], right, count);
            require(guarded[0] == UINT64_C(0x76543210abcdef98));
            require(guarded[count + 2] == UINT64_C(0x76543210abcdef98));
            mpz_mul(complete, source[0], sample == 3 ? source[0] : source[1]);
            mpz_fdiv_q_2exp(complete, complete, (count - 1) * 64);
            mpz_import(lower, count + 1, -1, sizeof(uint64_t), 0, 0, guarded + 1);
            mpz_sub(distance, complete, lower);
            require(mpz_sgn(distance) >= 0 && mpz_cmp_ui(distance, 2 * count) < 0);
            for (unsigned guards = 2; count >= 32 && sample && guards <= 3; ++guards) {
                block_guarded[0] = block_guarded[count + guards + 1] = UINT64_C(0x1234abcddcba4321);
                require(num_integer_product_block_upper_words(block_guarded + 1, words[0], right, count, guards));
                require(block_guarded[0] == UINT64_C(0x1234abcddcba4321));
                require(block_guarded[count + guards + 1] == UINT64_C(0x1234abcddcba4321));
                mpz_mul(complete, source[0], sample == 3 ? source[0] : source[1]);
                mpz_fdiv_q_2exp(complete, complete, (count - guards) * 64);
                mpz_import(lower, count + guards, -1, sizeof(uint64_t), 0, 0, block_guarded + 1);
                mpz_sub(distance, complete, lower);
                require(mpz_sgn(distance) >= 0 && mpz_cmp(distance, limit) < 0);
            }
            require(!memcmp(originals, words, sizeof(words)));
            if (count < 16 || (count % 16 && count != 17 && count != 33 && count != 47 &&
                              count != 104 && count != 129 && count != 255 && count != 257 && count != 511) ||
                sample < 3)
                continue;
            numf_t *values[2];
            for (unsigned i = 0; i < 2; ++i) {
                values[i] = numf_from_words(i ? right : words[0], count, -9000, sample & (1u << i), count * 64);
                require(values[i] != NULL);
                mpfr_set_z_2exp(operands[i], source[sample == 3 ? 0 : i], -9000, MPFR_RNDN);
                if (sample & (1u << i))
                    mpfr_neg(operands[i], operands[i], MPFR_RNDN);
            }
            const size_t precisions[] = {16, 64, count * 64 - 1, count * 64, count * 64 + 1,
                                          count * 64 + 17, count * 128};
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                size_t precision = precisions[p];
                mpfr_set_prec(expected, precision);
                mpfr_mul(expected, operands[0], operands[1], MPFR_RNDN);
                numf_t *result = numf_binary(values[0], values[1], NUMF_MULTIPLY, precision);
                equal(result, expected, precision);
                numf_free(result);
            }
            numf_free(values[0]);
            numf_free(values[1]);
        }
    }
    mpfr_clears(operands[0], operands[1], expected, (mpfr_ptr)0);
    mpz_clears(source[0], source[1], complete, lower, distance, limit, NULL);
    gmp_randclear(random);
}

static void quotient_exponents(void)
{
    context = "independent exact quotient exponents and equal-prefix dispatch";
    const size_t lengths[] = {1, 2, 3, 4, 6, 8, 16, 64, 104, 128, 129};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1576);
    mpz_t left, right, shifted;
    mpz_inits(left, right, shifted, NULL);
    uint64_t words[2][130], preceding[2][130];
    for (size_t a = 0; a < sizeof(lengths) / sizeof(*lengths); ++a) {
        for (size_t b = 0; b < sizeof(lengths) / sizeof(*lengths); ++b) {
            for (unsigned leading = 0; leading < 64; ++leading) {
                size_t left_bits = lengths[a] * 64 - leading;
                size_t right_bits = lengths[b] * 64 - (63 - leading);
                mpz_urandomb(left, random, left_bits);
                mpz_setbit(left, left_bits - 1);
                require(!fesetround(modes[leading % 4]));
                for (unsigned pattern = 0; pattern < 4; ++pattern) {
                    if (!pattern) {
                        mpz_urandomb(right, random, right_bits);
                        mpz_setbit(right, right_bits - 1);
                    } else if (pattern == 1)
                        mpz_mul_2exp(right, left, (leading + a) % 64);
                    else if (pattern == 2)
                        mpz_add_ui(right, left, 1);
                    else {
                        mpz_sub_ui(right, left, 1);
                        if (!mpz_sgn(right))
                            mpz_set_ui(right, 1);
                    }
                    memset(words, 0, sizeof(words));
                    size_t counts[2];
                    mpz_export(words[0], counts, -1, sizeof(uint64_t), 0, 0, left);
                    mpz_export(words[1], counts + 1, -1, sizeof(uint64_t), 0, 0, right);
                    memcpy(preceding, words, sizeof(words));
                    numf_view_t x = {.words = words[0], .count = counts[0]};
                    numf_view_t y = {.words = words[1], .count = counts[1]};
                    int64_t exponent = (int64_t)mpz_sizeinbase(left, 2) - (int64_t)mpz_sizeinbase(right, 2);
                    int order;
                    if (exponent >= 0) {
                        mpz_mul_2exp(shifted, right, (mp_bitcnt_t)exponent);
                        order = mpz_cmp(left, shifted);
                    } else {
                        mpz_mul_2exp(shifted, left, (mp_bitcnt_t)-exponent);
                        order = mpz_cmp(shifted, right);
                    }
                    exponent += order >= 0;
                    errno = E2BIG;
                    require(numf_word_ratio_exponent(&x, &y) == exponent);
                    require(errno == E2BIG && fegetround() == modes[leading % 4]);
                    require(!memcmp(words, preceding, sizeof(words)));
                }
            }
        }
    }
    require(!fesetround(saved_mode));
    mpz_clears(left, right, shifted, NULL);
    gmp_randclear(random);
}

static void prepared_quotients(void)
{
    const size_t precisions[] = {1, 53, 106, 128, 129, 192, 256, 512, 1024, 1088};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_rounding = fegetround();
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1377);
    mpz_t source[2];
    mpz_inits(source[0], source[1], NULL);
    mpfr_t operands[2], expected;
    mpfr_inits2(1400, operands[0], operands[1], expected, (mpfr_ptr)0);
    char label[160];
    for (size_t count = 3; count <= 17; ++count) {
        for (unsigned normalise = 0; normalise < 64; ++normalise) {
            require(!fesetround(modes[normalise / 16]));
            numf_t *values[2];
            for (unsigned i = 0; i < 2; ++i) {
                size_t bits = count * 64 - normalise + (i ? 0 : normalise % 3);
                mpz_urandomb(source[i], random, bits);
                mpz_setbit(source[i], bits - 1);
                mpz_setbit(source[i], 0);
                if (normalise % 8 == 0) {
                    mpz_set_ui(source[i], 1);
                    mpz_mul_2exp(source[i], source[i], bits);
                    mpz_sub_ui(source[i], source[i], 1);
                }
                uint64_t words[18] = {0};
                size_t used;
                mpz_export(words, &used, -1, sizeof(*words), 0, 0, source[i]);
                values[i] = numf_from_words(words, used, -10000, (normalise >> i) & 1, 1400);
                mpfr_set_z_2exp(operands[i], source[i], -10000, MPFR_RNDN);
                if ((normalise >> i) & 1)
                    mpfr_neg(operands[i], operands[i], MPFR_RNDN);
            }
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                size_t precision = precisions[p];
                snprintf(label, sizeof(label), "prepared quotient count %zu normalisation %u precision %zu",
                         count, normalise, precision);
                context = label;
                mpfr_set_prec(expected, precision);
                mpfr_div(expected, operands[0], operands[1], MPFR_RNDN);
                numf_t *result = numf_binary(values[0], values[1], NUMF_DIVIDE, precision);
                equal(result, expected, precision);
                numf_free(result);
            }
            equal(values[0], operands[0], 1400);
            equal(values[1], operands[1], 1400);
            numf_free(values[0]);
            numf_free(values[1]);
        }
    }
    mpfr_clears(operands[0], operands[1], expected, (mpfr_ptr)0);
    mpz_clears(source[0], source[1], NULL);
    gmp_randclear(random);
    require(!fesetround(saved_rounding));
}

static void equal_significand_quotients(void)
{
    context = "equal canonical significands retain exact signed power-of-two quotients";
    const size_t precisions[] = {1, 2, 16, 53, 64, 65, 96, 106, 107, 127, 128, 129, 256, 768, 1024, 6656};
    const int64_t shifts[] = {-10000, 0, 10000};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_rounding = fegetround();
    uint64_t words[104];
    for (size_t i = 0; i < 104; ++i)
        words[i] = UINT64_C(0x9e3779b97f4a7c15) * (i + 1) | 1;
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p], count = (precision + 63) / 64;
        for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]));
            for (size_t j = 0; j < sizeof(shifts) / sizeof(*shifts); ++j) {
                for (unsigned signs = 0; signs < 4; ++signs) {
                    numf_t *a = numf_from_words(words, count, shifts[j], signs & 1, precision);
                    numf_t *b = numf_from_words(words, count, -shifts[j], signs & 2, precision);
                    numf_t *result = a && b ? numf_binary(a, b, NUMF_DIVIDE, precision) : NULL;
                    numf_view_t view;
                    require(result && numf_borrow(result, &view));
                    require(view.count == 1 && view.words[0] == 1 && view.scale == 2 * shifts[j] &&
                            view.negative == ((signs == 1) || (signs == 2)) && view.precision == precision);
                    numf_free(result);
                    numf_view_t left, right;
                    require(numf_borrow(a, &left) && numf_borrow(b, &right));
                    if (left.count == 1 && right.count == 1) {
                        result = numf_divide_word(left.words[0], right.words[0], (__int128)left.scale - right.scale,
                                                   left.negative != right.negative, precision);
                        require(result && numf_borrow(result, &view));
                        require(view.count == 1 && view.words[0] == 1 && view.scale == 2 * shifts[j] &&
                                view.negative == ((signs == 1) || (signs == 2)) && view.precision == precision);
                        numf_free(result);
                    }
                    numf_free(a);
                    numf_free(b);
                }
            }
        }
    }
    require(!fesetround(saved_rounding));
}

static void wide_quotients(void)
{
    const size_t precisions[] = {255, 256, 257, 511, 512, 513, 767, 768, 769,
                                  1023, 1024, 1025, 2048, 4096, 6656, 8192, 8193,
                                  16383, 16384, 16385, 32703, 32704, 32705, 32767, 32768, 32769};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_rounding = fegetround();
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1393);
    mpz_t source[2];
    mpz_inits(source[0], source[1], NULL);
    mpfr_t operands[2], expected;
    mpfr_inits2(2, operands[0], operands[1], expected, (mpfr_ptr)0);
    char label[160];
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        mpfr_set_prec(operands[0], precision + 128);
        mpfr_set_prec(operands[1], precision + 128);
        mpfr_set_prec(expected, precision);
        for (unsigned mode = 0; mode < 4; ++mode) {
            require(!fesetround(modes[mode]));
            for (unsigned sample = 0; sample < 72; ++sample) {
                snprintf(label, sizeof(label), "wide quotient precision %zu rounding %u sample %u",
                         precision, mode, sample);
                context = label;
                numf_t *values[2];
                for (unsigned i = 0; i < 2; ++i) {
                    size_t bits = precision + (sample % 3 == 0 ? 65 : sample % 3 == 1 ? 0 : 11) - 5 * i;
                    if (sample < 64) {
                        mpz_urandomb(source[i], random, bits);
                        mpz_setbit(source[i], bits - 1);
                        mpz_setbit(source[i], 0);
                    }
                    if (sample < 4) {
                        mpz_set_ui(source[i], 1);
                        mpz_mul_2exp(source[i], source[i], bits - 1);
                        if (sample & 1)
                            mpz_add_ui(source[i], source[i], 1);
                        else if (sample == 2)
                            mpz_sub_ui(source[i], source[i], 1);
                    }
                    if (sample >= 32 && sample < 64) {
                        /* 3+(odd/D) lies just below, at or above alternating rounding midpoints
                         * when D neighbours 2^(precision-1). Dense divisors retain bounded division;
                         * the exact power-of-two neighbour checks the ordinary short fallback. */
                        mpz_set_ui(source[i], 1);
                        mpz_mul_2exp(source[i], source[i], precision - 1);
                        unsigned neighbour = sample % 3;
                        if (neighbour == 0)
                            mpz_sub_ui(source[i], source[i], 1);
                        else if (neighbour == 2)
                            mpz_add_ui(source[i], source[i], 1);
                        if (!i) {
                            mpz_mul_ui(source[i], source[i], 3);
                            mpz_add_ui(source[i], source[i], sample & 4 ? 3 : 1);
                        }
                    }
                    if (sample >= 64) {
                        /* A dense denominator and a quotient just below two force acceptance on both
                         * sides of the guard midpoint, including carry through every retained word. */
                        static const unsigned distances[] = {31, 32, 63, 64, 127, 128, 129, 255};
                        mpz_set_ui(source[i], 1);
                        mpz_mul_2exp(source[i], source[i], precision + 7);
                        mpz_add_ui(source[i], source[i], 1);
                        if (!i) {
                            mpz_mul_2exp(source[i], source[i], 1);
                            mpz_sub_ui(source[i], source[i], distances[sample - 64]);
                        }
                    }
                    uint64_t words[(precision + 128 + 63) / 64];
                    size_t used;
                    mpz_export(words, &used, -1, sizeof(*words), 0, 0, source[i]);
                    bool negative = ((sample >> i) & 1) != 0;
                    int64_t scale = sample % 2 ? -10000 + 37 * (int64_t)i : 10000 - 37 * (int64_t)i;
                    values[i] = numf_from_words(words, used, scale, negative, precision + 128);
                    mpfr_set_z_2exp(operands[i], source[i], scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(operands[i], operands[i], MPFR_RNDN);
                }
                mpfr_div(expected, operands[0], operands[1], MPFR_RNDN);
                numf_t *result = numf_binary(values[0], values[1], NUMF_DIVIDE, precision);
                equal(result, expected, precision);
                numf_free(result);
                equal(values[0], operands[0], precision + 128);
                equal(values[1], operands[1], precision + 128);
                numf_free(values[0]);
                numf_free(values[1]);
            }
        }
    }
    mpfr_clears(operands[0], operands[1], expected, (mpfr_ptr)0);
    mpz_clears(source[0], source[1], NULL);
    gmp_randclear(random);
    require(!fesetround(saved_rounding));
}

static void arithmetic_boundaries(void)
{
    context = "signed-zero arithmetic and checked extreme finite exponents";
    const uint64_t one = 1;
    for (unsigned signs = 0; signs < 4; ++signs) {
        numf_t *a = numf_from_words(NULL, 0, 0, signs & 1, 53);
        numf_t *b = numf_from_words(NULL, 0, 0, signs & 2, 53);
        const bool negative[] = {(signs & 1) && (signs & 2), (signs & 1) && !(signs & 2),
                                 !!(signs & 1) != !!(signs & 2)};
        for (numf_operation_t op = NUMF_ADD; op <= NUMF_MULTIPLY; ++op) {
            numf_t *result = numf_binary(a, b, op, 53);
            numf_view_t view;
            require(result && numf_borrow(result, &view) && !view.count && view.negative == negative[op]);
            numf_free(result);
        }
        numf_free(a);
        numf_free(b);
    }
    numf_t *high = numf_from_words(&one, 1, INT64_MAX, false, 106);
    numf_t *low = numf_from_words(&one, 1, INT64_MIN, false, 106);
    numf_t *two = numf_from_words(&one, 1, 1, false, 106);
    numf_t *half = numf_from_words(&one, 1, -1, false, 106);
    require(high && low && two && half);
    /* A wide exact product can start below the persistent scale range yet normalise back into it. */
    const uint64_t product_words[] = {1, 1};
    const size_t product_precisions[] = {53, 64, 65, 96, 106, 127, 128};
    numf_t *product_base = numf_from_words(product_words, 2, 0, false, 128);
    numf_t *product_low = numf_from_words(product_words, 2, INT64_MIN, false, 128);
    numf_t *product_shift = numf_from_words(product_words, 2, -64, false, 128);
    require(product_base && product_low && product_shift);
    for (size_t p = 0; p < sizeof(product_precisions) / sizeof(*product_precisions); ++p) {
        size_t precision = product_precisions[p];
        numf_t *ordinary = numf_binary(product_base, product_base, NUMF_MULTIPLY, precision);
        numf_t *extreme = numf_binary(product_low, product_shift, NUMF_MULTIPLY, precision);
        numf_view_t ordinary_view, extreme_view;
        require(ordinary && extreme && numf_borrow(ordinary, &ordinary_view) && numf_borrow(extreme, &extreme_view));
        require(extreme_view.scale == INT64_MIN + (ordinary_view.scale - 64) &&
                extreme_view.count == ordinary_view.count && !extreme_view.negative &&
                !memcmp(extreme_view.words, ordinary_view.words, ordinary_view.count * sizeof(uint64_t)));
        numf_free(ordinary);
        numf_free(extreme);
    }
    numf_free(product_base);
    numf_free(product_low);
    numf_free(product_shift);
    numf_t *unit = numf_from_words(&one, 1, 0, false, 106);
    require(unit != NULL);
    numf_t *boundary = numf_binary(low, unit, NUMF_DIVIDE, 106);
    numf_view_t boundary_view;
    require(boundary && numf_borrow(boundary, &boundary_view) && boundary_view.scale == INT64_MIN &&
            boundary_view.count == 1 && boundary_view.words[0] == 1);
    numf_free(boundary);
    boundary = numf_binary(low, half, NUMF_DIVIDE, 106);
    require(boundary && numf_borrow(boundary, &boundary_view) && boundary_view.scale == INT64_MIN + 1 &&
            boundary_view.count == 1 && boundary_view.words[0] == 1);
    numf_free(boundary);
    numf_free(unit);
    const uint64_t three = 3;
    numf_t *three_quarters = numf_from_words(&three, 1, -2, false, 106);
    boundary = numf_binary(low, three_quarters, NUMF_MULTIPLY, 1);
    require(boundary && numf_borrow(boundary, &boundary_view) && boundary_view.scale == INT64_MIN &&
            boundary_view.count == 1 && boundary_view.words[0] == 1);
    numf_free(boundary);
    numf_free(three_quarters);
    errno = 0;
    require(!numf_binary(high, two, NUMF_MULTIPLY, 106) && errno == EOVERFLOW);
    errno = 0;
    require(!numf_binary(low, half, NUMF_MULTIPLY, 106) && errno == EOVERFLOW);
    errno = 0;
    require(!numf_binary(high, low, NUMF_DIVIDE, 106) && errno == EOVERFLOW);
    errno = 0;
    require(!numf_binary(high, high, NUMF_ADD, 106) && errno == EOVERFLOW);
    numf_t *result = numf_binary(high, low, NUMF_ADD, 106);
    numf_view_t view;
    require(result && numf_borrow(result, &view) && view.scale == INT64_MAX && view.count == 1 && view.words[0] == 1);
    numf_free(result);
    result = numf_binary(low, low, NUMF_SUBTRACT, 106);
    require(result && numf_borrow(result, &view) && !view.count && !view.negative);
    numf_free(result);
    result = numf_sqrt(low, 106);
    require(result && numf_borrow(result, &view) && view.count == 1 && view.words[0] == 1 && view.scale == INT64_MIN / 2);
    numf_free(result);
    result = numf_sqrt(high, 106);
    numf_t *normal = numf_sqrt(two, 106);
    numf_view_t normal_view;
    require(result && normal && numf_borrow(result, &view) && numf_borrow(normal, &normal_view));
    require(view.count == normal_view.count && view.scale == normal_view.scale + INT64_MAX / 2 &&
            !memcmp(view.words, normal_view.words, view.count * sizeof(uint64_t)));
    numf_free(result);
    numf_free(normal);
    const size_t root_precisions[] = {53, 64, 106, 128, 256, 512, 1024};
    const int64_t source_scales[] = {INT64_MIN, INT64_MAX - 65};
    const uint64_t wide_words[] = {3, 1};
    numf_t *base = numf_from_words(wide_words, 2, 0, false, 128);
    require(base != NULL);
    errno = 0;
    require(!numf_from_words(wide_words, 2, INT64_MAX - 1, false, 128) && errno == EOVERFLOW);
    for (size_t p = 0; p < sizeof(root_precisions) / sizeof(*root_precisions); ++p) {
        normal = numf_sqrt(base, root_precisions[p]);
        require(normal && numf_borrow(normal, &normal_view));
        for (size_t s = 0; s < sizeof(source_scales) / sizeof(*source_scales); ++s) {
            numf_t *shifted = numf_from_words(wide_words, 2, source_scales[s], false, 128);
            result = shifted ? numf_sqrt(shifted, root_precisions[p]) : NULL;
            if (!result)
                fprintf(stderr, "Extreme root construction failed at p=%zu, scale=%lld, errno=%d\n",
                        root_precisions[p], (long long)source_scales[s], errno);
            require(result && numf_borrow(result, &view) && view.count == normal_view.count &&
                    view.scale == normal_view.scale + source_scales[s] / 2 &&
                    !memcmp(view.words, normal_view.words, view.count * sizeof(uint64_t)));
            numf_free(result);
            numf_free(shifted);
        }
        numf_free(normal);
    }
    numf_free(base);
    mpfr_t expected;
    mpfr_init2(expected, 2);
    for (uint64_t odd = 3; odd <= 15; odd += 2) {
        uint64_t square = odd * odd;
        numf_t *input = numf_from_words(&square, 1, -2, false, 106);
        mpfr_set_ui_2exp(expected, odd, -1, MPFR_RNDN);
        result = numf_sqrt(input, 2);
        equal(result, expected, 2);
        numf_free(result);
        numf_free(input);
    }
    mpfr_clear(expected);
    numf_free(high);
    numf_free(low);
    numf_free(two);
    numf_free(half);
}

static void root_midpoints(void)
{
    context = "square-root halfway neighbours across word and automatic-workspace boundaries";
    const size_t precisions[] = {1, 2, 53, 64, 65, 106, 127, 128, 129, 170, 191, 192, 193, 234, 255, 256,
                                 257, 271, 272, 319, 320, 321, 383, 384, 385, 447, 448, 449, 511, 512, 513,
                                 514, 575, 576, 577, 639, 640, 641, 1023, 1024, 1025, 2047, 2048, 2049,
                                 4095, 4096, 4097, 6655, 6656, 6657, 8191, 8192, 8193, 16384};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpz_t root, radicand, adjusted;
    mpz_inits(root, radicand, adjusted, NULL);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 128901);
    mpfr_t source, expected;
    mpfr_inits2(2048, source, expected, (mpfr_ptr)0);
    for (size_t k = 0; k < sizeof(precisions) / sizeof(*precisions); ++k) {
        size_t p = precisions[k];
        size_t source_bits = 3 * p + 128 > 2048 ? 3 * p + 128 : 2048;
        mpfr_set_prec(source, source_bits);
        mpfr_set_prec(expected, p);
        for (unsigned sample = 0; sample < 12; ++sample) {
            mpz_urandomb(root, random, p);
            mpz_setbit(root, p - 1);
            if (sample & 1)
                mpz_setbit(root, 0);
            else
                mpz_clrbit(root, 0);
            mpz_mul_2exp(radicand, root, 1);
            mpz_add_ui(radicand, radicand, 1);
            mpz_mul(radicand, radicand, radicand);
            mpz_mul_2exp(radicand, radicand, 3);
            for (unsigned extended = 0; extended < 2; ++extended) {
                size_t extra = extended ? p + 97 : 0;
                for (int delta = -1; delta <= 1; ++delta) {
                    mpz_mul_2exp(adjusted, radicand, extra);
                    if (delta < 0)
                        mpz_sub_ui(adjusted, adjusted, 1);
                    else
                        mpz_add_ui(adjusted, adjusted, delta);
                    uint64_t words[(source_bits + 63) / 64];
                    size_t count;
                    mpz_export(words, &count, -1, sizeof(uint64_t), 0, 0, adjusted);
                    numf_t *value = numf_from_words(words, count, -5 - (int64_t)extra, false, source_bits);
                    mpfr_set_z_2exp(source, adjusted, -5 - (long)extra, MPFR_RNDN);
                    mpfr_sqrt(expected, source, MPFR_RNDN);
                    char label[120];
                    snprintf(label, sizeof(label), "root midpoint bits %zu sample %u extra %zu delta %d",
                             p, sample, extra, delta);
                    context = label;
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        require(!fesetround(modes[mode]));
                        numf_t *result = numf_sqrt(value, p);
                        equal(result, expected, p);
                        numf_free(result);
                        require(fegetround() == modes[mode]);
                    }
                    numf_free(value);
                }
            }
        }
    }
    mpfr_clears(source, expected, (mpfr_ptr)0);
    mpz_clears(root, radicand, adjusted, NULL);
    gmp_randclear(random);
    require(!fesetround(saved));
}

static void check_near_quotient(const uint64_t left[2], const uint64_t right[2], size_t precision,
                               mpfr_ptr x, mpfr_ptr y, mpfr_ptr expected, mpz_ptr source)
{
    mpz_import(source, 2, -1, sizeof(*left), 0, 0, left);
    mpfr_set_z_2exp(x, source, -127, MPFR_RNDN);
    mpz_import(source, 2, -1, sizeof(*right), 0, 0, right);
    mpfr_set_z_2exp(y, source, -126, MPFR_RNDN);
    mpfr_set_prec(expected, precision);
    int mode = fegetround();
    for (unsigned signs = 0; signs < 4; ++signs) {
        numf_t *a = numf_from_words(left, 2, -127, signs & 1, 128);
        numf_t *b = numf_from_words(right, 2, -126, signs & 2, 128);
        numf_view_t av, bv;
        require(a && b && numf_borrow(a, &av) && numf_borrow(b, &bv));
        uint64_t saved_a[2] = {0}, saved_b[2] = {0};
        memcpy(saved_a, av.words, av.count * sizeof(*saved_a));
        memcpy(saved_b, bv.words, bv.count * sizeof(*saved_b));
        mpfr_div(expected, x, y, MPFR_RNDN);
        if ((bool)(signs & 1) != (bool)(signs & 2))
            mpfr_neg(expected, expected, MPFR_RNDN);
        errno = E2BIG;
        numf_t *result = numf_binary(a, b, NUMF_DIVIDE, precision);
        require(errno == E2BIG && fegetround() == mode);
        equal(result, expected, precision);
        require(!memcmp(saved_a, av.words, av.count * sizeof(*saved_a)) &&
                !memcmp(saved_b, bv.words, bv.count * sizeof(*saved_b)));
        numf_free(result);
        numf_free(b);
        numf_free(a);
    }
}

static void near_quotients(void)
{
    context = "neighbouring quotient significands, exact midpoint ties, sign and incoming rounding mode";
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    const uint64_t highs[] = {1, UINT64_C(1) << 63, (UINT64_C(1) << 63) + 1, UINT64_MAX};
    const uint64_t lows[] = {0, 1, 2, 3, (UINT64_C(1) << 63) - 1, UINT64_C(1) << 63, UINT64_MAX - 1,
                             UINT64_MAX};
    int previous = fegetround();
    mpfr_t x, y, expected;
    mpfr_inits2(128, x, y, expected, (mpfr_ptr)0);
    mpz_t source;
    mpz_init(source);
    uint64_t state = UINT64_C(0x59bdeb4261da79c5);
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]));
        for (size_t precision = 65; precision <= 120; ++precision) {
            for (size_t h = 0; h < sizeof(highs) / sizeof(*highs); ++h) {
                for (size_t low = 0; low < sizeof(lows) / sizeof(*lows); ++low) {
                    state = state * UINT64_C(6364136223846793005) + 1;
                    uint64_t a[2] = {lows[low], highs[h]}, b[2] = {state, highs[h]};
                    check_near_quotient(a, b, precision, x, y, expected, source);
                    check_near_quotient(b, a, precision, x, y, expected, source);
                }
            }
            const uint64_t offsets[] = {0, 1, (UINT64_C(1) << (precision - 64)) - 1};
            for (size_t i = 0; i < sizeof(offsets) / sizeof(*offsets); ++i) {
                uint64_t midpoint = (2 * offsets[i] + 1) << (127 - precision);
                for (unsigned side = 0; side < 3; ++side) {
                    uint64_t a[2] = {midpoint + side - 1, UINT64_C(1) << 63};
                    uint64_t b[2] = {0, UINT64_C(1) << 63};
                    check_near_quotient(a, b, precision, x, y, expected, source);
                    check_near_quotient(b, a, precision, x, y, expected, source);
                }
            }
        }
    }
    require(!fesetround(previous));
    mpz_clear(source);
    mpfr_clears(x, y, expected, (mpfr_ptr)0);
}

static void short_roots(void)
{
    const size_t precisions[] = {65, 80, 96, 106, 107, 115, 118, 119, 120, 127, 513, 1024, 6656};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpfr_t input, expected;
    mpfr_inits2(128, input, expected, (mpfr_ptr)0);
    mpz_t magnitude;
    mpz_init(magnitude);
    uint64_t state = 1334;
    for (unsigned sample = 0; sample < 1024; ++sample) {
        uint64_t words[2];
        for (size_t i = 0; i < 2; ++i) {
            state = state * UINT64_C(6364136223846793005) + 1;
            words[i] = state;
        }
        unsigned bits = 1 + sample % 128;
        if (bits <= 64) {
            words[0] = (words[0] >> (64 - bits)) | (UINT64_C(1) << (bits - 1));
            words[1] = 0;
        } else
            words[1] = (words[1] >> (128 - bits)) | (UINT64_C(1) << (bits - 65));
        int64_t scale = (int64_t)(sample * 137u % 20001) - 10000;
        numf_t *value = numf_from_words(words, 2, scale, false, 128);
        mpz_import(magnitude, 2, -1, sizeof(uint64_t), 0, 0, words);
        mpfr_set_z_2exp(input, magnitude, scale, MPFR_RNDN);
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            char label[128];
            snprintf(label, sizeof(label), "short square-root source %u bits, sample %u, precision %zu",
                     bits, sample, precisions[p]);
            context = label;
            mpfr_set_prec(expected, precisions[p]);
            mpfr_sqrt(expected, input, MPFR_RNDN);
            for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                require(!fesetround(modes[mode]));
                numf_t *result = numf_sqrt(value, precisions[p]);
                equal(result, expected, precisions[p]);
                require(fegetround() == modes[mode]);
                numf_free(result);
            }
        }
        numf_free(value);
    }
    context = "short square-root checks restore the incoming hardware rounding mode";
    require(!fesetround(previous));
    const int64_t scales[] = {INT64_MIN, INT64_MIN + 1, INT64_MIN + 2, -3, -2, -1, 0, 1,
                              INT64_MAX - 129, INT64_MAX - 128, INT64_MAX - 127,
                              INT64_MAX - 4, INT64_MAX - 3,
                              INT64_MAX - 2, INT64_MAX - 1, INT64_MAX};
    uint64_t nine = 9;
    for (size_t s = 0; s < sizeof(scales) / sizeof(*scales); ++s) {
        int64_t scale = scales[s];
        unsigned parity = (uint64_t)scale & 1;
        __int128 expected_shift = (__int128)scale / 2 - (scale < 0 && parity);
        numf_t *source = numf_from_words(&nine, 1, scale, false, 128);
        if (scale > INT64_MAX - 3) {
            context = "reject source whose highest finite binary exponent exceeds the storage interval";
            require(!source && errno == EOVERFLOW);
            continue;
        }
        numf_t *base = numf_from_words(&nine, 1, parity, false, 128);
        require(source && base);
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            numf_t *unit_root = numf_sqrt(base, precisions[p]);
            numf_t *expected_root = unit_root ? numf_scaled(unit_root, (int64_t)expected_shift, false,
                                                            precisions[p]) : NULL;
            numf_t *root = numf_sqrt(source, precisions[p]);
            numf_view_t actual, wanted;
            context = "square-root covariance at both signed exponent limits, including negative odd scales";
            require(root && expected_root && numf_borrow(root, &actual) && numf_borrow(expected_root, &wanted));
            require(actual.scale == wanted.scale && actual.count == wanted.count &&
                    actual.negative == wanted.negative && !memcmp(actual.words, wanted.words,
                                                                  actual.count * sizeof(uint64_t)));
            numf_free(root);
            numf_free(expected_root);
            numf_free(unit_root);
        }
        numf_free(source);
        numf_free(base);
    }
    mpz_clear(magnitude);
    mpfr_clears(input, expected, (mpfr_ptr)0);
}

static void bounded_norms(void)
{
    context = "exact bounded Euclidean norms, signs, word boundaries and directed hardware rounding";
    const size_t budgets[] = {1, 24, 53, 64, 65, 106, 112, 113, 127, 128, 256, 511, 512, 1024};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1354);
    mpz_t a, b;
    mpz_inits(a, b, NULL);
    mpfr_t x, y, expected;
    mpfr_inits2(512, x, y, expected, (mpfr_ptr)0);
    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
        require(fesetround(modes[m]) == 0);
        for (unsigned sample = 0; sample < 256; ++sample) {
            size_t bits = sample >= 128 ? 1 + (sample - 128) % 64 : sample < 10 ? sample : 1 + sample * 173 % 512;
            mpz_urandomb(a, random, bits);
            mpz_urandomb(b, random, bits);
            if (sample % 7 == 0)
                mpz_set(b, a);
            if (sample >= 128 && sample % 32 == 31) {
                mpz_set_ui(a, 1);
                mpz_mul_2exp(a, a, bits);
                mpz_sub_ui(a, a, 1);
                mpz_set(b, a);
            }
            uint64_t aw[8] = {0}, bw[8] = {0};
            size_t na, nb;
            mpz_export(aw, &na, -1, sizeof(uint64_t), 0, 0, a);
            mpz_export(bw, &nb, -1, sizeof(uint64_t), 0, 0, b);
            int64_t scale = sample < 128 ? -256 + sample * 43 % 513 : sample < 192 ? 0 : (sample - 192) % 33;
            mpfr_set_z_2exp(x, a, scale, MPFR_RNDN);
            mpfr_set_z_2exp(y, b, -scale, MPFR_RNDN);
            numf_t *left = numf_from_words(aw, na, scale, sample & 1, 512);
            numf_t *right = numf_from_words(bw, nb, -scale, sample & 2, 512);
            require(left && right);
            for (size_t p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
                numf_t *answer = NULL;
                int status = numf_hypot_bounded(left, right, budgets[p], &answer);
                require(status >= 0);
                if (status) {
                    mpfr_set_prec(expected, budgets[p]);
                    mpfr_hypot(expected, x, y, MPFR_RNDN);
                    equal(answer, expected, budgets[p]);
                } else
                    require(!answer);
                numf_free(answer);
            }
            numf_free(left);
            numf_free(right);
        }
    }
    require(fesetround(saved) == 0);
    mpfr_clears(x, y, expected, (mpfr_ptr)0);
    mpz_clears(a, b, NULL);
    gmp_randclear(random);
}

static void bounded_norm_spans(void)
{
    context = "exact norm scratch limits, full significands and exponent-gap admission";
    const size_t counts[] = {1, 8, 16, 17, 31, 32, 33};
    const unsigned gaps[] = {0, 1, 63, 64, 255, 256, 257, 511, 512, 513, 1023, 1024, 1025, 2047, 2048, 2049};
    const size_t budgets[] = {2, 53, 106, 256, 512, 1024, 2048, 4096};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpz_t source;
    mpz_init(source);
    mpfr_t x, y, expected;
    mpfr_inits2(2112, x, y, expected, (mpfr_ptr)0);
    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
        require(fesetround(modes[m]) == 0);
        for (size_t n = 0; n < sizeof(counts) / sizeof(*counts); ++n) {
            uint64_t words[33];
            for (size_t i = 0; i < counts[n]; ++i)
                words[i] = UINT64_MAX;
            mpz_import(source, counts[n], -1, sizeof(*words), 0, 0, words);
            for (size_t g = 0; g < sizeof(gaps) / sizeof(*gaps); ++g) {
                for (unsigned shape = 0; shape < 4; ++shape) {
                    unsigned reverse = shape & 1;
                    bool unit = shape & 2;
                    uint64_t one = 1;
                    int64_t left_scale = reverse ? -(int64_t)gaps[g] : gaps[g];
                    mpfr_set_z_2exp(x, source, left_scale, MPFR_RNDN);
                    if (unit) mpfr_set_ui(y, 1, MPFR_RNDN);
                    else mpfr_set_z(y, source, MPFR_RNDN);
                    numf_t *left = numf_from_words(words, counts[n], left_scale, reverse, 2112);
                    numf_t *right = numf_from_words(unit ? &one : words, unit ? 1 : counts[n], 0, !reverse, 2112);
                    require(left && right);
                    for (size_t p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
                        numf_t *answer = NULL;
                        int status = numf_hypot_bounded(left, right, budgets[p], &answer);
                        require(status == (counts[n] <= 32 && gaps[g] <= 2048));
                        if (status) {
                            mpfr_set_prec(expected, budgets[p]);
                            mpfr_hypot(expected, x, y, MPFR_RNDN);
                            equal(answer, expected, budgets[p]);
                        } else
                            require(!answer);
                        numf_free(answer);
                    }
                    for (size_t i = 0; i < counts[n]; ++i)
                        require(words[i] == UINT64_MAX);
                    numf_free(left);
                    numf_free(right);
                }
            }
        }
    }
    require(fesetround(saved) == 0);
    mpfr_clears(x, y, expected, (mpfr_ptr)0);
    mpz_clear(source);
}

static void paired_anchor_grid(void)
{
    context = "paired dyadic anchors, directly indexed octets and growing immutable generations";
    const int64_t scales[] = {-26, -16, -8};
    const size_t budgets[] = {53, 512, 2048, 53};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpfr_t x, expected[2];
    mpfr_init2(x, 64);
    mpfr_init2(expected[0], 53);
    mpfr_init2(expected[1], 53);
    for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
        require(fesetround(modes[m]) == 0);
        for (unsigned hyperbolic = 0; hyperbolic < 2; ++hyperbolic) {
            for (unsigned numerator = 128; numerator <= 255; ++numerator) {
                for (size_t s = 0; s < sizeof(scales) / sizeof(*scales); ++s) {
                    mpfr_set_ui_2exp(x, numerator, scales[s], MPFR_RNDN);
                    const numf_t *first[2] = {NULL, NULL};
                    for (size_t p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
                        const numf_t *anchors[2] = {NULL, NULL};
                        require(numf_pair_anchor_borrow(numerator, scales[s], hyperbolic, budgets[p],
                                                       anchors, anchors + 1) == 1);
                        if (!p) {
                            first[0] = anchors[0];
                            first[1] = anchors[1];
                        }
                        mpfr_set_prec(expected[0], budgets[p]);
                        mpfr_set_prec(expected[1], budgets[p]);
                        if (hyperbolic)
                            mpfr_sinh_cosh(expected[0], expected[1], x, MPFR_RNDN);
                        else
                            mpfr_sin_cos(expected[0], expected[1], x, MPFR_RNDN);
                        for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
                            const numf_t *source = p + 1 == sizeof(budgets) / sizeof(*budgets) ?
                                first[coordinate] : anchors[coordinate];
                            numf_t *rounded = numf_with_precision(source, budgets[p]);
                            equal(rounded, expected[coordinate], budgets[p]);
                            numf_free(rounded);
                        }
                    }
                }
            }
        }
    }
    require(fesetround(saved) == 0);
    mpfr_clear(x);
    mpfr_clear(expected[0]);
    mpfr_clear(expected[1]);
}

/* Precision growth must preserve every older logarithm operand and share coincident grid points. */
static void logarithm_anchor_grid(void)
{
    context = "nested logarithm grids share immutable precision-growing dyadic anchors";
    const size_t budgets[] = {53, 512, 1536, 2048, 53};
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved = fegetround();
    mpfr_t source, expected;
    mpfr_init2(source, 16);
    mpfr_init2(expected, 53);
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]));
        for (unsigned grid = 0; grid < 2; ++grid) {
            unsigned first_index = grid ? 768 : 192, last_index = grid ? 1536 : 384;
            unsigned common_step = grid ? 4 : 8;
            for (unsigned index = first_index; index <= last_index; ++index) {
                mpfr_set_ui_2exp(source, index, grid ? -10 : -8, MPFR_RNDN);
                const numf_t *first = NULL;
                for (size_t p = 0; p < sizeof(budgets) / sizeof(*budgets); ++p) {
                    const numf_t *anchor = numf_log_anchor_borrow(index, budgets[p]);
                    require(anchor != NULL);
                    if (!(index % common_step))
                        require(anchor == numf_log_anchor_borrow(index / common_step, budgets[p]));
                    if (!p) first = anchor;
                    mpfr_set_prec(expected, budgets[p]);
                    mpfr_log(expected, source, MPFR_RNDN);
                    numf_t *rounded = numf_with_precision(p + 1 == sizeof(budgets) / sizeof(*budgets) ? first : anchor,
                                                           budgets[p]);
                    equal(rounded, expected, budgets[p]);
                    numf_free(rounded);
                }
            }
        }
    }
    require(!fesetround(saved));
    mpfr_clear(source);
    mpfr_clear(expected);
}

static void square_root_constants(void)
{
    context = "shared square-root constants, binary scaling and precision growth";
    const size_t precisions[] = {65, 106, 128, 256, 512, 1024};
    const int64_t scales[] = {-1001, -1000, -1, 0, 1, 1000, 1001};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        mpfr_t expected;
        mpfr_init2(expected, precisions[p]);
        for (uint64_t word = 1; word <= 3; word += 2)
            for (size_t s = 0; s < sizeof(scales) / sizeof(*scales); ++s) {
                numf_t *input = numf_from_words(&word, 1, scales[s], false, precisions[p]);
                numf_t *root = input ? numf_sqrt(input, precisions[p]) : NULL;
                mpfr_set_ui_2exp(expected, word, scales[s], MPFR_RNDN);
                mpfr_sqrt(expected, expected, MPFR_RNDN);
                equal(root, expected, precisions[p]);
                numf_free(root);
                numf_free(input);
            }
        mpfr_clear(expected);
    }
}

static void inline_scaling(void)
{
    context = "inline scaling copies immutable value bits before changing an owning exponent or sign";
    const size_t precisions[] = {1, 2, 24, 53};
    const double inputs[] = {.125, -3.75, 0.0, -0.0};
    const int shifts[] = {-1074, -1, 0, 53, 1024};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    size_t saved_precision = num_get_default_prec_bits();
    mpfr_t original, expected;
    mpfr_inits2(53, original, expected, (mpfr_ptr)0);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        require(!num_set_default_prec_bits(precision));
        mpfr_set_prec(original, precision);
        mpfr_set_prec(expected, precision);
        for (size_t input = 0; input < sizeof(inputs) / sizeof(*inputs); ++input) {
            mpfr_set_d(original, inputs[input], MPFR_RNDN);
            number_t source = num_create_from_double(inputs[input]);
            require(num_is_valid(source) && !num_set_prec_bits(&source, precision));
            require(num_is_valid(source) && num_backend_of(&source)->inline_payload);
            for (size_t shift = 0; shift < sizeof(shifts) / sizeof(*shifts); ++shift) {
                for (unsigned negate = 0; negate < 2; ++negate) {
                    mpfr_mul_2si(expected, original, shifts[shift], MPFR_RNDN);
                    if (negate)
                        mpfr_neg(expected, expected, MPFR_RNDN);
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        require(!fesetround(modes[mode]));
                        numf_t *result = numf_scaled_take(num_payload(&source), shifts[shift], negate);
                        equal(result, expected, precision);
                        double unchanged = num_to_double(source), wanted = mpfr_get_d(original, MPFR_RNDN);
                        require(unchanged == wanted && !!signbit(unchanged) == !!signbit(wanted));
                        require(num_get_prec_bits(source) == precision && fegetround() == modes[mode]);
                        numf_free(result);
                    }
                }
            }
            num_destroy(&source);
        }
    }
    require(!num_set_default_prec_bits(saved_precision) && !fesetround(saved_mode));
    mpfr_clears(original, expected, (mpfr_ptr)0);
}

static void owned_scaling(void)
{
    context = "unique scaling preserves digits and native caches, and retains only proved angle identities";
    const uint64_t words[] = {UINT64_C(0x8123ef), UINT64_C(0x123456789abcdef1), UINT64_MAX, 1, 3};
    const size_t counts[] = {1, 2, 5};
    const int shifts[] = {-2100, -1074, -53, -1, 0, 1, 53, 1024, 2100};
    mpz_t magnitude;
    mpz_init(magnitude);
    mpfr_t expected;
    mpfr_init2(expected, 512);
    for (size_t c = 0; c < sizeof(counts) / sizeof(*counts); ++c)
        for (size_t s = 0; s < sizeof(shifts) / sizeof(*shifts); ++s)
            for (unsigned signs = 0; signs < 4; ++signs) {
                numf_t *value = numf_from_words(words, counts[c], -17, signs & 1, 512), *original = value;
                require(value != NULL);
                value = numf_scaled_take(value, shifts[s], signs & 2);
                require(value == original);
                mpz_import(magnitude, counts[c], -1, sizeof(*words), 0, 0, words);
                mpfr_set_z_2exp(expected, magnitude, shifts[s] - 17, MPFR_RNDN);
                if (((signs & 1) != 0) != ((signs & 2) != 0))
                    mpfr_neg(expected, expected, MPFR_RNDN);
                equal(value, expected, 512);
                numf_free(value);
            }
    mpfr_set_prec(expected, 128);
    mpfr_set_ui(expected, 1, MPFR_RNDN);
    mpfr_exp(expected, expected, MPFR_RNDN);
    mpfr_div_2ui(expected, expected, 1, MPFR_RNDN);
    numf_t *snapshot = numf_constant_work(NUMF_CONST_E, 128);
    require(snapshot && numf_is_named(snapshot));
    snapshot = numf_scaled_take(snapshot, -1, false);
    require(snapshot && !numf_is_named(snapshot));
    equal(snapshot, expected, 128);
    numf_free(snapshot);
    snapshot = numf_constant_work(NUMF_CONST_PI, 128);
    require(snapshot && numf_is_named(snapshot));
    snapshot = numf_scaled_take(snapshot, -1, false);
    require(snapshot && numf_is_named(snapshot));
    mpfr_const_pi(expected, MPFR_RNDN);
    mpfr_div_2ui(expected, expected, 1, MPFR_RNDN);
    equal(snapshot, expected, 128);
    numf_free(snapshot);
    numf_t *shared = num_payload(&NUM_PI), *shifted = numf_scaled_take(shared, -1, true);
    require(shifted && shifted != shared && numf_is_immortal(shared));
    numf_free(shifted);
    uint64_t one = 1;
    numf_t *overflow = numf_from_words(&one, 1, INT64_MAX, false, 128);
    require(overflow != NULL);
    errno = 0;
    require(!numf_scaled_take(overflow, 1, false) && errno == EOVERFLOW);
    errno = 0;
    require(!numf_scaled_take(NULL, 1, false) && !errno);
    numf_t *zero = numf_from_words(NULL, 0, 0, false, 64);
    zero = numf_scaled_take(zero, INT64_MIN, true);
    mpfr_set_zero(expected, -1);
    equal(zero, expected, 64);
    numf_free(zero);
    mpfr_clear(expected);
    mpz_clear(magnitude);
}

static void qfloat_interval_rounding(void)
{
    context = "double-double enclosures agree with independently rounded exact endpoints";
    const size_t precisions[] = {1, 2, 16, 53, 64, 80, 106, 128};
    const unsigned accurate[] = {2, 16, 53, 88, 106, 120};
    mpfr_t centre, part, radius, low, high, rounded_low, rounded_high;
    mpfr_inits2(4096, centre, part, radius, low, high, rounded_low, rounded_high, (mpfr_ptr)0);
    uint64_t random = 1292001;
    for (unsigned sample = 0; sample < 128; ++sample) {
        random = random * UINT64_C(6364136223846793005) + 1;
        double hi = 1 + (double)(random & UINT64_C(0xfffffffffffff)) * 0x1p-52;
        random = random * UINT64_C(6364136223846793005) + 1;
        double lo = (double)(random & UINT64_C(0xfffffffffffff)) * 0x1p-105;
        if (random & 1)
            hi = -hi;
        if (random & 2)
            lo = -lo;
        mpfr_set_d(centre, hi, MPFR_RNDN);
        mpfr_set_d(part, lo, MPFR_RNDN);
        mpfr_add(centre, centre, part, MPFR_RNDN);
        for (size_t a = 0; a < sizeof(accurate) / sizeof(*accurate); ++a) {
            mpfr_set_ui_2exp(radius, 1, mpfr_get_exp(centre) - 1 - accurate[a], MPFR_RNDN);
            mpfr_sub(low, centre, radius, MPFR_RNDN);
            mpfr_add(high, centre, radius, MPFR_RNDN);
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                mpfr_set_prec(rounded_low, precisions[p]);
                mpfr_set_prec(rounded_high, precisions[p]);
                mpfr_set(rounded_low, low, MPFR_RNDN);
                mpfr_set(rounded_high, high, MPFR_RNDN);
                numf_t *value = NULL;
                int status = numf_round_qfloat_interval((qfloat_t){hi, lo}, accurate[a], precisions[p], &value);
                require(status == (mpfr_equal_p(rounded_low, rounded_high) ? 1 : 0));
                if (status)
                    equal(value, rounded_low, precisions[p]);
                else
                    require(!value);
                numf_free(value);
            }
        }
    }
    numf_t *value = NULL;
    require(!numf_round_qfloat_interval((qfloat_t){0, 0}, 88, 53, &value));
    require(!numf_round_qfloat_interval((qfloat_t){INFINITY, 0}, 88, 53, &value));
    require(!numf_round_qfloat_interval((qfloat_t){1, 0x1p-200}, 88, 53, &value));
    errno = 0;
    require(numf_round_qfloat_interval((qfloat_t){1, 0}, 1, 53, &value) == -1 && errno == EINVAL);
    mpfr_clears(centre, part, radius, low, high, rounded_low, rounded_high, (mpfr_ptr)0);
}

static void interval_rounding(void)
{
    context = "exact same-sign enclosures accept only independently equal endpoint rounding";
    const size_t precisions[] = {1, 2, 16, 53, 64, 65, 106, 127, 128, 129, 256, 511, 512, 1024, 4096};
    mpz_t lower, upper;
    mpz_inits(lower, upper, NULL);
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 128902);
    mpfr_t low, high;
    mpfr_inits2(4096, low, high, (mpfr_ptr)0);
    for (size_t k = 0; k < sizeof(precisions) / sizeof(*precisions); ++k) {
        size_t p = precisions[k];
        mpfr_set_prec(low, p);
        mpfr_set_prec(high, p);
        for (unsigned sample = 0; sample < 64; ++sample) {
            mpz_urandomb(lower, random, p + 48);
            mpz_set(upper, lower);
            mpz_add_ui(upper, upper, sample ? 1ul << (sample % 48) : 0);
            uint64_t a[66] = {0}, b[66] = {0};
            size_t na, nb;
            mpz_export(a, &na, -1, sizeof(uint64_t), 0, 0, lower);
            mpz_export(b, &nb, -1, sizeof(uint64_t), 0, 0, upper);
            for (unsigned negative = 0; negative < 2; ++negative) {
                mpfr_set_z_2exp(low, lower, -(mpfr_exp_t)p, MPFR_RNDN);
                mpfr_set_z_2exp(high, upper, -(mpfr_exp_t)p, MPFR_RNDN);
                if (negative) {
                    mpfr_neg(low, low, MPFR_RNDN);
                    mpfr_neg(high, high, MPFR_RNDN);
                }
                numf_t *value = NULL;
                int status = numf_round_interval_words(a, b, na > nb ? na : nb, -(int64_t)p,
                                                        negative, p, &value);
                require(status == (int)mpfr_equal_p(low, high));
                if (status)
                    equal(value, low, p);
                else
                    require(value == NULL);
                numf_free(value);
            }
        }
    }
    context = "short interval quantisation, exact endpoints, carry boundaries and both signs";
    gmp_randseed_ui(random, 1326);
    for (unsigned bits = 0; bits <= 128; ++bits) {
        for (unsigned sample = 0; sample < 8; ++sample) {
            mpz_urandomb(lower, random, bits);
            mpz_set(upper, lower);
            mpz_add_ui(upper, upper, sample ? 1ul << (sample * 7) : 0);
            if (sample == 1 && bits) {
                mpz_set_ui(upper, 0);
                mpz_setbit(upper, bits);
                mpz_sub_ui(lower, upper, 1);
            }
            uint64_t a[4] = {0}, b[4] = {0};
            size_t na, nb;
            mpz_export(a, &na, -1, sizeof(uint64_t), 0, 0, lower);
            mpz_export(b, &nb, -1, sizeof(uint64_t), 0, 0, upper);
            for (size_t k = 0; k < sizeof(precisions) / sizeof(*precisions); ++k) {
                size_t p = precisions[k];
                mpfr_set_prec(low, p);
                mpfr_set_prec(high, p);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    mpfr_set_z_2exp(low, lower, -(mpfr_exp_t)bits, MPFR_RNDN);
                    mpfr_set_z_2exp(high, upper, -(mpfr_exp_t)bits, MPFR_RNDN);
                    if (negative) {
                        mpfr_neg(low, low, MPFR_RNDN);
                        mpfr_neg(high, high, MPFR_RNDN);
                    }
                    numf_t *value = NULL;
                    int status = numf_round_interval_words(a, b, na > nb ? na : nb, -(int64_t)bits,
                                                            negative, p, &value);
                    require(status == (int)mpfr_equal_p(low, high));
                    if (status)
                        equal(value, low, p);
                    else
                        require(value == NULL);
                    numf_free(value);
                }
            }
        }
    }
    context = "wide interval midpoint neighbours, canonical carry, leading zeros and unchanged sources";
    const size_t wide_precisions[] = {129, 130, 255, 256, 257, 511, 512, 513, 1024, 4096, 6656, 8192};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int original_rounding = fegetround();
    for (size_t k = 0; k < sizeof(wide_precisions) / sizeof(*wide_precisions); ++k) {
        size_t p = wide_precisions[k];
        mpfr_set_prec(low, p);
        mpfr_set_prec(high, p);
        for (unsigned sample = 0; sample < 24; ++sample) {
            size_t drop = 128 + sample % 65;
            mpz_urandomb(lower, random, p);
            mpz_setbit(lower, p - 1);
            if (!(sample % 4)) {
                mpz_set_ui(lower, 0);
                mpz_setbit(lower, p);
                mpz_sub_ui(lower, lower, 1);
            }
            mpz_mul_2exp(lower, lower, drop);
            mpz_setbit(lower, drop - 1);
            mpz_add_ui(lower, lower, sample % 5);
            mpz_sub_ui(lower, lower, 2);
            mpz_add_ui(upper, lower, sample % 3);
            uint64_t a[134] = {0}, b[134] = {0}, saved_a[134], saved_b[134];
            size_t na, nb;
            mpz_export(a, &na, -1, sizeof(uint64_t), 0, 0, lower);
            mpz_export(b, &nb, -1, sizeof(uint64_t), 0, 0, upper);
            memcpy(saved_a, a, sizeof(a));
            memcpy(saved_b, b, sizeof(b));
            for (size_t m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
                require(fesetround(modes[m]) == 0);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    mpfr_set_z_2exp(low, lower, -(mpfr_exp_t)p, MPFR_RNDN);
                    mpfr_set_z_2exp(high, upper, -(mpfr_exp_t)p, MPFR_RNDN);
                    if (negative) {
                        mpfr_neg(low, low, MPFR_RNDN);
                        mpfr_neg(high, high, MPFR_RNDN);
                    }
                    numf_t *value = NULL;
                    int status = numf_round_interval_words(a, b, 134, -(int64_t)p, negative, p, &value);
                    require(status == (int)mpfr_equal_p(low, high));
                    if (status)
                        equal(value, low, p);
                    else
                        require(value == NULL);
                    require(!memcmp(a, saved_a, sizeof(a)) && !memcmp(b, saved_b, sizeof(b)));
                    require(fegetround() == modes[m]);
                    numf_free(value);
                }
            }
        }
    }
    require(fesetround(original_rounding) == 0);
    mpfr_clears(low, high, (mpfr_ptr)0);
    mpz_clears(lower, upper, NULL);
    gmp_randclear(random);
}

static void accumulated_words(void)
{
    context = "fixed-width shared accumulation preserves guards, carry, borrow and exact aliases";
    require(!num_integer_accumulate_words(NULL, NULL, 0, false));
    require(!num_integer_accumulate_words(NULL, NULL, 0, true));
    mpz_t a, b, expected, actual;
    mpz_inits(a, b, expected, actual, NULL);
    uint64_t state = 1332;
    for (size_t count = 1; count <= 17; ++count) {
        for (unsigned sample = 0; sample < 32; ++sample) {
            uint64_t original[17], right[17], left[19];
            for (size_t i = 0; i < count; ++i) {
                state = state * UINT64_C(6364136223846793005) + 1;
                original[i] = sample % 8 == 0 ? UINT64_MAX : sample % 8 == 1 ? 0 : state;
                state = state * UINT64_C(6364136223846793005) + 1;
                right[i] = sample % 8 == 0 ? 1 : sample % 8 == 1 ? UINT64_MAX : state;
            }
            for (unsigned subtract = 0; subtract < 2; ++subtract) {
                for (unsigned alias = 0; alias < 2; ++alias) {
                    memcpy(left + 1, original, count * sizeof(uint64_t));
                    left[0] = left[count + 1] = UINT64_C(0xab7385cd147e2f96);
                    const uint64_t *operand = alias ? left + 1 : right;
                    mpz_import(a, count, -1, sizeof(uint64_t), 0, 0, left + 1);
                    mpz_import(b, count, -1, sizeof(uint64_t), 0, 0, operand);
                    if (subtract)
                        mpz_sub(expected, a, b);
                    else
                        mpz_add(expected, a, b);
                    mpz_fdiv_q_2exp(actual, expected, count * 64);
                    uint64_t carry = mpz_sgn(actual) != 0;
                    require(num_integer_accumulate_words(left + 1, operand, count, subtract) == carry);
                    require(left[0] == UINT64_C(0xab7385cd147e2f96) &&
                            left[count + 1] == UINT64_C(0xab7385cd147e2f96));
                    mpz_fdiv_r_2exp(expected, expected, count * 64);
                    mpz_import(actual, count, -1, sizeof(uint64_t), 0, 0, left + 1);
                    require(!mpz_cmp(actual, expected));
                }
            }
        }
    }
    mpz_clears(a, b, expected, actual, NULL);
}

static void shifted_sums(void)
{
    context = "fused word alignment and addition preserves every source bit and output guard";
    require(!num_integer_add_shifted_words(NULL, NULL, NULL, 0, 1));
    require(!num_integer_subtract_shifted_words(NULL, NULL, NULL, 0, 1, false));
    require(!num_integer_subtract_shifted_words(NULL, NULL, NULL, 0, 1, true));
    mpz_t a, b, expected, actual, difference;
    mpz_inits(a, b, expected, actual, difference, NULL);
    mpfr_t rounded;
    mpfr_init2(rounded, 2);
    uint64_t state = 1392;
    for (size_t count = 1; count <= 128; ++count) {
        for (unsigned shift = 1; shift < 64; ++shift) {
            for (unsigned sample = 0; sample < 6; ++sample) {
                uint64_t high[128], low[128], output[130], saved_right[128];
                for (size_t i = 0; i < count; ++i) {
                    state = state * UINT64_C(6364136223846793005) + 1;
                    high[i] = sample == 0 ? UINT64_MAX : sample == 1 ? 0 : state;
                    state = state * UINT64_C(6364136223846793005) + 1;
                    low[i] = sample == 0 ? UINT64_MAX : sample == 1 ? 0 : state;
                }
                const uint64_t *right = sample == 5 ? high : low;
                memcpy(saved_right, right, count * sizeof(*right));
                mpz_import(a, count, -1, sizeof(uint64_t), 0, 0, high);
                mpz_import(b, count, -1, sizeof(uint64_t), 0, 0, right);
                mpz_mul_2exp(expected, a, shift);
                mpz_add(expected, expected, b);
                output[0] = output[count + 1] = UINT64_C(0x1ea184bd75ca936f);
                uint64_t carry = num_integer_add_shifted_words(output + 1, high, right, count, shift);
                require(output[0] == UINT64_C(0x1ea184bd75ca936f) &&
                        output[count + 1] == UINT64_C(0x1ea184bd75ca936f));
                mpz_import(actual, count, -1, sizeof(uint64_t), 0, 0, output + 1);
                mpz_set_ui(b, carry);
                mpz_mul_2exp(b, b, count * 64);
                mpz_add(actual, actual, b);
                require(!mpz_cmp(expected, actual));
                mpz_import(actual, count, -1, sizeof(uint64_t), 0, 0, high);
                require(!mpz_cmp(actual, a));
                for (unsigned reverse = 0; reverse < 2; ++reverse) {
                    mpz_mul_2exp(difference, a, shift);
                    mpz_import(actual, count, -1, sizeof(uint64_t), 0, 0, right);
                    if (reverse)
                        mpz_sub(difference, actual, difference);
                    else
                        mpz_sub(difference, difference, actual);
                    mpz_fdiv_r_2exp(difference, difference, 64 * (count + 1));
                    uint64_t top = num_integer_subtract_shifted_words(output + 1, high, right, count,
                                                                        shift, reverse);
                    require(output[0] == UINT64_C(0x1ea184bd75ca936f) &&
                            output[count + 1] == UINT64_C(0x1ea184bd75ca936f));
                    mpz_import(actual, count, -1, sizeof(uint64_t), 0, 0, output + 1);
                    mpz_set_ui(b, top);
                    mpz_mul_2exp(b, b, count * 64);
                    mpz_add(actual, actual, b);
                    require(!mpz_cmp(difference, actual));
                    require(!memcmp(right, saved_right, count * sizeof(*right)));
                }
                if ((shift & 7) == 1 && !(sample & 1)) {
                    size_t p = count * 64;
                    mpfr_set_prec(rounded, p);
                    for (unsigned negative = 0; negative < 2; ++negative) {
                        numf_t *x = numf_from_words(high, count, shift, negative, p);
                        numf_t *y = numf_from_words(right, count, 0, negative, p);
                        numf_t *sum = x && y ? numf_binary(x, y, NUMF_ADD, p) : NULL;
                        mpfr_set_z(rounded, expected, MPFR_RNDN);
                        if (negative)
                            mpfr_neg(rounded, rounded, MPFR_RNDN);
                        equal(sum, rounded, p);
                        mpz_import(actual, count, -1, sizeof(uint64_t), 0, 0, high);
                        require(!mpz_cmp(actual, a));
                        numf_free(x);
                        numf_free(y);
                        numf_free(sum);
                    }
                }
            }
        }
    }
    mpfr_clear(rounded);
    mpz_clears(a, b, expected, actual, difference, NULL);
}

static void pair_sum_carries(void)
{
    context = "two-word sums retain their third word, exact cancellation, signs and input aliases";
    const uint64_t patterns[][2] = {
        {UINT64_MAX, UINT64_MAX},
        {1, UINT64_C(0x8000000000000000)},
        {UINT64_C(0xfffffffffffffffd), UINT64_C(0x7fffffffffffffff)},
        {UINT64_C(0x9e3779b97f4a7c15), UINT64_C(0x16ab891c750dfe31)},
    };
    const unsigned gaps[] = {0, 1, 2, 31, 63};
    const size_t precisions[] = {1, 53, 64, 65, 96, 106, 127, 128, 129, 192, 256};
    mpz_t integer;
    mpz_init(integer);
    mpfr_t references[2], expected;
    mpfr_inits2(128, references[0], references[1], expected, (mpfr_ptr)0);
    for (size_t pattern = 0; pattern < sizeof(patterns) / sizeof(*patterns); ++pattern) {
        for (size_t gap = 0; gap < sizeof(gaps) / sizeof(*gaps); ++gap) {
            for (unsigned signs = 0; signs < 4; ++signs) {
                numf_t *operands[2];
                for (unsigned i = 0; i < 2; ++i) {
                    const uint64_t *words = patterns[(pattern + i) % (sizeof(patterns) / sizeof(*patterns))];
                    int64_t scale = i ? -(int64_t)gaps[gap] : 0;
                    bool negative = (signs >> i) & 1;
                    operands[i] = numf_from_words(words, 2, scale, negative, 128);
                    mpz_import(integer, 2, -1, sizeof(uint64_t), 0, 0, words);
                    mpfr_set_z_2exp(references[i], integer, scale, MPFR_RNDN);
                    if (negative)
                        mpfr_neg(references[i], references[i], MPFR_RNDN);
                    require(operands[i] != NULL);
                }
                for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                    size_t precision = precisions[p];
                    mpfr_set_prec(expected, precision);
                    for (numf_operation_t operation = NUMF_ADD; operation <= NUMF_SUBTRACT; ++operation) {
                        for (unsigned alias = 0; alias < 3; ++alias) {
                            unsigned left = alias == 2, right = alias != 1;
                            if (operation == NUMF_ADD)
                                mpfr_add(expected, references[left], references[right], MPFR_RNDN);
                            else
                                mpfr_sub(expected, references[left], references[right], MPFR_RNDN);
                            numf_t *value = numf_binary(operands[left], operands[right], operation, precision);
                            equal(value, expected, precision);
                            numf_free(value);
                        }
                    }
                }
                equal(operands[0], references[0], 128);
                equal(operands[1], references[1], 128);
                numf_free(operands[0]);
                numf_free(operands[1]);
            }
        }
    }
    mpfr_clears(references[0], references[1], expected, (mpfr_ptr)0);
    mpz_clear(integer);
}

/* Vary retained/omitted numerator words, normalisation and binade carries against exact MPFR operands. */
static void bounded_denominator_quotients(void)
{
    context = "bounded two-word denominators preserve every discarded numerator bit";
    const size_t precisions[] = {1, 7, 53, 64, 106, 120, 128, 129, 136, 144, 192, 256, 257};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpfr_t left, right, expected;
    mpfr_init2(left, 384); mpfr_init2(right, 384); mpfr_init2(expected, 1);
    mpz_t integer_value;
    mpz_init(integer_value);
    uint64_t state = UINT64_C(0xd83b6ad91823c79f);
    for (unsigned leading = 0; leading < 64; ++leading) {
        require(!fesetround(modes[leading / 16]));
        uint64_t denominator[2] = {UINT64_MAX, UINT64_MAX >> leading};
        numf_view_t b = {.words = denominator, .count = 2, .scale = -10000};
        mpz_import(integer_value, 2, -1, sizeof(uint64_t), 0, 0, denominator);
        mpfr_set_z_2exp(right, integer_value, b.scale, MPFR_RNDN);
        for (size_t count = 1; count <= 5; ++count) {
            uint64_t words[5];
            for (size_t i = 0; i < count; ++i) {
                state = state * UINT64_C(6364136223846793005) + 1;
                words[i] = state | 1;
            }
            numf_view_t a = {.words = words, .count = count, .scale = 10000, .negative = (leading & 1) != 0};
            mpz_import(integer_value, count, -1, sizeof(uint64_t), 0, 0, words);
            if (a.negative) mpz_neg(integer_value, integer_value);
            mpfr_set_z_2exp(left, integer_value, a.scale, MPFR_RNDN);
            for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
                mpfr_set_prec(expected, precisions[p]);
                mpfr_div(expected, left, right, MPFR_RNDN);
                numf_t *actual = numf_binary_views(&a, &b, NUMF_DIVIDE, precisions[p]);
                equal(actual, expected, precisions[p]);
                require(fegetround() == modes[leading / 16]);
                numf_free(actual);
            }
        }
    }
    require(!fesetround(previous));
    mpz_clear(integer_value); mpfr_clears(left, right, expected, (mpfr_ptr)0);
}

/* Independently rounded native ratios cover zero, full-width words, dyadic factors and every host mode. */
static void word_ratio_rounding(void)
{
    context = "native unsigned ratios retain canonical words and one final rounding";
    const size_t precisions[] = {1, 53, 64, 65, 106, 128, 256, 1024, 6656};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    mpfr_t a, b, expected;
    mpfr_init2(a, 64); mpfr_init2(b, 64); mpfr_init2(expected, 64);
    uint64_t state = UINT64_C(0xf5c824aa798d314b);
    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]));
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            mpfr_set_prec(expected, precisions[p]);
            for (unsigned sample = 0; sample < 32; ++sample) {
                state = state * UINT64_C(6364136223846793005) + 1;
                uint64_t numerator = sample == 0 ? 0 : sample == 1 ? UINT64_MAX : state;
                state = state * UINT64_C(6364136223846793005) + 1;
                uint64_t denominator = sample < 2 ? 1 : sample == 2 ? UINT64_MAX : state | 1;
                if (sample >= 16) denominator = UINT64_C(1) << (sample * 3 % 64);
                mpfr_set_ui(a, numerator, MPFR_RNDN); mpfr_set_ui(b, denominator, MPFR_RNDN);
                mpfr_div(expected, a, b, MPFR_RNDN);
                numf_t *actual = numf_word_quotient(numerator, denominator, precisions[p]);
                equal(actual, expected, precisions[p]);
                require(fegetround() == modes[mode]);
                numf_free(actual);
            }
        }
    }
    errno = 0;
    require(!numf_word_quotient(1, 0, 53) && errno == EDOM);
    errno = 0;
    require(!numf_word_quotient(1, 1, 0) && errno == EINVAL);
    require(!fesetround(previous));
    mpfr_clears(a, b, expected, (mpfr_ptr)0);
}

static void word_quotients(void)
{
    context = "short shared word division preserves guards, leading zeros, remainders and exact aliases";
    require(!num_integer_divide_word_span(NULL, NULL, 0, 1));
    const uint64_t divisors[] = {1, 2, 3, 5, 63, 64, 65, 127, 65535, 65536, UINT64_C(1) << 63,
                                 (UINT64_C(1) << 63) + 1, UINT64_MAX};
    mpz_t source, divisor, quotient, remainder, actual;
    mpz_inits(source, divisor, quotient, remainder, actual, NULL);
    uint64_t state = 1335;
    for (size_t count = 1; count <= 17; ++count) {
        for (unsigned sample = 0; sample < 16; ++sample) {
            uint64_t input[17], output[19];
            for (size_t i = 0; i < count; ++i) {
                state = state * UINT64_C(6364136223846793005) + 1;
                input[i] = sample % 4 == 0 ? UINT64_MAX : sample % 4 == 1 ? 0 : state;
            }
            for (size_t d = 0; d < sizeof(divisors) / sizeof(*divisors); ++d) {
                mpz_import(source, count, -1, sizeof(uint64_t), 0, 0, input);
                mpz_set_ui(divisor, divisors[d]);
                mpz_fdiv_qr(quotient, remainder, source, divisor);
                for (unsigned alias = 0; alias < 2; ++alias) {
                    memcpy(output + 1, input, count * sizeof(uint64_t));
                    output[0] = output[count + 1] = UINT64_C(0xab7385cd147e2f96);
                    uint64_t rest = num_integer_divide_word_span(output + 1, alias ? output + 1 : input,
                                                                  count, divisors[d]);
                    require(rest == mpz_get_ui(remainder));
                    require(output[0] == UINT64_C(0xab7385cd147e2f96) &&
                            output[count + 1] == UINT64_C(0xab7385cd147e2f96));
                    mpz_import(actual, count, -1, sizeof(uint64_t), 0, 0, output + 1);
                    require(!mpz_cmp(actual, quotient));
                }
            }
        }
    }
    mpz_clears(source, divisor, quotient, remainder, actual, NULL);
}

static void shifts(void)
{
    context = "shared shifts retain exact output capacity and guard/sticky bits";
    uint64_t input[] = {UINT64_C(0x8000000000000001), UINT64_C(0x9e3779b97f4a7c15), UINT64_MAX};
    number_integer_view_t view = {.words = input, .count = 3};
    mpz_t source, expected, actual, low;
    mpz_inits(source, expected, actual, low, NULL);
    mpz_import(source, 3, -1, sizeof(uint64_t), 0, 0, input);
    for (size_t drop = 0; drop <= 257; ++drop) {
        uint64_t output[5];
        for (size_t i = 0; i < 5; ++i)
            output[i] = UINT64_C(0xabcdef1234567890);
        bool guard, sticky;
        size_t used = num_integer_shift_right_words(output + 1, &view, drop, &guard, &sticky);
        require(used != SIZE_MAX);
        size_t capacity = drop / 64 >= 3 ? 0 : 3 - drop / 64;
        require(output[0] == UINT64_C(0xabcdef1234567890) &&
                output[capacity + 1] == UINT64_C(0xabcdef1234567890));
        mpz_fdiv_q_2exp(expected, source, drop);
        mpz_import(actual, used, -1, sizeof(uint64_t), 0, 0, output + 1);
        require(!mpz_cmp(actual, expected));
        require(guard == (drop && mpz_tstbit(source, drop - 1)));
        mpz_fdiv_r_2exp(low, source, drop ? drop - 1 : 0);
        require(sticky == (mpz_sgn(low) != 0));
    }
    for (size_t added = 0; added <= 257; ++added) {
        uint64_t output[11];
        for (size_t i = 0; i < 11; ++i)
            output[i] = UINT64_C(0xabcdef1234567890);
        size_t capacity = view.count + added / 64 + (added % 64 != 0);
        size_t used = num_integer_shift_left_words(output + 1, &view, added);
        require(used != SIZE_MAX);
        require(output[0] == UINT64_C(0xabcdef1234567890) &&
                output[capacity + 1] == UINT64_C(0xabcdef1234567890));
        mpz_mul_2exp(expected, source, added);
        mpz_import(actual, used, -1, sizeof(uint64_t), 0, 0, output + 1);
        require(!mpz_cmp(actual, expected));
    }
    context = "right shifts write only significant words, including a disappearing high word and downward aliases";
    for (size_t n = 1; n <= 8; ++n) {
        for (unsigned top = 0; top < 64; ++top) {
            uint64_t words[8], output[10];
            for (size_t i = 0; i < n; ++i)
                words[i] = UINT64_C(0x9e3779b97f4a7c15) * (i + 1);
            words[n - 1] = UINT64_C(1) << top;
            number_integer_view_t span = {.words = words, .count = n};
            mpz_import(source, n, -1, sizeof(uint64_t), 0, 0, words);
            for (size_t drop = 1; drop <= n * 64 + 1; ++drop) {
                for (size_t i = 0; i < sizeof(output) / sizeof(*output); ++i)
                    output[i] = UINT64_C(0xabcdef1234567890);
                size_t used = num_integer_shift_right_words(output + 1, &span, drop, NULL, NULL);
                require(used != SIZE_MAX && used <= n);
                require(output[0] == UINT64_C(0xabcdef1234567890) &&
                        output[used + 1] == UINT64_C(0xabcdef1234567890));
                mpz_fdiv_q_2exp(expected, source, drop);
                mpz_import(actual, used, -1, sizeof(uint64_t), 0, 0, output + 1);
                require(!mpz_cmp(actual, expected));
                memcpy(output + 1, words, n * sizeof(uint64_t));
                number_integer_view_t aliased = {.words = output + 1, .count = n};
                size_t in_place = num_integer_shift_right_words(output + 1, &aliased, drop, NULL, NULL);
                mpz_import(actual, in_place, -1, sizeof(uint64_t), 0, 0, output + 1);
                require(in_place == used && !mpz_cmp(actual, expected));
            }
        }
    }
    mpz_clears(source, expected, actual, low, NULL);
}

static void fixture_destroy(number_t *number)
{
    void *payload = num_payload(number);
    num_scope_forget(payload);
    numf_free(payload);
    *number = (number_t){0};
}

static const number_backend_t precision_fixture = {.kind = NUMBER_FLOAT, .destroy = fixture_destroy};

/* All partial two-word result budgets share exact source references even at extreme common scales. */
static void owner_pair_quotients(void)
{
    context = "owning two-word quotient normalisation, signs and extreme exponent cancellation";
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const int64_t offsets[] = {0, INT64_MIN + 1024, INT64_MAX - 1024};
    int saved = fegetround();
    mpz_t integer;
    mpz_init(integer);
    mpfr_t reference[2], expected[2];
    mpfr_inits2(128, reference[0], reference[1], expected[0], expected[1], (mpfr_ptr)0);
    for (unsigned shape = 0; shape < 64; ++shape) {
        uint64_t words[2][2] = {
            {UINT64_C(0x7c3a619eb2805df1) ^ (uint64_t)shape << 17, UINT64_C(0x9a6845d32178ebcf) >> shape},
            {UINT64_C(0xd5138b9627ac40ef) ^ (uint64_t)shape << 23,
                UINT64_C(0xe1367b9d24a58fc3) >> ((shape * 17 + 23) % 64)},
        };
        for (unsigned signs = 0; signs < 4; ++signs) {
            for (unsigned side = 0; side < 2; ++side) {
                mpz_import(integer, 2, -1, sizeof(uint64_t), 0, 0, words[side]);
                if ((signs >> side) & 1)
                    mpz_neg(integer, integer);
                mpfr_set_z_2exp(reference[side], integer, side ? 32 : -17, MPFR_RNDN);
            }
            for (size_t offset = 0; offset < sizeof(offsets) / sizeof(*offsets); ++offset) {
                numf_t *input[2] = {
                    numf_from_words(words[0], 2, offsets[offset] - 17, signs & 1, 128),
                    numf_from_words(words[1], 2, offsets[offset] + 32, signs & 2, 128),
                };
                require(input[0] && input[1]);
                for (size_t precision = 65; precision <= 120; ++precision) {
                    for (unsigned side = 0; side < 2; ++side) {
                        mpfr_set_prec(expected[side], precision);
                        mpfr_div(expected[side], reference[side], reference[!side], MPFR_RNDN);
                    }
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        require(!fesetround(modes[mode]));
                        for (unsigned side = 0; side < 2; ++side) {
                            numf_t *value = numf_binary(input[side], input[!side], NUMF_DIVIDE, precision);
                            equal(value, expected[side], precision);
                            numf_free(value);
                        }
                        require(fegetround() == modes[mode]);
                    }
                }
                for (unsigned side = 0; side < 2; ++side) {
                    numf_view_t view;
                    require(numf_borrow(input[side], &view) && view.count == 2 && view.precision == 128 &&
                            view.scale == offsets[offset] + (side ? 32 : -17) &&
                            view.negative == (((signs >> side) & 1) != 0) &&
                            !memcmp(view.words, words[side], sizeof(words[side])));
                    numf_free(input[side]);
                }
            }
        }
    }
    require(!fesetround(saved));
    mpfr_clears(reference[0], reference[1], expected[0], expected[1], (mpfr_ptr)0);
    mpz_clear(integer);
}

static void precision_policy(void)
{
    context = "public defaults and representation-dispatched transactional precision";
    size_t previous = num_get_default_prec_bits();
    for (size_t digits = 1; digits <= 10000; ++digits) {
        require(!num_set_default_prec_digits(digits));
        require(num_get_default_prec_digits() == digits);
    }
    require(!num_set_default_prec_digits(24) && num_get_default_prec_bits() == 80);
    require(num_set_default_prec_bits(0) == -1 && num_get_default_prec_bits() == 80);
    require(num_set_default_prec_digits(0) == -1 && num_get_default_prec_bits() == 80);
    require(num_set_default_prec_bits(SIZE_MAX) == -1 && num_get_default_prec_bits() == 80);
    number_t exact = num_create_from_frac(5, 7);
    require(!num_get_prec_bits(exact) && !num_get_prec_digits(exact));
    require(num_get_effective_prec_bits(exact) == 80);
    require(!num_set_prec_digits(&exact, 1) && num_is_exact(exact));
    char *text = num_to_c_string(exact);
    require(text && !strcmp(text, "5/7"));
    free(text);
    num_destroy(&exact);
    require(num_set_prec_bits(NULL, 80) == -1);
    NUM_SCOPE(scope);
    require(scope != NULL);
    uint64_t bits[] = {UINT64_MAX, UINT64_MAX, UINT64_MAX};
    number_t value = num_wrap(numf_from_words(bits, 3, -64, false, 192), &precision_fixture);
    require(num_is_valid(value) && num_scope_register(value));
    require(num_get_prec_bits(value) == 192);
    require(!num_set_prec_digits(&value, 24) && num_get_prec_bits(value) == 80 && num_get_prec_digits(value) == 24);
    require(num_set_prec_bits(&value, 0) == -1 && num_get_prec_bits(value) == 80);
    require(!num_set_prec_bits(&value, 512) && num_get_prec_bits(value) == 512);
    num_scope_view_t state;
    require(num_scope_inspect(scope, &state) && state.owned_values == 1);
    num_destroy(&value);
    require(num_scope_inspect(scope, &state) && !state.owned_values);
    require(!num_set_default_prec_bits(previous));
}

static void integrality_queries(void)
{
    context = "integrality inspects ordinary canonical storage without changing metadata or the floating environment";
    static const size_t precisions[] = {1, 7, 53, 64, 106, 128, 256, 1024, 4096};
    static const int64_t scales[] = {INT64_MIN, -1000, -65, -1, 0, 1, 65, INT64_MAX - 129};
    static const uint64_t words[] = {1, 3};
    size_t previous = num_get_default_prec_bits();
    int rounding = fegetround();
    require(!numf_is_integer(NULL));
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        for (unsigned sign = 0; sign < 2; ++sign) {
            numf_t *zero = numf_from_words(NULL, 0, 0, sign != 0, precisions[p]);
            require(zero != NULL);
            errno = E2BIG;
            require(numf_is_integer(zero) && errno == E2BIG);
            numf_free(zero);
            for (size_t i = 0; i < sizeof(scales) / sizeof(*scales); ++i) {
                numf_t *value = numf_from_words(words, 2, scales[i], sign != 0, precisions[p]);
                require(value != NULL);
                numf_view_t before, after;
                require(numf_borrow(value, &before));
                errno = E2BIG;
                require(numf_is_integer(value) == (before.scale >= 0) && errno == E2BIG);
                require(numf_borrow(value, &after) && before.words == after.words && before.count == after.count &&
                        before.scale == after.scale && before.negative == after.negative &&
                        before.precision == after.precision && before.qfloat == after.qfloat);
                numf_free(value);
            }
        }
        const numf_t *identity = num_payload(&NUM_PI);
        numf_t *snapshot = numf_constant_work(NUMF_CONST_PI, precisions[p]);
        require(identity && snapshot);
        errno = E2BIG;
        require(!numf_is_integer(identity) && !numf_is_integer(snapshot) && errno == E2BIG);
        numf_free(snapshot);
    }
    require(previous == num_get_default_prec_bits() && rounding == fegetround());
}


static void general_root_extents(void)
{
    context = "general real root scaling preserves extreme exponents, signed zero and the exact rounding witness";
    static const size_t precisions[] = {1, 7, 53, 106, 256, 1024};
    static const unsigned long degrees[] = {4, 5, 7, 16, 31, 100};
    static const int64_t scales[] = {INT64_MIN, INT64_MIN + 1, -10001, -513, -1, 0, 1,
                                     1025, 100000, INT64_MAX - 200};
    mpfr_exp_t old_min = mpfr_get_emin(), old_max = mpfr_get_emax();
    require(!mpfr_set_emin(MPFR_EMIN_MIN) && !mpfr_set_emax(MPFR_EMAX_MAX));
    uint64_t word = 17;
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        mpfr_t expected;
        mpfr_init2(expected, precisions[p]);
        for (size_t d = 0; d < sizeof(degrees) / sizeof(*degrees); ++d) {
            for (size_t i = 0; i < sizeof(scales) / sizeof(*scales); ++i) {
                numf_t *value = numf_from_words(&word, 1, scales[i], false, precisions[p]);
                numf_view_t view;
                require(value && numf_borrow(value, &view) && view.count == 1);
                int residue = (int)(view.scale % (int64_t)degrees[d]);
                if (residue < 0)
                    residue += (int)degrees[d];
                int64_t exponent = (int64_t)(((__int128)view.scale - residue) / degrees[d]);
                /* The scaled radicand can exceed the result precision; retain it exactly before taking its root. */
                mpfr_t source;
                mpfr_init2(source, 64 + degrees[d]);
                mpfr_set_uj(source, view.words[0], MPFR_RNDN);
                mpfr_mul_2ui(source, source, (unsigned)residue, MPFR_RNDN);
                mpfr_rootn_ui(expected, source, degrees[d], MPFR_RNDN);
                mpfr_mul_2si(expected, expected, exponent, MPFR_RNDN);
                numf_t *result = numf_root(value, degrees[d], precisions[p]);
                equal(result, expected, precisions[p]);
                numf_free(result);
                numf_free(value);
                mpfr_clear(source);
            }
        }
        mpfr_clear(expected);
    }
    require(!mpfr_set_emin(old_min) && !mpfr_set_emax(old_max));
}

int main(int argc, char **argv)
{
    if (argc > 1 && !strcmp(argv[1], "half_power_extents")) {
        half_power_extents();
        printf("PASS half-integer power exponent extents: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "ownership")) {
        owner_allocation_lifetimes();
        metadata_boundaries();
        printf("PASS numerical ownership boundaries: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "owned_scaling")) {
        owned_scaling();
        printf("PASS isolated owned scaling: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "inline_scaling")) {
        inline_scaling();
        printf("PASS isolated inline scaling: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "qfloat_capture")) {
        qfloat_capture();
        printf("PASS isolated qfloat capture: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "arithmetic")) {
        arithmetic();
        printf("PASS isolated classified arithmetic: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "ordinary_metadata")) {
        ordinary_metadata();
        printf("PASS isolated ordinary metadata: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "bounded_quotients")) {
        bounded_denominator_quotients();
        printf("PASS isolated bounded denominator quotients: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "wide_quotients")) {
        quotient_exponents();
        prepared_quotients();
        equal_significand_quotients();
        wide_quotients();
        printf("PASS isolated wide quotient rounding: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "bounded_norms")) {
        bounded_norms();
        bounded_norm_spans();
        printf("PASS isolated exact bounded norms: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "pair_anchors")) {
        paired_anchor_grid();
        printf("PASS isolated paired dyadic anchors: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "log_anchors")) {
        logarithm_anchor_grid();
        printf("PASS isolated logarithm dyadic anchors: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "word_ratios")) {
        word_ratio_rounding();
        printf("PASS isolated word-ratio rounding: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "short_roots")) {
        short_roots();
        printf("PASS isolated short-source roots: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "upper_products")) {
        upper_products();
        printf("PASS isolated upper products: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "root_midpoints")) {
        root_midpoints();
        printf("PASS isolated square-root midpoint neighbours: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "differential")) {
        differential();
        printf("PASS isolated finite differential rounding: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "arithmetic_boundaries")) {
        arithmetic_boundaries();
        printf("PASS isolated arithmetic boundaries: %zu assertions\n", assertions);
        return 0;
    }
    if (argc > 1 && !strcmp(argv[1], "owner_quotients")) {
        owner_pair_quotients();
        printf("PASS isolated owning two-word quotients: %zu assertions\n", assertions);
        return 0;
    }
    owner_allocation_lifetimes();
    half_power_extents();
    accumulated_words();
    integrality_queries();
    general_root_extents();
    shifted_sums();
    pair_sum_carries();
    word_quotients();
    word_ratio_rounding();
    bounded_denominator_quotients();
    shifts();
    boundaries();
    metadata_boundaries();
    ordinary_metadata();
    rounding_exponents();
    differential();
    qfloat_capture();
    rectangular_products();
    rectangular_midpoints();
    arithmetic();
    dispatch_rounding_modes();
    native_double_rounding();
    native_precision_boundary();
    word_division();
    pair_quotients();
    word_division_controls();
    upper_products();
    bounded_arithmetic();
    quotient_exponents();
    prepared_quotients();
    equal_significand_quotients();
    near_quotients();
    owner_pair_quotients();
    wide_quotients();
    arithmetic_boundaries();
    root_midpoints();
    short_roots();
    bounded_norms();
    bounded_norm_spans();
    paired_anchor_grid();
    logarithm_anchor_grid();
    square_root_constants();
    owned_scaling();
    inline_scaling();
    qfloat_interval_rounding();
    interval_rounding();
    precision_policy();
    printf("PASS finite floating foundations: %zu assertions\n", assertions);
    return 0;
}
