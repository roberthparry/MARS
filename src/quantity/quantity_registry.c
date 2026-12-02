/**
 * @file quantity_registry.c
 * @brief Exact unit definitions and collision-free unit-alias recognition.
 *
 * Factors are rational multiples of coherent SI units and optional powers of
 * pi. Fixed factors and offsets use native integers rather than decimal text;
 * constructing a unit never parses its numeric definitions. See docs/quantity.md
 * for the defining NIST and IAU references.
 * Two-level FNV-1a hashing uses 61 buckets and a fully occupied collision-free alias table.
 * Bucket seeds are chosen largest-bucket-first against already occupied slots.
 * A checked single-slot lookup rejects unknown names; there is no search loop.
 * When adding aliases, run make regenerate-quantity-aliases to regenerate seeds and designated slots together
 * (seed search starts at one in each bucket), then run the exhaustive alias
 * regressions. Only byte hashing is linear in input length.
 */
#include <limits.h>
#include <string.h>

#define MARS_QUANTITY_INTERNAL_ACCESS
#include "quantity_internal.h"

enum {
    UNIT_ONE,
    UNIT_M,
    UNIT_CM,
    UNIT_MM,
    UNIT_KM,
    UNIT_IN,
    UNIT_FT,
    UNIT_YD,
    UNIT_MI,
    UNIT_FUR,
    UNIT_LEA,
    UNIT_AU,
    UNIT_LY,
    UNIT_PC,
    UNIT_KG,
    UNIT_G,
    UNIT_T,
    UNIT_UKTON,
    UNIT_USTON,
    UNIT_LB,
    UNIT_ST,
    UNIT_OZ,
    UNIT_OZT,
    UNIT_S,
    UNIT_MIN,
    UNIT_H,
    UNIT_DAY,
    UNIT_MS,
    UNIT_US,
    UNIT_NS,
    UNIT_PS,
    UNIT_A,
    UNIT_K,
    UNIT_C,
    UNIT_F,
    UNIT_DC,
    UNIT_DF,
    UNIT_MOL,
    UNIT_CD,
    UNIT_RAD,
    UNIT_DEG,
    UNIT_ARCMIN,
    UNIT_ARCSEC,
    UNIT_GRAD,
    UNIT_MIL,
    UNIT_L,
    UNIT_ML,
    UNIT_UKGAL,
    UNIT_USGAL,
    UNIT_UKPT,
    UNIT_USPT,
    UNIT_UKFLOZ,
    UNIT_USFLOZ,
    UNIT_N,
    UNIT_J,
    UNIT_EV,
    UNIT_GEV,
    UNIT_LBF,
    UNIT_FTLBF,
    UNIT_HZ,
    UNIT_W,
    UNIT_PA,
    UNIT_PERCENT,
    UNIT_COUNT
};

typedef struct {
    const char *name;
    uint64_t numerator;
    uint64_t denominator;
    long offset_numerator;
    long offset_denominator;
    int8_t dimensions[QUANTITY_AXES];
    int8_t pi;
    bool point;
} quantity_definition_t;

