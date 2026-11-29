/**
 * @file test_format_readme.c
 * @brief Executable README examples for the typed formatting guide.
 *
 * Keeps the guide's named, positional, string, builder, native, compiled, custom, error-handling and emoji programmes
 * synchronised with their documented output. The suite invokes these entry points only after ordinary checks.
 * Assertions verify results and ownership; output remains the same as the corresponding standalone programmes.
 * Diagnostic wrappers show actual formatter calls on stderr before the harness replays each example's stdout.
 */
#include <string.h>

#include "format-t.h"
#include "qfloat-t.h"
#include "qcomplex-t.h"
#include "number-t.h"
#include "expression-t.h"
#include "datetime-t.h"
#include "timeseries-t.h"
#include "equation-t.h"
#include "TeX-t.h"
#include "test_harness.h"
#define MARS_TEST_FORMAT_INTERNAL_ACCESS
#include "test_format_internal.h"

/* README example: distinct percentage and jurisdiction currency presentations. */
void example_format_percent_currency(void)
{
    double rate = TEST_VALUE(rate, 0.125);
    double amount = TEST_VALUE(amount, 1234.5);
    int bytes = TEST_CALL(fmt_print("Rate: {rate:percent}; rounded: {rate:.1percent}\n"
        "UK: {amount:currency_GB}\nFrance: {amount:currency_FR}\n"
        "Greece: {amount:currency_GR}\nJapan: {amount:currency_JP}\nIndia: {amount:currency_IN}\n",
        FMT(rate), FMT(amount)));
    static const char expected[] = "Rate: 12.50%; rounded: 12.5%\nUK: £1,234.50\nFrance: 1 234,50 €\n"
        "Greece: 1.234,50 €\nJapan: ￥1,235\nIndia: ₹1,234.50\n";
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1, "README percentage and jurisdiction currency output");
}

/* README example: named automatic binding with native fixed decimal precision. */
void example_format_named(void)
{
    const char *name = TEST_VALUE(name, "Ada");
    qfloat_t x = TEST_VALUE(x, qf_from_double(1.25));
    int bytes = TEST_CALL(fmt_print("{name}: x={x:.3f}\n", FMT(name), FMT(x)));
    TEST_ASSERT_TRUE(bytes == 13, "README named output byte count");
}

/* README example: compile a binding layout once and render changing values by direct argument index. */
void example_format_compiled(void)
{
    int count = TEST_VALUE(count, 7);
    fmt_arg_t arguments[] = {FMT(count)};
    fmt_t *format = TEST_CALL(fmt_compile("count={count:04d}", arguments, 1u, NULL));
    TEST_CALL(count = 12);
    arguments[0] = FMT(count);
    string_t *text = TEST_CALL(fmt_render(format, arguments, 1u, NULL));
    if (text)
        TEST_CALL(fmt_print("{text}\n", FMT(text)));
    TEST_ASSERT_TRUE(format && text && !strcmp(string_c_str(text), "count=0012"), "README compiled output");
    string_free(text);
    fmt_free(format);
}

/* README example: reorder named captures and bind a calculation without repeating its evaluation. */
void example_format_positions(void)
{
    static const char expected[] = "bolts: 3/3; total=21; {ready}\n";
    int quantity = TEST_VALUE(quantity, 3);
    const char *item = TEST_VALUE(item, "bolts");
    int first = TEST_CALL(fmt_print("{quantity} {item}\n", FMT(item), FMT(quantity)));
    TEST_ASSERT_TRUE(first == 8, "README named output ignores capture ordering");
    int bytes = TEST_CALL(fmt_print("{item}: {quantity}/{quantity}; total={total}; {{ready}}\n",
        FMT(total, quantity * 7),
        FMT(item),
        FMT(quantity)));
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1, "README repeated named fields and calculated value output");
}

/* README example: own the returned string and apply visible-character precision and numeric prefix padding. */
void example_format_string(void)
{
    const char *word = TEST_VALUE(word, "é🙂");
    unsigned code = TEST_VALUE(code, 42u);
    string_t *text = TEST_CALL(fmt_string("|{word:>4.1s}| {code:#06x}", FMT(word), FMT(code)));
    TEST_ASSERT_TRUE(text && !strcmp(string_c_str(text), "|   é| 0x002a"), "README Unicode and hexadecimal padding");
    if (!text)
        return;
    int bytes = TEST_CALL(fmt_print("{text}\n", FMT(text)));
    string_free(text);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("|   é| 0x002a\n") - 1, "README owned string output");
}

