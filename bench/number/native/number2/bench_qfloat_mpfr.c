/**
 * @file bench_qfloat_mpfr.c
 * @brief Compare the existing double-double implementation with fixed-precision MPFR arithmetic.
 *
 * This local experiment compares public qfloat operations with MPFR at 106 and
 * 128 significant bits, using both reusable destinations and fresh result
 * lifetimes. Inputs have non-zero low components and are prepared outside timed
 * intervals. Independent 256-bit calculations check every input/output pair.
 * Rotating CPU/wall samples retain scheduling counts; no numerical backend is
 * introduced into number2 and no production build depends on this benchmark.
 */
#include <math.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <time.h>

#include "qfloat-t.h"

enum { INPUT_COUNT = 32, ENGINE_COUNT = 5, SAMPLE_COUNT = 9 };

typedef struct {
    const char *name;
    qfloat_t (*qfloat)(qfloat_t, qfloat_t);
    int (*mpfr)(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t);
} operation_t;

typedef struct {
    qfloat_t left[INPUT_COUNT], right[INPUT_COUNT];
    mpfr_t a[2][INPUT_COUNT], b[2][INPUT_COUNT];
    mpfr_t result[2];
} inputs_t;

static volatile double checksum;

static qfloat_t qfloat_sqrt(qfloat_t a, qfloat_t b) { (void)b; return qf_sqrt(a); }
static qfloat_t qfloat_exp(qfloat_t a, qfloat_t b) { (void)b; return qf_exp(a); }
static qfloat_t qfloat_log(qfloat_t a, qfloat_t b) { (void)b; return qf_log(a); }
static qfloat_t qfloat_sin(qfloat_t a, qfloat_t b) { (void)b; return qf_sin(a); }
static qfloat_t qfloat_atan(qfloat_t a, qfloat_t b) { (void)b; return qf_atan(a); }
static qfloat_t qfloat_gamma(qfloat_t a, qfloat_t b) { (void)b; return qf_gamma(a); }
static qfloat_t qfloat_erf(qfloat_t a, qfloat_t b) { (void)b; return qf_erf(a); }

static int real_sqrt(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    (void)b;
    return mpfr_sqrt(out, a, rounding);
}

static int real_exp(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    (void)b;
    return mpfr_exp(out, a, rounding);
}

static int real_log(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    (void)b;
    return mpfr_log(out, a, rounding);
}

static int real_sin(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    (void)b;
    return mpfr_sin(out, a, rounding);
}

static int real_atan(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    (void)b;
    return mpfr_atan(out, a, rounding);
}

static int real_gamma(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    (void)b;
    return mpfr_gamma(out, a, rounding);
}

static int real_erf(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    (void)b;
    return mpfr_erf(out, a, rounding);
}

static const operation_t operations[] = {
    {"add", qf_add, mpfr_add},
    {"sub", qf_sub, mpfr_sub},
    {"mul", qf_mul, mpfr_mul},
    {"div", qf_div, mpfr_div},
    {"sqrt", qfloat_sqrt, real_sqrt},
    {"exp", qfloat_exp, real_exp},
    {"log", qfloat_log, real_log},
    {"sin", qfloat_sin, real_sin},
    {"atan", qfloat_atan, real_atan},
    {"gamma", qfloat_gamma, real_gamma},
    {"erf", qfloat_erf, real_erf},
};

static const char *const engines[ENGINE_COUNT] = {
    "qfloat", "mpfr106_reuse", "mpfr128_reuse", "mpfr106_fresh", "mpfr128_fresh"
};

static void require(bool valid)
{
    if (!valid) {
        fputs("Floating-point comparison failed validation\n", stderr);
        exit(EXIT_FAILURE);
    }
}

static double seconds(clockid_t clock)
{
    struct timespec value;
    require(clock_gettime(clock, &value) == 0);
    return (double)value.tv_sec + (double)value.tv_nsec * 1e-9;
}

