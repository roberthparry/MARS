/**
 * @file test_public_maths.c
 * @brief Public elementary real/complex accuracy, precision, text and ownership regressions.
 *
 * Native functions are checked against independent MPFR/MPC evaluations. Explicit branch-side fixtures,
 * constructor round trips, exact-component arithmetic and ordinary cleanup scopes exercise the public
 * boundary rather than only private kernels. Wide trigonometric and hyperbolic branch boundaries additionally
 * preserve every incoming hardware rounding direction. This executable does not run a memory-analysis tool.
 */
#include <errno.h>
#include <fenv.h>
#include <stdio.h>
#include <gmp.h>
#include <math.h>
#include <mpc.h>
#include <mpfr.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_DISPATCH_INTERNAL_ACCESS
#include "number_dispatch.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"

static size_t assertions;

static number_t (*const operations[NUMF_MATH_COUNT])(number_t) = {
    [NUMF_EXP]         = num_exp,
    [NUMF_EXPM1]       = num_expm1,
    [NUMF_EXP2]        = num_exp2,
    [NUMF_EXP10]       = num_exp10,
    [NUMF_LOG]         = num_log,
    [NUMF_LOG1P]       = num_log1p,
    [NUMF_LOG2]        = num_log2,
    [NUMF_LOG10]       = num_log10,
    [NUMF_SIN]         = num_sin,
    [NUMF_COS]         = num_cos,
    [NUMF_TAN]         = num_tan,
    [NUMF_ASIN]        = num_asin,
    [NUMF_ACOS]        = num_acos,
    [NUMF_ATAN]        = num_atan,
    [NUMF_SEC]         = num_sec,
    [NUMF_COSEC]       = num_cosec,
    [NUMF_COT]         = num_cot,
    [NUMF_SINH]        = num_sinh,
    [NUMF_COSH]        = num_cosh,
    [NUMF_TANH]        = num_tanh,
    [NUMF_ASINH]       = num_asinh,
    [NUMF_ACOSH]       = num_acosh,
    [NUMF_ATANH]       = num_atanh,
    [NUMF_SECH]        = num_sech,
    [NUMF_COSECH]      = num_cosech,
    [NUMF_COTH]        = num_coth,
    [NUMF_MATH_SQRT]   = num_sqrt,
    [NUMF_CUBRT]       = num_cubrt,
    [NUMF_ASEC]        = num_asec,
    [NUMF_ACOSEC]      = num_acosec,
    [NUMF_ACOT]        = num_acot,
    [NUMF_ASECH]       = num_asech,
    [NUMF_ACOSECH]     = num_acosech,
    [NUMF_ACOTH]       = num_acoth,
};

static int (*const references[NUMF_MATH_COUNT])(mpc_ptr, mpc_srcptr, mpc_rnd_t) = {
    [NUMF_EXP]       = mpc_exp,
    [NUMF_LOG]       = mpc_log,
    [NUMF_LOG10]     = mpc_log10,
    [NUMF_SIN]       = mpc_sin,
    [NUMF_COS]       = mpc_cos,
    [NUMF_TAN]       = mpc_tan,
    [NUMF_ASIN]      = mpc_asin,
    [NUMF_ACOS]      = mpc_acos,
    [NUMF_ATAN]      = mpc_atan,
    [NUMF_SINH]      = mpc_sinh,
    [NUMF_COSH]      = mpc_cosh,
    [NUMF_TANH]      = mpc_tanh,
    [NUMF_ASINH]     = mpc_asinh,
    [NUMF_ACOSH]     = mpc_acosh,
    [NUMF_ATANH]     = mpc_atanh,
    [NUMF_MATH_SQRT] = mpc_sqrt,
};

