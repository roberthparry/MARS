/**
 * @file root_capture_fixture.h
 * @brief Independent native-word fixtures for square-root rounding and result inspection.
 *
 * Ordinary numerical tests and optional reference benchmarks share the persisted root parameters
 * through this test-support interface. Exact powers-of-two identities construct source words and
 * analytically rounded neighbours without calling a numerical implementation or reference library.
 * Views borrow words, while fixtures own their two word arrays. Calls use ordinary C arithmetic
 * and SQLite row access and do not alter precision defaults or the host rounding mode.
 * Other mathematical families can load complete hexadecimal dyadic answers through this same
 * independent word interface, without importing their numerical implementation or a reference engine.
 */
#ifndef MARS_TEST_ROOT_CAPTURE_FIXTURE_H
#define MARS_TEST_ROOT_CAPTURE_FIXTURE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sqlite3.h>

/** @brief Borrowed finite dyadic value, equal to the signed magnitude times two to the given scale. */
typedef struct _test_root_dyadic_t {
    const uint64_t *words; /**< Borrowed least-significant-first words, unchanged for the view's lifetime. */
    size_t count; /**< Available word count; leading and trailing zero words are permitted. */
    int64_t scale; /**< Binary exponent applied to the complete unsigned magnitude. */
    bool negative; /**< Sign, including the sign of a zero magnitude. */
} test_root_dyadic_t;

/** @brief Owning exact source and analytic answer for one persisted root-rounding fixture. */
typedef struct _test_root_capture_fixture_t {
    unsigned identity; /**< Preserved primary key of the originating database row. */
    size_t precision; /**< Requested significant result bits, from one through 65,536. */
    size_t source_bits; /**< Significant bits required to retain the exact constructed source. */
    uint64_t *source_words; /**< Owned source magnitude, released by test_root_capture_clear(). */
    size_t source_count; /**< Significant source word count. */
    int64_t source_scale; /**< Exact binary scale of the source words. */
    uint64_t *expected_words; /**< Owned analytic answer magnitude, released by test_root_capture_clear(). */
    size_t expected_count; /**< Significant answer word count, including any leading carry. */
    int64_t expected_scale; /**< Exact binary scale of the analytic answer. */
} test_root_capture_fixture_t;

/**
 * @brief Construct an exact squared root or squared midpoint and its nearest-even answer from one row.
 * @param row Borrowed live SQLite row with id, bits, kind, position, extra, delta and scale columns.
 * @param[out] fixture Required cleared destination; assigned two independently owned arrays on success.
 * @return True on success; false with EINVAL for invalid dimensions or ENOMEM on allocation failure.
 * Failure leaves the destination cleared. Inputs remain unchanged and no row address is retained.
 * Release success with test_root_capture_clear(). Independent rows and destinations permit reentrant use.
 */
bool test_root_capture_load(sqlite3_stmt *row, test_root_capture_fixture_t *fixture);

/**
 * @brief Release both owned word arrays and clear a root fixture.
 * @param[in,out] fixture Owned or cleared fixture; NULL is harmless. Borrowed views expire on release.
 * @return No value. No allocation or numerical-state changes occur; repeated release is harmless.
 * Independent fixtures may be released concurrently, but shared mutation requires serialisation.
 */
void test_root_capture_clear(test_root_capture_fixture_t *fixture);

/**
 * @brief Read a complete hexadecimal significand, binary scale and sign from three adjacent fixture columns.
 * @param row Borrowed live SQLite row, unchanged and never retained.
 * @param first Index of its text significand, followed by integer scale and sign columns.
 * @param[in,out] storage Required address of a malloc-owned word array or NULL; replaced only on success.
 * @param[out] value Required disjoint destination; borrows the returned storage until its release or replacement.
 * @return True after complete unsigned hexadecimal parsing; false with EINVAL, EOVERFLOW or ENOMEM for
 * invalid columns, size overflow or allocation failure, leaving both destinations unchanged. Release storage
 * with free(). Success preserves errno. No numerical implementation or reference library is called;
 * independent rows and storage permit reentrant use, while shared cursor changes require serialisation.
 */
bool test_root_dyadic_load_hex(sqlite3_stmt *row, int first, uint64_t **storage, test_root_dyadic_t *value);

/**
 * @brief Compare complete dyadic values independently of their word padding and binary normalisation.
 * @param left Borrowed valid word view, unchanged and never retained; NULL words require a zero count.
 * @param right Borrowed valid word view with the same lifetime requirements as left.
 * @return True for identical signed values, including matching zero signs; false otherwise.
 * No allocation, numerical arithmetic calls, errno or rounding-mode changes occur. Immutable calls
 * are reentrant; each word array must remain alive and unchanged for the duration of the call.
 */
bool test_root_dyadic_equal(test_root_dyadic_t left, test_root_dyadic_t right);

#endif
