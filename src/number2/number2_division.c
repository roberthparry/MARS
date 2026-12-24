/**
 * @file number2_division.c
 * @brief Signed division rounding, exact quotients and integer congruence queries.
 *
 * Every operation uses the registered integer arithmetic rather than a second
 * representation. Multi-output calls commit atomically, including input aliases. Shared controlled
 * word movement also supports prevalidated floating scratch without constructing numerical owners.
 */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "number2-t.h"
#define MARS_NUMBER2_INTEGER_INTERNAL_ACCESS
#include "number2_integer_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMZ_DIVIDE_INTERNAL_ACCESS
#include "numz_divide.h"
#define MARS_NUMZ_WORDS_INTERNAL_ACCESS
#include "numz_words.h"
#define MARS_NUMZ_SHIFT_INTERNAL_ACCESS
#include "numz_shift.h"

#if defined(MARS_NUMBER2_SHIFT_NATIVE)
typedef void (*right_span_kernel_t)(uint64_t *, const uint64_t *, size_t, unsigned);

/* Loader admission avoids feature queries inside numerical loops and preserves the baseline on older CPUs. */
static right_span_kernel_t right_span_resolve(void)
{
    __builtin_cpu_init();
    return __builtin_cpu_supports("avx2") ? numz_shift_right_words_discard_avx2 : numz_shift_right_words_discard;
}

/* Proved floating spans enter the selected complete native kernel directly. */
void num2_integer_shift_right_span(uint64_t *, const uint64_t *, size_t, unsigned)
    __attribute__((ifunc("right_span_resolve")));
#else
/* Proved finite rounding plans borrow the same selected word movement without repeated validation. */
void num2_integer_shift_right_span(uint64_t *output, const uint64_t *input, size_t count, unsigned bits)
{
    numz_shift_right_words_discard(output, input, count, bits);
}
#endif

/* Reuse selected word shifts while exposing exact guard/sticky information to finite precision rounding. */
size_t num2_integer_shift_right_words(uint64_t *output, const number2_integer_view_t *input, size_t dropped,
                                      bool *guard, bool *sticky)
{
    if (!input || (input->count && !input->words) || (!output && dropped / 64 < input->count)) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    if (guard)
        *guard = dropped && (dropped - 1) / 64 < input->count &&
                 ((input->words[(dropped - 1) / 64] >> ((dropped - 1) % 64)) & 1);
    if (sticky) {
        size_t below = dropped ? dropped - 1 : 0, whole = below / 64;
        size_t readable = whole < input->count ? whole : input->count;
        *sticky = false;
        for (size_t i = 0; i < readable && !*sticky; ++i)
            *sticky = input->words[i] != 0;
        unsigned bits = below % 64;
        if (bits && whole < input->count)
            *sticky |= (input->words[whole] & ((UINT64_C(1) << bits) - 1)) != 0;
    }
    size_t whole = dropped / 64;
    if (whole >= input->count)
        return 0;
    size_t count = input->count - whole;
    unsigned bits = dropped % 64;
    if (bits) {
        const uint64_t *source = input->words + whole;
        if (!(source[count - 1] >> bits)) {
            --count;
            if (!count)
                return 0;
            /* The removed high output word is zero, but its source still contributes to the new
             * last word. Capture that join before an allowed downward alias overwrites the input. */
            uint64_t high = source[count - 1] >> bits | source[count] << (64 - bits);
            numz_shift_right_words_discard(output, source, count, bits);
            output[count - 1] = high;
        } else
            numz_shift_right_words_discard(output, source, count, bits);
    } else
        memmove(output, input->words + whole, count * sizeof(uint64_t));
    return count;
}

/* Already validated floating spans share the movement kernel without rebuilding or rechecking views. */
size_t num2_integer_shift_left_span(uint64_t *output, const uint64_t *input, size_t count, size_t added)
{
    if (!count)
        return 0;
    size_t whole = added / 64, used = count + whole;
    unsigned bits = added % 64;
    if (whole)
        memset(output, 0, whole * sizeof(uint64_t));
    if (bits) {
        uint64_t carry = numz_shift_left_words(output + whole, input, count, bits);
        output[used] = carry;
        used += carry != 0;
    } else
        memcpy(output + whole, input, count * sizeof(uint64_t));
    return used;
}

