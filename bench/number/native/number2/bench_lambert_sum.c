/**
 * @file bench_lambert_sum.c
 * @brief Matched owning public Lambert-sum pipelines on persistent, accuracy-qualified original sources.
 *
 * Both APIs receive identical values at matching physical operand precision. Complete construction, result capture
 * at the requested physical component precision and destruction are timed. Required normalisation
 * follows each API rather than concealing retained guard precision or exact storage. Source values,
 * result coordinates and physical budgets are checked before timing. Two independent wider references
 * must confirm the candidate; established last-ulp differences are recorded separately and never used
 * as candidate expectations. Raw CPU/wall samples and independent outlier flags remain visible.
 */
#include <errno.h>
#include <sqlite3.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpc.h>
#include <mpfr.h>

#include "number-t.h"
#include "number2-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#include "test_numeric_reference.h"
#include "lambert_sum_reference.h"
#define MARS_NUMBER2_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number2_t candidate[6];
    number_t established[6];
    size_t precision;
    unsigned weight;
    int order;
    size_t count;
    bool cartesian, original_cartesian;
} fixture_t;

static volatile uintptr_t sink;

static number2_t candidate(const fixture_t *fixture)
{
    const number2_t *v = fixture->candidate;
    number2_t raw = num2_lambert_S(v[0], v[1], v[2], v[3], v[4], v[5]);
    if (!num2_is_valid(raw)) return raw;
    bool cartesian = num2_backend_of(&raw)->kind == NUMBER2_COMPLEX;
    if (!cartesian && num2_get_prec_bits(raw) == fixture->precision) return raw;
    if (cartesian) {
        const numc_t *value = num2_payload(&raw);
        const numr_t *real = numc_component(value, NUMC_REAL), *imaginary = numc_component(value, NUMC_IMAGINARY);
        if (numr_kind(real) == NUMR_FLOAT && numr_kind(imaginary) == NUMR_FLOAT &&
            numr_precision(real) == fixture->precision && numr_precision(imaginary) == fixture->precision) return raw;
    }
    number2_t result;
    if (num2_backend_of(&raw)->kind == NUMBER2_COMPLEX)
        result = num2_complex_publish(numc_float_copy(num2_payload(&raw), fixture->precision));
    else {
        numr_t original = num2_real_borrow(raw);
        result = num2_float_publish(numr_float_copy(&original, fixture->precision));
    }
    num2_destroy(&raw); return result;
}

