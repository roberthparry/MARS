/**
 * @file test_gamma.c
 * @brief Independent gamma references for exact, dyadic, named and pole-adjacent real inputs.
 *
 * Two wider reference evaluations establish final roundings independently. Exact source distances
 * near log-gamma zeros survive input conversion. Integer identities cover small-precision midpoints;
 * source lifetimes, scope ownership, host rounding and invalid domains remain executable fixtures.
 * SQL-selected inverse targets and adjacent stored values check bounded Newton refinement in every host mode.
 * Retained non-real inputs check supported complex dispatch through independent MPC forward compositions.
 * An optional maximum caps precision matrices for a bounded implementation delta; absent that setting,
 * the ordinary suite retains all original cases and precisions through8192 bits.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <gmp.h>
#include <mpfr.h>
#include <mpc.h>
#include <pthread.h>
#include <sqlite3.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "number-t.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMBER_MATH_INTERNAL_ACCESS
#include "number_math.h"
#include "test_numeric_reference.h"
#include "gamma_complex_reference.h"
#include "polygamma_complex_reference.h"

static size_t assertions;
static const char *context;
static size_t current_precision, maximum_precision = SIZE_MAX;
static unsigned current_operation;
static size_t current_failure;

void *__real_malloc(size_t bytes);
void *__real_calloc(size_t count, size_t bytes);
void *__real_realloc(void *value, size_t bytes);

static _Thread_local size_t fail_at = SIZE_MAX, allocation_requests;

static bool allocation_failure(void)
{
    if (allocation_requests++ != fail_at)
        return false;
    errno = ENOMEM;
    return true;
}

void *__wrap_malloc(size_t bytes)
{
    return allocation_failure() ? NULL : __real_malloc(bytes);
}

void *__wrap_calloc(size_t count, size_t bytes)
{
    return allocation_failure() ? NULL : __real_calloc(count, bytes);
}

void *__wrap_realloc(void *value, size_t bytes)
{
    return allocation_failure() ? NULL : __real_realloc(value, bytes);
}

static void require(bool condition)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL gamma: %s p=%zu operation=%u failure=%zu assertion=%zu errno=%d\n",
                context, current_precision, current_operation, current_failure, assertions, errno);
        abort();
    }
}

/* A separate triangular-difference recurrence supplies exact even Bernoulli coefficients. */
static void coefficients(void)
{
    context = "independent exact Stirling coefficients";
    current_precision = 53;
    mpq_t differences[65], expected, actual;
    mpq_inits(expected, actual, (mpq_ptr)0);
    for (unsigned i = 0; i < 65; ++i)
        mpq_init(differences[i]);
    for (unsigned degree = 0; degree < 65; ++degree) {
        mpq_set_ui(differences[degree], 1, degree + 1);
        for (unsigned i = degree; i; --i) {
            mpq_sub(differences[i - 1], differences[i - 1], differences[i]);
            mpz_mul_ui(mpq_numref(differences[i - 1]), mpq_numref(differences[i - 1]), i);
            mpq_canonicalize(differences[i - 1]);
        }
        if (degree && !(degree & 1)) {
            mpq_set(expected, differences[0]);
            mpz_mul_ui(mpq_denref(expected), mpq_denref(expected), degree * (degree - 1));
            mpq_canonicalize(expected);
            number_t coefficient = numf_stirling_coefficient(degree / 2);
            require(num_is_valid(coefficient));
            require(test_num_to_q(coefficient, actual) && mpq_equal(actual, expected));
            num_destroy(&coefficient);
        }
    }
    errno = 0;
    number_t invalid = numf_stirling_coefficient(0);
    require(!num_is_valid(invalid) && errno == EINVAL);
    for (unsigned i = 0; i < 65; ++i)
        mpq_clear(differences[i]);
    mpq_clears(expected, actual, (mpq_ptr)0);
}

static void check_source(number_t source, mpq_srcptr input, size_t precision)
{
    size_t input_bits = mpz_sizeinbase(mpq_numref(input), 2) + mpz_sizeinbase(mpq_denref(input), 2);
    size_t work = input_bits + 2 * precision + 256;
    mpfr_t first, second, captured, expected;
    mpfr_inits2(work, first, second, captured, (mpfr_ptr)0);
    mpfr_init2(expected, precision);
    mpq_t actual, wanted, after;
    mpq_inits(actual, wanted, after, (mpq_ptr)0);
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int previous = fegetround();
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        mpfr_set_q(captured, input, MPFR_RNDN);
        if (logarithmic)
            mpfr_lngamma(first, captured, MPFR_RNDN);
        else
            mpfr_gamma(first, captured, MPFR_RNDN);
        mpfr_set_prec(captured, work + 256);
        mpfr_set_prec(second, work + 256);
        mpfr_set_q(captured, input, MPFR_RNDN);
        if (logarithmic)
            mpfr_lngamma(second, captured, MPFR_RNDN);
        else
            mpfr_gamma(second, captured, MPFR_RNDN);
        bool domain = !mpfr_number_p(first);
        if (!domain) {
            mpfr_set(expected, first, MPFR_RNDN);
            mpfr_prec_round(second, precision, MPFR_RNDN);
            require(mpfr_equal_p(expected, second));
            mpfr_get_q(wanted, expected);
        }
        size_t mode_count = precision <= 128 ? 4 : 1;
        for (size_t m = 0; m < mode_count; ++m) {
            require(!fesetround(modes[m]));
            errno = 0;
            number_t result = logarithmic ? num_lgamma(source) : num_gamma(source);
            if (domain) {
                require(!num_is_valid(result) && errno == EDOM);
            } else {
                require(num_is_valid(result) && num_is_real(result));
                require(!num_is_exact(result));
                require(num_get_prec_bits(result) == precision);
                require(test_num_to_q(result, actual));
                if (!mpq_equal(actual, wanted)) {
                    gmp_fprintf(stderr, "input=%Qd actual=%Qd expected=%Qd logarithmic=%u\n",
                                input, actual, wanted, logarithmic);
                    require(false);
                }
                num_destroy(&result);
            }
            require(fegetround() == modes[m]);
        }
    }
    require(!fesetround(previous));
    if (!num_is_immortal(source))
        require(test_num_to_q(source, after) && mpq_equal(after, input));
    mpq_clears(actual, wanted, after, (mpq_ptr)0);
    mpfr_clears(first, second, captured, expected, (mpfr_ptr)0);
}

static void real_cases(void)
{
    context = "real source grid";
    const size_t precisions[] = {1, 2, 7, 31, 53, 64, 106, 127, 128, 140, 149, 160, 192, 256, 512, 1024, 4096};
    const long numerators[] = {-33, -27, -17, -13, -9, -5, -1, 1, 3, 5, 7, 8, 9, 10, 16, 18, 41, 130, 1026};
    mpq_t exact;
    mpq_init(exact);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        for (size_t i = 0; i < sizeof(numerators) / sizeof(*numerators); ++i) {
            mpq_set_si(exact, numerators[i], 8);
            mpq_canonicalize(exact);
            number_t source = test_num_from_q(exact);
            require(num_is_valid(source));
            check_source(source, exact, precision);
            num_destroy(&source);
            mpfr_t captured;
            mpfr_init2(captured, precision);
            mpfr_set_q(captured, exact, MPFR_RNDN);
            source = test_num_from_mpfr(captured);
            mpfr_get_q(exact, captured);
            require(num_is_valid(source));
            check_source(source, exact, precision);
            num_destroy(&source);
            mpfr_clear(captured);
        }
        printf("PASS gamma real sources p=%zu\n", precision);
        fflush(stdout);
    }
    mpq_clear(exact);
}

