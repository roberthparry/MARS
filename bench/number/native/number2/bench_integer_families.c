/**
 * @file bench_integer_families.c
 * @brief Paired lifetime measurements for integer families against independent reference operations.
 *
 * Every measurement includes construction and release of a result. Inputs,
 * expectations and correctness checks remain outside timed intervals. Nine
 * alternating CPU/wall samples retain scheduling counts without deleting losses.
 * NUMBER2_BENCH_MIN_MS optionally lengthens calibration for close comparisons;
 * it changes neither the cases nor the nine retained observations per engine.
 * The partition reference uses an explicit exact pentagonal recurrence because
 * the reference integer API has no direct partition operation.
 */
#include <gmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTERNAL_ACCESS
#include "number2_internal.h"

typedef struct {
    const char *name;
    number2_t (*run)(number2_t, number2_t, number2_t, unsigned long);
    void (*reference)(mpz_ptr, mpz_srcptr, mpz_srcptr, unsigned long);
    unsigned long parameter;
    bool scale_parameter;
    bool even_modulus;
} operation_t;

static size_t checksum;
static double minimum_cpu_seconds = .001;

static void require(bool ok)
{
    if (!ok) {
        fputs("Integer family benchmark correctness/allocation failure\n", stderr);
        exit(1);
    }
}

static number2_t run_abs(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_abs(a);
}

static void ref_abs(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_abs(result, a);
}

static number2_t run_neg(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_neg(a);
}

static void ref_neg(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_neg(result, a);
}

static number2_t run_and(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_bit_and(a, b);
}

static void ref_and(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_and(result, a, b);
}

static number2_t run_or(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_bit_or(a, b);
}

static void ref_or(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_ior(result, a, b);
}

static number2_t run_xor(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_bit_xor(a, b);
}

static void ref_xor(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_xor(result, a, b);
}

static number2_t run_not(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_bit_not(a);
}

static void ref_not(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_com(result, a);
}

static number2_t run_shift_left(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_shl(a, (long)parameter);
}

static void ref_shift_left(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_mul_2exp(result, a, parameter);
}

static number2_t run_shift_right(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_shr(a, (long)parameter);
}

static void ref_shift_right(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_fdiv_q_2exp(result, a, parameter);
}

static number2_t run_set_bit(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_set_bit(a, parameter);
}

static void ref_set_bit(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set(result, a);
    mpz_setbit(result, parameter);
}

static number2_t run_clear_bit(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_clear_bit(a, parameter);
}

static void ref_clear_bit(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set(result, a);
    mpz_clrbit(result, parameter);
}

static number2_t run_power(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_pow_int(a, (int)parameter);
}

static void ref_power(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_pow_ui(result, a, parameter);
}

static number2_t run_root(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_isqrt(a);
}

static void ref_root(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_sqrt(result, a);
}

static number2_t run_lcm(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_lcm(a, b);
}

static void ref_lcm(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_lcm(result, a, b);
}

static number2_t run_mod(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_mod(a, b);
}

static void ref_mod(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_mod(result, a, b);
}

static number2_t run_inverse(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_modinv(a, b);
}

static void ref_inverse(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    if (!mpz_invert(result, a, b)) abort();
}

static number2_t run_powmod(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_powmod(a, exponent, b);
}

static void ref_powmod(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_powm_ui(result, a, parameter, b);
}

static number2_t run_factorial(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_factorial(parameter);
}

static void ref_factorial(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_fac_ui(result, parameter);
}

static number2_t run_fibonacci(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_fibonacci(parameter);
}

static void ref_fibonacci(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_fib_ui(result, parameter);
}


static number2_t run_bezout(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)exponent;
    (void)parameter;
    number2_t gcd = {0}, x = {0}, y = {0};
    require(num2_gcdext(a, b, &gcd, &x, &y) == 0);
    num2_destroy(&x);
    num2_destroy(&y);
    return gcd;
}

static void ref_bezout(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)parameter;
    mpz_t x, y;
    mpz_inits(x, y, NULL);
    mpz_gcdext(result, x, y, a, b);
    mpz_clears(x, y, NULL);
}

