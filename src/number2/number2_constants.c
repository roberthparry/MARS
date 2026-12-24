/**
 * @file number2_constants.c
 * @brief Shared constant identities, compact perfect-hash names and independent precision snapshots.
 *
 * Concrete numerical modules own permanent read-only descriptors. This facade never reference-counts
 * them: ordinary clones alias the same descriptor, destruction discards only the local handle and
 * numerical scopes never adopt a shared root. Explicit materialisation creates an ordinary owner.
 * Canonical names and aliases follow Number's catalogue; all lookup slots are occupied and checked.
 */
#include <errno.h>
#include <string.h>
#include <strings.h>

#include "number2-t.h"
#define MARS_NUMBER2_DISPLAY_INTERNAL_ACCESS
#include "number2_display_internal.h"
#define MARS_NUMBER2_DISPATCH_INTERNAL_ACCESS
#include "number2_dispatch_internal.h"
#define MARS_NUMBER2_CONSTANTS_INTERNAL_ACCESS
#include "number2_constants_internal.h"
#define MARS_NUMBER2_COMPLEX_INTERNAL_ACCESS
#include "number2_complex_internal.h"
#define MARS_NUMBER2_NUMERIC_INTERNAL_ACCESS
#include "number2_numeric_internal.h"

static const number2_t *const constants[NUM2_CONST_COUNT] = {
    [NUM2_CONST_ZERO]                   = &NUM2_ZERO,
    [NUM2_CONST_ONE]                    = &NUM2_ONE,
    [NUM2_CONST_NEG_ONE]                = &NUM2_NEG_ONE,
    [NUM2_CONST_HALF]                   = &NUM2_HALF,
    [NUM2_CONST_ONE_AND_HALF]           = &NUM2_ONE_AND_HALF,
    [NUM2_CONST_ONE_THIRD]              = &NUM2_ONE_THIRD,
    [NUM2_CONST_QUARTER]                = &NUM2_QUARTER,
    [NUM2_CONST_ONE_SIXTH]              = &NUM2_ONE_SIXTH,
    [NUM2_CONST_ONE_EIGHTH]             = &NUM2_ONE_EIGHTH,
    [NUM2_CONST_ONE_TENTH]              = &NUM2_ONE_TENTH,
    [NUM2_CONST_TWO]                    = &NUM2_TWO,
    [NUM2_CONST_TEN]                    = &NUM2_TEN,
    [NUM2_CONST_PI]                     = &NUM2_PI,
    [NUM2_CONST_LN2]                    = &NUM2_LN2,
    [NUM2_CONST_LN10]                   = &NUM2_LN10,
    [NUM2_CONST_E]                      = &NUM2_E,
    [NUM2_CONST_2PI]                    = &NUM2_2PI,
    [NUM2_CONST_PI_2]                   = &NUM2_PI_2,
    [NUM2_CONST_NEG_PI_2]               = &NUM2_NEG_PI_2,
    [NUM2_CONST_PI_4]                   = &NUM2_PI_4,
    [NUM2_CONST_3PI_4]                  = &NUM2_3PI_4,
    [NUM2_CONST_PI_6]                   = &NUM2_PI_6,
    [NUM2_CONST_PI_3]                   = &NUM2_PI_3,
    [NUM2_CONST_2_PI]                   = &NUM2_2_PI,
    [NUM2_CONST_INV_E]                  = &NUM2_INV_E,
    [NUM2_CONST_NEG_INV_E]              = &NUM2_NEG_INV_E,
    [NUM2_CONST_INVLN2]                 = &NUM2_INVLN2,
    [NUM2_CONST_EULER_MASCHERONI]       = &NUM2_EULER_MASCHERONI,
    [NUM2_CONST_PHI]                    = &NUM2_PHI,
    [NUM2_CONST_CATALAN]                = &NUM2_CATALAN,
    [NUM2_CONST_APERY]                  = &NUM2_APERY,
    [NUM2_CONST_SQRT_HALF]              = &NUM2_SQRT_HALF,
    [NUM2_CONST_SQRT2]                  = &NUM2_SQRT2,
    [NUM2_CONST_SQRT3]                  = &NUM2_SQRT3,
    [NUM2_CONST_SQRT2_OVER_TWO]         = &NUM2_SQRT2_OVER_TWO,
    [NUM2_CONST_SQRT3_OVER_TWO]         = &NUM2_SQRT3_OVER_TWO,
    [NUM2_CONST_SQRT_2PI]               = &NUM2_SQRT_2PI,
    [NUM2_CONST_SQRT_PI]                = &NUM2_SQRT_PI,
    [NUM2_CONST_SQRT_PI_OVER_TWO]       = &NUM2_SQRT_PI_OVER_TWO,
    [NUM2_CONST_SQRT1ONPI]              = &NUM2_SQRT1ONPI,
    [NUM2_CONST_2_SQRTPI]               = &NUM2_2_SQRTPI,
    [NUM2_CONST_NEG_TWO_OVER_SQRT_PI]   = &NUM2_NEG_TWO_OVER_SQRT_PI,
    [NUM2_CONST_INV_SQRT_2PI]           = &NUM2_INV_SQRT_2PI,
    [NUM2_CONST_LOG_SQRT_2PI]           = &NUM2_LOG_SQRT_2PI,
    [NUM2_CONST_LN_2PI]                 = &NUM2_LN_2PI,
    [NUM2_CONST_PI_SQUARED]             = &NUM2_PI_SQUARED,
    [NUM2_CONST_2PI_CUBED]              = &NUM2_2PI_CUBED,
    [NUM2_CONST_I]                      = &NUM2_I,
    [NUM2_CONST_NEG_I]                  = &NUM2_NEG_I,
    [NUM2_CONST_SPEED_OF_LIGHT]         = &NUM2_SPEED_OF_LIGHT,
    [NUM2_CONST_ELEMENTARY_CHARGE]      = &NUM2_ELEMENTARY_CHARGE,
    [NUM2_CONST_PLANCK]                 = &NUM2_PLANCK,
    [NUM2_CONST_BOLTZMANN]              = &NUM2_BOLTZMANN,
    [NUM2_CONST_AVOGADRO]               = &NUM2_AVOGADRO,
    [NUM2_CONST_STANDARD_GRAVITY]       = &NUM2_STANDARD_GRAVITY,
    [NUM2_CONST_ASTRONOMICAL_UNIT]      = &NUM2_ASTRONOMICAL_UNIT,
    [NUM2_CONST_JULIAN_YEAR]            = &NUM2_JULIAN_YEAR,
    [NUM2_CONST_NAN]                    = &NUM2_NAN,
    [NUM2_CONST_INF]                    = &NUM2_INF,
    [NUM2_CONST_NEG_INF]                = &NUM2_NEG_INF,
};

