/**
 * @file generate_fraction_arithmetic.c
 * @brief Optional exact reference fixtures for the original signed, short and wide rational streams.
 *
 * Original primitive inputs, seeded wide operands, common denominators and cancellation cases are
 * reproduced independently with GMP. Canonical operands, comparison signs and exact arithmetic,
 * inverse, power and binary-scaling answers are emitted as SQL. No Number function is called,
 * no catalogue is modified, and ordinary builds and tests never invoke this reference utility.
 * The --simple option emits the original dispatch, exact rounding and generalised-binomial
 * cohorts instead, sharing the same independent rational operations without duplicating a generator.
 * The --conversion option captures the original binary64 source stream and complete output encodings,
 * including the separate mantissa/exponent contract for both exact integers and rational values.
 * The --capture option records the original borrowed-word stream and its complete integer answers.
 * The --binomial-continuation option records independently widened non-integral lower arguments.
 */
#include <gmp.h>
#include <inttypes.h>
#include <limits.h>
#include <mpfr.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned family, identity;
static void (*const binary_operations[])(mpq_ptr, mpq_srcptr, mpq_srcptr) = {mpq_add, mpq_sub, mpq_mul, mpq_div};

static void require(bool condition)
{
    if (!condition) {
        fprintf(stderr, "Exact fraction reference failed at family=%u identity=%u\n", family, identity);
        exit(1);
    }
}

static void source(mpq_srcptr a, mpq_srcptr b, long numerator, long denominator)
{
    char *left = mpq_get_str(NULL, 10, a), *right = mpq_get_str(NULL, 10, b);
    require(left && right);
    int comparison = mpq_cmp(a, b);
    printf("INSERT INTO fraction_rational_case VALUES(%u,%u,'%s','%s',", family, identity, left, right);
    if (!family)
        printf("%ld,%ld,", numerator, denominator);
    else
        fputs("NULL,NULL,", stdout);
    printf("%d);\n", (comparison > 0) - (comparison < 0));
    free(left);
    free(right);
}

static void emit(unsigned operation, mpq_srcptr value)
{
    char *text = mpq_get_str(NULL, 10, value);
    require(text != NULL);
    printf("INSERT INTO fraction_rational_expected VALUES(%u,%u,%u,'%s');\n", family, identity, operation, text);
    free(text);
}

static void answers(mpq_srcptr a, mpq_srcptr b)
{
    mpq_t value;
    mpq_init(value);
    for (unsigned operation = 0; operation < 4; ++operation) {
        if (operation == 3 && !mpq_sgn(b))
            continue;
        binary_operations[operation](value, a, b);
        emit(operation, value);
    }
    if (!family) {
        mpq_neg(value, a);
        emit(4, value);
        mpq_abs(value, a);
        emit(5, value);
        if (mpq_sgn(a)) {
            mpq_inv(value, a);
            emit(6, value);
        }
        for (int exponent = -3; exponent <= 4; ++exponent) {
            if (exponent < 0 && !mpq_sgn(a))
                continue;
            mpz_pow_ui(mpq_numref(value), mpq_numref(a), (unsigned)abs(exponent));
            mpz_pow_ui(mpq_denref(value), mpq_denref(a), (unsigned)abs(exponent));
            if (exponent < 0)
                mpq_inv(value, value);
            emit((unsigned)(10 + exponent), value);
        }
        mpq_mul_2exp(value, a, 5);
        emit(15, value);
        mpq_div_2exp(value, a, 5);
        emit(16, value);
    }
    mpq_clear(value);
}

static void set_pair(mpq_ptr value, long numerator, long denominator)
{
    mpz_set_si(mpq_numref(value), numerator);
    mpz_set_si(mpq_denref(value), denominator);
    mpq_canonicalize(value);
}

static void arithmetic(void)
{
    family = 0;
    mpq_t a, b;
    mpq_inits(a, b, NULL);
    for (identity = 0; identity < 800; ++identity) {
        long trial = identity;
        long an = trial % 41 - 20, ad = 1 + trial * 7 % 17;
        long bn = trial * 13 % 43 - 21, bd = 1 + trial * 11 % 19;
        if (trial & 1)
            ad = -ad;
        if (trial & 2)
            bd = -bd;
        set_pair(a, an, ad);
        set_pair(b, bn, bd);
        source(a, b, an, ad);
        answers(a, b);
    }
    mpq_clears(a, b, NULL);
}

