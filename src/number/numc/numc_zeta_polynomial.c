/**
 * @file numc_zeta_polynomial.c
 * @brief Guarded coefficient generations and contribution-scaled Horner tails for zeta.
 *
 * Bernoulli-weighted rising factorials and their analytic derivatives depend on the exponent, independently
 * of the shift. Indexed four-way sets retain immutable generations within sixty-four MiB of significands.
 * Positive-real value-only construction uses one quadratic product per row and omits slope storage.
 * Bounded exponents with positive real part also share a coupled quadratic value/slope recurrence.
 * A common remainder bound limits construction and cache admission; shortened coefficient precisions
 * are checked against every new endpoint. Identical captured points can reuse a wider guarded generation
 * while their Horner operations retain independently selected working budgets.
 * Large Horner stages at integral real endpoints use exact word division, avoiding long reciprocal products.
 * Endpoint-dependent Horner work still executes on every call. Analytic remainder majorants select the degree;
 * Cartesian endpoints retain the positive-sector angular bound and use contribution-scaled complex products.
 * the owning coordinator retains its independently widened agreement rather than weakening its acceptance.
 * Cached owners are released during late module teardown, after ordinary finalisers finish.
 */
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_ZETA_INTERNAL_ACCESS
#include "number_zeta.h"
#define MARS_NUMC_ZETA_INTERNAL_ACCESS
#include "numc_zeta.h"

typedef struct _polynomial_bank_t {
    _Atomic unsigned references;
    size_t working;
    size_t retained_bytes;
    unsigned count;
    numf_t *key[2];
    numc_zeta_pair_t *values, *slopes;
} polynomial_bank_t;

typedef struct {
    const numc_zeta_pair_t *source;
    uint64_t hash;
    size_t working;
    long decay;
    long denominator_base;
    unsigned source_bound;
    __int128 base, logarithm_top;
    bool differentiated;
    bool sector;
} tail_request_t;

enum { POLYNOMIAL_SETS = 64, POLYNOMIAL_WAYS = 4, POLYNOMIAL_SLOTS = POLYNOMIAL_SETS * POLYNOMIAL_WAYS };
static polynomial_bank_t *banks[POLYNOMIAL_SETS][POLYNOMIAL_WAYS];
static unsigned replacement[POLYNOMIAL_SETS], bank_clock;
static size_t retained_bytes;
static pthread_mutex_t bank_lock = PTHREAD_MUTEX_INITIALIZER;

static bool valid(const numc_zeta_pair_t *pair)
{
    return pair->part[0] != NULL;
}

static __int128 magnitude(const numc_zeta_pair_t *pair)
{
    __int128 real = numf_top(pair->part[0]), imaginary = pair->part[1] ? numf_top(pair->part[1]) : INT64_MIN;
    __int128 top = real > imaginary ? real : imaginary;
    return top == INT64_MIN ? INT64_MIN : top + 1;
}

static __int128 product_bound(__int128 a, __int128 b)
{
    return a == INT64_MIN || b == INT64_MIN ? INT64_MIN : a + b;
}

static __int128 sum_bound(__int128 a, __int128 b)
{
    if (a == INT64_MIN) return b;
    if (b == INT64_MIN) return a;
    return (a > b ? a : b) + 1;
}

static unsigned length(unsigned value)
{
    return value ? sizeof(unsigned) * CHAR_BIT - (unsigned)__builtin_clz(value) : 0;
}

/* Endpoint-dependent attenuation selects coefficient work, with independent margin on cache reuse. */
static size_t coefficient_precision(const tail_request_t *request, unsigned index, __int128 top, unsigned guard)
{
    __int128 base = product_bound(request->base, 1 - request->decay / 256);
    __int128 needed = (__int128)request->working + top + base -
                      (__int128)(2 * index) * request->decay / 256 + guard;
    if (needed < 64) return 64;
    return needed > (__int128)request->working + 64 ? request->working + 64 : (size_t)needed;
}

/* Dropping only whole low words retains at least the requested capture bits without allocation.
 * Each borrowed view remains local; no source word or owning object is changed. */
