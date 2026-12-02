/**
 * @file calc_parse.c
 * @brief Bounded numeric Pratt parser for desktop calculator input.
 *
 * Evaluates precedence, right-associative powers, exact fractions, mixed numbers, unary signs, postfix percentages,
 * implicit multiplication and numeric calls directly through libmarscalc. There are no symbolic nodes, variable bindings or
 * matrix dependencies. Input length, nesting and token count are bounded; failures release temporary values.
 */
#include <ctype.h>
#include <string.h>

#include "computation-t.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_constants_internal.h"

enum { CALC_TOKEN_NUMBER = 256, CALC_TOKEN_NAME, CALC_TOKEN_BAD, CALC_TOKEN_FRACTION, CALC_TOKEN_FRACTION_LITERAL };

typedef struct {
    const char *input, *cursor, *start, *error;
    size_t length;
    unsigned tokens, depth;
    int token;
    bool integer;
    number_t previous;
    calc_angle_mode_t angles;
} calc_parser_t;

static size_t calc_fraction_glyph_bytes(const unsigned char *p)
{
    /* The supported single-glyph fractions occupy two contiguous Unicode blocks. */
    if (p[0] == 0xc2 && p[1] >= 0xbc && p[1] <= 0xbe)
        return 2;
    return p[0] == 0xe2 && p[1] == 0x85 && p[2] >= 0x90 && p[2] <= 0x9e ? 3 : 0;
}

static size_t calc_fraction_digit_bytes(const unsigned char *p, bool numerator)
{
    if (!numerator)
        return p[0] == 0xe2 && p[1] == 0x82 && p[2] >= 0x80 && p[2] <= 0x89 ? 3 : 0;
    if (p[0] == 0xc2 && (p[1] == 0xb9 || p[1] == 0xb2 || p[1] == 0xb3))
        return 2;
    return p[0] == 0xe2 && p[1] == 0x81 && (p[2] == 0xb0 || (p[2] >= 0xb4 && p[2] <= 0xb9)) ? 3 : 0;
}

static size_t calc_fraction_literal_bytes(const unsigned char *p)
{
    size_t glyph = calc_fraction_glyph_bytes(p);
    if (glyph)
        return glyph;
    const unsigned char *at = p;
    size_t bytes;
    while ((bytes = calc_fraction_digit_bytes(at, true)) != 0)
        at += bytes;
    if (at == p || strncmp((const char *)at, "⁄", 3))
        return 0;
    at += 3;
    const unsigned char *denominator = at;
    while ((bytes = calc_fraction_digit_bytes(at, false)) != 0)
        at += bytes;
    return at == denominator ? 0 : (size_t)(at - p);
}