static void short_components(void)
{
    family = 1;
    mpq_t a, b;
    mpq_inits(a, b, NULL);
    for (identity = 0; identity < 512; ++identity) {
        mpz_set_ui(mpq_numref(a), UINT64_MAX - 1 - 2 * (identity % 13));
        mpz_set_ui(mpq_denref(a), UINT64_MAX - 2 * (identity % 7));
        mpz_set_ui(mpq_numref(b), UINT64_MAX - 3 - 2 * (identity % 11));
        mpz_set_ui(mpq_denref(b), UINT64_MAX - 2 - 2 * (identity % 5));
        if (identity % 5 == 0)
            mpz_set(mpq_denref(b), mpq_denref(a));
        if (identity % 5 == 1) {
            mpz_set(mpq_numref(b), mpq_denref(a));
            mpz_set(mpq_denref(b), mpq_numref(a));
        }
        if (identity % 5 == 2)
            mpz_set_ui(mpq_denref(a), 1);
        mpq_canonicalize(a);
        mpq_canonicalize(b);
        if (identity & 1)
            mpq_neg(a, a);
        if (identity & 2)
            mpq_neg(b, b);
        source(a, b, 0, 0);
        answers(a, b);
    }
    mpq_clears(a, b, NULL);
}

static void wide(void)
{
    family = 2;
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1272);
    mpq_t a, b;
    mpq_inits(a, b, NULL);
    static const unsigned boundaries[] = {16, 31, 32, 33, 63, 64, 65, 127, 128, 129};
    for (identity = 0; identity < 120; ++identity) {
        unsigned bits = identity < sizeof(boundaries) / sizeof(*boundaries) ? boundaries[identity] : 65 + identity * 37;
        mpz_urandomb(mpq_numref(a), random, bits);
        mpz_urandomb(mpq_denref(a), random, bits);
        mpz_setbit(mpq_denref(a), bits - 1);
        mpq_canonicalize(a);
        if (identity % 3 == 0)
            mpq_inv(b, a);
        else {
            mpz_urandomb(mpq_numref(b), random, bits + 11);
            if (identity % 3 == 1)
                mpz_set(mpq_denref(b), mpq_denref(a));
            else {
                mpz_urandomb(mpq_denref(b), random, bits + 7);
                mpz_setbit(mpq_denref(b), bits + 6);
            }
            mpq_canonicalize(b);
        }
        if (identity & 1)
            mpq_neg(a, a);
        if (identity & 2)
            mpq_neg(b, b);
        source(a, b, 0, 0);
        answers(a, b);
    }
    mpq_clears(a, b, NULL);
    gmp_randclear(random);
}

static void dispatch_samples(void)
{
    family = 3;
    puts("CREATE TABLE IF NOT EXISTS fraction_dispatch_expected (direction INTEGER NOT NULL,operation INTEGER NOT NULL,"
         "value TEXT NOT NULL,PRIMARY KEY(direction,operation));");
    mpq_t a, b, result;
    mpq_inits(a, b, result, NULL);
    mpq_set_si(a, -5, 7);
    mpq_set_ui(b, 11, 1);
    for (unsigned direction = 0; direction < 2; ++direction)
        for (unsigned operation = 0; operation < 4; ++operation) {
            binary_operations[operation](result, direction ? b : a, direction ? a : b);
            char *text = mpq_get_str(NULL, 10, result);
            require(text != NULL);
            printf("INSERT INTO fraction_dispatch_expected VALUES(%u,%u,'%s');\n", direction, operation, text);
            free(text);
        }
    mpq_clears(a, b, result, NULL);
}

