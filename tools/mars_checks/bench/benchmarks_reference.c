/**
 * @file benchmarks_reference.c
 * @brief Direct GMP, MPFR and MPC operations for optional matched benchmark workers.
 *
 * Captures the native worker's actual public Number operands before timing. Outputs
 * are freshly initialised inside the timed interval and cleared afterwards, matching
 * the native worker's allocation/disposal boundary. Unsupported APIs remain absent;
 * a composed operation is labelled explicitly rather than presented as a library API.
 * These sources are linked only by explicit reference benchmark targets.
 */
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gmp.h>
#include <mpc.h>
#include <mpfr.h>

#include "number-t.h"
#include "string-t.h"
#define MARS_BENCHMARKS_INTERNAL_ACCESS
#include "benchmarks_internal.h"
#define MARS_BENCHMARK_REFERENCE_INTERNAL_ACCESS
#include "benchmarks_reference.h"

typedef union {
    int (*r1)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);
    int (*r2)(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t);
    int (*r3)(mpfr_ptr, mpfr_srcptr, mpfr_srcptr, mpfr_srcptr, mpfr_rnd_t);
    int (*c1)(mpc_ptr, mpc_srcptr, mpc_rnd_t);
    int (*c2)(mpc_ptr, mpc_srcptr, mpc_srcptr, mpc_rnd_t);
    int (*c3)(mpc_ptr, mpc_srcptr, mpc_srcptr, mpc_srcptr, mpc_rnd_t);
    void (*z1)(mpz_ptr, mpz_srcptr);
    void (*z2)(mpz_ptr, mpz_srcptr, mpz_srcptr);
    void (*z3)(mpz_ptr, mpz_srcptr, mpz_srcptr, mpz_srcptr);
    void (*q1)(mpq_ptr, mpq_srcptr);
    void (*q2)(mpq_ptr, mpq_srcptr, mpq_srcptr);
    void (*q3)(mpq_ptr, mpq_srcptr, mpq_srcptr, mpq_srcptr);
} reference_function_t;

typedef struct {
    const char *name;
    unsigned arity;
    reference_function_t real, complex_value, integer, rational;
    bool composition;
} reference_operation_t;

typedef enum { REFERENCE_REAL, REFERENCE_COMPLEX, REFERENCE_INTEGER, REFERENCE_RATIONAL } reference_kind_t;

struct _benchmark_reference_t {
    const reference_operation_t *operation;
    reference_kind_t kind;
    unsigned bits;
    number_t expected;
    bool checking, matched;
    mpfr_t real[7];
    mpc_t complex_value[7];
    mpz_t integer[7];
    mpq_t rational[7];
};

static int real_ceil(mpfr_ptr out, mpfr_srcptr a, mpfr_rnd_t rounding)
{
    (void)rounding;
    return mpfr_ceil(out, a);
}

static int real_floor(mpfr_ptr out, mpfr_srcptr a, mpfr_rnd_t rounding)
{
    (void)rounding;
    return mpfr_floor(out, a);
}

static int real_round(mpfr_ptr out, mpfr_srcptr a, mpfr_rnd_t rounding)
{
    (void)rounding;
    return mpfr_round(out, a);
}

static int real_trunc(mpfr_ptr out, mpfr_srcptr a, mpfr_rnd_t rounding)
{
    (void)rounding;
    return mpfr_trunc(out, a);
}

static int real_inverse(mpfr_ptr out, mpfr_srcptr a, mpfr_rnd_t rounding)
{
    return mpfr_ui_div(out, 1, a, rounding);
}

static int complex_inverse(mpc_ptr out, mpc_srcptr a, mpc_rnd_t rounding)
{
    return mpc_ui_div(out, 1, a, rounding);
}

static int real_integer_power(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_rnd_t rounding)
{
    return mpfr_pow_si(out, a, mpfr_get_si(b, MPFR_RNDN), rounding);
}

static int complex_integer_power(mpc_ptr out, mpc_srcptr a, mpc_srcptr b, mpc_rnd_t rounding)
{
    return mpc_pow_si(out, a, mpfr_get_si(mpc_realref(b), MPFR_RNDN), rounding);
}

static int real_bessel_j(mpfr_ptr out, mpfr_srcptr order, mpfr_srcptr x, mpfr_rnd_t rounding)
{
    return mpfr_jn(out, mpfr_get_si(order, MPFR_RNDN), x, rounding);
}

static int real_bessel_y(mpfr_ptr out, mpfr_srcptr order, mpfr_srcptr x, mpfr_rnd_t rounding)
{
    return mpfr_yn(out, mpfr_get_si(order, MPFR_RNDN), x, rounding);
}