static void shorten_view(numf_view_t *view, size_t capture)
{
    if (!view->count || view->count > SIZE_MAX / 64) return;
    size_t bits = view->count * 64 - (unsigned)__builtin_clzll(view->words[view->count - 1]);
    size_t drop = bits > capture ? (bits - capture) / 64 : 0;
    __int128 scale = (__int128)view->scale + (__int128)drop * 64;
    if (!drop || scale > INT64_MAX) return;
    view->words += drop; view->count -= drop;
    view->scale = (int64_t)scale; view->precision = bits - drop * 64;
    view->qfloat = false;
}

/* The same omitted-term majorant governs construction, cache admission and final tail selection. */
static bool omitted_small(const polynomial_bank_t *bank, unsigned k, const tail_request_t *request)
{
    long denominator = request->denominator_base + 2 * (long)k;
    if (k < 2 || denominator <= 0) return false;
    unsigned divisor = length((unsigned)denominator) - 1;
    __int128 attenuation = (__int128)(2 * k - 1) * request->decay / 256;
    __int128 term = product_bound(magnitude(bank->values + k - 1), request->base);
    if (term != INT64_MIN) term -= attenuation;
    __int128 last = length(request->source_bound + 2 * k);
    __int128 remainder = product_bound(term, last);
    if (remainder != INT64_MIN) remainder -= divisor;
    /* In the complex endpoint's 1/16 sector, retain the angular majorant used by
     * the direct Hurwitz tail, plus eight bits for its stricter remainder target. */
    __int128 angular = request->sector ?
        (request->source_bound + 2 * k + 255) / 256 + (request->source_bound + 3) / 4 + 12 : 0;
    if (remainder != INT64_MIN) remainder += angular;
    __int128 derivative = INT64_MIN;
    if (request->differentiated) {
        __int128 slope = product_bound(magnitude(bank->slopes + k - 1), request->base);
        if (slope != INT64_MIN) slope -= attenuation;
        slope = sum_bound(slope, product_bound(term, request->logarithm_top));
        derivative = sum_bound(product_bound(slope, last), term);
        if (derivative != INT64_MIN) derivative -= divisor;
        derivative = sum_bound(derivative,
            product_bound(remainder,
                length(2u * (unsigned)(request->logarithm_top > 0 ? request->logarithm_top : 1) + 3u)));
        if (derivative != INT64_MIN) derivative += angular;
    }
    return remainder < 24 - (__int128)request->working && derivative < 24 - (__int128)request->working;
}

static unsigned degree(const polynomial_bank_t *bank, const tail_request_t *request)
{
    for (unsigned k = 1; k <= bank->count; ++k) {
        if (numf_precision(bank->values[k - 1].part[0]) < request->working + 64 &&
            numf_precision(bank->values[k - 1].part[0]) <
                coefficient_precision(request, k - 1, magnitude(bank->values + k - 1), 72)) return 0;
        if (omitted_small(bank, k, request)) return k;
    }
    return 0;
}

static void release(polynomial_bank_t *bank)
{
    if (!bank || atomic_fetch_sub_explicit(&bank->references, 1, memory_order_acq_rel) != 1) return;
    for (unsigned k = 0; k < bank->count; ++k) {
        numc_zeta_pair_clear(bank->values + k);
        if (bank->slopes) numc_zeta_pair_clear(bank->slopes + k);
    }
    numf_clear(bank->key, 2); free(bank->values); free(bank->slopes); free(bank);
}

static bool same(const polynomial_bank_t *bank, const numc_zeta_pair_t *source, size_t working, bool differentiated)
{
    return bank && (!differentiated || bank->slopes) && bank->working >= working &&
        bank->working - working <= 64 &&
        !numf_order(bank->key[0], source->part[0]) &&
        ((!bank->key[1] && !source->part[1]) || (bank->key[1] && source->part[1] &&
          !numf_order(bank->key[1], source->part[1])));
}

static bool escape(numc_zeta_pair_t *value)
{
    return numf_escape(value->part) && (!value->part[1] || numf_escape(value->part + 1));
}

typedef struct {
    const numc_zeta_pair_t *source;
    numc_zeta_pair_t rising, slope;
    numc_zeta_pair_t quadratic, difference, quadratic_slope;
    numf_t *factor, *increment;
    size_t precision;
    bool differentiated;
} rising_work_t;