static void endpoint_cases(void)
{
    context = "exact zero neighbours and integer halfway results";
    const size_t precisions[] = {1, 2, 3, 7, 53, 106, 256, 1024};
    mpq_t exact;
    mpq_init(exact);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        for (long integer = 1; integer <= 17; ++integer) {
            mpq_set_si(exact, integer, 1);
            number_t source = num_create_from_long(integer);
            require(num_is_valid(source));
            check_source(source, exact, precision);
            num_destroy(&source);
        }
        for (unsigned endpoint = 1; endpoint <= 2; ++endpoint) {
            for (int side = -1; side <= 1; side += 2) {
                size_t gap = 2 * precision + 37;
                mpq_set_ui(exact, endpoint, 1);
                mpq_mul_2exp(exact, exact, gap);
                if (side < 0)
                    mpz_sub_ui(mpq_numref(exact), mpq_numref(exact), 1);
                else
                    mpz_add_ui(mpq_numref(exact), mpq_numref(exact), 1);
                mpq_div_2exp(exact, exact, gap);
                number_t source = test_num_from_q(exact);
                require(num_is_valid(source));
                check_source(source, exact, precision);
                num_destroy(&source);
            }
        }
        printf("PASS gamma exact endpoints p=%zu\n", precision);
        fflush(stdout);
    }
    mpq_clear(exact);
}

static void poles(void)
{
    context = "poles and invalid arguments";
    current_precision = 53;
    require(!num_set_default_prec_bits(53));
    for (long i = -8; i <= 0; ++i) {
        number_t source = num_create_from_long(i);
        for (unsigned op = 0; op < 2; ++op) {
            errno = 0;
            number_t result = op ? num_lgamma(source) : num_gamma(source);
            require(!num_is_valid(result) && errno == EDOM);
        }
        num_destroy(&source);
    }
    number_t huge = number_shl_floor(NUM_NEG_ONE, 10000);
    require(num_is_valid(huge));
    errno = 0;
    number_t result = num_gamma(huge);
    require(!num_is_valid(result) && errno == EDOM);
    num_destroy(&huge);
    errno = 0;
    result = num_gamma((number_t){0});
    require(!num_is_valid(result) && errno == EINVAL);
}

static void named_cases(void)
{
    context = "named constants retain their identity at low precision";
    const size_t precisions[] = {1, 2, 7, 53, 106, 256, 1024};
    const number_t sources[] = {NUM_PI, NUM_E, NUM_EULER_MASCHERONI, NUM_PHI, NUM_LN2};
    mpq_t exact;
    mpq_init(exact);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        mpfr_t constant;
        mpfr_init2(constant, precision + 768);
        for (unsigned i = 0; i < sizeof(sources) / sizeof(*sources); ++i) {
            if (i == 0)
                mpfr_const_pi(constant, MPFR_RNDN);
            else if (i == 1) {
                mpfr_set_ui(constant, 1, MPFR_RNDN);
                mpfr_exp(constant, constant, MPFR_RNDN);
            } else if (i == 2)
                mpfr_const_euler(constant, MPFR_RNDN);
            else if (i == 3) {
                mpfr_sqrt_ui(constant, 5, MPFR_RNDN);
                mpfr_add_ui(constant, constant, 1, MPFR_RNDN);
                mpfr_div_2ui(constant, constant, 1, MPFR_RNDN);
            } else
                mpfr_const_log2(constant, MPFR_RNDN);
            mpfr_get_q(exact, constant);
            require(num_is_immortal(sources[i]));
            check_source(sources[i], exact, precision);
            require(num_is_immortal(sources[i]));
            require(num_get_default_prec_bits() == precision);
        }
        mpfr_clear(constant);
    }
    mpq_clear(exact);
}

static void dense_cases(void)
{
    context = "full-width captured operands";
    const size_t precisions[] = {53, 85, 106, 107, 128, 129, 140, 149, 160, 192, 256, 512, 1024, 4096, 8192};
    const long numerators[] = {1, 13, 17, 43, 71, 179, 707, 6000, -1, -29, -70, -133};
    mpq_t exact;
    mpq_init(exact);
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        mpfr_t captured;
        mpfr_init2(captured, precision);
        for (size_t i = 0; i < sizeof(numerators) / sizeof(*numerators); ++i) {
            mpfr_set_si(captured, numerators[i], MPFR_RNDN);
            mpfr_div_ui(captured, captured, 43, MPFR_RNDN);
            mpfr_get_q(exact, captured);
            number_t source = test_num_from_mpfr(captured);
            require(num_is_valid(source));
            check_source(source, exact, precision);
            num_destroy(&source);
        }
        mpfr_clear(captured);
        printf("PASS gamma dense operands p=%zu\n", precision);
        fflush(stdout);
    }
    mpq_clear(exact);
}

/* Independent reference bisection puts exact original inputs on both sides of a final rounding boundary. */
static void rounding_boundaries(void)
{
    context = "original captures adjacent to a log-Gamma rounding midpoint";
    const size_t precisions[] = {53, 106, 128};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        mpfr_t left, right, point, value, target, nearest;
        mpfr_inits2(precision + 512, left, right, point, value, target, (mpfr_ptr)0);
        mpfr_init2(nearest, precision);
        mpfr_set_d(left, 1.125, MPFR_RNDN);
        mpfr_set_d(right, 1.375, MPFR_RNDN);
        mpfr_digamma(value, right, MPFR_RNDU);
        require(mpfr_sgn(value) < 0);
        mpfr_set_d(point, 1.25, MPFR_RNDN);
        mpfr_lngamma(nearest, point, MPFR_RNDN);
        mpfr_set(target, nearest, MPFR_RNDN);
        mpfr_nextabove(nearest);
        require(!mpfr_add(target, target, nearest, MPFR_RNDN));
        require(!mpfr_div_2ui(target, target, 1, MPFR_RNDN));
        for (size_t step = 0; step < precision + 192; ++step) {
            require(!mpfr_add(point, left, right, MPFR_RNDN));
            require(!mpfr_div_2ui(point, point, 1, MPFR_RNDN));
            mpfr_lngamma(value, point, MPFR_RNDN);
            if (mpfr_cmp(value, target) > 0)
                mpfr_set(left, point, MPFR_RNDN);
            else
                mpfr_set(right, point, MPFR_RNDN);
        }
        mpfr_lngamma(value, left, MPFR_RNDD);
        require(mpfr_cmp(value, target) > 0);
        mpfr_lngamma(value, right, MPFR_RNDU);
        require(mpfr_cmp(value, target) < 0);
        mpq_t exact;
        mpq_init(exact);
        for (unsigned side = 0; side < 2; ++side) {
            mpfr_get_q(exact, side ? right : left);
            number_t source = test_num_from_q(exact);
            require(num_is_valid(source));
            check_source(source, exact, precision);
            num_destroy(&source);
        }
        mpq_clear(exact);
        mpfr_clears(left, right, point, value, target, nearest, (mpfr_ptr)0);
        printf("PASS Gamma original-source rounding neighbours p=%zu\n", precision);
        fflush(stdout);
    }
}

