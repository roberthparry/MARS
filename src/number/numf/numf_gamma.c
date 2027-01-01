/**
 * @file numf_gamma.c
 * @brief Native gamma-family work and positive-real log-gamma rounding enclosures.
 *
 * Shared native Stirling coefficients and balanced products handle shifted positive arguments.
 * Explicit absolute error bounds
 * retain cancellation near either log-gamma zero. All arithmetic belongs to the native numerical modules.
 * Cached owners remain valid for normal consumers and are released during final module shutdown.
 */
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "number-t.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_NUMF_ARITHMETIC_INTERNAL_ACCESS
#include "numf_arithmetic.h"
#define MARS_NUMF_MATHS_INTERNAL_ACCESS
#include "numf_maths.h"

typedef struct {
    number_t **blocks;
    size_t capacity;
} rising_row_t;

static pthread_mutex_t rising_lock = PTHREAD_MUTEX_INITIALIZER;
static rising_row_t **rising_rows;
static size_t rising_capacity;

/* Exact block rows have independent owners; final teardown is their sole shared-lifetime boundary. */
static void clear_rising_rows(void)
{
    for (size_t length = 0; length < rising_capacity; ++length) {
        rising_row_t *row = rising_rows[length];
        if (!row)
            continue;
        for (size_t block = 0; block < row->capacity; ++block) {
            number_t *terms = row->blocks[block];
            if (!terms)
                continue;
            for (size_t i = 0; i <= length; ++i)
                num_destroy(terms + i);
            free(terms);
        }
        free(row->blocks);
        free(row);
    }
    free(rising_rows);
    rising_rows = NULL;
    rising_capacity = 0;
}

static numf_t *rising_product(const numf_t *x, size_t start, size_t count, size_t precision)
{
    if (!count)
        return numf_small(1, precision);
    if (count == 1)
        return numf_with_long(x, (long)start, NUMF_ADD, precision);
    size_t half = count / 2;
    numf_t *left = rising_product(x, start, half, precision);
    numf_t *right = left ? rising_product(x, start + half, count - half, precision) : NULL;
    numf_t *result = right ? numf_binary(left, right, NUMF_MULTIPLY, precision) : NULL;
    numf_free(left);
    numf_free(right);
    return result;
}

/* The exact polynomial for a consecutive integer block is independent of its numerical argument.
 * Directly indexed length/block rows retain immutable coefficients after atomic publication. */
const number_t *numf_rising_block(size_t length, size_t block)
{
    pthread_mutex_lock(&rising_lock);
    const number_t *result = NULL;
    if (length >= rising_capacity) {
        size_t capacity = rising_capacity ? rising_capacity : 16;
        while (capacity <= length && capacity <= SIZE_MAX / 2)
            capacity *= 2;
        if (capacity <= length || capacity > SIZE_MAX / sizeof(*rising_rows)) {
            errno = EOVERFLOW;
            goto finish;
        }
        rising_row_t **replacement = realloc(rising_rows, capacity * sizeof(*rising_rows));
        if (!replacement)
            goto finish;
        memset(replacement + rising_capacity, 0, (capacity - rising_capacity) * sizeof(*replacement));
        rising_rows = replacement;
        rising_capacity = capacity;
    }
    if (!rising_rows[length])
        rising_rows[length] = calloc(1, sizeof(*rising_rows[length]));
    rising_row_t *row = rising_rows[length];
    if (!row)
        goto finish;
    if (block >= row->capacity) {
        size_t capacity = block + 1;
        if (capacity > SIZE_MAX / sizeof(*row->blocks)) {
            errno = EOVERFLOW;
            goto finish;
        }
        number_t **replacement = realloc(row->blocks, capacity * sizeof(*replacement));
        if (!replacement)
            goto finish;
        memset(replacement + row->capacity, 0, (capacity - row->capacity) * sizeof(*replacement));
        row->blocks = replacement;
        row->capacity = capacity;
    }
    if (row->blocks[block]) {
        result = row->blocks[block];
        goto finish;
    }
    number_t *terms = calloc(length + 1, sizeof(*terms));
    if (!terms)
        goto finish;
    terms[0] = num_clone(NUM_ONE);
    bool valid = num_is_valid(terms[0]);
    size_t start = length * block;
    for (size_t degree = 0; valid && degree < length; ++degree) {
        terms[degree + 1] = num_clone(terms[degree]);
        valid = num_is_valid(terms[degree + 1]);
        for (size_t i = degree; valid && i; --i) {
            number_t scaled = num_mul_long(terms[i], (long)(start + degree));
            number_t next = num_is_valid(scaled) ? num_add(scaled, terms[i - 1]) : (number_t){0};
            num_destroy(&scaled);
            num_destroy(terms + i);
            terms[i] = next;
            valid = num_is_valid(next);
        }
        if (valid) {
            number_t next = num_mul_long(terms[0], (long)(start + degree));
            num_destroy(terms);
            terms[0] = next;
            valid = num_is_valid(next);
        }
    }
    if (valid) {
        for (size_t i = 0; i <= length; ++i)
            terms[i] = num_scope_detach(terms[i]);
        row->blocks[block] = terms;
        result = terms;
    } else {
        for (size_t i = 0; i <= length; ++i)
            num_destroy(terms + i);
        free(terms);
    }
finish:
    pthread_mutex_unlock(&rising_lock);
    return result;
}