static bool advance_linear(rising_work_t *work, unsigned index)
{
    for (unsigned j = 2 * index + 1; j <= 2 * index + 2; ++j) {
        numc_zeta_pair_t factor = numc_zeta_pair_shift(work->source, j, work->precision);
        numc_zeta_pair_t derivative_product = work->differentiated && valid(&factor) ?
            numc_zeta_pair_product(&work->slope, &factor, work->precision) : (numc_zeta_pair_t){0};
        numc_zeta_pair_t next_slope = valid(&derivative_product) ?
            numc_zeta_pair_binary(&derivative_product, &work->rising, NUMF_ADD, work->precision) :
            (numc_zeta_pair_t){0};
        numc_zeta_pair_t next_rising = valid(&factor) ?
            numc_zeta_pair_product(&work->rising, &factor, work->precision) : (numc_zeta_pair_t){0};
        bool ok = (!work->differentiated || valid(&next_slope)) && valid(&next_rising);
        numc_zeta_pair_clear(&factor); numc_zeta_pair_clear(&derivative_product);
        numc_zeta_pair_clear(&work->rising); numc_zeta_pair_clear(&work->slope);
        work->rising = next_rising; work->slope = next_slope;
        if (!ok) return false;
    }
    return true;
}

/* Positive factors avoid cancellation. Q_k=(s+2k-1)(s+2k) advances by4*s+8*k+2,
 * whose next difference is8. At most8192 steps propagate fewer than2^30 construction
 * ulps; the64 extra coefficient bits retain34 bits beyond the requested work budget. */
static bool advance_quadratic(rising_work_t *work, unsigned index)
{
    (void)index;
    numf_t *next = numf_binary(work->rising.part[0], work->factor, NUMF_MULTIPLY, work->precision);
    bool ok = next && numf_replace(&work->factor,
        numf_binary(work->factor, work->increment, NUMF_ADD, work->precision)) &&
        numf_replace(&work->increment, numf_with_long(work->increment, 8, NUMF_ADD, work->precision));
    if (ok) {
        numf_free(work->rising.part[0]); work->rising.part[0] = next;
    } else numf_free(next);
    return ok;
}

static bool prepare_quadratic(rising_work_t *work)
{
    const numf_t *source = work->source->part[0];
    numf_t *first = numf_with_long(source, 1, NUMF_ADD, work->precision);
    numf_t *second = first ? numf_with_long(source, 2, NUMF_ADD, work->precision) : NULL;
    work->factor = second ? numf_binary(first, second, NUMF_MULTIPLY, work->precision) : NULL;
    work->increment = work->factor ? numf_with_long(source, 4, NUMF_MULTIPLY, work->precision) : NULL;
    bool ok = work->increment && numf_replace(&work->increment,
        numf_with_long(work->increment, 10, NUMF_ADD, work->precision));
    numf_free(first); numf_free(second);
    return ok;
}

/* Positive real parts keep every factor away from zero. A bounded source norm and at most8192
 * steps keep accumulated difference errors within the existing64-bit construction surplus. */
static bool prepare_coupled(rising_work_t *work)
{
    numc_zeta_pair_t first = numc_zeta_pair_shift(work->source, 1, work->precision);
    numc_zeta_pair_t second = numc_zeta_pair_shift(work->source, 2, work->precision);
    if (valid(&first) && valid(&second))
        work->quadratic = numc_zeta_pair_product(&first, &second, work->precision);
    work->difference = numc_zeta_pair_with_long(work->source, 4, NUMF_MULTIPLY, work->precision);
    bool ok = valid(&work->difference) && numf_replace(work->difference.part,
        numf_with_long(work->difference.part[0], 10, NUMF_ADD, work->precision));
    if (ok && work->differentiated && valid(&first) && valid(&second))
        work->quadratic_slope = numc_zeta_pair_binary(&first, &second, NUMF_ADD, work->precision);
    numc_zeta_pair_clear(&first); numc_zeta_pair_clear(&second);
    return ok && valid(&work->quadratic) &&
           (!work->differentiated || valid(&work->quadratic_slope));
}