static number_t polygamma_three(number_t value)
{
    return num_polygamma(3, value);
}

static number_t polygamma_seven(number_t value)
{
    return num_polygamma(7, value);
}

static number_t polygamma_sixteen(number_t value)
{
    return num_polygamma(16, value);
}

static number_t polygamma_large_order(number_t value)
{
    return num_polygamma(257, value);
}

static void allocation_case(number_t (*operation)(number_t), number_t source)
{
    number_t expected = operation(source), before = num_clone(source);
    size_t saved = num_get_default_prec_bits();
    require(num_is_valid(expected) && num_is_valid(before));
    allocation_requests = 0;
    number_t baseline = operation(source);
    size_t requests = allocation_requests;
    require(num_is_valid(baseline) && num_eq(baseline, expected));
    num_destroy(&baseline);
    for (size_t failure = 0; failure <= requests + 1; ++failure) {
        current_failure = failure;
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        number_t result = operation(source);
        int reported = errno;
        bool injected = allocation_requests > failure;
        fail_at = SIZE_MAX;
        if (injected)
            require(!num_is_valid(result) && reported == ENOMEM);
        else
            require(num_is_valid(result) && num_eq(result, expected));
        num_destroy(&result);
        require(num_is_valid(source) && num_eq(source, before));
        require(num_get_default_prec_bits() == saved);
    }
    num_destroy(&before);
    num_destroy(&expected);
}

static void allocation_failures(void)
{
    context = "ordinary deterministic allocation-failure propagation";
    static number_t (*const operations[])(number_t) = {
        num_gamma, num_lgamma, num_digamma, num_trigamma, num_tetragamma,
        polygamma_three, polygamma_seven, polygamma_sixteen, polygamma_large_order
    };
    const size_t precisions[] = {53, 1024};
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        mpfr_t captured;
        mpfr_init2(captured, precision);
        mpfr_set_ui(captured, 17, MPFR_RNDN);
        mpfr_div_ui(captured, captured, 43, MPFR_RNDN);
        number_t source = test_num_from_mpfr(captured);
        require(num_is_valid(source));
        for (unsigned operation = 0; operation < sizeof(operations) / sizeof(*operations); ++operation) {
            current_operation = operation;
            allocation_case(operations[operation], source);
        }
        num_destroy(&source);
        mpfr_set_si(captured, -513, MPFR_RNDN);
        mpfr_div_2ui(captured, captured, 2, MPFR_RNDN);
        source = test_num_from_mpfr(captured);
        require(num_is_valid(source));
        for (unsigned operation = 2; operation < 8; ++operation) {
            current_operation = operation + sizeof(operations) / sizeof(*operations);
            allocation_case(operations[operation], source);
        }
        num_destroy(&source);
        mpfr_clear(captured);
    }
}

typedef struct {
    size_t requests;
    int failure;
} cold_report_t;

/* The parent never warms a native cache. Each ordinary child starts from the same fresh cache
 * state and verifies a separately rounded half-integer identity after one selected allocation fails. */
static cold_report_t cold_evaluate(unsigned order, size_t precision, size_t failure, unsigned shifts)
{
    static number_t (*const operations[])(number_t) = {num_digamma, num_trigamma, num_tetragamma};
    cold_report_t report = {0};
    mpfr_t expected, actual;
    mpfr_init2(expected, precision + 256);
    mpfr_init2(actual, precision);
    if (!order) {
        mpfr_set_ui(expected, 1, MPFR_RNDN);
        mpfr_div_2ui(expected, expected, 1, MPFR_RNDN);
        mpfr_digamma(expected, expected, MPFR_RNDN);
    } else if (order == 1) {
        mpfr_const_pi(expected, MPFR_RNDN);
        mpfr_sqr(expected, expected, MPFR_RNDN);
        mpfr_div_2ui(expected, expected, 1, MPFR_RNDN);
    } else if (order == 2) {
        mpfr_zeta_ui(expected, 3, MPFR_RNDN);
        mpfr_mul_si(expected, expected, -14, MPFR_RNDN);
    } else {
        mpfr_t factorial, factor;
        mpfr_inits2(precision + 256, factorial, factor, (mpfr_ptr)0);
        mpfr_fac_ui(factorial, order, MPFR_RNDN);
        mpfr_set_ui_2exp(factor, 1, order + 1, MPFR_RNDN);
        mpfr_sub_ui(factor, factor, 1, MPFR_RNDN);
        mpfr_zeta_ui(expected, order + 1, MPFR_RNDN);
        mpfr_mul(expected, expected, factor, MPFR_RNDN);
        mpfr_mul(expected, expected, factorial, MPFR_RNDN);
        if (!(order & 1))
            mpfr_neg(expected, expected, MPFR_RNDN);
        mpfr_mul_2ui(factorial, factorial, order + 1, MPFR_RNDN);
        mpfr_add(expected, expected, factorial, MPFR_RNDN);
        if (shifts) {
            mpfr_fac_ui(factorial, order, MPFR_RNDN);
            mpfr_t at, power;
            mpfr_inits2(precision + 256, at, power, (mpfr_ptr)0);
            for (unsigned k = 1; k <= shifts; ++k) {
                mpfr_set_ui(at, 2 * k + 1, MPFR_RNDN);
                mpfr_div_2ui(at, at, 1, MPFR_RNDN);
                mpfr_pow_ui(power, at, order + 1, MPFR_RNDN);
                mpfr_div(power, factorial, power, MPFR_RNDN);
                mpfr_add(expected, expected, power, MPFR_RNDN);
            }
            mpfr_clears(at, power, (mpfr_ptr)0);
        }
        mpfr_clears(factorial, factor, (mpfr_ptr)0);
    }
    if (order <= 2)
        mpfr_add_ui(expected, expected, order == 0 ? 2 : order == 1 ? 4 : 16, MPFR_RNDN);
    mpfr_prec_round(expected, precision, MPFR_RNDN);
    if (num_set_default_prec_bits(precision))
        report.failure = 1;
    number_t source = num_create_from_frac(-(long)(2 * shifts + 1), 2);
    if (!num_is_valid(source))
        report.failure = 1;
    allocation_requests = 0;
    fail_at = failure;
    errno = 0;
    number_t answer = report.failure ? (number_t){0} :
        order <= 2 ? operations[order](source) : num_polygamma(order, source);
    int reported = errno;
    report.requests = allocation_requests;
    fail_at = SIZE_MAX;
    bool injected = failure != SIZE_MAX && report.requests > failure;
    if (injected) {
        report.failure = num_is_valid(answer) || reported != ENOMEM;
        num_destroy(&answer);
        if (!report.failure)
            answer = order <= 2 ? operations[order](source) : num_polygamma(order, source);
    }
    if (!report.failure) {
        mpq_t exact;
        mpq_init(exact);
        report.failure = !num_is_valid(answer) || !test_num_to_q(answer, exact);
        if (!report.failure) {
            mpfr_set_q(actual, exact, MPFR_RNDN);
            report.failure = !mpfr_equal_p(expected, actual);
        }
        mpq_clear(exact);
    }
    report.failure |= num_get_default_prec_bits() != precision || num_scope_is_active();
    num_destroy(&answer);
    num_destroy(&source);
    mpfr_clears(expected, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return report;
}

static cold_report_t cold_process(cold_report_t (*evaluate)(unsigned, size_t, size_t, unsigned),
                                    unsigned order, size_t precision, size_t failure, unsigned shifts)
{
    int channel[2];
    require(pipe(channel) == 0);
    pid_t child = fork();
    require(child >= 0);
    if (!child) {
        close(channel[0]);
        cold_report_t report = evaluate(order, precision, failure, shifts);
        ssize_t written;
        do {
            written = write(channel[1], &report, sizeof(report));
        } while (written < 0 && errno == EINTR);
        close(channel[1]);
        _exit(written == (ssize_t)sizeof(report) && !report.failure ? 0 : 1);
    }
    close(channel[1]);
    cold_report_t report = {0};
    ssize_t received;
    do {
        received = read(channel[0], &report, sizeof(report));
    } while (received < 0 && errno == EINTR);
    close(channel[0]);
    int status = 0;
    pid_t waited;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    current_operation = order;
    current_failure = failure;
    require(received == (ssize_t)sizeof(report) && waited == child && WIFEXITED(status) && WEXITSTATUS(status) == 0);
    return report;
}

static void cold_case(unsigned order, size_t precision, unsigned shifts)
{
    cold_report_t baseline = cold_process(cold_evaluate, order, precision, SIZE_MAX, shifts);
    require(baseline.requests >= 16 && baseline.requests < SIZE_MAX / 64);
    size_t injected = 0;
    for (size_t sample = 0; sample < 64; ++sample) {
        size_t failure = sample < 16 ? sample :
            16 + (baseline.requests + 1 - 16) * (sample - 16) / 47;
        cold_report_t report = cold_process(cold_evaluate, order, precision, failure, shifts);
        injected += report.requests > failure;
    }
    printf("PASS fresh-cache Gamma derivative order=%u p=%zu shifts=%u requests=%zu selected_points=64 injected=%zu\n",
           order, precision, shifts, baseline.requests, injected);
    fflush(stdout);
}

static void cold_cache_failures(void)
{
    context = "fresh-cache deterministic allocation failures";
    const size_t precisions[] = {53, 1024};
    const unsigned orders[] = {0, 1, 2, 3, 7, 16, 257};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        for (unsigned selected = 0; selected < sizeof(orders) / sizeof(*orders); ++selected)
            cold_case(orders[selected], precision, 0);
        cold_case(3, precision, 128);
        cold_case(7, precision, 128);
        cold_case(16, precision, 128);
    }
}