static int real_addmul(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_srcptr c, mpfr_rnd_t rounding)
{
    mpfr_t product;
    mpfr_init2(product, mpfr_get_prec(out));
    mpfr_mul(product, b, c, rounding);
    int status = mpfr_add(out, a, product, rounding);
    mpfr_clear(product);
    return status;
}

static int real_submul(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b, mpfr_srcptr c, mpfr_rnd_t rounding)
{
    mpfr_t product;
    mpfr_init2(product, mpfr_get_prec(out));
    mpfr_mul(product, b, c, rounding);
    int status = mpfr_sub(out, a, product, rounding);
    mpfr_clear(product);
    return status;
}

static int complex_addmul(mpc_ptr out, mpc_srcptr a, mpc_srcptr b, mpc_srcptr c, mpc_rnd_t rounding)
{
    mpc_t product;
    mpc_init2(product, mpfr_get_prec(mpc_realref(out)));
    mpc_mul(product, b, c, rounding);
    int status = mpc_add(out, a, product, rounding);
    mpc_clear(product);
    return status;
}

static int complex_submul(mpc_ptr out, mpc_srcptr a, mpc_srcptr b, mpc_srcptr c, mpc_rnd_t rounding)
{
    mpc_t product;
    mpc_init2(product, mpfr_get_prec(mpc_realref(out)));
    mpc_mul(product, b, c, rounding);
    int status = mpc_sub(out, a, product, rounding);
    mpc_clear(product);
    return status;
}

static void integer_addmul(mpz_ptr out, mpz_srcptr a, mpz_srcptr b, mpz_srcptr c)
{
    mpz_set(out, a);
    mpz_addmul(out, b, c);
}

static void integer_submul(mpz_ptr out, mpz_srcptr a, mpz_srcptr b, mpz_srcptr c)
{
    mpz_set(out, a);
    mpz_submul(out, b, c);
}

static void rational_addmul(mpq_ptr out, mpq_srcptr a, mpq_srcptr b, mpq_srcptr c)
{
    mpq_mul(out, b, c);
    mpq_add(out, a, out);
}

static void rational_submul(mpq_ptr out, mpq_srcptr a, mpq_srcptr b, mpq_srcptr c)
{
    mpq_mul(out, b, c);
    mpq_sub(out, a, out);
}

static void integer_square(mpz_ptr out, mpz_srcptr a)
{
    mpz_mul(out, a, a);
}

static void integer_significant_not(mpz_ptr out, mpz_srcptr a)
{
    mp_bitcnt_t width = mpz_sizeinbase(a, 2);
    mpz_com(out, a);
    mpz_fdiv_r_2exp(out, out, width);
}

static void rational_square(mpq_ptr out, mpq_srcptr a)
{
    mpq_mul(out, a, a);
}

static void integer_factorial(mpz_ptr out, mpz_srcptr a)
{
    mpz_fac_ui(out, mpz_get_ui(a));
}

static void integer_fibonacci(mpz_ptr out, mpz_srcptr a)
{
    mpz_fib_ui(out, mpz_get_ui(a));
}

static void integer_power(mpz_ptr out, mpz_srcptr a, mpz_srcptr b)
{
    mpz_pow_ui(out, a, mpz_get_ui(b));
}

static void rational_power(mpq_ptr out, mpq_srcptr a, mpq_srcptr b)
{
    unsigned long power = mpz_get_ui(mpq_numref(b));
    mpz_pow_ui(mpq_numref(out), mpq_numref(a), power);
    mpz_pow_ui(mpq_denref(out), mpq_denref(a), power);
}

static void integer_divmod(mpz_ptr out, mpz_srcptr a, mpz_srcptr b)
{
    mpz_t remainder;
    mpz_init(remainder);
    mpz_tdiv_qr(out, remainder, a, b);
    mpz_clear(remainder);
}

static void integer_divmod_round(mpz_ptr out, mpz_srcptr a, mpz_srcptr b, mpz_srcptr rounding)
{
    static void (*const divide[])(mpz_ptr, mpz_ptr, mpz_srcptr, mpz_srcptr) = {
        mpz_tdiv_qr, mpz_fdiv_qr, mpz_cdiv_qr
    };
    mpz_t remainder;
    mpz_init(remainder);
    divide[mpz_get_ui(rounding)](out, remainder, a, b);
    mpz_clear(remainder);
}

static void integer_gcdext(mpz_ptr out, mpz_srcptr a, mpz_srcptr b)
{
    mpz_t first, second;
    mpz_inits(first, second, NULL);
    mpz_gcdext(out, first, second, a, b);
    mpz_clears(first, second, NULL);
}

static void integer_prime(mpz_ptr out, mpz_srcptr a)
{
    mpz_set_ui(out, mpz_probab_prime_p(a, 25) != 0);
}

static void integer_shift_left(mpz_ptr out, mpz_srcptr a, mpz_srcptr b)
{
    mpz_mul_2exp(out, a, mpz_get_ui(b));
}

