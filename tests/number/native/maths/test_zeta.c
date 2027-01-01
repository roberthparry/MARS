/**
 * @file test_zeta.c
 * @brief Native inverse-zeta values, ordinals, precision and ownership against independent numerical digits.
 *
 * Published zero-height intervals distinguish ordinals; archived MPC summation checks forward values
 * and residuals independently of native coefficients and arithmetic. Real and complex
 * source precision, conjugation and invalid discrete indices are stateful executable fixtures. Reference
 * libraries are linked only into this test programme, never the independent implementation archive.
 * Persistent dyadic contour disks check the native enclosures against separate MPC values in every host rounding mode.
 */
#include <errno.h>
#include <fenv.h>
#include <limits.h>
#include <math.h>
#include <mpc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sqlite3.h>

#include "legacy_number-t.h"
#include "number-t.h"
#include "string-t.h"
#define MARS_NUMBER_REFERENCE_INTERNAL_ACCESS
#include "number_oracle_internal.h"
#define MARS_NUMBER_NUMERIC_INTERNAL_ACCESS
#include "number_numeric.h"
#define MARS_NUMBER_INTEGER_INTERNAL_ACCESS
#include "number_integer.h"
#define MARS_SHARED_NUMBER_ZETA_INVERSE_INTERNAL_ACCESS
#include "number_zeta_inverse.h"
#define MARS_NUMBER_ZETA_INTERNAL_ACCESS
#include "number_zeta.h"

static unsigned assertions;

static void require(bool condition, const char *label, size_t bits)
{
    ++assertions;
    if (!condition) {
        fprintf(stderr, "FAIL zeta p=%zu: %s (errno=%d)\n", bits, label, errno);
        exit(1);
    }
}

static bool finite_le(legacy_number_t value, legacy_number_t bound)
{
    return legacy_num_is_finite(value) && legacy_num_is_finite(bound) && legacy_num_le(value, bound);
}

static legacy_number_t probe_reference_value(long double real, long double imaginary)
{
    char first[80], second[80];
    snprintf(first, sizeof first, "%.24Lg", real);
    snprintf(second, sizeof second, "%.24Lg", imaginary);
    return legacy_num_add(legacy_num_create_from_string(first),
                           legacy_num_mul(LEGACY_NUM_I, legacy_num_create_from_string(second)));
}

static legacy_number_t reference_component(mpfr_srcptr component)
{
    char *text = NULL;
    int digits = (int)(mpfr_get_prec(component) * .30103) + 8;
    require(mpfr_number_p(component) && mpfr_asprintf(&text, "%.*Rg", digits, component) > 0,
            "finite archived MPC component", legacy_num_get_default_prec_bits());
    legacy_number_t result = legacy_num_create_from_string(text);
    mpfr_free_str(text);
    return result;
}

static legacy_number_t reference_value(mpc_srcptr value)
{
    return legacy_num_add(reference_component(mpc_realref(value)),
        legacy_num_mul(LEGACY_NUM_I, reference_component(mpc_imagref(value))));
}

/* The archived convenience wrapper caps its endpoint at 131136. Retain its separate
 * summation and tail arithmetic, explicitly selecting the larger high-height endpoint. */
static void reference_sum(mpc_srcptr input, legacy_number_t *value, legacy_number_t *slope)
{
    size_t bits = legacy_num_get_default_prec_bits();
    unsigned long endpoint = 128 + (unsigned long)ceil(fabs(mpfr_get_d(mpc_imagref(input), MPFR_RNDU)) / 2);
    if (endpoint < 128 + bits / 8) endpoint = 128 + bits / 8;
    mpc_t sum, derivative, base;
    mpc_init2(sum, bits + 192); mpc_init2(derivative, bits + 192); mpc_init2(base, bits + 192);
    mpc_set_ui(base, endpoint, MPC_RNDNN);
    legacy_number_zeta_finite_sum(sum, slope ? derivative : NULL, input, endpoint);
    int status = legacy_number_zeta_tail(sum, slope ? derivative : NULL, input, base, bits, 2 * bits + 128, 32);
    require(!status, "archived high-height Euler–Maclaurin tail converges", bits);
    *value = reference_value(sum);
    if (slope) *slope = reference_value(derivative);
    mpc_clear(base); mpc_clear(derivative); mpc_clear(sum);
}

