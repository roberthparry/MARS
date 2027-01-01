/**
 * @file number_oracle_internal.h
 * @brief Declaration-only access to archived numerical kernels for optional reference verification.
 *
 * These benchmark-only declarations retain the original regression coverage for the archived oracle.
 * Active numerical results use number-t.h; no installed library includes or links these reference facilities.
 * Define MARS_NUMBER_REFERENCE_INTERNAL_ACCESS immediately before this header.
 */
#ifndef MARS_NUMBER_ORACLE_INTERNAL_H
#define MARS_NUMBER_ORACLE_INTERNAL_H
#if !defined(MARS_NUMBER_REFERENCE_INTERNAL_ACCESS)
#error "Private reference header requires MARS_NUMBER_REFERENCE_INTERNAL_ACCESS."
#endif

#include <mpc.h>
#include <stdbool.h>
#include <stddef.h>

#include "legacy_number-t.h"

/**
 * @brief Prepare a known long prefix of even zeta and normalised Bernoulli coefficients.
 * @param count Number of coefficients, from 32 through 1024; zeta orders range from two through 2*count.
 * @param precision Requested relative bits, from 1024 through 16224.
 * @return True when the bounded cache contains the requested prefix; false for unsupported sizes, insufficient
 * cache space, non-finite conversion or a nearby cached prefix needing at most sixteen additional entries.
 * Ordinary requests remain available after either result. This operation uses an exact tangent-number recurrence and guarded
 * conversion. Local integers are released before return; no ownership transfers. Shared coefficient access is
 * serialised. Cache contents and precision upgrades remain valid after an incomplete reservation attempt.
 */
bool legacy_number_coefficient_zeta_prefix(size_t count, mpfr_prec_t precision);

/**
 * @brief Optionally prepare a long ordinary Bernoulli prefix from exact positive tangent numbers.
 * @param[in] count Number of even Bernoulli coefficients, from 32 to 1024.
 * @param[in] precision Requested coefficient precision in bits, from 1024 to 16224.
 * @return True when the complete prefix is ready. False for unsupported requests, a bounded-cache limit,
 * short growth better handled by ordinary extension, lock failure or non-finite conversion. Valid earlier
 * entries remain usable, and higher-precision entries are preserved. No pointers or ownership are transferred.
 * The shared cache is mutex-protected; this operation is thread-safe and retains at most the module cache limit.
 */
bool legacy_number_coefficient_bernoulli_prepare(size_t count, mpfr_prec_t precision);

/**
 * @brief Attempt the high-precision Lerch defining sum with finite weighted binomial blocks.
 * @param[out] out Caller-owned initialised MPC destination, unchanged if the attempt fails.
 * @param[in] argument Borrowed complex z, with modulus strictly below one.
 * @param[in] order Borrowed finite complex exponent s.
 * @param[in] offset Borrowed finite complex offset a, away from defining-series poles.
 * @param bits Required result precision in bits; supported attempts use 512 through 8192 bits.
 * @return True only when explicit series-tail and absolute roundoff bounds meet the requested accuracy;
 * false selects the ordinary defining series for unsupported parameters, allocation failure or exhausted bounds.
 * No input is modified. Bounded local moments are released within the call; no ownership transfers or new
 * persistent moment storage is introduced. A mutex protects one checked result (at most 16 KiB of significands),
 * keyed by exact arguments, signed branch-cut zeros and verified precision. Independent calls receive copies.
 */
bool legacy_number_lerch_blocks(mpc_ptr out, mpc_srcptr argument, mpc_srcptr order, mpc_srcptr offset, mpfr_prec_t bits);

/**
 * @brief Attempt a finite rational Lerch evaluation at order minus degree.
 * @param[out] out Caller-owned initialised MPC destination, unchanged on rejection or exhausted error bounds.
 * @param[in] argument Borrowed finite number representing z, with modulus at most fifteen sixteenths.
 * @param[in] offset Borrowed finite number representing a, with modulus at most sixteen.
 * @param degree Non-negative integer m, supported from zero through sixty-four.
 * @param target Required result precision in bits; guarded working precision must not exceed 65536 bits.
 * @return True after checking the polynomial's absolute arithmetic error against the final relative target;
 * false selects the ordinary series. Inputs are converted again at the guarded precision so exact rational
 * operands retain their accuracy. No ownership transfers; the caller clears out with mpc_clear(). All scratch
 * storage is local and released before return, with no retained state or additional synchronisation requirement.
 */
bool legacy_number_lerch_integer(mpc_ptr out, const legacy_number_t argument, const legacy_number_t offset,
                          unsigned degree, mpfr_prec_t target);

