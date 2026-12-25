/**
 * @file test_number_random.c
 * @brief Exact scripted and live checks of configurable-precision uniform sampling.
 *
 * SQL cases select precision, source-bit patterns and independently constructed exact references. Linker-wrapped
 * fixtures exercise endpoints, low bits and unused limb bits without probabilistic assertions. Stateful C checks
 * cover source failure, default-precision changes and numeric-scope ownership; live draws check the public range.
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#include "string-t.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_random.h"
#include "test_number.h"

/* Decode the stored hexadecimal fixture with exact integer arithmetic, independently of random sampling. */
static number_t random_expected_value(const string_t *literal)
{
    const char *text = string_c_str(literal), *point = NULL;
    if (!text || strncmp(text, "0x", 2)) return NUM_NAN;
    number_t result = num_create_from_long(0);
    const char *cursor = text + 2;
    for (; *cursor && *cursor != 'p'; ++cursor) {
        if (*cursor == '.' && !point) { point = cursor; continue; }
        unsigned digit = *cursor >= '0' && *cursor <= '9' ? (unsigned)(*cursor - '0') :
                         *cursor >= 'a' && *cursor <= 'f' ? (unsigned)(*cursor - 'a' + 10) : 16;
        if (digit > 15) { num_destroy(&result); return NUM_NAN; }
        number_t shifted = num_mul_long(result, 16), next = num_add_long(shifted, digit);
        num_destroy(&shifted);
        num_destroy(&result);
        result = next;
    }
    char *end = NULL;
    long exponent = *cursor == 'p' ? strtol(cursor + 1, &end, 10) : 0;
    if (!end || *end) { num_destroy(&result); return NUM_NAN; }
    if (point) exponent -= 4 * (long)(cursor - point - 1);
    number_t scaled = num_ldexp(result, (int)exponent);
    num_destroy(&result);
    return scaled;
}

static void test_num_random_case(const void *data)
{
    const test_database_case_t *row = data;
    size_t precision = 0, saved = num_get_default_prec_bits();
    unsigned pattern = 0;
    bool parsed = fmt_scan(row->input, "{precision} {pattern}", SCAN(precision), SCAN(pattern)) &&
                  precision > 0 && precision <= 10000 && pattern <= 4;
    TEST_ASSERT_TRUE(parsed, "random precision fixture is valid");
    if (!parsed)
        return;
    size_t count = (precision - 1) / 64 + 1;
    uint64_t *limbs = calloc(count, sizeof *limbs);
    TEST_ASSERT_TRUE(limbs != NULL, "allocate scripted multiprecision random bytes");
    if (!limbs)
        return;
    if (pattern == 1) {
        for (size_t i = 0; i < count; ++i)
            limbs[i] = UINT64_MAX;
    } else if (pattern == 2 || pattern == 3) {
        limbs[0] = 1;
        if (pattern == 3)
            limbs[(precision - 1) / 64] |= UINT64_C(1) << ((precision - 1) % 64);
    } else if (pattern == 4 && precision % 64) {
        limbs[count - 1] = UINT64_MAX ^ ((UINT64_C(1) << (precision % 64)) - 1);
    }
    bool ok = num_set_default_prec_bits(precision) == 0;
    number_t expected = random_expected_value(row->expected);
    ok = num_is_finite(expected) && ok;
    test_random_begin(limbs, count * sizeof *limbs);
    number_t result = num_rand();
    size_t consumed = test_random_end();
    ok = ok && consumed == count * sizeof *limbs && num_get_prec_bits(result) == precision &&
         num_is_inexact_real_backend(result) && num_ge(result, NUM_ZERO) && num_lt(result, NUM_ONE);
    if (ok)
        ok = num_eq(result, expected);
    TEST_ASSERT_TRUE(ok, "random number matches every independently expected bit at the requested precision");
    num_destroy(&result);
    num_set_default_prec_bits(saved);
    num_destroy(&expected);
    free(limbs);
}

/* Run exact SQL fixtures and stateful public ownership, range and source-failure checks sequentially. */
void run_number_random_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "number.random", "tests.run_number_random_tests",
                            test_num_random_case);
    size_t saved = num_get_default_prec_bits();
    unsigned char unused = 0;
    test_random_begin(&unused, 0);
    test_random_fail_init(true);
    number_t failed = num_rand();
    TEST_ASSERT_TRUE(test_random_end() == 0 && !num_is_finite(failed) && num_get_prec_bits(failed) == 0,
                     "random number source initialisation failure returns an invalid value");
    num_destroy(&failed);

    num_set_default_prec_bits(512);
    number_t wide = num_rand();
    num_set_default_prec_bits(64);
    number_t narrow = num_rand();
    TEST_ASSERT_TRUE(num_get_prec_bits(wide) == 512 && num_get_prec_bits(narrow) == 64 &&
                     num_is_finite(wide) && num_is_finite(narrow),
                     "changing the default precision changes new draws and preserves existing random values");
    num_destroy(&wide);
    num_destroy(&narrow);

    num_scope_t *scope = num_scope_enter();
    number_t scoped = num_rand();
    number_t detached = num_scope_detach(scoped);
    num_scope_leave(&scope);
    TEST_ASSERT_TRUE(num_is_finite(detached) && num_get_prec_bits(detached) == 64,
                     "random multiprecision values can be detached from their numeric ownership scope");
    num_destroy(&detached);

    size_t retained = num_get_default_prec_bits();
    test_random_begin(&unused, 0);
    int invalid_precision = num_set_default_prec_bits(SIZE_MAX);
    size_t invalid_draws = test_random_end();
    number_t unsupported = num_rand();
    TEST_ASSERT_TRUE(invalid_precision == -1 && invalid_draws == 0 && num_get_default_prec_bits() == retained &&
                     num_is_finite(unsupported) && num_get_prec_bits(unsupported) == retained,
                     "invalid precision is rejected before drawing and preserves the previous usable configuration");
    num_destroy(&unsupported);
    num_set_default_prec_bits(saved);

    bool in_range = true;
    for (unsigned i = 0; i < 64; ++i) {
        number_t value = num_rand();
        in_range = in_range && num_is_finite(value) && num_get_prec_bits(value) == saved &&
                   num_ge(value, NUM_ZERO) && num_lt(value, NUM_ONE);
        num_destroy(&value);
    }
    TEST_ASSERT_TRUE(in_range, "live random numbers retain the configured precision and half-open range");
}