static void import_qfloat(mpfr_ptr out, qfloat_t value)
{
    mpfr_set_d(out, value.hi, MPFR_RNDN);
    mpfr_add_d(out, out, value.lo, MPFR_RNDN);
}

static void inputs_init(inputs_t *input)
{
    for (size_t i = 0; i < INPUT_COUNT; ++i) {
        input->left[i] = (qfloat_t){0.75 + (double)(i + 1) * 0x1.23456789abcdep-8,
                                   0x1.23456789abcdep-55 + (double)i * 0x1p-104};
        input->right[i] = (qfloat_t){1.75 + (double)(i + 1) * 0x1.abcdef0123456p-9,
                                    -0x1.13579bdf2468ap-54 - (double)i * 0x1p-103};
    }
    for (size_t profile = 0; profile < 2; ++profile) {
        mpfr_prec_t bits = profile ? 128 : 106;
        mpfr_init2(input->result[profile], bits);
        for (size_t i = 0; i < INPUT_COUNT; ++i) {
            mpfr_init2(input->a[profile][i], bits);
            mpfr_init2(input->b[profile][i], bits);
            import_qfloat(input->a[profile][i], input->left[i]);
            import_qfloat(input->b[profile][i], input->right[i]);
        }
    }
}

static void inputs_clear(inputs_t *input)
{
    for (size_t profile = 0; profile < 2; ++profile) {
        mpfr_clear(input->result[profile]);
        for (size_t i = 0; i < INPUT_COUNT; ++i) {
            mpfr_clear(input->a[profile][i]);
            mpfr_clear(input->b[profile][i]);
        }
    }
}

static double validate(const operation_t *operation, inputs_t *input)
{
    mpfr_t a, b, reference, got, error;
    mpfr_inits2(256, a, b, reference, got, error, (mpfr_ptr)NULL);
    double least_agreement = INFINITY;
    for (size_t i = 0; i < INPUT_COUNT; ++i) {
        import_qfloat(a, input->left[i]);
        import_qfloat(b, input->right[i]);
        operation->mpfr(reference, a, b, MPFR_RNDN);
        require(mpfr_number_p(reference) && !mpfr_zero_p(reference));
        import_qfloat(got, operation->qfloat(input->left[i], input->right[i]));
        require(mpfr_number_p(got));
        mpfr_sub(error, got, reference, MPFR_RNDN);
        mpfr_div(error, error, reference, MPFR_RNDN);
        double relative = fabs(mpfr_get_d(error, MPFR_RNDN));
        require(relative < 0x1p-90);
        if (relative)
            least_agreement = fmin(least_agreement, -log2(relative));
        for (size_t profile = 0; profile < 2; ++profile) {
            operation->mpfr(input->result[profile], input->a[profile][i], input->b[profile][i], MPFR_RNDN);
            mpfr_set_prec(got, profile ? 128 : 106);
            mpfr_set(got, reference, MPFR_RNDN);
            require(mpfr_equal_p(got, input->result[profile]));
            mpfr_set_prec(got, 256);
        }
    }
    mpfr_clears(a, b, reference, got, error, (mpfr_ptr)NULL);
    return least_agreement;
}

static void batch(const operation_t *operation, inputs_t *input, size_t engine, size_t rounds)
{
    if (engine == 0) {
        qfloat_t result = QF_ZERO;
        for (size_t round = 0; round < rounds; ++round)
            for (size_t i = 0; i < INPUT_COUNT; ++i)
                result = operation->qfloat(input->left[i], input->right[i]);
        checksum += result.hi + result.lo;
        return;
    }
    size_t profile = (engine - 1) % 2;
    if (engine <= 2) {
        for (size_t round = 0; round < rounds; ++round)
            for (size_t i = 0; i < INPUT_COUNT; ++i)
                operation->mpfr(input->result[profile], input->a[profile][i], input->b[profile][i], MPFR_RNDN);
        checksum += mpfr_get_d(input->result[profile], MPFR_RNDN);
    } else {
        mpfr_prec_t bits = profile ? 128 : 106;
        double last = 0;
        for (size_t round = 0; round < rounds; ++round) {
            for (size_t i = 0; i < INPUT_COUNT; ++i) {
                mpfr_t result;
                mpfr_init2(result, bits);
                operation->mpfr(result, input->a[profile][i], input->b[profile][i], MPFR_RNDN);
                if (round + 1 == rounds && i + 1 == INPUT_COUNT)
                    last = mpfr_get_d(result, MPFR_RNDN);
                mpfr_clear(result);
            }
        }
        checksum += last;
    }
}

