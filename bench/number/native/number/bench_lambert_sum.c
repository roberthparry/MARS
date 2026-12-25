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

#include "legacy_number-t.h"
#include "number-t.h"
#define MARS_SHARED_LEGACY_NUMBER_INTERNAL_ACCESS
#include "legacy_number_internal.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric_internal.h"
#define MARS_NUMBER_COMPLEX_INTERNAL_ACCESS
#include "number_complex_internal.h"
#include "test_numeric_reference.h"
#include "lambert_sum_reference.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t candidate[6];
    legacy_number_t established[6];
    size_t precision;
    unsigned weight;
    int order;
    size_t count;
    bool cartesian, original_cartesian;
} fixture_t;

static volatile uintptr_t sink;

static number_t candidate(const fixture_t *fixture)
{
    const number_t *v = fixture->candidate;
    number_t raw = num_lambert_S(v[0], v[1], v[2], v[3], v[4], v[5]);
    if (!num_is_valid(raw)) return raw;
    bool cartesian = num_backend_of(&raw)->kind == NUMBER_COMPLEX;
    if (!cartesian && num_get_prec_bits(raw) == fixture->precision) return raw;
    if (cartesian) {
        const numc_t *value = num_payload(&raw);
        const numr_t *real = numc_component(value, NUMC_REAL), *imaginary = numc_component(value, NUMC_IMAGINARY);
        if (numr_kind(real) == NUMR_FLOAT && numr_kind(imaginary) == NUMR_FLOAT &&
            numr_precision(real) == fixture->precision && numr_precision(imaginary) == fixture->precision) return raw;
    }
    number_t result;
    if (num_backend_of(&raw)->kind == NUMBER_COMPLEX)
        result = num_complex_publish(numc_float_copy(num_payload(&raw), fixture->precision));
    else {
        numr_t original = num_real_borrow(raw);
        result = num_float_publish(numr_float_copy(&original, fixture->precision));
    }
    num_destroy(&raw); return result;
}

