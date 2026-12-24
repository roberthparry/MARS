/**
 * @file test_complex_dilog_inverse.c
 * @brief Stateful independent power-series checks for the native complex inverse dilogarithm germ.
 *
 * Original exact fractions and ordinary finite components feed a separate widened MPC root
 * enclosure. Two reference budgets, four host modes and independent source snapshots check
 * component rounding, precision and ownership. Numerical proof work stays outside the native
 * implementation. These local experiment tests do not alter production storage or releases.
 */
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <mpfr.h>

#include "number2-t.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"
#include "test_numeric_reference.h"
#define MARS_NUMBER2_DILOG_REFERENCE_ACCESS
#include "dilog_reference.h"

static size_t precision, selected, assertions;

static void require(bool condition, const char *message)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL complex inverse Li2 p=%zu case=%zu: %s errno=%d\n",
                precision, selected, message, errno);
        abort();
    }
}

static void check(number2_t real, number2_t imaginary)
{
    const char *selection = getenv("NUMBER2_DILOGINV_CASE");
    if (selection && selected != strtoul(selection, NULL, 10))
        return;
    numr_t components[2] = {num2_real_borrow(real), num2_real_borrow(imaginary)};
    numc_t *source = numc_create(components, components + 1);
    require(source, "original Numr pair");
    number2_t snapshot = num2_complex_publish(numc_clone(source));
    require(num2_is_valid(snapshot), "independent original snapshot");
    bool frontend = getenv("NUMBER2_DILOGINV_PUBLIC") != NULL;
    size_t target = frontend ? num2_get_effective_prec_bits(snapshot) : precision;
    size_t reference_bits = selected >= 400 ? 2 * target + 512 : target + 192;
    mpfr_t expected[2], confirmed[2], observed;
    mpfr_inits2(target, expected[0], expected[1], confirmed[0], confirmed[1], observed, (mpfr_ptr)0);
    require(test_dilog_complex_inverse_reference(real, imaginary, reference_bits, expected[0], expected[1]),
            "independent direct-power root enclosure");
    require(test_dilog_complex_inverse_reference(real, imaginary, reference_bits + 96, confirmed[0], confirmed[1]),
            "independent restarted root enclosure");
    require(mpfr_equal_p(expected[0], confirmed[0]) && mpfr_equal_p(expected[1], confirmed[1]),
            "wider reference agreement");
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    int saved_mode = fegetround();
    for (unsigned mode = 0; mode < sizeof(modes) / sizeof(*modes); ++mode) {
        require(!fesetround(modes[mode]), "set host mode");
        number2_t result = frontend ? num2_diloginv(snapshot) :
            num2_complex_publish(numc_dilog_inverse(source, precision));
        require(num2_is_valid(result), "native enclosed inverse germ");
        number2_t parts[2] = {num2_real_part(result), num2_imag_part(result)};
        for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
            require(num2_get_effective_prec_bits(parts[coordinate]) == target, "component result precision");
            require(test_num2_real_to_mpfr(parts[coordinate], observed), "independent component export");
            if (!mpfr_equal_p(observed, expected[coordinate]))
                mpfr_fprintf(stderr, "coordinate=%u actual=%Ra expected=%Ra\n",
                              coordinate, observed, expected[coordinate]);
            require(mpfr_equal_p(observed, expected[coordinate]), "independent nearest-even component");
            num2_destroy(parts + coordinate);
        }
        number2_t after = num2_complex_publish(numc_clone(source));
        require(num2_eq(snapshot, after) && num2_get_effective_prec_bits(snapshot) ==
                num2_get_effective_prec_bits(after) && fegetround() == modes[mode] &&
                num2_get_default_prec_bits() == precision, "source, host mode and default unchanged");
        num2_destroy(&after);
        num2_destroy(&result);
    }
    require(!fesetround(saved_mode), "restore host mode");
    num2_destroy(&snapshot);
    numc_free(source);
    mpfr_clears(expected[0], expected[1], confirmed[0], confirmed[1], observed, (mpfr_ptr)0);
}