static bool advance_coupled(rising_work_t *work, unsigned index)
{
    (void)index;
    numc_zeta_pair_t next = numc_zeta_pair_product(&work->rising, &work->quadratic, work->precision);
    numc_zeta_pair_t slope = {0}, cross = {0};
    if (work->differentiated) {
        slope = numc_zeta_pair_product(&work->slope, &work->quadratic, work->precision);
        cross = numc_zeta_pair_product(&work->rising, &work->quadratic_slope, work->precision);
    }
    bool ok = valid(&next) && (!work->differentiated || (valid(&slope) && valid(&cross)));
    if (ok && work->differentiated) {
        numc_zeta_pair_t sum = numc_zeta_pair_binary(&slope, &cross, NUMF_ADD, work->precision);
        numc_zeta_pair_clear(&slope); slope = sum; ok = valid(&slope);
    }
    numc_zeta_pair_clear(&work->rising); work->rising = next;
    numc_zeta_pair_clear(&work->slope); work->slope = slope;
    numc_zeta_pair_clear(&cross);
    if (!ok) return false;
    next = numc_zeta_pair_binary(&work->quadratic, &work->difference, NUMF_ADD, work->precision);
    numc_zeta_pair_clear(&work->quadratic); work->quadratic = next;
    ok = valid(&next) && numf_replace(work->difference.part,
        numf_with_long(work->difference.part[0], 8, NUMF_ADD, work->precision));
    if (ok && work->differentiated) ok = numf_replace(work->quadratic_slope.part,
        numf_with_long(work->quadratic_slope.part[0], 4, NUMF_ADD, work->precision));
    return ok;
}

/* Only positive-real value coefficients use shortened construction. An88-bit propagated
 * margin exceeds the72-bit cache admission requirement, including a possible exponent carry.
 * Recurrence state remains at full precision; discarded coefficient bits never feed later rows. */
static numf_t *positive_coefficient(const rising_work_t *work, const numf_t *coefficient,
                                    const tail_request_t *request, unsigned index)
{
    __int128 top = product_bound(magnitude(&work->rising), numf_top(coefficient));
    size_t precision = coefficient_precision(request, index, top, 88);
    numf_view_t rising, factor;
    if (!numf_borrow(work->rising.part[0], &rising) || !numf_borrow(coefficient, &factor)) return NULL;
    shorten_view(&rising, precision + 64); shorten_view(&factor, precision + 64);
    return numf_binary_views(&rising, &factor, NUMF_MULTIPLY, precision);
}

static polynomial_bank_t *create(const tail_request_t *request)
{
    const numc_zeta_pair_t *source = request->source;
    size_t working = request->working;
    bool differentiated = request->differentiated;
    polynomial_bank_t *bank = calloc(1, sizeof(*bank));
    if (!bank) return NULL;
    atomic_init(&bank->references, 1);
    bank->working = working;
    unsigned count = (unsigned)working / 2 + 96;
    if (count > 8192) count = 8192;
    bank->values = calloc(count, sizeof(*bank->values));
    if (differentiated) bank->slopes = calloc(count, sizeof(*bank->slopes));
    bank->key[0] = numf_with_precision(source->part[0], numf_precision(source->part[0]));
    if (source->part[1]) bank->key[1] = numf_with_precision(source->part[1], numf_precision(source->part[1]));
    size_t precision = working + 64;
    rising_work_t work = {.source = source, .precision = precision, .differentiated = differentiated};
    work.rising = numc_zeta_pair_with_long(source, 1, NUMF_MULTIPLY, precision);
    if (differentiated) work.slope = numc_zeta_pair_small(1, precision);
    bool quadratic = !differentiated && !source->part[1] && !numf_signbit(source->part[0]) &&
                     !numf_is_zero(source->part[0]);
    bool coupled = !quadratic && numf_sign(source->part[0]) > 0 && request->source_bound <= 64;
    static bool (*const advances[])(rising_work_t *, unsigned) = {
        [0] = advance_linear,
        [1] = advance_quadratic,
        [2] = advance_coupled,
    };
    bool ok = bank->values && (!differentiated || bank->slopes) && bank->key[0] && valid(&work.rising) &&
              (!differentiated || valid(&work.slope)) && (!quadratic || prepare_quadratic(&work)) &&
              (!coupled || prepare_coupled(&work)) &&
              (!source->part[1] || bank->key[1]);
    for (unsigned c = 0; ok && c < 2; ++c) if (bank->key[c]) ok = numf_escape(bank->key + c);
    for (unsigned k = 0; ok && k < count; ++k) {
        const numf_t *coefficient = numf_zeta_coefficient(k + 1, precision);
        bank->count = k + 1;
        if (coefficient) {
            if (quadratic) bank->values[k].part[0] = positive_coefficient(&work, coefficient, request, k);
            else bank->values[k] = numc_zeta_pair_scale(&work.rising, coefficient, precision);
            if (differentiated) bank->slopes[k] = numc_zeta_pair_scale(&work.slope, coefficient, precision);
        }
        ok = valid(bank->values + k) && escape(bank->values + k) &&
             (!differentiated || (valid(bank->slopes + k) && escape(bank->slopes + k)));
        if (ok && omitted_small(bank, k + 1, request)) break;
        if (ok && k + 1 < count) ok = advances[coupled ? 2 : quadratic](&work, k);
    }
    numc_zeta_pair_clear(&work.rising); numc_zeta_pair_clear(&work.slope);
    numc_zeta_pair_clear(&work.quadratic); numc_zeta_pair_clear(&work.difference);
    numc_zeta_pair_clear(&work.quadratic_slope);
    numf_free(work.factor); numf_free(work.increment);
    if (!ok) { release(bank); return NULL; }
    unsigned coordinates = (source->part[1] ? 2u : 1u) * (differentiated ? 2u : 1u);
    bank->retained_bytes = ((precision + 63) / 64 + 2) * sizeof(uint64_t) * coordinates * bank->count;
    return bank;
}

