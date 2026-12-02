/**
 * @file test_checks.h
 * @brief Private registration and temporary-tree support for native check tests.
 *
 * Only this sequential test executable consumes these helpers. Every registered
 * case uses the shared global configuration harness. Fixtures own disposable
 * trees and never modify the real Git index or repository configuration.
 */
#ifndef MARS_TEST_CHECKS_H
#define MARS_TEST_CHECKS_H

#include "checks_support.h"

/**
 * @brief Create an owned private temporary root.
 *
 * Uses TMPDIR, falling back to /tmp, without consulting application settings or the desktop key store.
 * @return Owned path, released with test_checks_finish; allocation or directory-creation failure terminates the test.
 */
string_t *test_checks_root(void);

/**
 * @brief Write fixture text, creating its parent directories.
 * @param root Borrowed fixture root.
 * @param path Relative fixture path.
 * @param content UTF-8 fixture contents.
 * @return True when the complete file was written.
 */
bool test_checks_write(const string_t *root, const char *path, const char *content);

/**
 * @brief Remove and release a private test root.
 * @param root Owned root created by test_checks_root.
 * @return True when the tree was removed.
 */
bool test_checks_finish(string_t *root);

/**
 * @brief Register parser, quoting and output comparison correctness cases.
 * @return No value; results are recorded by the shared harness.
 */
void test_checks_parser_cases(void);

/**
 * @brief Register policy, filesystem and process correctness cases.
 * @return No value; results are recorded by the shared harness.
 */
void test_checks_control_cases(void);

/** @brief Register SQLCipher runtime and browser compiler dependency regressions. @return No value. */
void test_checks_build_cases(void);

/**
 * @brief Register disposable executable replacement and test-runner failure regressions.
 * @return No value; the sequential harness owns selection and reporting, and each case releases its fixture tree.
 */
void test_checks_link_cases(void);

/**
 * @brief Register independent static and shared numerical-library client regressions.
 * @return No value; the sequential harness records results and each case releases its temporary directory.
 */
void test_checks_marscalc_cases(void);

/**
 * @brief Register isolated suite and README progress reuse, failure retry and input invalidation regressions.
 * @return No value; fixtures own all checkpoint storage and the sequential harness records only real executions.
 */
void test_checks_checkpoint_cases(void);

/**
 * @brief Register isolated benchmark catalogue, measurement and Markdown publication regressions.
 * @return No value; the sequential harness owns selection, timing and result reporting.
 * @note Fixtures use temporary storage and never mutate the repository benchmark database or documentation.
 */
void test_checks_benchmark_cases(void);

/**
 * @brief Run the documented benchmark-retention command after ordinary regressions.
 * @return No value. Registers a runnable README example using an independently owned temporary database.
 */
void test_checks_benchmark_readme_cases(void);

/**
 * @brief Register the documented SQLCipher repair-command check after ordinary tests.
 * @return No value; results are recorded by the shared harness.
 * @details Compares release failure instructions with the build guide and checks shell syntax without
 * running installation commands. The sequential test harness owns fixture lifetimes and result reporting.
 */
void test_checks_build_readme_cases(void);

/**
 * @brief Register all migrated Python Markdown coverage and layout cases.
 * @return No value; results are recorded by the shared harness.
 */
void test_checks_documentation_cases(void);

/**
 * @brief Register README runner integration cases after ordinary correctness tests.
 * @return No value; results are recorded by the shared harness.
 */
void test_checks_readme_cases(void);

/** @brief Register native coverage-report regressions. @return No value. */
void test_checks_coverage_cases(void);

/** @brief Register native release-evidence regressions. @return No value. */
void test_checks_evidence_cases(void);

/** @brief Register native C source-policy regressions. @return No value. */
void test_checks_policy_cases(void);

/** @brief Register private-header compiler boundary regressions. @return No value. */
void test_checks_header_cases(void);

/** @brief Run the documented parser benchmark after ordinary tests. @return No value. */
void test_checks_policy_readme_cases(void);

#endif