static void full_width(void)
{
    mpfr_t values[2], piece;
    mpfr_inits2(precision + 128, values[0], values[1], piece, (mpfr_ptr)0);
    uint64_t state = UINT64_C(0xd1b54a32d192ed03);
    for (unsigned index = 0; index < 4; ++index) {
        selected = 200 + index;
        for (unsigned coordinate = 0; coordinate < 2; ++coordinate) {
            mpfr_set_zero(values[coordinate], 1);
            for (size_t word = 0; word < (precision + 191) / 64; ++word) {
                state ^= state << 13;
                state ^= state >> 7;
                state ^= state << 17;
                mpfr_mul_2ui(values[coordinate], values[coordinate], 64, MPFR_RNDN);
                mpfr_set_ui(piece, state, MPFR_RNDN);
                mpfr_add(values[coordinate], values[coordinate], piece, MPFR_RNDN);
            }
            mpfr_div_2si(values[coordinate], values[coordinate], mpfr_get_exp(values[coordinate]) + 4, MPFR_RNDN);
            if (index & (1u << coordinate))
                mpfr_neg(values[coordinate], values[coordinate], MPFR_RNDN);
        }
        number2_t real = test_num2_from_mpfr(values[0]), imaginary = test_num2_from_mpfr(values[1]);
        check(real, imaginary);
        num2_destroy(&real);
        num2_destroy(&imaginary);
    }
    mpfr_clears(values[0], values[1], piece, (mpfr_ptr)0);
    selected = 300;
    number2_t fraction = num2_create_from_string("1/7");
    number2_t ordinary = num2_const_prec(fraction, precision + 64);
    number2_t imaginary = num2_create_from_string("1/32");
    check(ordinary, imaginary);
    num2_destroy(&fraction);
    num2_destroy(&ordinary);
    num2_destroy(&imaginary);
}

/* Inputs are independently rounded Li2(i/8) coordinates, so their inverse's
 * tiny real coordinate tests cancellation rather than an exact zero identity. */
static void near_imaginary_curve(void)
{
    const char *selection = getenv("NUMBER2_DILOGINV_CASE");
    size_t requested = selection ? strtoul(selection, NULL, 10) : 0;
    bool curve = requested == 400 || requested == 401 || requested == 410 || requested == 411;
    if ((selection && !curve) || (!selection && precision > 256))
        return;
    size_t stored = precision + 128;
    mpfr_t real_part, imaginary_part;
    mpfr_inits2(stored, real_part, imaginary_part, (mpfr_ptr)0);
    number2_t eighth = num2_create_from_string("1/8");
    require(test_dilog_complex_reference(NUM2_ZERO, eighth, stored + 192, real_part, imaginary_part),
            "independent near-imaginary-curve source");
    mpq_t exact;
    mpq_init(exact);
    for (unsigned kind = 0; kind < 2; ++kind) {
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 400 + 10 * kind + sign;
            number2_t real, imaginary;
            if (kind) {
                mpfr_get_q(exact, real_part);
                real = test_num2_from_q(exact);
                mpfr_get_q(exact, imaginary_part);
                imaginary = test_num2_from_q(exact);
            } else {
                real = test_num2_from_mpfr(real_part);
                imaginary = test_num2_from_mpfr(imaginary_part);
            }
            if (sign) {
                number2_t opposite = num2_neg(imaginary);
                num2_destroy(&imaginary);
                imaginary = opposite;
            }
            check(real, imaginary);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
    }
    mpq_clear(exact);
    num2_destroy(&eighth);
    mpfr_clears(real_part, imaginary_part, (mpfr_ptr)0);
}

/* Exact and ordinary tiny ordinates expose both linear and quadratic midpoint
 * corrections. Non-dyadic originals must regenerate rather than inherit a rounded capture. */
