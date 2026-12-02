/**
 * @file test_quantity_format.h
 * @brief Sequential quantity-format regressions and synchronised README examples.
 *
 * Only quantity tests consume these entry points. Cases use shared SQL storage; stateful compiled-plan checks
 * and runnable documentation examples remain native C and release every temporary value.
 */
#ifndef MARS_TEST_QUANTITY_FORMAT_H
#define MARS_TEST_QUANTITY_FORMAT_H

/** @brief Run ordinary unit-mask and prepared-plan checks. @return Nothing; records failures through the harness. */
void run_quantity_format_tests(void);

/** @brief Run documented formatting examples after ordinary tests. @return Nothing; records output assertions. */
void run_quantity_format_readme(void);

#endif