/* Narrow exact coefficients multiply shared x powers instead of repeating one full-width product
 * per recurrence factor. All terms are positive; its relative error remains below 4*count*u. */
static numf_t *rising_product_blocks(const numf_t *x, size_t count, size_t precision)
{
    size_t length = 2;
    while ((length + 1) <= count / (length + 1))
        ++length;
    numf_t **powers = calloc(length + 1, sizeof(*powers));
    if (!powers)
        return NULL;
    powers[1] = numf_with_precision(x, precision);
    numf_t *result = NULL;
    bool completed = false;
    for (size_t i = 2; powers[1] && i <= length; ++i) {
        powers[i] = numf_binary(powers[i / 2], powers[i - i / 2], NUMF_MULTIPLY, precision);
        if (!powers[i])
            goto finish;
    }
    if (!powers[1])
        goto finish;
    for (size_t block = 0; block < count / length; ++block) {
        const number_t *coefficients = numf_rising_block(length, block);
        numf_t *sum = coefficients ? numf_from_fraction(coefficients[0], NUM_ONE, precision) : NULL;
        for (size_t i = 1; sum && i < length; ++i) {
            number_integer_view_t exact;
            numf_view_t factor;
            if (!num_integer_borrow(coefficients + i, &exact) || !numf_borrow(powers[i], &factor)) {
                numf_free(sum);
                sum = NULL;
                break;
            }
            numf_view_t integer = {.words = exact.words, .count = exact.count, .precision = precision};
            numf_t *term = numf_binary_views(&factor, &integer, NUMF_MULTIPLY, precision);
            numf_t *next = term ? numf_binary(sum, term, NUMF_ADD, precision) : NULL;
            numf_free(term);
            numf_free(sum);
            sum = next;
        }
        if (sum && !numf_replace(&sum, numf_binary(sum, powers[length], NUMF_ADD, precision))) {
            numf_free(sum);
            sum = NULL;
        }
        if (!sum)
            goto finish;
        numf_t *next = result ? numf_binary(result, sum, NUMF_MULTIPLY, precision) : sum;
        if (result)
            numf_free(sum);
        numf_free(result);
        result = next;
        if (!result)
            goto finish;
    }
    if (count % length) {
        numf_t *tail = rising_product(x, count / length * length, count % length, precision);
        numf_t *next = tail && result ? numf_binary(result, tail, NUMF_MULTIPLY, precision) : NULL;
        numf_free(tail);
        numf_free(result);
        result = next;
    }
    completed = result != NULL;
finish:
    if (!completed) {
        numf_free(result);
        result = NULL;
    }
    numf_clear(powers, length + 1);
    free(powers);
    return result;
}

