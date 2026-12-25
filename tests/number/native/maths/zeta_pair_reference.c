/**
 * @file zeta_pair_reference.c
 * @brief Independent original-input reference calculations for paired Riemann-zeta results.
 *
 * Persistent inputs are read without catalogue mutation. MPFR's zeta and pole-scaled symmetric
 * differences check real results; the established complex recurrence supplies separately widened
 * Cartesian controls. Reference libraries are confined to developer executables.
 */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "string-t.h"
#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "zeta_pair_reference.h"

static number_t operand(const char *text)
{
    return text && !strcmp(text, "@pi") ? NUM_PI : num_create_from_string(text);
}

/* Read complete source text before constructing the fixture at its own stored budget. */
bool test_zeta_pair_fixture_load(unsigned id, test_zeta_pair_fixture_t *fixture)
{
    if (!fixture) return false;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    test_zeta_pair_fixture_t result = {.id = id};
    bool ok = sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(database, "SELECT precision,source_real,source_imaginary,cartesian,"
            "binary_offset,domain_error FROM zeta_pair_case WHERE id=?1", -1, &row, NULL) == SQLITE_OK &&
        sqlite3_bind_int64(row, 1, id) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW;
    if (ok) {
        result.precision = (size_t)sqlite3_column_int64(row, 0);
        result.cartesian = sqlite3_column_int(row, 3) != 0;
        result.domain_error = sqlite3_column_int(row, 5) != 0;
        ok = !num_set_default_prec_bits(result.precision);
        number_t real = ok ? operand((const char *)sqlite3_column_text(row, 1)) : (number_t){0};
        if (ok && sqlite3_column_type(row, 4) != SQLITE_NULL) {
            sqlite3_int64 shift = sqlite3_column_int64(row, 4);
            ok = shift >= -10000 && shift <= 10000;
            number_t offset = ok ? num_ldexp(NUM_ONE, (int)shift) : (number_t){0};
            number_t adjusted = num_is_valid(offset) ? num_add(real, offset) : (number_t){0};
            num_destroy(&offset); num_destroy(&real);
            real = adjusted;
        }
        const char *imaginary = (const char *)sqlite3_column_text(row, 2);
        number_t part = imaginary ? operand(imaginary) : NUM_ZERO;
        result.source = result.cartesian ? num_create_from_parts(real, part) : num_clone(real);
        num_destroy(&real); num_destroy(&part);
        ok = ok && num_is_valid(result.source);
    }
    sqlite3_finalize(row); sqlite3_close(database);
    if (ok) *fixture = result;
    else num_destroy(&result.source);
    return ok;
}

static bool original_coordinate(number_t source, mpfr_ptr output)
{
    const char *name = num_constant_name(source);
    if (!name) return test_num_real_to_mpfr(source, output);
    if (strcmp(name, "π")) return false;
    mpfr_const_pi(output, MPFR_RNDN);
    return true;
}

/* Stored candidate coordinates are imported without recomputing their mathematical result. */
bool test_zeta_pair_capture(number_t source, mpc_ptr output)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    bool ok = test_num_real_to_mpfr(real, mpc_realref(output)) &&
              test_num_real_to_mpfr(imaginary, mpc_imagref(output));
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

static size_t source_budget(number_t source)
{
    if (num_constant_name(source)) return 0;
    mpq_t exact;
    mpq_init(exact);
    size_t bits = 0;
    if (test_num_to_q(source, exact)) {
        size_t numerator = mpz_sizeinbase(mpq_numref(exact), 2), denominator = mpz_sizeinbase(mpq_denref(exact), 2);
        bits = numerator > denominator ? numerator : denominator;
    }
    mpq_clear(exact);
    return bits;
}

static bool real_reference(mpfr_srcptr input, size_t working, mpfr_ptr value, mpfr_ptr derivative)
{
    mpfr_t h, distance, lower, upper, a, b;
    mpfr_inits2(working, h, distance, lower, upper, a, b, (mpfr_ptr)0);
    mpfr_sub_ui(distance, input, 1, MPFR_RNDN);
    mpfr_abs(distance, distance, MPFR_RNDN);
    bool ok = !mpfr_zero_p(distance);
    if (ok) {
        mpfr_set_ui(h, 1, MPFR_RNDN);
        if (mpfr_cmp_ui(distance, 1) < 0) mpfr_set(h, distance, MPFR_RNDN);
        mpfr_div_2ui(h, h, working / 3, MPFR_RNDN);
        mpfr_sub(lower, input, h, MPFR_RNDN); mpfr_add(upper, input, h, MPFR_RNDN);
        mpfr_zeta(a, lower, MPFR_RNDN); mpfr_zeta(b, upper, MPFR_RNDN);
        mpfr_sub(b, b, a, MPFR_RNDN);
        mpfr_mul_2ui(h, h, 1, MPFR_RNDN); mpfr_div(b, b, h, MPFR_RNDN);
        mpfr_zeta(a, input, MPFR_RNDN);
        ok = mpfr_number_p(a) && mpfr_number_p(b);
        if (ok) { mpfr_set(value, a, MPFR_RNDN); mpfr_set(derivative, b, MPFR_RNDN); }
    }
    mpfr_clears(h, distance, lower, upper, a, b, (mpfr_ptr)0);
    return ok;
}