static void integer_shift_right(mpz_ptr out, mpz_srcptr a, mpz_srcptr b)
{
    mpz_fdiv_q_2exp(out, a, mpz_get_ui(b));
}

/* The bounded sorted catalogue exposes only independently implemented reference operations. */
static const reference_operation_t operations[] = {
    {"Ei",        1, {.r1 = mpfr_eint},  {0},                    {0},                       {0}, false},
    {"abs",       1, {.r1 = mpfr_abs},   {0},                    {.z1 = mpz_abs},           {.q1 = mpq_abs}, false},
    {"acos",      1, {.r1 = mpfr_acos},  {.c1 = mpc_acos},       {0},                       {0}, false},
    {"acosh",     1, {.r1 = mpfr_acosh}, {.c1 = mpc_acosh},      {0},                       {0}, false},
    {"add",       2, {.r2 = mpfr_add},   {.c2 = mpc_add},        {.z2 = mpz_add},           {.q2 = mpq_add}, false},
    {"addmul",    3, {.r3 = real_addmul},{.c3 = complex_addmul}, {.z3 = integer_addmul},    {.q3 = rational_addmul}, true},
    {"agm",       2, {.r2 = mpfr_agm},   {.c2 = mpc_agm},        {0},                       {0}, false},
    {"asin",      1, {.r1 = mpfr_asin},  {.c1 = mpc_asin},       {0},                       {0}, false},
    {"asinh",     1, {.r1 = mpfr_asinh}, {.c1 = mpc_asinh},      {0},                       {0}, false},
    {"atan",      1, {.r1 = mpfr_atan},  {.c1 = mpc_atan},       {0},                       {0}, false},
    {"atan2",     2, {.r2 = mpfr_atan2}, {0},                    {0},                       {0}, false},
    {"atanh",     1, {.r1 = mpfr_atanh}, {.c1 = mpc_atanh},      {0},                       {0}, false},
    {"bessel_J",  2, {.r2 = real_bessel_j},{0},                  {0},                       {0}, false},
    {"bessel_Y",  2, {.r2 = real_bessel_y},{0},                  {0},                       {0}, false},
    {"beta",      2, {.r2 = mpfr_beta},  {0},                    {0},                       {0}, false},
    {"bit_and",   2, {0},               {0},                    {.z2 = mpz_and},           {0}, false},
    {"bit_not",   1, {0},               {0},                    {.z1 = integer_significant_not},{0}, true},
    {"bit_or",    2, {0},               {0},                    {.z2 = mpz_ior},           {0}, false},
    {"bit_xor",   2, {0},               {0},                    {.z2 = mpz_xor},           {0}, false},
    {"cbrt",      1, {.r1 = mpfr_cbrt},  {0},                    {0},                       {0}, false},
    {"ceil",      1, {.r1 = real_ceil},  {0},                    {0},                       {0}, false},
    {"conj",      1, {.r1 = mpfr_set},   {.c1 = mpc_conj},       {0},                       {0}, false},
    {"cos",       1, {.r1 = mpfr_cos},   {.c1 = mpc_cos},        {0},                       {0}, false},
    {"cosec",     1, {.r1 = mpfr_csc},   {0},                    {0},                       {0}, false},
    {"cosech",    1, {.r1 = mpfr_csch},  {0},                    {0},                       {0}, false},
    {"cosh",      1, {.r1 = mpfr_cosh},  {.c1 = mpc_cosh},       {0},                       {0}, false},
    {"cot",       1, {.r1 = mpfr_cot},   {0},                    {0},                       {0}, false},
    {"coth",      1, {.r1 = mpfr_coth},  {0},                    {0},                       {0}, false},
    {"cubrt",     1, {.r1 = mpfr_cbrt},  {0},                    {0},                       {0}, false},
    {"digamma",   1, {.r1 = mpfr_digamma},{0},                   {0},                       {0}, false},
    {"dilog",     1, {.r1 = mpfr_li2},   {0},                    {0},                       {0}, false},
    {"div",       2, {.r2 = mpfr_div},   {.c2 = mpc_div},        {.z2 = mpz_tdiv_q},        {.q2 = mpq_div}, false},
    {"divexact",  2, {0},               {0},                    {.z2 = mpz_divexact},      {0}, false},
    {"divmod",    2, {0},               {0},                    {.z2 = integer_divmod},    {0}, false},
    {"divmod_round",3,{0},              {0},                    {.z3 = integer_divmod_round},{0}, false},
    {"erf",       1, {.r1 = mpfr_erf},   {0},                    {0},                       {0}, false},
    {"erfc",      1, {.r1 = mpfr_erfc},  {0},                    {0},                       {0}, false},
    {"exp",       1, {.r1 = mpfr_exp},   {.c1 = mpc_exp},        {0},                       {0}, false},
    {"exp10",     1, {.r1 = mpfr_exp10}, {0},                    {0},                       {0}, false},
    {"exp2",      1, {.r1 = mpfr_exp2},  {0},                    {0},                       {0}, false},
    {"expm1",     1, {.r1 = mpfr_expm1}, {0},                    {0},                       {0}, false},
    {"factorial", 1, {0},               {0},                    {.z1 = integer_factorial}, {0}, false},
    {"fibonacci", 1, {0},               {0},                    {.z1 = integer_fibonacci}, {0}, false},
    {"floor",     1, {.r1 = real_floor}, {0},                    {0},                       {0}, false},
    {"gamma",     1, {.r1 = mpfr_gamma}, {0},                    {0},                       {0}, false},
    {"gcd",       2, {0},               {0},                    {.z2 = mpz_gcd},           {0}, false},
    {"gcdext",    2, {0},               {0},                    {.z2 = integer_gcdext},    {0}, false},
    {"hypot",     2, {.r2 = mpfr_hypot}, {0},                    {0},                       {0}, false},
    {"inv",       1, {.r1 = real_inverse},{.c1 = complex_inverse},{0},                       {.q1 = mpq_inv}, false},
    {"is_prime",  1, {0},               {0},                    {.z1 = integer_prime},     {0}, false},
    {"lcm",       2, {0},               {0},                    {.z2 = mpz_lcm},           {0}, false},
    {"lg",        1, {.r1 = mpfr_log10}, {.c1 = mpc_log10},      {0},                       {0}, false},
    {"lgamma",    1, {.r1 = mpfr_lngamma},{0},                   {0},                       {0}, false},
    {"ln",        1, {.r1 = mpfr_log},   {.c1 = mpc_log},        {0},                       {0}, false},
    {"log",       1, {.r1 = mpfr_log},   {.c1 = mpc_log},        {0},                       {0}, false},
    {"log10",     1, {.r1 = mpfr_log10}, {.c1 = mpc_log10},      {0},                       {0}, false},
    {"log1p",     1, {.r1 = mpfr_log1p}, {0},                    {0},                       {0}, false},
    {"log2",      1, {.r1 = mpfr_log2},  {0},                    {0},                       {0}, false},
    {"mod",       2, {0},               {0},                    {.z2 = mpz_mod},           {0}, false},
    {"mul",       2, {.r2 = mpfr_mul},   {.c2 = mpc_mul},        {.z2 = mpz_mul},           {.q2 = mpq_mul}, false},
    {"neg",       1, {.r1 = mpfr_neg},   {.c1 = mpc_neg},        {.z1 = mpz_neg},           {.q1 = mpq_neg}, false},
    {"next_prime",1, {0},               {0},                    {.z1 = mpz_nextprime},     {0}, false},
    {"pow",       2, {.r2 = mpfr_pow},   {.c2 = mpc_pow},        {.z2 = integer_power},     {.q2 = rational_power}, false},
    {"pow_int", 2, {.r2 = real_integer_power}, {.c2 = complex_integer_power},
     {.z2 = integer_power}, {.q2 = rational_power}, false},
    {"pow_integer", 2, {.r2 = real_integer_power}, {.c2 = complex_integer_power},
     {.z2 = integer_power}, {.q2 = rational_power}, false},
    {"powmod",    3, {0},               {0},                    {.z3 = mpz_powm},          {0}, false},
    {"round",     1, {.r1 = real_round}, {0},                    {0},                       {0}, false},
    {"sec",       1, {.r1 = mpfr_sec},   {0},                    {0},                       {0}, false},
    {"sech",      1, {.r1 = mpfr_sech},  {0},                    {0},                       {0}, false},
    {"secure_powmod",3,{0},             {0},                    {.z3 = mpz_powm_sec},      {0}, false},
    {"shl",       2, {0},               {0},                    {.z2 = integer_shift_left},{0}, false},
    {"shr",       2, {0},               {0},                    {.z2 = integer_shift_right},{0}, false},
    {"sin",       1, {.r1 = mpfr_sin},   {.c1 = mpc_sin},        {0},                       {0}, false},
    {"sinh",      1, {.r1 = mpfr_sinh},  {.c1 = mpc_sinh},       {0},                       {0}, false},
    {"sqr",       1, {.r1 = mpfr_sqr},   {.c1 = mpc_sqr},        {.z1 = integer_square},    {.q1 = rational_square}, false},
    {"sqrt",      1, {.r1 = mpfr_sqrt},  {.c1 = mpc_sqrt},       {.z1 = mpz_sqrt},          {0}, false},
    {"sub",       2, {.r2 = mpfr_sub},   {.c2 = mpc_sub},        {.z2 = mpz_sub},           {.q2 = mpq_sub}, false},
    {"submul",    3, {.r3 = real_submul},{.c3 = complex_submul}, {.z3 = integer_submul},    {.q3 = rational_submul}, true},
    {"tan",       1, {.r1 = mpfr_tan},   {.c1 = mpc_tan},        {0},                       {0}, false},
    {"tanh",      1, {.r1 = mpfr_tanh},  {.c1 = mpc_tanh},       {0},                       {0}, false},
    {"trunc",     1, {.r1 = real_trunc}, {0},                    {0},                       {0}, false},
    {"zeta",      1, {.r1 = mpfr_zeta},  {0},                    {0},                       {0}, false}
};