/**
 * @brief Copy zeta(n) from the bounded numeric coefficient cache at the output's precision.
 * @param[out] out Caller-owned initialised MPFR destination; its precision is preserved.
 * @param[in] order Integer n, at least two.
 * @return Zero on success; minus one on an invalid order or cache-lock failure. Invalid values become NaN.
 * @note Thread-safe copies retain no borrowed cache pointers. Bounds affect retention only; larger requests
 * are evaluated without caching. The destination remains caller-owned and is cleared with mpfr_clear().
 */
int legacy_number_coefficient_zeta(mpfr_ptr out, unsigned long order);

/**
 * @brief Copy the even Bernoulli coefficient B_(2k) at the output's working precision.
 * @param[out] out Caller-owned initialised MPFR destination; its precision is preserved.
 * @param[in] index Positive k, no larger than ULONG_MAX/2.
 * @return Zero on success; minus one on invalid input or cache-lock failure, with invalid values set to NaN.
 * @note Copies are protected by the shared cache mutex. No cache ownership is transferred; clear out normally.
 * Requests exceeding the bounded cache are calculated without retention.
 */
int legacy_number_coefficient_bernoulli(mpfr_ptr out, size_t index);

/**
 * @brief Copy the factorial-normalised coefficient B_(2k)/(2k)! for Euler–Maclaurin summation.
 * @param[out] out Caller-owned initialised MPFR destination, retained at its existing precision.
 * @param[in] index Positive k, no larger than ULONG_MAX/2.
 * @return Zero on success; minus one on invalid input or cache-lock failure. Invalid values become NaN.
 * @note Uses the same thread-safe bounded retention policy as the ordinary coefficients. The caller clears
 * out with mpfr_clear(); no cache entry or borrowed pointer escapes the call. Guarded even-prefix recurrence
 * shares inverse-factorial coefficients within that memory budget; larger requests retain direct evaluation.
 */
int legacy_number_coefficient_normalised(mpfr_ptr out, size_t index);

/**
 * @brief Copy a positive integer's natural logarithm at the destination precision.
 * @param[out] out Caller-owned initialised MPFR destination, whose precision is preserved.
 * @param[in] value Positive integer; zero is invalid and produces NaN.
 * @return Zero on success; minus one on invalid input or a cache-lock failure, with NaN in out.
 * Integer logarithms share the bounded thread-safe coefficient cache. Higher-precision entries supply rounded
 * copies for lower requests; oversized inputs or precisions are calculated without retention. The caller retains
 * out and clears it with mpfr_clear(); no cache storage or ownership escapes the call.
 */
int legacy_number_integer_logarithm(mpfr_ptr out, unsigned long value);

/**
 * @brief Attempt a finite shifted Dirichlet sum through bounded binomial blocks.
 * @param[out] sum Caller-owned initialised MPC destination selecting the finite sum's precision.
 * @param[out] derivative Optional distinct MPC destination at the same precision, receiving its order derivative.
 * @param[in] argument Borrowed finite complex exponent, of modulus at most sixteen.
 * @param[in] offset Borrowed shift with real part at least one quarter and modulus at most sixteen.
 * @param count Number of consecutive terms starting at offset, between 64 and 4096.
 * @return True after the finite expansion's absolute truncation and roundoff bounds pass; false selects the
 * caller's ordinary summation. Failed destinations are unchanged. Supported output precisions are 1024–8320 bits.
 * Inputs must not alias outputs. Temporary coefficients remain local; a mutex protects one bounded checked
 * finite sum keyed by exact arguments, signed zeros, term count and verified precision. No ownership transfers.
 */
bool legacy_number_zeta_shifted_sum(mpc_ptr sum, mpc_ptr derivative, mpc_srcptr argument, mpc_srcptr offset,
                             unsigned long count);

/**
 * @brief Evaluate the archived finite Dirichlet sum with an explicitly selected endpoint.
 * @param[out] sum Caller-owned initialised MPC destination receiving terms from one through endpoint minus one.
 * @param[out] derivative Optional distinct matching destination receiving the derivative in the exponent.
 * @param[in] argument Borrowed finite exponent, distinct from either output and valid throughout the call.
 * @param endpoint First omitted positive integer, at least two; the caller selects the convergence range.
 * @return Nothing; non-finite arithmetic propagates to the outputs and must be rejected by the caller.
 * Output precision selects the working precision. This finite sum requires a separately checked tail before
 * acceptance as a zeta value. Temporary storage is released internally; shared coefficient access is serialised.
 * No ownership transfers. Clear the caller-owned outputs with mpc_clear() after use.
 */
