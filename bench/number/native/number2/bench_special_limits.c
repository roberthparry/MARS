/**
 * @file bench_special_limits.c
 * @brief Complete owning timings of discrete mathematical limits at matched physical precision.
 *
 * Persistent fixtures supply exact inputs and mathematical expectations. Public Number results are
 * admitted unchanged only after source, classification, sign and precision checks. Direct MPFR error
 * and Ei operations, plus explicitly labelled E1/Li compositions, form separate owning references.
 * No reference inverse-erf operation exists in MPFR. All CPU/wall observations and outlier flags survive.
 */
#include <complex.h>
#include <errno.h>
#include <math.h>
#include <mpfr.h>
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>

#include "number-t.h"
#include "number2-t.h"
#include "special_limits_reference.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

static number2_t (*const candidates[])(number2_t) = {
    num2_erf, num2_erfc, num2_erfinv, num2_erfcinv, num2_Ei, num2_E1, num2_Li,
    num2_normal_cdf, num2_normal_pdf, num2_normal_logpdf, num2_normal_pdfinv, num2_normal_logpdfinv
};
static number_t (*const established[])(number_t) = {
    num_erf, num_erfc, num_erfinv, num_erfcinv, num_Ei, num_E1, num_Li,
    num_normal_cdf, num_normal_pdf, num_normal_logpdf, num_normal_pdfinv, num_normal_logpdfinv
};
static const char *const names[] = {"erf_limit", "erfc_limit", "erfinv_limit", "erfcinv_limit",
                                    "Ei_limit", "E1_limit", "Li_limit", "normal_cdf_limit", "normal_pdf_limit",
                                    "normal_logpdf_limit", "normal_pdfinv_limit", "normal_logpdfinv_limit"};

typedef struct {
    size_t precision;
    unsigned family;
    number2_t source;
    number_t previous;
    mpfr_t input;
    test_special_limit_fn reference;
} fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL special-limit benchmark errno=%d: %s\n", errno, message);
        exit(1);
    }
}

static bool component_matches(number2_t value, mpfr_srcptr wanted, size_t precision)
{
    if (!num2_is_valid(value) || num2_get_prec_bits(value) != precision ||
        num2_is_nan(value) != !!mpfr_nan_p(wanted) || num2_is_inf(value) != !!mpfr_inf_p(wanted)) return false;
    if (mpfr_nan_p(wanted)) return true;
    return num2_to_double(value) == mpfr_get_d(wanted, MPFR_RNDN) &&
           !!signbit(num2_to_double(value)) == !!mpfr_signbit(wanted);
}

static bool established_matches(number_t value, mpfr_srcptr wanted, size_t precision)
{
    if (num_get_prec_bits(value) != precision ||
        num_is_nan(value) != !!mpfr_nan_p(wanted) || num_is_inf(value) != !!mpfr_inf_p(wanted)) return false;
    if (mpfr_nan_p(wanted)) return true;
    return num_to_double(value) == mpfr_get_d(wanted, MPFR_RNDN) &&
           !!signbit(num_to_double(value)) == !!mpfr_signbit(wanted);
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    const fixture_t *fixture = context;
    for (size_t iteration = 0; iteration < repetitions; ++iteration) {
        if (!engine) {
            number2_t result = candidates[fixture->family](fixture->source);
            require(num2_is_valid(result), "timed candidate limit owner");
            num2_destroy(&result);
        } else if (engine == 1) {
            number_t result = established[fixture->family](fixture->previous);
            require(num_get_prec_bits(result) == fixture->precision, "timed established limit budget");
            num_destroy(&result);
        } else {
            mpfr_t result;
            mpfr_init2(result, fixture->precision);
            fixture->reference(result, fixture->input, MPFR_RNDN);
            mpfr_clear(result);
        }
    }
}

