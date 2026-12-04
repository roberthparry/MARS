/**
 * @file calc_constants.c
 * @brief Native materialisation and discovery metadata for symbolic calculator constants.
 *
 * Golden ratio and Euler-Mascheroni reuse the numerical library's named constants. Catalan is Cl_2(pi/2)
 * and Apery is zeta(3), evaluated natively with guard bits before rounding to the selected precision. Static
 * descriptions, a fully occupied seven-name symbol hash and a two-name materialisation hash avoid decimal
 * parsing, runtime registration and cached history.
 */
#include <string.h>
#include <stdint.h>

#define MARS_CALC_INTERNAL_ACCESS
#include "calc_internal.h"
#define MARS_SHARED_CALC_INTERNAL_ACCESS
#include "calc_constants_internal.h"

static const calc_named_constant_t constants[] = {
    [0] = {"π",    "pi",      "Circle constant π"},
    [1] = {"e",    "e",       "Euler's number e"},
    [2] = {"i",    "i",       "Imaginary unit √(−1)"},
    [3] = {"φ",    "phi",     "Golden ratio φ"},
    [4] = {"γ",    "@gamma",  "Euler-Mascheroni constant γ"},
    [5] = {"G",    "catalan", "Catalan constant G"},
    [6] = {"ζ(3)", "apery",   "Apery constant ζ(3)"},
};

static number_t calc_catalan(void)
{
    number_t angle = num_const(NUM_PI_2), value = num_clausen2(angle);
    num_destroy(&angle);
    return value;
}

static number_t calc_apery(void)
{
    number_t three = num_create_from_long(3), value = num_zeta(three);
    num_destroy(&three);
    return value;
}

/* Keep labels and meanings shared across parser-independent native widgets. */
const calc_named_constant_t *calc_constant_at(unsigned index)
{
    return index < CALC_NAMED_CONSTANTS ? &constants[3 + index] : NULL;
}

/* Seven constant names occupy seven slots; the identity comparison rejects unknown names such as ans. */
const char *calc_constant_symbol(const char *name)
{
    static const unsigned char slots[] = {4, 2, 1, 6, 5, 0, 3};
    if (!name) return NULL;
    uint32_t hash = UINT32_C(2166136261) ^ UINT32_C(489);
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        hash = (hash ^ *p) * UINT32_C(16777619);
    unsigned slot = (hash ^ (hash >> 16)) % (sizeof slots / sizeof *slots);
    const calc_named_constant_t *constant = &constants[slots[slot]];
    return !strcmp(name, constant->name) ? constant->symbol : NULL;
}

/* Resolve native constants first, then compute the two additional symbols without parsing an expression. */
bool calc_constant_value(const char *name, unsigned bits, number_t *value)
{
    if (value)
        *value = NUM_NAN;
    if (!name || !value || bits < 53 || bits > CALC_MAX_WORKING_PRECISION)
        return false;
    number_t constant = NUM_NAN;
    if (num_constant_value(name, &constant)) {
        bool materialise = num_is_finite(constant) && !num_is_exact(constant);
        *value = materialise ? num_const_prec(constant, bits) : num_clone(constant);
        num_destroy(&constant);
        return true;
    }
    static const struct { const char *name; number_t (*make)(void); } extra[] = {
        [0] = {"apery",   calc_apery},
        [1] = {"catalan", calc_catalan},
    };
    unsigned slot = ((unsigned char)*name >> 1) & 1u;
    if (strcmp(name, extra[slot].name))
        return false;
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(bits + 64);
    *value = extra[slot].make();
    num_set_default_prec_bits(saved);
    if (num_is_finite(*value) && num_set_prec_bits(value, bits) != 0) {
        num_destroy(value);
        *value = NUM_NAN;
    }
    return true;
}