static int operation_compare(const void *key, const void *entry)
{
    return strcmp(key, ((const reference_operation_t *)entry)->name);
}

static bool kind_of(const char *backend, reference_kind_t *kind)
{
    if (!backend) return false;
    if (!strcmp(backend, "exact-integer")) *kind = REFERENCE_INTEGER;
    else if (!strcmp(backend, "exact-fraction")) *kind = REFERENCE_RATIONAL;
    else if (!strcmp(backend, "mpc") || !strcmp(backend, "qcomplex")) *kind = REFERENCE_COMPLEX;
    else if (!strcmp(backend, "mpfr") || !strcmp(backend, "qfloat") || !strcmp(backend, "number-double"))
        *kind = REFERENCE_REAL;
    else return false;
    return true;
}

/* Labels identify the external library, independently of historical native profile keys. */
const char *benchmark_reference_library(const char *backend)
{
    reference_kind_t kind;
    if (!kind_of(backend, &kind)) return NULL;
    static const char *const libraries[] = {"MPFR", "MPC", "GMP", "GMP"};
    return libraries[kind];
}

/* Report the loaded numerical implementation rather than a build-time marketing label. */
const char *benchmark_reference_version(const char *backend)
{
    reference_kind_t kind;
    if (!kind_of(backend, &kind)) return NULL;
    if (kind == REFERENCE_REAL) return mpfr_get_version();
    if (kind == REFERENCE_COMPLEX) return mpc_get_version();
    return gmp_version;
}