static unsigned bank_slot(const tail_request_t *request, unsigned bucket)
{
    size_t working = request->working + bucket * 64;
    unsigned band = working < 512 ? 0 : working < 2048 ? 1 : working < 8192 ? 2 : 3;
    return band * 16 + ((unsigned)(request->hash ^ ((working >> 6) * UINT64_C(0x9e3779b97f4a7c15))) & 15u);
}

/* Two directly indexed four-way sets cover the permitted adjacent precision buckets. */
static polynomial_bank_t *retain_cached(const tail_request_t *request, unsigned *count)
{
    unsigned slots[] = {bank_slot(request, 0), bank_slot(request, 1)};
    for (unsigned probe = 0; probe < 2 * POLYNOMIAL_WAYS; ++probe) {
        polynomial_bank_t *bank = banks[slots[probe / POLYNOMIAL_WAYS]][probe % POLYNOMIAL_WAYS];
        if (!same(bank, request->source, request->working, request->differentiated)) continue;
        unsigned needed = degree(bank, request);
        if (!needed) continue;
        *count = needed;
        atomic_fetch_add_explicit(&bank->references, 1, memory_order_relaxed);
        return bank;
    }
    return NULL;
}

static polynomial_bank_t *acquire(const tail_request_t *request, unsigned *count)
{
    int status = pthread_mutex_lock(&bank_lock);
    if (status) { errno = status; return NULL; }
    polynomial_bank_t *old = retain_cached(request, count);
    if (old) {
        pthread_mutex_unlock(&bank_lock); return old;
    }
    pthread_mutex_unlock(&bank_lock);
    polynomial_bank_t *next = create(request);
    if (!next) return NULL;
    unsigned next_count = degree(next, request);
    status = pthread_mutex_lock(&bank_lock);
    if (status) { release(next); errno = status; return NULL; }
    old = retain_cached(request, count);
    if (old) {
        pthread_mutex_unlock(&bank_lock); release(next); return old;
    }
    *count = next_count;
    const size_t limit = 64 * 1024 * 1024;
    if (next->retained_bytes > limit) {
        pthread_mutex_unlock(&bank_lock);
        return next;
    }
    unsigned slot = bank_slot(request, 0), way = replacement[slot]++ % POLYNOMIAL_WAYS;
    polynomial_bank_t *retired[POLYNOMIAL_SLOTS + 1] = {0};
    unsigned removed = 0;
    if (banks[slot][way]) {
        retired[removed++] = banks[slot][way];
        retained_bytes -= banks[slot][way]->retained_bytes;
        banks[slot][way] = NULL;
    }
    /* Budget reclamation alone walks this fixed clock; active readers retain independent owners. */
    for (unsigned index = 0; retained_bytes + next->retained_bytes > limit && index < POLYNOMIAL_SLOTS; ++index) {
        unsigned victim = bank_clock++ % POLYNOMIAL_SLOTS;
        polynomial_bank_t **entry = &banks[victim / POLYNOMIAL_WAYS][victim % POLYNOMIAL_WAYS];
        if (!*entry) continue;
        retired[removed++] = *entry;
        retained_bytes -= (*entry)->retained_bytes;
        *entry = NULL;
    }
    banks[slot][way] = next;
    retained_bytes += next->retained_bytes;
    atomic_fetch_add_explicit(&next->references, 1, memory_order_relaxed);
    pthread_mutex_unlock(&bank_lock);
    for (unsigned index = 0; index < removed; ++index) release(retired[index]);
    return next;
}