static number_t established(const fixture_t *fixture)
{
    const number_t *v = fixture->established;
    number_t raw = num_lambert_S(v[0], v[1], v[2], v[3], v[4], v[5]);
    if (!num_is_finite(raw)) return raw;
    if (!fixture->cartesian) {
        if (num_get_prec_bits(raw) == fixture->precision) return raw;
        number_t result = num_as_inexact_real_prec(raw, fixture->precision);
        num_destroy(&raw); return result;
    }
    number_t re = num_real_part(raw), im = num_imag_part(raw);
    if (num_get_prec_bits(re) == fixture->precision && num_get_prec_bits(im) == fixture->precision) {
        num_destroy(&re); num_destroy(&im); return raw;
    }
    number_t result = num_as_complex_prec(raw, fixture->precision);
    num_destroy(&re); num_destroy(&im); num_destroy(&raw);
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t j = 0; j < repetitions; ++j) {
        if (!engine) {
            number2_t result = candidate(fixture);
            if (!num2_is_valid(result)) abort();
            sink ^= result.storage[0]; num2_destroy(&result);
        } else {
            number_t result = established(fixture);
            if (!num_is_finite(result)) abort();
            num_destroy(&result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    size_t bits = (size_t)strtoull(argv[2], NULL, 10);
    if (!bits || bits > 8192 || num2_set_default_prec_bits(bits) || num_set_default_prec_bits(bits)) return 2;
    fixture_t fixture = {.precision = bits};
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    if (sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(database, "SELECT * FROM lambert_sum_case WHERE id=?1 AND valid=1", -1, &row, NULL) != SQLITE_OK ||
        sqlite3_bind_int(row, 1, (int)id) != SQLITE_OK || sqlite3_step(row) != SQLITE_ROW) return 2;
    bool ok = true;
    mpfr_t reference, observed;
    mpfr_inits2(bits, reference, observed, (mpfr_ptr)0);
    for (unsigned k = 0; ok && k < 3; ++k) {
        number2_t parts[2] = {0};
        number_t other[2] = {NUM_NAN, NUM_NAN};
        bool cartesian = sqlite3_column_type(row, 2 + 2 * k) != SQLITE_NULL;
        fixture.cartesian = fixture.cartesian || cartesian;
        for (unsigned c = 0; c < (cartesian ? 2u : 1u); ++c) {
            const char *literal = (const char *)sqlite3_column_text(row, 1 + 2 * k + c);
            number2_t exact = num2_create_from_string(literal);
            ok = test_num2_real_to_mpfr(exact, reference);
            parts[c] = ok ? test_num2_from_mpfr(reference) : (number2_t){0};
            other[c] = ok ? bench_number_from_mpfr(reference, bits) : NUM_NAN;
            ok = ok && num2_is_valid(parts[c]) && num_is_finite(other[c]) &&
                 test_num2_real_to_mpfr(parts[c], observed) && mpfr_equal_p(reference, observed) &&
                 bench_number_to_mpfr(other[c], observed) && mpfr_equal_p(reference, observed);
            num2_destroy(&exact);
            if (!ok) break;
        }
        if (ok) {
            fixture.candidate[k] = cartesian ? num2_create_from_parts(parts[0], parts[1]) : num2_clone(parts[0]);
            if (cartesian) {
                mpc_t captured;
                mpc_init2(captured, bits);
                ok = bench_number_to_mpfr(other[0], mpc_realref(captured)) &&
                     bench_number_to_mpfr(other[1], mpc_imagref(captured));
                fixture.established[k] = ok ? bench_number_from_mpc(captured, bits) : NUM_NAN;
                mpc_clear(captured);
            } else fixture.established[k] = num_clone(other[0]);
        }
        for (unsigned c = 0; c < 2; ++c) { num2_destroy(parts + c); num_destroy(other + c); }
    }
    for (unsigned k = 3; ok && k < 6; ++k) {
        const char *literal = k == 5 ? (const char *)sqlite3_column_text(row, 9) : NULL;
        fixture.candidate[k] = literal ? num2_create_from_string(literal) :
            num2_create_from_long(sqlite3_column_int(row, (int)k + 4));
        fixture.established[k] = literal ? num_create_from_string(literal) :
            num_create_from_long(sqlite3_column_int(row, (int)k + 4));
        ok = num2_is_valid(fixture.candidate[k]) && !num_is_nan(fixture.established[k]);
    }
    fixture.weight = (unsigned)sqlite3_column_int(row, 7);
    fixture.order = sqlite3_column_int(row, 8);
    const char *count_literal = (const char *)sqlite3_column_text(row, 9);
    fixture.count = !strcmp(count_literal, "inf") ? SIZE_MAX : (size_t)strtoull(count_literal, NULL, 10);
    fixture.original_cartesian = fixture.cartesian;
    sqlite3_finalize(row); sqlite3_close(database);
    mpfr_t expected[2], wider[2];
    for (unsigned c = 0; c < 2; ++c) { mpfr_init2(expected[c], bits); mpfr_init2(wider[c], bits); }
    ok = ok && test_lambert_sum_reference(fixture.candidate, fixture.weight, fixture.order, fixture.count,
        fixture.original_cartesian, 512, expected[0], expected[1]) &&
        test_lambert_sum_reference(fixture.candidate, fixture.weight, fixture.order, fixture.count,
        fixture.original_cartesian, 768, wider[0], wider[1]);
    for (unsigned c = 0; ok && c < 2; ++c) ok = mpfr_equal_p(expected[c], wider[c]);
    bool candidate_accuracy = ok, legacy_accuracy = ok;
    number2_t first = ok ? candidate(&fixture) : (number2_t){0};
    if (num2_is_valid(first) && !num2_is_real(first)) fixture.cartesian = true;
    number_t second = ok ? established(&fixture) : NUM_NAN;
    bool comparable = num_is_finite(second);
    if (!ok || !num2_is_valid(first) || !num_is_finite(second))
        fprintf(stderr, "preflight,case=%u,bits=%zu,reference_agreement=%u,candidate_valid=%u,legacy_finite=%u\n",
                id, bits, ok, num2_is_valid(first), num_is_finite(second));
    for (unsigned c = 0; ok && c < 2; ++c) {
        number2_t a = c ? num2_imag_part(first) : num2_real_part(first);
        number_t b = comparable ? c ? num_imag_part(second) : num_real_part(second) : NUM_NAN;
        bool stored = !c || fixture.cartesian;
        bool physical = num2_is_valid(a) && (!stored || num2_get_prec_bits(a) == bits) &&
            test_num2_real_to_mpfr(a, reference);
        bool other_physical = comparable && num_is_finite(b) && (!stored || num_get_prec_bits(b) == bits) &&
            bench_number_to_mpfr(b, observed);
        ok = ok && physical && (!comparable || other_physical);
        candidate_accuracy = candidate_accuracy && physical && mpfr_equal_p(reference, expected[c]);
        legacy_accuracy = legacy_accuracy && other_physical && mpfr_equal_p(observed, expected[c]);
        if (!ok) {
            fprintf(stderr, "physical/value mismatch case=%u coordinate=%u errno=%d candidate_bits=%zu legacy_bits=%zu\n",
                    id, c, errno, num2_get_prec_bits(a), num_get_prec_bits(b));
            mpfr_fprintf(stderr, "candidate=%.80Rg\nlegacy=%.80Rg\n", reference, observed);
        }
        if (other_physical && !mpfr_equal_p(observed, expected[c]))
            mpfr_fprintf(stderr, "legacy_reference_difference,case=%u,bits=%zu,coordinate=%u,legacy=%Ra,reference=%Ra\n",
                         id, bits, c, observed, expected[c]);
        if (physical && !mpfr_equal_p(reference, expected[c]))
            mpfr_fprintf(stderr, "candidate_reference_difference,case=%u,bits=%zu,coordinate=%u,candidate=%Ra,reference=%Ra\n",
                         id, bits, c, reference, expected[c]);
        num2_destroy(&a); num_destroy(&b);
    }
    printf("# public=lambert_S,case=%u,bits=%zu,precision_matched=%u,candidate_reference_match=%u,"
           "legacy_reference_match=%u,cartesian=%u,legacy_finite=%u\n", id, bits, ok, candidate_accuracy,
           legacy_accuracy, fixture.cartesian, comparable);
    num2_destroy(&first); num_destroy(&second);
    if (!ok || !candidate_accuracy) return 1;
    if (!comparable) {
        printf("not_comparable,%u,%zu,legacy_nonfinite\n", id, bits);
        goto cleanup;
    }
    bench_measurements_t observations;
    if (!bench_measure(run, &fixture, 3, .02, &observations)) return 1;
    double cpu[2], wall[2];
    unsigned cpu_flags[2] = {0}, wall_flags[2] = {0};
    for (unsigned engine = 0; engine < 2; ++engine) {
        if (!bench_measure_audit(observations.cpu[engine], cpu + engine, cpu_flags + engine) ||
            !bench_measure_audit(observations.wall[engine], wall + engine, wall_flags + engine)) return 1;
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%u,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", id, bits, engine, sample,
                observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                !!(cpu_flags[engine] & (1u << sample)), !!(wall_flags[engine] & (1u << sample)));
    }
    printf("ratio,%u,%zu,%.9g,%.9g\n", id, bits, cpu[0] / cpu[1], wall[0] / wall[1]);
cleanup:
    for (unsigned k = 0; k < 6; ++k) { num2_destroy(fixture.candidate + k); num_destroy(fixture.established + k); }
    mpfr_clears(reference, observed, (mpfr_ptr)0);
    for (unsigned c = 0; c < 2; ++c) { mpfr_clear(expected[c]); mpfr_clear(wider[c]); }
    return 0;
}