static bool to_rational(number_t value, mpq_ptr out)
{
    char *text = num_to_c_string(value);
    bool ok = text && !mpq_set_str(out, text, 10) && mpz_sgn(mpq_denref(out));
    free(text);
    if (ok) mpq_canonicalize(out);
    return ok;
}

static bool to_real(number_t value, mpfr_ptr out, bool exact_input)
{
    if (num_is_exact(value)) {
        mpq_t exact;
        mpq_init(exact);
        bool ok = to_rational(value, exact);
        if (ok) {
            int inexact = mpfr_set_q(out, exact, MPFR_RNDN);
            if (exact_input && inexact) { errno = ENOTSUP; ok = false; }
        }
        mpq_clear(exact);
        return ok;
    }
    if (num_is_zero(value)) {
        mpfr_set_zero(out, signbit(num_to_double(value)) ? -1 : 1);
        return true;
    }
    size_t bits = num_get_effective_prec_bits(value);
    if (bits == 106) {
        qfloat_t point = num_to_qfloat(value);
        mpfr_set_prec(out, 2200);
        mpfr_set_d(out, point.hi, MPFR_RNDN);
        mpfr_add_d(out, out, point.lo, MPFR_RNDN);
        mpfr_prec_t needed = mpfr_min_prec(out);
        mpfr_prec_round(out, needed > 106 ? needed : 106, MPFR_RNDN);
        return mpfr_number_p(out);
    }
    string_t *text = num_sprintf_text("%.*N", (int)(bits * .302) + 32, value);
    bool ok = text && !mpfr_set_str(out, string_c_str(text), 10, MPFR_RNDN);
    string_free(text);
    return ok && (num_is_inf(value) ? mpfr_inf_p(out) : mpfr_number_p(out) && !mpfr_zero_p(out));
}

static bool equal_real(number_t expected, mpfr_srcptr actual, unsigned bits)
{
    mpfr_t captured;
    mpfr_init2(captured, bits);
    bool ok = num_is_real(expected) && num_is_finite(expected) && to_real(expected, captured, false);
    if (ok) {
        mpfr_prec_round(captured, bits, MPFR_RNDN);
        ok = mpfr_equal_p(captured, actual) &&
             (!mpfr_zero_p(actual) || mpfr_signbit(captured) == mpfr_signbit(actual));
        if (!ok && mpfr_number_p(actual) && !mpfr_zero_p(actual)) {
            mpfr_t error;
            mpfr_init2(error, bits + 32);
            mpfr_sub(error, captured, actual, MPFR_RNDN);
            mpfr_mul_2si(error, error, (long)bits - mpfr_get_exp(actual), MPFR_RNDN);
            mpfr_fprintf(stderr, "Floating component differs by %+.8Rg units in the last place at %u bits.\n",
                         error, bits);
            mpfr_clear(error);
        }
    }
    mpfr_clear(captured);
    return ok;
}

