/**
 * @file test_decimal.c
 * @brief Original-input decimal scaling against independent widened MPFR/MPC products.
 *
 * Persistent cases cover exact fractions, dyadic halfway values, growing constants, extended
 * exponents and Cartesian components under every host rounding direction. Dispatch boundary checks
 * preserve the existing integer-only root domain. These are ordinary numerical tests, not memory tests.
 */
#include <errno.h>
#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sqlite3.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_FLOAT_INTERNAL_ACCESS
#include "number2_float_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "decimal_reference.h"

static size_t assertions;
static unsigned selected;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL decimal case=%u assertion=%zu errno=%d: %s\n", selected, assertions, errno, message);
        abort();
    }
}

static bool unchanged_source(number2_t source, number2_t before)
{
    for (unsigned part = 0; part < 2; ++part) {
        number2_t a = part ? num2_imag_part(source) : num2_real_part(source);
        number2_t b = part ? num2_imag_part(before) : num2_real_part(before);
        bool ok = num2_get_prec_bits(a) == num2_get_prec_bits(b) &&
                  (num2_is_nan(a) ? num2_is_nan(b) : num2_eq(a, b));
        if (ok && (num2_is_zero(a) || num2_is_inf(a)))
            ok = !!signbit(num2_to_double(a)) == !!signbit(num2_to_double(b));
        num2_destroy(&a); num2_destroy(&b);
        if (!ok) return false;
    }
    return true;
}

/* Full-word sources remain exact before the kernel chooses a one- or two-word rounded quotient. */
static void word_quotients(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,numerator,denominator FROM decimal_word_quotient_case "
                              "ORDER BY id", -1, &rows, NULL) == SQLITE_OK, "persistent full-word quotient sources");
    mpz_t numerator, denominator, significand;
    mpz_inits(numerator, denominator, significand, NULL);
    mpfr_t input, divisor, expected, actual;
    mpfr_inits2(256, input, divisor, expected, actual, (mpfr_ptr)0);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    const int shifts[] = {-20000, 0, 20000};
    int previous = fegetround(), status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        selected = (unsigned)sqlite3_column_int(rows, 0);
        const char *a = (const char *)sqlite3_column_text(rows, 1);
        const char *b = (const char *)sqlite3_column_text(rows, 2);
        require(!mpz_set_str(numerator, a, 10) && !mpz_set_str(denominator, b, 10), "exact quotient source import");
        uint64_t x = strtoull(a, NULL, 10), y = strtoull(b, NULL, 10);
        unsigned tx = (unsigned)__builtin_ctzll(x), ty = (unsigned)__builtin_ctzll(y);
        x >>= tx; y >>= ty;
        numf_view_t left = {.words = &x, .count = 1, .precision = 64};
        numf_view_t right = {.words = &y, .count = 1, .precision = 64, .scale = ty};
        mpfr_set_z(divisor, denominator, MPFR_RNDN);
        for (unsigned m = 0; m < sizeof(modes) / sizeof(*modes); ++m) {
            require(!fesetround(modes[m]), "select quotient host mode");
            for (unsigned shift = 0; shift < sizeof(shifts) / sizeof(*shifts); ++shift) {
                left.scale = (int64_t)tx + shifts[shift];
                for (unsigned sign = 0; sign < 2; ++sign) {
                    left.negative = sign != 0;
                    mpfr_set_z_2exp(input, numerator, shifts[shift], MPFR_RNDN);
                    if (sign) mpfr_neg(input, input, MPFR_RNDN);
                    for (size_t slot = 1; slot <= 67; ++slot) {
                        size_t precision = slot <= 65 ? slot : slot == 66 ? 106 : 128;
                        mpfr_set_prec(expected, precision); mpfr_set_prec(actual, precision);
                        mpfr_div(expected, input, divisor, MPFR_RNDN);
                        numf_t *answer = numf_binary_views(&left, &right, NUMF_DIVIDE, precision);
                        numf_view_t stored;
                        require(answer && numf_borrow(answer, &stored), "independent rounded quotient owner");
                        mpz_import(significand, stored.count, -1, sizeof(uint64_t), 0, 0, stored.words);
                        if (stored.negative) mpz_neg(significand, significand);
                        mpfr_set_z_2exp(actual, significand, stored.scale, MPFR_RNDN);
                        require(mpfr_equal_p(actual, expected) && stored.precision == precision,
                                "word quotient matches independent MPFR rounding and physical precision");
                        require(stored.count && (stored.words[0] & 1) && fegetround() == modes[m],
                                "word quotient is canonical and preserves hardware mode");
                        numf_free(answer);
                    }
                }
            }
        }
    }
    require(status == SQLITE_DONE && !fesetround(previous), "complete quotient inventory and restore host mode");
    sqlite3_finalize(rows); sqlite3_close(database);
    mpz_clears(numerator, denominator, significand, NULL);
    mpfr_clears(input, divisor, expected, actual, (mpfr_ptr)0);
}

