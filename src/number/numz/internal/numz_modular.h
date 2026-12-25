/**
 * @file numz_modular.h
 * @brief Private exact modular inverses, modular powers and quadratic-symbol kernels.
 *
 * The modular number family and its differential tests share scalar operations
 * without exposing owning integer storage. Native quadratic-symbol entries use
 * the same bounded scalar interface. Ordinary callers use number-t.h.
 */
#pragma once
#if !defined(MARS_NUMZ_MODULAR_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_NUMZ_MODULAR_INTERNAL_ACCESS immediately before including numz_modular.h"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "number-t.h"

/**
 * @brief Compute the least non-negative modular inverse of an unsigned word.
 * @param value Input magnitude; reduced modulo modulus internally, never retained.
 * @param modulus Non-zero unsigned modulus; one defines the zero residue.
 * @param result Borrowed output pointer, changed only when an inverse exists.
 * @return True on success; false for zero modulus, NULL output or non-coprime inputs,
 * preserving the output. No allocation or retained state; independent calls are thread-safe.
 */
bool numz_modinv_word(uint64_t value, uint64_t modulus, uint64_t *result);

/**
 * @brief Raise a reduced native residue to an arbitrary-width exponent modulo an odd word.
 * @param base Non-negative residue strictly below modulus; not retained.
 * @param exponent Borrowed normalised exponent words, or NULL when exponent_count is zero.
 * @param exponent_count Significant exponent length; zero selects the unit residue.
 * @param modulus Positive odd word, including one.
 * @return Exact ordinary residue below modulus. Allocates nothing and has no failure path for valid inputs;
 * no state is retained and independent calls are thread-safe.
 */
uint64_t numz_powmod_word_odd(uint64_t base, const uint64_t *exponent, size_t exponent_count, uint64_t modulus);

/**
 * @brief Multiply two reduced double-word Montgomery residues exactly.
 * @param output Destination for two words; may equal either input exactly.
 * @param left Borrowed two-word residue below modulus; leading zero words are permitted.
 * @param right Borrowed two-word residue below modulus; may equal left for a square.
 * @param modulus Borrowed two-word odd positive modulus, with non-zero high word; unchanged on return.
 * @param inverse Negative inverse of the modulus's low word modulo 2^64.
 * @return Nothing; writes the two-word residue left*right*2^-128 modulo modulus.
 * Both backends perform fixed-width multiplication, cancellation and masked final selection,
 * without residue-dependent branches or memory addresses. This is not independent side-channel certification.
 * Allocates nothing and retains no state; independent spans may be processed concurrently.
 */
void numz_montgomery_pair(uint64_t *output, const uint64_t *left, const uint64_t *right,
                           const uint64_t *modulus, uint64_t inverse);

/**
 * @brief Restore a reduced double-word Montgomery residue to its ordinary representation.
 * @param output Destination for two words; may equal residue exactly.
 * @param residue Borrowed two-word residue strictly below modulus; leading zeroes are permitted.
 * @param modulus Borrowed positive odd two-word modulus with non-zero high word, disjoint from output.
 * @param inverse Negative inverse of the modulus's low word modulo 2^64.
 * @return Nothing; writes residue*2^-128 modulo modulus, without allocation or retained state.
 * Independent spans may be processed concurrently.
 */
void numz_montgomery_pair_exit(uint64_t *output, const uint64_t *residue,
                                const uint64_t *modulus, uint64_t inverse);

/**
 * @brief Cancel an exact bounded product into a reduced Montgomery residue.
 * @param output Disjoint destination for count words, borrowed for this call.
 * @param product Writable 2*count+1 words representing a value below modulus*2^(64*count), with the final word zero.
 * @param modulus Borrowed normalised positive odd modulus, disjoint from product and output.
 * @param count Positive significant modulus length.
 * @param inverse Negative inverse of the modulus's low word modulo 2^64.
 * @return Nothing; writes the reduced residue and destroys product's contents. No allocation, failure or retained
 * state occurs for valid spans; independent calls are thread-safe. Both implementations use a full-width schedule
 * and masked final selection, without product-dependent branches or memory addresses.
 */
