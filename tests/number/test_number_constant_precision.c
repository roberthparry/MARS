/**
 * @file test_number_constant_precision.c
 * @brief Full-width binary and decimal checks for native mathematical constants.
 *
 * SQL selects independent MPFR reference formulas and precision boundaries, including the desktop ceiling.
 * Tests inspect lossless binary storage as well as complete decimal and scientific output, clones, saved values
 * and format masks. Reference computations use a separate, substantially wider working precision; all numeric
 * defaults and owned values are restored before a case finishes.
 */
#include <math.h>
#include <mpfr.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#include "number-t.h"
#include "string-t.h"
#define MARS_SHARED_NUMBER_INTERNAL_ACCESS
#include "number_internal.h"
#define MARS_SHARED_NUMBER_FORMAT_INTERNAL_ACCESS
#include "number_format_internal.h"
#define MARS_SHARED_NUMBER_STORAGE_INTERNAL_ACCESS
#include "number_storage_internal.h"
#include "test_harness.h"
#include "test_database.h"
#include "test_number.h"

static void reference_pi(mpfr_ptr out)
{
    mpfr_set_si(out, -1, MPFR_RNDN);
    mpfr_acos(out, out, MPFR_RNDN);
}

static void reference_e(mpfr_ptr out)
{
    mpfr_set_ui(out, 1, MPFR_RNDN);
    mpfr_exp(out, out, MPFR_RNDN);
}

static void reference_inv_e(mpfr_ptr out)
{
    mpfr_set_si(out, -1, MPFR_RNDN);
    mpfr_exp(out, out, MPFR_RNDN);
}

static void reference_ln2(mpfr_ptr out)
{
    mpfr_set_ui(out, 2, MPFR_RNDN);
    mpfr_log(out, out, MPFR_RNDN);
}

static void reference_ln10(mpfr_ptr out)
{
    mpfr_set_ui(out, 10, MPFR_RNDN);
    mpfr_log(out, out, MPFR_RNDN);
}

static void reference_gamma(mpfr_ptr out)
{
    mpfr_const_euler(out, MPFR_RNDN);
}

static void reference_phi(mpfr_ptr out)
{
    /* exp(asinh(1/2)) = (1 + sqrt(5))/2, independently of the production formula. */
    mpfr_set_d(out, 0.5, MPFR_RNDN);
    mpfr_asinh(out, out, MPFR_RNDN);
    mpfr_exp(out, out, MPFR_RNDN);
}

static void reference_sqrt2(mpfr_ptr out)
{
    mpfr_set_ui(out, 2, MPFR_RNDN);
    mpfr_rootn_ui(out, out, 2, MPFR_RNDN);
}

static void reference_sqrt3(mpfr_ptr out)
{
    mpfr_set_ui(out, 3, MPFR_RNDN);
    mpfr_rootn_ui(out, out, 2, MPFR_RNDN);
}

static void reference_catalan(mpfr_ptr out)
{
    mpfr_const_catalan(out, MPFR_RNDN);
}

static void reference_apery(mpfr_ptr out)
{
    mpfr_zeta_ui(out, 3, MPFR_RNDN);
}

static bool constant_reference(mpfr_ptr out, const string_t *recipe)
{
    static void (*const bases[])(mpfr_ptr) = {
        reference_pi, reference_e, reference_inv_e, reference_ln2, reference_ln10, reference_gamma,
        reference_phi, reference_sqrt2, reference_sqrt3, reference_catalan, reference_apery,
    };
    unsigned base, logarithm, negative;
    unsigned long before_n, before_d, after_n, after_d;
    int power;
    if (!fmt_scan(recipe, "{base} {before_n}/{before_d} {power} {after_n}/{after_d} {logarithm} {negative}",
                  SCAN(base), SCAN(before_n), SCAN(before_d), SCAN(power), SCAN(after_n), SCAN(after_d),
                  SCAN(logarithm), SCAN(negative)) || base >= sizeof bases / sizeof *bases || !before_d || !after_d)
        return false;
    bases[base](out);
    mpfr_mul_ui(out, out, before_n, MPFR_RNDN);
    mpfr_div_ui(out, out, before_d, MPFR_RNDN);
    mpfr_pow_si(out, out, power, MPFR_RNDN);
    mpfr_sqrt(out, out, MPFR_RNDN);
    mpfr_mul_ui(out, out, after_n, MPFR_RNDN);
    mpfr_div_ui(out, out, after_d, MPFR_RNDN);
    if (logarithm)
        mpfr_log(out, out, MPFR_RNDN);
    if (negative)
        mpfr_neg(out, out, MPFR_RNDN);
    return true;
}