/* Independently rounded exact powers test the native admission boundaries and extended fallback. */
static void binary_power_scaling(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,exponent,binary_scale FROM decimal_binary_power_case "
                              "ORDER BY id", -1, &rows, NULL) == SQLITE_OK, "persistent binary scaling boundaries");
    require(!num2_set_default_prec_bits(53), "binary scaling destination precision");
    mpfr_t factor, source;
    mpfr_init2(factor, 256); mpfr_init2(source, 256);
    mpc_t expected, actual;
    mpc_init2(expected, 53); mpc_init2(actual, 53);
    const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int previous = fegetround(), status;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        selected = 800000 + (unsigned)sqlite3_column_int(rows, 0);
        int exponent = sqlite3_column_int(rows, 1), shift = sqlite3_column_int(rows, 2);
        mpfr_ui_pow_ui(factor, 10, (unsigned long)abs(exponent), MPFR_RNDN);
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select binary scaling host mode");
            for (unsigned sign = 0; sign < 2; ++sign) {
                uint64_t one = 1;
                number2_t scalar = num2_float_publish(numf_from_words(&one, 1, shift, sign != 0, 53));
                number2_t pair = num2_create_from_parts(NUM2_INF, scalar);
                require(num2_is_valid(scalar) && num2_is_valid(pair), "original exact binary power owners");
                mpfr_set_si_2exp(source, sign ? -1 : 1, shift, MPFR_RNDN);
                if (exponent < 0) mpfr_div(mpc_realref(expected), source, factor, MPFR_RNDN);
                else mpfr_mul(mpc_realref(expected), source, factor, MPFR_RNDN);
                number2_t result = num2_mul_pow10(scalar, exponent), paired = num2_mul_pow10(pair, exponent);
                require(num2_is_valid(result) && num2_is_valid(paired), "scalar and Cartesian binary scaling");
                require(test_decimal_capture(result, actual) &&
                        mpfr_equal_p(mpc_realref(actual), mpc_realref(expected)) &&
                        num2_get_prec_bits(result) == 53, "binary scaling matches independently rounded MPFR");
                require(test_decimal_capture(paired, actual) && mpfr_inf_p(mpc_realref(actual)) &&
                        mpfr_equal_p(mpc_imagref(actual), mpc_realref(expected)) &&
                        num2_get_prec_bits(paired) == 53, "fused classified scaling retains the finite rounding");
                require(fegetround() == modes[mode], "native and fallback scaling preserve hardware mode");
                num2_destroy(&result); num2_destroy(&paired); num2_destroy(&scalar); num2_destroy(&pair);
            }
        }
    }
    require(status == SQLITE_DONE && !fesetround(previous), "complete binary scaling inventory and restore host mode");
    sqlite3_finalize(rows); sqlite3_close(database);
    mpfr_clear(factor); mpfr_clear(source); mpc_clear(expected); mpc_clear(actual);
}

