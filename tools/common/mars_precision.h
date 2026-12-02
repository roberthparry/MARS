/**
 * @file mars_precision.h
 * @brief Shared freestanding precision policy for native desktop and Lab controls.
 *
 * Defines the Lab's binary64/double-double/64-bit slider steps and custom precision conversions once.
 * Functions allocate nothing, retain no state and are safe for native C and freestanding WebAssembly callers.
 */
#ifndef MARS_PRECISION_H
#define MARS_PRECISION_H

/**
 * @brief Convert a custom precision request to bits.
 * @param value Whole bits or decimal digits. @param digits Zero selects bits; one selects decimal digits.
 * @return Bits in 53..262144, or zero for invalid units, fractional/non-finite input or an out-of-range result.
 */
unsigned mars_precision_bits(double value, unsigned digits);

/** @brief Count displayed decimal digits. @param bits Requested bits, clamped to policy limits. @return ceil(bits*log10(2)). */
unsigned mars_precision_digits(double bits);

/** @brief Map a slider position to bits. @param position Index clamped to 0..103. @return Offered precision. */
unsigned mars_precision_slider_bits(double position);

/** @brief Find the nearest slider position. @param bits Requested bit precision. @return Index from 0 to 103. */
unsigned mars_precision_slider_position(unsigned bits);

/**
 * @brief Select the next offered precision.
 * @param bits Current bits, clamped to the slider range. @param direction Positive increases; zero/negative decreases.
 * @return Offered precision between 53 and 6656 bits; no global setting is changed.
 */
unsigned mars_precision_step(double bits, int direction);

#endif