static const quantity_definition_t definitions[UNIT_COUNT] = {
    [UNIT_ONE]     = {"1",                   1,              1,     0,   1, {0}, 0, false},
    [UNIT_M]       = {"m",                   1,              1,     0,   1, {1}, 0, false},
    [UNIT_CM]      = {"cm",                  1,            100,     0,   1, {1}, 0, false},
    [UNIT_MM]      = {"mm",                  1,           1000,     0,   1, {1}, 0, false},
    [UNIT_KM]      = {"km",               1000,              1,     0,   1, {1}, 0, false},
    [UNIT_IN]      = {"in",                127,           5000,     0,   1, {1}, 0, false},
    [UNIT_FT]      = {"ft",                381,           1250,     0,   1, {1}, 0, false},
    [UNIT_YD]      = {"yd",               1143,           1250,     0,   1, {1}, 0, false},
    [UNIT_MI]      = {"mi",             201168,            125,     0,   1, {1}, 0, false},
    [UNIT_FUR]     = {"fur",             25146,            125,     0,   1, {1}, 0, false},
    [UNIT_LEA]     = {"lea",            603504,            125,     0,   1, {1}, 0, false},
    [UNIT_AU]      = {"au",                  1,              1,     0,   1, {1}, 0, false},
    [UNIT_LY]      = {"ly",                  1,              1,     0,   1, {1}, 0, false},
    [UNIT_PC]      = {"pc",             648000,              1,     0,   1, {1}, -1, false},
    [UNIT_KG]      = {"kg",                  1,              1,     0,   1, {0, 1}, 0, false},
    [UNIT_G]       = {"g",                   1,           1000,     0,   1, {0, 1}, 0, false},
    [UNIT_T]       = {"t",                1000,              1,     0,   1, {0, 1}, 0, false},
    [UNIT_UKTON]   = {"uk_ton",      317514659,         312500,     0,   1, {0, 1}, 0, false},
    [UNIT_USTON]   = {"us_ton",       45359237,          50000,     0,   1, {0, 1}, 0, false},
    [UNIT_LB]      = {"lb",           45359237,      100000000,     0,   1, {0, 1}, 0, false},
    [UNIT_ST]      = {"st",          317514659,       50000000,     0,   1, {0, 1}, 0, false},
    [UNIT_OZ]      = {"oz",           45359237,     1600000000,     0,   1, {0, 1}, 0, false},
    [UNIT_OZT]     = {"oz_t",         19439673,      625000000,     0,   1, {0, 1}, 0, false},
    [UNIT_S]       = {"s",                   1,              1,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_MIN]     = {"min",                60,              1,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_H]       = {"h",                3600,              1,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_DAY]     = {"d",               86400,              1,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_MS]      = {"ms",                  1,           1000,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_US]      = {"us",                  1,        1000000,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_NS]      = {"ns",                  1,     1000000000,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_PS]      = {"ps",                  1,  1000000000000,     0,   1, {0, 0, 1}, 0, false},
    [UNIT_A]       = {"A",                   1,              1,     0,   1, {0, 0, 0, 1}, 0, false},
    [UNIT_K]       = {"K",                   1,              1,     0,   1, {0, 0, 0, 0, 1}, 0, true},
    [UNIT_C]       = {"degC",                1,              1,  5463,  20, {0, 0, 0, 0, 1}, 0, true},
    [UNIT_F]       = {"degF",                5,              9, 45967, 180, {0, 0, 0, 0, 1}, 0, true},
    [UNIT_DC]      = {"delta_degC",          1,              1,     0,   1, {0, 0, 0, 0, 1}, 0, false},
    [UNIT_DF]      = {"delta_degF",          5,              9,     0,   1, {0, 0, 0, 0, 1}, 0, false},
    [UNIT_MOL]     = {"mol",                 1,              1,     0,   1, {0, 0, 0, 0, 0, 1}, 0, false},
    [UNIT_CD]      = {"cd",                  1,              1,     0,   1, {0, 0, 0, 0, 0, 0, 1}, 0, false},
    [UNIT_RAD]     = {"rad",                 1,              1,     0,   1, {0, 0, 0, 0, 0, 0, 0, 1}, 0, false},
    [UNIT_DEG]     = {"deg",                 1,            180,     0,   1, {0, 0, 0, 0, 0, 0, 0, 1}, 1, false},
    [UNIT_ARCMIN]  = {"arcmin",              1,          10800,     0,   1, {0, 0, 0, 0, 0, 0, 0, 1}, 1, false},
    [UNIT_ARCSEC]  = {"arcsec",              1,         648000,     0,   1, {0, 0, 0, 0, 0, 0, 0, 1}, 1, false},
    [UNIT_GRAD]    = {"grad",                1,            200,     0,   1, {0, 0, 0, 0, 0, 0, 0, 1}, 1, false},
    [UNIT_MIL]     = {"mil",                 1,           3200,     0,   1, {0, 0, 0, 0, 0, 0, 0, 1}, 1, false},
    [UNIT_L]       = {"L",                   1,           1000,     0,   1, {3}, 0, false},
    [UNIT_ML]      = {"mL",                  1,        1000000,     0,   1, {3}, 0, false},
    [UNIT_UKGAL]   = {"uk_gal",         454609,      100000000,     0,   1, {3}, 0, false},
    [UNIT_USGAL]   = {"us_gal",      473176473,   125000000000,     0,   1, {3}, 0, false},
    [UNIT_UKPT]    = {"uk_pt",          454609,      800000000,     0,   1, {3}, 0, false},
    [UNIT_USPT]    = {"us_pt",       473176473,  1000000000000,     0,   1, {3}, 0, false},
    [UNIT_UKFLOZ]  = {"uk_fl_oz",       454609,    16000000000,     0,   1, {3}, 0, false},
    [UNIT_USFLOZ]  = {"us_fl_oz",    473176473, 16000000000000,     0,   1, {3}, 0, false},
    [UNIT_N]       = {"N",                   1,              1,     0,   1, {1, 1, -2}, 0, false},
    [UNIT_J]       = {"J",                   1,              1,     0,   1, {2, 1, -2}, 0, false},
    [UNIT_EV]      = {"eV",                  1,              1,     0,   1, {2, 1, -2}, 0, false},
    [UNIT_GEV]     = {"GeV",        1000000000,              1,     0,   1, {2, 1, -2}, 0, false},
    [UNIT_LBF]     = {"lbf",          45359237,      100000000,     0,   1, {1, 1, -2}, 0, false},
    [UNIT_FTLBF]   = {"ft_lbf",    17281869297,   125000000000,     0,   1, {2, 1, -2}, 0, false},
    [UNIT_HZ]      = {"Hz",                  1,              1,     0,   1, {0, 0, -1}, 0, false},
    [UNIT_W]       = {"W",                   1,              1,     0,   1, {2, 1, -3}, 0, false},
    [UNIT_PA]      = {"Pa",                  1,              1,     0,   1, {-1, 1, -2}, 0, false},
    [UNIT_PERCENT] = {"percent",             1,            100,     0,   1, {0}, 0, false},
};