static void check(unsigned id)
{
    selected = id;
    test_decimal_fixture_t fixture = {0};
    require(test_decimal_fixture_load(id, &fixture), "persistent original decimal operand");
    number2_t before = num2_clone(fixture.source);
    int mode = fegetround();
    mpc_t expected, wider, actual;
    mpc_init2(expected, fixture.precision); mpc_init2(wider, fixture.precision); mpc_init2(actual, fixture.precision);
    require(test_decimal_reference(fixture.source, fixture.exponent, 384, expected) &&
            test_decimal_reference(fixture.source, fixture.exponent, 768, wider), "independent guarded decimal products");
    require(test_decimal_match(expected, wider), "reference rounding agrees before native calculation");
    number2_t answer = num2_mul_pow10(fixture.source, fixture.exponent);
    require(num2_is_valid(answer), "native finite, exact or classified decimal result");
    require(test_decimal_capture(answer, actual), "independent native coordinate export");
    if (!test_decimal_match(actual, expected))
        mpfr_fprintf(stderr, "expected=(%.40Rg,%.40Rg)\nactual=(%.40Rg,%.40Rg)\n",
                     mpc_realref(expected), mpc_imagref(expected), mpc_realref(actual), mpc_imagref(actual));
    require(test_decimal_match(actual, expected), "independent final coordinate rounding and classes");
    require(num2_is_exact(answer) == num2_is_exact(fixture.source), "original exactness policy retained");
    require(!num2_get_prec_bits(answer) || num2_get_prec_bits(answer) == fixture.precision,
            "effective result precision retained");
    if (fixture.cartesian)
        require(num2_backend_of(&answer)->kind == NUMBER2_COMPLEX, "explicit Cartesian container retained");
    for (unsigned i = 0; i < 2; ++i) {
        mpfr_srcptr reference = i ? mpc_imagref(expected) : mpc_realref(expected);
        mpfr_srcptr result = i ? mpc_imagref(actual) : mpc_realref(actual);
        if (mpfr_zero_p(reference))
            require(mpfr_zero_p(result) && mpfr_signbit(reference) == mpfr_signbit(result), "coordinate zero sign retained");
    }
    require(unchanged_source(fixture.source, before) && num2_get_default_prec_bits() == fixture.precision &&
            fegetround() == mode, "source, precision default and host mode unchanged");
    num2_destroy(&before); num2_destroy(&answer); num2_destroy(&fixture.source);
    mpc_clear(expected); mpc_clear(wider); mpc_clear(actual);
    printf("PASS decimal case %u\n", id);
    fflush(stdout);
}

/* Shared dense storage slots retain their representation-specific calling conventions. */
static void dispatch_boundary(void)
{
    NUM2_SCOPE(scope);
    require(scope != NULL, "ordinary dispatch boundary scope");
    number2_t sources[] = {num2_create_from_string("2.0"), num2_create_from_frac(2, 3),
                          num2_create_from_parts(NUM2_TWO, NUM2_ZERO)};
    for (unsigned i = 0; i < sizeof(sources) / sizeof(*sources); ++i) {
        errno = 0;
        number2_t root = num2_isqrt(sources[i]);
        require(!num2_is_valid(root) && errno == EDOM, "non-integer-storage root rejects before selecting union column");
        num2_destroy(&root);
    }
    number2_t nine = num2_create_from_long(9), root = num2_isqrt(nine), three = num2_create_from_long(3);
    require(num2_is_valid(root) && num2_eq(root, three), "exact root column remains available");
    errno = 0;
    number2_t invalid = num2_mul_pow10((number2_t){0}, 1);
    require(!num2_is_valid(invalid) && errno == EINVAL, "invalid decimal source rejects before dispatch");
}

/* Exact components inherit the current default; ordinary finite components retain their captured digits. */
static void precision_policy(void)
{
    NUM2_SCOPE(scope);
    require(scope != NULL && !num2_set_default_prec_bits(53), "original ordinary precision");
    number2_t source = num2_create_from_string("0.125"), before = num2_clone(source);
    require(!num2_set_default_prec_bits(256), "change only the default");
    number2_t answer = num2_mul_pow10(source, 3), named = num2_mul_pow10(NUM2_PI, 3);
    require(num2_get_prec_bits(answer) == 53 && num2_get_prec_bits(named) == 256,
            "ordinary source budget and growing named budget remain distinct");
    number2_t complex = num2_create_from_parts(source, NUM2_ONE_THIRD);
    size_t precision = num2_get_effective_prec_bits(complex);
    mpc_t expected, wider, actual;
    mpc_init2(expected, precision); mpc_init2(wider, precision); mpc_init2(actual, precision);
    require(test_decimal_reference(complex, 28, 384, expected) &&
            test_decimal_reference(complex, 28, 768, wider) && !mpc_cmp(expected, wider),
            "mixed-component reference rounding");
    number2_t scaled = num2_mul_pow10(complex, 28);
    require(num2_is_valid(scaled) && test_decimal_capture(scaled, actual) && !mpc_cmp(expected, actual),
            "collective budget uses original ordinary digits");
    require(num2_eq(source, before) && num2_get_prec_bits(source) == 53 && num2_get_default_prec_bits() == 256,
            "precision policy leaves original ordinary source unchanged");
    mpc_clear(expected); mpc_clear(wider); mpc_clear(actual);
}