static void rounding_samples(void)
{
    family = 4;
    puts("CREATE TABLE IF NOT EXISTS fraction_rounding_case (id INTEGER PRIMARY KEY,numerator INTEGER NOT NULL,"
         "denominator INTEGER NOT NULL,floor_value TEXT NOT NULL,ceil_value TEXT NOT NULL,round_value TEXT NOT NULL);");
    mpq_t value;
    mpq_init(value);
    mpz_t q, r, magnitude;
    mpz_inits(q, r, magnitude, NULL);
    identity = 0;
    for (long numerator = -100; numerator <= 100; ++numerator)
        for (long denominator = 1; denominator <= 13; ++denominator) {
            set_pair(value, numerator, denominator);
            mpz_fdiv_q(q, mpq_numref(value), mpq_denref(value));
            char *floor_value = mpz_get_str(NULL, 10, q);
            mpz_cdiv_q(q, mpq_numref(value), mpq_denref(value));
            char *ceil_value = mpz_get_str(NULL, 10, q);
            mpz_tdiv_qr(q, r, mpq_numref(value), mpq_denref(value));
            mpz_abs(magnitude, r);
            mpz_mul_2exp(magnitude, magnitude, 1);
            if (mpz_cmp(magnitude, mpq_denref(value)) >= 0) {
                if (numerator < 0)
                    mpz_sub_ui(q, q, 1);
                else
                    mpz_add_ui(q, q, 1);
            }
            char *round_value = mpz_get_str(NULL, 10, q);
            require(floor_value && ceil_value && round_value);
            printf("INSERT INTO fraction_rounding_case VALUES(%u,%ld,%ld,'%s','%s','%s');\n",
                    identity++, numerator, denominator, floor_value, ceil_value, round_value);
            free(floor_value);
            free(ceil_value);
            free(round_value);
        }
    mpz_clears(q, r, magnitude, NULL);
    mpq_clear(value);
    puts("CREATE TABLE IF NOT EXISTS fraction_rounding_extra_case (id INTEGER PRIMARY KEY,kind INTEGER NOT NULL,"
         "input TEXT NOT NULL,places INTEGER NOT NULL,value TEXT NOT NULL);");
    static const struct {
        unsigned kind;
        const char *input;
        int places;
        const char *expected;
    } extra[] = {
        {0, "1/6", 3, "167/1000"},
        {0, "-1/8", 2, "-13/100"},
        {0, "1250", -2, "1300"},
        {0, "-1250", -2, "-1300"},
        {0, "12345/1000", 1, "123/10"},
        {1, "12345/10000000", 3, "123/100000"},
    };
    for (unsigned i = 0; i < sizeof(extra) / sizeof(*extra); ++i)
        printf("INSERT INTO fraction_rounding_extra_case VALUES(%u,%u,'%s',%d,'%s');\n",
                i, extra[i].kind, extra[i].input, extra[i].places, extra[i].expected);
}

static void binomial_samples(void)
{
    family = 5;
    puts("CREATE TABLE IF NOT EXISTS fraction_binomial_case (id INTEGER PRIMARY KEY,input TEXT NOT NULL);");
    puts("CREATE TABLE IF NOT EXISTS fraction_binomial_expected (id INTEGER NOT NULL REFERENCES fraction_binomial_case(id),"
         "k INTEGER NOT NULL,value TEXT NOT NULL,PRIMARY KEY(id,k));");
    const char *inputs[] = {"1/2", "-1/2", "5/3", "-17/6", "6/3", "-12/3",
                            "123456789012345678901234567890123456789/17"};
    mpq_t input, expected, factor, offset;
    mpq_inits(input, expected, factor, offset, NULL);
    for (identity = 0; identity < sizeof(inputs) / sizeof(*inputs); ++identity) {
        printf("INSERT INTO fraction_binomial_case VALUES(%u,'%s');\n", identity, inputs[identity]);
        require(!mpq_set_str(input, inputs[identity], 10));
        mpq_canonicalize(input);
        mpq_set_ui(expected, 1, 1);
        for (unsigned long k = 0; k <= 24; ++k) {
            if (k) {
                mpq_set_ui(offset, k - 1, 1);
                mpq_sub(factor, input, offset);
                mpq_mul(expected, expected, factor);
                mpz_mul_ui(mpq_denref(expected), mpq_denref(expected), k);
                mpq_canonicalize(expected);
            }
            char *text = mpq_get_str(NULL, 10, expected);
            require(text != NULL);
            printf("INSERT INTO fraction_binomial_expected VALUES(%u,%lu,'%s');\n", identity, k, text);
            free(text);
        }
        printf("INSERT INTO fraction_binomial_expected VALUES(%u,-1,'0');\n", identity);
    }
    mpq_clears(input, expected, factor, offset, NULL);
}