/* Read floor(x) only after establishing that its positive magnitude fits in an unsigned word. */
static uint64_t small_integral_part(const numf_view_t *x)
{
    if (x->scale >= 0)
        return x->words[0] << (unsigned)x->scale;
    uint64_t drop = 0u - (uint64_t)x->scale, whole = drop / 64;
    unsigned part = drop % 64;
    if (whole >= x->count)
        return 0;
    return x->words[whole] >> part |
           (part && whole + 1 < x->count ? x->words[whole + 1] << (64 - part) : 0);
}

/* The positive Stirling remainder is smaller than the first omitted term. For z>=q/4+8,
 * the retained terms with n<=q/2 decrease geometrically (ratio below 1/2). Their finite
 * coefficient/power errors and all rounded additions are bounded by O(q*u) times the
 * leading positive term. The rising product contributes fewer than 4*k*u relative
 * error, hence fewer than 8*k*u absolute error after its logarithm. The native
 * logarithm work kernel contributes at most 2^18*q*u*max(1,|log|). Including capture of
 * x, the two logarithms, arithmetic, cached constant and omitted tail gives the wider
 * absolute radius 2^(peak-q+21+ceil(log2(q+k+1))). The peak is taken BEFORE recurrence
 * subtraction, so cancellation near either log-gamma zero never shrinks this radius. */