static const char *const canonical_names[NUM2_CONST_COUNT] = {
    [NUM2_CONST_ZERO]                   = "0",
    [NUM2_CONST_ONE]                    = "1",
    [NUM2_CONST_NEG_ONE]                = "-1",
    [NUM2_CONST_HALF]                   = "1/2",
    [NUM2_CONST_ONE_AND_HALF]           = "3/2",
    [NUM2_CONST_ONE_THIRD]              = "1/3",
    [NUM2_CONST_QUARTER]                = "1/4",
    [NUM2_CONST_ONE_SIXTH]              = "1/6",
    [NUM2_CONST_ONE_EIGHTH]             = "1/8",
    [NUM2_CONST_ONE_TENTH]              = "1/10",
    [NUM2_CONST_TWO]                    = "2",
    [NUM2_CONST_TEN]                    = "10",
    [NUM2_CONST_PI]                     = "π",
    [NUM2_CONST_LN2]                    = "ln(2)",
    [NUM2_CONST_LN10]                   = "ln(10)",
    [NUM2_CONST_E]                      = "e",
    [NUM2_CONST_2PI]                    = "2π",
    [NUM2_CONST_PI_2]                   = "π/2",
    [NUM2_CONST_NEG_PI_2]               = "-π/2",
    [NUM2_CONST_PI_4]                   = "π/4",
    [NUM2_CONST_3PI_4]                  = "3π/4",
    [NUM2_CONST_PI_6]                   = "π/6",
    [NUM2_CONST_PI_3]                   = "π/3",
    [NUM2_CONST_2_PI]                   = "2/π",
    [NUM2_CONST_INV_E]                  = "1/e",
    [NUM2_CONST_NEG_INV_E]              = "-1/e",
    [NUM2_CONST_INVLN2]                 = "1/ln(2)",
    [NUM2_CONST_EULER_MASCHERONI]       = "γ",
    [NUM2_CONST_PHI]                    = "φ",
    [NUM2_CONST_CATALAN]                = "G",
    [NUM2_CONST_APERY]                  = "ζ(3)",
    [NUM2_CONST_SQRT_HALF]              = "√(1/2)",
    [NUM2_CONST_SQRT2]                  = "√2",
    [NUM2_CONST_SQRT3]                  = "√3",
    [NUM2_CONST_SQRT2_OVER_TWO]         = "√2/2",
    [NUM2_CONST_SQRT3_OVER_TWO]         = "√3/2",
    [NUM2_CONST_SQRT_2PI]               = "√(2π)",
    [NUM2_CONST_SQRT_PI]                = "√π",
    [NUM2_CONST_SQRT_PI_OVER_TWO]       = "√(π/2)",
    [NUM2_CONST_SQRT1ONPI]              = "1/√π",
    [NUM2_CONST_2_SQRTPI]               = "2/√π",
    [NUM2_CONST_NEG_TWO_OVER_SQRT_PI]   = "-2/√π",
    [NUM2_CONST_INV_SQRT_2PI]           = "1/√(2π)",
    [NUM2_CONST_LOG_SQRT_2PI]           = "log(√(2π))",
    [NUM2_CONST_LN_2PI]                 = "ln(2π)",
    [NUM2_CONST_PI_SQUARED]             = "π²",
    [NUM2_CONST_2PI_CUBED]              = "(2π)³",
    [NUM2_CONST_I]                      = "i",
    [NUM2_CONST_NEG_I]                  = "-i",
    [NUM2_CONST_SPEED_OF_LIGHT]         = "speed_of_light",
    [NUM2_CONST_ELEMENTARY_CHARGE]      = "elementary_charge",
    [NUM2_CONST_PLANCK]                 = "planck",
    [NUM2_CONST_BOLTZMANN]              = "boltzmann",
    [NUM2_CONST_AVOGADRO]               = "avogadro",
    [NUM2_CONST_STANDARD_GRAVITY]       = "standard_gravity",
    [NUM2_CONST_ASTRONOMICAL_UNIT]      = "astronomical_unit",
    [NUM2_CONST_JULIAN_YEAR]            = "julian_year",
    [NUM2_CONST_NAN]                    = "nan",
    [NUM2_CONST_INF]                    = "inf",
    [NUM2_CONST_NEG_INF]                = "-inf",
};