static void reference(unsigned op, mpc_ptr output, mpc_srcptr input, size_t p)
{
    if (references[op]) {
        references[op](output, input, MPC_RNDNN);
        return;
    }
    mpc_t wide, work;
    mpc_init2(wide, p + 192);
    mpc_init2(work, p + 192);
    mpc_set(wide, input, MPC_RNDNN);
    static const unsigned reciprocal[NUMF_MATH_COUNT] = {
        [NUMF_SEC]    = NUMF_COS,
        [NUMF_COSEC]  = NUMF_SIN,
        [NUMF_COT]    = NUMF_TAN,
        [NUMF_SECH]   = NUMF_COSH,
        [NUMF_COSECH] = NUMF_SINH,
        [NUMF_COTH]   = NUMF_TANH,
    };
    static const unsigned inverse_reciprocal[NUMF_MATH_COUNT] = {
        [NUMF_ASEC] = NUMF_ACOS + 1,
        [NUMF_ACOSEC] = NUMF_ASIN + 1,
        [NUMF_ASECH] = NUMF_ACOSH + 1,
        [NUMF_ACOSECH] = NUMF_ASINH + 1,
        [NUMF_ACOTH] = NUMF_ATANH + 1,
    };
    if (inverse_reciprocal[op]) {
        mpc_ui_div(wide, 1, wide, MPC_RNDNN);
        references[inverse_reciprocal[op] - 1](work, wide, MPC_RNDNN);
    } else if (op == NUMF_ACOT) {
        mpc_t lower, imaginary;
        mpc_init2(lower, p + 192);
        mpc_init2(imaginary, p + 192);
        mpc_set_ui_ui(imaginary, 0, 1, MPC_RNDNN);
        mpc_add(work, wide, imaginary, MPC_RNDNN);
        mpc_sub(lower, wide, imaginary, MPC_RNDNN);
        mpc_log(work, work, MPC_RNDNN);
        mpc_log(lower, lower, MPC_RNDNN);
        mpc_sub(work, work, lower, MPC_RNDNN);
        mpc_div(work, work, imaginary, MPC_RNDNN);
        mpc_div_2ui(work, work, 1, MPC_RNDNN);
        mpc_clear(lower);
        mpc_clear(imaginary);
    } else if (reciprocal[op]) {
        references[reciprocal[op]](work, wide, MPC_RNDNN);
        mpc_ui_div(work, 1, work, MPC_RNDNN);
    } else if (op == NUMF_EXPM1) {
        mpc_exp(work, wide, MPC_RNDNN);
        mpc_sub_ui(work, work, 1, MPC_RNDNN);
    } else if (op == NUMF_LOG1P) {
        mpc_add_ui(work, wide, 1, MPC_RNDNN);
        mpc_log(work, work, MPC_RNDNN);
    } else if (op == NUMF_EXP2 || op == NUMF_EXP10) {
        mpc_set_ui(work, op == NUMF_EXP2 ? 2 : 10, MPC_RNDNN);
        mpc_pow(work, work, wide, MPC_RNDNN);
    } else if (op == NUMF_LOG2) {
        mpc_log(work, wide, MPC_RNDNN);
        mpfr_const_log2(mpc_realref(wide), MPFR_RNDN);
        mpc_div_fr(work, work, mpc_realref(wide), MPC_RNDNN);
    } else if (op == NUMF_CUBRT) {
        mpfr_set_ui(mpc_realref(work), 1, MPFR_RNDN);
        mpfr_div_ui(mpc_realref(work), mpc_realref(work), 3, MPFR_RNDN);
        mpc_pow_fr(work, wide, mpc_realref(work), MPC_RNDNN);
    } else
        abort();
    mpc_set(output, work, MPC_RNDNN);
    mpc_clear(wide);
    mpc_clear(work);
}

static bool export_real(mpfr_ptr output, number_t value)
{
    if (!num_is_valid(value))
        return false;
    if (num_is_nan(value)) {
        mpfr_set_nan(output);
        return true;
    }
    if (num_is_inf(value)) {
        mpfr_set_inf(output, num_sign(value));
        return true;
    }
    if (num_backend_of(&value)->kind == NUMBER_FLOAT) {
        numf_view_t v;
        if (!numf_borrow(num_payload(&value), &v))
            return false;
        mpz_t z;
        mpz_init(z);
        mpz_import(z, v.count, -1, sizeof(uint64_t), 0, 0, v.words);
        mpfr_set_z_2exp(output, z, v.scale, MPFR_RNDN);
        if (v.negative)
            mpfr_neg(output, output, MPFR_RNDN);
        mpz_clear(z);
        return true;
    }
    char *text = num_to_c_string(value);
    mpq_t q;
    mpq_init(q);
    bool ok = text && mpq_set_str(q, text, 10) == 0;
    if (ok)
        mpfr_set_q(output, q, MPFR_RNDN);
    mpq_clear(q);
    free(text);
    return ok;
}

static void fail(unsigned op, size_t p, double r, double i, mpc_srcptr expected, mpc_srcptr actual)
{
    fprintf(stderr, "FAIL public operation=%u precision=%zu input=(%.17g,%+.17g) errno=%d\n", op, p, r, i, errno);
    mpfr_fprintf(stderr, "expected real: %.80Rg\nactual real:   %.80Rg\nexpected imag: %.80Rg\nactual imag:   %.80Rg\n",
                 mpc_realref(expected), mpc_realref(actual), mpc_imagref(expected), mpc_imagref(actual));
    exit(1);
}

static bool equal_component(mpfr_srcptr left, mpfr_srcptr right)
{
    return (mpfr_nan_p(left) && mpfr_nan_p(right)) || mpfr_equal_p(left, right);
}