static void __attribute__((destructor(101))) shutdown_banks(void)
{
    for (unsigned slot = 0; slot < POLYNOMIAL_SETS; ++slot)
        for (unsigned way = 0; way < POLYNOMIAL_WAYS; ++way) release(banks[slot][way]);
}

/* log2(endpoint)>decay/256. One full grid unit covers64-bit logarithm/conversion rounding,
 * so powers of a non-integral endpoint retain useful bounds rather than losing a bit at every factor. */
static bool decay_bound(const numf_t *endpoint, long *decay)
{
    numf_t *logarithm = numf_eval_work(NUMF_LOG2, endpoint, 64);
    if (!logarithm) return false;
    double trial = numf_to_double(logarithm);
    numf_free(logarithm);
    /* Factor-two headroom also covers the integer bound's explicit conversion to binary64. */
    if (!isfinite(trial) || trial < 1 || trial > (double)(LONG_MAX / 512)) { errno = ERANGE; return false; }
    *decay = (long)floor(trial * 256) - 1;
    return true;
}

/* A shortened stage's error is attenuated by x^j and the endpoint base before reaching the result.
 * Choose its budget from the actual operands' magnitude majorants, retaining64 extra absolute bits.
 * Each shortened multiply/add then contributes below2^(-working-63); at most8192 stages and the
 * final log(endpoint)<2^8 leave more than40 spare absolute bits. Unshortened steps keep the old
 * full work budget. Coefficient/input uncertainty and the analytic remainder policy are unchanged. */
static size_t horner_precision(const polynomial_bank_t *bank, unsigned index,
                                const numc_zeta_pair_t *polynomial, const numc_zeta_pair_t *derivative,
                                __int128 square_top, __int128 base_bound, long decay, bool differentiated,
                                size_t working)
{
    __int128 bound = sum_bound(magnitude(bank->values + index),
                                product_bound(magnitude(polynomial), square_top));
    if (differentiated) {
        __int128 slope = sum_bound(magnitude(bank->slopes + index),
                                    product_bound(magnitude(derivative), square_top));
        if (slope > bound) bound = slope;
    }
    if (bound == INT64_MIN) return 64;
    __int128 adjustment = bound + base_bound - (__int128)(2 * index) * decay / 256 + 64;
    if (adjustment >= 0) return working;
    __int128 bits = (__int128)working + adjustment;
    return bits < 64 ? 64 : (size_t)bits;
}

static bool horner_step(numc_zeta_pair_t *value, const numc_zeta_pair_t *coefficient,
                         const numf_t *square, const numf_t *one, const numf_t *zero,
                         uint64_t divisor, size_t precision, size_t working)
{
    numc_zeta_pair_t next = {0};
    /* Only attenuation-selected stages shorten operands. Keeping64 extra bits bounds each
     * added perturbation below2^(-working-120) after propagation, within the unchanged
     *2^(-working-63) stage allowance. Full-budget stages retain complete source views. */
    size_t capture = precision + 64 < working ? precision + 64 : SIZE_MAX;
    numf_view_t factor, unit;
    if (!numf_borrow(square, &factor) || !numf_borrow(one, &unit)) return false;
    shorten_view(&factor, capture);
    bool imaginary = value->part[1] || coefficient->part[1];
    for (unsigned c = 0; c < (imaginary ? 2u : 1u); ++c) {
        numf_view_t previous, constant;
        bool ok = numf_borrow(value->part[c] ? value->part[c] : zero, &previous) &&
                  numf_borrow(coefficient->part[c] ? coefficient->part[c] : zero, &constant);
        if (ok) {
            shorten_view(&previous, capture); shorten_view(&constant, capture);
            if (divisor && precision >= 1024) {
                /* The exact integer square replaces a rounded reciprocal. Eight quotient guards
                 * put the separate division rounding below the unchanged Horner-stage allowance.
                 * Short stages favour the fused product-sum's single allocation and rounding. */
                numf_view_t denominator = {.words = &divisor, .count = 1}, quotient_view;
                numf_t *quotient = numf_binary_views(&previous, &denominator, NUMF_DIVIDE, precision + 8);
                if (quotient && numf_borrow(quotient, &quotient_view))
                    next.part[c] = numf_binary_views(&quotient_view, &constant, NUMF_ADD, precision);
                numf_free(quotient);
            } else next.part[c] = numf_product_sum_views(&previous, &factor, &constant, &unit, false, precision);
        }
        if (!next.part[c]) { numc_zeta_pair_clear(&next); return false; }
    }
    if (next.part[1] && numf_top(next.part[1]) == INT64_MIN) { numf_free(next.part[1]); next.part[1] = NULL; }
    numc_zeta_pair_clear(value); *value = next;
    return true;
}

