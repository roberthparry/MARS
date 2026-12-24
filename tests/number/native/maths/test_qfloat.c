/**
 * @file test_qfloat.c
 * @brief Persistent exact native-pair conversions with independent MPFR/GMP rounding oracles.
 *
 * Original literals are captured independently in the reference engine before both rounding decisions.
 * Explicit --emit-reference-sql prints maintenance updates without changing the catalogue; ordinary
 * execution opens it read-only and verifies its stored encodings in every hardware rounding direction.
 * Stateful sparse values exercise low components beyond106 relative bits. No memory tool is run.
 */
#include <errno.h>
#include <fenv.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpfr.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "test_numeric_reference.h"

static size_t assertions;
static unsigned selected;
static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};

typedef struct {
    mpq_t exact;
    mpfr_t floating;
    bool inexact;
} reference_t;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL qfloat case=%u assertion=%zu errno=%d: %s\n", selected, assertions, errno, message);
        abort();
    }
}

static uint64_t encoding(double value)
{
    uint64_t result = UINT64_C(0x7ff8000000000000);
    if (!isnan(value)) memcpy(&result, &value, sizeof(result));
    return result;
}

static bool same(qfloat_t a, qfloat_t b)
{
    return encoding(a.hi) == encoding(b.hi) && encoding(a.lo) == encoding(b.lo);
}

/* Directed references certify each binary64 result without a finite-precision midpoint assumption. */
static double exact_double(mpq_srcptr source)
{
    mpfr_t lower, upper;
    mpfr_init2(lower, 128); mpfr_init2(upper, 128);
    double result = 0;
    for (size_t precision = 128;; precision *= 2) {
        require(precision <= 65536, "reference boundary resolves within its explicit resource limit");
        mpfr_set_prec(lower, precision); mpfr_set_prec(upper, precision);
        mpfr_set_q(lower, source, MPFR_RNDD); mpfr_set_q(upper, source, MPFR_RNDU);
        result = mpfr_get_d(lower, MPFR_RNDN);
        if (encoding(result) == encoding(mpfr_get_d(upper, MPFR_RNDN))) break;
    }
    mpfr_clear(lower); mpfr_clear(upper);
    return result;
}

static qfloat_t exact_pair(mpq_srcptr source)
{
    qfloat_t result = {exact_double(source), 0};
    if (!isfinite(result.hi)) return result;
    mpq_t leading, residual;
    mpq_init(leading); mpq_init(residual);
    mpq_set_d(leading, result.hi); mpq_sub(residual, source, leading);
    result.lo = exact_double(residual);
    mpq_clear(leading); mpq_clear(residual);
    return result;
}

static qfloat_t floating_pair(mpfr_srcptr source)
{
    qfloat_t result = {mpfr_get_d(source, MPFR_RNDN), 0};
    if (!isfinite(result.hi)) return result;
    mpfr_t residual;
    mpfr_init2(residual, mpfr_get_prec(source));
    mpfr_sub_d(residual, source, result.hi, MPFR_RNDN);
    result.lo = mpfr_get_d(residual, MPFR_RNDN);
    mpfr_clear(residual);
    return result;
}

static void reference_init(reference_t *source, const char *text, size_t precision, int shift)
{
    mpq_init(source->exact); mpfr_init2(source->floating, precision);
    source->inexact = strpbrk(text, ".eE") != NULL;
    if (source->inexact) {
        require(!mpfr_set_str(source->floating, text, 10, MPFR_RNDN), "independent floating literal");
        mpfr_mul_2si(source->floating, source->floating, shift, MPFR_RNDN);
    } else {
        require(!mpq_set_str(source->exact, text, 10), "independent exact literal");
        mpq_canonicalize(source->exact);
        if (shift >= 0) mpq_mul_2exp(source->exact, source->exact, (unsigned)shift);
        else mpq_div_2exp(source->exact, source->exact, 0u - (unsigned)shift);
    }
}

static void reference_clear(reference_t *source)
{
    mpq_clear(source->exact); mpfr_clear(source->floating);
}