static void binomial_continuation_reference(mpfr_ptr result, mpq_srcptr upper, mpq_srcptr lower,
                                           mpfr_prec_t precision)
{
    mpfr_t n, k, a, b, c;
    mpfr_inits2(precision, n, k, a, b, c, (mpfr_ptr)0);
    mpfr_set_q(n, upper, MPFR_RNDN);
    mpfr_set_q(k, lower, MPFR_RNDN);
    mpfr_add_ui(a, n, 1, MPFR_RNDN);
    mpfr_add_ui(b, k, 1, MPFR_RNDN);
    mpfr_sub(c, n, k, MPFR_RNDN);
    mpfr_add_ui(c, c, 1, MPFR_RNDN);
    int sa, sb, sc;
    mpfr_lgamma(a, &sa, a, MPFR_RNDN);
    mpfr_lgamma(b, &sb, b, MPFR_RNDN);
    mpfr_lgamma(c, &sc, c, MPFR_RNDN);
    mpfr_sub(a, a, b, MPFR_RNDN);
    mpfr_sub(a, a, c, MPFR_RNDN);
    mpfr_exp(a, a, MPFR_RNDN);
    if (sa * sb * sc < 0) mpfr_neg(a, a, MPFR_RNDN);
    mpfr_set(result, a, MPFR_RNDN);
    mpfr_clears(n, k, a, b, c, (mpfr_ptr)0);
}

static void binomial_continuation_samples(void)
{
    static const char *const inputs[] = {"1/2", "-1/2", "5/3", "-17/6", "6/3", "-12/3",
        "123456789012345678901234567890123456789/17", "1"};
    puts("CREATE TABLE IF NOT EXISTS fraction_binomial_continuation_case (id INTEGER PRIMARY KEY,"
         "upper_text TEXT NOT NULL,lower_text TEXT NOT NULL,precision INTEGER NOT NULL,expected TEXT NOT NULL);");
    mpq_t n, k;
    mpq_inits(n, k, NULL);
    mpfr_t first, second;
    mpfr_inits2(256, first, second, (mpfr_ptr)0);
    for (identity = 0; identity < sizeof(inputs) / sizeof(*inputs); ++identity) {
        const char *lower = identity == 7 ? "25/36" : "1/2";
        require(!mpq_set_str(n, inputs[identity], 10) && !mpq_set_str(k, lower, 10));
        mpq_canonicalize(n);
        mpq_canonicalize(k);
        char *text = NULL;
        if (mpz_cmp_ui(mpq_denref(n), 1) == 0 && mpq_sgn(n) < 0)
            text = strdup("undefined");
        else {
            binomial_continuation_reference(first, n, k, 768);
            binomial_continuation_reference(second, n, k, 1536);
            require(mpfr_number_p(first) && mpfr_equal_p(first, second));
            require(mpfr_asprintf(&text, "%.90Re", first) > 0);
        }
        require(text != NULL);
        printf("INSERT INTO fraction_binomial_continuation_case VALUES(%u,'%s','%s',256,'%s') "
               "ON CONFLICT(id) DO UPDATE SET upper_text=excluded.upper_text,lower_text=excluded.lower_text,"
               "precision=excluded.precision,expected=excluded.expected;\n", identity, inputs[identity], lower, text);
        free(text);
    }
    mpfr_clears(first, second, (mpfr_ptr)0);
    mpq_clears(n, k, NULL);
}