static legacy_number_t probe_reference_zeta(long double real, long double imaginary)
{
    if (fabsl(imaginary) <= 65536) return legacy_num_zeta(probe_reference_value(real, imaginary));
    mpc_t source;
    mpc_init2(source, legacy_num_get_default_prec_bits() + 192);
    mpfr_set_ld(mpc_realref(source), real, MPFR_RNDN);
    mpfr_set_ld(mpc_imagref(source), imaginary, MPFR_RNDN);
    legacy_number_t value;
    reference_sum(source, &value, NULL);
    mpc_clear(source);
    return value;
}

/* Dyadic offsets keep every sampled source exact in both native and reference arithmetic. */
static void check_probe_disks(void)
{
    static const long double offsets[][2] = {
        {0,0}, {1,0}, {-1,0}, {0,1}, {0,-1}, {.5L,.5L}, {.5L,-.5L}, {-.5L,.5L}, {-.5L,-.5L},
        {.75L,.5L}, {.75L,-.5L}, {-.75L,.5L}, {-.75L,-.5L}, {.5L,.75L}, {.5L,-.75L},
        {-.5L,.75L}, {-.5L,-.75L}
    };
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT id,real,imaginary,radius,target_real,target_imaginary,target_radius "
                              "FROM zeta_probe_case ORDER BY id", -1, &rows, NULL) == SQLITE_OK,
            "persistent contour fixtures", 256);
    int saved_mode = fegetround(), status;
    size_t saved_reference = legacy_num_get_default_prec_bits(), records = 0;
    legacy_num_set_default_prec_bits(256);
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        LEGACY_NUM_SCOPE(record_scope);
        require(!fesetround(FE_TONEAREST), "parse exact dyadic contour samples", 256);
        long double point[] = {strtold((const char *)sqlite3_column_text(rows, 1), NULL),
                               strtold((const char *)sqlite3_column_text(rows, 2), NULL)};
        long double radius = strtold((const char *)sqlite3_column_text(rows, 3), NULL);
        long double target[] = {strtold((const char *)sqlite3_column_text(rows, 4), NULL),
                                strtold((const char *)sqlite3_column_text(rows, 5), NULL)};
        long double target_radius = strtold((const char *)sqlite3_column_text(rows, 6), NULL);
        size_t samples = radius || target_radius ? sizeof offsets / sizeof *offsets : 1;
        fprintf(stderr, "Probe fixture %d: %zu independent samples, four host rounding modes\n",
                sqlite3_column_int(rows, 0), samples);
        legacy_number_t references[sizeof offsets / sizeof *offsets];
        for (size_t sample = 0; sample < samples; ++sample) {
            long double real = point[0] + radius * offsets[sample][0];
            long double imaginary = point[1] + radius * offsets[sample][1];
            legacy_number_t source = probe_reference_value(real, imaginary);
            legacy_number_t captured = probe_reference_value(target[0] + target_radius * offsets[sample][1],
                                                             target[1] + target_radius * offsets[sample][0]);
            references[sample] = real == 1 && imaginary == 0 ? LEGACY_NUM_ONE :
                legacy_num_mul(legacy_num_sub(source, LEGACY_NUM_ONE),
                    legacy_num_sub(probe_reference_zeta(real, imaginary), captured));
            require(legacy_num_is_finite(references[sample]), "finite independent contour reference", 256);
        }
        for (size_t mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
            require(!fesetround(modes[mode]), "contour host rounding selection", 256);
            long double value[2], error;
            require(number_zeta_probe(point, radius, target, target_radius, value, &error, NULL) &&
                    isfinite(error), "finite contour enclosure", 256);
            for (size_t sample = 0; sample < samples; ++sample) {
                LEGACY_NUM_SCOPE(scope);
                legacy_number_t actual = references[sample];
                legacy_number_t centre = probe_reference_value(value[0], value[1]);
                legacy_number_t bound = probe_reference_value(error, 0);
                require(legacy_num_is_finite(actual) && legacy_num_is_finite(centre) && legacy_num_is_finite(bound) &&
                        finite_le(legacy_num_abs(legacy_num_sub(actual, centre)), bound),
                        "independent MPC samples stay inside the native contour disk", 256);
                if (!radius && !target_radius) {
                    legacy_number_t tight = legacy_num_ldexp(legacy_num_add(LEGACY_NUM_ONE, legacy_num_abs(actual)), -27);
                    require(finite_le(legacy_num_abs(legacy_num_sub(actual, centre)), tight),
                            "RS correction formula has independent point accuracy beyond its conservative allowance", 256);
                }
            }
            require(fegetround() == modes[mode], "probe preserves host rounding", 256);
        }
        ++records;
    }
    require(status == SQLITE_DONE && records, "complete contour fixture selection", 256);
    require(!fesetround(saved_mode) && !legacy_num_set_default_prec_bits(saved_reference),
            "restore contour reference and host settings", 256);
    sqlite3_finalize(rows);
    sqlite3_close(database);
}

