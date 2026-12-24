/**
 * @file test_complex_root_dense.c
 * @brief Exact dense-source complex roots at bounded norm span and scale-gap transitions.
 *
 * Persistent SQL fixtures supply independent source and output precisions, significand patterns and
 * all quadrants. Two wider MPC evaluations check complete coordinate rounding in every hardware mode.
 * Repeating the public operation inside a deliberately small existing temporary workspace checks its
 * ordinary heap fallback and persistent result capture without allocation interception or memory tools.
 */
#include <errno.h>
#include <fenv.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"

static size_t assertions, inspected;
static unsigned selected;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL dense complex root id=%u assertion=%zu errno=%d: %s\n",
                selected, assertions, errno, message);
        exit(1);
    }
}

typedef struct {
    number2_t source;
    number2_t answer;
} root_request_t;

static void *nested_root(void *context)
{
    root_request_t *request = context;
    request->answer = num2_sqrt(request->source);
    return context;
}

static uint64_t next_word(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

static void check(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0);
    size_t precision = (size_t)sqlite3_column_int(row, 1);
    size_t bits = (size_t)sqlite3_column_int(row, 2), count = (bits + 63) / 64;
    int gap = sqlite3_column_int(row, 3), pattern = sqlite3_column_int(row, 4);
    unsigned signs = (unsigned)sqlite3_column_int(row, 5);
    require(bits && bits <= 1088 && precision >= bits && gap >= 0, "bounded persisted dimensions");
    uint64_t words[2][17], state = (UINT64_C(0xa9f31e76b12d4057) ^ selected) | 1;
    unsigned high_bits = (unsigned)((bits - 1) % 64 + 1);
    uint64_t mask = high_bits == 64 ? UINT64_MAX : (UINT64_C(1) << high_bits) - 1;
    number2_t parts[2] = {0};
    mpz_t integer;
    mpz_init(integer);
    mpc_t input, work, expected, wider;
    mpc_init2(input, precision + 512);
    mpc_init2(work, precision + 512);
    mpc_init2(expected, precision);
    mpc_init2(wider, precision);
    require(!num2_set_default_prec_bits(precision), "selected output precision");
    for (unsigned axis = 0; axis < 2; ++axis) {
        for (size_t i = 0; i < count; ++i)
            words[axis][i] = pattern ? UINT64_MAX : next_word(&state);
        words[axis][0] |= 1;
        words[axis][count - 1] = (words[axis][count - 1] & mask) | (UINT64_C(1) << (high_bits - 1));
        int64_t scale = 1 - (int64_t)bits - (axis ? gap : 0);
        bool negative = (signs & (1u << axis)) != 0;
        parts[axis] = num2_float_publish(numf_from_words(words[axis], count, scale, negative, precision));
        require(num2_is_valid(parts[axis]), "exact original dense component");
        mpz_import(integer, count, -1, sizeof(uint64_t), 0, 0, words[axis]);
        if (negative)
            mpz_neg(integer, integer);
        mpfr_set_z_2exp(axis ? mpc_imagref(input) : mpc_realref(input), integer, scale, MPFR_RNDN);
    }
    number2_t source = num2_create_from_parts(parts[0], parts[1]);
    require(num2_is_valid(source), "owning original Cartesian source");
    for (unsigned guard = 0; guard < 2; ++guard) {
        mpc_set_prec(work, precision + (guard ? 512 : 256));
        mpc_sqrt(work, input, MPC_RNDNN);
        mpc_set(guard ? wider : expected, work, MPC_RNDNN);
    }
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(wider)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(wider)), "independent wider agreement");
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    mpfr_t observed;
    mpfr_init2(observed, precision);
    for (unsigned mode = 0; mode < 4; ++mode) {
        require(!fesetround(modes[mode]), "hardware direction");
        for (unsigned nested = 0; nested < 2; ++nested) {
            root_request_t request = {.source = source};
            if (nested)
                require(numf_workspace_run_sized(nested_root, &request, 128) == &request, "nested workspace");
            else
                nested_root(&request);
            require(num2_is_valid(request.answer), "persistent owning root");
            for (unsigned axis = 0; axis < 2; ++axis) {
                number2_t component = axis ? num2_imag_part(request.answer) : num2_real_part(request.answer);
                mpfr_srcptr target = axis ? mpc_imagref(expected) : mpc_realref(expected);
                require(num2_get_prec_bits(component) == precision, "physical output precision");
                require(test_num2_real_to_mpfr(component, observed) && mpfr_equal_p(observed, target),
                        "complete persistent coordinate");
                require(!!mpfr_signbit(observed) == !!mpfr_signbit(target), "coordinate sign");
                num2_destroy(&component);
            }
            num2_destroy(&request.answer);
            require(fegetround() == modes[mode], "hardware direction preserved");
        }
    }
    require(!fesetround(saved_mode), "restore hardware direction");
    mpfr_clear(observed);
    mpc_clear(input); mpc_clear(work); mpc_clear(expected); mpc_clear(wider);
    mpz_clear(integer);
    num2_destroy(&source); num2_destroy(parts); num2_destroy(parts + 1);
    ++inspected;
}

/* Read stable fixture identities; neither a build nor the test creates or changes its database. */
int main(void)
{
    size_t saved_precision = num2_get_default_prec_bits();
    const char *selection = getenv("NUMBER2_DENSE_ROOT_CASE");
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database,
                          SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,bits,source_bits,gap,pattern,signs FROM complex_root_dense_case "
                              "WHERE ?1=0 OR id=?1 ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rows, 1, selection ? atoi(selection) : 0) == SQLITE_OK, "persistent dense catalogue");
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW)
        check(rows);
    require(status == SQLITE_DONE && inspected, "complete selected catalogue");
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!num2_set_default_prec_bits(saved_precision), "restore original default precision");
    printf("PASS dense complex roots: %zu cases, %zu assertions\n", inspected, assertions);
    return 0;
}