static legacy_number_t established(const fixture_t *fixture)
{
    const legacy_number_t *v = fixture->established;
    legacy_number_t raw = legacy_num_lambert_S(v[0], v[1], v[2], v[3], v[4], v[5]);
    if (!legacy_num_is_finite(raw)) return raw;
    if (!fixture->cartesian) {
        if (legacy_num_get_prec_bits(raw) == fixture->precision) return raw;
        legacy_number_t result = legacy_num_as_inexact_real_prec(raw, fixture->precision);
        legacy_num_destroy(&raw); return result;
    }
    legacy_number_t re = legacy_num_real_part(raw), im = legacy_num_imag_part(raw);
    if (legacy_num_get_prec_bits(re) == fixture->precision && legacy_num_get_prec_bits(im) == fixture->precision) {
        legacy_num_destroy(&re); legacy_num_destroy(&im); return raw;
    }
    legacy_number_t result = legacy_num_as_complex_prec(raw, fixture->precision);
    legacy_num_destroy(&re); legacy_num_destroy(&im); legacy_num_destroy(&raw);
    return result;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t j = 0; j < repetitions; ++j) {
        if (!engine) {
            number_t result = candidate(fixture);
            if (!num_is_valid(result)) abort();
            sink ^= result.storage[0]; num_destroy(&result);
        } else {
            legacy_number_t result = established(fixture);
            if (!legacy_num_is_finite(result)) abort();
            legacy_num_destroy(&result);
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 3) return 2;
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    size_t bits = (size_t)strtoull(argv[2], NULL, 10);
    if (!bits || bits > 8192 || num_set_default_prec_bits(bits) || legacy_num_set_default_prec_bits(bits)) return 2;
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
        number_t parts[2] = {0};
        legacy_number_t other[2] = {LEGACY_NUM_NAN, LEGACY_NUM_NAN};
        bool cartesian = sqlite3_column_type(row, 2 + 2 * k) != SQLITE_NULL;
        fixture.cartesian = fixture.cartesian || cartesian;
        for (unsigned c = 0; c < (cartesian ? 2u : 1u); ++c) {
            const char *literal = (const char *)sqlite3_column_text(row, 1 + 2 * k + c);
            number_t exact = num_create_from_string(literal);
            ok = test_num_real_to_mpfr(exact, reference);
            parts[c] = ok ? test_num_from_mpfr(reference) : (number_t){0};
            other[c] = ok ? bench_number_from_mpfr(reference, bits) : LEGACY_NUM_NAN;
            ok = ok && num_is_valid(parts[c]) && legacy_num_is_finite(other[c]) &&
                 test_num_real_to_mpfr(parts[c], observed) && mpfr_equal_p(reference, observed) &&
                 bench_number_to_mpfr(other[c], observed) && mpfr_equal_p(reference, observed);
            num_destroy(&exact);
            if (!ok) break;
        }
        if (ok) {
            fixture.candidate[k] = cartesian ? num_create_from_parts(parts[0], parts[1]) : num_clone(parts[0]);
            if (cartesian) {
                mpc_t captured;
                mpc_init2(captured, bits);
                ok = bench_number_to_mpfr(other[0], mpc_realref(captured)) &&
                     bench_number_to_mpfr(other[1], mpc_imagref(captured));
                fixture.established[k] = ok ? bench_number_from_mpc(captured, bits) : LEGACY_NUM_NAN;
                mpc_clear(captured);
            } else fixture.established[k] = legacy_num_clone(other[0]);
        }
        for (unsigned c = 0; c < 2; ++c) { num_destroy(parts + c); legacy_num_destroy(other + c); }
    }
    for (unsigned k = 3; ok && k < 6; ++k) {
        const char *literal = k == 5 ? (const char *)sqlite3_column_text(row, 9) : NULL;
        fixture.candidate[k] = literal ? num_create_from_string(literal) :
            num_create_from_long(sqlite3_column_int(row, (int)k + 4));
        fixture.established[k] = literal ? legacy_num_create_from_string(literal) :
            legacy_num_create_from_long(sqlite3_column_int(row, (int)k + 4));
        ok = num_is_valid(fixture.candidate[k]) && !legacy_num_is_nan(fixture.established[k]);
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
    number_t first = ok ? candidate(&fixture) : (number_t){0};
    if (num_is_valid(first) && !num_is_real(first)) fixture.cartesian = true;
    legacy_number_t second = ok ? established(&fixture) : LEGACY_NUM_NAN;
    bool comparable = legacy_num_is_finite(second);
    if (!ok || !num_is_valid(first) || !legacy_num_is_finite(second))
        fprintf(stderr, "preflight,case=%u,bits=%zu,reference_agreement=%u,candidate_valid=%u,legacy_finite=%u\n",
                id, bits, ok, num_is_valid(first), legacy_num_is_finite(second));
    for (unsigned c = 0; ok && c < 2; ++c) {
        number_t a = c ? num_imag_part(first) : num_real_part(first);
        legacy_number_t b = comparable ? c ? legacy_num_imag_part(second) : legacy_num_real_part(second) : LEGACY_NUM_NAN;
        bool stored = !c || fixture.cartesian;
        bool physical = num_is_valid(a) && (!stored || num_get_prec_bits(a) == bits) &&
            test_num_real_to_mpfr(a, reference);
        bool other_physical = comparable && legacy_num_is_finite(b) && (!stored || legacy_num_get_prec_bits(b) == bits) &&
            bench_number_to_mpfr(b, observed);
        ok = ok && physical && (!comparable || other_physical);
        candidate_accuracy = candidate_accuracy && physical && mpfr_equal_p(reference, expected[c]);
        legacy_accuracy = legacy_accuracy && other_physical && mpfr_equal_p(observed, expected[c]);
        if (!ok) {
            fprintf(stderr, "physical/value mismatch case=%u coordinate=%u errno=%d candidate_bits=%zu legacy_bits=%zu\n",
                    id, c, errno, num_get_prec_bits(a), legacy_num_get_prec_bits(b));
            mpfr_fprintf(stderr, "candidate=%.80Rg\nlegacy=%.80Rg\n", reference, observed);
        }
        if (other_physical && !mpfr_equal_p(observed, expected[c]))
            mpfr_fprintf(stderr, "legacy_reference_difference,case=%u,bits=%zu,coordinate=%u,legacy=%Ra,reference=%Ra\n",
                         id, bits, c, observed, expected[c]);
        if (physical && !mpfr_equal_p(reference, expected[c]))
            mpfr_fprintf(stderr, "candidate_reference_difference,case=%u,bits=%zu,coordinate=%u,candidate=%Ra,reference=%Ra\n",
                         id, bits, c, reference, expected[c]);
        num_destroy(&a); legacy_num_destroy(&b);
    }
    printf("# public=lambert_S,case=%u,bits=%zu,precision_matched=%u,candidate_reference_match=%u,"
           "legacy_reference_match=%u,cartesian=%u,legacy_finite=%u\n", id, bits, ok, candidate_accuracy,
           legacy_accuracy, fixture.cartesian, comparable);
    num_destroy(&first); legacy_num_destroy(&second);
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
    for (unsigned k = 0; k < 6; ++k) { num_destroy(fixture.candidate + k); legacy_num_destroy(fixture.established + k); }
    mpfr_clears(reference, observed, (mpfr_ptr)0);
    for (unsigned c = 0; c < 2; ++c) { mpfr_clear(expected[c]); mpfr_clear(wider[c]); }
    return 0;
}