void legacy_number_zeta_finite_sum(mpc_ptr sum, mpc_ptr derivative, mpc_srcptr argument, unsigned long endpoint);

/**
 * @brief Add the Euler–Maclaurin integral, endpoint and Bernoulli tail to a finite zeta sum.
 * @param[in,out] sum Caller-owned initialised MPC accumulator containing the finite value sum.
 * @param[in,out] derivative Optional matching MPC accumulator containing the finite derivative in s.
 * @param[in] argument Borrowed exponent s; must not alias an accumulator.
 * @param[in] endpoint Borrowed first omitted base, on the principal logarithm branch; must not alias an accumulator.
 * @param[in] target Required result precision in bits; accumulators must have at least 128 extra working bits.
 * @param[in] budget Maximum number of Bernoulli corrections, at least four.
 * @param[in] guard Additional bits required by the absolute correction stopping check.
 * @return Zero after convergence, or minus one on exhausted corrections, non-finite arithmetic or coefficient failure.
 * Failed accumulators are unspecified and must not be accepted as results. The pole at s=1 receives signed infinity.
 * Both accumulators remain caller-owned and distinct, with identical precision; clear them with mpc_clear().
 * All per-call state is local; shared coefficient copies use the bounded thread-safe cache.
 */
int legacy_number_zeta_tail(mpc_ptr sum, mpc_ptr derivative, mpc_srcptr argument, mpc_srcptr endpoint,
                     mpfr_prec_t target, size_t budget, unsigned guard);

/**
 * @brief Attempt a zeta tail with checked, adaptively shortened rising-product state.
 * @param[in,out] sum Caller-owned initialised MPC finite-sum accumulator, unchanged on failure.
 * @param[in,out] derivative Optional distinct matching MPC derivative accumulator, unchanged on failure.
 * @param[in] argument Borrowed exponent; must not alias either accumulator.
 * @param[in] endpoint Borrowed first omitted base; must not alias either accumulator.
 * @param target Requested precision, supported from 1024 through 8192 bits.
 * @param budget Maximum Bernoulli corrections, supported up to 8192.
 * @param guard Additional absolute correction stopping-check bits.
 * @return True only after convergence and a successful propagated absolute-error check. False leaves both
 * outputs unchanged and requests the ordinary full-state tail. Accumulators require 128 through 512 guard bits
 * and remain caller-owned; release with mpc_clear(). All scratch storage is local; coefficient copies are thread-safe.
 */
bool legacy_number_zeta_tail_short(mpc_ptr sum, mpc_ptr derivative, mpc_srcptr argument, mpc_srcptr endpoint,
                            mpfr_prec_t target, size_t budget, unsigned guard);

/**
 * @brief Copy log(offset + index), reusing bounded logarithms for the most recently used exact offset.
 * @param[out] out Caller-owned initialised MPC destination, whose precision is preserved.
 * @param[in] offset Borrowed complex offset; must not alias out and remains valid throughout this call.
 * @param[in] index Non-negative integer shift.
 * @return Nothing; out receives the logarithm or the corresponding MPC non-finite value.
 * @note Thread-safe calls copy values; no cache pointer or ownership escapes. Offset changes release old entries.
 * Requests beyond retention limits, locking failures and non-finite logarithms use direct evaluation. Arithmetic
 * domain errors propagate as MPC non-finite values. The caller clears out normally with mpc_clear().
 */
void legacy_number_zeta_logarithm(mpc_ptr out, mpc_srcptr offset, unsigned long index);

/**
 * @brief Copy (offset+index)^(-exponent), retaining bounded exact-key Dirichlet powers between evaluations.
 * @param[out] out Initialised caller-owned MPC destination selecting precision; must not alias either key.
 * @param[in] offset Borrowed finite complex offset selecting the principal logarithm branch.
 * @param[in] exponent Borrowed finite complex exponent.
 * @param index Non-negative integer shift, used as a direct cache index when eligible.
 * @return Nothing; out receives the value or propagated non-finite arithmetic. Cache failures use direct evaluation.
 * Non-integral powers use guarded logarithm/exponential composition, sharing offset logarithms when orders change.
 * Integral orders and exceptional magnitudes retain direct MPC power evaluation and its signed-zero conventions.
 * The eight-MiB cache copies values under a mutex, retains at most one exact key pair and never exposes ownership.
 * Both keys remain valid throughout this call; the caller clears out normally. Independent calls are thread-safe.
 */