/* Independent analytic log-gamma values check phase unwrapping, not just its value modulo pi. */
static void check_zero_counts(void)
{
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT height,expected FROM zeta_zero_count_case ORDER BY id",
                               -1, &rows, NULL) == SQLITE_OK, "persistent global count fixtures", 384);
    int saved_mode = fegetround(), status;
    size_t saved_reference = legacy_num_get_default_prec_bits(), records = 0;
    legacy_num_set_default_prec_bits(384);
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        require(!fesetround(FE_TONEAREST), "parse global count height", 384);
        long double height = strtold((const char *)sqlite3_column_text(rows, 0), NULL);
        int expected = sqlite3_column_int(rows, 1);
        for (size_t mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
            LEGACY_NUM_SCOPE(scope);
            require(!fesetround(modes[mode]), "global count host rounding selection", 384);
            long double phase, error;
            require(number_zeta_theta_probe(height, &phase, &error) && isfinite(error),
                    "finite continuous theta enclosure", 384);
            legacy_number_t half_height = probe_reference_value(height / 2, 0);
            legacy_number_t source = legacy_num_add(legacy_num_create_from_frac(1, 4),
                                                      legacy_num_mul(LEGACY_NUM_I, half_height));
            legacy_number_t reference = legacy_num_sub(legacy_num_imag_part(legacy_num_lgamma(source)),
                legacy_num_mul(half_height, legacy_num_ln(LEGACY_NUM_PI)));
            require(legacy_num_is_finite(reference) &&
                    finite_le(legacy_num_abs(legacy_num_sub(reference, probe_reference_value(phase, 0))),
                                   probe_reference_value(error, 0)), "independent MPC continuous theta phase", 384);
            unsigned count = UINT_MAX;
            bool counted = number_zeta_zero_count(height, NULL, NULL, &count);
            require(expected < 0 ? !counted && count == UINT_MAX : counted && count == (unsigned)expected,
                    expected < 0 ? "uncertain zero boundary preserves output" : "global ordinal count", 384);
            require(fegetround() == modes[mode], "global count preserves host rounding", 384);
        }
        ++records;
    }
    require(status == SQLITE_DONE && records, "complete global count fixture selection", 384);
    require(!fesetround(saved_mode) && !legacy_num_set_default_prec_bits(saved_reference),
            "restore global count reference and host settings", 384);
    sqlite3_finalize(rows);
    sqlite3_close(database);
}

static void check_rs_selection(void)
{
    static const int modes[] = {FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO};
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT real,imaginary,radius,expected FROM zeta_rs_case ORDER BY id",
                               -1, &rows, NULL) == SQLITE_OK, "persistent Riemann--Siegel selections", 64);
    int saved_mode = fegetround(), status;
    size_t records = 0;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        long double point[] = {strtold((const char *)sqlite3_column_text(rows, 0), NULL),
                               strtold((const char *)sqlite3_column_text(rows, 1), NULL)};
        long double radius = strtold((const char *)sqlite3_column_text(rows, 2), NULL);
        int expected = sqlite3_column_int(rows, 3);
        for (size_t mode = 0; mode < sizeof modes / sizeof *modes; ++mode) {
            require(!fesetround(modes[mode]), "Riemann--Siegel host rounding selection", 64);
            long double value[2] = {-17, 19}, error = 23;
            int actual = number_zeta_rs_probe(point, radius, value, &error);
            require(actual == expected && (actual ? isfinite(error) && error >= 0 :
                    value[0] == -17 && value[1] == 19 && error == 23),
                    "supported disks or unchanged Euler--Maclaurin fallback destinations", 64);
            require(fegetround() == modes[mode], "Riemann--Siegel preserves the host mode", 64);
        }
        ++records;
    }
    require(status == SQLITE_DONE && records && !fesetround(saved_mode), "complete and restore RS selections", 64);
    sqlite3_finalize(rows);
    sqlite3_close(database);
}