typedef struct {
    const char *name;
    unsigned unit;
} quantity_alias_t;

static const uint32_t bucket_seeds[61] = {
    2,     69,     2,     4,     2,     629,     116,     510,     66,     7,
    28,     1,     9,     11,     13,     91,     320,     20,     135,     3,
    17,     67,     225,     53,     42,     715,     7,     9,     50,     118,
    228,     5,     3,     279,     32,     1,     58,     9,     51,     2,
    9,     7,     412,     2,     170,     182,     234,     283,     1385,     6,
    681,     3004,     27,     102,     25,     5150,     521,     2040,     93,     1253,
    4114,
};

static const quantity_alias_t aliases[273] = {
    [  0] = {"yard",                          UNIT_YD},
    [  1] = {"uk tons",                       UNIT_UKTON},
    [  2] = {"yd",                            UNIT_YD},
    [  3] = {"arc seconds",                   UNIT_ARCSEC},
    [  4] = {"leagues",                       UNIT_LEA},
    [  5] = {"US fluid ounces",               UNIT_USFLOZ},
    [  6] = {"giga electron volts",           UNIT_GEV},
    [  7] = {"liter",                         UNIT_L},
    [  8] = {"uk_gal",                        UNIT_UKGAL},
    [  9] = {"uk_pt",                         UNIT_UKPT},
    [ 10] = {"UK pints",                      UNIT_UKPT},
    [ 11] = {"UK ton",                        UNIT_UKTON},
    [ 12] = {"ly",                            UNIT_LY},
    [ 13] = {"nanoseconds",                   UNIT_NS},
    [ 14] = {"AU",                            UNIT_AU},
    [ 15] = {"oz",                            UNIT_OZ},
    [ 16] = {"US liquid pint",                UNIT_USPT},
    [ 17] = {"gram",                          UNIT_G},
    [ 18] = {"electron-volts",                UNIT_EV},
    [ 19] = {"°",                            UNIT_DEG},
    [ 20] = {"delta_degF",                    UNIT_DF},
    [ 21] = {"mil",                           UNIT_MIL},
    [ 22] = {"feet",                          UNIT_FT},
    [ 23] = {"″",                           UNIT_ARCSEC},
    [ 24] = {"centimetres",                   UNIT_CM},
    [ 25] = {"millilitres",                   UNIT_ML},
    [ 26] = {"tonnes",                        UNIT_T},
    [ 27] = {"mils",                          UNIT_MIL},
    [ 28] = {"GeV",                           UNIT_GEV},
    [ 29] = {"us_gal",                        UNIT_USGAL},
    [ 30] = {"rad",                           UNIT_RAD},
    [ 31] = {"millilitre",                    UNIT_ML},
    [ 32] = {"joules",                        UNIT_J},
    [ 33] = {"us_fl_oz",                      UNIT_USFLOZ},
    [ 34] = {"Celsius",                       UNIT_C},
    [ 35] = {"foot pounds",                   UNIT_FTLBF},
    [ 36] = {"microsecond",                   UNIT_US},
    [ 37] = {"lbs",                           UNIT_LB},
    [ 38] = {"kg",                            UNIT_KG},
    [ 39] = {"metres",                        UNIT_M},
    [ 40] = {"uk fluid oz",                   UNIT_UKFLOZ},
    [ 41] = {"litre",                         UNIT_L},
    [ 42] = {"inch",                          UNIT_IN},
    [ 43] = {"J",                             UNIT_J},
    [ 44] = {"watt",                          UNIT_W},
    [ 45] = {"stone",                         UNIT_ST},
    [ 46] = {"arcsec",                        UNIT_ARCSEC},
    [ 47] = {"eV",                            UNIT_EV},
    [ 48] = {"gradian",                       UNIT_GRAD},
    [ 49] = {"hours",                         UNIT_H},
    [ 50] = {"fur",                           UNIT_FUR},
    [ 51] = {"US ton",                        UNIT_USTON},
    [ 52] = {"lb",                            UNIT_LB},
    [ 53] = {"Δ°F",                         UNIT_DF},
    [ 54] = {"short tons",                    UNIT_USTON},
    [ 55] = {"uk pints",                      UNIT_UKPT},
    [ 56] = {"kilometre",                     UNIT_KM},
    [ 57] = {"gons",                          UNIT_GRAD},
    [ 58] = {"uk_ton",                        UNIT_UKTON},
    [ 59] = {"millisecond",                   UNIT_MS},
    [ 60] = {"British tons",                  UNIT_UKTON},
    [ 61] = {"arcseconds",                    UNIT_ARCSEC},
    [ 62] = {"grad",                          UNIT_GRAD},
    [ 63] = {"giga-electronvolts",            UNIT_GEV},
    [ 64] = {"giga electronvolt",             UNIT_GEV},
    [ 65] = {"US fl oz",                      UNIT_USFLOZ},
    [ 66] = {"metric tons",                   UNIT_T},
    [ 67] = {"deg C",                         UNIT_C},
    [ 68] = {"Δ°C",                         UNIT_DC},
    [ 69] = {"kelvin",                        UNIT_K},
    [ 70] = {"light-year",                    UNIT_LY},
    [ 71] = {"deg",                           UNIT_DEG},
    [ 72] = {"newtons",                       UNIT_N},
    [ 73] = {"arcminutes",                    UNIT_ARCMIN},
    [ 74] = {"′",                           UNIT_ARCMIN},
    [ 75] = {"UK pint",                       UNIT_UKPT},
    [ 76] = {"liters",                        UNIT_L},
    [ 77] = {"league",                        UNIT_LEA},
    [ 78] = {"imperial ton",                  UNIT_UKTON},
    [ 79] = {"parsecs",                       UNIT_PC},
    [ 80] = {"kelvins",                       UNIT_K},
    [ 81] = {"lbf",                           UNIT_LBF},
    [ 82] = {"UK fluid ounces",               UNIT_UKFLOZ},
    [ 83] = {"giga electronvolts",            UNIT_GEV},
    [ 84] = {"electron volt",                 UNIT_EV},
    [ 85] = {"uk ton",                        UNIT_UKTON},
    [ 86] = {"A",                             UNIT_A},
    [ 87] = {"us ton",                        UNIT_USTON},
    [ 88] = {"degree",                        UNIT_DEG},
    [ 89] = {"foot-pound",                    UNIT_FTLBF},
    [ 90] = {"pound-force",                   UNIT_LBF},
    [ 91] = {"Hz",                            UNIT_HZ},
    [ 92] = {"imperial gallon",               UNIT_UKGAL},
    [ 93] = {"degC",                          UNIT_C},
    [ 94] = {"us gallon",                     UNIT_USGAL},
    [ 95] = {"furlongs",                      UNIT_FUR},
    [ 96] = {"Pa",                            UNIT_PA},
    [ 97] = {"hour",                          UNIT_H},
    [ 98] = {"metric ton",                    UNIT_T},
    [ 99] = {"°C",                           UNIT_C},
    [100] = {"UK fluid ounce",                UNIT_UKFLOZ},
    [101] = {"astronomical units",            UNIT_AU},
    [102] = {"mL",                            UNIT_ML},
    [103] = {"us pints",                      UNIT_USPT},
    [104] = {"yards",                         UNIT_YD},
    [105] = {"grads",                         UNIT_GRAD},
    [106] = {"millimetre",                    UNIT_MM},
    [107] = {"ml",                            UNIT_ML},
    [108] = {"sec",                           UNIT_S},
    [109] = {"cm",                            UNIT_CM},
    [110] = {"amperes",                       UNIT_A},
    [111] = {"US gallons",                    UNIT_USGAL},
    [112] = {"troy ounces",                   UNIT_OZT},
    [113] = {"microseconds",                  UNIT_US},
    [114] = {"metre",                         UNIT_M},
    [115] = {"imperial pint",                 UNIT_UKPT},
    [116] = {"us fluid ounces",               UNIT_USFLOZ},
    [117] = {"L",                             UNIT_L},
    [118] = {"degrees",                       UNIT_DEG},
    [119] = {"imperial tons",                 UNIT_UKTON},
    [120] = {"arcsecond",                     UNIT_ARCSEC},
    [121] = {"watts",                         UNIT_W},
    [122] = {"giga electron volt",            UNIT_GEV},
    [123] = {"pounds",                        UNIT_LB},
    [124] = {"kilograms",                     UNIT_KG},
    [125] = {"uk fluid ounces",               UNIT_UKFLOZ},
    [126] = {"pc",                            UNIT_PC},
    [127] = {"g",                             UNIT_G},
    [128] = {"kilogram",                      UNIT_KG},
    [129] = {"kilometres",                    UNIT_KM},
    [130] = {"meter",                         UNIT_M},
    [131] = {"radians",                       UNIT_RAD},
    [132] = {"astronomical unit",             UNIT_AU},
    [133] = {"stones",                        UNIT_ST},
    [134] = {"Fahrenheit",                    UNIT_F},
    [135] = {"moles",                         UNIT_MOL},
    [136] = {"gigaelectronvolts",             UNIT_GEV},
    [137] = {"h",                             UNIT_H},
    [138] = {"long tons",                     UNIT_UKTON},
    [139] = {"µs",                           UNIT_US},
    [140] = {"t",                             UNIT_T},
    [141] = {"US gallon",                     UNIT_USGAL},
    [142] = {"uk_fl_oz",                      UNIT_UKFLOZ},
    [143] = {"electron-volt",                 UNIT_EV},
    [144] = {"imperial gallons",              UNIT_UKGAL},
    [145] = {"uk fluid ounce",                UNIT_UKFLOZ},
    [146] = {"foot",                          UNIT_FT},
    [147] = {"au",                            UNIT_AU},
    [148] = {"cd",                            UNIT_CD},
    [149] = {"arc second",                    UNIT_ARCSEC},
    [150] = {"K",                             UNIT_K},
    [151] = {"mole",                          UNIT_MOL},
    [152] = {"light year",                    UNIT_LY},
    [153] = {"NATO mils",                     UNIT_MIL},
    [154] = {"arc minutes",                   UNIT_ARCMIN},
    [155] = {"US fluid ounce",                UNIT_USFLOZ},
    [156] = {"NATO mil",                      UNIT_MIL},
    [157] = {"st",                            UNIT_ST},
    [158] = {"grams",                         UNIT_G},
    [159] = {"UK fluid oz",                   UNIT_UKFLOZ},
    [160] = {"us pint",                       UNIT_USPT},
    [161] = {"s",                             UNIT_S},
    [162] = {"hrs",                           UNIT_H},
    [163] = {"second",                        UNIT_S},
    [164] = {"milliseconds",                  UNIT_MS},
    [165] = {"troy oz",                       UNIT_OZT},
    [166] = {"ozt",                           UNIT_OZT},
    [167] = {"ns",                            UNIT_NS},
    [168] = {"minute",                        UNIT_MIN},
    [169] = {"uk pint",                       UNIT_UKPT},
    [170] = {"US fluid oz",                   UNIT_USFLOZ},
    [171] = {"UK gallon",                     UNIT_UKGAL},
    [172] = {"metric-tons",                   UNIT_T},
    [173] = {"meters",                        UNIT_M},
    [174] = {"UK fl oz",                      UNIT_UKFLOZ},
    [175] = {"metric-ton",                    UNIT_T},
    [176] = {"ounce",                         UNIT_OZ},
    [177] = {"short-ton",                     UNIT_USTON},
    [178] = {"uk gallons",                    UNIT_UKGAL},
    [179] = {"days",                          UNIT_DAY},
    [180] = {"ampere",                        UNIT_A},
    [181] = {"furlong",                       UNIT_FUR},
    [182] = {"light-years",                   UNIT_LY},
    [183] = {"angular mils",                  UNIT_MIL},
    [184] = {"ounces",                        UNIT_OZ},
    [185] = {"°F",                           UNIT_F},
    [186] = {"miles",                         UNIT_MI},
    [187] = {"US pint",                       UNIT_USPT},
    [188] = {"electron volts",                UNIT_EV},
    [189] = {"US pints",                      UNIT_USPT},
    [190] = {"us_ton",                        UNIT_USTON},
    [191] = {"electronvolts",                 UNIT_EV},
    [192] = {"picosecond",                    UNIT_PS},
    [193] = {"long-tons",                     UNIT_UKTON},
    [194] = {"foot pound",                    UNIT_FTLBF},
    [195] = {"%",                             UNIT_PERCENT},
    [196] = {"light years",                   UNIT_LY},
    [197] = {"mm",                            UNIT_MM},
    [198] = {"parsec",                        UNIT_PC},
    [199] = {"picoseconds",                   UNIT_PS},
    [200] = {"radian",                        UNIT_RAD},
    [201] = {"short ton",                     UNIT_USTON},
    [202] = {"tonne",                         UNIT_T},
    [203] = {"British ton",                   UNIT_UKTON},
    [204] = {"arc minute",                    UNIT_ARCMIN},
    [205] = {"deg F",                         UNIT_F},
    [206] = {"degF",                          UNIT_F},
    [207] = {"gigaelectronvolt",              UNIT_GEV},
    [208] = {"pounds-force",                  UNIT_LBF},
    [209] = {"imperial fluid ounce",          UNIT_UKFLOZ},
    [210] = {"US tons",                       UNIT_USTON},
    [211] = {"seconds",                       UNIT_S},
    [212] = {"long-ton",                      UNIT_UKTON},
    [213] = {"pound",                         UNIT_LB},
    [214] = {"millimetres",                   UNIT_MM},
    [215] = {"day",                           UNIT_DAY},
    [216] = {"newton",                        UNIT_N},
    [217] = {"foot-pounds",                   UNIT_FTLBF},
    [218] = {"UK gallons",                    UNIT_UKGAL},
    [219] = {"km",                            UNIT_KM},
    [220] = {"dimensionless",                 UNIT_ONE},
    [221] = {"joule",                         UNIT_J},
    [222] = {"giga-electronvolt",             UNIT_GEV},
    [223] = {"oz_t",                          UNIT_OZT},
    [224] = {"us tons",                       UNIT_USTON},
    [225] = {"mile",                          UNIT_MI},
    [226] = {"W",                             UNIT_W},
    [227] = {"nato_mil",                      UNIT_MIL},
    [228] = {"electronvolt",                  UNIT_EV},
    [229] = {"in",                            UNIT_IN},
    [230] = {"min",                           UNIT_MIN},
    [231] = {"mol",                           UNIT_MOL},
    [232] = {"litres",                        UNIT_L},
    [233] = {"US liquid gallon",              UNIT_USGAL},
    [234] = {"long ton",                      UNIT_UKTON},
    [235] = {"mi",                            UNIT_MI},
    [236] = {"us_pt",                         UNIT_USPT},
    [237] = {"uk gallon",                     UNIT_UKGAL},
    [238] = {"minutes",                       UNIT_MIN},
    [239] = {"short-tons",                    UNIT_USTON},
    [240] = {"pascal",                        UNIT_PA},
    [241] = {"us fluid oz",                   UNIT_USFLOZ},
    [242] = {"gon",                           UNIT_GRAD},
    [243] = {"arcminute",                     UNIT_ARCMIN},
    [244] = {"inches",                        UNIT_IN},
    [245] = {"us",                            UNIT_US},
    [246] = {"delta_degC",                    UNIT_DC},
    [247] = {"pascals",                       UNIT_PA},
    [248] = {"candelas",                      UNIT_CD},
    [249] = {"hr",                            UNIT_H},
    [250] = {"arcmin",                        UNIT_ARCMIN},
    [251] = {"1",                             UNIT_ONE},
    [252] = {"hertz",                         UNIT_HZ},
    [253] = {"l",                             UNIT_L},
    [254] = {"us gallons",                    UNIT_USGAL},
    [255] = {"nanosecond",                    UNIT_NS},
    [256] = {"ps",                            UNIT_PS},
    [257] = {"ft_lbf",                        UNIT_FTLBF},
    [258] = {"d",                             UNIT_DAY},
    [259] = {"troy ounce",                    UNIT_OZT},
    [260] = {"centimetre",                    UNIT_CM},
    [261] = {"candela",                       UNIT_CD},
    [262] = {"ft",                            UNIT_FT},
    [263] = {"μs",                           UNIT_US},
    [264] = {"us fluid ounce",                UNIT_USFLOZ},
    [265] = {"lea",                           UNIT_LEA},
    [266] = {"UK tons",                       UNIT_UKTON},
    [267] = {"gradians",                      UNIT_GRAD},
    [268] = {"percent",                       UNIT_PERCENT},
    [269] = {"m",                             UNIT_M},
    [270] = {"N",                             UNIT_N},
    [271] = {"ms",                            UNIT_MS},
    [272] = {"angular mil",                   UNIT_MIL},
};

