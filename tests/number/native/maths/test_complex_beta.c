/**
 * @file test_complex_beta.c
 * @brief Original-input complex Beta/log-Beta branch, pole and independently widened reference checks.
 *
 * Persistent rational and stored-floating fixtures cover non-real pairs, axis mixtures, conjugates,
 * reflection identities and distinct numerator/denominator poles. Independent MPFR/MPC references
 * retain exact original sums. Complete result ownership, physical precision, source preservation
 * and every hardware rounding direction are checked by ordinary tests without memory instrumentation.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpc.h>
#include <sqlite3.h>

#include "number2-t.h"
#include "test_numeric_reference.h"
#include "beta_complex_reference.h"

static unsigned selected;
static size_t assertions, precision;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex Beta case=%u p=%zu assertion=%zu errno=%d: %s\n",
                selected, precision, assertions, errno, message);
        abort();
    }
}

static number2_t argument(const char *real_text, const char *imaginary_text)
{
    number2_t real = num2_create_from_string(real_text), imaginary = num2_create_from_string(imaginary_text);
    if (getenv("NUMBER2_COMPLEX_STORED_DYADIC")) {
        mpfr_t stored;
        mpfr_init2(stored, num2_get_default_prec_bits());
        number2_t *parts[] = {&real, &imaginary};
        for (unsigned index = 0; index < 2; ++index) {
            require(test_num2_snapshot_to_mpfr(*parts[index], stored), "independent stored dyadic capture");
            num2_destroy(parts[index]);
            *parts[index] = test_num2_from_mpfr(stored);
        }
        mpfr_clear(stored);
    }
    number2_t result = num2_is_valid(real) && num2_is_valid(imaginary) ?
        num2_create_from_parts(real, imaginary) : (number2_t){0};
    num2_destroy(&real); num2_destroy(&imaginary);
    return result;
}

static bool capture(number2_t source, mpc_ptr output)
{
    number2_t real = num2_real_part(source), imaginary = num2_imag_part(source);
    bool ok = test_num2_snapshot_to_mpfr(real, mpc_realref(output)) &&
              test_num2_snapshot_to_mpfr(imaginary, mpc_imagref(output));
    num2_destroy(&real); num2_destroy(&imaginary);
    return ok;
}

/* Explicit shorter input capture can change an exact original sum into a denominator pole.
 * Classify that changed test input with independent rational addition, never the candidate result. */
static int captured_denominator_pole(number2_t a, number2_t b, int original)
{
    number2_t components[] = {num2_real_part(a), num2_imag_part(a), num2_real_part(b), num2_imag_part(b)};
    mpq_t ratio[4], sum[2];
    for (unsigned index = 0; index < 4; ++index) {
        mpq_init(ratio[index]);
        require(test_num2_to_q(components[index], ratio[index]), "independent captured-domain coordinate");
    }
    mpq_inits(sum[0], sum[1], NULL);
    mpq_add(sum[0], ratio[0], ratio[2]); mpq_add(sum[1], ratio[1], ratio[3]);
    bool pole = !mpq_sgn(sum[1]) && mpq_sgn(sum[0]) <= 0 && mpz_cmp_ui(mpq_denref(sum[0]), 1) == 0;
    for (unsigned index = 0; index < 4; ++index) { mpq_clear(ratio[index]); num2_destroy(components + index); }
    mpq_clears(sum[0], sum[1], NULL);
    return original == 1 ? original : pole ? 2 : original;
}

static void check(sqlite3_stmt *row)
{
    selected = (unsigned)sqlite3_column_int(row, 0);
    const char *text[4];
    for (unsigned index = 0; index < 4; ++index) text[index] = (const char *)sqlite3_column_text(row, index + 1);
    int pole = sqlite3_column_int(row, 5);
    require(!num2_set_default_prec_bits(precision), "selected original-input precision");
    number2_t a = argument(text[0], text[1]), b = argument(text[2], text[3]);
    if (getenv("NUMBER2_COMPLEX_STORED_DYADIC")) pole = captured_denominator_pole(a, b, pole);
    number2_t before_a = num2_clone(a), before_b = num2_clone(b);
    require(num2_is_valid(a) && num2_is_valid(b) && num2_is_valid(before_a) && num2_is_valid(before_b),
            "original finite Cartesian arguments");
    mpc_t expected, confirmed, actual;
    mpc_init2(expected, precision); mpc_init2(confirmed, precision); mpc_init2(actual, precision);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int original = fegetround();
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        bool domain = pole == 1 || (pole == 2 && logarithmic);
        if (!domain && pole != 2) {
            require(test_beta_complex_reference(a, b, logarithmic, 160, expected) &&
                    test_beta_complex_reference(a, b, logarithmic, 256, confirmed) && !mpc_cmp(expected, confirmed),
                    "independently widened original-sum reference agreement");
        } else if (!domain) mpc_set_ui(expected, 0, MPC_RNDNN);
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select hardware direction");
            num2_scope_t *scope = num2_scope_enter();
            require(scope != NULL, "temporary argument scope");
            number2_t x = num2_clone(a), y = num2_clone(b);
            errno = 0;
            number2_t result = logarithmic ? num2_logbeta(x, y) : num2_beta(x, y);
            if (domain) require(!num2_is_valid(result) && errno == EDOM, "proved pole reports its domain");
            else {
                require(num2_is_valid(result), "native general complex result");
                result = num2_scope_detach(result);
            }
            num2_scope_leave(&scope);
            if (!domain) {
                bool exported = capture(result, actual);
                if (!exported || num2_get_effective_prec_bits(result) != precision)
                    fprintf(stderr, "log=%u exported=%u stored=%zu effective=%zu expected=%zu\n", logarithmic,
                            exported, num2_get_prec_bits(result), num2_get_effective_prec_bits(result), precision);
                require(exported && num2_get_effective_prec_bits(result) == precision,
                        "result outlives its source scope and retains collective precision");
                if (mpc_cmp(actual, expected))
                    mpfr_fprintf(stderr, "log=%u expected=(%.40Rg,%.40Rg) actual=(%.40Rg,%.40Rg)\n", logarithmic,
                                 mpc_realref(expected), mpc_imagref(expected), mpc_realref(actual), mpc_imagref(actual));
                require(!mpc_cmp(actual, expected), "independent nearest-even final coordinates");
            }
            num2_destroy(&result);
            require(num2_eq(a, before_a) && num2_eq(b, before_b) && fegetround() == modes[mode] &&
                    num2_get_default_prec_bits() == precision, "original sources, defaults and hardware mode unchanged");
        }
    }
    require(!fesetround(original), "restore calling hardware direction");
    num2_destroy(&a); num2_destroy(&b); num2_destroy(&before_a); num2_destroy(&before_b);
    mpc_clear(expected); mpc_clear(confirmed); mpc_clear(actual);
    printf("PASS complex Beta case=%u p=%zu\n", selected, precision);
    fflush(stdout);
}