/* The checked view interface retains its complete validation before entering the shared span kernel. */
size_t num2_integer_shift_left_words(uint64_t *output, const number2_integer_view_t *input, size_t added)
{
    if (!input || (input->count && (!input->words || !output))) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    if (!input->count)
        return 0;
    size_t whole = added / 64;
    unsigned bits = added % 64;
    if (input->count > SIZE_MAX - whole - (bits != 0) ||
        input->count + whole + (bits != 0) > SIZE_MAX / sizeof(uint64_t)) {
        errno = EOVERFLOW;
        return SIZE_MAX;
    }
    return num2_integer_shift_left_span(output, input->words, input->count, added);
}

/* Exact word quotients reuse the shared shift and division kernels with caller-owned output. */
size_t num2_integer_divide_word(uint64_t *output, const number2_integer_view_t *input, uint64_t divisor)
{
    if (!output || !input || (input->count && !input->words)) {
        errno = EINVAL;
        return SIZE_MAX;
    }
    if (!divisor) {
        errno = EDOM;
        return SIZE_MAX;
    }
    if (!input->count)
        return 0;
    if ((divisor & (divisor - 1)) == 0) {
        if (input->words[0] & (divisor - 1)) {
            errno = EDOM;
            return SIZE_MAX;
        }
        unsigned shift = (unsigned)__builtin_ctzll(divisor);
        if (shift)
            numz_shift_right_words_discard(output, input->words, input->count, shift);
        else
            memcpy(output, input->words, input->count * sizeof(uint64_t));
        return input->count - (output[input->count - 1] == 0);
    }
    if ((divisor & 1) && input->count > 2) {
        uint64_t inverse = numz_odd_inverse_bytes[(divisor & 255) / 2];
        for (unsigned bits = 8; bits < 64; bits *= 2)
            inverse *= 2 - divisor * inverse;
        uint64_t carry = 0;
        for (size_t i = 0; i < input->count; ++i) {
            uint64_t digit = (input->words[i] - carry) * inverse;
            unsigned __int128 product = (unsigned __int128)digit * divisor + carry;
            output[i] = digit;
            carry = product >> 64;
        }
        if (carry) {
            errno = EDOM;
            return SIZE_MAX;
        }
        return input->count - (output[input->count - 1] == 0);
    }
    numz_word_division_t result = numz_words_div_word(output, input->words, input->count, divisor);
    if (result.remainder) {
        errno = EDOM;
        return SIZE_MAX;
    }
    return result.quotient_count;
}

static unsigned __int128 native_magnitude(const number2_integer_view_t *view)
{
    return view->count ? (unsigned __int128)view->words[0] |
        (view->count == 2 ? (unsigned __int128)view->words[1] << 64 : 0) : 0;
}

static unsigned __int128 short_residue(const number2_integer_view_t *view, unsigned __int128 modulus)
{
    unsigned __int128 result;
    if (view->count <= 1 && !(modulus >> 64))
        result = view->count ? view->words[0] % (uint64_t)modulus : 0;
    else if (view->count <= 2)
        result = native_magnitude(view) % modulus;
    else if (!(modulus >> 64))
        result = numz_remainder_word(view->words, view->count, (uint64_t)modulus);
    else
        result = numz_remainder_pair(view->words, view->count, modulus);
    return view->negative && result ? modulus - result : result;
}

static int compare_magnitudes(const number2_integer_view_t *a, const number2_integer_view_t *b)
{
    if (a->count != b->count)
        return a->count < b->count ? -1 : 1;
    size_t i = a->count;
    while (i && a->words[i - 1] == b->words[i - 1])
        --i;
    return !i ? 0 : a->words[i - 1] < b->words[i - 1] ? -1 : 1;
}