/* Direct indexing keeps the shared physical definitions out of duplicated scale literals. */
static const number_t *const quantity_scale_constants[UNIT_COUNT][2] = {
    [UNIT_AU]    = {&NUM_ASTRONOMICAL_UNIT, NULL},
    [UNIT_LY]    = {&NUM_SPEED_OF_LIGHT,    &NUM_JULIAN_YEAR},
    [UNIT_PC]    = {&NUM_ASTRONOMICAL_UNIT, NULL},
    [UNIT_EV]    = {&NUM_ELEMENTARY_CHARGE, NULL},
    [UNIT_GEV]   = {&NUM_ELEMENTARY_CHARGE, NULL},
    [UNIT_LBF]   = {&NUM_STANDARD_GRAVITY,  NULL},
    [UNIT_FTLBF] = {&NUM_STANDARD_GRAVITY,  NULL},
};

static bool quantity_apply_scale_constant(quantity_unit_t *unit, const number_t *constant)
{
    if (!constant)
        return true;
    number_t numerator = {0}, denominator = {0};
    if (!num_get_fraction_parts(*constant, &numerator, &denominator))
        return false;
    number_t top = num_mul(unit->numerator, numerator);
    number_t bottom = num_mul(unit->denominator, denominator);
    num_destroy(&numerator);
    num_destroy(&denominator);
    num_destroy(&unit->numerator);
    num_destroy(&unit->denominator);
    unit->numerator = top;
    unit->denominator = bottom;
    return num_is_finite(top) && num_is_finite(bottom);
}