static numf_t *positive_stirling_work(const numf_t *x, size_t precision, bool exponential, __int128 *error)
{
    numf_view_t input;
    if (!numf_borrow(x, &input) || !input.count || input.negative || !num_precision_valid(precision)) {
        errno = EDOM;
        return NULL;
    }
    if (precision > (size_t)LONG_MAX / 4 || precision > SIZE_MAX - 32) {
        errno = EOVERFLOW;
        return NULL;
    }
    if (input.count == 1 && input.words[0] == 1 && (input.scale == 0 || input.scale == 1))
        return numf_small(exponential ? 1 : 0, precision);
    if (exponential && input.count == 1 && input.words[0] == 1 && input.scale == -1) {
        const numf_t *cached = numf_constant_borrow(NUMF_CONST_SQRT_PI, precision);
        numf_t *root_pi = cached ? numf_with_precision(cached, precision) : NULL;
        if (root_pi && error)
            *error = numf_top(root_pi) - precision + 2;
        return root_pi;
    }
    size_t target = precision / 4 + 8, shift = 0;
    unsigned target_bits = 64u - (unsigned)__builtin_clzll(target);
    if (numf_top(x) <= target_bits) {
        uint64_t integer = small_integral_part(&input);
        shift = integer < target ? target - integer : 0;
    }
    numf_t *v[10] = {numf_with_long(x, (long)shift, NUMF_ADD, precision)};
    numf_t *result = NULL;
    if (!v[0] || !numf_replace(v + 1, numf_eval_work(NUMF_LOG, v[0], precision)) ||
        !numf_replace(v + 2, numf_scaled(v[0], 1, false, precision)) ||
        !numf_replace(v + 2, numf_with_long(v[2], -1, NUMF_ADD, precision)))
        goto finish;
    /* Transfer scaled owners explicitly: never release an already consumed slot through replace(). */
    v[2] = numf_scaled_take(v[2], -1, false);
    if (!v[2])
        goto finish;
    v[3] = numf_binary(v[2], v[1], NUMF_MULTIPLY, precision);
    if (!v[3] || !numf_replace(v + 3, numf_binary(v[3], v[0], NUMF_SUBTRACT, precision)))
        goto finish;
    const numf_t *constant = numf_constant_borrow(NUMF_CONST_LOG_SQRT_2PI, precision);
    if (!constant || !numf_replace(v + 3, numf_binary(v[3], constant, NUMF_ADD, precision)))
        goto finish;
    v[4] = numf_small(1, precision);
    v[5] = v[4] ? numf_binary(v[4], v[0], NUMF_DIVIDE, precision) : NULL;
    v[6] = v[5] ? numf_binary(v[5], v[5], NUMF_MULTIPLY, precision) : NULL;
    if (!v[6])
        goto finish;
    __int128 previous = INT64_MAX, leading_peak = numf_top(v[3]), tail_top = leading_peak - precision;
    unsigned __int128 factorial_bound = 0;
    for (size_t n = 1;; ++n) {
        if (n > precision / 2) {
            errno = ERANGE;
            goto finish;
        }
        if (n > 1) {
            size_t first = 2 * n - 3, second = first + 1;
            factorial_bound += first > 1 ? 64u - (unsigned)__builtin_clzll(first - 1) : 0;
            factorial_bound += 64u - (unsigned)__builtin_clzll(second - 1);
        }
        /* zeta(2n)<2 and (2*pi)^2>32 give |c_n|<4*(2n-2)!/32^n.
         * Multiplying by the current inverse power bounds the coefficient's contribution.
         * A 32-bit margin below the leading work ulp dominates all coefficient-rounding errors,
         * while powers and the accumulator retain full precision. */
        __int128 budget = (__int128)precision + (__int128)factorial_bound + 2 - 5 * (__int128)n +
                          numf_top(v[5]) - leading_peak + 32;
        size_t coefficient_precision = budget < 64 ? 64 : budget > precision ? precision : (size_t)budget;
        if (coefficient_precision > precision)
            coefficient_precision = precision;
        const numf_t *coefficient = numf_stirling_borrow(n, coefficient_precision);
        v[8] = coefficient ? numf_binary(coefficient, v[5], NUMF_MULTIPLY, precision) : NULL;
        if (!v[8])
            goto finish;
        __int128 top = numf_top(v[8]);
        if (top >= previous) {
            errno = ERANGE;
            goto finish;
        }
        if (top < tail_top)
            break;
        previous = top;
        if (!numf_replace(v + 3, numf_binary(v[3], v[8], NUMF_ADD, precision)) ||
            !numf_replace(v + 5, numf_binary(v[5], v[6], NUMF_MULTIPLY, precision)))
            goto finish;
        numf_free(v[8]);
        v[8] = NULL;
    }
    v[9] = precision >= 512 && shift >= 64 && input.count > 2 ?
        rising_product_blocks(x, shift, precision) : rising_product(x, 0, shift, precision);
    if (!v[9])
        goto finish;
    if (exponential) {
        /* Gamma(z)/product avoids log(product) followed by exponential cancellation. A
         * log-gamma absolute radius r gives relative exp error below 2r for r<1/4.
         * Product construction/division contributes below (8*k+2)*u. The wider leading
         * work-logarithm radius already covers these terms and exp reconstruction. */
        __int128 peak = numf_top(v[3]);
        if (peak < 0)
            peak = 0;
        v[7] = numf_eval_work(NUMF_EXP, v[3], precision);
        result = v[7] ? numf_binary(v[7], v[9], NUMF_DIVIDE, precision) : NULL;
        unsigned accumulation = 64u - (unsigned)__builtin_clzll(precision + shift + 1);
        if (result && error)
            *error = numf_top(result) + peak - precision + 24 + accumulation;
        goto finish;
    }
    if (!numf_replace(v + 9, numf_eval_work(NUMF_LOG, v[9], precision)))
        goto finish;
    __int128 peak = numf_top(v[3]), reconstruction = numf_top(v[9]);
    if (reconstruction > peak)
        peak = reconstruction;
    if (peak < 0)
        peak = 0;
    unsigned accumulation = 64u - (unsigned)__builtin_clzll(precision + shift + 1);
    if (error)
        *error = peak - precision + 21 + accumulation;
    result = numf_binary(v[3], v[9], NUMF_SUBTRACT, precision);
finish:
    numf_clear(v, 10);
    return result;
}