/* Borrowers must survive extension of the factor table without changing an existing prefix. */
static void check_factor_growth(void)
{
    size_t first_count = 0, second_count = 0;
    const unsigned *first = numf_zeta_factor_view(64, &first_count);
    require(first && first_count > 64, "initial factor prefix", 64);
    unsigned snapshot[65];
    memcpy(snapshot, first, sizeof snapshot);
    const unsigned *second = numf_zeta_factor_view(200003, &second_count);
    require(second && first == second && second_count > 200003 && !memcmp(snapshot, first, sizeof snapshot),
            "factor extension preserves existing pointers and entries", 64);
    for (unsigned value = 2; value <= 200003; ++value) {
        unsigned factor = second[value];
        bool prime = factor >= 2 && factor <= value;
        for (unsigned divisor = 2; prime && divisor <= factor / divisor; ++divisor)
            if (!(factor % divisor)) prime = false;
        require(prime && value % factor == 0, "valid indexed prime divisor after growth", 64);
    }
    require(second[200003] == 200003 && second[100000] == 2 && second[99999] == 3,
            "large prime and composite factor fixtures", 64);
    size_t unchanged = 17;
    require(!numf_zeta_factor_view(UINT_MAX, &unchanged) && unchanged == 17 && errno == ERANGE,
            "factor range rejection preserves its destination", 64);
}

static legacy_number_t copied_real(number_t source)
{
    number_t numerator = {0}, denominator = {0};
    if (!number_real_fraction_parts(source, &numerator, &denominator)) return LEGACY_NUM_NAN;
    char *a = num_to_c_string(numerator), *b = num_to_c_string(denominator);
    legacy_number_t value = a && b ?
        legacy_num_div(legacy_num_create_from_string(a), legacy_num_create_from_string(b)) : LEGACY_NUM_NAN;
    free(a); free(b);
    num_destroy(&numerator); num_destroy(&denominator);
    return value;
}

static legacy_number_t copied(number_t source)
{
    number_t real = num_real_part(source), imaginary = num_imag_part(source);
    legacy_number_t a = copied_real(real), b = copied_real(imaginary);
    legacy_number_t value = legacy_num_is_zero(b) ? a : legacy_num_add(a, legacy_num_mul(LEGACY_NUM_I, b));
    num_destroy(&real); num_destroy(&imaginary);
    return value;
}

static void reference_input_component(mpfr_ptr out, number_t input)
{
    number_t numerator = {0}, denominator = {0};
    require(number_real_fraction_parts(input, &numerator, &denominator),
            "exact independent reference input fraction", mpfr_get_prec(out));
    char *a = num_to_c_string(numerator), *b = num_to_c_string(denominator);
    mpfr_t divisor;
    mpfr_init2(divisor, mpfr_get_prec(out));
    require(a && b && !mpfr_set_str(out, a, 10, MPFR_RNDN) && !mpfr_set_str(divisor, b, 10, MPFR_RNDN),
            "copy exact native source into independent MPC", mpfr_get_prec(out));
    mpfr_div(out, out, divisor, MPFR_RNDN);
    mpfr_clear(divisor);
    free(a); free(b);
    num_destroy(&numerator); num_destroy(&denominator);
}

static void reference_pair(number_t input, legacy_number_t *value, legacy_number_t *slope)
{
    number_t real = num_real_part(input), imaginary = num_imag_part(input);
    bool explicit_endpoint = fabs(num_to_double(imaginary)) > 65536;
    if (!explicit_endpoint) {
        legacy_number_t source = copied(input);
        *value = legacy_num_zeta(source);
        if (slope) *slope = legacy_num_zetap(source);
        explicit_endpoint = !legacy_num_is_finite(*value) || (slope && !legacy_num_is_finite(*slope));
    }
    if (explicit_endpoint) {
        mpc_t source;
        mpc_init2(source, legacy_num_get_default_prec_bits() + 192);
        reference_input_component(mpc_realref(source), real);
        reference_input_component(mpc_imagref(source), imaginary);
        reference_sum(source, value, slope);
        mpc_clear(source);
    }
    num_destroy(&real); num_destroy(&imaginary);
    require(legacy_num_is_finite(*value) && (!slope || legacy_num_is_finite(*slope)),
            "finite independent forward reference pair", legacy_num_get_default_prec_bits());
}

static number_t fixture(const char *text, size_t bits)
{
    if (!strcmp(text, "pi")) return NUM_PI;
    if (!strchr(text, 'i')) return num_create_from_string(text);
    char *end;
    double real = strtod(text, &end), imaginary = strtod(end, &end);
    require(*end == 'i' && !end[1], "binary-exact complex fixture syntax", bits);
    return num_const_prec(num_create_from_parts(num_create_from_double(real),
                            num_create_from_double(imaginary)), bits);
}