static number2_t run_partition(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent;
    number2_t index = num2_create_from_long((long)parameter), result = num2_partition(index);
    num2_destroy(&index);
    return result;
}

static void ref_partition(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long n)
{
    (void)a; (void)b;
    mpz_t *values = malloc((n + 1) * sizeof(*values));
    require(values != NULL);
    for (unsigned long i = 0; i <= n; ++i)
        mpz_init(values[i]);
    mpz_set_ui(values[0], 1);
    for (unsigned long i = 1; i <= n; ++i) {
        for (unsigned long k = 1;; ++k) {
            unsigned long first = k * (3 * k - 1) / 2;
            if (first > i)
                break;
            if (k & 1)
                mpz_add(values[i], values[i], values[i - first]);
            else
                mpz_sub(values[i], values[i], values[i - first]);
            if (first + k <= i) {
                if (k & 1)
                    mpz_add(values[i], values[i], values[i - first - k]);
                else
                    mpz_sub(values[i], values[i], values[i - first - k]);
            }
        }
    }
    mpz_set(result, values[n]);
    for (unsigned long i = 0; i <= n; ++i)
        mpz_clear(values[i]);
    free(values);
}

static number2_t run_binomial(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)b; (void)parameter;
    return num2_binomial(a, exponent);
}

static void ref_binomial(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)b;
    mpz_bin_ui(result, a, parameter);
}

static number2_t run_nth_root(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_iroot(a, parameter);
}

static void ref_nth_root(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_root(result, a, parameter);
}

static number2_t run_root_remainder(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    number2_t root = {0}, remainder = {0};
    require(!num2_irootrem(a, parameter, &root, &remainder));
    num2_destroy(&remainder);
    return root;
}

static void ref_root_remainder(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_t remainder;
    mpz_init(remainder);
    mpz_rootrem(result, remainder, a, parameter);
    mpz_clear(remainder);
}

static number2_t run_exact_divide(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    number2_t product = num2_mul(a, b), result = num2_divexact(product, b);
    num2_destroy(&product);
    return result;
}

static void ref_exact_divide(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_mul(result, a, b);
    mpz_divexact(result, result, b);
}

static number2_t run_floor_divide(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    number2_t quotient = {0}, remainder = {0};
    require(!num2_divmod_round(a, b, NUMBER2_FLOOR, &quotient, &remainder));
    num2_destroy(&remainder);
    return quotient;
}

static void ref_floor_divide(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_t remainder;
    mpz_init(remainder);
    mpz_fdiv_qr(result, remainder, a, b);
    mpz_clear(remainder);
}

static number2_t run_ceiling_divide(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    number2_t quotient = {0}, remainder = {0};
    require(!num2_divmod_round(a, b, NUMBER2_CEILING, &quotient, &remainder));
    num2_destroy(&remainder);
    return quotient;
}

static void ref_ceiling_divide(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_t remainder;
    mpz_init(remainder);
    mpz_cdiv_qr(result, remainder, a, b);
    mpz_clear(remainder);
}

static number2_t run_divisible(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long(num2_is_divisible(a, b));
}

static void ref_divisible(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_divisible_p(a, b));
}

static number2_t run_congruent(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long(num2_is_congruent(a, b, b));
}

static void ref_congruent(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_congruent_p(a, b, b));
}

static number2_t run_square_test(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long(num2_is_square(a));
}

static void ref_square_test(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_perfect_square_p(a));
}

static number2_t run_power_test(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long(num2_is_power(a));
}

static void ref_power_test(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_perfect_power_p(a));
}

static number2_t run_addmul(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_addmul(a, a, b);
}

static void ref_addmul(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set(result, a);
    mpz_addmul(result, a, b);
}

static number2_t run_submul(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_submul(a, a, b);
}

static void ref_submul(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set(result, a);
    mpz_submul(result, a, b);
}

static number2_t run_popcount(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long((long)num2_popcount(a));
}

static void ref_popcount(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_popcount(a));
}

static number2_t run_hamdist(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long((long)num2_hamdist(a, b));
}

static void ref_hamdist(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_hamdist(a, b));
}

