/**
 * @file bench_exact_circular.c
 * @brief Measure complete exact-angle circular results against direct owning MPFR results.
 *
 * Both engines receive the identical exact integer 2^k+1 and return the same
 * requested precision. Source construction and complete-bit validation precede
 * timing. Fresh and reused reference destinations remain separate. Nine rotating
 * observations retain raw CPU/wall times and their independently audited flags.
 */
#include <gmp.h>
#include <mpfr.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct {
    unsigned operation;
    size_t precision;
    number2_t source;
    mpfr_t input;
    mpfr_t reused;
} request_t;

static number2_t (*const methods[])(number2_t) = {
    num2_sin, num2_cos, num2_tan, num2_sec, num2_cosec, num2_cot
};
static int (*const references[])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
    mpfr_sin, mpfr_cos, mpfr_tan, mpfr_sec, mpfr_csc, mpfr_cot
};
static const char *const names[] = {"sin", "cos", "tan", "sec", "cosec", "cot"};
static volatile unsigned sink;

static void require(bool condition)
{
    if (!condition) {
        fputs("Exact circular benchmark validation failed\n", stderr);
        exit(1);
    }
}

static void run(void *context, unsigned engine, size_t count)
{
    request_t *request = context;
    if (!engine) {
        for (size_t i = 0; i < count; ++i) {
            number2_t value = methods[request->operation](request->source);
            require(num2_is_valid(value));
            sink += num2_is_valid(value);
            num2_destroy(&value);
        }
    } else if (engine == 2) {
        for (size_t i = 0; i < count; ++i) {
            mpfr_t value;
            mpfr_init2(value, request->precision);
            references[request->operation](value, request->input, MPFR_RNDN);
            require(mpfr_number_p(value));
            sink += mpfr_number_p(value);
            mpfr_clear(value);
        }
    } else {
        for (size_t i = 0; i < count; ++i) {
            references[request->operation](request->reused, request->input, MPFR_RNDN);
            require(mpfr_number_p(request->reused));
            sink += mpfr_number_p(request->reused);
        }
    }
}

static unsigned long parameter(const char *text, unsigned long maximum)
{
    char *end;
    unsigned long value = strtoul(text, &end, 10);
    require(*text && !*end && value <= maximum);
    return value;
}

/* Select one function, one output budget and one original exact source exponent. */
int main(int argc, char **argv)
{
    require(argc == 4);
    request_t request = {.operation = (unsigned)parameter(argv[1], 5), .precision = parameter(argv[2], 65536)};
    unsigned long exponent = parameter(argv[3], 4096);
    require(request.precision && exponent && !num2_set_default_prec_bits(request.precision));
    mpz_t integer;
    mpz_init_set_ui(integer, 1);
    mpz_mul_2exp(integer, integer, exponent);
    mpz_add_ui(integer, integer, 1);
    char *text = mpz_get_str(NULL, 10, integer);
    require(text != NULL);
    request.source = num2_create_from_string(text);
    free(text);
    require(num2_is_valid(request.source) && num2_is_exact(request.source));
    mpfr_init2(request.input, exponent + 1);
    mpfr_init2(request.reused, request.precision);
    require(!mpfr_set_z(request.input, integer, MPFR_RNDN));
    references[request.operation](request.reused, request.input, MPFR_RNDN);
    number2_t value = methods[request.operation](request.source);
    require(num2_is_valid(value) && num2_get_prec_bits(value) == request.precision);
    numr_t real = num2_real_borrow(value);
    numf_view_t view;
    require(numr_borrow_float(&real, &view));
    mpfr_t observed;
    mpfr_init2(observed, request.precision);
    mpz_import(integer, view.count, -1, sizeof(uint64_t), 0, 0, view.words);
    mpfr_set_z_2exp(observed, integer, view.scale, MPFR_RNDN);
    if (view.negative)
        mpfr_neg(observed, observed, MPFR_RNDN);
    require(mpfr_equal_p(observed, request.reused));
    num2_destroy(&value);
    mpfr_clear(observed);
    double minimum = .1;
    const char *duration = getenv("NUMBER2_BENCH_MIN_MS");
    if (duration) {
        unsigned long milliseconds = parameter(duration, 1000);
        require(milliseconds != 0);
        minimum = milliseconds * .001;
    }
    printf("# matched exact integer 2^%lu+1; source bits=%lu; output bits=%zu; MPFR=%s\n",
            exponent, exponent + 1, request.precision, mpfr_get_version());
    bench_measurements_t observations;
    require(bench_measure(run, &request, 1u | 4u | 8u, minimum, &observations));
    double cpu[4] = {0}, wall[4] = {0};
    for (unsigned engine = 0; engine < 4; ++engine) {
        if (engine == 1)
            continue;
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(observations.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(observations.wall[engine], wall + engine, &wall_flags));
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%s,%zu,%lu,%u,%u,%zu,%.12g,%.12g,%u,%u\n",
                    names[request.operation], request.precision, exponent, engine, sample,
                    observations.repetitions[engine], observations.cpu[engine][sample], observations.wall[engine][sample],
                    (cpu_flags >> sample) & 1, (wall_flags >> sample) & 1);
    }
    printf("ratio,%s,%zu,%lu,%.12g,%.12g,%.12g,%.12g\n", names[request.operation], request.precision, exponent,
            cpu[0] / cpu[2], wall[0] / wall[2], cpu[0] / cpu[3], wall[0] / wall[3]);
    mpz_clear(integer);
    mpfr_clear(request.input);
    mpfr_clear(request.reused);
    num2_destroy(&request.source);
    return sink == 0;
}