static legacy_number_t reference_coordinate(mpfr_srcptr input, size_t working)
{
    char *text = NULL;
    if (mpfr_asprintf(&text, "%.*Re", (int)(working * .30103) + 20, input) < 0) return (legacy_number_t){0};
    legacy_number_t result = legacy_num_create_from_string(text);
    mpfr_free_str(text);
    if (legacy_num_set_prec_bits(&result, working)) { legacy_num_destroy(&result); return (legacy_number_t){0}; }
    return result;
}

static bool reference_capture(legacy_number_t source, mpfr_ptr output)
{
    size_t precision = legacy_num_get_effective_prec_bits(source);
    legacy_number_t extended = legacy_num_const_prec(source, precision + 64);
    string_t *text = legacy_num_is_finite(extended) ? legacy_num_to_string(extended) : NULL;
    bool ok = text && !mpfr_set_str(output, string_c_str(text), 10, MPFR_RNDN);
    string_free(text); legacy_num_destroy(&extended);
    return ok;
}

static bool complex_reference(mpc_srcptr source, size_t working, mpc_ptr value, mpc_ptr derivative)
{
    size_t old = legacy_num_get_default_prec_bits();
    LEGACY_NUM_SCOPE(scope);
    if (!scope || legacy_num_set_default_prec_bits(working)) return false;
    legacy_number_t a = reference_coordinate(mpc_realref(source), working);
    legacy_number_t b = reference_coordinate(mpc_imagref(source), working);
    legacy_number_t input = legacy_num_add(a, legacy_num_mul(LEGACY_NUM_I, b)), slope = {0};
    bool ok = legacy_num_is_finite(input) && !legacy_num_set_prec_bits(&input, working);
    legacy_number_t sum = ok ? legacy_num_zeta_pair(input, &slope) : (legacy_number_t){0};
    ok = ok && legacy_num_is_finite(sum) && legacy_num_is_finite(slope) &&
         reference_capture(legacy_num_real_part(sum), mpc_realref(value)) &&
         reference_capture(legacy_num_imag_part(sum), mpc_imagref(value)) &&
         reference_capture(legacy_num_real_part(slope), mpc_realref(derivative)) &&
         reference_capture(legacy_num_imag_part(slope), mpc_imagref(derivative));
    bool restored = !legacy_num_set_default_prec_bits(old);
    return ok && restored;
}

/* Two independent work budgets distinguish final rounding from a reference's own cancellation. */
bool test_zeta_pair_reference(number_t source, size_t guard, mpc_ptr value, mpc_ptr derivative)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    size_t precision = (size_t)mpfr_get_prec(mpc_realref(value));
    size_t real_bits = source_budget(real), imaginary_bits = source_budget(imaginary);
    size_t budget = real_bits > imaginary_bits ? real_bits : imaginary_bits;
    /* With h scaled by2^(-W/3), symmetric-difference truncation and amplified roundoff
     * both retain about2W/3 bits. Three halves of the target budget plus the independent
     * guard therefore suffice; original pole distances can require a larger source budget. */
    size_t working = (precision * 3 + 1) / 2 + guard;
    if (2 * budget + guard > working) working = 2 * budget + guard;
    bool ok = working <= 65536 && precision == (size_t)mpfr_get_prec(mpc_realref(derivative));
    if (!ok) { num_destroy(&real); num_destroy(&imaginary); return false; }
    mpc_t input;
    mpc_init2(input, working);
    ok = ok && original_coordinate(real, mpc_realref(input)) && original_coordinate(imaginary, mpc_imagref(input));
    if (ok && mpfr_zero_p(mpc_imagref(input))) {
        ok = real_reference(mpc_realref(input), working, mpc_realref(value), mpc_realref(derivative));
        mpfr_set_zero(mpc_imagref(value), 1); mpfr_set_zero(mpc_imagref(derivative), 1);
    } else if (ok) ok = complex_reference(input, working, value, derivative);
    mpc_clear(input); num_destroy(&real); num_destroy(&imaginary);
    return ok;
}