static bool component_agrees(legacy_number_t actual, legacy_number_t expected, size_t bits)
{
    if (legacy_num_is_zero(expected)) return legacy_num_is_zero(actual);
    legacy_number_t tolerance = legacy_num_mul(legacy_num_abs(expected), legacy_num_ldexp(LEGACY_NUM_ONE, 8 - (int)bits));
    return legacy_num_is_finite(actual) && legacy_num_is_finite(expected) &&
        finite_le(legacy_num_abs(legacy_num_sub(actual, expected)), tolerance);
}

static void check_forward(size_t bits, const char *text)
{
    fprintf(stderr, "Forward zeta p=%zu source=%s\n", bits, text);
    LEGACY_NUM_SCOPE(scope);
    NUM_SCOPE(native_scope);
    num_set_default_prec_bits(bits);
    legacy_num_set_default_prec_bits(3 * bits + 256);
    number_t source = fixture(text, bits), original = num_clone(source);
    legacy_number_t reference_input = !strcmp(text, "pi") ? legacy_num_const(LEGACY_NUM_PI) : copied(source);
    number_t value = num_zeta(source), slope = num_zetap(source);
    legacy_number_t actual[] = {copied(value), copied(slope)};
    legacy_number_t expected[2];
    if (!strcmp(text, "pi")) {
        expected[0] = legacy_num_zeta(reference_input);
        expected[1] = legacy_num_zetap(reference_input);
    } else reference_pair(source, &expected[0], &expected[1]);
    require(num_is_valid(value) && num_is_valid(slope), text, bits);
    require(num_get_prec_bits(value) == bits && num_get_prec_bits(slope) == bits,
            "forward value and slope retain requested precision", bits);
    for (unsigned result = 0; result < 2; ++result) {
        legacy_number_t difference = legacy_num_abs(legacy_num_sub(actual[result], expected[result]));
        if (!component_agrees(legacy_num_real_part(actual[result]), legacy_num_real_part(expected[result]), bits) ||
            !component_agrees(legacy_num_imag_part(actual[result]), legacy_num_imag_part(expected[result]), bits))
            fprintf(stderr, "result=%u absolute difference=%.8g; expected magnitude=%.8g\n", result,
                    legacy_num_to_double(difference), legacy_num_to_double(legacy_num_abs(expected[result])));
        require(component_agrees(legacy_num_real_part(actual[result]), legacy_num_real_part(expected[result]), bits),
                "independent forward real-component accuracy", bits);
        require(component_agrees(legacy_num_imag_part(actual[result]), legacy_num_imag_part(expected[result]), bits),
                "independent forward imaginary-component accuracy", bits);
    }
    require(num_eq(source, original), "forward source is unchanged", bits);
}

static void check_high_zero(size_t bits, long index, double height)
{
    LEGACY_NUM_SCOPE(scope);
    NUM_SCOPE(native_scope);
    num_set_default_prec_bits(bits);
    legacy_num_set_default_prec_bits(bits + 256);
    number_t target = num_const_prec(NUM_ZERO, bits), ordinal = num_create_from_long(index);
    number_t root = num_zetainvn(target, ordinal);
    require(num_is_valid(root) && num_get_prec_bits(root) == bits, "high zero result and precision", bits);
    legacy_number_t actual = copied(root);
    legacy_number_t reference, derivative;
    reference_pair(root, &reference, &derivative);
    legacy_number_t residual = legacy_num_abs(reference);
    legacy_number_t slope = legacy_num_abs(derivative);
    legacy_number_t tolerance = legacy_num_mul(legacy_num_ldexp(LEGACY_NUM_ONE, 2 - (int)bits),
        legacy_num_mul(legacy_num_add(LEGACY_NUM_ONE, legacy_num_abs(actual)),
                          legacy_num_add(LEGACY_NUM_ONE, slope)));
    printf("High zero n=%ld p=%zu: independent residual %.4g; rounding bound %.4g\n",
           index, bits, legacy_num_to_double(residual), legacy_num_to_double(tolerance));
    require(legacy_num_is_finite(residual) && legacy_num_is_finite(tolerance) && finite_le(residual, tolerance),
            "high zero independent MPC forward residual", bits);
    require(fabs(num_to_double(num_imag_part(root)) - height) < 1e-9 &&
            num_eq(num_real_part(root), num_create_from_frac(1, 2)), "high zero height and symmetry", bits);
    require(num_is_zero(target) && num_eq(ordinal, num_create_from_long(index)),
            "high zero leaves both borrowed inputs unchanged", bits);
}

