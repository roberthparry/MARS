/**
 * @file calc_session.c
 * @brief Lossless controller and desktop-view snapshots with bounded, checksummed atomic storage.
 *
 * Retains current registers, the complete RPN stack, sixteen undo snapshots and unfinished drafts. Numeric
 * records are provided by the controlled number facade; no display string or saved expression is evaluated.
 * Loading validates a separate owning controller before replacing live state. Only explicit saving creates
 * storage, and every save replaces one file rather than growing a history database.
 */
#include <errno.h>
#include <limits.h>
#include <sodium.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "format-t.h"
#define MARS_SHARED_NUMBER_STORAGE_INTERNAL_ACCESS
#include "internal/number_storage_internal.h"
#include "calc_session.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_state_internal.h"
#define MARS_CALC_INTERNAL_ACCESS
#include "calc_storage_internal.h"

enum { CALC_SESSION_LIMIT = 256 * 1024 * 1024, CALC_NUMBER_RECORD_LIMIT = 1048576 };

/* Release only owned view data; presentation flags contain no resources. */
void calc_session_view_clear(calc_session_view_t *view)
{
    if (!view)
        return;
    string_free(view->input);
    string_free(view->drafts[0]);
    string_free(view->drafts[1]);
    *view = (calc_session_view_t){0};
}

/* Keep explicit configuration overrides and test profiles isolated from the user's ordinary session. */
string_t *calc_session_path(const string_t *preferences)
{
    return preferences && string_c_str(preferences)[0] == '/' ?
           fmt_string("{preferences}.session", FMT(preferences)) : NULL;
}

static bool session_append(string_t *out, const string_t *field)
{
    size_t length = field ? string_byte_length(field) : 0;
    if (length > CALC_SESSION_LIMIT - 32 || string_byte_length(out) > CALC_SESSION_LIMIT - length - 32)
        return false;
    return string_append_format(out, "%zu\n", length) >= 0 &&
           string_append_bytes(out, field ? string_c_str(field) : "", length) == 0;
}

static bool session_number(string_t *out, number_t value)
{
    string_t *record = number_storage_encode(value);
    bool ok = record && session_append(out, record);
    string_free(record);
    return ok;
}

static bool session_values(string_t *out, const calc_values_t *values)
{
    if (values->count > CALC_STACK_LIMIT ||
        string_append_format(out, "%zu %u %u\n", values->count, values->has_result, values->has_memory) < 0)
        return false;
    bool ok = !values->has_result || session_number(out, values->result);
    ok = ok && (!values->has_memory || session_number(out, values->memory));
    for (size_t i = 0; ok && i < values->count; ++i)
        ok = session_number(out, values->stack[i]);
    return ok;
}

static bool session_view_valid(const calc_session_view_t *view)
{
    if (!view || (unsigned)view->presentation >= CALC_PRESENTATION_COUNT ||
        view->cursor > CALC_INPUT_LIMIT || view->anchor > CALC_INPUT_LIMIT)
        return false;
    const string_t *strings[] = {view->input, view->drafts[0], view->drafts[1]};
    for (unsigned i = 0; i < 3; ++i) {
        if (strings[i] && (string_byte_length(strings[i]) > CALC_INPUT_LIMIT ||
                           !string_is_valid_utf8(strings[i]) ||
                           memchr(string_c_str(strings[i]), 0, string_byte_length(strings[i]))))
            return false;
    }
    return true;
}