/* The bounded core needs one logarithm for the whole recurrence product. It returns its own
 * finite radius, independent of the requested work budget; wider callers retain Stirling work. */
static int compact_lgamma_work(const numf_t *x, size_t precision, numf_t **result, __int128 *error)
{
    if (precision > 256 || numf_top(x) > 7)
        return 0;
    size_t working = precision < 192 ? 192 : precision;
    size_t capture = precision <= 192 ? 128 : 192;
    numf_t *v[6] = {numf_with_precision(x, capture)};
    numf_view_t view;
    int status = -1;
    if (!v[0] || !numf_borrow(v[0], &view))
        goto finish;
    if (!view.count || view.negative) {
        status = 0;
        goto finish;
    }
    bool below_one = numf_top(v[0]) <= 0;
    size_t shift = below_one ? 0 : (size_t)small_integral_part(&view);
    if (shift)
        --shift;
    v[1] = numf_with_long(v[0], below_one ? 1 : -(long)shift, NUMF_ADD, capture);
    __int128 core_error = 0;
    status = v[1] ? numf_lgamma_core_fixed(v[1], working, v + 2, &core_error) : -1;
    if (status != 1)
        goto finish;
    if (below_one || shift) {
        v[3] = below_one ? numf_with_precision(v[0], working) : rising_product(v[1], 0, shift, working);
        __int128 grid_error = INT64_MIN;
        int grid_status = v[3] ? numf_log_wide_value_work(v[3], v + 4, &grid_error) : 0;
        if (grid_status < 0)
            goto failed;
        if (!grid_status)
            v[4] = v[3] ? numf_eval_work(NUMF_LOG, v[3], working) : NULL;
        v[5] = v[4] ? numf_binary(v[2], v[4], below_one ? NUMF_SUBTRACT : NUMF_ADD, working) : NULL;
        if (!v[5]) {
            status = -1;
            goto finish;
        }
        __int128 peak = numf_top(v[4]);
        if (peak < 0)
            peak = 0;
        unsigned accumulation = 64u - (unsigned)__builtin_clzll(working + shift + 1);
        __int128 logarithm_error = peak - working + 24 + accumulation;
        if (grid_error > logarithm_error)
            logarithm_error = grid_error;
        if (logarithm_error > core_error)
            core_error = logarithm_error;
    } else {
        v[5] = v[2];
        v[2] = NULL;
    }
    /* |psi(x)|<max(2/x,8) on this bounded positive interval. The incoming work capture and
     * the grid recapture both matter; wider internal arithmetic cannot restore original digits.
     * Argument reduction and reconstruction fit inside the same padded absolute bound. */
    __int128 top = numf_top(x) > 0 ? numf_top(x) : 0;
    size_t source_capture = precision < capture ? precision : capture;
    if (top - (__int128)source_capture + 4 > core_error)
        core_error = top - (__int128)source_capture + 4;
    *result = v[5];
    v[5] = NULL;
    *error = core_error + 2;
    goto finish;
failed:
    status = -1;
finish:
    numf_clear(v, 6);
    return status;
}

static numf_t *lgamma_positive_work(const numf_t *x, size_t precision, __int128 *error)
{
    numf_t *result = NULL;
    int compact = compact_lgamma_work(x, precision, &result, error);
    if (compact)
        return compact > 0 ? result : NULL;
    return positive_stirling_work(x, precision, false, error);
}


/* Preserve the exact fractional distance before multiplying by pi. The parity bit belongs to
 * floor(|x|), even when that integer is far too large for a native machine word. */