static number2_t run_scan_zero(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long((long)num2_scan_bit(a, parameter, false));
}

static void ref_scan_zero(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_scan0(a, parameter));
}

static number2_t run_scan_one(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long((long)num2_scan_bit(a, parameter, true));
}

static void ref_scan_one(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_ui(result, mpz_scan1(a, parameter));
}

static number2_t run_toggle_bit(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_toggle_bit(a, parameter);
}

static void ref_toggle_bit(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set(result, a);
    mpz_combit(result, parameter);
}

static number2_t run_jacobi(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long(num2_jacobi(a, b));
}

static void ref_jacobi(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_si(result, mpz_jacobi(a, b));
}

static number2_t run_kronecker(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_create_from_long(num2_kronecker(a, b));
}

static void ref_kronecker(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_set_si(result, mpz_kronecker(a, b));
}

static number2_t run_lucas(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_lucas(parameter);
}

static void ref_lucas(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_lucnum_ui(result, parameter);
}

static number2_t run_fibonacci_pair(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    number2_t current = {0}, previous = {0};
    require(!num2_fibonacci_pair(parameter, &current, &previous));
    num2_destroy(&previous);
    return current;
}

static void ref_fibonacci_pair(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_t previous;
    mpz_init(previous);
    mpz_fib2_ui(result, previous, parameter);
    mpz_clear(previous);
}

static number2_t run_lucas_pair(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    number2_t current = {0}, previous = {0};
    require(!num2_lucas_pair(parameter, &current, &previous));
    num2_destroy(&previous);
    return current;
}

static void ref_lucas_pair(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_t previous;
    mpz_init(previous);
    mpz_lucnum2_ui(result, previous, parameter);
    mpz_clear(previous);
}

static number2_t run_multifactorial(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_multifactorial(parameter, 3);
}

static void ref_multifactorial(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_mfac_uiui(result, parameter, 3);
}

static number2_t run_double_factorial(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_multifactorial(parameter, 2);
}

static void ref_double_factorial(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_2fac_ui(result, parameter);
}

static number2_t run_primorial(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_primorial(parameter);
}

static void ref_primorial(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_primorial_ui(result, parameter);
}

static number2_t run_secure_powmod(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    return num2_powmod_sec(a, exponent, b);
}

static void ref_secure_powmod(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_t power;
    mpz_init_set_ui(power, 37);
    mpz_powm_sec(result, a, power, b);
    mpz_clear(power);
}

static number2_t run_remove_factor(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    number2_t factor = num2_create_from_long(3), product = num2_mul(a, factor), reduced = {0};
    size_t count;
    require(!num2_remove_factor(product, factor, &reduced, &count));
    num2_destroy(&factor);
    num2_destroy(&product);
    return reduced;
}

static void ref_remove_factor(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    mpz_t factor;
    mpz_init_set_ui(factor, 3);
    mpz_mul(result, a, factor);
    mpz_remove(result, result, factor);
    mpz_clear(factor);
}

static number2_t run_radix_roundtrip(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    char *text = num2_to_base(a, parameter);
    require(text != NULL);
    number2_t result = num2_create_from_base(text, parameter);
    free(text);
    return result;
}

static void ref_radix_roundtrip(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    char *text = mpz_get_str(NULL, (int)parameter, a);
    require(text != NULL && !mpz_set_str(result, text, (int)parameter));
    free(text);
}

static number2_t run_byte_roundtrip(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)a; (void)b; (void)exponent; (void)parameter;
    size_t count;
    require(!num2_to_bytes(a, NULL, 0, &count));
    unsigned char *bytes = malloc(count ? count : 1);
    require(bytes && !num2_to_bytes(a, bytes, count, &count));
    number2_t result = num2_create_from_bytes(bytes, count, false);
    free(bytes);
    return result;
}

static void ref_byte_roundtrip(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    (void)a; (void)b; (void)parameter;
    size_t count;
    void *bytes = mpz_export(NULL, &count, 1, 1, 1, 0, a);
    require(bytes != NULL);
    mpz_import(result, count, 1, 1, 1, 0, bytes);
    free(bytes);
}