static number_t (*const inverse_functions[3])(number_t) = {
    num_digammainv, num_trigammainv, num_tetragammainv
};

static void inverse_ownership(number_t (*const *functions)(number_t), unsigned count, long numerator, long denominator)
{
    context = "inverse Gamma-family source, scope and failure ownership";
    const size_t precisions[] = {53, 256};
    for (unsigned p = 0; p < 2; ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        number_t source = num_create_from_double((double)numerator / denominator);
        number_t named = num_const_prec(numerator < 0 ? NUM_NEG_PI_2 : NUM_PI, precision);
        number_t cartesian = num_create_from_parts(source, NUM_ZERO);
        require(num_is_valid(source) && num_is_valid(named) && num_is_valid(cartesian));
        number_t inputs[] = {source, named, cartesian};
        require(!num_set_default_prec_bits(17));
        for (unsigned order = 0; order < count; ++order) {
            current_operation = order;
            for (unsigned selected = 0; selected < 3; ++selected) {
                context = "inverse initial result with a different default precision";
                size_t input_precision = num_get_effective_prec_bits(inputs[selected]);
                number_t original = num_clone(inputs[selected]);
                number_t expected = functions[order](inputs[selected]);
                require(num_is_valid(original) && num_is_valid(expected));
                require(num_get_effective_prec_bits(expected) == input_precision);
                allocation_requests = 0;
                number_t baseline = functions[order](inputs[selected]);
                size_t requests = allocation_requests;
                require(num_is_valid(baseline) && num_eq(baseline, expected));
                num_destroy(&baseline);
                num_scope_t *probe_scope = num_scope_enter();
                require(probe_scope != NULL);
                allocation_requests = 0;
                number_t probe = functions[order](inputs[selected]);
                requests = allocation_requests;
                require(num_is_valid(probe) && num_eq(probe, expected));
                num_destroy(&probe);
                num_scope_leave(&probe_scope);
                context = "inverse selected allocation failures, scopes and immediate retries";
                size_t samples = requests <= 16 ? requests + 2 : 49;
                for (size_t sample = 0; sample < samples; ++sample) {
                    current_failure = requests <= 16 || sample < 16 ? sample :
                        16 + (requests - 17) * (sample - 16) / 31;
                    if (requests > 16 && sample == 48)
                        current_failure = requests;
                    num_scope_t *scope = num_scope_enter();
                    require(scope != NULL);
                    allocation_requests = 0;
                    fail_at = current_failure;
                    errno = 0;
                    number_t result = functions[order](inputs[selected]);
                    int reported = errno;
                    bool injected = allocation_requests > current_failure;
                    fail_at = SIZE_MAX;
                    /* Optional identity work may recover after an allocation failure. A successful
                     * fallback must retain the complete result; a failed call still reports ENOMEM. */
                    require(injected && !num_is_valid(result) ? reported == ENOMEM :
                        num_is_valid(result) && num_eq(result, expected) &&
                        num_get_effective_prec_bits(result) == input_precision);
                    num_destroy(&result);
                    number_t retry = functions[order](inputs[selected]);
                    require(num_is_valid(retry) && num_eq(retry, expected));
                    require(num_eq(inputs[selected], original) && num_get_default_prec_bits() == 17);
                    retry = num_scope_detach(retry);
                    num_scope_leave(&scope);
                    require(num_is_valid(retry) && num_eq(retry, expected));
                    num_destroy(&retry);
                }
                num_destroy(&expected);
                num_destroy(&original);
            }
        }
        num_destroy(&cartesian);
        num_destroy(&named);
        num_destroy(&source);
    }
    current_failure = SIZE_MAX;
}