static uint32_t quantity_alias_hash(const char *name, size_t length, uint32_t seed)
{
    for (size_t i = 0; i < length; ++i)
        seed = (seed ^ (unsigned char)name[i]) * UINT32_C(16777619);
    return seed;
}

/* LP64 uses one constructor; smaller long widths build exact integers from bounded binary chunks. */
static number_t quantity_integer(uint64_t value)
{
    if (value <= (uint64_t)LONG_MAX)
        return num_create_from_long((long)value);
    number_t result = num_create_from_long((long)(value >> 48));
    number_t base = num_create_from_long(65536);
    for (int shift = 32; shift >= 0; shift -= 16) {
        number_t chunk = num_create_from_long((long)((value >> shift) & UINT64_C(65535)));
        number_t product = num_mul(result, base);
        number_t next = num_add(product, chunk);
        num_destroy(&chunk);
        num_destroy(&product);
        num_destroy(&result);
        result = next;
    }
    num_destroy(&base);
    return result;
}

bool quantity_unit_lookup(quantity_unit_t *unit, const char *name, size_t length)
{
    uint32_t bucket = quantity_alias_hash(name, length, UINT32_C(2166136261)) %
                      (sizeof bucket_seeds / sizeof *bucket_seeds);
    uint32_t slot = quantity_alias_hash(name, length, bucket_seeds[bucket]) % (sizeof aliases / sizeof *aliases);
    const quantity_alias_t *alias = &aliases[slot];
    if (!alias->name || strlen(alias->name) != length || memcmp(alias->name, name, length))
        return false;
    const quantity_definition_t *definition = &definitions[alias->unit];
    quantity_unit_init(unit);
    num_destroy(&unit->numerator);
    num_destroy(&unit->denominator);
    num_destroy(&unit->offset);
    unit->numerator = quantity_integer(definition->numerator);
    unit->denominator = quantity_integer(definition->denominator);
    unit->offset = num_create_from_frac(definition->offset_numerator, definition->offset_denominator);
    if (!quantity_apply_scale_constant(unit, quantity_scale_constants[alias->unit][0]) ||
        !quantity_apply_scale_constant(unit, quantity_scale_constants[alias->unit][1])) {
        quantity_unit_clear(unit);
        return false;
    }
    for (unsigned i = 0; i < QUANTITY_AXES; ++i)
        unit->powers[i].numerator = definition->dimensions[i];
    unit->powers[QUANTITY_PI].numerator = definition->pi;
    unit->point_allowed = definition->point;
    unit->name = string_new_with(definition->name);
    return unit->name != NULL;
}