void legacy_number_dirichlet_power(mpc_ptr out, mpc_srcptr offset, mpc_srcptr exponent, unsigned long index);

/**
 * @brief Bound a complex modulus from above using |real| + |imag| and upward rounding.
 * @param[out] out Caller-owned initialised MPFR destination, distinct from both components of value.
 * @param[in] value Borrowed complex input, valid during this call.
 * @return Nothing; out receives the upper bound, with non-finite components propagated.
 * @note No allocation or ownership transfer occurs. NaNs and infinities propagate. Independent calls are
 * thread-safe. This conservative bound is for convergence checks, not a replacement for the mathematical modulus.
 */
void legacy_number_mpc_abs_upper(mpfr_ptr out, mpc_srcptr value);

/**
 * @brief Bound a complex modulus from below using max(|real|, |imag|) and downward rounding.
 * @param[out] out Caller-owned initialised MPFR destination, distinct from both components of value.
 * @param[in] value Borrowed complex input, valid during this call.
 * @return Nothing; out receives the lower bound, with non-finite components propagated.
 * @note No allocation or ownership transfer occurs. NaNs and infinities propagate. Independent calls are
 * thread-safe; clear out using mpfr_clear() when finished. Use this only where a conservative bound is sufficient.
 */
void legacy_number_mpc_abs_lower(mpfr_ptr out, mpc_srcptr value);

/**
 * @brief Try a checked product-tree sum of w^k/((a)_k*(b)_k), optionally weighted by power+2*k.
 * @param[out] out Initialised caller-owned MPC destination selecting working precision; may alias an input.
 * @param[in] a Borrowed first rising-factorial parameter, valid throughout the call.
 * @param[in] b Borrowed second rising-factorial parameter, valid throughout the call.
 * @param[in] w Borrowed series argument, valid throughout the call.
 * @param[in] power Optional borrowed derivative weight; NULL selects the unweighted sum.
 * @param target Required result precision in bits, with guard bits supplied by out's working precision.
 * @return True after proving the tail and roundoff bounds; false leaves out unchanged for a caller-owned fallback.
 * Supports bounded positive-real-part parameters and working precision 1024..16384 bits, with a higher crossover
 * for wholly real inputs. All scratch storage is released internally; independent calls are thread-safe.
 */
bool legacy_number_mpc_two_lower_series(mpc_ptr out, mpc_srcptr a, mpc_srcptr b, mpc_srcptr w,
                                  mpc_srcptr power, mpfr_prec_t target);

/**
 * @brief Multiply finite complex values using at most three real products within an absolute error budget.
 * @param[out] out Caller-owned initialised MPC destination; may alias either input.
 * @param[in] left Borrowed finite complex multiplicand.
 * @param[in] right Borrowed finite complex multiplier.
 * @param[in,out] scratch Four distinct initialised MPFR temporaries at out's precision, disjoint from all operands.
 * @return Nothing. Each component's absolute error is at most 16*2^(-p)*|left|_1*|right|_1 for precision p,
 * away from exponent underflow/overflow. Two real operands need one real product; exactly one needs two.
 * This is guarded series arithmetic, not correctly rounded MPC
 * multiplication, and does not promise signed-zero conventions. Only use inside an explicit absolute
 * roundoff allowance. No allocation or ownership transfer occurs; independent scratch storage is thread-safe.
 */
void legacy_number_mpc_mul_guarded(mpc_ptr out, mpc_srcptr left, mpc_srcptr right, mpfr_t *scratch);

/**
 * @brief Sum a finite right-half-plane reciprocal-power recurrence using polynomial blocks.
 * @param[out] out Caller-owned MPC destination, disjoint from base, at the guarded working precision.
 * @param[in,out] base Positive-real-part initial argument; advanced by the number of summed unit shifts.
 * @param[in] power Reciprocal power, from one to four.
 * @param[in] limit Required final argument modulus, from one to 65536; blocks may overshoot by fifteen shifts.
 * @return True on success, with out = sum((original_base+k)^(-power)). False for unsupported precision,
 * power, limit or argument, leaving both operands unchanged. Requires equal precisions in 640..32768 and
 * 128 caller-supplied guard bits for the polynomial and Newton-identity cancellation. No retained state or
 * ownership transfer occurs. Independent calls are thread-safe; release operands normally with mpc_clear().
 */
bool legacy_number_mpc_reciprocal_sum(mpc_ptr out, mpc_ptr base, unsigned power, unsigned long limit);