/* README example: append to a builder and choose a stream for the completed message. */
void example_format_builder(void)
{
    string_builder_t *out = string_builder_new();
    TEST_ASSERT_TRUE(out != NULL, "README builder allocation");
    if (!out)
        return;
    int quantity = TEST_VALUE(quantity, 3);
    int status = TEST_CALL(fmt_append(out, "items={quantity}", FMT(quantity))) < 0 ||
                 TEST_CALL(fmt_append(out, ", total={total}", FMT(total, quantity * 7))) < 0;
    if (!status)
        status = TEST_CALL(fmt_fprint(stdout, "{out}\n", FMT(out))) < 0;
    bool matches = !strcmp(string_c_str(out), "items=3, total=21");
    string_builder_free(out);
    TEST_ASSERT_TRUE(status == 0 && matches, "README builder and stream output");
}

/* README example: format native complex coordinates and an exact borrowed fraction without narrowing. */
void example_format_native(void)
{
    static const char expected[] = "z=1.25 - 2.50i; ratio=⅚\n";
    qcomplex_t z = TEST_VALUE(z, qc_make(qf_from_double(1.25), qf_from_double(-2.5)));
    number_t ratio = TEST_VALUE(ratio, num_create_from_string("5/6"));
    int bytes = TEST_CALL(fmt_print("z={z:.2f}; ratio={ratio}\n", FMT(z), FMT(ratio)));
    num_destroy(&ratio);
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1, "README complex and exact native output");
}

typedef struct {
    int x;
    int y;
} point_t;

static string_t *point_format(const void *value, const fmt_options_t *options, fmt_error_t *error)
{
    if (*options->presentation || options->precision >= 0 || options->sign != '-' ||
        options->alternate || options->zero || options->alignment == '=') {
        if (error)
            *error = (fmt_error_t){FMT_ERROR_TYPE, SIZE_MAX, SIZE_MAX, "unsupported point options"};
        return NULL;
    }
    const point_t *point = value;
    return TEST_CALL(fmt_string("({x}, {y})", FMT(x, point->x), FMT(y, point->y)));
}

/* README example: borrow a custom object, return owned core text and let the formatter apply field width. */
void example_format_custom(void)
{
    const point_t point = TEST_VALUE(point, ((point_t){2, 3}));
    fmt_arg_t position = fmt_arg_custom("position", &point, point_format);
    int bytes = TEST_CALL(fmt_print("point={position:>10}\n", position));
    TEST_ASSERT_TRUE(bytes == (int)sizeof("point=    (2, 3)\n") - 1, "README custom object output");
}

/* README example: copy the diagnostic before another formatting call and preserve a failed append's destination. */
void example_format_error(void)
{
    string_t *out = TEST_VALUE(out, string_new_with("unchanged"));
    TEST_ASSERT_TRUE(out != NULL, "README error destination allocation");
    if (!out)
        return;
    int appended = TEST_CALL(fmt_append(out, " {missing}", FMT(7)));
    fmt_error_t failure = *fmt_last_error();
    int bytes = TEST_CALL(fmt_print("{message}; destination={out}\n", FMT(message, failure.message), FMT(out)));
    int status = appended != -1 || failure.code != FMT_ERROR_MISSING || bytes < 0;
    bool matches = !strcmp(string_c_str(out), "unchanged");
    string_free(out);
    TEST_ASSERT_TRUE(status == 0 && matches, "README failed append preserves its text and reports the saved error");
    TEST_ASSERT_TRUE(bytes == (int)sizeof("unknown named binding; destination=unchanged\n") - 1,
                     "README saved diagnostic output");
}

/* README example: print an emoji as UTF-8 text and as an encoded Unicode scalar value. */
void example_format_emoji(void)
{
    static const char expected[] = "Text: 🙂\nCharacter: 🙂\n";
    const char *emoji = TEST_VALUE(emoji, "🙂");
    unsigned code_point = TEST_VALUE(code_point, 0x1F642u);
    int bytes = TEST_CALL(fmt_print("Text: {emoji}\nCharacter: {code_point:c}\n", FMT(emoji), FMT(code_point)));
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1, "README emoji text and scalar output byte count");
}

/* README example: owned_string output with native typed bindings and ordinary ownership. */
void example_format_owned_string(void)
{
    string_t *greeting = TEST_VALUE(greeting, string_new_with("Hello, Ada 🙂"));
    if (!greeting)
        return;
    int bytes = TEST_CALL(fmt_print("{greeting}\n", FMT(greeting)));
    string_free(greeting);
    TEST_ASSERT_TRUE(bytes == 16, "README owned_string output byte count");
}

