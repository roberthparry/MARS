/**
 * @file test_number_arithmetic_oracles.h
 * @brief Number-suite callbacks for independently recorded arithmetic answers and precision boundaries.
 *
 * The public-contract coordinator and the oracle fixture implementation share these declarations.
 * Registration remains in the coordinator so existing database case identities and selections survive.
 * This private test interface exposes no concrete numerical storage; applications use number-t.h.
 */
#pragma once
#if !defined(MARS_TEST_NUMBER_ARITHMETIC_ORACLES_INTERNAL_ACCESS) && \
    (!defined(__INTELLISENSE__) || !defined(__INCLUDE_LEVEL__) || __INCLUDE_LEVEL__ > 0)
#error "Define MARS_TEST_NUMBER_ARITHMETIC_ORACLES_INTERNAL_ACCESS immediately before this header"
#endif

/**
 * @brief Check one persistent independently generated arithmetic fixture through the public Number API.
 * @param data Borrowed non-NULL test_database_case_t supplied by the serial test harness, unchanged
 * and never retained; its input and expected strings must remain live until the callback returns.
 * @return Nothing. Assertions report malformed fixtures or incorrect results through the active test.
 * Temporary numerical owners are released before return. The callback restores precision and host
 * rounding mode; it is intended for the serial Number suite, not concurrent test invocation.
 */
void test_number_arithmetic_oracle_case(const void *data);

/**
 * @brief Check separately rounded accumulation with mixed operand precisions and independent owners.
 * @return Nothing. Assertions report numerical, source-lifetime or environment failures to the active
 * harness case. The test restores the default precision and host rounding mode and releases every
 * fixture owner before return. Invoke only from the serial Number suite.
 */
void test_floating_accumulation_boundaries(void);
