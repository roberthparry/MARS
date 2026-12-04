/**
 * @file test_lab_support.h
 * @brief Private fixtures and registrations for the sequential native Lab suite.
 *
 * Shared by this test directory only. JSON helpers borrow members, while the
 * isolated fixture runs a callback in a child with a private state directory and
 * the repository's page asset. Application callers use tools/mars_lab headers instead.
 */
#ifndef MARS_TEST_LAB_SUPPORT_H
#define MARS_TEST_LAB_SUPPORT_H

#include "json-t.h"

/**
 * @brief Refuse host credentials for ordinary native fixtures.
 * @param[in] create Requested key-creation permission; deliberately ignored.
 * @return NULL without allocating or consulting the desktop key store; the caller owns no result.
 * @note Supply to mars_settings_key_provider before starting workers. Installed-resource tests use
 * the default provider only inside their separately owned settings helper.
 */
string_t *test_lab_unavailable_key(bool create);

/**
 * @brief Load the configured read-only resource snapshot for tests that require installed ephemeris data.
 * @return True when settings are available; false when the secure key source or stored configuration is unavailable.
 * @note Call in the parent before forking ephemeris fixtures. The first call loads once through the isolated
 * settings helper; later calls reuse the copied process environment. No database or user setting is created,
 * overwritten or removed. Mathematical tests that do not need installed resources need not call this function.
 */
bool test_lab_resource_settings(void);

/** Register bounded native solver plot cache regressions and timings. */
void test_lab_plot_cache_cases(void);

/** @brief Register database-backed native integer-family viewport cases; creates no storage or fixtures itself. */
void test_lab_integer_plot_cases(void);

/**
 * @brief Register database-backed numerical callable request regressions.
 * @return No value; the sequential harness owns each request fixture and records failures.
 */
void test_lab_numeric_cases(void);

/**
 * @brief Register sequential resident-worker reuse, isolation, crash recovery and resource-bound regressions.
 * @return No value; each lifecycle case owns an isolated process service, stopped before its fixture exits.
 * No worker identities or resources are retained by the caller.
 */
void test_lab_worker_session_cases(void);

/** Register native eclipse worker geometry and orientation regressions. */
void test_lab_eclipse_worker_cases(void);

/** Parse literal JSON into a caller-owned tree. */
json_t *test_lab_json(const char *text);

/** Borrow an object member using an ASCII key. */
const json_t *test_lab_member(const json_t *object, const char *key);

/** Borrow a string member's text, or an empty string for absent/wrong types. */
const char *test_lab_text(const json_t *object, const char *key);

/** Check the explicitly boolean ok response member. */
bool test_lab_ok(const json_t *object, bool expected);

/** Run a callback with isolated state/environment and remove its bounded private tree without following links. */
bool test_lab_isolated(bool (*callback)(const char *directory));

/** Create and configure a private encrypted jurisdiction fixture beneath the supplied test directory. */
bool test_lab_catalogue_database(const char *directory);

/** Create and select a disposable photographic database for native and browser image-route checks. */
bool test_lab_texture_database(const char *directory);

/** @brief Import the packaged offshore SVG into the active disposable catalogue fixture. */
bool test_lab_offshore_database(void);

/** Register and run mathematical and calendar adapter integration assertions. */
void test_lab_evaluation_cases(void);

/**
 * @brief Register offline weather diagnostics, credential-redaction and status-card regressions.
 * @return No value. The sequential harness owns database-backed inputs; isolated state is released before
 * return and no network request, user setting, account credential or persistent fixture is retained.
 */
void test_lab_weather_cases(void);

/** @brief Run executor-backed renderer and diagnostic regressions sequentially. */
void test_lab_render_job_cases(void);

/** @brief Run process, request and Protobuf diagnostic regressions sequentially. */
void test_lab_diagnostic_cases(void);

/** Register native Function-card runtime and generated-programme regressions. */
void test_lab_function_cases(void);

/** Run documented Function-card programmes after the ordinary tests. */
void test_lab_function_readme_cases(void);

/** @brief Run documented plot-title examples after the ordinary Lab tests. */
void test_lab_plot_readme_cases(void);

/** Register and run the additional evaluation regressions owned by the evaluator test helper. */
void test_lab_evaluation_extra_cases(void);

/** @brief Run native Expression-mode inverse-image samples and scalar-domain isolation checks sequentially. */
void test_lab_expression_value_cases(void);

/** @brief Run the documented inverse-zeta zero transcript after the ordinary native Lab tests. */
void test_lab_expression_value_readme_cases(void);

/** Register and run named-town timezone, location-response and DateTime card regressions. */
void test_lab_calendar_extra_cases(void);

/** Register and run state persistence and page escaping assertions. */
void test_lab_state_cases(void);

/** @brief Register browser-separated history persistence and quota regressions. */
void test_lab_history_cases(void);

/** Register native QR geometry, input bounds and local-only mobile metadata assertions. */
void test_lab_mobile_cases(void);

/** Register isolated runtime key creation and preservation assertions without logging secrets. */
void test_lab_runtime_cases(void);

/** @brief Register optional WebAssembly assembly build-graph checks. */
void test_lab_wasm_build_cases(void);

/** @brief Run the documented assembly command after ordinary tests. */
void test_lab_wasm_build_readme_cases(void);

/** Register and run HTTP route integration assertions with sequential server children. */
void test_lab_route_cases(void);

/** @brief Run bounded native Protobuf schema regressions. @return No value. */
void test_lab_wire_cases(void);

/** @brief Run native presentation and structured editor regressions. @return No value. */
void test_lab_presentation_cases(void);

/** @brief Run native form parsing and validation regressions. @return No value. */
void test_lab_forms_cases(void);

/** @brief Run native Function lexical metadata regressions. @return No value. */
void test_lab_syntax_cases(void);

/** @brief Register database-backed structural binding-colour presentation cases for sequential execution. */
void test_lab_binding_colour_cases(void);

/** @brief Run native almanac display and clipboard regressions. @return No value. */
void test_lab_almanac_presentation_cases(void);

/** Register isolated native shoreline-vector transport tests. */
void test_lab_vector_cases(void);

/** @brief Register native photographic river surface and cache identity regressions. */
void test_lab_river_surface_cases(void);

/** @brief Register the documented geographic cache identity example after ordinary tests. */
void test_lab_river_surface_readme_cases(void);

/** @brief Register native mathematical worker regressions. @return No value. */
void test_lab_math_cases(void);

/** @brief Run mathematical README examples after ordinary tests. @return No value. */
void test_lab_math_readme_cases(void);

/**
 * @brief Register database-backed native equation parameter and dependent-coordinate checks.
 * @return No value; the sequential test harness owns execution and records failures.
 * @note Called once by the native Lab suite before README examples. No ownership transfers.
 */
void test_lab_equation_parameter_cases(void);

#endif