static void calc_lex(calc_parser_t *parser)
{
    while (isspace((unsigned char)*parser->cursor))
        ++parser->cursor;
    parser->start = parser->cursor;
    parser->length = 1;
    parser->integer = false;
    computation_t *control = computation_current();
    if (++parser->tokens > 8192 || (control && !computation_checkpoint(control, 1))) {
        parser->error = "Calculation stopped or input contains too many operations";
        parser->token = CALC_TOKEN_BAD;
        return;
    }
    unsigned char first = (unsigned char)*parser->cursor;
    parser->token = first;
    if (!first)
        return;
    if (isdigit(first) || first == '.') {
        bool digit = false;
        while (isdigit((unsigned char)*parser->cursor)) {
            digit = true;
            ++parser->cursor;
        }
        parser->integer = digit;
        if (*parser->cursor == '.') {
            parser->integer = false;
            ++parser->cursor;
            while (isdigit((unsigned char)*parser->cursor)) {
                digit = true;
                ++parser->cursor;
            }
        }
        if (*parser->cursor == 'e' || *parser->cursor == 'E') {
            const char *exponent = parser->cursor + 1;
            if (*exponent == '+' || *exponent == '-')
                ++exponent;
            if (isdigit((unsigned char)*exponent)) {
                parser->integer = false;
                parser->cursor = exponent;
                while (isdigit((unsigned char)*parser->cursor))
                    ++parser->cursor;
            }
        }
        parser->token = digit ? CALC_TOKEN_NUMBER : CALC_TOKEN_BAD;
    } else if (isalpha(first) || first == '_' || first == '@' || first >= 128) {
        size_t fraction = calc_fraction_literal_bytes((const unsigned char *)parser->cursor);
        if (fraction) {
            parser->token = CALC_TOKEN_FRACTION_LITERAL;
            parser->cursor += fraction;
        } else if (!strncmp(parser->cursor, "⁄", 3)) {
            parser->token = CALC_TOKEN_FRACTION;
            parser->cursor += 3;
        } else if (!strncmp(parser->cursor, "×", 2) || !strncmp(parser->cursor, "÷", 2) ||
            !strncmp(parser->cursor, "−", 3)) {
            parser->token = !strncmp(parser->cursor, "×", 2) ? '*' :
                            !strncmp(parser->cursor, "÷", 2) ? '/' : '-';
            parser->cursor += parser->token == '-' ? 3 : 2;
        } else if (!strncmp(parser->cursor, "π", 2)) {
            parser->cursor += 2;
            parser->token = CALC_TOKEN_NAME;
        } else {
            do {
                ++parser->cursor;
                first = (unsigned char)*parser->cursor;
                if (calc_fraction_glyph_bytes((const unsigned char *)parser->cursor) ||
                    calc_fraction_digit_bytes((const unsigned char *)parser->cursor, true) ||
                    !strncmp(parser->cursor, "⁄", 3))
                    break;
            } while (isalnum(first) || first == '_' || first >= 128);
            parser->token = CALC_TOKEN_NAME;
        }
    } else {
        ++parser->cursor;
    }
    parser->length = (size_t)(parser->cursor - parser->start);
}

static number_t calc_parse_expression(calc_parser_t *parser, unsigned minimum);

static number_t calc_parse_name(calc_parser_t *parser)
{
    char name[64];
    if (parser->length >= sizeof name) {
        parser->error = "Function name is too long";
        return NUM_NAN;
    }
    for (size_t i = 0; i < parser->length; ++i)
        name[i] = (char)tolower((unsigned char)parser->start[i]);
    name[parser->length] = 0;
    calc_lex(parser);
    if (!strcmp(name, "ans")) {
        if (!num_is_finite(parser->previous))
            parser->error = "There is no previous answer";
        return num_clone(parser->previous);
    }
    number_t constant = NUM_NAN;
    const calc_operation_t *operation = calc_operation_find(name);
    if ((!operation || parser->token != '(') &&
        calc_constant_value(name, (unsigned)num_get_default_prec_bits(), &constant))
        return constant;
    if (!operation || parser->token != '(') {
        parser->error = "Unknown name or missing function parentheses";
        return NUM_NAN;
    }
    calc_lex(parser);
    number_t arguments[CALC_STACK_LIMIT];
    unsigned count = 0;
    while (!parser->error && parser->token != ')') {
        if (count == CALC_STACK_LIMIT) {
            parser->error = "Functions accept at most 64 numerical arguments";
            break;
        }
        arguments[count++] = calc_parse_expression(parser, 0);
        if (parser->token != ',')
            break;
        calc_lex(parser);
        if (parser->token == ')')
            parser->error = "Missing function argument";
    }
    number_t result = NUM_NAN;
    if (!parser->error && parser->token == ')' && count >= operation->info.minimum_arity &&
        count <= operation->info.maximum_arity) {
        calc_lex(parser);
        result = calc_operation_run(operation, arguments, count, parser->angles);
    } else if (!parser->error) {
        parser->error = "Missing closing parenthesis or wrong function argument count";
    }
    for (unsigned i = 0; i < count; ++i)
        num_destroy(&arguments[i]);
    return result;
}