numf_t *numf_reflection_distance(const numf_t *x, size_t precision, bool *negative_gamma, bool *upper_half)
{
    numf_view_t view;
    if (!numf_borrow(x, &view) || !view.count || view.scale >= 0) {
        errno = EDOM;
        return NULL;
    }
    uint64_t drop = 0u - (uint64_t)view.scale, whole = drop / 64;
    unsigned part = drop % 64;
    bool odd = whole < view.count && ((view.words[whole] >> part) & 1);
    *negative_gamma = !odd;
    size_t count = whole >= view.count ? view.count : (size_t)whole + (part != 0);
    uint64_t local[128], *words = local;
    if (count > sizeof(local) / sizeof(*local)) {
        if (count > SIZE_MAX / sizeof(*words)) {
            errno = EOVERFLOW;
            return NULL;
        }
        words = malloc(count * sizeof(*words));
        if (!words)
            return NULL;
    }
    memcpy(words, view.words, count * sizeof(*words));
    if (whole < view.count && part)
        words[count - 1] &= (UINT64_C(1) << part) - 1;
    size_t capture = precision > view.precision ? precision : view.precision;
    numf_t *fraction = numf_from_words(words, count, view.scale, false, capture);
    if (words != local)
        free(words);
    if (upper_half)
        *upper_half = fraction && numf_top(fraction) >= 0;
    if (!fraction || numf_top(fraction) < 0)
        return fraction;
    numf_t *distance = numf_with_long(fraction, -1, NUMF_ADD, capture);
    numf_free(fraction);
    return numf_scaled_take(distance, 0, true);
}

/* Reflection is performed on a distance in (0,1/2], avoiding cancellation in sin(pi*x)
 * near an arbitrarily distant negative integer. The added source-capture radius accounts
 * for |x|/distance when an exact rational has first been rounded to the work precision. */
numf_t *numf_lgamma_value_work(const numf_t *x, size_t precision, bool *negative_gamma, __int128 *error)
{
    numf_view_t view;
    if (!numf_borrow(x, &view) || !view.count) {
        errno = EDOM;
        return NULL;
    }
    *negative_gamma = false;
    if (!view.negative && view.count == 1 && view.words[0] == 1 && (view.scale == 0 || view.scale == 1)) {
        *error = 5 - (__int128)precision;
        return numf_small(0, precision);
    }
    if (!view.negative)
        return lgamma_positive_work(x, precision, error);
    numf_t *v[7] = {numf_reflection_distance(x, precision, negative_gamma, NULL)};
    numf_t *result = NULL;
    const numf_t *pi = v[0] ? numf_constant_borrow(NUMF_CONST_PI, precision) : NULL;
    if (!pi || !numf_replace(v + 1, numf_binary(v[0], pi, NUMF_MULTIPLY, precision)) ||
        !numf_replace(v + 1, numf_eval_work(NUMF_SIN, v[1], precision)) ||
        !numf_replace(v + 1, numf_eval_work(NUMF_LOG, v[1], precision)))
        goto finish;
    v[2] = numf_scaled(x, 0, true, precision);
    v[3] = v[2] ? numf_eval_work(NUMF_LOG, v[2], precision) : NULL;
    __int128 base_error = 0;
    v[4] = v[3] ? lgamma_positive_work(v[2], precision, &base_error) : NULL;
    v[5] = v[4] ? numf_eval_work(NUMF_LOG, pi, precision) : NULL;
    if (!v[5])
        goto finish;
    __int128 peak = 0;
    for (unsigned i = 1; i <= 5; ++i) {
        if (i != 2 && numf_top(v[i]) > peak)
            peak = numf_top(v[i]);
    }
    __int128 loss = numf_top(x) - numf_top(v[0]);
    if (loss < 0)
        loss = 0;
    unsigned accumulated = 64u - (unsigned)__builtin_clzll(precision);
    *error = peak - precision + 23 + accumulated + loss;
    if (base_error + 2 > *error)
        *error = base_error + 2;
    if (!numf_replace(v + 5, numf_binary(v[5], v[3], NUMF_SUBTRACT, precision)) ||
        !numf_replace(v + 5, numf_binary(v[5], v[1], NUMF_SUBTRACT, precision)))
        goto finish;
    result = numf_binary(v[5], v[4], NUMF_SUBTRACT, precision);
finish:
    numf_clear(v, 7);
    return result;
}