static bool equal_complex(number_t expected, mpc_srcptr actual, unsigned bits)
{
    number_t real = num_real_part(expected), imaginary = num_imag_part(expected);
    bool ok = equal_real(real, mpc_realref(actual), bits) && equal_real(imaginary, mpc_imagref(actual), bits);
    num_destroy(&real); num_destroy(&imaginary);
    return ok;
}

static bool equal_exact(number_t expected, mpq_srcptr actual)
{
    mpq_t captured;
    mpq_init(captured);
    bool ok = to_rational(expected, captured) && mpq_equal(captured, actual);
    mpq_clear(captured);
    return ok;
}

/* Recapture each complete source outside the timed numerical interval. */
bool benchmark_reference_inputs(benchmark_reference_t *reference, const number_t *inputs)
{
    bool ok = reference && inputs;
    for (unsigned i = 0; ok && i < reference->operation->arity; ++i) {
        if (reference->kind == REFERENCE_INTEGER) {
            char *text = num_to_c_string(inputs[i]);
            ok = num_is_integer(inputs[i]) && text && !mpz_set_str(reference->integer[i], text, 10);
            free(text);
        } else if (reference->kind == REFERENCE_RATIONAL) ok = to_rational(inputs[i], reference->rational[i]);
        else if (reference->kind == REFERENCE_REAL) ok = to_real(inputs[i], reference->real[i], true);
        else {
            number_t real = num_real_part(inputs[i]), imaginary = num_imag_part(inputs[i]);
            ok = to_real(real, mpc_realref(reference->complex_value[i]), true) &&
                 to_real(imaginary, mpc_imagref(reference->complex_value[i]), true);
            num_destroy(&real); num_destroy(&imaginary);
        }
    }
    if (!ok && !errno) errno = EINVAL;
    return ok;
}

/* Own only independent reference-library captures, leaving every original Number untouched. */
benchmark_reference_t *benchmark_reference_create(const char *operation, const char *backend, unsigned bits,
                                                  const number_t *inputs, unsigned arity)
{
    const reference_operation_t *entry = bsearch(operation, operations, sizeof operations / sizeof *operations,
                                                 sizeof *operations, operation_compare);
    reference_kind_t kind;
    if (!entry || arity != entry->arity || !kind_of(backend, &kind)) { errno = ENOTSUP; return NULL; }
    bool supported = kind == REFERENCE_REAL ? entry->real.r1 != NULL :
                     kind == REFERENCE_COMPLEX ? entry->complex_value.c1 != NULL :
                     kind == REFERENCE_INTEGER ? entry->integer.z1 != NULL : entry->rational.q1 != NULL;
    if (!supported) { errno = ENOTSUP; return NULL; }
    benchmark_reference_t *reference = calloc(1, sizeof *reference);
    if (!reference) return NULL;
    reference->operation = entry; reference->kind = kind; reference->bits = bits;
    for (unsigned i = 0; i < arity; ++i) {
        if (kind == REFERENCE_REAL) mpfr_init2(reference->real[i], bits);
        else if (kind == REFERENCE_COMPLEX) mpc_init2(reference->complex_value[i], bits);
        else if (kind == REFERENCE_INTEGER) mpz_init(reference->integer[i]);
        else mpq_init(reference->rational[i]);
    }
    if (!benchmark_reference_inputs(reference, inputs)) {
        benchmark_reference_free(reference);
        return NULL;
    }
    bool integer_power = !strcmp(operation, "pow_int") || !strcmp(operation, "pow_integer");
    bool integer_order = !strcmp(operation, "bessel_J") || !strcmp(operation, "bessel_Y");
    if ((integer_power && kind == REFERENCE_COMPLEX &&
         (!mpfr_zero_p(mpc_imagref(reference->complex_value[1])) ||
          !mpfr_integer_p(mpc_realref(reference->complex_value[1])) ||
          !mpfr_fits_slong_p(mpc_realref(reference->complex_value[1]), MPFR_RNDN))) ||
        ((integer_power || integer_order) && kind == REFERENCE_REAL &&
         (!mpfr_integer_p(reference->real[integer_power ? 1 : 0]) ||
          !mpfr_fits_slong_p(reference->real[integer_power ? 1 : 0], MPFR_RNDN)))) {
        benchmark_reference_free(reference); errno = ENOTSUP; return NULL;
    }
    /* Native index APIs and their references must receive the same bounded integer. */
    bool index_first = !strcmp(operation, "factorial") || !strcmp(operation, "fibonacci");
    bool index_second = !strcmp(operation, "pow") || !strcmp(operation, "pow_int") ||
                        !strcmp(operation, "pow_integer") || !strcmp(operation, "shl") || !strcmp(operation, "shr");
    if ((kind == REFERENCE_INTEGER && ((index_first && !mpz_fits_ulong_p(reference->integer[0])) ||
        (index_second && !mpz_fits_ulong_p(reference->integer[1])) ||
        (!strcmp(operation, "divmod_round") && (!mpz_fits_ulong_p(reference->integer[2]) ||
                                                 mpz_get_ui(reference->integer[2]) > 2)))) ||
        (kind == REFERENCE_RATIONAL && index_second &&
         (mpz_cmp_ui(mpq_denref(reference->rational[1]), 1) ||
          !mpz_fits_ulong_p(mpq_numref(reference->rational[1]))))) {
        benchmark_reference_free(reference); errno = ENOTSUP; return NULL;
    }
    bool division = !strcmp(operation, "div") || !strcmp(operation, "divexact") ||
                    !strcmp(operation, "divmod") || !strcmp(operation, "divmod_round") || !strcmp(operation, "mod");
    if ((kind == REFERENCE_INTEGER && division && !mpz_sgn(reference->integer[1])) ||
        (kind == REFERENCE_RATIONAL && !strcmp(operation, "div") && !mpq_sgn(reference->rational[1])) ||
        (kind == REFERENCE_RATIONAL && !strcmp(operation, "inv") && !mpq_sgn(reference->rational[0]))) {
        benchmark_reference_free(reference); errno = EDOM; return NULL;
    }
    if (kind == REFERENCE_INTEGER &&
        ((!strcmp(operation, "divexact") && !mpz_divisible_p(reference->integer[0], reference->integer[1])) ||
         (!strcmp(operation, "sqrt") && !mpz_perfect_square_p(reference->integer[0])) ||
         (!strcmp(operation, "bit_not") && mpz_sgn(reference->integer[0]) < 0) ||
         ((!strcmp(operation, "powmod") || !strcmp(operation, "secure_powmod")) &&
          (!mpz_sgn(reference->integer[2]) || mpz_sgn(reference->integer[1]) < 0)) ||
         (!strcmp(operation, "secure_powmod") &&
          (!mpz_odd_p(reference->integer[2]) || !mpz_sgn(reference->integer[1]))))) {
        benchmark_reference_free(reference); errno = ENOTSUP; return NULL;
    }
    return reference;
}