static void check(number2_t source, qfloat_t expected)
{
    require(num2_is_valid(source), "valid original source");
    number2_t before = num2_clone(source);
    require(num2_is_valid(before), "independently owned snapshot");
    size_t precision = num2_get_default_prec_bits(), stored = num2_get_prec_bits(source);
    int original_mode = fegetround();
    for (unsigned i = 0; i < 4; ++i) {
        require(!fesetround(modes[i]), "select hardware mode");
        qfloat_t actual = num2_to_qfloat(source);
        if (!same(actual, expected))
            fprintf(stderr, "got=(%016" PRIx64 ",%016" PRIx64 ") expected=(%016" PRIx64 ",%016" PRIx64 ") mode=%d\n",
                    encoding(actual.hi), encoding(actual.lo), encoding(expected.hi), encoding(expected.lo), modes[i]);
        require(same(actual, expected), "independent nearest high and exact-residual low components");
        require(encoding(num2_to_double(source)) == encoding(expected.hi), "independent leading native scalar");
        require(fegetround() == modes[i] && num2_get_default_prec_bits() == precision &&
                num2_get_prec_bits(source) == stored, "host mode, defaults and stored precision preserved");
        require(num2_eq(source, before), "original source preserved");
    }
    require(!fesetround(original_mode), "restore hardware mode");
    num2_destroy(&before);
}

static void catalogue(unsigned wanted, bool emit)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK,
            "open persistent read-only cases");
    require(sqlite3_prepare_v2(database, "SELECT id,precision,real,imaginary,shift,expected_hi,expected_lo "
                             "FROM qfloat_case WHERE (?1=0 OR id=?1) ORDER BY id", -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int64(rows, 1, wanted) == SQLITE_OK, "select persistent original inputs");
    size_t original_precision = num2_get_default_prec_bits();
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int64(rows, 0);
        size_t precision = (size_t)sqlite3_column_int64(rows, 1);
        const char *text = (const char *)sqlite3_column_text(rows, 2);
        const char *imaginary = (const char *)sqlite3_column_text(rows, 3);
        int shift = sqlite3_column_int(rows, 4);
        reference_t real, imag;
        reference_init(&real, text, precision, shift);
        reference_init(&imag, imaginary ? imaginary : "0", precision, 0);
        bool nonreal = imag.inexact ? !mpfr_zero_p(imag.floating) : mpq_sgn(imag.exact) != 0;
        qfloat_t expected = nonreal ? QF_NAN : real.inexact ? floating_pair(real.floating) : exact_pair(real.exact);
        if (emit) {
            printf("UPDATE qfloat_case SET expected_hi='%016" PRIx64 "',expected_lo='%016" PRIx64 "' WHERE id=%u;\n",
                   encoding(expected.hi), encoding(expected.lo), selected);
        } else {
            const char *high_text = (const char *)sqlite3_column_text(rows, 5);
            const char *low_text = (const char *)sqlite3_column_text(rows, 6);
            require(high_text && low_text && strtoull(high_text, NULL, 16) == encoding(expected.hi) &&
                    strtoull(low_text, NULL, 16) == encoding(expected.lo), "stored independent expected encodings");
            require(!num2_set_default_prec_bits(precision), "recorded constructor precision");
            number2_t original = num2_create_from_string(text);
            number2_t value = shift ? num2_ldexp(original, shift) : num2_clone(original);
            number2_t component = imaginary ? num2_create_from_string(imaginary) : (number2_t){0};
            if (imaginary) {
                number2_t combined = num2_create_from_parts(value, component);
                num2_destroy(&value); value = combined;
            }
            check(value, expected);
            num2_destroy(&original); num2_destroy(&value); num2_destroy(&component);
        }
        reference_clear(&real); reference_clear(&imag); ++count;
    }
    require(count && status == SQLITE_DONE, "all selected cases inspected");
    require(!num2_set_default_prec_bits(original_precision), "restore precision default");
    sqlite3_finalize(rows); sqlite3_close(database);
}

static void sparse_sources(void)
{
    selected = 1000;
    size_t original_precision = num2_get_default_prec_bits();
    static const unsigned gaps[] = {54, 64, 127, 128, 200, 1023, 1074, 1075, 2048, 6000};
    for (unsigned i = 0; i < sizeof(gaps) / sizeof(*gaps); ++i) {
        unsigned precision = gaps[i] + 8;
        require(!num2_set_default_prec_bits(precision), "sparse capture precision");
        mpfr_t source;
        mpfr_init2(source, precision);
        for (unsigned variant = 0; variant < 6; ++variant) {
            mpfr_set_ui_2exp(source, 1, -(mpfr_exp_t)gaps[i], MPFR_RNDN);
            mpfr_add_ui(source, source, variant % 3 + 1, MPFR_RNDN);
            if (variant >= 3) mpfr_neg(source, source, MPFR_RNDN);
            number2_t value = test_num2_from_mpfr(source);
            check(value, floating_pair(source));
            num2_destroy(&value);
        }
        mpfr_clear(source);
    }
    require(!num2_set_default_prec_bits(original_precision), "restore sparse precision policy");
}