static void check(unsigned op, size_t p, double r, double i, bool complex_input)
{
    if (getenv("NUMBER_MATH_TRACE"))
        fprintf(stderr, "CHECK operation=%u precision=%zu input=(%a,%a) complex=%d\n", op, p, r, i, complex_input);
    mpc_t input, expected, actual;
    mpc_init2(input, p);
    mpc_init2(expected, p);
    mpc_init2(actual, p);
    mpc_set_d_d(input, r, i, MPC_RNDNN);
    reference(op, expected, input, p);
    number_t real = num_create_from_double(r), imaginary = num_create_from_double(i);
    /* Fixed binary64 constructors retain 53 bits independently of the default. Round both
     * engines' captured operands once at the same requested precision before comparison. */
    if (num_set_prec_bits(&real, p) || num_set_prec_bits(&imaginary, p)) {
        fputs("FAIL public input precision capture\n", stderr);
        exit(1);
    }
    number_t source = complex_input ? num_create_from_parts(real, imaginary) : num_clone(real);
    errno = 0;
    number_t answer = operations[op](source);
    bool finite = mpfr_number_p(mpc_realref(expected)) && mpfr_number_p(mpc_imagref(expected));
    bool ok = !finite ? !num_is_valid(answer) : num_is_valid(answer);
    number_t a = {0}, b = {0};
    if (!finite && num_is_valid(answer)) {
        static int (*const real_reciprocal[NUMF_MATH_COUNT])(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t) = {
            [NUMF_SEC] = mpfr_sec,
            [NUMF_COSEC] = mpfr_csc,
            [NUMF_COT] = mpfr_cot,
            [NUMF_SECH] = mpfr_sech,
            [NUMF_COSECH] = mpfr_csch,
            [NUMF_COTH] = mpfr_coth,
        };
        if (!complex_input && real_reciprocal[op]) {
            real_reciprocal[op](mpc_realref(expected), mpc_realref(input), MPFR_RNDN);
            mpfr_set_zero(mpc_imagref(expected), 1);
        }
        a = num_real_part(answer);
        b = num_imag_part(answer);
        ok = export_real(mpc_realref(actual), a) && export_real(mpc_imagref(actual), b) &&
             equal_component(mpc_realref(actual), mpc_realref(expected)) &&
             equal_component(mpc_imagref(actual), mpc_imagref(expected));
    } else if (ok && finite) {
        a = num_real_part(answer);
        b = num_imag_part(answer);
        ok = export_real(mpc_realref(actual), a) && export_real(mpc_imagref(actual), b) &&
             mpfr_equal_p(mpc_realref(actual), mpc_realref(expected)) &&
             mpfr_equal_p(mpc_imagref(actual), mpc_imagref(expected));
        /* Real outputs have no imaginary branch-side zero; complex non-zero values still test both parts. */
        static const bool inverse_axes[NUMF_MATH_COUNT] = {
            [NUMF_ASIN]  = true,
            [NUMF_ACOS]  = true,
            [NUMF_ATAN]  = true,
            [NUMF_ASINH] = true,
            [NUMF_ACOSH] = true,
            [NUMF_ATANH] = true,
            [NUMF_ASEC] = true,
            [NUMF_ACOSEC] = true,
            [NUMF_ACOT] = true,
            [NUMF_ASECH] = true,
            [NUMF_ACOSECH] = true,
            [NUMF_ACOTH] = true,
        };
        if (ok && complex_input && (!mpfr_zero_p(mpc_imagref(expected)) || (!i && inverse_axes[op])))
            ok = mpfr_signbit(mpc_imagref(actual)) == mpfr_signbit(mpc_imagref(expected));
        if (ok && complex_input && inverse_axes[op] && mpfr_zero_p(mpc_realref(expected)))
            ok = mpfr_signbit(mpc_realref(actual)) == mpfr_signbit(mpc_realref(expected));
    }
    if (!ok)
        fail(op, p, r, i, expected, actual);
    ++assertions;
    num_destroy(&a);
    num_destroy(&b);
    num_destroy(&answer);
    num_destroy(&source);
    num_destroy(&real);
    num_destroy(&imaginary);
    mpc_clear(input);
    mpc_clear(expected);
    mpc_clear(actual);
}

static void require(bool ok, const char *description)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "FAIL public integration: %s (errno=%d)\n", description, errno);
        exit(1);
    }
}