static int compare(const void *left, const void *right)
{
    double a = *(const double *)left, b = *(const double *)right;
    return (a > b) - (a < b);
}

int main(void)
{
    inputs_t input;
    inputs_init(&input);
    printf("# compiler=%s mpfr=%s gmp=%s qfloat_bytes=%zu mpfr_control_bytes=%zu\n",
           __VERSION__, mpfr_get_version(), gmp_version, sizeof(qfloat_t), sizeof(__mpfr_struct));
    printf("# MPFR digit buffer bytes: 106=%zu 128=%zu; fresh includes init/clear, not a number2 wrapper\n",
           mpfr_custom_get_size(106), mpfr_custom_get_size(128));
    for (size_t op = 0; op < sizeof operations / sizeof operations[0]; ++op) {
        const operation_t *operation = &operations[op];
        printf("# validation=%s minimum_qfloat_relative_agreement_bits=%.3f\n", operation->name,
               validate(operation, &input));
        size_t rounds[ENGINE_COUNT];
        double cpu[ENGINE_COUNT][SAMPLE_COUNT], wall[ENGINE_COUNT][SAMPLE_COUNT];
        for (size_t engine = 0; engine < ENGINE_COUNT; ++engine) {
            rounds[engine] = 1;
            for (;;) {
                double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
                batch(operation, &input, engine, rounds[engine]);
                if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= 0.05)
                    break;
                rounds[engine] *= 2;
            }
        }
        for (size_t sample = 0; sample < SAMPLE_COUNT; ++sample) {
            for (size_t phase = 0; phase < ENGINE_COUNT; ++phase) {
                size_t engine = (sample + phase) % ENGINE_COUNT;
                struct rusage before, after;
                require(getrusage(RUSAGE_SELF, &before) == 0);
                double start = seconds(CLOCK_MONOTONIC), process = seconds(CLOCK_PROCESS_CPUTIME_ID);
                batch(operation, &input, engine, rounds[engine]);
                cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - process) / (rounds[engine] * INPUT_COUNT);
                wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - start) / (rounds[engine] * INPUT_COUNT);
                require(getrusage(RUSAGE_SELF, &after) == 0);
                printf("sample\t%s\t%s\t%zu\t%zu\t%.12g\t%.12g\t%ld\t%ld\n", operation->name,
                       engines[engine], sample, rounds[engine] * INPUT_COUNT, cpu[engine][sample], wall[engine][sample],
                       after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
            }
        }
        for (size_t engine = 0; engine < ENGINE_COUNT; ++engine) {
            qsort(cpu[engine], SAMPLE_COUNT, sizeof(double), compare);
            qsort(wall[engine], SAMPLE_COUNT, sizeof(double), compare);
            printf("median\t%s\t%s\t%.12g\t%.12g\t%.9f\n", operation->name, engines[engine],
                   cpu[engine][SAMPLE_COUNT / 2], wall[engine][SAMPLE_COUNT / 2],
                   cpu[engine][SAMPLE_COUNT / 2] / cpu[0][SAMPLE_COUNT / 2]);
        }
    }
    inputs_clear(&input);
    mpfr_free_cache();
    fprintf(stderr, "Consumed floating-point checksum: %.17g\n", checksum);
    return EXIT_SUCCESS;
}