/* Both integer recognition and the final word-square check precede every narrowing conversion. */
static uint64_t endpoint_square(const numc_zeta_pair_t *endpoint)
{
    if (endpoint->part[1] || !numf_is_integer(endpoint->part[0])) return 0;
    double trial = numf_to_double(endpoint->part[0]);
    if (!isfinite(trial) || trial < 1 || trial > sqrt((double)LONG_MAX)) return 0;
    long integer = (long)trial;
    return integer > LONG_MAX / integer ? 0 : (uint64_t)integer * (uint64_t)integer;
}

/* Cartesian Horner uses the same contribution budget; surplus capture and product bits
 * put its extra rounding below the existing full-budget accumulation margin. */
static bool cartesian_horner_step(numc_zeta_pair_t *value, const numc_zeta_pair_t *coefficient,
                                   const numc_zeta_pair_t *square, size_t precision, size_t working)
{
    bool shortened = precision + 64 < working;
    numc_zeta_pair_t left = shortened ? numc_zeta_pair_shift(value, 0, precision + 64) : *value;
    numc_zeta_pair_t right = shortened ? numc_zeta_pair_shift(square, 0, precision + 64) : *square;
    numc_zeta_pair_t product = valid(&left) && valid(&right) ?
        numc_zeta_pair_product(&left, &right, precision + 8) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t next = valid(&product) ?
        numc_zeta_pair_binary(&product, coefficient, NUMF_ADD, precision) : (numc_zeta_pair_t){0};
    if (shortened) { numc_zeta_pair_clear(&left); numc_zeta_pair_clear(&right); }
    numc_zeta_pair_clear(&product);
    numc_zeta_pair_clear(value); *value = next;
    return valid(value);
}