/* README example: datetime output with native typed bindings and ordinary ownership. */
void example_format_datetime(void)
{
    datetime_t *when = TEST_VALUE(when, datetime_init_ymdt(datetime_alloc(), 2026, DT_June, 10, 13, 5, 6.125));
    if (!when)
        return;
    int bytes = TEST_CALL(fmt_print("{when:dddd, do^ MMMM yyyy}\n{when:yyyy-MM-dd hh:mm:ss.000}\n{when:h:mm:ss "
                          "AM/PM}\n{when:h:mm:ssam/pm}\n",
        FMT(when)));
    datetime_dealloc(when);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("Wednesday, 10ᵗʰ June 2026\n2026-06-10 13:05:06.125\n"
                                          "1:05:06 PM\n1:05:06pm\n") - 1,
                     "README datetime output byte count");
}

/* README example: native English name and ordinal case controls share the typed date parser. */
void example_format_datetime_case(void)
{
    datetime_t *dt = TEST_VALUE(dt, datetime_init_ymd(datetime_alloc(), 2026, DT_June, 10));
    if (!dt)
        return;
    int bytes = TEST_CALL(fmt_print("{dt:[upper]dddd do MMMM yyyy}\n{dt:[lower]ddd MMM yyyy}\n{dt:[upper]ddd [title]do "
                          "MMMM yyyy}\n",
        FMT(dt)));
    datetime_dealloc(dt);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("WEDNESDAY 10TH JUNE 2026\nwed jun 2026\nWED 10th June 2026\n") - 1,
                     "README date case output byte count");
}

/* README example: native time-series inline, pretty and CSV styles share one borrowed binding. */
void example_format_timeseries(void)
{
    const double values[] = {1.0, 2.0, 3.0};
    test_detail_input("values = {%.17g, %.17g, %.17g}", values[0], values[1], values[2]);
    timeseries_t *series = TEST_VALUE(series, ts_new_from_doubles(values, 3u));
    if (!series)
        return;
    int bytes = TEST_CALL(fmt_print("Inline: {series}\nPretty:\n{series:pretty}CSV:\n{series:csv}", FMT(series)));
    ts_free(series);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("Inline: 1; 2; 3\nPretty:\n1\n2\n3\nCSV:\ndate,value\n,1\n,2\n,3\n") - 1,
                     "README time-series output byte count");
}

/* README example: six catalogue locales with translated date order and grammatical month forms. */
void example_format_locales(void)
{
    datetime_t *dt = TEST_VALUE(dt, datetime_init_ymd(datetime_alloc(), 2026, DT_June, 10));
    if (!dt)
        return;
    int bytes = TEST_CALL(fmt_print("France: {dt:fr_FR}\nSpain: {dt:es_ES}\nWales: {dt:cy_GB}\nGreece: "
                          "{dt:el_GR}\nRussia: {dt:ru_RU}\nJapan: {dt:ja_JP}\n",
        FMT(dt)));
    datetime_dealloc(dt);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("France: 10 juin 2026\nSpain: 10 de junio de 2026\n"
        "Wales: 10 Mehefin 2026\nGreece: 10 Ιουνίου 2026\nRussia: 10 июня 2026 г.\nJapan: 2026年6月10日\n") - 1,
        "README multilingual output byte count");
}

/* README example: first-day suffix and native Greek and Japanese Lingua presentations. */
void example_datetime_lingua_new_year(void)
{
    datetime_t *dt = TEST_VALUE(dt, datetime_init_ymd(datetime_alloc(), 2026, DT_January, 1));
    if (!dt)
        return;
    int bytes = TEST_CALL(fmt_print("France: {dt:fr_FR}\nGreece: {dt:el_GR}\nJapan: {dt:ja_JP}\n", FMT(dt)));
    datetime_dealloc(dt);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("France: 1ᵉʳ janvier 2026\nGreece: 1 Ιανουαρίου 2026\n"
                                        "Japan: 2026年1月1日\n") - 1,
                     "README New Year Lingua output byte count");
}

/* README example: symbolic output with native typed bindings and ordinary ownership. */
void example_format_symbolic(void)
{
    expr_t *expression = TEST_VALUE(expression, expr_from_string("x^2 + 1", NULL));
    equation_t *equation = TEST_VALUE(equation, equ_from_string("x^2 = 4"));
    TeX_builder_t *builder = TeX_builder_new();
    TEST_CALL(TeX_symbol(builder, "alpha"));
    TEST_CALL(TeX_integer(builder, 2));
    TEST_CALL(TeX_frac(builder));
    TeX_t *notation = TeX_builder_finish(builder);
    int bytes = -1;
    if (expression && equation && notation)
        bytes = TEST_CALL(fmt_print("Expression: {expression:unbound}\nEquation: {equation:unbound}\nExpression TeX: "
                          "{expression:latex}\nEquation TeX: {equation:latex}\nTeX: {notation}\n",
            FMT(expression),
            FMT(equation),
            FMT(notation)));
    TeX_free(notation);
    TeX_builder_free(builder);
    equ_free(equation);
    expr_free(expression);
    TEST_ASSERT_TRUE(bytes == 182, "README symbolic output byte count");
}