/* Direct reflection avoids logarithms of the sine, input magnitude and gamma recurrence product.
 * The exact fractional reduction supplies both the sign and the near-pole capture amplification. */
static numf_t *gamma_negative_work(const numf_t *x, size_t precision, __int128 *error)
{
    bool negative;
    numf_t *v[6] = {numf_reflection_distance(x, precision, &negative, NULL)};
    numf_t *result = NULL;
    const numf_t *pi = v[0] ? numf_constant_borrow(NUMF_CONST_PI, precision) : NULL;
    if (!pi || !numf_replace(v + 1, numf_binary(v[0], pi, NUMF_MULTIPLY, precision)) ||
        !numf_replace(v + 1, numf_eval_work(NUMF_SIN, v[1], precision)))
        goto finish;
    v[2] = numf_scaled(x, 0, true, precision);
    __int128 gamma_error = 0;
    v[3] = v[2] ? positive_stirling_work(v[2], precision, true, &gamma_error) : NULL;
    v[4] = v[3] ? numf_binary(v[2], v[1], NUMF_MULTIPLY, precision) : NULL;
    if (!v[4] || !numf_replace(v + 4, numf_binary(v[4], v[3], NUMF_MULTIPLY, precision)))
        goto finish;
    result = numf_binary(pi, v[4], NUMF_DIVIDE, precision);
    if (result && negative)
        result = numf_scaled_take(result, 0, true);
    if (result) {
        __int128 radius = gamma_error - numf_top(v[3]) + precision;
        __int128 loss = numf_top(x) - numf_top(v[0]);
        if (loss < 0)
            loss = 0;
        __int128 reflection = loss + 20 + 64u - (unsigned)__builtin_clzll(precision);
        if (reflection > radius)
            radius = reflection;
        *error = numf_top(result) - precision + radius + 3;
    }
finish:
    numf_clear(v, 6);
    return result;
}

/* Gamma exponentiation carries the absolute log-gamma radius into its relative output radius. */
int numf_gamma_enclosed(const numf_t *x, bool logarithmic, size_t working, size_t precision, numf_t **result)
{
    if (!x || !result || working < 32 || working <= precision || !num_precision_valid(working) ||
        !num_precision_valid(precision)) {
        errno = EINVAL;
        return -1;
    }
    numf_view_t source;
    if (!numf_borrow(x, &source))
        return -1;
    /* A source conversion may round onto a pole; only the original source can prove a pole. */
    if (!source.count || (source.negative && source.scale >= 0))
        return 0;
    if (!logarithmic) {
        if (!source.negative && source.count == 1 && source.words[0] == 1 &&
            (source.scale == 0 || source.scale == 1)) {
            /* A rounded capture at 1 or 2 is not an exact source identity. In its work-ulp
             * neighbourhood |Gamma'|<4, so input capture and constant rounding fit inside
             * sixteen relative work ulps. Enclose that interval instead of discarding it. */
            numf_t *one = numf_small(1, working);
            int status = one ? numf_round_relative(one, 4, precision, result) : -1;
            numf_free(one);
            return status;
        }
        /* The bounded log-Gamma grid already encloses these positive sources. Reconstruct
         * Gamma from that enclosure rather than building a long shifted Stirling product.
         * The shared exponential radius below still decides final endpoint agreement; the
         * exact half identity keeps its existing cached square-root path. */
        bool half = source.count == 1 && source.words[0] == 1 && source.scale == -1;
        __int128 top = numf_top(x);
        bool compact = !source.negative && !half && precision <= 106 && working <= 192 && top >= -3 && top <= 7;
        if (!compact) {
            __int128 error = 0;
            numf_t *direct = source.negative ? gamma_negative_work(x, working, &error) :
                                              positive_stirling_work(x, working, true, &error);
            if (direct) {
                int status = numf_round_absolute(direct, error, precision, result);
                numf_free(direct);
                return status;
            }
            /* Only exponent overflow warrants the logarithmic reconstruction fallback. Allocation
             * and other failures retain their original error and never repeat partially failed work. */
            if (errno != EOVERFLOW)
                return -1;
        }
    }
    bool negative = false;
    __int128 error = 0;
    numf_t *work = numf_lgamma_value_work(x, working, &negative, &error);
    if (!work)
        return -1;
    if (logarithmic && negative) {
        numf_free(work);
        errno = EDOM;
        return -1;
    }
    __int128 allowance = 0;
    numf_t *approximation = work;
    if (!logarithmic) {
        /* Every exponential square amplifies factor error by at most two. With a work log
         * magnitude below 2^k the native reduction uses fewer than k+4 such squares. The
         * initial series and its arithmetic remain below 2^(k+18+bit_length(q)) work ulps. */
        __int128 exponential_error = numf_top(work) + 18 + 64u - (unsigned)__builtin_clzll(working);
        allowance = error + working + 3;
        if (exponential_error > allowance)
            allowance = exponential_error;
        approximation = numf_eval_work(NUMF_EXP, work, working);
        numf_free(work);
        if (!approximation)
            return -1;
        if (negative)
            approximation = numf_scaled_take(approximation, 0, true);
    }
    int status = 0;
    if (approximation && numf_top(approximation) != INT64_MIN)
        status = logarithmic ? numf_round_absolute(approximation, error, precision, result) :
            allowance >= 0 && allowance <= UINT_MAX ?
                numf_round_relative(approximation, (unsigned)allowance, precision, result) : 0;
    numf_free(approximation);
    return status;
}