static void tiny_imaginary(void)
{
    static const size_t shifts[] = {512, 20000};
    for (unsigned shift = 0; shift < sizeof(shifts) / sizeof(*shifts); ++shift) {
        number2_t denominator = num2_shl(NUM2_ONE, shifts[shift]);
        for (unsigned kind = 0; kind < 3; ++kind) {
            number2_t factor = num2_create_from_string(kind == 2 ? "5/7" : "3");
            number2_t exact = num2_div(factor, denominator);
            number2_t original = kind == 1 ? num2_const_prec(exact, precision + 64) : num2_clone(exact);
            for (unsigned sign = 0; sign < 2; ++sign) {
                selected = 500 + 10 * shift + 2 * kind + sign;
                number2_t ordinate = sign ? num2_neg(original) : num2_clone(original);
                check(NUM2_ZERO, ordinate);
                num2_destroy(&ordinate);
            }
            num2_destroy(&factor);
            num2_destroy(&exact);
            num2_destroy(&original);
        }
        num2_destroy(&denominator);
    }
    static const struct {
        size_t shift;
        long numerator;
        bool ordinary;
        long imaginary_numerator;
    } groups[] = {
        {512, 1, false, 1}, {20000, 1, false, 1}, {512, 3, false, 3},
        {20000, 3, false, 3}, {512, 3, true, 3}, {20000, 3, true, 3},
        {20000, 3, false, 1}, {20000, 1, false, 3}
    };
    for (unsigned group = 0; group < sizeof(groups) / sizeof(*groups); ++group) {
        number2_t denominator = num2_shl(NUM2_ONE, groups[group].shift);
        number2_t numerator = num2_create_from_long(groups[group].numerator);
        number2_t fraction = num2_div(numerator, denominator);
        number2_t small = groups[group].ordinary ? num2_const_prec(fraction, precision + 64) : num2_clone(fraction);
        number2_t imaginary_numerator = num2_create_from_long(groups[group].imaginary_numerator);
        number2_t imaginary_fraction = num2_div(imaginary_numerator, denominator);
        number2_t small_imaginary = groups[group].ordinary ?
            num2_const_prec(imaginary_fraction, precision + 64) : num2_clone(imaginary_fraction);
        for (unsigned sign = 0; sign < 4; ++sign) {
            selected = 600 + 10 * group + sign;
            number2_t real = sign & 1 ? num2_neg(small) : num2_clone(small);
            number2_t imaginary = sign & 2 ? num2_neg(small_imaginary) : num2_clone(small_imaginary);
            check(real, imaginary);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
        num2_destroy(&small);
        num2_destroy(&small_imaginary);
        num2_destroy(&imaginary_fraction);
        num2_destroy(&imaginary_numerator);
        num2_destroy(&fraction);
        num2_destroy(&numerator);
        num2_destroy(&denominator);
    }
    for (unsigned shift = 0; shift < 2; ++shift) {
        number2_t denominator = num2_shl(NUM2_ONE, shift ? 20000 : 512);
        number2_t seventh = num2_create_from_string("1/7"), eleventh = num2_create_from_string("1/11");
        number2_t components[2] = {num2_div(seventh, denominator), num2_div(eleventh, denominator)};
        for (unsigned sign = 0; sign < 4; ++sign) {
            selected = 680 + 10 * shift + sign;
            number2_t real = sign & 1 ? num2_neg(components[0]) : num2_clone(components[0]);
            number2_t imaginary = sign & 2 ? num2_neg(components[1]) : num2_clone(components[1]);
            check(real, imaginary);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
        num2_destroy(components);
        num2_destroy(components + 1);
        num2_destroy(&seventh);
        num2_destroy(&eleventh);
        num2_destroy(&denominator);
    }
}

/* Keep exact and independently rounded original coordinates across the local inverse neighbourhood. */
int main(void)
{
    const char *budget = getenv("NUMBER2_DILOGINV_PRECISION");
    precision = budget ? strtoul(budget, NULL, 10) : 53;
    require(!num2_set_default_prec_bits(precision), "select test precision");
    static const struct {
        const char *real;
        const char *imaginary;
    } arguments[] = {
        {"0", "1/8"}, {"1/8", "1/8"}, {"-1/8", "1/8"}, {"1/16", "1/32"},
        {"-1/16", "1/32"}, {"1/32", "1/16"}, {"1/16", "1/7"}, {"-1/16", "1/7"},
        {"1/4096", "1/8"}, {"-1/256", "1/8"}, {"1/8", "1/4096"}, {"-1/8", "1/4096"}
    };
    for (unsigned index = 0; index < sizeof(arguments) / sizeof(*arguments); ++index) {
        for (unsigned sign = 0; sign < 2; ++sign) {
            selected = 2 * index + sign;
            number2_t real = num2_create_from_string(arguments[index].real);
            number2_t imaginary = num2_create_from_string(arguments[index].imaginary);
            if (sign) {
                number2_t opposite = num2_neg(imaginary);
                num2_destroy(&imaginary);
                imaginary = opposite;
            }
            check(real, imaginary);
            num2_destroy(&real);
            num2_destroy(&imaginary);
        }
    }
    for (unsigned index = 0; index < 4; ++index) {
        selected = 100 + index;
        mpfr_t value;
        mpfr_init2(value, precision);
        mpfr_set_si_2exp(value, index & 1 ? -1 : 1, -3, MPFR_RNDN);
        number2_t real = test_num2_from_mpfr(value);
        mpfr_set_si_2exp(value, index > 1 ? -1 : 1, -4, MPFR_RNDN);
        number2_t imaginary = test_num2_from_mpfr(value);
        check(real, imaginary);
        num2_destroy(&real);
        num2_destroy(&imaginary);
        mpfr_clear(value);
    }
    full_width();
    near_imaginary_curve();
    tiny_imaginary();
    errno = 0;
    require(!numc_dilog_inverse(NULL, precision) && errno == EINVAL, "invalid original rejected");
    numr_t unit = num2_real_borrow(NUM2_ONE);
    numc_t *outside = numc_create(&unit, &unit);
    errno = 0;
    require(!numc_dilog_inverse(outside, precision) && errno == EDOM, "distant target declined");
    numc_free(outside);
    printf("PASS %zu %s complex inverse Li2 assertions p=%zu\n", assertions,
            getenv("NUMBER2_DILOGINV_PUBLIC") ? "public" : "private", precision);
    return 0;
}