typedef struct {
    const char *name;
    num2_constant_id_t identity;
} constant_name_t;

enum { CONSTANT_NAME_COUNT = 132 };

/* First hash selects a bucket; positive displacements select its collision-free second hash.
 * Negative displacements encode singleton slots. The final string check rejects unknown names. */
static const int16_t displacements[CONSTANT_NAME_COUNT] = {
       -1,    -3,     2,     1,     0,     0,     0,     0,     1,     2,     0,     0,
        1,    -5,     2,    -6,     0,   -13,     0,     0,   -14,   -15,     4,   -16,
      -24,     2,   -28,   -29,     8,   -30,     0,     0,     1,   -51,   -52,   -54,
      -55,     1,     0,   -56,     0,   -57,     0,     3,     1,     0,     0,     1,
      -58,     0,     3,   -62,     0,     0,   -64,     0,     0,     0,     7,   -67,
        0,     0,   -68,   -69,     3,     0,   -70,     0,     0,     0,   -74,   -76,
        0,     0,     0,     5,     0,     0,   -77,     2,   -78,   -79,   -80,     0,
      -83,     3,   -86,   -87,   -88,   -90,     3,     1,     0,   -93,     0,   -95,
        4,   -96,   -99,  -102,     0,     6,     1,  -104,     2,     2,  -106,     0,
     -109,     4,  -115,     0,  -120,     0,     0,     0,  -123,     0,     7,     1,
        0,     0,     0,  -125,  -131,     1,     2,    16,     2,     0,     1,     0,
};