/* Native interchange is checked against exact MPFR sums, including low components beyond binary64. */
static void native_interchange(void)
{
    const size_t precisions[] = {16, 53, 106, 256};
    const qcomplex_t pairs[] = {{{1.0, 0x1p-80}, {-2.0, -0x1p-90}},
                                {{-1.0, 0x1p-105}, {1.0, -0x1p-100}},
                                {{0x1p-500, 0x1p-600}, {0x1p500, 0x1p400}},
                                {{-0.0, -0.0}, {0.0, 0.0}}};
    mpfr_t exact, tail, expected, actual;
    mpfr_inits2(512, exact, tail, expected, actual, (mpfr_ptr)0);
    for (size_t precision = 0; precision < sizeof(precisions) / sizeof(*precisions); ++precision) {
        size_t p = precisions[precision];
        require(num_set_default_prec_bits(p) == 0, "native interchange default precision");
        mpfr_set_prec(expected, p);
        mpfr_set_prec(actual, p);
        for (size_t pair = 0; pair < sizeof(pairs) / sizeof(*pairs); ++pair) {
            NUM_SCOPE(scope);
            require(scope != NULL, "native interchange ownership scope");
            number_t z = num_create_from_qcomplex(pairs[pair]);
            require(num_is_valid(z) && num_get_prec_bits(z) == 106, "qcomplex constructor precision");
            number_t real = num_create_from_qfloat(pairs[pair].re);
            require(num_get_prec_bits(real) == 106 && !num_set_prec_bits(&z, p) && !num_set_prec_bits(&real, p),
                    "paired inputs explicitly select the independent reference precision");
            for (unsigned component = 0; component < 2; ++component) {
                qfloat_t source = component ? pairs[pair].im : pairs[pair].re;
                mpfr_set_d(exact, source.hi, MPFR_RNDN);
                mpfr_set_d(tail, source.lo, MPFR_RNDN);
                mpfr_add(exact, exact, tail, MPFR_RNDN);
                mpfr_set(expected, exact, MPFR_RNDN);
                number_t part = component ? num_imag_part(z) : num_real_part(z);
                require(export_real(actual, part) && mpfr_equal_p(actual, expected) &&
                        mpfr_signbit(actual) == mpfr_signbit(expected), "exact qcomplex component capture");
                if (!component)
                    require(export_real(actual, real) && mpfr_equal_p(actual, expected) &&
                            mpfr_signbit(actual) == mpfr_signbit(expected), "exact qfloat pair capture");
            }
            number_t destination = num_create_from_double(7.0);
            require(num_set_prec_bits(&destination, p) == 0 && num_set_default_prec_bits(p + 7) == 0 &&
                    num_set_qfloat(&destination, pairs[pair].re) == 0 &&
                    num_get_prec_bits(destination) == p && num_eq(destination, real),
                    "real setter preserves destination precision");
            require(num_set_qcomplex(&destination, pairs[pair]) == 0 &&
                    num_get_prec_bits(destination) == p && num_eq(destination, z),
                    "complex setter preserves destination precision");
            require(num_set_double(&destination, 1.25) == 0 && num_get_prec_bits(destination) == p &&
                    num_backend_of(&destination)->kind == NUMBER_COMPLEX,
                    "real setter retains complex destination storage");
            require(num_set_cdouble(&destination, __builtin_complex(-2.5, -.75)) == 0 &&
                    num_get_prec_bits(destination) == p, "binary64 complex setter precision");
            number_t before = num_clone(destination);
            require(num_set_double(&destination, INFINITY) == 0 && num_is_inf(destination) &&
                    !num_is_nan(destination) && num_get_prec_bits(destination) == p,
                    "infinity replacement preserves destination precision");
            require(num_set_qcomplex(&destination, (qcomplex_t){{1, 0}, {NAN, 0}}) == 0 &&
                    num_is_nan(destination) && !num_is_inf(destination) && num_get_prec_bits(destination) == p,
                    "NaN component replacement preserves destination precision");
            number_t retained_real = num_real_part(before), retained_imaginary = num_imag_part(before);
            require(num_to_double(retained_real) == -2.5 && num_to_double(retained_imaginary) == -.75,
                    "replacement preserves the independent prior snapshot");
            num_destroy(&retained_real); num_destroy(&retained_imaginary);
            require(num_set_default_prec_bits(p) == 0, "restore native interchange precision");
        }
        number_t destination = {0};
        require(num_set_qfloat(&destination, (qfloat_t){1.25, 0}) == 0 &&
                num_get_prec_bits(destination) == p, "cleared destination uses default precision");
        num_destroy(&destination);
        destination = NUM_PI;
        require(num_set_double(&destination, 2) < 0 && num_is_immortal(destination),
                "native setter rejects immortal aliases");
        num_destroy(&destination);
        require(num_set_qfloat(NULL, (qfloat_t){1, 0}) < 0, "native setter rejects null destination");
    }
    mpfr_clears(exact, tail, expected, actual, (mpfr_ptr)0);
}