static bool constant_binary_equal(number_t value, mpfr_srcptr reference, unsigned requested)
{
    string_t *record = number_storage_encode(value), *coefficient = NULL, *identity = NULL;
    unsigned long bits = 0;
    long exponent = 0;
    unsigned negative = 0;
    bool ok = record && fmt_scan(record, "5|{bits} {exponent} {negative} {coefficient}|{identity}",
                                SCAN(bits), SCAN(exponent), SCAN(negative), SCAN(coefficient), SCAN(identity)) &&
              bits == requested && identity && string_length(identity) > 0;
    mpz_t integer;
    mpz_init(integer);
    mpfr_t stored, rounded;
    mpfr_inits2(requested, stored, rounded, (mpfr_ptr)0);
    if (ok) {
        ok = !mpz_set_str(integer, string_c_str(coefficient), 16);
        mpfr_set_z_2exp(stored, integer, exponent, MPFR_RNDN);
        if (mpfr_zero_p(stored) && negative)
            mpfr_set_zero(stored, -1);
        mpfr_set(rounded, reference, MPFR_RNDN);
        ok = ok && mpfr_equal_p(stored, rounded);
    }
    mpfr_clears(stored, rounded, (mpfr_ptr)0);
    mpz_clear(integer);
    string_free(record);
    string_free(coefficient);
    string_free(identity);
    return ok;
}

static bool constant_text_equal(const string_t *text, mpfr_srcptr reference, const char *pattern, int digits)
{
    char *expected = NULL;
    int length = mpfr_asprintf(&expected, pattern, digits, reference);
    bool ok = text && length >= 0 && !strcmp(string_c_str(text), expected);
    mpfr_free_str(expected);
    return ok;
}

static bool constant_complex_equal(const string_t *record, mpfr_srcptr reference, unsigned bits)
{
    size_t length = string_byte_length(record);
    string_t *encoded = fmt_string("7|{bits}|{length}|{record}{record}", FMT(bits), FMT(length), FMT(record));
    number_t complex_value = encoded ? number_storage_decode(encoded) : NUM_NAN;
    string_t *text = num_to_string(complex_value);
    mpfr_t magnitude;
    mpfr_init2(magnitude, mpfr_get_prec(reference));
    mpfr_abs(magnitude, reference, MPFR_RNDN);
    int digits = (int)floor(bits * 0.301029995663981195);
    char *real = NULL, *imaginary = NULL;
    int real_length = mpfr_asprintf(&real, "%.*Rg", digits, reference);
    int imaginary_length = mpfr_asprintf(&imaginary, "%.*Rg", digits, magnitude);
    string_t *expected = real_length >= 0 && imaginary_length >= 0 ?
        fmt_string("{real} {sign} {imaginary}i", FMT(real), FMT(sign, mpfr_sgn(reference) < 0 ? "-" : "+"),
                   FMT(imaginary)) : NULL;
    bool ok = text && expected && !strcmp(string_c_str(text), string_c_str(expected));
    if (!ok)
        test_detail_output("complex constant: actual=%.96s; expected=%.96s; precision=%zu",
                            text ? string_c_str(text) : "(missing)", expected ? string_c_str(expected) : "(missing)",
                            num_get_prec_bits(complex_value));
    string_free(expected);
    mpfr_free_str(real);
    mpfr_free_str(imaginary);
    mpfr_clear(magnitude);
    string_free(text);
    string_free(encoded);
    num_destroy(&complex_value);
    return ok;
}