static void precision_controls(void)
{
    size_t saved = precision;
    precision = 128;
    NUM2_SCOPE(scope);
    require(scope && !num2_set_default_prec_bits(53), "mixed-budget first source");
    number2_t a = argument("0.25", "0.5");
    require(!num2_set_default_prec_bits(128), "independent second-operand budget");
    number2_t b = argument("1.0", "0.0");
    require(!num2_set_default_prec_bits(256), "change only the calling default");
    mpc_t expected, actual;
    mpc_init2(expected, 128); mpc_init2(actual, 128);
    for (unsigned logarithmic = 0; logarithmic < 2; ++logarithmic) {
        require(test_beta_complex_reference(a, b, logarithmic, 160, expected), "mixed-budget independent reference");
        number2_t result = logarithmic ? num2_logbeta(a, b) : num2_beta(a, b);
        bool exported = num2_is_valid(result) && capture(result, actual);
        if (!exported || num2_get_prec_bits(result) != 128 || mpc_cmp(expected, actual)) {
            fprintf(stderr, "control log=%u valid=%u exported=%u stored=%zu effective=%zu\n", logarithmic,
                    num2_is_valid(result), exported, num2_get_prec_bits(result), num2_get_effective_prec_bits(result));
            fprintf(stderr, "a stored=%zu effective=%zu exact=%u; b stored=%zu effective=%zu exact=%u\n",
                    num2_get_prec_bits(a), num2_get_effective_prec_bits(a), num2_is_exact(a),
                    num2_get_prec_bits(b), num2_get_effective_prec_bits(b), num2_is_exact(b));
            if (exported) mpfr_fprintf(stderr, "expected=(%Ra,%Ra) actual=(%Ra,%Ra)\n", mpc_realref(expected),
                mpc_imagref(expected), mpc_realref(actual), mpc_imagref(actual));
        }
        require(exported && num2_get_prec_bits(result) == 128 && !mpc_cmp(expected, actual),
                "integer-partner shortcut retains the collective operand budget");
        require(num2_get_prec_bits(a) == 53 && num2_get_prec_bits(b) == 128 &&
                num2_get_default_prec_bits() == 256, "stored source budgets and calling default remain independent");
        num2_destroy(&result);
    }
    mpc_clear(expected); mpc_clear(actual);
    precision = saved;
}

int main(void)
{
    size_t previous = num2_get_default_prec_bits();
    int original = fegetround();
    const char *selection = getenv("NUMBER2_COMPLEX_BETA_CASE"), *bits = getenv("NUMBER2_COMPLEX_BETA_PRECISION");
    precision = bits ? (size_t)strtoul(bits, NULL, 10) : 53;
    if (getenv("NUMBER2_COMPLEX_BETA_CONTROL")) {
        precision_controls();
        require(!num2_set_default_prec_bits(previous) && !fesetround(original), "restore isolated control caller");
        printf("PASS complex Beta precision controls: %zu assertions\n", assertions);
        return 0;
    }
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT * FROM complex_beta_case WHERE ?1=0 OR id=?1 ORDER BY id",
                              -1, &rows, NULL) == SQLITE_OK &&
            sqlite3_bind_int(rows, 1, selection ? atoi(selection) : 0) == SQLITE_OK, "persistent complex Beta fixtures");
    unsigned count = 0;
    int status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) { ++count; check(rows); }
    require(status == SQLITE_DONE && count, "complete selected complex Beta inventory");
    sqlite3_finalize(rows); sqlite3_close(database);
    if (!selection) precision_controls();
    require(!num2_set_default_prec_bits(previous) && !fesetround(original), "restore calling defaults and hardware mode");
    printf("PASS complex Beta: %u fixtures, %zu assertions p=%zu\n", count, assertions, precision);
    return 0;
}