static void integration(void)
{
    native_interchange();
    num_set_default_prec_bits(128);
    const char *literals[] = {"0.0", "-0.0", "1.25", "-2.5", "1e-122", "3.1415926535897932384626433832795028842"};
    for (size_t i = 0; i < sizeof(literals) / sizeof(*literals); ++i) {
        number_t a = num_create_from_string(literals[i]);
        char *text = num_to_c_string(a);
        number_t b = text ? num_create_from_string(text) : (number_t){0};
        require(num_is_valid(a) && text && num_eq(a, b), "decimal round trip");
        num_destroy(&a);
        num_destroy(&b);
        free(text);
    }
    number_t half = num_create_from_frac(1, 2), third = num_create_from_frac(1, 3);
    number_t z = num_create_from_parts(half, third), squared = num_mul(z, z);
    number_t back = num_div(squared, z);
    require(num_is_exact(z) && num_is_exact(squared) && num_eq(z, back), "complex exact arithmetic");
    number_t magnitude = num_abs(z), direction = num_sgn(z);
    require(num_is_valid(magnitude) && num_is_valid(direction), "complex magnitude and sign");
    number_t floating = num_create_from_string("1.25"), mixed = num_add(half, floating);
    number_t wanted = num_create_from_frac(7, 4);
    require(num_eq(mixed, wanted) && num_lt(half, floating) && !num_is_exact(mixed), "mixed exact/float dispatch");
    require(num_set_prec_bits(&floating, 53) == 0 && num_get_prec_bits(floating) == 53, "float precision mutation");
    require(!num_is_valid(num_gcd(floating, half)), "integer-only operation rejects float");
    number_t radicand = num_create_from_frac(4, 9), root = num_sqrt(radicand);
    number_t rational_root = num_create_from_frac(2, 3);
    require(num_eq(root, rational_root) && num_is_exact(root), "exact rational root");
    number_t pi = num_pi(), e = num_e();
    require(num_get_prec_bits(pi) == 128 && num_get_prec_bits(e) == 128, "native constants");
    number_t power = num_pow_int(floating, -3), power_wanted = num_create_from_frac(64, 125);
    require(!num_is_exact(power) && num_get_prec_bits(power) == num_get_prec_bits(floating) &&
            num_eq(power, power_wanted) &&
            fabs(num_to_double(power) - .512) < 1e-16, "negative floating integer power");
    number_t rounded = num_floor(floating), one = num_create_from_long(1);
    require(num_eq(rounded, one), "floating floor uses exact stored dyadic");
    require(num_set_prec_bits(&z, 53) == 0 && num_is_exact(z), "complex precision preserves exact components");
    number_t items[] = {half, third, z, squared, back, magnitude, direction, floating, mixed, wanted,
                         root, rational_root, radicand, pi, e, power, power_wanted, rounded, one};
    for (size_t i = 0; i < sizeof(items) / sizeof(*items); ++i)
        num_destroy(items + i);
    {
        NUM_SCOPE(scope);
        number_t input = num_create_from_double(0.125), output = num_sin(input);
        require(num_is_valid(output), "automatic-cleanup scope with new owners");
    }
}

/* Principal complex branches and axis continuations share wide logarithm and directly rounded root kernels. */
static void wide_logarithm_and_root_compositions(int selected, size_t requested)
{
    const numf_math_t families[] = {NUMF_LOG, NUMF_LOG1P, NUMF_LOG2, NUMF_LOG10, NUMF_ASIN, NUMF_ACOS, NUMF_ASINH, NUMF_ACOSH,
                                   NUMF_ATANH, NUMF_ASEC, NUMF_ACOSEC, NUMF_ACOT, NUMF_ASECH,
                                   NUMF_ACOSECH, NUMF_ACOTH, NUMF_MATH_SQRT, NUMF_ATAN};
    const size_t precisions[] = {4096, 6656, 8099, 8100, 8101, 8192, 16384};
    const double inputs[][2] = {{.3141592653589793, -.2718281828459045},
                                {1.3141592653589793, -.2718281828459045},
                                {.3141592653589793, 0.0}, {-.3141592653589793, -0.0}};
    for (size_t family = 0; family < sizeof(families) / sizeof(*families); ++family) {
        numf_math_t operation = families[family];
        if (selected >= 0 && (unsigned)selected != operation)
            continue;
        for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
            size_t precision = precisions[p];
            if (requested && requested != precision)
                continue;
            require(!num_set_default_prec_bits(precision), "set wide logarithm and root composition precision");
            for (size_t input = 0; input < sizeof(inputs) / sizeof(*inputs); ++input) {
                check(operation, precision, inputs[input][0], inputs[input][1], true);
                if (!inputs[input][1])
                    check(operation, precision, inputs[input][0], 0.0, false);
            }
            if (operation == NUMF_ACOSH && (precision == 4096 || precision == 6656 || precision == 8101)) {
                const double real_edges[] = {0x1.3ffffffffffffp0, 1.25, 0x1.4000000000001p0,
                                              0x1.fffffffffffffp0, 2.0};
                const double imaginary_edges[] = {0x1.fffffffffffffp-4, .125, 0x1.0000000000001p-3,
                                                   0x1.fffffffffffffp-1, 1.0};
                const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
                int saved = fegetround();
                for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                    require(!fesetround(modes[mode]), "set wide acosh hardware rounding mode");
                    for (size_t r = 0; r < sizeof(real_edges) / sizeof(*real_edges); ++r)
                        for (size_t i = 0; i < sizeof(imaginary_edges) / sizeof(*imaginary_edges); ++i) {
                            check(operation, precision, real_edges[r], imaginary_edges[i], true);
                            check(operation, precision, real_edges[r], -imaginary_edges[i], true);
                            require(fegetround() == modes[mode], "wide acosh preserves hardware rounding mode");
                        }
                }
                require(!fesetround(saved), "restore wide acosh hardware rounding mode");
            }
        }
    }
}