/* Keep composed reference work distinguishable from a direct external API. */
const char *benchmark_reference_method(const benchmark_reference_t *reference)
{
    return reference->operation->composition ? "composition" : "direct";
}

/* Release only this worker's independent captures. */
void benchmark_reference_free(benchmark_reference_t *reference)
{
    if (!reference) return;
    for (unsigned i = 0; i < reference->operation->arity; ++i) {
        if (reference->kind == REFERENCE_REAL) mpfr_clear(reference->real[i]);
        else if (reference->kind == REFERENCE_COMPLEX) mpc_clear(reference->complex_value[i]);
        else if (reference->kind == REFERENCE_INTEGER) mpz_clear(reference->integer[i]);
        else mpq_clear(reference->rational[i]);
    }
    free(reference);
}

static bool batch_real(benchmark_reference_t *reference, unsigned count, uint64_t *duration)
{
    mpfr_t output[512];
    const reference_function_t *function = &reference->operation->real;
    mpfr_t *a = reference->real;
    uint64_t start, end;
    if (!benchmark_clock_now(&start)) return false;
    if (reference->operation->arity == 1)
        for (unsigned i = 0; i < count; ++i) {
            mpfr_init2(output[i], reference->bits);
            function->r1(output[i], a[0], MPFR_RNDN);
        }
    else if (reference->operation->arity == 2)
        for (unsigned i = 0; i < count; ++i) {
            mpfr_init2(output[i], reference->bits);
            function->r2(output[i], a[0], a[1], MPFR_RNDN);
        }
    else
        for (unsigned i = 0; i < count; ++i) {
            mpfr_init2(output[i], reference->bits);
            function->r3(output[i], a[0], a[1], a[2], MPFR_RNDN);
        }
    bool ok = benchmark_clock_now(&end) && end >= start;
    if (reference->checking) reference->matched = equal_real(reference->expected, output[0], reference->bits);
    for (unsigned i = 0; i < count; ++i) {
        ok = mpfr_number_p(output[i]) && ok;
        mpfr_clear(output[i]);
    }
    if (ok) *duration = end - start;
    return ok;
}