static number2_t run_secure_powmod_wide(number2_t a, number2_t b, number2_t exponent, unsigned long parameter)
{
    (void)exponent;
    number2_t one = num2_create_from_long(1), high = num2_shl(one, (long)parameter);
    number2_t power = num2_add_long(high, 173), result = num2_powmod_sec(a, power, b);
    num2_destroy(&one);
    num2_destroy(&high);
    num2_destroy(&power);
    return result;
}

static void ref_secure_powmod_wide(mpz_ptr result, mpz_srcptr a, mpz_srcptr b, unsigned long parameter)
{
    mpz_t power;
    mpz_init_set_ui(power, 1);
    mpz_mul_2exp(power, power, parameter);
    mpz_add_ui(power, power, 173);
    mpz_powm_sec(result, a, power, b);
    mpz_clear(power);
}

static const operation_t operations[] = {
    {"secure_powmod_130", run_secure_powmod_wide, ref_secure_powmod_wide, 129, false, false},
    {"secure_powmod_522", run_secure_powmod_wide, ref_secure_powmod_wide, 521, false, false},
    {"nth_root", run_nth_root, ref_nth_root, 3, false, false},
    {"root_remainder", run_root_remainder, ref_root_remainder, 3, false, false},
    {"exact_divide", run_exact_divide, ref_exact_divide, 0, false, false},
    {"floor_divide", run_floor_divide, ref_floor_divide, 0, false, false},
    {"ceiling_divide", run_ceiling_divide, ref_ceiling_divide, 0, false, false},
    {"divisible", run_divisible, ref_divisible, 0, false, false},
    {"congruent", run_congruent, ref_congruent, 0, false, false},
    {"square_test", run_square_test, ref_square_test, 0, false, false},
    {"power_test", run_power_test, ref_power_test, 0, false, false},
    {"addmul", run_addmul, ref_addmul, 0, false, false},
    {"submul", run_submul, ref_submul, 0, false, false},
    {"popcount", run_popcount, ref_popcount, 0, false, false},
    {"hamdist", run_hamdist, ref_hamdist, 0, false, false},
    {"scan_zero", run_scan_zero, ref_scan_zero, 7, false, false},
    {"scan_one", run_scan_one, ref_scan_one, 7, false, false},
    {"toggle_bit", run_toggle_bit, ref_toggle_bit, 17, false, false},
    {"jacobi", run_jacobi, ref_jacobi, 0, false, false},
    {"kronecker", run_kronecker, ref_kronecker, 0, false, false},
    {"lucas", run_lucas, ref_lucas, 128, true, false},
    {"fibonacci_pair", run_fibonacci_pair, ref_fibonacci_pair, 128, true, false},
    {"lucas_pair", run_lucas_pair, ref_lucas_pair, 128, true, false},
    {"multifactorial", run_multifactorial, ref_multifactorial, 128, true, false},
    {"double_factorial", run_double_factorial, ref_double_factorial, 128, true, false},
    {"primorial", run_primorial, ref_primorial, 128, true, false},
    {"secure_powmod", run_secure_powmod, ref_secure_powmod, 37, false, false},
    {"remove_factor", run_remove_factor, ref_remove_factor, 0, false, false},
    {"radix_roundtrip", run_radix_roundtrip, ref_radix_roundtrip, 16, false, false},
    {"byte_roundtrip", run_byte_roundtrip, ref_byte_roundtrip, 0, false, false},
    {"abs", run_abs, ref_abs, 0, false, false},
    {"neg", run_neg, ref_neg, 0, false, false},
    {"and", run_and, ref_and, 0, false, false},
    {"or", run_or, ref_or, 0, false, false},
    {"xor", run_xor, ref_xor, 0, false, false},
    {"not", run_not, ref_not, 0, false, false},
    {"shift_left", run_shift_left, ref_shift_left, 73, false, false},
    {"shift_right", run_shift_right, ref_shift_right, 13, false, false},
    {"set_bit", run_set_bit, ref_set_bit, 73, false, false},
    {"clear_bit", run_clear_bit, ref_clear_bit, 73, false, false},
    {"power", run_power, ref_power, 7, false, false},
    {"root", run_root, ref_root, 0, false, false},
    {"lcm", run_lcm, ref_lcm, 0, false, false},
    {"mod", run_mod, ref_mod, 0, false, false},
    {"inverse", run_inverse, ref_inverse, 0, false, false},
    {"powmod", run_powmod, ref_powmod, 37, false, false},
    {"factorial", run_factorial, ref_factorial, 128, true, false},
    {"fibonacci", run_fibonacci, ref_fibonacci, 256, true, false},
    {"bezout", run_bezout, ref_bezout, 0, false, false},
    {"partition_reference", run_partition, ref_partition, 16, true, false},
    {"binomial", run_binomial, ref_binomial, 37, false, false},
    {"inverse_even", run_inverse, ref_inverse, 0, false, true},
};