static const constant_name_t names[CONSTANT_NAME_COUNT] = {
    [  0] = {"e", NUM2_CONST_E},
    [  1] = {"2/sqrt(@pi)", NUM2_CONST_2_SQRTPI},
    [  2] = {"1/sqrt_2pi", NUM2_CONST_INV_SQRT_2PI},
    [  3] = {"(2*pi)^3", NUM2_CONST_2PI_CUBED},
    [  4] = {"speed_of_light", NUM2_CONST_SPEED_OF_LIGHT},
    [  5] = {"pi/4", NUM2_CONST_PI_4},
    [  6] = {"sqrt3", NUM2_CONST_SQRT3},
    [  7] = {"-@pi/2", NUM2_CONST_NEG_PI_2},
    [  8] = {"sqrt_pi_over_two", NUM2_CONST_SQRT_PI_OVER_TWO},
    [  9] = {"2/π", NUM2_CONST_2_PI},
    [ 10] = {"1/8", NUM2_CONST_ONE_EIGHTH},
    [ 11] = {"sqrt3/2", NUM2_CONST_SQRT3_OVER_TWO},
    [ 12] = {"pi/2", NUM2_CONST_PI_2},
    [ 13] = {"sqrt(1/2)", NUM2_CONST_SQRT_HALF},
    [ 14] = {"ln(2)", NUM2_CONST_LN2},
    [ 15] = {"sqrt(3)", NUM2_CONST_SQRT3},
    [ 16] = {"-π/2", NUM2_CONST_NEG_PI_2},
    [ 17] = {"2/@pi", NUM2_CONST_2_PI},
    [ 18] = {"1/6", NUM2_CONST_ONE_SIXTH},
    [ 19] = {"@pi/4", NUM2_CONST_PI_4},
    [ 20] = {"√2", NUM2_CONST_SQRT2},
    [ 21] = {"-i", NUM2_CONST_NEG_I},
    [ 22] = {"10", NUM2_CONST_TEN},
    [ 23] = {"π/4", NUM2_CONST_PI_4},
    [ 24] = {"pi^2", NUM2_CONST_PI_SQUARED},
    [ 25] = {"(2pi)^3", NUM2_CONST_2PI_CUBED},
    [ 26] = {"2/sqrt_pi", NUM2_CONST_2_SQRTPI},
    [ 27] = {"ln10", NUM2_CONST_LN10},
    [ 28] = {"1/3", NUM2_CONST_ONE_THIRD},
    [ 29] = {"julian_year", NUM2_CONST_JULIAN_YEAR},
    [ 30] = {"π/3", NUM2_CONST_PI_3},
    [ 31] = {"-1/e", NUM2_CONST_NEG_INV_E},
    [ 32] = {"2@pi", NUM2_CONST_2PI},
    [ 33] = {"log(sqrt(2*pi))", NUM2_CONST_LOG_SQRT_2PI},
    [ 34] = {"1/ln(2)", NUM2_CONST_INVLN2},
    [ 35] = {"log(sqrt(2pi))", NUM2_CONST_LOG_SQRT_2PI},
    [ 36] = {"pi", NUM2_CONST_PI},
    [ 37] = {"π", NUM2_CONST_PI},
    [ 38] = {"@pi/3", NUM2_CONST_PI_3},
    [ 39] = {"2*pi", NUM2_CONST_2PI},
    [ 40] = {"sqrt(2*pi)", NUM2_CONST_SQRT_2PI},
    [ 41] = {"ln2", NUM2_CONST_LN2},
    [ 42] = {"sqrt(pi/2)", NUM2_CONST_SQRT_PI_OVER_TWO},
    [ 43] = {"-2/sqrt_pi", NUM2_CONST_NEG_TWO_OVER_SQRT_PI},
    [ 44] = {"sqrt(2)/2", NUM2_CONST_SQRT2_OVER_TWO},
    [ 45] = {"@gamma", NUM2_CONST_EULER_MASCHERONI},
    [ 46] = {"pi/6", NUM2_CONST_PI_6},
    [ 47] = {"(2π)³", NUM2_CONST_2PI_CUBED},
    [ 48] = {"2pi", NUM2_CONST_2PI},
    [ 49] = {"log(sqrt_2pi)", NUM2_CONST_LOG_SQRT_2PI},
    [ 50] = {"ln(2@pi)", NUM2_CONST_LN_2PI},
    [ 51] = {"3pi/4", NUM2_CONST_3PI_4},
    [ 52] = {"√π", NUM2_CONST_SQRT_PI},
    [ 53] = {"1/sqrt(2*pi)", NUM2_CONST_INV_SQRT_2PI},
    [ 54] = {"catalan", NUM2_CONST_CATALAN},
    [ 55] = {"ζ(3)", NUM2_CONST_APERY},
    [ 56] = {"ln(2π)", NUM2_CONST_LN_2PI},
    [ 57] = {"√2/2", NUM2_CONST_SQRT2_OVER_TWO},
    [ 58] = {"i", NUM2_CONST_I},
    [ 59] = {"1/ln2", NUM2_CONST_INVLN2},
    [ 60] = {"sqrt_half", NUM2_CONST_SQRT_HALF},
    [ 61] = {"sqrt(3)/2", NUM2_CONST_SQRT3_OVER_TWO},
    [ 62] = {"sqrt_2pi", NUM2_CONST_SQRT_2PI},
    [ 63] = {"√(2π)", NUM2_CONST_SQRT_2PI},
    [ 64] = {"log(√(2π))", NUM2_CONST_LOG_SQRT_2PI},
    [ 65] = {"√(1/2)", NUM2_CONST_SQRT_HALF},
    [ 66] = {"ln(2*pi)", NUM2_CONST_LN_2PI},
    [ 67] = {"apery", NUM2_CONST_APERY},
    [ 68] = {"gamma", NUM2_CONST_EULER_MASCHERONI},
    [ 69] = {"sqrt2/2", NUM2_CONST_SQRT2_OVER_TWO},
    [ 70] = {"standard_gravity", NUM2_CONST_STANDARD_GRAVITY},
    [ 71] = {"1/sqrt(2@pi)", NUM2_CONST_INV_SQRT_2PI},
    [ 72] = {"phi", NUM2_CONST_PHI},
    [ 73] = {"1/√π", NUM2_CONST_SQRT1ONPI},
    [ 74] = {"elementary_charge", NUM2_CONST_ELEMENTARY_CHARGE},
    [ 75] = {"sqrt2", NUM2_CONST_SQRT2},
    [ 76] = {"π/6", NUM2_CONST_PI_6},
    [ 77] = {"1/e", NUM2_CONST_INV_E},
    [ 78] = {"@phi", NUM2_CONST_PHI},
    [ 79] = {"2/pi", NUM2_CONST_2_PI},
    [ 80] = {"1/10", NUM2_CONST_ONE_TENTH},
    [ 81] = {"γ", NUM2_CONST_EULER_MASCHERONI},
    [ 82] = {"@pi^2", NUM2_CONST_PI_SQUARED},
    [ 83] = {"astronomical_unit", NUM2_CONST_ASTRONOMICAL_UNIT},
    [ 84] = {"(2@pi)^3", NUM2_CONST_2PI_CUBED},
    [ 85] = {"boltzmann", NUM2_CONST_BOLTZMANN},
    [ 86] = {"sqrt_pi", NUM2_CONST_SQRT_PI},
    [ 87] = {"3/2", NUM2_CONST_ONE_AND_HALF},
    [ 88] = {"1/2", NUM2_CONST_HALF},
    [ 89] = {"2", NUM2_CONST_TWO},
    [ 90] = {"3@pi/4", NUM2_CONST_3PI_4},
    [ 91] = {"1/√(2π)", NUM2_CONST_INV_SQRT_2PI},
    [ 92] = {"sqrt(@pi)", NUM2_CONST_SQRT_PI},
    [ 93] = {"pi/3", NUM2_CONST_PI_3},
    [ 94] = {"1/sqrt(@pi)", NUM2_CONST_SQRT1ONPI},
    [ 95] = {"invln2", NUM2_CONST_INVLN2},
    [ 96] = {"3*pi/4", NUM2_CONST_3PI_4},
    [ 97] = {"@pi/2", NUM2_CONST_PI_2},
    [ 98] = {"-1", NUM2_CONST_NEG_ONE},
    [ 99] = {"G", NUM2_CONST_CATALAN},
    [100] = {"-2/sqrt(@pi)", NUM2_CONST_NEG_TWO_OVER_SQRT_PI},
    [101] = {"1/sqrt(2pi)", NUM2_CONST_INV_SQRT_2PI},
    [102] = {"√(π/2)", NUM2_CONST_SQRT_PI_OVER_TWO},
    [103] = {"avogadro", NUM2_CONST_AVOGADRO},
    [104] = {"sqrt(pi)", NUM2_CONST_SQRT_PI},
    [105] = {"sqrt(2@pi)", NUM2_CONST_SQRT_2PI},
    [106] = {"-2/√π", NUM2_CONST_NEG_TWO_OVER_SQRT_PI},
    [107] = {"√3/2", NUM2_CONST_SQRT3_OVER_TWO},
    [108] = {"sqrt(2pi)", NUM2_CONST_SQRT_2PI},
    [109] = {"-pi/2", NUM2_CONST_NEG_PI_2},
    [110] = {"ln(10)", NUM2_CONST_LN10},
    [111] = {"π/2", NUM2_CONST_PI_2},
    [112] = {"ln(2pi)", NUM2_CONST_LN_2PI},
    [113] = {"1/4", NUM2_CONST_QUARTER},
    [114] = {"1/sqrt_pi", NUM2_CONST_SQRT1ONPI},
    [115] = {"0", NUM2_CONST_ZERO},
    [116] = {"2/sqrt(pi)", NUM2_CONST_2_SQRTPI},
    [117] = {"@pi/6", NUM2_CONST_PI_6},
    [118] = {"planck", NUM2_CONST_PLANCK},
    [119] = {"3π/4", NUM2_CONST_3PI_4},
    [120] = {"-2/sqrt(pi)", NUM2_CONST_NEG_TWO_OVER_SQRT_PI},
    [121] = {"φ", NUM2_CONST_PHI},
    [122] = {"2/√π", NUM2_CONST_2_SQRTPI},
    [123] = {"√3", NUM2_CONST_SQRT3},
    [124] = {"log(sqrt(2@pi))", NUM2_CONST_LOG_SQRT_2PI},
    [125] = {"1/sqrt(pi)", NUM2_CONST_SQRT1ONPI},
    [126] = {"@pi", NUM2_CONST_PI},
    [127] = {"1", NUM2_CONST_ONE},
    [128] = {"sqrt(@pi/2)", NUM2_CONST_SQRT_PI_OVER_TWO},
    [129] = {"sqrt(2)", NUM2_CONST_SQRT2},
    [130] = {"π²", NUM2_CONST_PI_SQUARED},
    [131] = {"2π", NUM2_CONST_2PI},
};