/* Adjust borrowed scratch magnitudes before constructing either persistent result. */
static bool wide_divmod_round(const number2_integer_view_t *a, const number2_integer_view_t *b,
                              number2_round_t rounding, number2_t *quotient, number2_t *remainder)
{
    size_t na = a->count, nb = b->count, limit = SIZE_MAX / sizeof(uint64_t);
    if (nb > (limit - 4) / 2 || na > (limit - 4 - 2 * nb) / 2) {
        errno = EOVERFLOW;
        return false;
    }
    size_t required = 2 * na + 2 * nb + 4;
    uint64_t local[256], *storage = required <= 256 ? local : malloc(required * sizeof(*storage));
    if (!storage)
        return false;
    uint64_t *q = storage, *r = q + na + 1, *scratch = r + nb + 1;
    size_t nq = 0, nr;
    int comparison = compare_magnitudes(a, b);
    if (comparison < 0) {
        nr = na;
        if (na)
            memcpy(r, a->words, na * sizeof(*r));
    } else if (na == nb && (a->words[na - 1] >> 1) < b->words[nb - 1]) {
        q[0] = 1;
        nq = 1;
        nr = numz_words_sub_magnitude(r, a->words, b->words, na, nb);
    } else if (nb == 1) {
        numz_word_division_t divided = numz_words_div_word(q, a->words, na, b->words[0]);
        nq = divided.quotient_count;
        r[0] = divided.remainder;
        nr = r[0] != 0;
    } else {
        nq = numz_divide_magnitudes(q, r, a->words, na, b->words, nb, scratch, &nr);
    }
    bool negative = a->negative != b->negative, remainder_negative = a->negative;
    if (nr && ((rounding == NUMBER2_FLOOR && negative) || (rounding == NUMBER2_CEILING && !negative))) {
        if (nq)
            nq = numz_words_increment(q, q, nq);
        else {
            q[0] = 1;
            nq = 1;
        }
        nr = numz_words_sub_magnitude(r, b->words, r, nb, nr);
        remainder_negative = b->negative != (rounding == NUMBER2_CEILING);
    }
    *quotient = num2_integer_from_words(q, nq, negative);
    *remainder = num2_is_valid(*quotient) ? num2_integer_from_words(r, nr, remainder_negative) : (number2_t){0};
    if (storage != local)
        free(storage);
    return num2_is_valid(*quotient) && num2_is_valid(*remainder);
}

/* Apply the selected rounding rule before publishing the two independent results. */
int num2_divmod_round(number2_t a, number2_t b, number2_round_t rounding, number2_t *quotient, number2_t *remainder)
{
    if (!quotient || !remainder || quotient == remainder || rounding < NUMBER2_TRUNCATE ||
        rounding > NUMBER2_CEILING || (num2_payload(quotient) && num2_payload(quotient) == num2_payload(remainder))) {
        errno = EINVAL;
        return -1;
    }
    number2_t q = {0}, r = {0};
    number2_integer_view_t left, right;
    if (!num2_integer_borrow_pair(&a, &b, &left, &right) || !right.count) {
        errno = EINVAL;
        return -1;
    }
    if (left.count <= 2 && right.count <= 2) {
        unsigned __int128 numerator = native_magnitude(&left), denominator = native_magnitude(&right);
        unsigned __int128 quotient_value, remainder_value;
        if (right.count == 1 && left.count <= 1) {
            quotient_value = (uint64_t)numerator / (uint64_t)denominator;
            remainder_value = (uint64_t)numerator % (uint64_t)denominator;
        } else {
            quotient_value = numerator / denominator;
            remainder_value = numerator % denominator;
        }
        bool negative = left.negative != right.negative, remainder_negative = left.negative;
        bool adjust = remainder_value && ((rounding == NUMBER2_FLOOR && negative) ||
                                         (rounding == NUMBER2_CEILING && !negative));
        if (adjust) {
            ++quotient_value;
            remainder_value = denominator - remainder_value;
            remainder_negative = right.negative != (rounding == NUMBER2_CEILING);
        }
        q = num2_integer_from_u128(quotient_value, negative);
        r = num2_integer_from_u128(remainder_value, remainder_negative);
        goto commit;
    }
    bool negative = left.negative != right.negative;
    bool adjust_zero = left.count && ((rounding == NUMBER2_FLOOR && negative) ||
                                     (rounding == NUMBER2_CEILING && !negative));
    if (!adjust_zero && compare_magnitudes(&left, &right) < 0) {
        q = num2_create_from_long(0);
        r = num2_clone(a);
        goto commit;
    }
    (void)wide_divmod_round(&left, &right, rounding, &q, &r);
commit:
    if (!num2_is_valid(q) || !num2_is_valid(r)) {
        num2_destroy(&q);
        num2_destroy(&r);
        return -1;
    }
    num2_destroy(quotient);
    num2_destroy(remainder);
    *quotient = q;
    *remainder = r;
    return 0;
}