/* Dense rounded coordinates exercise the wide Cartesian enclosure independently of binary64 fixtures. */
static void wide_paired_compositions(int selected, size_t requested)
{
    const numf_math_t families[] = {NUMF_SIN, NUMF_COS, NUMF_TAN, NUMF_SINH, NUMF_COSH, NUMF_TANH,
                                   NUMF_ASIN, NUMF_ACOS, NUMF_ASINH, NUMF_ATAN, NUMF_ATANH};
    const size_t precisions[] = {511, 512, 513, 1245, 8100, 8101, 16384};
    const int modes[] = {FE_TONEAREST, FE_UPWARD, FE_DOWNWARD, FE_TOWARDZERO};
    const long coordinates[][3] = {
        { 17,  23,    47},
        {103, 149,    47},
        {103,   1,    47},
        {103,   1, 65536},
        { 67,   1,     9},
        { 67,   1,     8},
        { 67,   1,     7},
    };
    int previous = fegetround();
    for (size_t p = 0; p < sizeof(precisions) / sizeof(*precisions); ++p) {
        size_t precision = precisions[p];
        if (requested && requested != precision)
            continue;
        require(!num_set_default_prec_bits(precision), "set wide paired composition precision");
        mpc_t input, expected, actual;
        mpc_init2(input, precision);
        mpc_init2(expected, precision);
        mpc_init2(actual, precision);
        for (size_t variant = 0; variant < sizeof(coordinates) / sizeof(*coordinates); ++variant) {
            for (unsigned signs = 0; signs < 4; ++signs) {
                long real = signs & 1 ? -coordinates[variant][0] : coordinates[variant][0];
                long imaginary = signs & 2 ? -coordinates[variant][1] : coordinates[variant][1];
                number_t r = num_create_from_frac(real, 43), i = num_create_from_frac(imaginary, coordinates[variant][2]);
                number_t one = num_create_from_double(1.0);
                require(num_set_prec_bits(&one, precision) == 0, "select the wide floating operand precision");
                number_t rounded_r = num_mul(r, one), rounded_i = num_mul(i, one);
                number_t source = num_create_from_parts(rounded_r, rounded_i);
                mpfr_set_si(mpc_realref(input), real, MPFR_RNDN);
                mpfr_div_ui(mpc_realref(input), mpc_realref(input), 43, MPFR_RNDN);
                mpfr_set_si(mpc_imagref(input), imaginary, MPFR_RNDN);
                mpfr_div_ui(mpc_imagref(input), mpc_imagref(input), (unsigned long)coordinates[variant][2], MPFR_RNDN);
                require(export_real(mpc_realref(actual), rounded_r) &&
                        export_real(mpc_imagref(actual), rounded_i) && !mpc_cmp(input, actual),
                        "wide paired source equals independent rounded coordinates");
                for (size_t family = 0; family < sizeof(families) / sizeof(*families); ++family) {
                    unsigned op = families[family];
                    if (selected >= 0 && (unsigned)selected != op)
                        continue;
                    reference(op, expected, input, precision);
                    for (size_t mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
                        require(!fesetround(modes[mode]), "set wide paired hardware rounding mode");
                        number_t answer = operations[op](source);
                        number_t a = num_real_part(answer), b = num_imag_part(answer);
                        require(num_is_valid(answer) && export_real(mpc_realref(actual), a) &&
                                export_real(mpc_imagref(actual), b), "export wide paired composition answer");
                        if (mpc_cmp(actual, expected))
                            fail(op, precision, (double)real / 43, (double)imaginary / coordinates[variant][2], expected, actual);
                        require(fegetround() == modes[mode], "wide paired composition preserves rounding mode");
                        num_destroy(&answer);
                        num_destroy(&a);
                        num_destroy(&b);
                    }
                }
                num_destroy(&source);
                num_destroy(&rounded_r);
                num_destroy(&rounded_i);
                num_destroy(&one);
                num_destroy(&r);
                num_destroy(&i);
            }
        }
        mpc_clear(input);
        mpc_clear(expected);
        mpc_clear(actual);
    }
    require(!fesetround(previous), "restore wide paired hardware rounding mode");
}