static uint32_t name_hash(const char *name, uint32_t seed)
{
    uint32_t hash = UINT32_C(2166136261) ^ seed;
    for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
        hash = (hash ^ *p) * UINT32_C(16777619);
    return hash ^ (hash >> 16);
}

/* Return a permanent identity without forcing numerical digit generation. */
number2_t num2_constant_handle(num2_constant_id_t identity)
{
    if (identity > NUM2_CONST_NONE && identity < NUM2_CONST_COUNT)
        return *constants[identity];
    errno = EINVAL;
    return (number2_t){0};
}

/* Constant identity is explicit metadata, independent of numerical equality. */
bool num2_is_immortal(number2_t number)
{
    return num2_immortal_handle(&number);
}

/* Ordinary values equal to constants never acquire a name merely through equality. */
const char *num2_constant_name(number2_t number)
{
    const number2_backend_t *backend = num2_backend_of(&number);
    if (!num2_immortal_handle(&number) && backend && backend->kind == NUMBER2_FLOAT)
        number = numf_immortal_handle(num2_payload(&number));
    return num2_immortal_handle(&number) && number.storage[1] < NUM2_CONST_COUNT ?
        canonical_names[number.storage[1]] : NULL;
}

/* Lookup is constant-time in catalogue size, with no empty result slots or runtime allocation. */
bool num2_constant_value(const char *name, number2_t *out)
{
    if (!name || !out) {
        errno = EINVAL;
        return false;
    }
    /* Three bounded spellings form a fixed lexical production, separate from finite named constants. */
    const char *special = name + (*name == '-' || *name == '+');
    if (!strcasecmp(special, "nan")) { *out = NUM2_NAN; return true; }
    if (!strcasecmp(special, "inf") || !strcasecmp(special, "infinity") || !strcmp(special, "∞")) {
        *out = *name == '-' ? NUM2_NEG_INF : NUM2_INF;
        return true;
    }
    int displacement = displacements[name_hash(name, 0) % CONSTANT_NAME_COUNT];
    size_t slot = displacement < 0 ? (size_t)(-displacement - 1) :
        name_hash(name, (uint32_t)displacement) % CONSTANT_NAME_COUNT;
    if (strcmp(name, names[slot].name)) {
        errno = EINVAL;
        return false;
    }
    *out = *constants[names[slot].identity];
    return true;
}

/* Exact snapshots copy their concrete digits; finite named snapshots regenerate at the requested budget. */
number2_t num2_const_prec(number2_t constant, size_t precision)
{
    if (!precision)
        precision = num2_get_default_prec_bits();
    const number2_backend_t *backend = num2_backend_of(&constant);
    if (!backend || !num2_precision_valid(precision)) {
        errno = EINVAL;
        return (number2_t){0};
    }
    if (backend->kind == NUMBER2_FLOAT || backend->kind == NUMBER2_COMPLEX) {
        number2_t result = backend->kind == NUMBER2_FLOAT ?
            num2_float_publish(numf_with_precision(num2_payload(&constant), precision)) :
            num2_complex_publish(numc_with_precision(num2_payload(&constant), precision));
        return backend->clone == num2_display_clone ? num2_with_display(result, num2_display_override(constant)) : result;
    }
    return backend->clone(constant);
}

/* Explicit default-precision materialisation never changes the shared descriptor. */
number2_t num2_const(number2_t constant)
{
    return num2_const_prec(constant, num2_get_default_prec_bits());
}