void numz_montgomery_reduce(uint64_t *output, uint64_t *product, const uint64_t *modulus,
                             size_t count, uint64_t inverse);

/**
 * @brief Select one fixed-width power by scanning every entry with a full-width mask.
 * @param[out] output Disjoint storage for count words, with no normalisation or leading-zero removal.
 * @param powers Borrowed entries-by-count row-major table, unchanged and not retained.
 * @param count Positive public row width; all words are readable, including leading zeroes.
 * @param entries Positive public number of table entries.
 * @param digit Secret entry index strictly below entries; never used for an address or branch.
 * @return Nothing; writes the selected row. No allocation, failure or retained state occurs for valid spans.
 * Independent output spans and shared immutable tables permit concurrent calls.
 */
void numz_montgomery_select(uint64_t *output, const uint64_t *powers, size_t count,
                             unsigned entries, unsigned digit);

/**
 * @brief Bound scratch storage for exact powers modulo a positive odd magnitude.
 * @param base_count Significant base length, including zero.
 * @param modulus_count Positive significant modulus length.
 * @return Required scratch words, or SIZE_MAX if the word/byte bound overflows. Allocates nothing and retains no state.
 */
size_t numz_powmod_storage_words(size_t base_count, size_t modulus_count);

/**
 * @brief Compute an exact modular power with reusable Montgomery residues.
 * @param output Disjoint destination for modulus_count words, borrowed for this call.
 * @param base Borrowed normalised magnitude, or NULL when base_count is zero; never modified.
 * @param base_count Significant base length.
 * @param negative Whether the base is negative; zero is unsigned.
 * @param exponent Borrowed normalised non-negative exponent; NULL is allowed when exponent_count is zero.
 * @param exponent_count Significant exponent length; all bits are honoured without narrowing.
 * @param modulus Borrowed normalised positive odd modulus greater than one, unchanged on return.
 * @param modulus_count Significant modulus length.
 * @param workspace Disjoint borrowed scratch of numz_powmod_storage_words() words; contents are unspecified afterwards.
 * @return Normalised output length, including zero. Valid spans have no allocation or failure path; no storage is retained.
 * Inputs and scratch may not overlap the output or each other. Independent calls are thread-safe.
 */
size_t numz_powmod_odd_words(uint64_t *output, const uint64_t *base, size_t base_count, bool negative,
                             const uint64_t *exponent, size_t exponent_count,
                             const uint64_t *modulus, size_t modulus_count, uint64_t *workspace);

/**
 * @brief Borrow validated integer handles and materialise only the final odd-modulus power.
 * @param base Valid borrowed integer, including negative and zero values.
 * @param exponent Valid borrowed non-negative integer, unchanged on return.
 * @param modulus Valid borrowed positive odd integer, including one.
 * @return Independent exact non-negative result, released with num_destroy(), or invalid on allocation/size failure.
 * No input is consumed or retained. Independent operands may be processed concurrently.
 */
number_t numz_powmod_odd_owned(number_t base, number_t exponent, number_t modulus);

/**
 * @brief Evaluate quadratic reciprocity for an arbitrary word numerator and positive odd word denominator.
 * @param numerator Non-negative magnitude, including zero; captured without retaining storage.
 * @param denominator Positive odd magnitude, including one; checked by the caller.
 * @param parity Previously accumulated sign parity; only the low bit is significant.
 * @return Minus one, zero or one, including the supplied sign. No allocation, failure path or retained state
 * exists for valid inputs; independent calls are reentrant and use only baseline native instructions.
 */
int numz_jacobi_word_native(unsigned long numerator, unsigned long denominator, unsigned parity);

/**
 * @brief Evaluate binary Jacobi reciprocity on two captured native double-word magnitudes.
 * @param numerator Non-negative magnitude, including zero; not retained.
 * @param denominator Positive odd magnitude; no primality assumption is required.
 * @param parity Previously accumulated sign parity; only the low bit is significant.
 * @return Minus one, zero or one, including the supplied parity. The caller must validate the
 * denominator. No allocation, failure path or retained state exists; calls are reentrant.
 */
int numz_jacobi_pair_native(unsigned __int128 numerator, unsigned __int128 denominator, unsigned parity);