/**
 * @brief Sum a finite positive-real reciprocal-power recurrence using the guarded polynomial kernel.
 * @param[out] out Caller-owned MPFR destination, disjoint from base, at the guarded working precision.
 * @param[in,out] base Positive initial argument, advanced by the summed unit shifts.
 * @param[in] power Reciprocal power from one to four.
 * @param[in] limit Required final argument, from one to 65536; blocks may overshoot by fifteen shifts.
 * @return True on success; false leaves both operands unchanged for unsupported arguments or unequal
 * precisions outside 640..32768. The caller must supply 128 guard bits. No retained state or ownership
 * transfer occurs. Independent calls are thread-safe; release operands normally with mpfr_clear().
 */
bool legacy_number_mpfr_reciprocal_sum(mpfr_ptr out, mpfr_ptr base, unsigned power, unsigned long limit);

/**
 * @brief Conservatively test a scaled series term against a relative precision target using binary exponents.
 * @param[in] term_upper Caller-owned finite non-negative upper bound on the omitted term or tail.
 * @param[in] sum_lower Caller-owned finite non-negative lower bound on the absolute result scale.
 * @param[in] bits Positive required relative precision in bits.
 * @param[in] factor_bits Non-negative exponent bounding an additional multiplier by at most 2^factor_bits.
 * @return True only when the scaled upper bound is proved smaller than sum_lower times 2^(-bits).
 * A zero upper bound is accepted even with a zero scale. Invalid bounds, non-positive precision, exponent
 * overflow or an inconclusive comparison return false. No allocation, mutation or ownership transfer occurs;
 * both inputs remain valid throughout the call and independent calls are thread-safe.
 */
bool legacy_number_series_small(mpfr_srcptr term_upper, mpfr_srcptr sum_lower, mpfr_prec_t bits, unsigned factor_bits);

/**
 * @brief Evaluate the convergent Appell F1 series using a total-degree coefficient recurrence.
 * @param[out] out Initialised real destination; its precision selects the requested accuracy and it may alias an input.
 * @param[in] a Borrowed first upper parameter. @param[in] b1 Borrowed first variable's upper parameter.
 * @param[in] b2 Borrowed second variable's upper parameter. @param[in] c Borrowed lower parameter.
 * @param[in] x Borrowed first argument with absolute value below 0.95.
 * @param[in] y Borrowed second argument with absolute value below 0.95.
 * @return Zero after convergence, or -1 with NaN on an unsupported domain, singular denominator or exhausted guard.
 * Evaluation stays in real arithmetic. Shifted parameters preserve every input bit and permitted integer shift;
 * coefficient recurrences are periodically refreshed and directed exponent checks can only delay acceptance.
 * Bounded positive-real-part rising-factorial cases can shorten late coefficient state, propagating directed
 * absolute errors and retrying the full-precision recurrence if its final error check fails. Output precision
 * and distinct borrowed inputs remain unchanged; an aliased destination is written only after evaluation.
 * No ownership transfers; callers initialise and clear their own MPFR values. No shared mutable state is used.
 */
int legacy_number_mpfr_appell_F1(mpfr_ptr out, mpfr_srcptr a, mpfr_srcptr b1, mpfr_srcptr b2, mpfr_srcptr c,
                          mpfr_srcptr x, mpfr_srcptr y);

/**
 * @brief Evaluate complex Appell F1 at the destination's precision without nested summation.
 * @param[out] out Initialised complex destination; may alias any input.
 * @param[in] a Borrowed first upper parameter. @param[in] b1 Borrowed first variable's upper parameter.
 * @param[in] b2 Borrowed second variable's upper parameter. @param[in] c Borrowed lower parameter.
 * @param[in] x Borrowed first argument with modulus below 0.95.
 * @param[in] y Borrowed second argument with modulus below 0.95.
 * @param[in] rounding Final output rounding mode; guard calculations use nearest rounding.
 * @return Zero after convergence, or -1 with NaN on an unsupported domain, pole or exhausted numerical guard.
 * Compact dyadic parameters use exact quadratic ratio coefficients with a real denominator; other parameters
 * retain complex division. No input or output precision is narrowed by the compact representation.
 * Bounded positive-real-part rising-factorial cases can shorten late coefficient state under a directed
 * absolute-error check; an unsuccessful check retries full precision before writing an aliased destination.
 * All operands remain caller-owned and valid throughout the call; no internal storage escapes.
 */
int legacy_number_mpc_appell_F1(mpc_ptr out, mpc_srcptr a, mpc_srcptr b1, mpc_srcptr b2, mpc_srcptr c,
                         mpc_srcptr x, mpc_srcptr y, mpc_rnd_t rounding);

#endif
