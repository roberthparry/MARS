/**
 * @file bench_hurwitz.c
 * @brief Original-source owning Hurwitz timings with cache-isolated independent accuracy checks.
 *
 * A waited child obtains two wider reference points. Only identical inputs, matching final values and
 * matching physical component precision qualify for comparisons. Complete public result lifetimes and
 * separately flagged CPU/wall observations are retained; no allocation interception is used.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "hurwitz_reference.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t exponent, shift;
    legacy_number_t reference_exponent, reference_shift;
    size_t bits;
    unsigned inverse_kind;
    bool derivative, cartesian, inverse;
    volatile double sink;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL owning Hurwitz: %s errno=%d\n", message, errno); exit(1); }
}

static number_t native_derivative_inverse(number_t target, number_t parameter)
{
    (void)parameter;
    return num_zetapinv(target);
}

static legacy_number_t established_derivative_inverse(legacy_number_t target, legacy_number_t parameter)
{
    (void)parameter;
    return legacy_num_zetapinv(target);
}

static number_t (*const native_inverses[])(number_t, number_t) = {
    [0] = num_invzetah_s,
    [1] = num_invzetah_a,
    [2] = native_derivative_inverse,
};

static legacy_number_t (*const established_inverses[])(legacy_number_t, legacy_number_t) = {
    [0] = legacy_num_invzetah_s,
    [1] = legacy_num_invzetah_a,
    [2] = established_derivative_inverse,
};

static number_t evaluate(fixture_t *f)
{
    if (f->inverse) return native_inverses[f->inverse_kind](f->exponent, f->shift);
    return f->derivative ? num_zatahp(f->exponent, f->shift) : num_zetah(f->exponent, f->shift);
}

static legacy_number_t established(fixture_t *f)
{
    if (f->inverse) return established_inverses[f->inverse_kind](f->reference_exponent, f->reference_shift);
    return f->derivative ? legacy_num_zatahp(f->reference_exponent, f->reference_shift) :
                           legacy_num_zetah(f->reference_exponent, f->reference_shift);
}

static bool points(fixture_t *f, mpfr_t expected[2])
{
    int descriptors[2];
    if (pipe(descriptors)) return false;
    pid_t child = fork();
    if (child < 0) { close(descriptors[0]); close(descriptors[1]); return false; }
    if (!child) {
        close(descriptors[0]);
        FILE *stream = fdopen(descriptors[1], "w");
        if (!stream) _Exit(1);
        mpfr_t wider[2];
        mpfr_inits2(f->bits, wider[0], wider[1], (mpfr_ptr)0);
        bool ok = true;
        mpfr_ptr destinations[2][2] = {{expected[0], expected[1]}, {wider[0], wider[1]}};
        for (unsigned pass = 0; ok && pass < 2; ++pass) {
            size_t working = f->bits + (pass ? 1024 : 512);
            ok = f->inverse ? test_hurwitz_inverse_reference(f->exponent, f->shift, f->inverse_kind,
                    working, destinations[pass][0], destinations[pass][1]) :
                test_hurwitz_reference(f->exponent, f->shift, f->derivative,
                    working, destinations[pass][0], destinations[pass][1]);
        }
        ok = ok && mpfr_equal_p(expected[0], wider[0]) && mpfr_equal_p(expected[1], wider[1]);
        fprintf(stream, "%u\n", ok);
        for (unsigned c = 0; ok && c < 2; ++c)
            ok = mpfr_out_str(stream, 16, 0, expected[c], MPFR_RNDN) && fputc('\n', stream) != EOF;
        if (fclose(stream)) ok = false;
        mpfr_clears(wider[0], wider[1], (mpfr_ptr)0); _Exit(ok ? 0 : 1);
    }
    close(descriptors[1]);
    FILE *stream = fdopen(descriptors[0], "r");
    unsigned accepted;
    bool ok = stream && fscanf(stream, "%u", &accepted) == 1 && accepted == 1;
    for (unsigned c = 0; ok && c < 2; ++c) ok = mpfr_inp_str(expected[c], stream, 16, MPFR_RNDN) > 0;
    if (stream) fclose(stream); else close(descriptors[0]);
    int status;
    pid_t waited;
    do { waited = waitpid(child, &status, 0); } while (waited < 0 && errno == EINTR);
    return ok && waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    fixture_t *f = context;
    for (size_t i = 0; i < repetitions; ++i) {
        if (engine) {
            legacy_number_t result = established(f);
            require(legacy_num_is_finite(result), "finite established owning result");
            f->sink += legacy_num_to_double(result); legacy_num_destroy(&result);
        } else {
            number_t result = evaluate(f);
            require(num_is_valid(result), "finite native owning result");
            f->sink += num_to_double(result); num_destroy(&result);
        }
    }
}

static number_t fixture(sqlite3_stmt *query, int real, int imaginary)
{
    const char *text = (const char *)sqlite3_column_text(query, real);
    number_t value = !strcmp(text, "@pi") ? NUM_PI :
        !strcmp(text, "-@pi") ? num_neg(NUM_PI) : num_create_from_string(text);
    if (sqlite3_column_type(query, imaginary) != SQLITE_NULL) {
        number_t ordinate = num_create_from_string((const char *)sqlite3_column_text(query, imaginary));
        number_t joined = num_create_from_parts(value, ordinate);
        num_destroy(&value); num_destroy(&ordinate); value = joined;
    }
    return value;
}

static bool reference_source(number_t source, size_t bits, bool cartesian, legacy_number_t *result)
{
    const char *name = num_constant_name(source);
    if (name && !strcmp(name, "π")) { *result = legacy_num_clone(LEGACY_NUM_PI); return legacy_num_is_finite(*result); }
    return bench_number_try_from_number(source, bits, cartesian, result);
}

/* Accuracy and physical precision qualify the complete creation, use and destruction measurements. */
int main(int argc, char **argv)
{
    bool inverse = argc == 3 && !strcmp(argv[1], "--inverse");
    require(argc == 2 || inverse, "usage: bench_hurwitz [--inverse] CASE_ID");
    unsigned id = (unsigned)strtoul(argv[inverse ? 2 : 1], NULL, 10);
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    const char *sql = inverse ? "SELECT bits,target,NULL,parameter,NULL,shift_root,domain_error,cartesian "
                                "FROM hurwitz_inverse_case WHERE id=?1 UNION ALL "
                                "SELECT bits,target,NULL,'1',NULL,2,domain_error,cartesian "
                                "FROM zeta_derivative_inverse_case WHERE id=?1-10000" :
                               "SELECT bits,s_real,s_imag,a_real,a_imag,derivative,domain_error,0 "
                                "FROM hurwitz_case WHERE id=?1";
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, sql, -1, &query, NULL) == SQLITE_OK &&
            sqlite3_bind_int(query, 1, id) == SQLITE_OK && sqlite3_step(query) == SQLITE_ROW,
            "persistent original fixture");
    fixture_t f = {.bits = (size_t)sqlite3_column_int(query, 0), .derivative = sqlite3_column_int(query, 5),
        .inverse_kind = inverse ? (unsigned)sqlite3_column_int(query, 5) : 0,
        .inverse = inverse, .cartesian = sqlite3_column_type(query, 2) != SQLITE_NULL ||
            sqlite3_column_type(query, 4) != SQLITE_NULL || sqlite3_column_int(query, 7)};
    require(!sqlite3_column_int(query, 6) && !num_set_default_prec_bits(f.bits) && !legacy_num_set_default_prec_bits(f.bits),
            "valid-domain fixture and source defaults");
    require(!inverse || f.inverse_kind < sizeof(native_inverses) / sizeof(*native_inverses), "known inverse branch");
    f.exponent = fixture(query, 1, 2); f.shift = fixture(query, 3, 4);
    if (inverse && f.cartesian) {
        number_t first = num_create_from_parts(f.exponent, NUM_ZERO);
        number_t second = num_create_from_parts(f.shift, NUM_ZERO);
        num_destroy(&f.exponent); num_destroy(&f.shift); f.exponent = first; f.shift = second;
    }
    require(num_is_valid(f.exponent) && num_is_valid(f.shift), "complete original native operands");
    sqlite3_finalize(query); sqlite3_close(database);
    mpfr_t expected[2], actual, previous;
    mpfr_inits2(f.bits, expected[0], expected[1], actual, previous, (mpfr_ptr)0);
    require(points(&f, expected), "two independently widened cache-isolated reference roundings");
    number_t native = evaluate(&f);
    require(num_is_valid(native), "native result");
    bool source_equal = reference_source(f.exponent, f.bits, f.cartesian, &f.reference_exponent) &&
                        reference_source(f.shift, f.bits, f.cartesian, &f.reference_shift);
    legacy_number_t reference = source_equal ? established(&f) : (legacy_number_t){0};
    bool value_equal = source_equal && legacy_num_is_finite(reference), precision_equal = value_equal;
    for (unsigned c = 0; c < 2; ++c) {
        number_t component = c ? num_imag_part(native) : num_real_part(native);
        require(test_num_real_to_mpfr(component, actual) && mpfr_equal_p(actual, expected[c]),
                "independent final native rounding");
        if (value_equal) {
            legacy_number_t old = c ? legacy_num_imag_part(reference) : legacy_num_real_part(reference);
            value_equal = bench_number_to_mpfr(old, previous) && mpfr_equal_p(previous, expected[c]);
            if (!value_equal && legacy_num_is_finite(old))
                mpfr_printf("# unequal_point,%u,%u,expected,%.45Ra,number,%.45Ra\n", id, c, expected[c], previous);
            if (!c || f.cartesian || !mpfr_zero_p(expected[c]))
                precision_equal = precision_equal && bench_result_precision_equal(component, old, f.bits);
            printf("# component,%u,%u,native_bits,%zu,legacy_number_bits,%zu\n", id, c,
                   num_get_prec_bits(component), legacy_num_get_prec_bits(old));
            legacy_num_destroy(&old);
        }
        num_destroy(&component);
    }
    precision_equal = precision_equal && value_equal;
    printf("# fixture,%u,bits,%zu,derivative,%u,source_equal,%u,value_equal,%u,precision_equal,%u\n",
           id, f.bits, f.inverse ? f.inverse_kind : f.derivative, source_equal, value_equal, precision_equal);
    puts("# reference_budgets,512,1024,cache_isolated,1");
    if (inverse) printf("# inverse_branch,%u,kind,%u\n", id, f.inverse_kind);
    num_destroy(&native); legacy_num_destroy(&reference);
    bench_measurements_t samples;
    require(bench_measure(run, &f, 1u | (precision_equal ? 2u : 0u), .02, &samples), "owning rotating observations");
    double cpu[2] = {0}, wall[2] = {0};
    for (unsigned engine = 0; engine < (precision_equal ? 2u : 1u); ++engine) {
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(samples.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(samples.wall[engine], wall + engine, &wall_flags), "independent clock flags");
        for (unsigned j = 0; j < BENCH_MEASURE_SAMPLES; ++j)
            printf("sample,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", id, engine, j, samples.repetitions[engine],
                   samples.cpu[engine][j], samples.wall[engine][j], (cpu_flags >> j) & 1u, (wall_flags >> j) & 1u);
    }
    if (precision_equal)
        printf("ratio,%u,1,%.9g,%.9g,%.12g,%.12g\n", id, cpu[0] / cpu[1], wall[0] / wall[1], cpu[0], cpu[1]);
    num_destroy(&f.exponent); num_destroy(&f.shift);
    legacy_num_destroy(&f.reference_exponent); legacy_num_destroy(&f.reference_shift);
    mpfr_clears(expected[0], expected[1], actual, previous, (mpfr_ptr)0);
    return 0;
}