static double seconds(clockid_t clock)
{
    struct timespec time;
    require(clock_gettime(clock, &time) == 0);
    return time.tv_sec + time.tv_nsec * 1e-9;
}

static int compare(const void *a, const void *b)
{
    double left = *(const double *)a, right = *(const double *)b;
    return (left > right) - (left < right);
}

static void equal(number2_t number, mpz_srcptr reference)
{
    require(num2_is_valid(number) && num2_sign(number) == mpz_sgn(reference));
    size_t count = mpz_sgn(reference) ? (mpz_sizeinbase(reference, 2) + 63) / 64 : 0;
    require(num2_word_count(&number) == count);
    for (size_t i = 0; i < count; ++i)
        require(num2_word(&number, i) == mpz_getlimbn(reference, (mp_size_t)i));
}

static void measure(const operation_t *operation, size_t words)
{
    uint64_t left[512], right[512], state = UINT64_C(0x23908d4712a);
    for (size_t i = 0; i < words; ++i) {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        left[i] = state;
        right[i] = state ^ (state >> 23);
    }
    left[words - 1] |= UINT64_C(1) << 63;
    right[words - 1] |= UINT64_C(1) << 62;
    right[0] |= 1;
    if (operation->even_modulus) {
        right[0] &= ~UINT64_C(1);
        left[0] |= 1;
    }
    mpz_t a, b, expected, scratch, gcd;
    mpz_inits(a, b, expected, scratch, gcd, NULL);
    mpz_import(a, words, -1, sizeof(*left), 0, 0, left);
    mpz_import(b, words, -1, sizeof(*right), 0, 0, right);
    mpz_gcd(gcd, a, b);
    while (mpz_cmp_ui(gcd, 1)) {
        mpz_add_ui(a, a, operation->even_modulus ? 2 : 1);
        mpz_gcd(gcd, a, b);
    }
    number2_t na = num2_new(), nb = num2_new(), exponent = num2_create_from_long(37);
    for (size_t i = 0; i < words; ++i)
        left[i] = mpz_getlimbn(a, (mp_size_t)i);
    require(num2_set_words(&na, left, words, false) && num2_set_words(&nb, right, words, false));
    unsigned long parameter = operation->parameter * (operation->scale_parameter ? words : 1);
    operation->reference(expected, a, b, parameter);
    number2_t checked = operation->run(na, nb, exponent, parameter);
    equal(checked, expected);
    num2_destroy(&checked);
    size_t repeats[2] = {1, 1};
    double cpu[2][9], wall[2][9];
    for (size_t engine = 0; engine < 2; ++engine) {
        for (;;) {
            double start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            for (size_t i = 0; i < repeats[engine]; ++i) {
                if (!engine) {
                    number2_t result = operation->run(na, nb, exponent, parameter);
                    require(num2_is_valid(result));
                    checksum += (size_t)num2_sign(result);
                    num2_destroy(&result);
                } else {
                    mpz_t result;
                    mpz_init(result);
                    operation->reference(result, a, b, parameter);
                    checksum += (size_t)mpz_sgn(result);
                    mpz_clear(result);
                }
            }
            if (seconds(CLOCK_PROCESS_CPUTIME_ID) - start >= minimum_cpu_seconds)
                break;
            repeats[engine] *= 2;
        }
    }
    for (size_t sample = 0; sample < 9; ++sample) {
        for (size_t position = 0; position < 2; ++position) {
            size_t engine = (position + sample) % 2;
            struct rusage before, after;
            require(getrusage(RUSAGE_SELF, &before) == 0);
            double wall_start = seconds(CLOCK_MONOTONIC), cpu_start = seconds(CLOCK_PROCESS_CPUTIME_ID);
            for (size_t i = 0; i < repeats[engine]; ++i) {
                if (!engine) {
                    number2_t result = operation->run(na, nb, exponent, parameter);
                    require(num2_is_valid(result));
                    checksum += (size_t)num2_sign(result);
                    num2_destroy(&result);
                } else {
                    mpz_t result;
                    mpz_init(result);
                    operation->reference(result, a, b, parameter);
                    checksum += (size_t)mpz_sgn(result);
                    mpz_clear(result);
                }
            }
            cpu[engine][sample] = (seconds(CLOCK_PROCESS_CPUTIME_ID) - cpu_start) / repeats[engine];
            wall[engine][sample] = (seconds(CLOCK_MONOTONIC) - wall_start) / repeats[engine];
            require(getrusage(RUSAGE_SELF, &after) == 0);
            printf("sample\t%s\t%zu\t%zu\t%zu\t%zu\t%.12g\t%.12g\t%ld\t%ld\n",
                   operation->name, words, engine, sample, repeats[engine],
                   cpu[engine][sample], wall[engine][sample],
                   after.ru_nvcsw - before.ru_nvcsw, after.ru_nivcsw - before.ru_nivcsw);
        }
    }
    for (size_t engine = 0; engine < 2; ++engine) {
        qsort(cpu[engine], 9, sizeof(double), compare);
        qsort(wall[engine], 9, sizeof(double), compare);
    }
    printf("median\t%s\t%zu\t%.12g\t%.12g\t%.12g\t%.12g\t%.9g\t%.9g\n",
           operation->name, words, cpu[0][4], cpu[1][4], wall[0][4], wall[1][4],
           cpu[0][4] / cpu[1][4], wall[0][4] / wall[1][4]);
    checked = operation->run(na, nb, exponent, parameter);
    equal(checked, expected);
    num2_destroy(&checked);
    num2_destroy(&na);
    num2_destroy(&nb);
    num2_destroy(&exponent);
    mpz_clears(a, b, expected, scratch, gcd, NULL);
}