static bool batch_complex(benchmark_reference_t *reference, unsigned count, uint64_t *duration)
{
    mpc_t output[512];
    const reference_function_t *function = &reference->operation->complex_value;
    mpc_t *a = reference->complex_value;
    uint64_t start, end;
    if (!benchmark_clock_now(&start)) return false;
    if (reference->operation->arity == 1)
        for (unsigned i = 0; i < count; ++i) {
            mpc_init2(output[i], reference->bits);
            function->c1(output[i], a[0], MPC_RNDNN);
        }
    else if (reference->operation->arity == 2)
        for (unsigned i = 0; i < count; ++i) {
            mpc_init2(output[i], reference->bits);
            function->c2(output[i], a[0], a[1], MPC_RNDNN);
        }
    else
        for (unsigned i = 0; i < count; ++i) {
            mpc_init2(output[i], reference->bits);
            function->c3(output[i], a[0], a[1], a[2], MPC_RNDNN);
        }
    bool ok = benchmark_clock_now(&end) && end >= start;
    if (reference->checking) reference->matched = equal_complex(reference->expected, output[0], reference->bits);
    for (unsigned i = 0; i < count; ++i) {
        ok = mpfr_number_p(mpc_realref(output[i])) && mpfr_number_p(mpc_imagref(output[i])) && ok;
        mpc_clear(output[i]);
    }
    if (ok) *duration = end - start;
    return ok;
}

static bool batch_integer(benchmark_reference_t *reference, unsigned count, uint64_t *duration)
{
    mpz_t output[512];
    const reference_function_t *function = &reference->operation->integer;
    mpz_t *a = reference->integer;
    uint64_t start, end;
    if (!benchmark_clock_now(&start)) return false;
    if (reference->operation->arity == 1)
        for (unsigned i = 0; i < count; ++i) {
            mpz_init(output[i]);
            function->z1(output[i], a[0]);
        }
    else if (reference->operation->arity == 2)
        for (unsigned i = 0; i < count; ++i) {
            mpz_init(output[i]);
            function->z2(output[i], a[0], a[1]);
        }
    else
        for (unsigned i = 0; i < count; ++i) {
            mpz_init(output[i]);
            function->z3(output[i], a[0], a[1], a[2]);
        }
    bool ok = benchmark_clock_now(&end) && end >= start;
    if (reference->checking) {
        mpq_t value;
        mpq_init(value); mpq_set_z(value, output[0]);
        reference->matched = equal_exact(reference->expected, value);
        mpq_clear(value);
    }
    for (unsigned i = 0; i < count; ++i) mpz_clear(output[i]);
    if (ok) *duration = end - start;
    return ok;
}

static bool batch_rational(benchmark_reference_t *reference, unsigned count, uint64_t *duration)
{
    mpq_t output[512];
    const reference_function_t *function = &reference->operation->rational;
    mpq_t *a = reference->rational;
    uint64_t start, end;
    if (!benchmark_clock_now(&start)) return false;
    if (reference->operation->arity == 1)
        for (unsigned i = 0; i < count; ++i) {
            mpq_init(output[i]);
            function->q1(output[i], a[0]);
        }
    else if (reference->operation->arity == 2)
        for (unsigned i = 0; i < count; ++i) {
            mpq_init(output[i]);
            function->q2(output[i], a[0], a[1]);
        }
    else
        for (unsigned i = 0; i < count; ++i) {
            mpq_init(output[i]);
            function->q3(output[i], a[0], a[1], a[2]);
        }
    bool ok = benchmark_clock_now(&end) && end >= start;
    if (reference->checking) reference->matched = equal_exact(reference->expected, output[0]);
    for (unsigned i = 0; i < count; ++i) mpq_clear(output[i]);
    if (ok) *duration = end - start;
    return ok;
}

/* Select the concrete timing loop once per bounded chunk, outside its clock interval. */
bool benchmark_reference_batch(benchmark_reference_t *reference, unsigned count, uint64_t *duration)
{
    static bool (*const batches[])(benchmark_reference_t *, unsigned, uint64_t *) = {
        batch_real, batch_complex, batch_integer, batch_rational
    };
    if (!reference || !count || count > 512 || !duration) { errno = EINVAL; return false; }
    return batches[reference->kind](reference, count, duration);
}

/* Verification happens separately and never contributes a timing observation. */
int benchmark_reference_verify(benchmark_reference_t *reference, number_t native_value)
{
    if (!reference || !num_is_finite(native_value)) return 1;
    if (reference->bits && !num_is_exact(native_value) && num_get_prec_bits(native_value) < reference->bits) return 4;
    reference->expected = native_value;
    reference->checking = true;
    reference->matched = false;
    uint64_t unused;
    bool ok = benchmark_reference_batch(reference, 1, &unused);
    reference->checking = false;
    reference->expected = (number_t){0};
    return !ok ? 1 : reference->matched ? 0 : 4;
}
