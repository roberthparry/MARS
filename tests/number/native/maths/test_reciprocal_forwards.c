/**
 * @file test_reciprocal_forwards.c
 * @brief Persistent original-source checks for complex reciprocal circular and hyperbolic functions.
 *
 * Exact rational and fully captured floating coordinates exercise the reduced enclosure, its boundary
 * and its ordinary fallback in every quadrant. Two independently wider MPC compositions check the
 * complete returned significands and physical precision. Host rounding modes are preserved. These
 * ordinary numerical checks use no allocation interception or memory-analysis tools.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdlib.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

typedef struct {
    number2_t (*native)(number2_t);
    int (*forward)(mpc_ptr, mpc_srcptr, mpc_rnd_t);
    bool reciprocal;
} operation_t;

static const operation_t operations[] = {
    [0] = {num2_sec,    mpc_cos,  true},
    [1] = {num2_cosec,  mpc_sin,  true},
    [2] = {num2_cot,    mpc_tan,  true},
    [3] = {num2_sech,   mpc_cosh, true},
    [4] = {num2_cosech, mpc_sinh, true},
    [5] = {num2_coth,   mpc_tanh, true},
    [6] = {num2_tan,    mpc_tan,  false},
    [7] = {num2_tanh,   mpc_tanh, false},
};

static unsigned selected, assertions;
static size_t selected_bits;
static bool floating_source;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL reciprocal forward case=%u bits=%zu floating=%u errno=%d: %s\n",
                selected, selected_bits, floating_source, errno, message);
        exit(1);
    }
}

static number2_t coordinate(sqlite3_stmt *row, unsigned part, mpq_ptr original)
{
    const char *literal = (const char *)sqlite3_column_text(row, 2 + part);
    int scale = sqlite3_column_int(row, 4 + part);
    unsigned signs = (unsigned)sqlite3_column_int(row, 6);
    require(literal && !mpq_set_str(original, literal, 10), "persistent exact coordinate");
    mpq_canonicalize(original);
    if (scale < 0) mpq_div_2exp(original, original, (unsigned)-scale);
    else mpq_mul_2exp(original, original, (unsigned)scale);
    if (signs & (1u << part)) mpq_neg(original, original);
    if (!floating_source)
        return test_num2_from_q(original);
    mpfr_t captured;
    mpfr_init2(captured, selected_bits);
    mpfr_set_q(captured, original, MPFR_RNDN);
    if (mpfr_zero_p(captured) && (signs & (1u << part)))
        mpfr_neg(captured, captured, MPFR_RNDN);
    number2_t result = test_num2_from_mpfr(captured);
    mpfr_get_q(original, captured);
    mpfr_clear(captured);
    return result;
}

static void reference(mpc_ptr result, mpq_srcptr real, mpq_srcptr imaginary, unsigned operation,
                       unsigned zero_signs, size_t extra)
{
    size_t source_bits = mpz_sizeinbase(mpq_numref(real), 2) + mpz_sizeinbase(mpq_denref(real), 2) +
                         mpz_sizeinbase(mpq_numref(imaginary), 2) + mpz_sizeinbase(mpq_denref(imaginary), 2);
    mpc_t input, forward, one;
    mpc_init2(input, selected_bits + source_bits + extra);
    mpc_init2(forward, selected_bits + source_bits + extra);
    mpfr_set_q(mpc_realref(input), real, MPFR_RNDN);
    mpfr_set_q(mpc_imagref(input), imaginary, MPFR_RNDN);
    if (!mpq_sgn(real) && (zero_signs & 1))
        mpfr_neg(mpc_realref(input), mpc_realref(input), MPFR_RNDN);
    if (!mpq_sgn(imaginary) && (zero_signs & 2))
        mpfr_neg(mpc_imagref(input), mpc_imagref(input), MPFR_RNDN);
    operations[operation].forward(forward, input, MPC_RNDNN);
    mpc_init2(one, 2);
    mpc_set_ui(one, 1, MPC_RNDNN);
    if (operations[operation].reciprocal)
        mpc_div(forward, one, forward, MPC_RNDNN);
    mpc_set(result, forward, MPC_RNDNN);
    mpc_clear(input);
    mpc_clear(forward);
    mpc_clear(one);
}

static void check(sqlite3_stmt *row, size_t bits, bool floating)
{
    NUM2_SCOPE(scope);
    selected = (unsigned)sqlite3_column_int(row, 0);
    selected_bits = bits;
    floating_source = floating;
    unsigned operation = (unsigned)sqlite3_column_int(row, 1);
    require(scope && operation < sizeof(operations) / sizeof(*operations) && !num2_set_default_prec_bits(bits),
            "registered operation and requested precision");
    mpq_t real, imaginary;
    mpq_inits(real, imaginary, (mpq_ptr)0);
    number2_t r = coordinate(row, 0, real), i = coordinate(row, 1, imaginary);
    number2_t source = num2_create_from_parts(r, i);
    require(num2_is_valid(source), "original exact or captured floating input");
    mpc_t expected, wider;
    mpc_init2(expected, bits);
    mpc_init2(wider, bits);
    unsigned zero_signs = floating ? (unsigned)sqlite3_column_int(row, 6) : 0;
    reference(expected, real, imaginary, operation, zero_signs, 256);
    reference(wider, real, imaginary, operation, zero_signs, 512);
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(wider)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(wider)), "two wider independent references agree");
    number2_t value = operations[operation].native(source);
    require(num2_is_valid(value) && num2_is_finite(value), "finite owning reciprocal result");
    number2_t parts[] = {num2_real_part(value), num2_imag_part(value)};
    mpfr_t actual;
    mpfr_init2(actual, bits);
    for (unsigned part = 0; part < 2; ++part) {
        require(num2_is_exact(parts[part]) || num2_get_prec_bits(parts[part]) == bits,
                "physical result coordinate precision");
        require(test_num2_real_to_mpfr(parts[part], actual), "complete coordinate import");
        mpfr_srcptr target = part ? mpc_imagref(expected) : mpc_realref(expected);
        if (!mpfr_equal_p(actual, target)) {
            mpfr_fprintf(stderr, "coordinate=%u actual=%.80Rg expected=%.80Rg\n", part, actual, target);
            require(false, "original-source independent coordinate agreement");
        }
        ++assertions;
        require(!!signbit(num2_to_double(parts[part])) == !!mpfr_signbit(target), "coordinate sign including zero");
    }
    mpfr_clear(actual);
    mpc_clear(expected);
    mpc_clear(wider);
    mpq_clears(real, imaginary, (mpq_ptr)0);
}

int main(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    const char *filter = getenv("NUMBER2_RECIPROCAL_FORWARD_CASE");
    const char *precision_filter = getenv("NUMBER2_RECIPROCAL_FORWARD_BITS");
    size_t original = num2_get_default_prec_bits();
    int original_mode = fegetround();
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open persistent fixtures read-only");
    require(sqlite3_prepare_v2(database,
            "SELECT * FROM reciprocal_forward_case WHERE (?1=0 OR id=?1) ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
            "prepare persistent reciprocal fixtures");
    sqlite3_bind_int(rows, 1, filter ? atoi(filter) : 0);
    static const size_t budgets[] = {53, 106, 128, 256, 512, 6656};
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    unsigned count = 0;
    while (sqlite3_step(rows) == SQLITE_ROW) {
        ++count;
        for (unsigned p = 0; p < (precision_filter ? 1 : sizeof(budgets) / sizeof(*budgets)); ++p) {
            size_t bits = precision_filter ? (size_t)strtoull(precision_filter, NULL, 10) : budgets[p];
            for (unsigned mode = 0; mode < 4; ++mode) {
                require(!fesetround(modes[mode]), "selected host rounding mode");
                check(rows, bits, false);
                check(rows, bits, true);
                require(fegetround() == modes[mode], "reciprocal preserves host rounding mode");
            }
        }
    }
    require(count != 0, "selected fixtures exist");
    sqlite3_finalize(rows);
    sqlite3_close(database);
    require(!num2_set_default_prec_bits(original) && !fesetround(original_mode), "restore precision and host mode");
    printf("PASS reciprocal forwards: %u fixtures, %u assertions\n", count, assertions);
    return 0;
}
