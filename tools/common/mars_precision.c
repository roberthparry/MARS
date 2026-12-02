/**
 * @file mars_precision.c
 * @brief Shared allocation-free precision conversions and slider steps.
 *
 * Used by GTK calculator controls and Lab WebAssembly wrappers. Arithmetic on these small configuration
 * integers never represents calculator operands and never changes the numerical engine's global precision.
 */
#include "mars_precision.h"

/* Validate custom bits/digits with the same ceiling in both applications. */
unsigned mars_precision_bits(double value, unsigned digits)
{
    if (digits > 1 || !(value >= (digits ? 17 : 53)) || value > 262144 || value != (unsigned)value)
        return 0;
    double converted = digits ? value * 3.32192809488736234787 : value;
    unsigned bits = (unsigned)converted;
    bits += converted > bits;
    return bits <= 262144 ? bits : 0;
}

/* Round the decimal presentation capacity upwards. */
unsigned mars_precision_digits(double bits)
{
    if (!(bits > 53))
        return 17;
    if (bits > 262144)
        bits = 262144;
    double digits = bits * 0.30102999566398119521;
    unsigned whole = (unsigned)digits;
    return whole + (digits > whole);
}

/* Map each slider position directly, without searching a table. */
unsigned mars_precision_slider_bits(double position)
{
    unsigned index = !(position >= 0) ? 0 : position > 103 ? 103 : (unsigned)position;
    return index < 2 ? (index ? 106 : 53) : (index + 1) * 64;
}

/* Select the nearest ordinary slider position for custom precision. */
unsigned mars_precision_slider_position(unsigned bits)
{
    if (bits <= 79)
        return 0;
    if (bits <= 149)
        return 1;
    if (bits < 192)
        return 2;
    return bits >= 6656 ? 103 : (bits + 31) / 64 - 1;
}

/* Step between binary64, double-double, 192 bits and successive 64-bit values. */
unsigned mars_precision_step(double bits, int direction)
{
    unsigned current = !(bits >= 53) ? 53 : bits > 6656 ? 6656 : (unsigned)bits;
    if (direction > 0) {
        if (current < 106)
            return 106;
        if (current < 192)
            return 192;
        return current >= 6656 ? 6656 : (current / 64 + 1) * 64;
    }
    if (current <= 106)
        return 53;
    if (current <= 192)
        return 106;
    return ((current - 1) / 64) * 64;
}