int main(int argc, char **argv)
{
    const size_t precisions[] = {16, 52, 53, 54, 64, 65, 80, 81, 106, 118, 119, 128, 256};
    const double values[][2] = {{0.125, 0.25}, {-0.75, 0.5}, {2.0, 0.0}, {2.0, -0.0},
                               {-2.0, 0.0}, {-2.0, -0.0}, {0.0, 2.0}, {-0.0, -2.0}, {0.0, 0.0},
                               {0.0, .125}, {-0.0, .125}, {0.0, -.125}, {-0.0, -.125},
                               {0.0, .75}, {-0.0, -.75}, {0.0, 1.0}, {-0.0, -1.0},
                               {0.0, 1.000001}, {-0.0, -1.000001},
                               {.3141592653589793, -.2718281828459045}, {1.3141592653589793, -.2718281828459045},
                               {.3141592653589793, 0.0}, {1.3141592653589793, 0.0},
                               {.3141592653589793, -0.0}, {1.3141592653589793, -0.0},
                               {-.3141592653589793, 0.0}, {-1.3141592653589793, 0.0},
                               {-.3141592653589793, -0.0}, {-1.3141592653589793, -0.0}};
    for (unsigned op = 0; op < NUMF_MATH_COUNT; ++op) {
        if (argc > 1 && op != (unsigned)atoi(argv[1]))
            continue;
        for (size_t k = 0; k < sizeof(precisions) / sizeof(*precisions); ++k) {
            size_t p = precisions[k];
            if (argc > 2 && p != (size_t)strtoul(argv[2], NULL, 10))
                continue;
            num_set_default_prec_bits(p);
            for (size_t j = 0; j < sizeof(values) / sizeof(*values); ++j) {
                check(op, p, values[j][0], values[j][1], true);
                if (!values[j][1])
                    check(op, p, values[j][0], 0.0, false);
            }
            /* Independent quadrant samples exercise shared circular/hyperbolic work and logarithmic norms. */
            uint64_t random = UINT64_C(782347) + op;
            for (unsigned sample = 0; sample < 24; ++sample) {
                random = random * UINT64_C(6364136223846793005) + 1;
                double r = ((double)((random >> 32) & 65535) - 32768.0) / 16384.0;
                random = random * UINT64_C(6364136223846793005) + 1;
                double i = ((double)((random >> 32) & 65535) - 32768.0) / 16384.0;
                check(op, p, r, i, true);
            }
            if (op == NUMF_EXP || (op >= NUMF_SIN && op <= NUMF_TAN) ||
                (op >= NUMF_SINH && op <= NUMF_TANH) || op == NUMF_ATAN || op == NUMF_ATANH) {
                for (unsigned sample = 0; sample < 64; ++sample) {
                    random = random * UINT64_C(6364136223846793005) + 1;
                    double r = (1 + ((random >> 32) % 4095)) / 4096.0;
                    if (random & 1)
                        r = -r;
                    random = random * UINT64_C(6364136223846793005) + 1;
                    double i = (1 + ((random >> 32) % 4095)) / 4096.0;
                    if (random & 1)
                        i = -i;
                    check(op, p, r, i, true);
                }
            }
            if (op == NUMF_ATAN || op == NUMF_ATANH) {
                const double edges[] = {0x1.bffffffffffffp-1, .875, 0x1.c000000000001p-1};
                for (unsigned edge = 0; edge < 3; ++edge)
                    for (unsigned sign = 0; sign < 4; ++sign) {
                        double a = sign & 1 ? -edges[edge] : edges[edge];
                        double b = sign & 2 ? -.5 : .5;
                        check(op, p, a, b, true);
                        check(op, p, b, a, true);
                    }
            }
            if ((op >= NUMF_ASEC && op <= NUMF_ACOTH) || op == NUMF_ASIN || op == NUMF_ACOS || op == NUMF_ASINH) {
                const double cartesian_edges[] = {0x1.fffffffffffffp-7, 0x1p-6, 0x1.0000000000001p-6,
                                                   0x1.bffffffffffffp-1, .875, 0x1.c000000000001p-1,
                                                   0x1.fffffffffffffp1, 4.0, 0x1.0000000000001p2};
                for (size_t a = 0; a < sizeof(cartesian_edges) / sizeof(*cartesian_edges); ++a)
                    for (size_t b = 0; b < sizeof(cartesian_edges) / sizeof(*cartesian_edges); ++b)
                        for (unsigned sign = 0; sign < 4; ++sign)
                            check(op, p, sign & 1 ? -cartesian_edges[a] : cartesian_edges[a],
                                  sign & 2 ? -cartesian_edges[b] : cartesian_edges[b], true);
                const double edges[] = {0x1.fffffffffffffp-9, 0x1p-8, 0x1.0000000000001p-8,
                                        0x1.bffffffffffffp-1, .875, 0x1.c000000000001p-1,
                                        0x1.fffffffffffffp-1, 1.0, 0x1.0000000000001p0};
                for (size_t edge = 0; edge < sizeof(edges) / sizeof(*edges); ++edge)
                    for (unsigned sign = 0; sign < 4; ++sign) {
                        double r = sign & 1 ? -edges[edge] : edges[edge];
                        double i = sign & 2 ? -0.0 : 0.0;
                        check(op, p, r, i, true);
                        check(op, p, i, r, true);
                    }
            }
            if (op == NUMF_ACOSH) {
                const double real_edges[] = {0x1.3ffffffffffffp0, 1.25, 0x1.4000000000001p0,
                                              0x1.fffffffffffffp0, 2.0};
                const double imaginary_edges[] = {0x1.fffffffffffffp-4, .125, 0x1.0000000000001p-3,
                                                   0x1.fffffffffffffp-1, 1.0};
                for (size_t r = 0; r < sizeof(real_edges) / sizeof(*real_edges); ++r)
                    for (size_t i = 0; i < sizeof(imaginary_edges) / sizeof(*imaginary_edges); ++i) {
                        check(op, p, real_edges[r], imaginary_edges[i], true);
                        check(op, p, real_edges[r], -imaginary_edges[i], true);
                    }
            }
            if (op == NUMF_MATH_SQRT && p >= 53) {
                /* Extreme aspect ratios test relative enclosures in both components without cancellation. */
                const int exponents[] = {-500, -100, -1, 0, 1, 100, 500};
                for (size_t a = 0; a < sizeof(exponents) / sizeof(*exponents); ++a)
                    for (size_t b = 0; b < sizeof(exponents) / sizeof(*exponents); ++b)
                        for (unsigned sign = 0; sign < 4; ++sign)
                            check(op, p, ldexp(sign & 1 ? -1.125 : 1.125, exponents[a]),
                                  ldexp(sign & 2 ? -1.375 : 1.375, exponents[b]), true);
                /* Full binary64 significands and unequal exponents exercise the bounded short-root
                 * enclosure, its exponent guard and the transition back to arbitrary-precision words. */
                for (unsigned sample = 0; sample < 2048 && p <= 106; ++sample) {
                    random = random * UINT64_C(6364136223846793005) + 1;
                    int re = (int)((random >> 52) % 211) - 105;
                    double r = ldexp(1 + (double)(random & UINT64_C(0xfffffffffffff)) * 0x1p-52, re);
                    if (random & 1)
                        r = -r;
                    random = random * UINT64_C(6364136223846793005) + 1;
                    int im = (int)((random >> 52) % 211) - 105;
                    double i = ldexp(1 + (double)(random & UINT64_C(0xfffffffffffff)) * 0x1p-52, im);
                    if (random & 1)
                        i = -i;
                    check(op, p, r, i, true);
                }
                /* Squared exact dyadic roots include halfway components at coarse target precisions. */
                for (unsigned sign = 0; sign < 4; ++sign) {
                    check(op, p, -.25, sign & 2 ? -.46875 : .46875, true);
                    check(op, p, sign & 1 ? -2 : 2, sign & 2 ? -1.5 : 1.5, true);
                }
            }
            if ((op == NUMF_LOG || op == NUMF_LOG10) && p >= 53) {
                /* A rounded norm of one must retain the tiny, non-zero logarithmic real component. */
                for (int exponent = -500; exponent <= -100; exponent += 100)
                    for (unsigned sign = 0; sign < 4; ++sign)
                        check(op, p, sign & 1 ? -1 : 1, ldexp(sign & 2 ? -1 : 1, exponent), true);
                /* Binary-power axes retain a small radial correction before combining their logarithm.
                 * Both coordinate orders and signs exercise the structural path without a literal match. */
                static const int axes[] = {-32, -3, 0, 3, 32}, gaps[] = {8, 64, 500};
                for (size_t axis = 0; axis < sizeof(axes) / sizeof(*axes); ++axis)
                    for (size_t gap = 0; gap < sizeof(gaps) / sizeof(*gaps); ++gap)
                        for (unsigned sign = 0; sign < 8; ++sign) {
                            double major = ldexp(sign & 1 ? -1 : 1, axes[axis]);
                            double minor = ldexp(sign & 2 ? -1 : 1, axes[axis] - gaps[gap]);
                            check(op, p, sign & 4 ? minor : major, sign & 4 ? major : minor, true);
                        }
            }
        }
        printf("PASS public family %u\n", op);
        fflush(stdout);
    }
    wide_logarithm_and_root_compositions(argc > 1 ? atoi(argv[1]) : -1,
                                        argc > 2 ? strtoul(argv[2], NULL, 10) : 0);
    wide_paired_compositions(argc > 1 ? atoi(argv[1]) : -1,
                             argc > 2 ? strtoul(argv[2], NULL, 10) : 0);
    integration();
    printf("PASS public mathematical API: %zu comparisons/assertions\n", assertions);
    return 0;
}