static void check_high_zero_cases(void)
{
    sqlite3 *database = NULL;
    sqlite3_stmt *rows = NULL;
    require(sqlite3_open_v2("tests/tests.db", &database, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(database, "SELECT operation,expected FROM number_indexed_zeta_cases "
                "WHERE name IN ('index_1000_320','index_1000_352','lower_1000_320','index_10000_320',"
                "'index_30000_320','index_30000_352','lower_30000_320',"
                "'index_500000_332','index_500000_352','lower_500000_332') "
                "ORDER BY name", -1, &rows, NULL) == SQLITE_OK, "persistent high zero fixtures", 320);
    int status;
    size_t records = 0;
    while ((status = sqlite3_step(rows)) == SQLITE_ROW) {
        long index;
        size_t bits;
        require(sscanf((const char *)sqlite3_column_text(rows, 0), "%ld:%*u:%zu", &index, &bits) == 2,
                "high zero operation syntax", 320);
        char *height;
        strtod((const char *)sqlite3_column_text(rows, 1), &height);
        check_high_zero(bits, index, strtod(height, NULL));
        ++records;
    }
    require(status == SQLITE_DONE && records, "complete high zero fixture selection", 320);
    sqlite3_finalize(rows);
    sqlite3_close(database);
}

static void check_pole_neighbours(void)
{
    NUM_SCOPE(scope);
    num_set_default_prec_bits(106);
    number_t power = number_shl_floor(NUM_ONE, 2000), distance = num_div(NUM_ONE, power);
    number_t slope = num_neg(number_shl_floor(NUM_ONE, 4000));
    for (unsigned side = 0; side < 2; ++side) {
        number_t point = side ? num_sub(NUM_ONE, distance) : num_add(NUM_ONE, distance);
        number_t expected = side ? num_neg(power) : power;
        require(num_eq(num_zeta(point), expected), "exact original pole distance survives capture", 106);
        require(num_eq(num_zetap(point), slope), "pole-neighbour slope preserves its exact leading scale", 106);
    }
    require(!num_is_valid(num_zeta(NUM_ONE)) && errno == EDOM, "true pole remains a domain error", 106);
}

/* These exact targets share a coarse contour request but require different root digits. Repeating
 * one after the other checks certificate reuse without permitting reuse of a numerical answer. */
static void check_shared_certificate(size_t bits, long index)
{
    LEGACY_NUM_SCOPE(scope);
    NUM_SCOPE(native_scope);
    num_set_default_prec_bits(bits);
    legacy_num_set_default_prec_bits(bits + 160);
    number_t imaginary = num_create_from_frac(1, 4);
    number_t real[] = {
        num_create_from_frac(1, 8),
        num_div(num_create_from_string("151115727451828646838273"),
            num_create_from_string("1208925819614629174706176"))
    };
    number_t targets[] = {num_create_from_parts(real[0], imaginary),
        num_create_from_parts(real[1], imaginary)};
    number_t original[] = {num_clone(targets[0]), num_clone(targets[1])};
    number_t ordinal = num_create_from_long(index);
    number_t roots[] = {num_zetainvn(targets[0], ordinal), num_zetainvn(targets[1], ordinal)};
    number_t repeated = num_zetainvn(targets[0], ordinal);
    require(num_is_valid(roots[0]) && num_is_valid(roots[1]) && num_is_valid(repeated),
            "shared contour certificate results", bits);
    require(!num_eq(roots[0], roots[1]), "different exact sources retain different root digits", bits);
    require(num_eq(roots[0], repeated), "revisited source retains the same root rounding", bits);
    require(num_to_double(real[0]) == num_to_double(real[1]), "coarse targets coincide", bits);
    legacy_number_t tolerance = legacy_num_ldexp(LEGACY_NUM_ONE, 12 - (int)bits);
    for (unsigned i = 0; i < 2; ++i) {
        legacy_number_t actual = copied(roots[i]), target = copied(targets[i]);
        legacy_number_t residual = legacy_num_abs(legacy_num_sub(legacy_num_zeta(actual), target));
        require(legacy_num_is_finite(residual) && finite_le(residual, tolerance),
                "distinct target independent widened residual", bits);
        require(num_get_prec_bits(roots[i]) == bits, "shared certificate retains physical result precision", bits);
        require(num_eq(targets[i], original[i]), "shared certificate leaves the exact source unchanged", bits);
        double height = num_to_double(num_imag_part(roots[i]));
        require(index > 0 ? height > 0 && height < 32 : height < 0 && height > -32,
                "shared certificate retains signed ordinal", bits);
    }
    require(num_get_default_prec_bits() == bits && legacy_num_get_default_prec_bits() == bits + 160,
            "shared certificate leaves both defaults unchanged", bits);
}

static void check(size_t bits, const char *target_text, int index, double lower, double upper)
{
    LEGACY_NUM_SCOPE(scope);
    NUM_SCOPE(native_scope);
    num_set_default_prec_bits(bits);
    legacy_num_set_default_prec_bits(bits + 80);
    number_t target = fixture(target_text, bits);
    number_t original = num_clone(target);
    number_t root = num_zetainvn(target, num_create_from_long(index));
    require(num_is_valid(root), "indexed inverse converges", bits);
    require(num_get_prec_bits(root) == bits, "target precision is retained", bits);
    require(num_eq(original, target), "borrowed target is unchanged", bits);
    legacy_number_t actual = copied(root), y = legacy_num_create_from_string(target_text);
    legacy_number_t reference = legacy_num_zetainvn(y, legacy_num_create_from_long(index));
    legacy_number_t tolerance = legacy_num_ldexp(LEGACY_NUM_ONE, 12 - (int)bits);
    require(legacy_num_is_finite(actual) && legacy_num_is_finite(reference) &&
        finite_le(legacy_num_abs(legacy_num_sub(actual, reference)), tolerance), "independent inverse digits agree", bits);
    legacy_number_t residual = legacy_num_abs(legacy_num_sub(legacy_num_zeta(actual), y));
    require(legacy_num_is_finite(residual) && finite_le(residual, tolerance), "independent zeta residual", bits);
    double height = fabs(num_to_double(num_imag_part(root)));
    require(height > lower && height < upper, "published ordinal-height interval", bits);
    number_t forward = num_zeta(root);
    require(num_is_valid(forward), "native forward evaluation converges", bits);
    require(finite_le(legacy_num_abs(legacy_num_sub(copied(forward), y)), tolerance), "native forward residual", bits);
}

/* README example: selecting the first upper nontrivial zero with native owning values. */
static void readme(void)
{
    NUM_SCOPE(scope);
    num_set_default_prec_bits(106);
    number_t zero = num_zetainvn(NUM_ZERO, NUM_ONE);
    double real = num_to_double(num_real_part(zero)), imaginary = num_to_double(num_imag_part(zero));
    char output[128];
    snprintf(output, sizeof output, "First upper zeta zero: %.12f + %.12fi\n", real, imaginary);
    require(!strcmp(output, "First upper zeta zero: 0.500000000000 + 14.134725141735i\n"), "README output", 106);
    fputs(output, stdout);
}

int main(int argc, char **argv)
{
    size_t original = num_get_default_prec_bits(), reference_original = legacy_num_get_default_prec_bits();
    const size_t precisions[] = {53, 106, 256, 512};
    static const char *const points[] = {"0", "-2", "-3/2", "-63/2", "1/3", "2", "8", "31/2", "64",
        "0.5+14.125i", "2+0.125i", "-2+0.125i", "-2-0.125i", "1+0.125i", "0+32i", "63+0.125i", "pi",
        "0.5+1420i", "0.5-1420i", "0+2048i", "0.5+9878i", "0.5+20000i", "0.5+65536i",
        "0.5+100000i", "0.5+319388i", "2+319388i", "0.5-319388i", "0.5+1048576i"};
    /* Focused ordinary regressions must not launch unrelated high-ordinal contour work. The
     * default path below retains every original case and its README programme at the end. */
    const char *selection = getenv("NUMBER_ZETA_CASE");
    if (selection) {
        if (!strcmp(selection, "probe")) {
            check_probe_disks();
        } else if (!strcmp(selection, "rs")) {
            check_rs_selection();
        } else if (!strcmp(selection, "factors")) {
            check_factor_growth();
        } else if (!strcmp(selection, "counts")) {
            check_zero_counts();
        } else if (!strcmp(selection, "high_zero")) {
            check_high_zero_cases();
        } else if (!strcmp(selection, "forward")) {
            size_t count = argc > 1 ? 1 : sizeof precisions / sizeof *precisions;
            for (size_t i = 0; i < count; ++i) {
                size_t bits = argc > 1 ? strtoul(argv[1], NULL, 10) : precisions[i];
                if (argc > 2) check_forward(bits, argv[2]);
                else for (size_t point = 0; point < sizeof points / sizeof *points; ++point)
                    check_forward(bits, points[point]);
            }
            check_pole_neighbours();
        } else if (!strcmp(selection, "certificate")) {
            const size_t budgets[] = {106, 256};
            for (size_t i = 0; i < sizeof budgets / sizeof *budgets; ++i) {
                check_shared_certificate(budgets[i], 1);
                check_shared_certificate(budgets[i], -1);
            }
        } else if (!strcmp(selection, "readme")) {
            readme();
        } else {
            require(!strcmp(selection, "first_zero"), "recognised ordinary selection", original);
            check(106, "0", 1, 14, 15);
        }
        num_set_default_prec_bits(original);
        legacy_num_set_default_prec_bits(reference_original);
        printf("Native zeta selected %s: %u assertions passed\n", selection, assertions);
        return 0;
    }
    check_factor_growth();
    check_rs_selection();
    check_probe_disks();
    check_zero_counts();
    check_high_zero_cases();
    /* Sparse higher-index requests must not manufacture cached entries for preceding ordinals. */
    check(192, "0", 15, 65, 66);
    check(256, "0", 50, 143, 144);
    check(192, "0", -15, 65, 66);
    size_t count = argc > 1 ? 1 : sizeof precisions / sizeof *precisions;
    for (size_t i = 0; i < count; ++i) {
        size_t bits = argc > 1 ? strtoul(argv[1], NULL, 10) : precisions[i];
        check(bits, "0", 1, 14, 15);
        check(bits, "0", 2, 21, 22);
        check(bits, "0", -1, 14, 15);
        for (size_t point = 0; point < sizeof points / sizeof *points; ++point)
            check_forward(bits, points[point]);
    }
    check_pole_neighbours();
    check(106, "0.125+0.25i", 1, 0, 32);
    check(106, "0.125+0.25i", -1, 0, 32);
    check_shared_certificate(106, 1);
    check_shared_certificate(106, -1);
    check_shared_certificate(256, 1);
    check_shared_certificate(256, -1);
    {
        LEGACY_NUM_SCOPE(scope);
        NUM_SCOPE(native_scope);
        num_set_default_prec_bits(106);
        legacy_num_set_default_prec_bits(186);
        number_t value = num_zeta(NUM_TWO), slope = num_zetap(NUM_ZERO);
        number_t recovered = num_zetainv(value), trivial = num_zeta(num_create_from_long(-2));
        legacy_number_t tolerance = legacy_num_ldexp(LEGACY_NUM_ONE, -90);
        require(num_is_valid(value) && finite_le(legacy_num_abs(legacy_num_sub(copied(value),
                legacy_num_zeta(LEGACY_NUM_TWO))), tolerance),
                "ordinary real forward value", 106);
        require(num_is_valid(slope) && finite_le(legacy_num_abs(legacy_num_sub(copied(slope),
                legacy_num_zetap(LEGACY_NUM_ZERO))), tolerance),
                "derivative at zero", 106);
        require(num_is_valid(recovered) &&
                finite_le(legacy_num_abs(legacy_num_sub(copied(recovered), LEGACY_NUM_TWO)), tolerance),
                "ordinary real inverse", 106);
        require(num_is_valid(trivial) && num_is_zero(trivial), "exact trivial zero", 106);
    }
    {
        NUM_SCOPE(scope);
        require(!num_is_valid(num_zetainvn(NUM_ZERO, NUM_ZERO)), "zero index is rejected", 0);
        require(!num_is_valid(num_zetainvn(NUM_ZERO, num_create_from_frac(1, 2))), "fractional index rejected", 0);
        number_t overflow = num_add_long(num_create_from_long(INT_MAX), 1);
        require(!num_is_valid(num_zetainvn(NUM_ZERO, overflow)), "unrepresentable ordinal rejected", 0);
        require(!num_is_valid(num_zetainvn((number_t){0}, NUM_ONE)), "invalid target rejected", 0);
        number_t fallback = num_zetainv(NUM_ZERO), indexed = num_zetainvn(NUM_ZERO, NUM_ONE);
        require(num_is_valid(fallback) && num_eq(fallback, indexed), "domain fallback selects index +1", original);
    }
    if (!getenv("NUMBER_ZETA_SKIP_README")) readme();
    num_set_default_prec_bits(original);
    legacy_num_set_default_prec_bits(reference_original);
    printf("Native zeta: %u assertions passed\n", assertions);
    return 0;
}