/* Publish a complete current session; arithmetic, original precisions and saved drafts are never replayed. */
bool calc_session_save(const string_t *path, const calc_t *calculator, const calc_session_view_t *view)
{
    if (!path || string_c_str(path)[0] != '/' || !calculator || !session_view_valid(view) ||
        calculator->precision < 53 || calculator->precision > 262144 ||
        (unsigned)calculator->mode > CALC_RPN || (unsigned)calculator->angles > CALC_DEGREES ||
        calculator->undo_count > CALC_UNDO_LIMIT)
        return false;
    string_t *payload = string_sprintf("%u %u %u %u\n", calculator->precision, calculator->mode,
                                        calculator->angles, calculator->undo_count);
    bool ok = payload && session_values(payload, &calculator->values);
    for (unsigned i = 0; ok && i < calculator->undo_count; ++i)
        ok = calculator->undo[i] && session_values(payload, calculator->undo[i]);
    ok = ok && string_append_format(payload, "%u %u %u %u %u %u %u %u\n", view->presentation,
                                    view->editing, view->stack, view->expanded, view->inverse,
                                    view->hyperbolic, view->cursor, view->anchor) >= 0;
    ok = ok && session_append(payload, view->input) && session_append(payload, view->drafts[0]) &&
         session_append(payload, view->drafts[1]);
    unsigned char digest[crypto_hash_sha256_BYTES];
    char hex[crypto_hash_sha256_BYTES * 2 + 1];
    if (ok) {
        crypto_hash_sha256(digest, (const unsigned char *)string_c_str(payload), string_byte_length(payload));
        sodium_bin2hex(hex, sizeof hex, digest, sizeof digest);
    }
    string_t *record = ok ? string_sprintf("MARS-CALC-SESSION 1 %s\n", hex) : NULL;
    ok = record && string_append_bytes(record, string_c_str(payload), string_byte_length(payload)) == 0 &&
         string_byte_length(record) <= CALC_SESSION_LIMIT && calc_storage_write(path, record);
    string_free(record);
    string_free(payload);
    return ok;
}

typedef struct _session_reader_t {
    const char *at; /**< Next unread byte in the verified payload. */
    const char *end; /**< One byte beyond the payload. */
} session_reader_t;

static bool session_line(session_reader_t *reader, char *out, size_t capacity)
{
    const char *end = memchr(reader->at, '\n', (size_t)(reader->end - reader->at));
    if (!end || (size_t)(end - reader->at) >= capacity)
        return false;
    size_t length = (size_t)(end - reader->at);
    memcpy(out, reader->at, length);
    out[length] = 0;
    reader->at = end + 1;
    return true;
}

static bool session_unsigned_fields(const char *text, unsigned *fields, unsigned count)
{
    for (unsigned i = 0; i < count; ++i) {
        if (*text < '0' || *text > '9')
            return false;
        unsigned value = 0;
        while (*text >= '0' && *text <= '9') {
            unsigned digit = (unsigned)(*text++ - '0');
            if (value > (UINT_MAX - digit) / 10)
                return false;
            value = value * 10 + digit;
        }
        fields[i] = value;
        if (i + 1 < count && *text++ != ' ')
            return false;
    }
    return !*text;
}

static string_t *session_field(session_reader_t *reader, size_t limit)
{
    char line[32], *end = NULL;
    if (!session_line(reader, line, sizeof line) || !*line || strspn(line, "0123456789") != strlen(line))
        return NULL;
    errno = 0;
    unsigned long length = strtoul(line, &end, 10);
    if (errno || *end || length > limit || length > (size_t)(reader->end - reader->at))
        return NULL;
    string_t *text = string_new();
    if (!text || string_append_bytes(text, reader->at, length) != 0) {
        string_free(text);
        return NULL;
    }
    reader->at += length;
    return text;
}

static bool session_read_number(session_reader_t *reader, number_t *out)
{
    string_t *record = session_field(reader, CALC_NUMBER_RECORD_LIMIT);
    number_t value = record ? number_storage_decode(record) : NUM_NAN;
    string_free(record);
    if (!num_is_finite(value)) {
        num_destroy(&value);
        return false;
    }
    *out = value;
    return true;
}

static bool session_read_values(session_reader_t *reader, calc_values_t *values)
{
    char line[128];
    unsigned fields[3];
    if (!session_line(reader, line, sizeof line) || !session_unsigned_fields(line, fields, 3) ||
        fields[0] > CALC_STACK_LIMIT || fields[1] > 1 || fields[2] > 1)
        return false;
    unsigned count = fields[0], result = fields[1], memory = fields[2];
    if (result && !(values->has_result = session_read_number(reader, &values->result)))
        return false;
    if (memory && !(values->has_memory = session_read_number(reader, &values->memory)))
        return false;
    while (values->count < count) {
        if (!session_read_number(reader, &values->stack[values->count]))
            return false;
        ++values->count;
    }
    return true;
}