static void invalid_and_named(void)
{
    selected = 1001;
    require(same(num2_to_qfloat((number2_t){0}), QF_NAN) && errno == EINVAL, "invalid native pair indication");
    size_t original_precision = num2_get_default_prec_bits();
    static const unsigned precisions[] = {1, 53, 106, 128, 512, 1024, 6656, 53};
    for (unsigned i = 0; i < sizeof(precisions) / sizeof(*precisions); ++i) {
        require(!num2_set_default_prec_bits(precisions[i]), "named generation precision");
        mpfr_t pi;
        mpfr_init2(pi, precisions[i] < 256 ? 256 : precisions[i]); mpfr_const_pi(pi, MPFR_RNDN);
        check(NUM2_PI, floating_pair(pi));
        mpfr_set_prec(pi, precisions[i]); mpfr_const_pi(pi, MPFR_RNDN);
        number2_t snapshot = num2_const_prec(NUM2_PI, precisions[i]);
        check(snapshot, floating_pair(pi));
        num2_destroy(&snapshot);
        mpfr_clear(pi);
    }
    require(!num2_set_default_prec_bits(original_precision), "restore named precision default");
}

/* Stateful constructions cross owner-word boundaries and cancellation grids without decimal reference capture. */
static void word_boundaries(void)
{
    selected = 1002;
    size_t original_precision = num2_get_default_prec_bits();
    static const unsigned widths[] = {54, 55, 63, 64, 65, 66, 105, 106, 107, 117, 127, 128, 129, 256, 1024, 6656};
    static const int scales[] = {-1076, -1075, -1074, -1050, -1022, -600, 0, 600, 970, 1022, 1024};
    mpz_t digits;
    mpz_init(digits);
    mpq_t rational;
    mpq_init(rational);
    for (unsigned i = 0; i < sizeof(widths) / sizeof(*widths); ++i) {
        unsigned width = widths[i];
        require(!num2_set_default_prec_bits(width), "word-boundary precision");
        mpfr_t source;
        mpfr_init2(source, width);
        for (unsigned variant = 0; variant < 4; ++variant) {
            mpz_set_ui(digits, 0);
            mpz_setbit(digits, width - 1);
            if (variant & 1) mpz_sub_ui(digits, digits, 1);
            else { mpz_setbit(digits, width / 2); mpz_setbit(digits, 0); }
            if (variant & 2) mpz_neg(digits, digits);
            for (unsigned j = 0; j < sizeof(scales) / sizeof(*scales); ++j) {
                mpfr_set_z_2exp(source, digits, scales[j], MPFR_RNDN);
                number2_t value = test_num2_from_mpfr(source);
                check(value, floating_pair(source));
                num2_destroy(&value);
            }
            /* Coprime odd neighbours force positive/negative exact subtraction residuals without reduction shortcuts. */
            mpz_set_ui(mpq_denref(rational), 0);
            mpz_setbit(mpq_denref(rational), width);
            mpz_add_ui(mpq_denref(rational), mpq_denref(rational), 1);
            mpz_set(mpq_numref(rational), digits);
            mpq_canonicalize(rational);
            char *text = mpq_get_str(NULL, 10, rational);
            require(text != NULL, "independent exact rational fixture");
            number2_t value = num2_create_from_string(text);
            check(value, exact_pair(rational));
            num2_destroy(&value);
            free(text);
        }
        mpfr_clear(source);
    }
    mpq_clear(rational);
    mpz_clear(digits);
    require(!num2_set_default_prec_bits(original_precision), "restore word-boundary precision default");
}

/* Emit reference updates only by explicit maintenance request; ordinary runs never mutate test storage. */
int main(int argc, char **argv)
{
    NUM2_SCOPE(scope);
    require(scope != NULL, "automatic temporary ownership");
    bool emit = argc == 2 && !strcmp(argv[1], "--emit-reference-sql");
    require(argc == 1 || emit, "valid explicit maintenance option");
    unsigned wanted = 0;
    const char *selector = getenv("NUMBER2_QFLOAT_CASE");
    if (selector) {
        char *end = NULL;
        unsigned long parsed = strtoul(selector, &end, 10);
        require(*selector && end && !*end && parsed && parsed <= 1002, "valid isolated selector");
        wanted = (unsigned)parsed;
    }
    if (!wanted || wanted < 1000) catalogue(wanted, emit);
    if (!emit && (!wanted || wanted == 1000)) sparse_sources();
    if (!emit && (!wanted || wanted == 1001)) invalid_and_named();
    if (!emit && (!wanted || wanted == 1002)) word_boundaries();
    mpfr_free_cache();
    if (!emit) printf("PASS %zu qfloat conversion assertions\n", assertions);
    return 0;
}