static void conversion_samples(void)
{
    family = 6;
    identity = 0;
    puts("CREATE TABLE IF NOT EXISTS fraction_conversion_case (id INTEGER PRIMARY KEY,power INTEGER NOT NULL,"
         "offset INTEGER NOT NULL,inverse INTEGER NOT NULL,negative INTEGER NOT NULL,input TEXT NOT NULL,"
         "double_bits TEXT NOT NULL,mantissa_bits TEXT NOT NULL,exponent INTEGER NOT NULL);");
    const unsigned powers[] = {1, 51, 52, 53, 54, 1022, 1023, 1024, 1074, 1075, 1076, 2048};
    mpq_t value;
    mpq_init(value);
    mpfr_t reference;
    mpfr_init2(reference, 4096);
    for (unsigned i = 0; i < sizeof(powers) / sizeof(*powers); ++i)
        for (int offset = -1; offset <= 1; ++offset) {
            mpq_set_ui(value, 1, 1);
            mpz_mul_2exp(mpq_denref(value), mpq_denref(value), powers[i]);
            if (offset < 0)
                mpz_sub_ui(mpq_denref(value), mpq_denref(value), 1);
            else if (offset > 0)
                mpz_add_ui(mpq_denref(value), mpq_denref(value), 1);
            for (unsigned inverse = 0; inverse < 2; ++inverse) {
                if (inverse)
                    mpq_inv(value, value);
                for (unsigned negative = 0; negative < 2; ++negative) {
                    if (negative)
                        mpq_neg(value, value);
                    mpq_canonicalize(value);
                    mpfr_set_q(reference, value, MPFR_RNDN);
                    double point = mpfr_get_d(reference, MPFR_RNDN), mantissa;
                    long exponent;
                    if (mpz_cmp_ui(mpq_denref(value), 1) == 0) {
                        mp_exp_t integer_exponent;
                        mantissa = mpz_get_d_2exp(&integer_exponent, mpq_numref(value));
                        require(integer_exponent >= LONG_MIN && integer_exponent <= LONG_MAX);
                        exponent = (long)integer_exponent;
                    } else {
                        mpfr_exp_t rational_exponent;
                        mantissa = mpfr_get_d_2exp(&rational_exponent, reference, MPFR_RNDN);
                        require(rational_exponent >= LONG_MIN && rational_exponent <= LONG_MAX);
                        exponent = (long)rational_exponent;
                    }
                    uint64_t point_bits, mantissa_bits;
                    memcpy(&point_bits, &point, sizeof(point_bits));
                    memcpy(&mantissa_bits, &mantissa, sizeof(mantissa_bits));
                    char *text = mpq_get_str(NULL, 10, value);
                    require(text != NULL);
                    printf("INSERT INTO fraction_conversion_case VALUES(%u,%u,%d,%u,%u,'%s',"
                           "'%016" PRIx64 "','%016" PRIx64 "',%ld);\n",
                            identity++, powers[i], offset, inverse, negative, text, point_bits, mantissa_bits, exponent);
                    free(text);
                    if (negative)
                        mpq_neg(value, value);
                }
                if (inverse)
                    mpq_inv(value, value);
            }
        }
    mpfr_clear(reference);
    mpq_clear(value);
    mpfr_free_cache();
    require(identity == 144);
}

static void kernel_fields(mpz_srcptr value)
{
    char *text = mpz_get_str(NULL, 16, value);
    require(text != NULL);
    bool negative = mpz_sgn(value) < 0;
    printf("'%s',0,%u", text + negative, negative);
    free(text);
}

static void kernel_answer(unsigned operation, mpz_srcptr value)
{
    printf("INSERT INTO fraction_kernel_expected VALUES(%u,%u,", identity, operation);
    kernel_fields(value);
    puts(");");
}