/* A special coordinate widens to the collective budget, while an existing zero keeps its own budget. */
static void classified_precision_policy(void)
{
    NUM2_SCOPE(scope);
    require(scope && !num2_set_default_prec_bits(53), "classified mixed-budget source scope");
    number2_t zero = num2_create_from_double(-0.0);
    require(!num2_set_default_prec_bits(128), "independent special coordinate budget");
    number2_t special = num2_create_from_double(-INFINITY);
    number2_t original[] = {num2_create_from_parts(zero, special), num2_create_from_parts(special, zero)};
    require(!num2_set_default_prec_bits(256), "change only the calling default");
    const int exponents[] = {-28, 0, 28};
    for (unsigned order = 0; order < 2; ++order) {
        for (unsigned exponent = 0; exponent < sizeof(exponents) / sizeof(*exponents); ++exponent) {
            num2_scope_t *temporary = num2_scope_enter();
            require(temporary != NULL, "temporary mixed-budget input scope");
            number2_t source = num2_clone(original[order]);
            number2_t result = num2_mul_pow10(source, exponents[exponent]);
            require(num2_is_valid(source) && num2_is_valid(result), "mixed-budget parent copies and scaling");
            result = num2_scope_detach(result);
            num2_scope_leave(&temporary);
            number2_t r = num2_real_part(result), i = num2_imag_part(result);
            number2_t z = order ? i : r, s = order ? r : i;
            require(num2_is_zero(z) && signbit(num2_to_double(z)) && num2_get_prec_bits(z) == 53,
                    "zero retains its original budget and sign after its source scope closes");
            require(num2_is_inf(s) && signbit(num2_to_double(s)) && num2_get_prec_bits(s) == 128,
                    "infinity retains the collective source budget independently of the new default");
            require(num2_get_default_prec_bits() == 256, "classified scaling preserves the caller default");
            num2_destroy(&r); num2_destroy(&i); num2_destroy(&result);
        }
    }
    require(!num2_set_default_prec_bits(53), "initial permanent-descriptor budget");
    number2_t growing = num2_create_from_parts(NUM2_INF, zero), cloned = num2_clone(growing);
    require(num2_is_valid(growing) && num2_is_valid(cloned), "permanent descriptor shares only immutable storage");
    require(!num2_set_default_prec_bits(128), "grow the permanent descriptor before decimal capture");
    number2_t captured = num2_mul_pow10(growing, 1);
    require(num2_is_valid(captured) && !num2_set_default_prec_bits(256), "grow defaults after capturing an ordinary result");
    number2_t source_real = num2_real_part(growing), clone_real = num2_real_part(cloned);
    number2_t captured_real = num2_real_part(captured), captured_zero = num2_imag_part(captured);
    require(num2_get_prec_bits(source_real) == 256 && num2_get_prec_bits(clone_real) == 256,
            "cloning retains the permanent component's growing precision identity");
    require(num2_is_inf(captured_real) && num2_get_prec_bits(captured_real) == 128 &&
            num2_is_zero(captured_zero) && num2_get_prec_bits(captured_zero) == 53,
            "arithmetic snapshots clear the growing identity and retain the independent zero budget");
}

/* NUMBER2_DECIMAL_CASE mirrors an explicitly isolated root test-config selection during diagnosis. */
int main(void)
{
    size_t previous = num2_get_default_prec_bits();
    int original = fegetround();
    const char *selection = getenv("NUMBER2_DECIMAL_CASE");
    unsigned wanted = selection ? (unsigned)strtoul(selection, NULL, 10) : 0;
    if (wanted) check(wanted);
    else {
        sqlite3 *database = NULL;
        sqlite3_stmt *rows = NULL;
        require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
                sqlite3_prepare_v2(database, "SELECT id FROM decimal_scale_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
                "read-only persistent decimal inventory");
        const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
        for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
            require(!fesetround(modes[mode]), "select host rounding direction");
            require(sqlite3_reset(rows) == SQLITE_OK, "restart persistent decimal inventory");
            int status;
            while ((status = sqlite3_step(rows)) == SQLITE_ROW) check((unsigned)sqlite3_column_int(rows, 0));
            require(status == SQLITE_DONE, "complete decimal fixture selection");
        }
        sqlite3_finalize(rows); sqlite3_close(database);
        require(!fesetround(original), "restore host mode before dispatch controls");
        dispatch_boundary(); precision_policy(); classified_precision_policy(); word_quotients(); binary_power_scaling();
    }
    require(!num2_set_default_prec_bits(previous) && !fesetround(original), "restore calling defaults and host mode");
    puts("PASS decimal source and result policies");
    printf("PASS %zu decimal assertions\n", assertions);
    return 0;
}