/* Retained non-real fixtures exercise the supported complex dispatch, with independent forward compositions. */
static void complex_inverse_case(number_t (*inverse)(number_t), number_t source, unsigned order,
                                  bool logarithmic, unsigned offset)
{
    context = "supported complex inverse dispatch and independent forward residual";
    size_t saved = num_get_default_prec_bits(), bits = saved > 256 ? 256 : saved;
    int mode = fegetround();
    require(!num_set_default_prec_bits(bits));
    NUM_SCOPE(scope);
    number_t before = num_clone(source), answer = inverse(source);
    require(num_is_finite(answer) && num_get_effective_prec_bits(answer) == bits);
    number_t point = offset ? num_add(num_add(answer, num_new_with_prec_bits(bits + 128)), NUM_ONE) : answer;
    mpc_t expected, confirm, target;
    mpc_init2(expected, bits + 64); mpc_init2(confirm, bits + 64); mpc_init2(target, bits + 64);
    for (unsigned pass = 0; pass < 2; ++pass) {
        mpc_ptr result = pass ? confirm : expected;
        bool ok = order < 3 ? test_polygamma_complex_reference(point, order, pass ? 768 : 512, result) :
                              test_gamma_complex_reference(point, logarithmic, pass ? 768 : 512, result);
        require(ok);
    }
    require(mpfr_equal_p(mpc_realref(expected), mpc_realref(confirm)) &&
            mpfr_equal_p(mpc_imagref(expected), mpc_imagref(confirm)));
    mpc_set_ui(target, 1, MPC_RNDNN); mpfr_set_ui(mpc_imagref(target), 1, MPFR_RNDN);
    mpc_sub(expected, expected, target, MPC_RNDNN);
    mpfr_t error, tolerance;
    mpfr_inits2(bits + 64, error, tolerance, (mpfr_ptr)0);
    mpc_abs(error, expected, MPFR_RNDU);
    mpfr_set_ui_2exp(tolerance, 1, 16 - (mpfr_exp_t)bits, MPFR_RNDD);
    require(mpfr_cmp(error, tolerance) < 0 && num_eq(source, before) &&
            num_get_default_prec_bits() == bits && fegetround() == mode);
    mpfr_clears(error, tolerance, (mpfr_ptr)0);
    mpc_clear(expected); mpc_clear(confirm); mpc_clear(target);
    require(!num_set_default_prec_bits(saved));
}

static void inverse_cases(void)
{
    context = "independent positive-branch Gamma inverses";
    const size_t precisions[] = {1, 7, 53, 106, 256, 1024, 4096};
    const long targets[][2] = {{-32, 1}, {-2, 1}, {-1, 8}, {0, 1}, {17, 43}, {1, 8}, {1, 1}, {3, 1}, {64, 1}};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    int rounding = fegetround();
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        const char *only_precision = getenv("NUMBER_TEST_INVERSE_PRECISION");
        if (only_precision && precision != strtoul(only_precision, NULL, 10))
            continue;
        require(!num_set_default_prec_bits(precision));
        for (unsigned order = 0; order < 3; ++order) {
            const char *only_order = getenv("NUMBER_TEST_INVERSE_ORDER");
            if (only_order && order != strtoul(only_order, NULL, 10))
                continue;
            current_operation = order;
            for (unsigned selected = 0; selected < sizeof(targets) / sizeof(*targets); ++selected) {
                if (order && (order == 1 ? targets[selected][0] <= 0 : targets[selected][0] >= 0))
                    continue;
                const char *only_case = getenv("NUMBER_TEST_INVERSE_CASE");
                if (only_case && selected != strtoul(only_case, NULL, 10))
                    continue;
                printf("REFERENCE Gamma inverse order=%u precision=%zu target=%ld/%ld\n",
                       order, precision, targets[selected][0], targets[selected][1]);
                fflush(stdout);
                mpfr_t target, expected, confirm, actual;
                mpfr_init2(target, 4 * precision + 1024);
                mpfr_inits2(precision, expected, confirm, actual, (mpfr_ptr)0);
                mpfr_set_si(target, targets[selected][0], MPFR_RNDN);
                mpfr_div_ui(target, target, targets[selected][1], MPFR_RNDN);
                require(test_gamma_inverse_reference(expected, target, order, 512));
                require(test_gamma_inverse_reference(confirm, target, order, 768));
                require(mpfr_equal_p(expected, confirm));
                printf("EVALUATE Gamma inverse order=%u precision=%zu target=%ld/%ld\n",
                       order, precision, targets[selected][0], targets[selected][1]);
                fflush(stdout);
                number_t source = num_create_from_frac(targets[selected][0], targets[selected][1]);
                number_t original = num_clone(source);
                require(num_is_valid(source) && num_is_valid(original));
                size_t count = precision <= 106 ? 4 : 1;
                for (size_t mode = 0; mode < count; ++mode) {
                    require(!fesetround(modes[mode]));
                    number_t result = inverse_functions[order](source);
                    require(num_is_valid(result) && num_get_effective_prec_bits(result) == precision);
                    require(test_num_to_mpfr(result, actual) && mpfr_equal_p(actual, expected));
                    require(num_eq(source, original) && num_get_default_prec_bits() == precision);
                    num_destroy(&result);
                }
                require(!fesetround(FE_TONEAREST));
                num_destroy(&original);
                num_destroy(&source);
                mpfr_clears(target, expected, confirm, actual, (mpfr_ptr)0);
            }
        }
        printf("PASS positive Gamma inverses precision=%zu\n", precision);
        fflush(stdout);
    }
    require(!fesetround(rounding));
    for (unsigned order = 0; order < 2; ++order) {
        errno = 0;
        number_t invalid = inverse_functions[order]((number_t){0});
        require(!num_is_valid(invalid) && errno == EINVAL);
        number_t nonreal = num_create_from_parts(NUM_ONE, NUM_ONE);
        require(num_is_valid(nonreal));
        errno = 0;
        complex_inverse_case(inverse_functions[order], nonreal, order, false, 0);
        num_destroy(&nonreal);
    }
    number_t domain[] = {NUM_ZERO, num_create_from_long(-1)};
    for (unsigned i = 0; i < 2; ++i) {
        errno = 0;
        number_t invalid = num_trigammainv(domain[i]);
        require(!num_is_valid(invalid) && errno == EDOM);
        num_destroy(domain + i);
    }
    number_t tetra_domain[] = {NUM_ZERO, NUM_ONE};
    for (unsigned i = 0; i < 2; ++i) {
        errno = 0;
        number_t invalid = num_tetragammainv(tetra_domain[i]);
        require(!num_is_valid(invalid) && errno == EDOM);
    }
    inverse_ownership(inverse_functions, 2, 17, 43);
    inverse_ownership(inverse_functions + 2, 1, -17, 43);
}

/* Exponent range must not collapse the inverse seed or confuse a finite target with zero. */
static void tetragamma_inverse_extremes(void)
{
    context = "tetragamma inverse compact extreme exponents";
    const size_t precisions[] = {1, 7, 53, 106, 256};
    const int exponents[] = {-4096, -127, -32, 32, 127, 4096};
    current_operation = 2;
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        for (unsigned selected = 0; selected < sizeof(exponents) / sizeof(*exponents); ++selected) {
            current_failure = selected;
            number_t magnitude = num_pow_int(NUM_TWO, exponents[selected]);
            number_t source = num_is_valid(magnitude) ? num_neg(magnitude) : (number_t){0};
            require(num_is_valid(source));
            mpfr_t target, expected, confirm, actual;
            mpfr_init2(target, 2 * precision + 1024);
            mpfr_inits2(precision, expected, confirm, actual, (mpfr_ptr)0);
            mpfr_set_si_2exp(target, -1, exponents[selected], MPFR_RNDN);
            require(test_gamma_inverse_reference(expected, target, 2, 512));
            require(test_gamma_inverse_reference(confirm, target, 2, 768));
            require(mpfr_equal_p(expected, confirm));
            number_t result = num_tetragammainv(source);
            require(num_is_valid(result) && num_get_effective_prec_bits(result) == precision);
            require(test_num_to_mpfr(result, actual) && mpfr_equal_p(actual, expected));
            require(num_get_default_prec_bits() == precision);
            num_destroy(&result);
            num_destroy(&source);
            num_destroy(&magnitude);
            mpfr_clears(target, expected, confirm, actual, (mpfr_ptr)0);
        }
        printf("PASS tetragamma inverse extreme exponents p=%zu\n", precision);
        fflush(stdout);
    }
    current_failure = SIZE_MAX;
}

