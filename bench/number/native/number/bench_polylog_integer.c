/**
 * @file bench_polylog_integer.c
 * @brief Original-source owning integer polylogarithm and chi timings with isolated accuracy references.
 *
 * A waited child computes two independently widened reference points without changing the timed
 * engines' caches. Equal values, actual component budgets and original input bits determine eligible
 * comparisons. Complete public result lifetimes and separately flagged CPU/wall samples are retained.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include <sqlite3.h>
#include <mpfr.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "test_numeric_reference.h"
#include "polylog_integer_reference.h"
#define MARS_NUMBER_BENCH_ORIGINAL_ACCESS
#include "bench_original_values.h"
#define MARS_NUMBER_BENCH_VALUES_ACCESS
#include "bench_reference_values.h"
#define MARS_NUMBER_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    number_t source, order;
    legacy_number_t reference, reference_order;
    size_t bits;
    unsigned index;
    bool chi, cartesian;
    volatile double sink;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) { fprintf(stderr, "FAIL owning integer polylog: %s errno=%d\n", message, errno); exit(1); }
}

static number_t evaluate(fixture_t *f)
{
    return f->chi ? num_legendre_chi(f->order, f->source) : num_polylog(f->order, f->source);
}

static legacy_number_t established(fixture_t *f)
{
    return f->chi ? legacy_num_legendre_chi(f->reference_order, f->reference) : legacy_num_polylog(f->reference_order, f->reference);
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
        bool ok = test_polylog_integer_reference(expected[0], expected[1], f->source, f->index,
                                                 f->chi, f->cartesian, 512) &&
                  test_polylog_integer_reference(wider[0], wider[1], f->source, f->index,
                                                 f->chi, f->cartesian, 1024);
        for (unsigned c = 0; ok && c < 2; ++c)
            ok = mpfr_equal_p(expected[c], wider[c]) && (!mpfr_zero_p(expected[c]) ||
                 mpfr_signbit(expected[c]) == mpfr_signbit(wider[c]));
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

/* Accuracy, original inputs and physical result precision qualify each complete-lifetime comparison. */
int main(int argc, char **argv)
{
    require(argc == 2, "usage: bench_polylog_integer CASE_ID");
    unsigned id = (unsigned)strtoul(argv[1], NULL, 10);
    sqlite3 *database = NULL;
    sqlite3_stmt *query = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT bits,orders,real,imaginary,chi,domain_error "
                              "FROM polylog_integer_case WHERE id=?1", -1, &query, NULL) == SQLITE_OK &&
            sqlite3_bind_int(query, 1, id) == SQLITE_OK && sqlite3_step(query) == SQLITE_ROW,
            "persistent original fixture");
    fixture_t f = {.bits = (size_t)sqlite3_column_int(query, 0), .chi = sqlite3_column_int(query, 4),
                   .cartesian = sqlite3_column_type(query, 3) != SQLITE_NULL};
    require(!sqlite3_column_int(query, 5) && !num_set_default_prec_bits(f.bits) && !legacy_num_set_default_prec_bits(f.bits),
            "valid-domain fixture and source defaults");
    f.order = num_create_from_string((const char *)sqlite3_column_text(query, 1));
    long index = strtol((const char *)sqlite3_column_text(query, 1), NULL, 10);
    number_t exact_index = num_create_from_long(index);
    require(num_eq(f.order, exact_index), "original mathematical integer order");
    num_destroy(&exact_index); f.index = (unsigned)index;
    require(bench_number_try_from_number(f.order, f.bits, false, &f.reference_order), "identical original order value");
    f.source = num_create_from_string((const char *)sqlite3_column_text(query, 2));
    if (f.cartesian) {
        number_t imaginary = num_create_from_string((const char *)sqlite3_column_text(query, 3));
        number_t joined = num_create_from_parts(f.source, imaginary);
        num_destroy(&f.source); num_destroy(&imaginary); f.source = joined;
    }
    require(num_is_valid(f.source), "complete original native source");
    mpfr_t expected[2], actual, previous;
    mpfr_inits2(f.bits, expected[0], expected[1], actual, previous, (mpfr_ptr)0);
    require(points(&f, expected), "two independently widened cache-isolated reference roundings");
    number_t native = evaluate(&f);
    require(num_is_valid(native), "native result");
    bool source_equal = bench_number_try_from_number(f.source, f.bits, f.cartesian, &f.reference);
    legacy_number_t reference = source_equal ? established(&f) : (legacy_number_t){0};
    bool value_equal = source_equal && legacy_num_is_finite(reference), precision_equal = value_equal;
    for (unsigned c = 0; c < 2; ++c) {
        number_t component = c ? num_imag_part(native) : num_real_part(native);
        require(test_num_real_to_mpfr(component, actual) && mpfr_equal_p(actual, expected[c]) &&
                (!mpfr_zero_p(actual) || !f.cartesian || mpfr_signbit(actual) == mpfr_signbit(expected[c])),
                "independent final native rounding");
        if (value_equal) {
            legacy_number_t old = c ? legacy_num_imag_part(reference) : legacy_num_real_part(reference);
            value_equal = bench_number_to_mpfr(old, previous) && mpfr_equal_p(previous, expected[c]);
            if (!value_equal && legacy_num_is_finite(old))
                mpfr_printf("# unequal_point,%u,%u,expected,%.45Ra,number,%.45Ra\n", id, c, expected[c], previous);
            value_equal = value_equal && (!mpfr_zero_p(previous) || !f.cartesian ||
                          mpfr_signbit(previous) == mpfr_signbit(expected[c]));
            if (c == 0 || f.cartesian || !mpfr_zero_p(expected[c]))
                precision_equal = precision_equal && bench_result_precision_equal(component, old, f.bits);
            printf("# component,%u,%u,native_bits,%zu,legacy_number_bits,%zu\n", id, c,
                   num_get_prec_bits(component), legacy_num_get_prec_bits(old));
            legacy_num_destroy(&old);
        }
        num_destroy(&component);
    }
    precision_equal = precision_equal && value_equal;
    printf("# fixture,%u,bits,%zu,order,%u,chi,%u,source_equal,%u,value_equal,%u,precision_equal,%u\n",
           id, f.bits, f.index, f.chi, source_equal, value_equal, precision_equal);
    puts("# reference_budgets,512,1024,cache_isolated,1");
    num_destroy(&native); legacy_num_destroy(&reference); sqlite3_finalize(query); sqlite3_close(database);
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
    if (precision_equal) printf("ratio,%u,1,%.9g,%.9g,%.12g,%.12g\n", id, cpu[0] / cpu[1], wall[0] / wall[1], cpu[0], cpu[1]);
    num_destroy(&f.source); num_destroy(&f.order); legacy_num_destroy(&f.reference); legacy_num_destroy(&f.reference_order);
    mpfr_clears(expected[0], expected[1], actual, previous, (mpfr_ptr)0);
    return 0;
}