static calc_t *session_read_payload(session_reader_t *reader, calc_session_view_t *view)
{
    char line[128];
    unsigned fields[8];
    if (!session_line(reader, line, sizeof line) || !session_unsigned_fields(line, fields, 4) ||
        fields[0] < 53 || fields[0] > 262144 || fields[1] > CALC_RPN || fields[2] > CALC_DEGREES ||
        fields[3] > CALC_UNDO_LIMIT)
        return NULL;
    unsigned precision = fields[0], mode = fields[1], angles = fields[2], undo = fields[3];
    calc_t *calculator = calc_new();
    if (!calculator)
        return NULL;
    calculator->precision = precision;
    calculator->mode = (calc_mode_t)mode;
    calculator->angles = (calc_angle_mode_t)angles;
    bool ok = session_read_values(reader, &calculator->values);
    while (ok && calculator->undo_count < undo) {
        calc_values_t *snapshot = calloc(1, sizeof *snapshot);
        if (snapshot)
            calculator->undo[calculator->undo_count++] = snapshot;
        ok = snapshot && session_read_values(reader, snapshot);
    }
    ok = ok && session_line(reader, line, sizeof line) &&
         session_unsigned_fields(line, fields, 8) && fields[0] < CALC_PRESENTATION_COUNT &&
         fields[1] <= 1 && fields[2] <= 1 && fields[3] <= 1 && fields[4] <= 1 && fields[5] <= 1;
    if (ok) {
        view->presentation = (calc_presentation_t)fields[0];
        view->editing = fields[1];
        view->stack = fields[2];
        view->expanded = fields[3];
        view->inverse = fields[4];
        view->hyperbolic = fields[5];
        view->cursor = fields[6];
        view->anchor = fields[7];
        view->input = session_field(reader, CALC_INPUT_LIMIT);
        view->drafts[0] = session_field(reader, CALC_INPUT_LIMIT);
        view->drafts[1] = session_field(reader, CALC_INPUT_LIMIT);
        ok = view->input && view->drafts[0] && view->drafts[1] && reader->at == reader->end && session_view_valid(view);
    }
    if (!ok) {
        calc_free(calculator);
        return NULL;
    }
    return calculator;
}

/* Validate the version, checksum and complete temporary state before publishing any restored values. */
bool calc_session_load(const string_t *path, calc_t **calculator, calc_session_view_t *view, bool *found)
{
    if (found)
        *found = false;
    if (!path || !calculator || !view || !found)
        return false;
    string_t *record = NULL;
    if (!calc_storage_read(path, CALC_SESSION_LIMIT, &record))
        return false;
    if (!record)
        return true;
    session_reader_t reader = {string_c_str(record), string_c_str(record) + string_byte_length(record)};
    static const char prefix[] = "MARS-CALC-SESSION 1 ";
    char line[128];
    bool ok = session_line(&reader, line, sizeof line) && strlen(line) == sizeof prefix - 1 + 64 &&
              !memcmp(line, prefix, sizeof prefix - 1);
    const char *hex = line + sizeof prefix - 1;
    unsigned char expected[crypto_hash_sha256_BYTES], actual[crypto_hash_sha256_BYTES];
    if (ok) {
        ok = sodium_hex2bin(expected, sizeof expected, hex, strlen(hex), NULL, NULL, NULL) == 0;
        crypto_hash_sha256(actual, (const unsigned char *)reader.at, (size_t)(reader.end - reader.at));
        ok = ok && sodium_memcmp(actual, expected, sizeof actual) == 0;
    }
    calc_session_view_t loaded_view = {0};
    calc_t *loaded = ok ? session_read_payload(&reader, &loaded_view) : NULL;
    string_free(record);
    if (!loaded) {
        calc_session_view_clear(&loaded_view);
        return false;
    }
    calc_free(*calculator);
    calc_session_view_clear(view);
    *calculator = loaded;
    *view = loaded_view;
    *found = true;
    return true;
}
