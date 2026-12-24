/**
 * @file bench_divide_owning.c
 * @brief Complete public quotient/remainder result lifetimes against independently checked GMP results.
 *
 * The original multiword benchmark's seeded sources are retained. Both engines create and release
 * two independently owning results on every timed iteration; reusable-destination timings belong to
 * the separate driver. Original inputs and complete answers are compared outside the clock. Rotated
 * CPU and wall samples retain their original outlier flags. Fixed-source warmed measurements do not
 * establish cold or changing-source performance, and this reference-only target is never a dependency
 * of the production numerical archive or an ordinary test.
 */
#include <errno.h>
#include <gmp.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_BENCH_MEASURE_ACCESS
#include "bench_measure.h"

typedef struct _division_fixture_t {
    number2_t dividend, divisor;
    mpz_t reference_dividend, reference_divisor;
} division_fixture_t;

static void require(bool condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "Owning division benchmark failure: %s\n", message);
        exit(1);
    }
}

static bool equal(number2_t value, mpz_srcptr expected)
{
    number2_integer_view_t view;
    if (!num2_integer_borrow(&value, &view))
        return false;
    size_t count = mpz_size(expected);
    if (view.count != count || (count && view.negative != (mpz_sgn(expected) < 0)))
        return false;
    for (size_t i = 0; i < count; ++i)
        if (view.words[i] != mpz_getlimbn(expected, (mp_size_t)i))
            return false;
    return true;
}

static void run(void *context, unsigned engine, size_t repetitions)
{
    division_fixture_t *fixture = context;
    if (!engine) {
        for (size_t i = 0; i < repetitions; ++i) {
            number2_t quotient = {0}, remainder = {0};
            require(!num2_divmod(fixture->dividend, fixture->divisor, &quotient, &remainder), "owning native results");
            num2_destroy(&quotient);
            num2_destroy(&remainder);
        }
    } else {
        for (size_t i = 0; i < repetitions; ++i) {
            mpz_t quotient, remainder;
            mpz_init(quotient);
            mpz_init(remainder);
            mpz_tdiv_qr(quotient, remainder, fixture->reference_dividend, fixture->reference_divisor);
            mpz_clear(quotient);
            mpz_clear(remainder);
        }
    }
}

static uint64_t next_word(uint64_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 7;
    *state ^= *state << 17;
    return *state;
}

/* Preserve the established source stream, then measure two complete result lifetimes per call. */
int main(int argc, char **argv)
{
    require(argc == 4 || argc == 5, "usage: bench_divide_owning DIVIDEND_WORDS DIVISOR_WORDS SIGNS [MINIMUM_MS]");
    size_t count = strtoul(argv[1], NULL, 10), divisor_count = strtoul(argv[2], NULL, 10);
    unsigned signs = (unsigned)strtoul(argv[3], NULL, 10);
    require(count >= 2 && count <= 257 && divisor_count >= 2 && divisor_count <= count && signs < 4,
            "original input bounds");
    double minimum_seconds = .02;
    if (argc == 5) {
        char *end = NULL;
        errno = 0;
        double milliseconds = strtod(argv[4], &end);
        require(!errno && end != argv[4] && !*end && isfinite(milliseconds) &&
                milliseconds >= 1 && milliseconds <= 1000, "minimum sample duration from one through 1000 milliseconds");
        minimum_seconds = milliseconds * .001;
    }
    printf("# owning,fixed_source,minimum_ms,%.9g\n", minimum_seconds * 1000);
    uint64_t words[257], divisor[257], stream = UINT64_C(0x179ac355ce31bf);
    for (size_t i = 0; i < count; ++i)
        words[i] = next_word(&stream);
    words[count - 1] |= UINT64_C(1) << 63;
    for (size_t i = 0; i < divisor_count; ++i)
        divisor[i] = next_word(&stream);
    divisor[divisor_count - 1] |= UINT64_C(1) << 63;
    division_fixture_t fixture = {.dividend = num2_new(), .divisor = num2_new()};
    require(num2_set_words(&fixture.dividend, words, count, signs & 1) &&
            num2_set_words(&fixture.divisor, divisor, divisor_count, signs & 2), "complete original native sources");
    mpz_init(fixture.reference_dividend);
    mpz_init(fixture.reference_divisor);
    mpz_import(fixture.reference_dividend, count, -1, sizeof(*words), 0, 0, words);
    mpz_import(fixture.reference_divisor, divisor_count, -1, sizeof(*divisor), 0, 0, divisor);
    if (signs & 1)
        mpz_neg(fixture.reference_dividend, fixture.reference_dividend);
    if (signs & 2)
        mpz_neg(fixture.reference_divisor, fixture.reference_divisor);
    mpz_t expected_q, expected_r;
    mpz_init(expected_q);
    mpz_init(expected_r);
    mpz_tdiv_qr(expected_q, expected_r, fixture.reference_dividend, fixture.reference_divisor);
    number2_t quotient = {0}, remainder = {0};
    require(!num2_divmod(fixture.dividend, fixture.divisor, &quotient, &remainder) &&
            equal(quotient, expected_q) && equal(remainder, expected_r), "complete independent quotient and remainder");
    num2_destroy(&quotient);
    num2_destroy(&remainder);
    bench_measurements_t timings;
    require(bench_measure(run, &fixture, 3, minimum_seconds, &timings), "rotated complete owning samples");
    double cpu[2], wall[2];
    for (unsigned engine = 0; engine < 2; ++engine) {
        unsigned cpu_flags, wall_flags;
        require(bench_measure_audit(timings.cpu[engine], cpu + engine, &cpu_flags) &&
                bench_measure_audit(timings.wall[engine], wall + engine, &wall_flags), "preserved raw clock flags");
        for (unsigned sample = 0; sample < BENCH_MEASURE_SAMPLES; ++sample)
            printf("sample,%zu,%zu,%u,%u,%u,%zu,%.12g,%.12g,%u,%u\n", count, divisor_count, signs, engine, sample,
                    timings.repetitions[engine], timings.cpu[engine][sample], timings.wall[engine][sample],
                    (cpu_flags >> sample) & 1u, (wall_flags >> sample) & 1u);
    }
    require(equal(fixture.dividend, fixture.reference_dividend) && equal(fixture.divisor, fixture.reference_divisor),
            "complete original sources remain unchanged");
    printf("ratio,%zu,%zu,%u,%.9g,%.9g,%.12g,%.12g\n", count, divisor_count, signs,
            cpu[0] / cpu[1], wall[0] / wall[1], cpu[0], cpu[1]);
    num2_destroy(&fixture.dividend);
    num2_destroy(&fixture.divisor);
    mpz_clear(fixture.reference_dividend);
    mpz_clear(fixture.reference_divisor);
    mpz_clear(expected_q);
    mpz_clear(expected_r);
    return 0;
}