static void capture_samples(void)
{
    family = 7;
    puts("CREATE TABLE IF NOT EXISTS fraction_kernel_case (id INTEGER PRIMARY KEY,a_significand TEXT NOT NULL,"
         "a_scale INTEGER NOT NULL CHECK(a_scale=0),a_negative INTEGER NOT NULL,b_significand TEXT NOT NULL,"
         "b_scale INTEGER NOT NULL CHECK(b_scale=0),b_negative INTEGER NOT NULL);");
    puts("CREATE TABLE IF NOT EXISTS fraction_kernel_expected (id INTEGER NOT NULL REFERENCES fraction_kernel_case(id),"
         "operation INTEGER NOT NULL,significand TEXT NOT NULL,scale INTEGER NOT NULL CHECK(scale=0),"
         "negative INTEGER NOT NULL,PRIMARY KEY(id,operation));");
    puts("CREATE TABLE IF NOT EXISTS fraction_kernel_dividend (id INTEGER NOT NULL REFERENCES fraction_kernel_case(id),"
         "position INTEGER NOT NULL,significand TEXT NOT NULL,scale INTEGER NOT NULL CHECK(scale=0),"
         "negative INTEGER NOT NULL CHECK(negative=0),PRIMARY KEY(id,position));");
    gmp_randstate_t random;
    gmp_randinit_default(random);
    gmp_randseed_ui(random, 1275);
    mpz_t a, b, expected;
    mpz_inits(a, b, expected, NULL);
    for (identity = 0; identity < 132; ++identity) {
        size_t na = identity % 66, nb = identity * 13 % 66;
        mpz_urandomb(a, random, na * 64);
        mpz_urandomb(b, random, nb * 64);
        if (na)
            mpz_setbit(a, na * 64 - 1);
        if (nb)
            mpz_setbit(b, nb * 64 - 1);
        if (identity & 1)
            mpz_neg(a, a);
        if (identity & 2)
            mpz_neg(b, b);
        printf("INSERT INTO fraction_kernel_case VALUES(%u,", identity);
        kernel_fields(a);
        putchar(',');
        kernel_fields(b);
        puts(");");
        mpz_gcd(expected, a, b);
        kernel_answer(0, expected);
        mpz_mul(expected, a, b);
        kernel_answer(1, expected);
        mpz_add(expected, a, b);
        kernel_answer(2, expected);
        mpz_sub(expected, a, b);
        kernel_answer(3, expected);
        mpz_mul(expected, a, a);
        kernel_answer(4, expected);
        if (nb && na >= nb) {
            mpz_tdiv_q(expected, a, b);
            mpz_abs(expected, expected);
            kernel_answer(5, expected);
            mpz_tdiv_r(expected, a, b);
            mpz_abs(expected, expected);
            kernel_answer(6, expected);
        }
        const uint64_t divisors[] = {1, 2, 3, 17, UINT64_MAX};
        for (unsigned position = 0; position < sizeof(divisors) / sizeof(*divisors); ++position) {
            mpz_mul_ui(expected, a, divisors[position]);
            mpz_abs(expected, expected);
            printf("INSERT INTO fraction_kernel_dividend VALUES(%u,%u,", identity, position);
            kernel_fields(expected);
            puts(");");
        }
    }
    mpz_clears(a, b, expected, NULL);
    gmp_randclear(random);
}

/* Reproduce original rational streams or the selected simple cohorts without loading candidate code. */
int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--simple") && strcmp(argv[1], "--conversion") &&
                    strcmp(argv[1], "--capture") && strcmp(argv[1], "--binomial-continuation")))
        return 2;
    if (argc == 2 && !strcmp(argv[1], "--binomial-continuation")) {
        puts("-- Original non-integral binomial indices checked at independent 768/1536-bit oracle budgets.");
        binomial_continuation_samples();
        return fflush(stdout) == EOF || ferror(stdout);
    }
    if (argc == 2 && !strcmp(argv[1], "--capture")) {
        puts("-- Original seeded borrowed-word sources with independent complete integer expectations.");
        capture_samples();
        return fflush(stdout) == EOF || ferror(stdout);
    }
    if (argc == 2 && !strcmp(argv[1], "--conversion")) {
        puts("-- Original fraction binary64 sources with independently rounded and normalised encodings.");
        conversion_samples();
        return fflush(stdout) == EOF || ferror(stdout);
    }
    if (argc == 2) {
        puts("-- Original primitive dispatch, exact rounding and rational binomial expectations.");
        dispatch_samples();
        rounding_samples();
        binomial_samples();
        return fflush(stdout) == EOF || ferror(stdout);
    }
    puts("-- Original signed, short-component and seeded wide fraction arithmetic; independent exact answers.");
    puts("CREATE TABLE IF NOT EXISTS fraction_rational_case (family INTEGER NOT NULL,id INTEGER NOT NULL,"
         "left_text TEXT NOT NULL,right_text TEXT NOT NULL,left_numerator INTEGER,left_denominator INTEGER,"
         "comparison INTEGER NOT NULL,PRIMARY KEY(family,id));");
    puts("CREATE TABLE IF NOT EXISTS fraction_rational_expected (family INTEGER NOT NULL,id INTEGER NOT NULL,"
         "operation INTEGER NOT NULL,value TEXT NOT NULL,PRIMARY KEY(family,id,operation),"
         "FOREIGN KEY(family,id) REFERENCES fraction_rational_case(family,id));");
    arithmetic();
    short_components();
    wide();
    return fflush(stdout) == EOF || ferror(stdout);
}