static number_t (*const gamma_branch_functions[5])(number_t) = {
    num_gammainv, num_gammainv_m1, num_lgammainv, num_lgammainv_m1, num_factorialinv
};

static bool gamma_branch_reference(mpfr_ptr output, mpfr_srcptr target, unsigned operation, size_t extra)
{
    if (operation == 4)
        return test_factorial_inverse_reference(output, target, extra);
    return test_gamma_branch_reference(output, target, (operation & 1) != 0, (operation & 2) != 0, extra);
}

/* This first diagnostic checks the defining equation with independent MPFR functions. Wider
 * independent root solves below will separately check the final nearest-even bit. */
static void gamma_branch_smoke(void)
{
    context = "positive Gamma branch defining equations";
    const size_t precisions[] = {53, 106, 256, 1024};
    const long targets[][2] = {{9, 10}, {1, 1}, {5, 4}, {2, 1}, {10, 1}, {1000, 1}};
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        require(!num_set_default_prec_bits(precision));
        for (unsigned operation = 0; operation < 5; ++operation) {
            current_operation = operation;
            for (unsigned selected = 0; selected < sizeof(targets) / sizeof(*targets); ++selected) {
                current_failure = selected;
                long numerator = targets[selected][0];
                if ((operation & 2) != 0 && !selected)
                    numerator = -1;
                number_t target = num_create_from_frac(numerator, targets[selected][1]);
                require(num_is_valid(target));
                printf("INPUT Gamma branch operation=%u precision=%zu target=%ld/%ld\n",
                       operation, precision, numerator, targets[selected][1]);
                fflush(stdout);
                number_t answer = gamma_branch_functions[operation](target);
                require(num_is_valid(answer) && num_get_prec_bits(answer) == precision);
                mpfr_t x, y, value, slope, error, bound;
                mpfr_inits2(precision + 128, x, y, value, slope, error, bound, (mpfr_ptr)0);
                require(test_num_to_mpfr(answer, x));
                if (operation == 4)
                    mpfr_add_ui(x, x, 1, MPFR_RNDN);
                mpfr_set_si(y, numerator, MPFR_RNDN);
                mpfr_div_ui(y, y, targets[selected][1], MPFR_RNDN);
                if (!(operation & 2))
                    mpfr_log(y, y, MPFR_RNDN);
                mpfr_lngamma(value, x, MPFR_RNDN);
                mpfr_sub(error, value, y, MPFR_RNDN);
                mpfr_abs(error, error, MPFR_RNDN);
                mpfr_digamma(slope, x, MPFR_RNDN);
                mpfr_abs(slope, slope, MPFR_RNDN);
                mpfr_mul_2si(bound, slope, mpfr_get_exp(x) - (mpfr_exp_t)precision + 2, MPFR_RNDN);
                mpfr_set_ui_2exp(value, 1, 4 - 2 * (mpfr_exp_t)precision, MPFR_RNDN);
                mpfr_add(bound, bound, value, MPFR_RNDN);
                require(mpfr_cmp(error, bound) <= 0);
                require((operation & 1) ? mpfr_cmp_d(x, 1.462) < 0 : mpfr_cmp_d(x, 1.461) > 0);
                require(mpfr_sgn(x) > 0);
                mpfr_clears(x, y, value, slope, error, bound, (mpfr_ptr)0);
                num_destroy(&answer);
                num_destroy(&target);
            }
        }
        printf("PASS positive Gamma branch equations precision=%zu\n", precision);
        fflush(stdout);
    }
    current_failure = SIZE_MAX;
}

static void gamma_branch_compare(number_t source, mpfr_srcptr target, unsigned operation, size_t precision)
{
    current_operation = operation;
    size_t calling_precision = num_get_default_prec_bits();
    mpfr_t expected, confirm, actual;
    mpfr_inits2(precision, expected, confirm, actual, (mpfr_ptr)0);
    printf("REFERENCE Gamma branch operation=%u precision=%zu case=%zu\n", operation, precision, current_failure);
    fflush(stdout);
    context = "Gamma branch independent reference";
    require(gamma_branch_reference(expected, target, operation, 512));
    require(gamma_branch_reference(confirm, target, operation, 768));
    require(mpfr_equal_p(expected, confirm));
    number_t original = num_clone(source);
    require(num_is_valid(original));
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    context = "Gamma branch final rounding, source and default preservation";
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]));
        number_t answer = gamma_branch_functions[operation](source);
        require(num_is_valid(answer) && num_get_effective_prec_bits(answer) == precision);
        require(test_num_to_mpfr(answer, actual) && mpfr_equal_p(expected, actual));
        require(num_eq(source, original) && num_get_default_prec_bits() == calling_precision &&
                fegetround() == modes[mode]);
        num_destroy(&answer);
    }
    require(!fesetround(FE_TONEAREST));
    num_destroy(&original);
    mpfr_clears(expected, confirm, actual, (mpfr_ptr)0);
}

/* Persistent high-precision targets exercise final Newton certificates with independent MPFR roots. */
static void gamma_branch_refinement_cases(void)
{
    context = "stored Gamma inverse refinement targets";
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,operation,bits,source_text,step_exponent,step_sign "
                              "FROM gamma_inverse_refinement_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK);
    size_t saved = num_get_default_prec_bits(), inspected = 0, available = 0;
    int saved_mode = fegetround(), status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        unsigned operation = (unsigned)sqlite3_column_int(rows, 1);
        size_t precision = current_precision = (size_t)sqlite3_column_int(rows, 2);
        current_failure = (size_t)sqlite3_column_int(rows, 0);
        require(operation < 5 && precision >= 32 && precision <= 8192);
        ++available;
        if (precision > maximum_precision) continue;
        NUM_SCOPE(scope);
        require(!num_set_default_prec_bits(precision));
        number_t parsed = num_create_from_string((const char *)sqlite3_column_text(rows, 3));
        number_t source = num_add(parsed, num_new_with_prec_bits(precision));
        int sign = sqlite3_column_int(rows, 5);
        if (sign) source = num_add(source, num_ldexp(num_create_from_long(sign), sqlite3_column_int(rows, 4)));
        require(num_is_finite(source) && num_get_prec_bits(source) == precision);
        mpfr_t target;
        mpfr_init2(target, 2 * precision + 1024);
        require(test_num_to_mpfr(source, target) && !num_set_default_prec_bits(precision + 17));
        gamma_branch_compare(source, target, operation, precision);
        mpfr_clear(target);
        ++inspected;
    }
    require(status == SQLITE_DONE && available);
    sqlite3_finalize(rows); sqlite3_close(database);
    require(!num_set_default_prec_bits(saved) && !fesetround(saved_mode));
    printf("PASS stored Gamma inverse refinement: %zu cases\n", inspected);
}