/* README example: mask output with native typed bindings and ordinary ownership. */
void example_format_mask(void)
{
    double positive = TEST_VALUE(positive, 1234.5);
    double negative = TEST_VALUE(negative, -1234.5);
    double zero = TEST_VALUE(zero, 0.0);
    double negative_zero = TEST_VALUE(negative_zero, -0.0);
    double fraction = TEST_VALUE(fraction, 1.25);
    number_t exact = TEST_VALUE(exact, num_create_from_string("123456789012345678901234567890"));
    int bytes = TEST_CALL(fmt_print("{positive:[Green]+#,##0.00;[Red](#,##0.00);[Amber]\"zero\"}\n"
                          "{negative:[Green]+#,##0.00;[Red](#,##0.00);[Amber]\"zero\"}\n"
                          "{zero:[Green]+#,##0.00;[Red](#,##0.00);[Amber]\"zero\"}\n"
                          "Signed zero: {negative_zero:0.00}\nFraction: "
                          "{fraction:# ?/?}\nExact: {exact:#,##0}\n",
        FMT(positive),
        FMT(negative),
        FMT(zero),
        FMT(negative_zero),
        FMT(fraction),
        FMT(exact)));
    num_destroy(&exact);
    TEST_ASSERT_TRUE(bytes == 147, "README mask byte count includes Green/Red/Amber prefixes and three resets");
}

/* README example: quote literal date text and use case-sensitive month and ordinal-day fields. */
void example_format_date_literals(void)
{
    datetime_t *when = TEST_VALUE(when, datetime_init_ymd(datetime_alloc(), 2026, DT_February, 10));
    if (!when)
        return;
    int bytes = TEST_CALL(fmt_print("{when:do \"day of month\" MM}\n{when:do^ \"day of month\" MM}\n", FMT(when)));
    datetime_dealloc(when);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("10th day of month 02\n10ᵗʰ day of month 02\n") - 1,
                     "README date literals and case-sensitive month output");
}

/* README example: fixed named colours share one typed binding and reset after every formatted field. */
void example_format_colours(void)
{
    static const char expected[] = "Grey: \033[38;2;128;128;128m12.50\033[0m\n"
                                   "Peach: \033[38;2;255;204;153m12.50\033[0m\n"
                                   "Gold: \033[38;2;255;215;0m12.50\033[0m\n"
                                   "Orange: \033[38;2;255;165;0m12.50\033[0m\n"
                                   "Amber: \033[38;2;255;126;0m12.50\033[0m\n"
                                   "LightGrey: \033[38;2;211;211;211m12.50\033[0m\n"
                                   "RebeccaPurple: \033[38;2;102;51;153m12.50\033[0m\n";
    double value = TEST_VALUE(value, 12.5);
    int bytes = TEST_CALL(fmt_print("Grey: {value:[Grey]0.00}\nPeach: {value:[Peach]0.00}\n"
                          "Gold: {value:[Gold]0.00}\nOrange: {value:[Orange]0.00}\n"
                          "Amber: {value:[Amber]0.00}\n"
                          "LightGrey: {value:[LightGrey]0.00}\nRebeccaPurple: {value:[RebeccaPurple]0.00}\n", FMT(value)));
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1, "README named colours include their RGB prefixes and resets");
}

/* README example: retain a high-precision value while selecting independent mask display budgets. */
void example_format_mask_counts(void)
{
    size_t saved = num_get_default_prec_bits();
    TEST_CALL(num_set_default_prec_digits(80));
    number_t amount = TEST_VALUE(amount, num_create_from_string("1234567.891234567890123456789"));
    int extra = TEST_VALUE(extra, 5);
    TEST_CALL(num_set_default_prec_digits(18));
    test_detail_input("amount stored digits=%zu; extra=%d; global digits=%zu",
                             num_get_prec_digits(amount), extra, num_get_default_prec_digits());
    int bytes = TEST_CALL(fmt_print("Counted: {amount:#,##0.00#(extra)}\n"
                          "Global: {amount:# ##0.00#(*)}\n"
                          "Padded: {amount:# ##0.0(4)#(2)}\n", FMT(amount), FMT(extra)));
    num_destroy(&amount);
    num_set_default_prec_bits(saved);
    const char expected[] = "Counted: 1,234,567.8912346\nGlobal: 1 234 567.89123456789\nPadded: 1 234 567.891235\n";
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1, "README compact runs honour counts and global precision");
}