static void constant_precision_case(const void *data)
{
    const test_database_case_t *row = data;
    unsigned bits = 0;
    bool ok = fmt_scan(row->operation, "{bits}", SCAN(bits)) && bits >= 53 && bits <= 262144;
    if (!ok) {
        TEST_ASSERT_TRUE(false, "valid constant precision fixture");
        return;
    }
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(bits);
    mpfr_t reference, wider;
    mpfr_init2(reference, bits + 256);
    mpfr_init2(wider, bits + 512);
    ok = constant_reference(reference, row->expected) && constant_reference(wider, row->expected) && ok;
    unsigned digits = (unsigned)ceil(bits * 0.301029995663981195);
    number_t shared = NUM_NAN;
    ok = num_constant_value_text(row->input, &shared) && num_is_immortal(shared) && ok;
    number_t snapshot = num_const_prec(shared, bits), copy = num_clone(snapshot);
    string_t *record = number_storage_encode(snapshot);
    number_t restored = record ? number_storage_decode(record) : NUM_NAN;
    const number_t values[] = {snapshot, copy, restored};
    for (unsigned i = 0; i < sizeof values / sizeof *values; ++i) {
        bool equal = constant_binary_equal(values[i], reference, bits);
        if (!equal)
            test_detail_output("binary constant variant %u failed", i);
        ok = equal && ok;
    }
    if (bits <= 1024 && record) {
        bool equal = constant_complex_equal(record, reference, bits);
        if (!equal)
            test_detail_output("complex constant record failed");
        ok = equal && ok;
    }
    string_t *native = num_to_string(snapshot);
    string_t *decimal = numi_format_value_text(snapshot, 'n', (int)digits);
    string_t *scientific = numi_format_value_text(snapshot, 'N', (int)digits);
    string_t *braces = fmt_string("{snapshot}", FMT(snapshot));
    string_t *braces_scientific = fmt_string("{snapshot:N}", FMT(snapshot));
    const struct { const char *name; const string_t *text; mpfr_srcptr value; const char *pattern; int digits; } text_cases[] = {
        {"native", native, reference, "%.*Rg", (int)num_get_prec_digits(snapshot)},
        {"decimal", decimal, reference, "%.*Rg", (int)digits},
        {"scientific", scientific, reference, "%.*RE", (int)digits},
        {"wide decimal", decimal, wider, "%.*Rg", (int)digits},
        {"wide scientific", scientific, wider, "%.*RE", (int)digits},
        {"braces", braces, wider, "%.*Rg", (int)num_get_prec_digits(snapshot)},
        {"scientific braces", braces_scientific, wider, "%.*RE", (int)num_get_prec_digits(snapshot)},
    };
    for (unsigned i = 0; i < sizeof text_cases / sizeof *text_cases; ++i) {
        bool equal = constant_text_equal(text_cases[i].text, text_cases[i].value,
                                         text_cases[i].pattern, text_cases[i].digits);
        if (!equal)
            test_detail_output("constant %s output failed: %.96s", text_cases[i].name,
                                text_cases[i].text ? string_c_str(text_cases[i].text) : "(missing)");
        ok = equal && ok;
    }
    string_t *mask = fmt_string("{snapshot:0.0(12)}", FMT(snapshot));
    bool mask_equal = constant_text_equal(mask, reference, "%.*Rf", 12);
    if (!mask_equal)
        test_detail_output("constant mask output failed");
    ok = mask_equal && ok;
    /* Identity-aware output must also round correctly beyond the binary snapshot's decimal capacity. */
    unsigned extra = digits + 3;
    string_t *extra_text = numi_format_value_text(snapshot, 'n', (int)extra);
    bool extra_equal = constant_text_equal(extra_text, wider, "%.*Rg", (int)extra);
    if (!extra_equal)
        test_detail_output("constant extended-precision decimal output failed");
    ok = extra_equal && ok;
    test_detail_output("%s: %u bits / %u decimal digits; binary, decimal, scientific, mask, clone and storage: %s",
                       string_c_str(row->input), bits, digits, ok ? "certified" : "failed");
    string_free(native);
    string_free(record);
    string_free(decimal);
    string_free(scientific);
    string_free(braces);
    string_free(braces_scientific);
    string_free(mask);
    string_free(extra_text);
    num_destroy(&restored);
    num_destroy(&copy);
    num_destroy(&snapshot);
    num_destroy(&shared);
    mpfr_clears(reference, wider, (mpfr_ptr)0);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(ok, "constant agrees with independent MPFR references through the full supported precision");
}

/* Run SQL-authored constant precision and full-output regressions sequentially. */
void run_number_constant_precision_tests(void)
{
    test_run_database_cases(__FILE__, __LINE__, "number.constant_precision",
                            "tests.run_number_constant_precision_tests.records", constant_precision_case);
}

/* README example: materialise and print the two direct MPFR constants at a chosen precision. */
void example_number_certified_constants(void)
{
    size_t saved = num_get_default_prec_bits();
    num_set_default_prec_bits(256);
    number_t catalan = num_const(NUM_CATALAN);
    number_t apery = num_const(NUM_APERY);
    int bytes = fmt_print("Catalan: {catalan:0.0(12)}\nApéry: {apery:0.0(12)}\n", FMT(catalan), FMT(apery));
    num_destroy(&catalan);
    num_destroy(&apery);
    num_set_default_prec_bits(saved);
    TEST_ASSERT_TRUE(bytes == (int)strlen("Catalan: 0.915965594177\nApéry: 1.202056903160\n"),
                     "README named constants produce the complete documented output");
}
