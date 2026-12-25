/**
 * @file test_observations.c
 * @brief Persistent numerical observations and independent wide-storage comparison checks.
 *
 * Database fixtures supply literal operands and expected native results. Stateful wide fractions,
 * named snapshots and compact extreme exponents test boundaries that need executable construction.
 * Independent MPFR/GMP observations check stored significands and the shared exact comparator.
 * These are ordinary functional tests; no memory-analysis tool or timing baseline is involved.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpfr.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#include "test_numeric_reference.h"
#include "observation_fixtures.h"

static size_t assertions;
static unsigned selected;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL observation case=%u assertion=%zu errno=%d: %s\n",
                selected, assertions, errno, message);
        abort();
    }
}

static void check_recorded(unsigned id)
{
    selected = id;
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned i = 0; i < 4; ++i) {
        require(!fesetround(modes[i]), "select host mode");
        size_t original_precision = num_get_default_prec_bits();
        test_observation_fixture_t fixture = {0};
        require(test_observation_fixture_load(id, &fixture), "load persistent original operand");
        require(num_get_default_prec_bits() == original_precision, "fixture restores construction default");
        char *before = num_to_c_string(fixture.value);
        require(before != NULL, fixture.name);
        require(num_get_sign(fixture.value) == fixture.sign, "recorded numerical sign");
        require(num_get_exponent2(fixture.value) == fixture.exponent, "recorded binary exponent");
        require(num_get_mantissa_bits(fixture.value) == fixture.bits, "recorded canonical significand width");
        uint64_t mantissa = UINT64_C(0xdecafbad01234567);
        bool found = num_get_mantissa_u64(fixture.value, &mantissa);
        require(found == fixture.has_mantissa, "recorded unsigned significand applicability");
        require(mantissa == (found ? fixture.mantissa : UINT64_C(0xdecafbad01234567)),
                "unsigned significand or preserved output");
        require(!num_get_mantissa_u64(fixture.value, NULL), "NULL output rejected");
        char *after = num_to_c_string(fixture.value);
        require(after && !strcmp(before, after), "queries preserve original source");
        free(before); free(after);
        require(fegetround() == modes[i] && num_get_default_prec_bits() == original_precision,
                "queries retain host mode and precision default");
        test_observation_fixture_clear(&fixture);
    }
    require(!fesetround(original_mode), "restore original host mode");
}

static void check_reference(number_t value, mpfr_srcptr expected)
{
    require(num_is_valid(value), "construct independent stored reference operand");
    long exponent = mpfr_zero_p(expected) ? 0 : (long)mpfr_get_exp(expected) - 1;
    require(num_get_exponent2(value) == exponent, "independent leading exponent");
    require(num_get_sign(value) == (mpfr_sgn(expected) > 0) - (mpfr_sgn(expected) < 0),
            "independent numerical sign");
    mpz_t significand;
    mpz_init(significand);
    (void)mpfr_get_z_2exp(significand, expected);
    mpz_abs(significand, significand);
    if (mpz_sgn(significand)) mpz_tdiv_q_2exp(significand, significand, mpz_scan1(significand, 0));
    size_t bits = mpz_sgn(significand) ? mpz_sizeinbase(significand, 2) : 0;
    require(num_get_mantissa_bits(value) == bits, "independent canonical significand width");
    uint64_t mantissa = UINT64_C(0x123456789abcdef0);
    bool found = num_get_mantissa_u64(value, &mantissa), wanted = bits && bits <= 64;
    require(found == wanted, "independent short-significand applicability");
    uint64_t expected_word = 0;
    size_t count = 0;
    if (wanted) mpz_export(&expected_word, &count, -1, sizeof(expected_word), 0, 0, significand);
    require(mantissa == (wanted ? expected_word : UINT64_C(0x123456789abcdef0)),
            "independent unsigned significand or retained output");
    mpz_clear(significand);
}

static void invalid_inputs(void)
{
    selected = 1000;
    number_t invalid = {0};
    uint64_t output = 37;
    require(!num_get_sign(invalid) && !num_get_exponent2(invalid) && !num_get_mantissa_bits(invalid),
            "invalid observations give zero");
    require(!num_get_mantissa_u64(invalid, &output) && output == 37, "invalid output is preserved");
    require(!num_get_mantissa_u64(NUM_PI, NULL), "NULL named output declines before materialisation");
}

static void wide_fractions(void)
{
    selected = 1001;
    static const unsigned powers[] = {1, 15, 16, 31, 32, 63, 64, 65, 127, 128, 129, 255, 512, 1024, 4096};
    for (unsigned i = 0; i < sizeof(powers) / sizeof(*powers); ++i) {
        number_t power = number_shl_floor(NUM_ONE, powers[i]);
        number_t below = num_sub(power, NUM_ONE), above = num_add(power, NUM_ONE);
        number_t values[] = {num_div(NUM_ONE, above), num_div(below, power),
                               num_div(above, power), num_neg(above)};
        long exponents[] = {-(long)powers[i] - 1, -1, 0, (long)powers[i]};
        for (unsigned j = 0; j < 4; ++j) {
            require(num_is_valid(values[j]) && num_get_exponent2(values[j]) == exponents[j],
                    "wide exact power boundary");
            require(!num_get_mantissa_bits(values[j]), "exact storage has no floating significand");
            uint64_t unchanged = 17;
            require(!num_get_mantissa_u64(values[j], &unchanged) && unchanged == 17,
                    "wide exact storage preserves unsigned output");
            num_destroy(values + j);
        }
        num_destroy(&power); num_destroy(&below); num_destroy(&above);
    }
}

static void floating_and_order(void)
{
    selected = 1002;
    static const size_t precisions[] = {2, 7, 53, 64, 106, 128, 256, 1024, 6656};
    static const long exponents[] = {-100000, -1075, -1074, -1022, -64, -1, 0, 1, 64, 1023, 100000};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original_mode = fegetround();
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        mpfr_t reference, neighbour;
        mpfr_init2(reference, precisions[p]); mpfr_init2(neighbour, precisions[p]);
        for (unsigned e = 0; e < sizeof(exponents) / sizeof(*exponents); ++e) {
            mpfr_set_ui_2exp(reference, 1, exponents[e], MPFR_RNDN);
            for (unsigned variant = 0; variant < 6; ++variant) {
                mpfr_set(neighbour, reference, MPFR_RNDN);
                if (variant % 3 == 1) mpfr_nextabove(neighbour);
                if (variant % 3 == 2) mpfr_nextbelow(neighbour);
                if (variant >= 3) mpfr_neg(neighbour, neighbour, MPFR_RNDN);
                number_t value = test_num_from_mpfr(neighbour), anchor = test_num_from_mpfr(reference);
                for (unsigned mode = 0; mode < 4; ++mode) {
                    require(!fesetround(modes[mode]), "select independent comparison mode");
                    check_reference(value, neighbour);
                    int expected = mpfr_cmp(neighbour, reference), actual = num_cmp(value, anchor);
                    require((actual > 0) - (actual < 0) == (expected > 0) - (expected < 0),
                            "shared exact owner comparison agrees with independent reference");
                }
                num_destroy(&value); num_destroy(&anchor);
            }
        }
        mpfr_clear(reference); mpfr_clear(neighbour);
    }
    require(!fesetround(original_mode), "restore independent comparison mode");
}

static void named_snapshots(void)
{
    selected = 1003;
    size_t original = num_get_default_prec_bits();
    static const size_t precisions[] = {53, 128, 512, 1024, 53};
    for (unsigned i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        require(!num_set_default_prec_bits(precisions[i]), "select named precision");
        number_t snapshot = num_const_prec(NUM_PI, precisions[i]);
        mpfr_t expected;
        mpfr_init2(expected, precisions[i]); mpfr_const_pi(expected, MPFR_RNDN);
        check_reference(snapshot, expected);
        require(num_get_sign(NUM_PI) == 1 && num_get_exponent2(NUM_PI) == 1,
                "shared named descriptor remains observable as its cache grows");
        require(num_get_default_prec_bits() == precisions[i], "named observations retain default");
        num_destroy(&snapshot); mpfr_clear(expected);
    }
    require(!num_set_default_prec_bits(original), "restore named precision");
}

static void extreme_scales(void)
{
    selected = 1004;
    uint64_t one = 1;
    static const int64_t scales[] = {INT64_MIN, -1075, INT64_MAX};
    for (unsigned i = 0; i < 3; ++i) {
        number_t value = num_float_publish(numf_from_words(&one, 1, scales[i], false, 128));
        require(num_is_valid(value), "construct compact extreme binary scale");
        if (scales[i] >= LONG_MIN && scales[i] <= LONG_MAX)
            require(num_get_exponent2(value) == (long)scales[i], "extreme leading exponent");
        require(num_get_sign(value) == 1 && num_get_mantissa_bits(value) == 1, "extreme compact significand");
        uint64_t mantissa = 0;
        require(num_get_mantissa_u64(value, &mantissa) && mantissa == 1, "extreme unsigned significand");
        num_destroy(&value);
    }
}

/* Exercise original database values before independent storage and lifetime boundaries. */
int main(void)
{
    const char *selection = getenv("NUMBER_OBSERVATION_CASE");
    unsigned wanted = 0;
    if (selection) {
        char *end = NULL;
        unsigned long parsed = strtoul(selection, &end, 10);
        if (!*selection || *end || !parsed || parsed > UINT_MAX || parsed > 1004)
            require(false, "valid isolated observation identity");
        wanted = (unsigned)parsed;
    }
    if (wanted && wanted < 1000) check_recorded(wanted);
    else if (!wanted) {
        unsigned id = 0;
        for (;;) {
            unsigned next;
            require(test_observation_fixture_next(id, &next), "enumerate retained primary keys");
            if (!next) break;
            id = next; check_recorded(id);
        }
    }
    if (!wanted || wanted == 1000) invalid_inputs();
    if (!wanted || wanted == 1001) wide_fractions();
    if (!wanted || wanted == 1002) floating_and_order();
    if (!wanted || wanted == 1003) named_snapshots();
    if (!wanted || wanted == 1004) extreme_scales();
    printf("PASS %zu numerical observation assertions\n", assertions);
    mpfr_free_cache();
    return 0;
}