/* Preserve the family's unrounded work and source-capture radius for finite Gamma quotients. */
numf_t *numf_gamma_value_work(const numf_t *x, size_t precision, __int128 *error)
{
    numf_view_t view;
    if (!x || !error || precision < 32 || !num_precision_valid(precision)) {
        errno = EINVAL;
        return NULL;
    }
    if (!numf_borrow(x, &view))
        return NULL;
    if (!view.count || (view.negative && view.scale >= 0)) {
        errno = EDOM;
        return NULL;
    }
    if (!view.negative && view.count == 1 && view.words[0] == 1 && (view.scale == 0 || view.scale == 1)) {
        *error = 5 - (__int128)precision;
        return numf_small(1, precision);
    }
    /* On a one-work-ulp neighbourhood of a bounded integer n>=3, |psi|<n and
     * |d(log Gamma)/dx|*|dx| < 2*n*n*u. Factorial rounding and the exponential
     * sensitivity fit inside 2^(2*bit_length(n)+5) relative working ulps. A capture
     * rounded onto n is therefore enclosed rather than silently treated as exact. */
    if (!view.negative && view.count == 1 && view.scale >= 0 &&
        view.scale < (int64_t)(sizeof(unsigned long) * CHAR_BIT) &&
        view.words[0] <= (ULONG_MAX >> view.scale)) {
        unsigned long integer = view.words[0] << view.scale;
        if (precision <= (ULONG_MAX - 16) / 2 && integer <= 2 * precision + 16) {
            number_t factorial = num_factorial(integer - 1);
            numf_t *result = num_is_valid(factorial) ? numf_from_fraction(factorial, NUM_ONE, precision) : NULL;
            num_destroy(&factorial);
            if (result)
                *error = numf_top(result) - precision + 5 + 2 * (64u - (unsigned)__builtin_clzll(integer));
            return result;
        }
    }
    numf_t *result = view.negative ? gamma_negative_work(x, precision, error) :
                                    positive_stirling_work(x, precision, true, error);
    if (result && !view.negative && view.count == 1 && view.words[0] == 1 && view.scale == -1)
        *error = numf_top(result) - precision + 5;
    return result;
}


/* Shared exact rising-factorial coefficients remain available until ordinary consumers finish. */
static void __attribute__((destructor(101))) shutdown_gamma(void)
{
    clear_rising_rows();
}