/* Real and sector-bounded Cartesian endpoints share coefficient generations and degree admission. */
static int polynomial_tail(const numc_zeta_pair_t *source, const numc_zeta_pair_t *endpoint,
                               const numc_zeta_pair_t *endpoint_power, const numc_zeta_pair_t *logarithm,
                               size_t working, bool differentiated,
                               numc_zeta_pair_t *value, numc_zeta_pair_t *slope)
{
    if (working > 16384 || numf_top(endpoint->part[0]) < 2) return 0;
    long decay;
    if (!decay_bound(endpoint->part[0], &decay)) return -1;
    double real = numf_to_double(source->part[0]);
    double imaginary = source->part[1] ? numf_to_double(source->part[1]) : 0;
    tail_request_t request = {.source = source,
        .hash = numc_zeta_pair_hash(source, UINT64_C(0xcbf29ce484222325)),
        .working = working, .decay = decay, .denominator_base = (long)floor(real) - 2,
        .source_bound = (unsigned)ceil(fabs(real)) + (unsigned)ceil(fabs(imaginary)) + 2,
        .base = magnitude(endpoint_power), .logarithm_top = magnitude(logarithm),
        .differentiated = differentiated, .sector = endpoint->part[1] != NULL};
    unsigned count = 0;
    polynomial_bank_t *bank = acquire(&request, &count);
    if (!bank) return -1;
    if (!count) { release(bank); return 0; }
    numf_t *one = numf_small(1, working);
    numf_t *zero = numf_small(0, working);
    numc_zeta_pair_t unit = {{one, NULL}};
    numc_zeta_pair_t inverse = one ? numc_zeta_pair_quotient(&unit, endpoint, working) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t square = valid(&inverse) ?
        numc_zeta_pair_product(&inverse, &inverse, working) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t polynomial = numc_zeta_pair_small(0, working), derivative = {0};
    if (differentiated) derivative = numc_zeta_pair_small(0, working);
    bool ok = valid(&square) && zero && valid(&polynomial) && (!differentiated || valid(&derivative));
    __int128 base_bound = product_bound(magnitude(endpoint_power), magnitude(&inverse));
    uint64_t divisor = endpoint_square(endpoint);
    for (unsigned j = count; ok && j-- > 0;) {
        size_t precision = horner_precision(bank, j, &polynomial, &derivative,
                                             magnitude(&square), base_bound, decay, differentiated, working);
        if (square.part[1]) {
            ok = cartesian_horner_step(&polynomial, bank->values + j, &square, precision, working) &&
                 (!differentiated || cartesian_horner_step(&derivative, bank->slopes + j,
                                                             &square, precision, working));
        } else {
            ok = horner_step(&polynomial, bank->values + j, square.part[0], one, zero, divisor, precision, working) &&
                 (!differentiated || horner_step(&derivative, bank->slopes + j,
                                                   square.part[0], one, zero, divisor, precision, working));
        }
    }
    numc_zeta_pair_t base = ok ? numc_zeta_pair_product(endpoint_power, &inverse, working) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t result = valid(&base) ?
        numc_zeta_pair_product(&base, &polynomial, working) : (numc_zeta_pair_t){0};
    numc_zeta_pair_t result_slope = {0};
    if (valid(&result) && differentiated) {
        numc_zeta_pair_t logarithmic = numc_zeta_pair_product(&polynomial, logarithm, working);
        numc_zeta_pair_t difference = valid(&logarithmic) ?
            numc_zeta_pair_binary(&derivative, &logarithmic, NUMF_SUBTRACT, working) : (numc_zeta_pair_t){0};
        if (valid(&difference)) result_slope = numc_zeta_pair_product(&base, &difference, working);
        numc_zeta_pair_clear(&logarithmic); numc_zeta_pair_clear(&difference);
    }
    ok = valid(&result) && (!differentiated || valid(&result_slope));
    numf_free(one); numf_free(zero); numc_zeta_pair_clear(&inverse); numc_zeta_pair_clear(&square);
    numc_zeta_pair_clear(&polynomial); numc_zeta_pair_clear(&derivative); numc_zeta_pair_clear(&base);
    release(bank);
    if (!ok) { numc_zeta_pair_clear(&result); numc_zeta_pair_clear(&result_slope); return -1; }
    *value = result; *slope = result_slope;
    return 1;
}

/* Real endpoints retain their fused scalar Horner operations. */
int numc_zeta_polynomial_tail(const numc_zeta_pair_t *source, const numf_t *endpoint,
                               const numc_zeta_pair_t *endpoint_power, const numf_t *logarithm,
                               size_t working, bool differentiated,
                               numc_zeta_pair_t *value, numc_zeta_pair_t *slope)
{
    numc_zeta_pair_t point = {{(numf_t *)endpoint, NULL}}, log = {{(numf_t *)logarithm, NULL}};
    return polynomial_tail(source, &point, endpoint_power, &log, working, differentiated, value, slope);
}

/* The owning Hurwitz coordinator admits this narrow positive endpoint sector before requesting work. */
int numc_zeta_cartesian_tail(const numc_zeta_pair_t *source, const numc_zeta_pair_t *endpoint,
                               const numc_zeta_pair_t *endpoint_power, const numc_zeta_pair_t *logarithm,
                               size_t working, bool differentiated,
                               numc_zeta_pair_t *value, numc_zeta_pair_t *slope)
{
    if (numf_sign(endpoint->part[0]) <= 0) return 0;
    if (endpoint->part[1]) {
        numf_t *extent = numf_scaled(endpoint->part[1], 4, numf_signbit(endpoint->part[1]), working);
        if (!extent) return -1;
        bool admitted = numf_order(endpoint->part[0], extent) >= 0;
        numf_free(extent);
        if (!admitted) return 0;
    }
    return polynomial_tail(source, endpoint, endpoint_power, logarithm, working, differentiated, value, slope);
}