/* Retain every primitive-family case and both clocks across 64 through 512 input bits. */
int main(int argc, char **argv)
{
    const char *milliseconds = getenv("NUMBER2_BENCH_MIN_MS");
    if (milliseconds) {
        char *end;
        unsigned long duration = strtoul(milliseconds, &end, 10);
        require(*milliseconds && !*end && duration >= 1 && duration <= 1000);
        minimum_cpu_seconds = (double)duration / 1000;
    }
    printf("# GMP %s; nine alternating paired samples; calibration %.0f ms; no samples dropped\n",
           gmp_version, minimum_cpu_seconds * 1000);
    bool scoped = getenv("NUMBER2_BENCH_SCOPE") != NULL;
    num2_scope_t *scope = scoped ? num2_scope_enter() : NULL;
    require(!scoped || scope);
    const size_t words[] = {1, 2, 4, 8};
    bool selected = false;
    require(argc <= 3);
    size_t chosen_words = 0;
    if (argc == 3) {
        char *end;
        unsigned long width = strtoul(argv[2], &end, 10);
        require(*argv[2] && !*end && width >= 1 && width <= 512);
        chosen_words = (size_t)width;
    }
    /* Optional developer selection scans the bounded benchmark catalogue, never numerical data. */
    for (size_t i = 0; i < sizeof(operations) / sizeof(*operations); ++i) {
        if (argc >= 2 && strcmp(argv[1], operations[i].name))
            continue;
        selected = true;
        if (chosen_words)
            measure(&operations[i], chosen_words);
        else
            for (size_t j = 0; j < sizeof(words) / sizeof(*words); ++j)
                measure(&operations[i], words[j]);
    }
    require(selected);
    fprintf(stderr, "Consumed family checksum: %zu\n", checksum);
    num2_scope_leave(&scope);
    return 0;
}
