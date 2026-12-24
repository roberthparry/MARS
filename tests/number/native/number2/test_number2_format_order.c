/**
 * @file test_number2_format_order.c
 * @brief Check independent and existing numerical FMT associations in both public-header orders.
 *
 * Compile this integration check twice to prove that the experimental type neither
 * replaces the established numerical adapter nor requires a separate format header.
 * Explicit named capture, qualifiers, ordinary types and evaluation count are checked.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if NUMBER2_FIRST
#include "number2-t.h"
#include "number-t.h"
#else
#include "number-t.h"
#include "number2-t.h"
#endif

static size_t assertions;

static void require(bool ok)
{
    ++assertions;
    if (!ok) {
        fprintf(stderr, "Numerical FMT include-order failure after %zu assertions\n", assertions);
        exit(1);
    }
}

static number2_t counted_value(size_t *calls, number2_t value)
{
    ++*calls;
    return value;
}

static void rational_parity(void)
{
    const char *inputs[] = {"1/2", "-5/6", "17/6", "119/247", "1/1000000000000000000000000000000000000007",
                            "123456789012345678901234567890123456789/17"};
    const char *formats[] = {"{value}", "{value:n}", "{value:N}", "{value:.3n}", "|{value:>20}|",
                             "{value:+n}", "{value:[Gold]n}", "{value:#,##0.000}", "{value:0.0(12)}",
                             "{value:0.00%}", "{value:0.00E+00}", "{value:# ?/?}", "{value:000/000}",
                             "{value:[>1]0.000;[Red]0.000}", "{value:0.0#(places)}"};
    for (size_t i = 0; i < sizeof(inputs) / sizeof(*inputs); ++i) {
        number2_t experiment = num2_create_from_string(inputs[i]);
        number_t established = num_create_from_string(inputs[i]);
        int places = 7;
        require(num2_is_valid(experiment));
        for (size_t j = 0; j < sizeof(formats) / sizeof(*formats); ++j) {
            string_t *a = fmt_string(formats[j], FMT(value, experiment), FMT(places));
            string_t *b = fmt_string(formats[j], FMT(value, established), FMT(places));
            if (!a || !b || strcmp(string_c_str(a), string_c_str(b)))
                fprintf(stderr, "Fraction presentation mismatch: %s using %s: %s versus %s\n", inputs[i], formats[j],
                        a ? string_c_str(a) : "<invalid>", b ? string_c_str(b) : "<invalid>");
            require(a && b && !strcmp(string_c_str(a), string_c_str(b)));
            string_free(a);
            string_free(b);
        }
        num2_destroy(&experiment);
        num_destroy(&established);
    }
}

static void scanner_parity(void)
{
    number_t established = {0};
    number2_t experiment[2] = {0};
    size_t index = 0;
    require(fmt_scan("²/₃;⅚", "{old};{fresh}", SCAN(old, established), SCAN(fresh, experiment[index++])));
    require(index == 1);
    string_t *text = fmt_string("{established};{value}", FMT(established), FMT(value, experiment[0]));
    require(text && !strcmp(string_c_str(text), "⅔;⅚"));
    string_free(text);
    require(!fmt_scan("¼;¹⁄₀", "{old};{fresh}", SCAN(old, established), SCAN(fresh, experiment[0])));
    text = fmt_string("{established};{value}", FMT(established), FMT(value, experiment[0]));
    require(text && !strcmp(string_c_str(text), "⅔;⅚"));
    string_free(text);
    num_destroy(&established);
    num2_destroy(experiment);
}

/* Exercise both owning headers without requiring consumers to register their own adapters. */
int main(void)
{
    const number2_t experiment = num2_create_from_long(42);
    number_t established = num_create_from_long(-7);
    int ordinary = 3;
    const char *word = "hello";
    string_t *text = fmt_string("{experiment} {established} {ordinary} {word}",
                                FMT(experiment), FMT(established), FMT(ordinary), FMT(word));
    require(text && !strcmp(string_c_str(text), "42 -7 3 hello"));
    string_free(text);
    size_t calls = 0;
    text = fmt_string("{answer:+06d}", FMT(answer, counted_value(&calls, experiment)));
    require(text && !strcmp(string_c_str(text), "+00042"));
    require(calls == 1);
    string_free(text);
    text = fmt_string("{answer}", fmt_named("answer", fmt_arg_number2(experiment)));
    require(text && !strcmp(string_c_str(text), "42"));
    string_free(text);
    number2_t owner = experiment;
    num2_destroy(&owner);
    num_destroy(&established);
    rational_parity();
    scanner_parity();
    printf("PASS numerical FMT header order %d: %zu assertions\n", NUMBER2_FIRST, assertions);
    return 0;
}