/* Named targets regenerate mathematically; reference constants are formed independently at high precision. */
static void gamma_branch_named_identities(size_t precision)
{
    number_t constants[] = {NUM_SQRT_PI_OVER_TWO, NUM_SQRT_PI};
    mpfr_t target, expected, actual;
    mpfr_init2(target, 2 * precision + 1024);
    mpfr_inits2(precision, expected, actual, (mpfr_ptr)0);
    for (unsigned branch = 0; branch < 2; ++branch) {
        number_t source = num_const_prec(constants[branch], precision);
        require(num_is_valid(source));
        mpfr_const_pi(target, MPFR_RNDN);
        if (!branch) mpfr_div_2ui(target, target, 1, MPFR_RNDN);
        mpfr_sqrt(target, target, MPFR_RNDN);
        current_failure = branch;
        gamma_branch_compare(source, target, branch, precision);
        if (!branch) gamma_branch_compare(source, target, 4, precision);
        else {
            number_t answer = num_gammainv_m1(source);
            mpfr_set_d(expected, .5, MPFR_RNDN);
            require(num_is_valid(answer) && test_num_to_mpfr(answer, actual) && mpfr_equal_p(actual, expected));
            num_destroy(&answer);
        }
        num_destroy(&source);
    }
    mpfr_clears(target, expected, actual, (mpfr_ptr)0);
}

static void gamma_branch_named_cases(void)
{
    const size_t precisions[] = {1, 7, 53, 106, 256};
    int original = fegetround();
    for (unsigned i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        const char *selection = getenv("NUMBER_TEST_BRANCH_PRECISION");
        size_t precision = current_precision = precisions[i];
        if (precision > maximum_precision || (selection && precision != strtoul(selection, NULL, 10))) continue;
        require(!num_set_default_prec_bits(precision));
        gamma_branch_named_identities(precision);
    }
    require(!fesetround(original));
}

static void gamma_branch_identities(size_t precision)
{
    context = "Gamma inverse integer halfway and named half-integer identities";
    const unsigned long roots[] = {2, 3, 4, 5, 7, 8, 12, 24, 48, 96, 192};
    mpfr_t expected, actual;
    mpfr_inits2(precision, expected, actual, (mpfr_ptr)0);
    for (unsigned selected = 0; selected < sizeof(roots) / sizeof(*roots); ++selected) {
        number_t source = num_factorial(roots[selected] - 1);
        number_t answer = num_is_valid(source) ? num_gammainv(source) : (number_t){0};
        mpfr_set_ui(expected, roots[selected], MPFR_RNDN);
        require(num_is_valid(source) && num_is_valid(answer));
        require(test_num_to_mpfr(answer, actual) && mpfr_equal_p(actual, expected));
        num_destroy(&answer);
        answer = num_factorialinv(source);
        mpfr_set_ui(expected, roots[selected] - 1, MPFR_RNDN);
        require(num_is_valid(answer));
        require(test_num_to_mpfr(answer, actual) && mpfr_equal_p(actual, expected));
        num_destroy(&answer);
        num_destroy(&source);
    }
    gamma_branch_named_identities(precision);
    mpfr_clears(expected, actual, (mpfr_ptr)0);
}

static void gamma_branch_domains(void)
{
    for (unsigned operation = 0; operation < 5; ++operation) {
        current_operation = operation;
        number_t targets[3] = {0};
        targets[1] = num_create_from_frac(-1, 8);
        targets[2] = num_create_from_parts(NUM_ONE, NUM_ONE);
        for (unsigned selected = 0; selected < 3; ++selected) {
            if (selected == 2)
                complex_inverse_case(gamma_branch_functions[operation], targets[selected], 3,
                                       (operation & 2) != 0, operation >> 2);
            else {
                errno = 0;
                number_t invalid = gamma_branch_functions[operation](targets[selected]);
                require(!num_is_valid(invalid) && errno == (selected ? EDOM : EINVAL));
            }
            num_destroy(targets + selected);
        }
    }
}

static void gamma_branch_cases(void)
{
    context = "independent positive Gamma and log Gamma branches";
    const size_t precisions[] = {1, 2, 3, 7, 53, 106, 256, 1024, 4096};
    const long targets[][2] = {{9, 10}, {1, 1}, {5, 4}, {2, 1}, {10, 1}, {1000, 1}};
    int rounding = fegetround();
    for (unsigned p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        const char *only_precision = getenv("NUMBER_TEST_BRANCH_PRECISION");
        if (only_precision && precision != strtoul(only_precision, NULL, 10))
            continue;
        require(!num_set_default_prec_bits(precision));
        gamma_branch_identities(precision);
        mpfr_t target, zero, alpha, minimum;
        mpfr_inits2(4 * precision + 1024, target, zero, minimum, (mpfr_ptr)0);
        mpfr_init2(alpha, 2 * precision + 512);
        for (unsigned operation = 0; operation < 5; ++operation) {
            const char *only_operation = getenv("NUMBER_TEST_BRANCH_OPERATION");
            if (only_operation && operation != strtoul(only_operation, NULL, 10))
                continue;
            for (unsigned selected = 0; selected < sizeof(targets) / sizeof(*targets); ++selected) {
                current_failure = selected;
                long numerator = (operation & 2) != 0 && !selected ? -1 : targets[selected][0];
                mpfr_set_si(target, numerator, MPFR_RNDN);
                mpfr_div_ui(target, target, targets[selected][1], MPFR_RNDN);
                number_t source = num_create_from_frac(numerator, targets[selected][1]);
                require(num_is_valid(source));
                gamma_branch_compare(source, target, operation, precision);
                num_destroy(&source);
            }
            if (precision <= 1024) {
                current_failure = 6;
                mpfr_set_zero(zero, 1);
                require(test_gamma_inverse_reference(alpha, zero, 0, 512));
                mpfr_lngamma(minimum, alpha, MPFR_RNDN);
                if (!(operation & 2))
                    mpfr_exp(minimum, minimum, MPFR_RNDN);
                mpfr_set_ui_2exp(target, 1, -(mpfr_exp_t)(2 * precision), MPFR_RNDN);
                mpfr_add(target, minimum, target, MPFR_RNDN);
                mpq_t exact;
                mpq_init(exact);
                mpfr_get_q(exact, target);
                number_t source = test_num_from_q(exact);
                require(num_is_valid(source));
                gamma_branch_compare(source, target, operation, precision);
                num_destroy(&source);
                mpq_clear(exact);
            }
        }
        mpfr_clear(alpha);
        mpfr_clears(target, zero, minimum, (mpfr_ptr)0);
        printf("PASS positive Gamma branches precision=%zu\n", precision);
        fflush(stdout);
    }
    require(!fesetround(rounding));
    gamma_branch_domains();
    inverse_ownership(gamma_branch_functions, 5, 5, 4);
    current_failure = SIZE_MAX;
}