#if !defined(MARS_NUMBER2_OWNED_ENTRY_NATIVE)
/* Reject inexact division rather than silently discarding a remainder. */
number2_t num2_divexact(number2_t dividend, number2_t divisor)
{
    return numz_divexact_checked_owned(dividend, divisor);
}
#endif

/* Zero divides only zero, consistently with the mathematical divisibility relation. */
static bool divisible_views(const number2_integer_view_t *a, const number2_integer_view_t *b)
{
    if (!b->count || !a->count)
        return !a->count;
    if (a->count < b->count)
        return false;
    /* If the magnitude quotient is below two, equality is the only non-zero multiple. */
    if (a->count == b->count && (a->words[a->count - 1] >> 1) < b->words[b->count - 1])
        return compare_magnitudes(a, b) == 0;
    if (b->count <= 2)
        return short_residue(a, native_magnitude(b)) == 0;
    if (a->count == b->count && (b->words[0] & 1)) {
        uint64_t inverse = numz_odd_inverse_bytes[(b->words[0] & 255) / 2];
        for (unsigned i = 0; i < 3; ++i)
            inverse *= 2 - b->words[0] * inverse;
        uint64_t quotient = a->words[0] * inverse;
        if (!quotient)
            return false;
        uint64_t carry = 0;
        for (size_t i = 0; i < b->count; ++i) {
            unsigned __int128 product = (unsigned __int128)b->words[i] * quotient + carry;
            if ((uint64_t)product != a->words[i])
                return false;
            carry = (uint64_t)(product >> 64);
        }
        return carry == 0;
    }
    number2_t quotient = {0}, remainder = {0};
    bool valid = wide_divmod_round(a, b, NUMBER2_TRUNCATE, &quotient, &remainder);
    bool result = valid && num2_is_zero(remainder);
    num2_destroy(&quotient);
    num2_destroy(&remainder);
    return result;
}

/* Test borrowed magnitudes without retaining a quotient when a word determines it. */
bool num2_is_divisible(number2_t number, number2_t divisor)
{
    number2_integer_view_t a, b;
    return num2_integer_borrow_pair(&number, &divisor, &a, &b) && divisible_views(&a, &b);
}

/* Congruence modulo zero means equality; otherwise compare the residue of the difference. */
bool num2_is_congruent(number2_t left, number2_t right, number2_t modulus)
{
    number2_integer_view_t a, b, m;
    if (!num2_integer_borrow_pair(&left, &right, &a, &b) ||
        !num2_integer_borrow(&modulus, &m))
        return false;
    if (!m.count)
        return num2_eq(left, right);
    /* Equal signs make the absolute one-word difference exact without a carry.
     * A difference below the modulus is congruent only when it is zero. */
    if (m.count == 1 && a.count <= 1 && b.count <= 1 && a.negative == b.negative) {
        uint64_t av = a.count ? a.words[0] : 0, bv = b.count ? b.words[0] : 0;
        uint64_t difference = av >= bv ? av - bv : bv - av, divisor = m.words[0];
        return difference < divisor ? difference == 0 : difference % divisor == 0;
    }
    if (b.words == m.words && b.count == m.count)
        return divisible_views(&a, &m);
    if (m.count <= 2) {
        unsigned __int128 magnitude = native_magnitude(&m);
        return short_residue(&a, magnitude) == short_residue(&b, magnitude);
    }
    number2_t difference = num2_sub(left, right);
    bool result = num2_is_divisible(difference, modulus);
    num2_destroy(&difference);
    return result;
}

/* Keep the product exact before accumulating it through the ordinary arithmetic dispatch. */
number2_t num2_addmul(number2_t accumulator, number2_t left, number2_t right)
{
    number2_t product = num2_mul(left, right), result = num2_add(accumulator, product);
    num2_destroy(&product);
    return result;
}

/* Keep the product exact before subtracting it through the ordinary arithmetic dispatch. */
number2_t num2_submul(number2_t accumulator, number2_t left, number2_t right)
{
    number2_t product = num2_mul(left, right), result = num2_sub(accumulator, product);
    num2_destroy(&product);
    return result;
}