/* README example: reuse one datetime and a cached mask for the seven two-letter weekday names. */
void example_format_weekday_names(void)
{
    datetime_t *dt = TEST_VALUE(dt, datetime_init_ymd(datetime_alloc(), 2026, DT_June, 8));
    if (!dt) {
        TEST_ASSERT_TRUE(false, "README weekday datetime allocation");
        return;
    }
    int bytes = 0;
    for (unsigned day = 0; day < 7; ++day) {
        const char *separator = day == 6 ? "\n" : ", ";
        int written = TEST_CALL(fmt_print("{dt:dd$}{separator}", FMT(dt), FMT(separator)));
        if (written < 0) {
            bytes = -1;
            break;
        }
        bytes += written;
        if (day < 6)
            TEST_CALL(datetime_add_days(dt, 1));
    }
    datetime_dealloc(dt);
    TEST_ASSERT_TRUE(bytes == (int)sizeof("Mo, Tu, We, Th, Fr, Sa, Su\n") - 1,
                     "README two-letter weekday names cover Monday through Sunday");
}

/* README example: combine ANSI text effects and colours with portable Unicode script glyphs. */
void example_format_styles(void)
{
    static const char expected[] = "Bold: \033[1;33m12.50\033[0m\n"
                                   "Italic: \033[3;33m12.50\033[0m\n"
                                   "Underlined: \033[4;33m12.50\033[0m\n"
                                   "Strikethrough: \033[9;38;2;255;215;0m12.50\033[0m\n"
                                   "Subscript: H\033[38;2;255;215;0m₂\033[0mO\n"
                                   "Superscript: x\033[38;2;255;215;0m²\033[0m\n"
                                   "Combined: \033[1;3;4;38;2;255;215;0m12.50\033[0m\n"
                                   "Plain: 12.50\n";
    double value = TEST_VALUE(value, 12.5);
    unsigned index = TEST_VALUE(index, 2u);
    int bytes = TEST_CALL(fmt_print("Bold: {value:[Bold Yellow]0.00}\n"
                          "Italic: {value:[Italic Yellow]0.00}\n"
                          "Underlined: {value:[Underlined Yellow]0.00}\n"
                          "Strikethrough: {value:[Strikethrough Gold]0.00}\n"
                          "Subscript: H{index:[Subscript Gold]0}O\n"
                          "Superscript: x{index:[Superscript Gold]0}\n"
                          "Combined: {value:[Bold Italic Underlined Gold]0.00}\n"
                          "Plain: {value:0.00}\n", FMT(value), FMT(index)));
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1,
                     "README text effects and colours include their combined prefixes and per-field resets");
}

/* README example: decorate native dates and colour structurally identified expression bindings. */
void example_format_binding_colours(void)
{
    static const char expected[] = "Date: \033[38;2;255;126;0m2026-06-10T13:05:06\033[0m\n"
        "Calendar: \033[32mWednesday, 10th June 2026\033[0m\n"
        "Expression: \033[38;2;255;215;0m{ x² + c | \033[0m\033[36mx = [1, 2, 3]\033[0m"
        "\033[38;2;255;215;0m; \033[0m\033[38;2;255;126;0mc = 4\033[0m\033[38;2;255;215;0m }\033[0m\n";
    datetime_t *when = TEST_VALUE(when, datetime_init_ymdt(datetime_alloc(), 2026, DT_June, 10, 13, 5, 6.125));
    expr_t *e = TEST_VALUE(e, expr_from_string("{ x^2 + c | x = [1, 2, 3]; c = 4 }", NULL));
    if (!when || !e) {
        datetime_dealloc(when);
        expr_free(e);
        TEST_ASSERT_TRUE(false, "README date and binding-colour fixture allocation");
        return;
    }
    int bytes = TEST_CALL(fmt_print("Date: {when:[Amber]iso}\n"
                          "Calendar: {when:[Green]dddd, do MMMM yyyy}\n"
                          "Expression: {e:[Gold][const Amber][var Cyan]expression}\n", FMT(when), FMT(e)));
    expr_free(e);
    datetime_dealloc(when);
    TEST_ASSERT_TRUE(bytes == (int)sizeof(expected) - 1, "README native dates and independent expression binding colours");
}