/* Each fork starts before any native Gamma cache is warmed in the parent. A selected failed
 * allocation must preserve that cache state sufficiently for an immediate independent retry. */
static cold_report_t gamma_branch_cold_evaluate(unsigned operation, size_t precision, size_t failure, unsigned unused)
{
    (void)unused;
    cold_report_t report = {0};
    mpfr_t target, expected, actual;
    mpfr_init2(target, precision + 768);
    mpfr_inits2(precision, expected, actual, (mpfr_ptr)0);
    mpfr_set_ui(target, 5, MPFR_RNDN);
    mpfr_div_2ui(target, target, 2, MPFR_RNDN);
    if (!gamma_branch_reference(expected, target, operation, 512))
        report.failure = 1;
    if (num_set_default_prec_bits(precision))
        report.failure = 1;
    number_t source = num_create_from_frac(5, 4), answer = {0};
    if (!num_is_valid(source))
        report.failure = 1;
    if (!report.failure) {
        allocation_requests = 0;
        fail_at = failure;
        errno = 0;
        answer = gamma_branch_functions[operation](source);
        int reported = errno;
        report.requests = allocation_requests;
        bool injected = allocation_requests > failure;
        fail_at = SIZE_MAX;
        if (injected && !num_is_valid(answer)) {
            report.failure = reported != ENOMEM;
            num_destroy(&answer);
            if (!report.failure)
                answer = gamma_branch_functions[operation](source);
        }
        if (!report.failure)
            report.failure = !num_is_valid(answer) || !test_num_to_mpfr(answer, actual) ||
                             !mpfr_equal_p(actual, expected);
        report.failure |= num_get_default_prec_bits() != precision || num_scope_is_active();
    }
    num_destroy(&answer);
    num_destroy(&source);
    mpfr_clears(target, expected, actual, (mpfr_ptr)0);
    mpfr_free_cache();
    return report;
}

typedef struct {
    number_t source;
    number_t result;
    unsigned operation;
    bool workspace_closed;
} gamma_thread_t;

/* The shared source is borrowed; every worker publishes a distinct owner to be released after join. */
static void *gamma_branch_thread(void *context)
{
    gamma_thread_t *thread = context;
    size_t saved = num_get_default_prec_bits();
    thread->result = gamma_branch_functions[thread->operation](thread->source);
    thread->workspace_closed = !num_scope_is_active() && num_get_default_prec_bits() == saved;
    return NULL;
}

static void gamma_branch_threads(void)
{
    require(!num_set_default_prec_bits(53));
    number_t source = num_create_from_double(1.25);
    require(num_is_valid(source));
    gamma_thread_t inputs[5] = {0};
    pthread_t threads[5];
    for (unsigned operation = 0; operation < 5; ++operation) {
        inputs[operation].source = source;
        inputs[operation].operation = operation;
        require(!pthread_create(threads + operation, NULL, gamma_branch_thread, inputs + operation));
    }
    mpfr_t target, expected, actual;
    mpfr_init2(target, 512);
    mpfr_inits2(53, expected, actual, (mpfr_ptr)0);
    mpfr_set_d(target, 1.25, MPFR_RNDN);
    for (unsigned operation = 0; operation < 5; ++operation) {
        current_operation = operation;
        require(!pthread_join(threads[operation], NULL));
        require(inputs[operation].workspace_closed && num_is_valid(inputs[operation].result));
        require(gamma_branch_reference(expected, target, operation, 512));
        require(test_num_to_mpfr(inputs[operation].result, actual) && mpfr_equal_p(expected, actual));
        num_destroy(&inputs[operation].result);
    }
    mpfr_clears(target, expected, actual, (mpfr_ptr)0);
    num_destroy(&source);
}

static void gamma_branch_cold_cases(void)
{
    context = "fresh Gamma inverse coefficient and turning-point allocation recovery";
    const size_t precisions[] = {53, 1024};
    for (unsigned p = 0; p < 2; ++p) {
        size_t precision = current_precision = precisions[p];
        if (precision > maximum_precision)
            continue;
        for (unsigned operation = 0; operation < (p ? 1u : 5u); ++operation) {
            cold_report_t baseline = cold_process(gamma_branch_cold_evaluate, operation, precision, SIZE_MAX, 0);
            require(baseline.requests >= 16 && baseline.requests < SIZE_MAX / 64);
            size_t injected = 0;
            for (size_t sample = 0; sample < 64; ++sample) {
                size_t failure = sample < 16 ? sample : 16 + (baseline.requests + 1 - 16) * (sample - 16) / 47;
                cold_report_t report = cold_process(gamma_branch_cold_evaluate, operation, precision, failure, 0);
                injected += report.requests > failure;
            }
            printf("PASS fresh Gamma inverse operation=%u p=%zu requests=%zu selected_points=64 injected=%zu\n",
                   operation, precision, baseline.requests, injected);
            fflush(stdout);
        }
    }
    current_failure = SIZE_MAX;
    gamma_branch_threads();
}

static void gamma_branch_ownership(void)
{
    inverse_ownership(gamma_branch_functions, 5, 5, 4);
}

int main(int argc, char **argv)
{
    if (argc > 2)
        return 2;
    /* An optional delta cap leaves every original precision and selection in the default suite. */
    const char *cap = getenv("NUMBER_GAMMA_MAX_PRECISION");
    if (cap) {
        char *end = NULL;
        maximum_precision = strtoul(cap, &end, 10);
        if (!maximum_precision || !end || *end)
            return 2;
    }
    const char *selected = argc == 2 ? argv[1] : "all";
    static const struct {
        const char *name;
        void (*run)(void);
        bool ordinary;
    } selections[] = {
        {"coefficients",     coefficients,            true},
        {"real",             real_cases,              true},
        {"endpoints",        endpoint_cases,          true},
        {"poles",            poles,                   true},
        {"named",            named_cases,             true},
        {"dense",            dense_cases,             true},
        {"rounding",         rounding_boundaries,     true},
        {"allocation",       allocation_failures,     true},
        {"inverses",         inverse_cases,           true},
        {"tetra-extremes",   tetragamma_inverse_extremes, true},
        {"branches",         gamma_branch_cases,      true},
        {"branch-refinement", gamma_branch_refinement_cases, true},
        {"branch-domains",   gamma_branch_domains,    false},
        {"branch-named",     gamma_branch_named_cases, false},
        {"branch-smoke",     gamma_branch_smoke,      false},
        {"cold",             cold_cache_failures,     false},
        {"branch-cold",      gamma_branch_cold_cases, false},
        {"branch-ownership", gamma_branch_ownership,  false},
    };
    bool all = !strcmp(selected, "all"), matched = false;
    /* This bounded scan occurs once at test-process startup, outside numerical timings. */
    for (unsigned i = 0; i < sizeof(selections) / sizeof(*selections); ++i) {
        if ((all && selections[i].ordinary) || !strcmp(selected, selections[i].name)) {
            matched = true;
            selections[i].run();
        }
    }
    if (!matched)
        return 2;
    printf("PASS gamma family: %zu assertions\n", assertions);
    mpfr_free_cache();
    return 0;
}