static number_t calc_parse_primary(calc_parser_t *parser)
{
    if (parser->token == CALC_TOKEN_NUMBER || parser->token == CALC_TOKEN_FRACTION_LITERAL) {
        bool number = parser->token == CALC_TOKEN_NUMBER, integer = parser->integer;
        string_t *literal = string_new();
        bool ok = literal && string_append_bytes(literal, parser->start, parser->length) >= 0;
        number_t result = ok ? num_create_from_text(literal) : NUM_NAN;
        string_free(literal);
        calc_lex(parser);
        if (number && parser->token == CALC_TOKEN_FRACTION_LITERAL) {
            number_t fraction = calc_parse_primary(parser);
            if (!integer || !num_ge(fraction, NUM_ZERO) || !num_lt(fraction, NUM_ONE)) {
                parser->error = "A mixed number needs a whole part followed by a proper fraction";
                num_destroy(&result);
                result = NUM_NAN;
            } else {
                number_t mixed = num_add(result, fraction);
                num_destroy(&result);
                result = mixed;
            }
            num_destroy(&fraction);
        }
        return result;
    }
    if (parser->token == CALC_TOKEN_NAME)
        return calc_parse_name(parser);
    if (parser->token == '+' || parser->token == '-') {
        bool negative = parser->token == '-';
        calc_lex(parser);
        number_t operand = calc_parse_expression(parser, 25);
        number_t result = negative ? calc_operation_run(calc_operation_find("neg"), &operand, 1, parser->angles) :
                                     num_clone(operand);
        num_destroy(&operand);
        return result;
    }
    if (parser->token == '(') {
        calc_lex(parser);
        number_t result = calc_parse_expression(parser, 0);
        if (parser->token != ')')
            parser->error = "Missing closing parenthesis";
        else
            calc_lex(parser);
        return result;
    }
    parser->error = "Expected a number, constant or function";
    return NUM_NAN;
}

static number_t calc_parse_expression(calc_parser_t *parser, unsigned minimum)
{
    if (parser->error)
        return NUM_NAN;
    if (++parser->depth > 128) {
        parser->error = "Expression nesting exceeds 128 levels";
        --parser->depth;
        return NUM_NAN;
    }
    number_t left = calc_parse_primary(parser);
    while (!parser->error && num_is_finite(left)) {
        if ((parser->token == '%' || parser->token == '!') && minimum <= 40) {
            const char *operation = parser->token == '%' ? "%" : "factorial";
            calc_lex(parser);
            number_t next = calc_operation_run(calc_operation_find(operation), &left, 1, parser->angles);
            num_destroy(&left);
            left = next;
            continue;
        }
        bool implicit = parser->token == '(' || parser->token == CALC_TOKEN_NAME ||
                        parser->token == CALC_TOKEN_FRACTION_LITERAL;
        int token = implicit ? '*' : parser->token;
        unsigned binding = token == '+' || token == '-' ? 10 : token == '*' || token == '/' ? 20 :
                           token == '^' ? 30 : token == CALC_TOKEN_FRACTION ? 45 : 0;
        if (!binding || binding < minimum)
            break;
        if (!implicit)
            calc_lex(parser);
        number_t right = calc_parse_expression(parser, binding + (token != '^'));
        char name[2] = {token == CALC_TOKEN_FRACTION ? '/' : (char)token, 0};
        number_t arguments[2] = {left, right};
        number_t next = parser->error ? NUM_NAN :
                        calc_operation_run(calc_operation_find(name), arguments, 2, parser->angles);
        num_destroy(&left);
        num_destroy(&right);
        left = next;
    }
    --parser->depth;
    return left;
}

/* Evaluate native numeric input without constructing a symbolic expression tree. */
number_t calc_parse(const char *input, number_t previous, const char **error, calc_angle_mode_t angles)
{
    *error = NULL;
    if (!input || strnlen(input, CALC_INPUT_LIMIT + 1) > CALC_INPUT_LIMIT) {
        *error = "Input exceeds 262144 bytes";
        return NUM_NAN;
    }
    calc_parser_t parser = {.input = input, .cursor = input, .previous = previous, .angles = angles};
    calc_lex(&parser);
    number_t result = calc_parse_expression(&parser, 0);
    if (!parser.error && !num_is_finite(result))
        parser.error = "Operation has no finite result, exceeds its work limit or was cancelled";
    if (!parser.error && parser.token)
        parser.error = "Unexpected trailing input";
    *error = parser.error;
    if (parser.error) {
        num_destroy(&result);
        return NUM_NAN;
    }
    return result;
}