/* Admit each engine before taking nine rotating complete-result observations. */
int main(int argc, char **argv)
{
    if (argc != 4) return 2;
    fixture_t fixture = {.precision = strtoul(argv[1], NULL, 10)};
    unsigned selected = (unsigned)strtoul(argv[2], NULL, 10), shape = (unsigned)strtoul(argv[3], NULL, 10);
    if (shape > 2 || fixture.precision < 1 || fixture.precision > 6656 ||
        num2_set_default_prec_bits(fixture.precision) || num_set_default_prec_bits(fixture.precision)) return 2;
    sqlite3 *database = NULL;
    sqlite3_stmt *row = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM special_limit_case WHERE id=?1", -1, &row, NULL) == SQLITE_OK &&
            sqlite3_bind_int(row, 1, (int)selected) == SQLITE_OK && sqlite3_step(row) == SQLITE_ROW,
            "persistent exact mathematical limit");
    fixture.family = (unsigned)sqlite3_column_int(row, 1);
    const char *text = (const char *)sqlite3_column_text(row, 2);
    const char *expected_text = (const char *)sqlite3_column_text(row, 3);
    bool flip = sqlite3_column_int(row, 4) != 0;
    require(fixture.family < sizeof(candidates) / sizeof(*candidates), "direct family index");
    fixture.reference = test_special_limit_operation(fixture.family);
    require(fixture.reference != NULL, "independent direct or composite real operation");
    mpfr_t wanted, actual;
    mpfr_init2(fixture.input, fixture.precision);
    mpfr_init2(wanted, fixture.precision); mpfr_init2(actual, fixture.precision);
    require(!mpfr_set_str(fixture.input, text, 10, MPFR_RNDN) &&
            !mpfr_set_str(wanted, expected_text, 10, MPFR_RNDN), "independent input and expectation");
    double input = strtod(text, NULL);
    number2_t real = num2_create_from_double(input), imaginary = num2_create_from_double(shape == 2 ? -0.0 : 0.0);
    fixture.source = shape ? num2_create_from_parts(real, imaginary) : num2_clone(real);
    num2_destroy(&real); num2_destroy(&imaginary);
    number_t original = num_create_from_double(input);
    number_t budgeted = num_const_prec(original, fixture.precision);
    if (shape) {
        number_t pair = num_create_from_cdouble(CMPLX(input, shape == 2 ? -0.0 : 0.0));
        fixture.previous = num_as_complex_prec(pair, fixture.precision);
        num_destroy(&pair);
    } else fixture.previous = num_clone(budgeted);
    num_destroy(&original); num_destroy(&budgeted);
    /* All admitted finite coordinates are exactly representable integers or signed zeros. */
    bool source_equal = num_get_prec_bits(fixture.previous) == fixture.precision;
    number_t old_real = num_real_part(fixture.previous), old_imaginary = num_imag_part(fixture.previous);
    source_equal = source_equal && established_matches(old_real, fixture.input, fixture.precision);
    if (shape) source_equal = source_equal && num_is_zero(old_imaginary) &&
        !!signbit(num_to_double(old_imaginary)) == (shape == 2);
    num_destroy(&old_real); num_destroy(&old_imaginary);
    sqlite3_finalize(row); sqlite3_close(database);
    number2_t answer = candidates[fixture.family](fixture.source);
    number2_t r = num2_real_part(answer), i = num2_imag_part(answer);
    require(component_matches(r, wanted, fixture.precision), "native mathematical limit and precision");
    if (shape) require(mpfr_nan_p(wanted) ? num2_is_nan(i) : num2_is_zero(i) &&
        !!signbit(num2_to_double(i)) == ((shape == 2) != flip), "native Cartesian zero side");
    num2_destroy(&r); num2_destroy(&i); num2_destroy(&answer);
    unsigned enabled = 1;
    bool matched = false, exported = false, policy = false;
    size_t physical = 0;
    if (source_equal) {
        number_t previous = established[fixture.family](fixture.previous);
        number_t previous_real = num_real_part(previous), previous_imaginary = num_imag_part(previous);
        physical = num_get_prec_bits(previous);
        exported = physical != 0;
        policy = physical == fixture.precision && num_get_prec_bits(previous_real) == fixture.precision &&
                 (!shape || num_get_prec_bits(previous_imaginary) == fixture.precision);
        matched = established_matches(previous_real, wanted, fixture.precision);
        if (shape) matched = matched && num_get_prec_bits(previous_imaginary) == fixture.precision &&
            (mpfr_nan_p(wanted) ? num_is_nan(previous_imaginary) : num_is_zero(previous_imaginary) &&
             !!signbit(num_to_double(previous_imaginary)) == ((shape == 2) != flip));
        matched = matched && policy;
        num_destroy(&previous_real); num_destroy(&previous_imaginary); num_destroy(&previous);
        if (matched) enabled |= 2;
    }
    printf("# input,%s,%zu,%u,shape=%u\n# established_sources_equal,%u\n", names[fixture.family],
           fixture.precision, selected, shape, source_equal);
    printf("# engine,1,Number-public,exported,%u,precision,%zu,policy,%u,correct,%u\n",
           exported, physical, policy, matched);
    bool direct = !shape && fixture.family != 2 && fixture.family != 3;
    if (direct) {
        fixture.reference(actual, fixture.input, MPFR_RNDN);
        require((mpfr_nan_p(wanted) && mpfr_nan_p(actual)) ||
                (mpfr_equal_p(wanted, actual) && mpfr_signbit(wanted) == mpfr_signbit(actual)),
                "direct independent reference limit");
        enabled |= 4;
    }
    printf("# engine,2,%s,exported,%u,precision,%zu,policy,%u,correct,%u\n",
           fixture.family < 5 ? "MPFR-owning" : "MPFR-owning-composition", direct, fixture.precision, direct, direct);
    fflush(stdout);
    if (!getenv("NUMBER2_BENCH_VALIDATE_ONLY")) {
        const char *minimum = getenv("NUMBER2_BENCH_MIN_MS");
        bench_measurements_t observations;
        require(bench_measure(run, &fixture, enabled, minimum ? strtod(minimum, NULL) * .001 : .03,
                              &observations), "sequential calibrated observations");
        double cpu[3] = {0}, wall[3] = {0};
        for (unsigned engine = 0; engine < 3; ++engine) {
            if (!((enabled >> engine) & 1)) continue;
            unsigned cpu_flags, wall_flags;
            require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                    bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags), "per-clock outlier audit");
            for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
                printf("sample,%s,%zu,%u,%u,%zu,%.12g,%.12g,%u,%u\n", names[fixture.family], fixture.precision,
                       engine, sample, observations.repetitions[engine], observations.cpu[engine][sample],
                       observations.wall[engine][sample], (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
            printf("median,%s,%zu,%u,%.12g,%.12g,%.6f\n", names[fixture.family], fixture.precision,
                   engine, cpu[engine], wall[engine], cpu[0] / cpu[engine]);
        }
    }
    num2_destroy(&fixture.source); num_destroy(&fixture.previous);
    mpfr_clears(fixture.input, wanted, actual, (mpfr_ptr)0);
    mpfr_free_cache();
}
